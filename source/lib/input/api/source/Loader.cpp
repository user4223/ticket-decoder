// SPDX-FileCopyrightText: (C) 2022 user4223 and (other) contributors to ticket-decoder <https://github.com/user4223/ticket-decoder>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "../include/Loader.h"

#include "lib/input/detail/api/include/Reader.h"

#include "lib/infrastructure/include/Context.h"
#include "lib/infrastructure/include/Logging.h"
#include "lib/utility/include/FileSystem.h"

#include <regex>
#include <ostream>
#include <numeric>
#include <ranges>

namespace input::api
{
    std::vector<InputElement> createInputElement(detail::Reader const &reader, std::filesystem::path path)
    {
        auto elements = std::vector<InputElement>{};
        auto results = reader.readFile(path);
        if (results.size() == 1)
        {
            auto const &result = results.at(0);
            if (result.hasImage())
            {
                auto const &image = result.getImage();
                auto mat = cv::Mat((int)image.lines, (int)image.columns, CV_8UC1, (void *)image.bytes.data(), image.feed);
                elements.emplace_back(InputElement::fromFile(path, std::move(mat.clone())));
                return elements;
            }
            else
            {
                return {};
            }
        }
        std::for_each(std::begin(results), std::end(results), [&path, &elements](auto &&result)
                      {
                        if (result.hasImage())
                        {
                            auto const& ident = result.getIdent();
                            auto const& image = result.getImage();
                            auto mat = cv::Mat((int)image.lines, (int)image.columns, CV_8UC1, (void*)image.bytes.data(), image.feed);
                            elements.emplace_back(InputElement::fromFile(path, ident.position.value_or(0), std::move(mat.clone())));
                        } });
        return elements;
    }

    Loader::ReaderMap createExtensionReaderMap(std::vector<std::shared_ptr<detail::Reader>> readers)
    {
        auto map = std::map<std::string, std::shared_ptr<detail::Reader>>{};
        std::for_each(std::begin(readers), std::end(readers), [&](auto reader)
                      { 
                        auto const extensions = reader->supportedExtensions(); 
                        std::for_each(std::begin(extensions), std::end(extensions), [&](auto extension)
                        {  map.emplace(extension, reader); }); });
        return map;
    }

    size_t loadFile(Loader::ReaderMap const &readers, std::filesystem::path path, std::function<bool(InputElement &&)> consumer)
    {
        if (!std::filesystem::is_regular_file(path))
        {
            return 0;
        }
        auto reader = readers.find(utility::normalizeExtension(path));
        if (reader == std::end(readers))
        {
            return 0;
        }
        auto elements = createInputElement(*(reader->second), path);
        auto count = 0;
        auto resume = std::accumulate(std::begin(elements), std::end(elements), true, [&](auto resume, auto &&element)
                                      {
                                        if (!resume)
                                        {
                                            return false;
                                        }
                                        auto result = consumer(std::move(element));
                                        count += 1;
                                        return result;
                                    });
        return count;
    }

    size_t loadDirectory(Loader::ReaderMap const &readers, std::filesystem::path path, std::function<bool(InputElement &&)> consumer)
    {
        if (!std::filesystem::is_directory(path))
        {
            return 0;
        }
        auto const hiddenRegex = std::regex("[.].*", std::regex_constants::icase);
        auto counter = 0;
        auto resume = true;
        for (auto const &entry : std::filesystem::recursive_directory_iterator(path))
        {
            auto const basename = entry.path().filename().string();
            if (std::regex_match(basename, hiddenRegex))
            {
                continue;
            }
            counter += loadFile(readers, entry.path(), [&](auto &&element)
                                { return resume = consumer(std::move(element)); });
            if (!resume)
            {
                break;
            }
        }
        return counter;
    }

    Loader::Loader(infrastructure::Context &context, std::vector<std::shared_ptr<detail::Reader>> r)
        : logger(CREATE_LOGGER(context.getLoggerFactory())), readers(createExtensionReaderMap(std::move(r)))
    {
    }

