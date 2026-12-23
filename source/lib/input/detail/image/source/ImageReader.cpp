// SPDX-FileCopyrightText: (C) 2022 user4223 and (other) contributors to ticket-decoder <https://github.com/user4223/ticket-decoder>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "../include/ImageReader.h"

#include "lib/infrastructure/include/Context.h"
#include "lib/infrastructure/include/Logging.h"

#include <opencv2/imgcodecs.hpp>

namespace input::detail
{
    ImageReader::ImageReader(infrastructure::Context &context, api::LoadOptions o)
        : logger(CREATE_LOGGER(context.getLoggerFactory())), options(std::move(o))
    {
    }

    std::vector<std::string> ImageReader::supportedExtensions() const
    {
        return {".png", ".jpeg", ".jpg"};
    }

    std::vector<process::api::Element> ImageReader::readFile(std::filesystem::path path) const
    {
        Reader::validate(path, supportedExtensions());
        LOG_DEBUG(logger) << "Reading input: " << path;
        auto image = cv::imread(path.string(), cv::ImreadModes::IMREAD_GRAYSCALE);
        if (image.empty())
        {
            return {};
        }

        auto destination = std::vector<std::uint8_t>(image.step * image.rows);
        image.copyTo(cv::Mat(image.rows, image.cols, CV_8UC1, destination.data(), image.step));
        auto result = std::vector<process::api::Element>();
        result.emplace_back(process::api::Element(process::api::ImageBytes{
                                                      (std::size_t)image.cols,
                                                      (std::size_t)image.rows,
                                                      image.step,
                                                      std::move(destination)},
                                                  path));
        return result;
    }

    ReadResult ImageReader::read(std::filesystem::path path) const
    {
        Reader::validate(path, supportedExtensions());
        LOG_DEBUG(logger) << "Reading input: " << path;
        return ReadResult(cv::imread(path.string(), options.grayscale
                                                        ? cv::ImreadModes::IMREAD_GRAYSCALE
                                                        : cv::ImreadModes::IMREAD_COLOR));
    }
}
