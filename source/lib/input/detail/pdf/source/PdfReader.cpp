// SPDX-FileCopyrightText: (C) 2022 user4223 and (other) contributors to ticket-decoder <https://github.com/user4223/ticket-decoder>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "../include/PdfReader.h"

#include "lib/infrastructure/include/Context.h"
#include "lib/infrastructure/include/Logging.h"

#include <numeric>

#include <opencv2/imgproc.hpp>

#include "poppler/cpp/poppler-document.h"
#include "poppler/cpp/poppler-page-renderer.h"
#include "poppler/cpp/poppler-page.h"
#include "poppler/cpp/poppler-global.h"

namespace input::detail
{

    static void ignorePopplerLogs(const std::string &message, void *)
    {
        return;
    }

    struct PdfReader::Internal
    {
        poppler::page_renderer renderer;
        api::LoadOptions options;

        Internal(api::LoadOptions o)
            : renderer(poppler::page_renderer()), options(o)
        {
            poppler::set_debug_error_function(ignorePopplerLogs, nullptr); // silence all error logs

            renderer.set_render_hint(poppler::page_renderer::antialiasing, false);
            renderer.set_render_hint(poppler::page_renderer::text_antialiasing, false);
            renderer.set_render_hint(poppler::page_renderer::text_hinting, false);
            // renderer.set_line_mode(poppler::page_renderer::line_shape);
            if (options.grayscale)
            {
                renderer.set_image_format(poppler::image::format_gray8);
            }
        }
    };

    PdfReader::PdfReader(infrastructure::Context &context, api::LoadOptions o)
        : logger(CREATE_LOGGER(context.getLoggerFactory())),
          internal(std::make_shared<Internal>(std::move(o)))
    {
    }

    std::vector<std::string> PdfReader::supportedExtensions() const
    {
        return {".pdf"};
    }

    std::vector<unsigned int> PdfReader::selectedPages(std::vector<unsigned int> const &pageIndexes, unsigned int pageCount)
    {
        if (pageCount == 0)
        {
            return {};
        }

        if (pageIndexes.empty())
        {
            auto pages = std::vector<unsigned int>(pageCount);
            std::iota(pages.begin(), pages.end(), 0);
            return pages;
        }

        auto pages = std::vector<unsigned int>();
        std::copy_if(pageIndexes.begin(), pageIndexes.end(), std::inserter(pages, pages.begin()), [&](auto const v)
                     { return v < pageCount; });
        return pages;
    }

    std::vector<process::api::Element> PdfReader::readFile(std::filesystem::path path) const
    {
        Reader::validate(path, supportedExtensions());
        LOG_DEBUG(logger) << "Reading input: " << path;

        auto const document = std::unique_ptr<poppler::document const>(poppler::document::load_from_file(path.string()));
        if (!document)
        {
            throw std::runtime_error("Failed to load PDF document: " + path.string());
        }
        auto const pages = selectedPages(internal->options.pageIndexes, document->pages());
        return std::accumulate(std::cbegin(pages), std::cend(pages), std::vector<process::api::Element>{},
                               [internal = this->internal, &document, &path](auto &&result, auto index)
                               {
            if (index >= document->pages())
            {
                return std::move(result);
            }
            auto const page = std::unique_ptr<poppler::page const>(document->create_page(index));
            if (!page)
            {
                throw std::runtime_error("Failed to load PDF page " + std::to_string(index) + " from: " + path.string());
            }
            auto const dpi = internal->options.dpi;
            auto image = internal->renderer.render_page(page.get(), dpi, dpi);
            auto destinationBuffer = std::vector<std::uint8_t>(image.bytes_per_row() * image.height());
            auto destinationImage = cv::Mat(image.height(), image.width(), CV_8UC1, destinationBuffer.data());
            auto const format = image.format();
            if (format == poppler::image::format_rgb24)
            {
                cv::cvtColor(cv::Mat(image.height(), image.width(), CV_8UC3, image.data(), image.bytes_per_row()), destinationImage, cv::COLOR_RGB2GRAY);
            }
            else if (format == poppler::image::format_argb32)
            {
                cv::cvtColor(cv::Mat(image.height(), image.width(), CV_8UC4, image.data(), image.bytes_per_row()), destinationImage, cv::COLOR_RGBA2GRAY);
            }
            else if (format == poppler::image::format_gray8 || format == poppler::image::format_mono)
            {
                cv::Mat(image.height(), image.width(), CV_8UC1, image.data(), image.bytes_per_row()).copyTo(destinationImage);
            }
            else
            {
                throw std::runtime_error("Unsupported pdf render result format detected: " + std::to_string(image.format()));
            }
            result.emplace_back(process::api::Element(process::api::ImageBytes{
                                                      (std::size_t)destinationImage.cols,
                                                      (std::size_t)destinationImage.rows,
                                                      destinationImage.step,
                                                      std::move(destinationBuffer)},
                                                  path, index));
            return std::move(result); });
    }

    ReadResult PdfReader::read(std::filesystem::path path) const
    {
        Reader::validate(path, supportedExtensions());
        LOG_DEBUG(logger) << "Reading input: " << path;

        auto const document = std::unique_ptr<poppler::document const>(poppler::document::load_from_file(path.string()));
        if (!document)
        {
            throw std::runtime_error("Failed to load PDF document: " + path.string());
        }
        auto const pages = selectedPages(internal->options.pageIndexes, document->pages());
        return ReadResult(std::accumulate(pages.cbegin(), pages.cend(), std::vector<cv::Mat>{},
                                          [internal = this->internal, &document, &path](auto &&result, auto index)
                                          {
            if (index >= document->pages()) 
            {
                return std::move(result);
            }
            auto const page = std::unique_ptr<poppler::page const>(document->create_page(index));
            if (!page)
            {
                throw std::runtime_error("Failed to load PDF page " + std::to_string(index) + " from: " + path.string());
            }
            auto const dpi = internal->options.dpi;
            auto image = internal->renderer.render_page(page.get(), dpi, dpi);
            auto clone = cv::Mat{};
            auto const format = image.format();
            if (format == poppler::image::format_rgb24)
            {
                cv::Mat(image.height(), image.width(), CV_8UC3, image.data(), image.bytes_per_row()).copyTo(clone);
            }
            else if (format == poppler::image::format_argb32)
            {
                cv::Mat(image.height(), image.width(), CV_8UC4, image.data(), image.bytes_per_row()).copyTo(clone);
            }
            else if (format == poppler::image::format_gray8 || format == poppler::image::format_mono)
            {
                cv::Mat(image.height(), image.width(), CV_8UC1, image.data(), image.bytes_per_row()).copyTo(clone);
            }
            else
            {
                throw std::runtime_error("Unsupported pdf render result format detected: " + std::to_string(image.format()));
            }
            result.emplace_back(std::move(clone));
            return std::move(result); }));
    }
}