    Loader::Loader(infrastructure::Context &context, LoadOptions options)
        : Loader(context, detail::Reader::createAll(context, options))
    {
    }

    LoadResult Loader::load(std::filesystem::path path) const
    {
        auto result = std::vector<InputElement>{};
        load(path, [&result](auto &&element)
             {
                result.emplace_back(std::move(element));
                return true; });
        return LoadResult(std::move(result));
    }

    size_t Loader::load(std::filesystem::path path, std::function<bool(InputElement &&)> handler) const
    {
        if (!std::filesystem::exists(path))
        {
            throw std::runtime_error(std::string("Path to load input elements from does not exist: ") + path.string());
        }

        auto count = 0;
        if (std::filesystem::is_regular_file(path))
        {
            count = loadFile(readers, path, handler);
            LOG_DEBUG(logger) << "Loaded " << count << " image(s) from file synchronously: " << path;
        }
        else
        {
            count = loadDirectory(readers, path, handler);
            LOG_INFO(logger) << "Loaded " << count << " image(s) from directory synchronously: " << path;
        }
        return count;
    }

    LoadResult Loader::loadAsync(std::filesystem::path path) const
    {
        if (!std::filesystem::exists(path))
        {
            throw std::runtime_error(std::string("Path to load input elements from does not exist: ") + path.string());
        }
        if (std::filesystem::is_regular_file(path))
        {
            return LoadResult([logger = this->logger, readers = this->readers, path](auto consumer)
                              {
                                  auto const count = loadFile(readers, path, [consumer](auto &&element)
                                                    {   return consumer(std::move(element)); });

                                  LOG_DEBUG(logger) << "Loaded " << count << " image(s) from file asynchronously: " << path; });
        }
        else
        {
            return LoadResult([logger = this->logger, readers = this->readers, path](auto consumer)
                              {
                                  auto const count = loadDirectory(readers, path, [consumer](auto &&element)
                                                     {  return consumer(std::move(element)); });

                                  LOG_INFO(logger) << "Loaded " << count << " image(s) from directory asynchronously: " << path; });
        }
    }

    std::future<size_t> Loader::loadAsync(std::filesystem::path path, std::function<bool(InputElement &&)> handler) const
    {
        if (std::filesystem::is_regular_file(path))
        {
            return std::async(std::launch::async, [logger = this->logger, readers = this->readers, path, handler]()
                              {
                                auto const count = loadFile(readers, path, handler);
                                LOG_DEBUG(logger) << "Loaded " << count << " image(s) from file asynchronously: " << path;
                                return count; });
        }
        else
        {
            return std::async(std::launch::async, [logger = this->logger, readers = this->readers, path, handler]()
                              {
                                auto const count = loadDirectory(readers, path, handler);
                                LOG_INFO(logger) << "Loaded " << count << " image(s) from directory asynchronously: " << path;
                                return count; });
        }
    }

    /* Deprecated: Use Loader.load() instead of low-level scan and direct image read access
     */
    std::vector<std::filesystem::path> scan(std::filesystem::path directory, std::vector<std::string> extensions)
    {
        if (!std::filesystem::exists(directory) || !std::filesystem::is_directory(directory))
        {
            if (std::filesystem::is_regular_file(directory))
            {
                return {directory};
            }
            return {};
        }

        auto result = std::vector<std::filesystem::path>{};
        auto joinedExtensions = std::stringstream();
        std::copy(extensions.begin(), extensions.end(), std::ostream_iterator<std::string>(joinedExtensions, "|"));
        auto const extensionRegex = std::regex("[.](" + joinedExtensions.str() + ")", std::regex_constants::icase);
        auto const hiddenRegex = std::regex("[.].*", std::regex_constants::icase);
        for (auto const &entry : std::filesystem::recursive_directory_iterator(directory))
        {
            auto const extension = entry.path().extension().string();
            auto const basename = entry.path().filename().string();
            if (std::regex_match(extension, extensionRegex) && !std::regex_match(basename, hiddenRegex))
            {
                result.push_back(entry.path());
            }
        }
        return result;
    }
}
