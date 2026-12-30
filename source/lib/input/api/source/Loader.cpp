// SPDX-FileCopyrightText: (C) 2022 user4223 and (other) contributors to ticket-decoder <https://github.com/user4223/ticket-decoder>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "../include/Loader.h"

#include "lib/infrastructure/include/Context.h"
#include "lib/infrastructure/include/Logging.h"
#include "lib/utility/include/FileSystem.h"

#include "lib/process/api/include/ExecutionPipe.h"
#include "lib/process/api/include/Convert.h"

#include <regex>
#include <ostream>
#include <numeric>
#include <vector>
#include <future>

namespace input::api
{
    std::size_t loadFile(Reader const &reader, std::filesystem::path path, std::function<bool(InputElement &&)> consumer)
    {
        auto elements = InputElement::fromElements(reader.readFile(path));
        auto count = 0;
        auto resume = std::accumulate(std::begin(elements), std::end(elements), true, [&](auto resume, auto &&element)
                                      {
                                        if (!resume)
                                        {
                                            return false;
                                        }
                                        auto result = consumer(std::move(element));
                                        count += 1;
                                        return result; });
        return count;
    }

    std::size_t loadDirectory(Reader const &reader, std::filesystem::path path, std::function<bool(InputElement &&)> consumer)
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
            counter += loadFile(reader, entry.path(), [&](auto &&element)
                                { return resume = consumer(std::move(element)); });
            if (!resume)
            {
                break;
            }
        }
        return counter;
    }

    Loader::Loader(infrastructure::Context &context, LoadOptions options)
        : logger(CREATE_LOGGER(context.getLoggerFactory())),
          reader(context, options)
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

    std::size_t Loader::load(std::filesystem::path path, std::function<bool(InputElement &&)> handler) const
    {
        if (!std::filesystem::exists(path))
        {
            throw std::runtime_error(std::string("Path to load input elements from does not exist: ") + path.string());
        }

        auto count = 0;
        if (std::filesystem::is_regular_file(path))
        {
            count = loadFile(reader, path, handler);
            LOG_DEBUG(logger) << "Loaded " << count << " image(s) from file synchronously: " << path;
        }
        else
        {
            count = loadDirectory(reader, path, handler);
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
            return LoadResult([&, path](auto consumer)
                              {
                                  auto const count = loadFile(reader, path, [consumer](auto &&element)
                                                    {   return consumer(std::move(element)); });

                                  LOG_DEBUG(logger) << "Loaded " << count << " image(s) from file asynchronously: " << path; });
        }
        else
        {
            return LoadResult([&, path](auto consumer)
                              {
                                  auto const count = loadDirectory(reader, path, [consumer](auto &&element)
                                                     {  return consumer(std::move(element)); });

                                  LOG_INFO(logger) << "Loaded " << count << " image(s) from directory asynchronously: " << path; });
        }
    }

    std::future<std::size_t> Loader::loadAsync(std::filesystem::path path, std::function<bool(InputElement &&)> handler) const
    {
        if (!std::filesystem::exists(path))
        {
            throw std::runtime_error(std::string("Path to load input elements from does not exist: ") + path.string());
        }

        if (std::filesystem::is_regular_file(path))
        {
            return std::async(std::launch::async, [&, path, handler]()
                              {
                                auto const count = loadFile(reader, path, handler);
                                LOG_DEBUG(logger) << "Loaded " << count << " image(s) from file asynchronously: " << path;
                                return count; });
        }
        else
        {
            return std::async(std::launch::async, [&, path, handler]()
                              {
                                auto const count = loadDirectory(reader, path, handler);
                                LOG_INFO(logger) << "Loaded " << count << " image(s) from directory asynchronously: " << path;
                                return count; });
        }
    }

    std::future<std::tuple<std::size_t, std::size_t>> Loader::load(std::filesystem::path path, process::api::ExecutionPipe &executionPipe) const
    {
        if (!std::filesystem::exists(path))
        {
            throw std::runtime_error(std::string("Path to load input elements from does not exist: ") + path.string());
        }

        if (std::filesystem::is_regular_file(path))
        {
            auto promise = std::promise<std::tuple<std::size_t, std::size_t>>();
            auto future = promise.get_future();
            try
            {
                auto elements = reader.readFile(path);
                auto const count = elements.size();
                if (count == 0)
                {
                    promise.set_value(std::make_tuple(0, count));
                }
                else
                {
                    executionPipe.enqueue(std::move(elements));
                    promise.set_value(std::make_tuple(1, count));
                }
            }
            catch (std::exception const &e)
            {
                promise.set_exception(std::make_exception_ptr(e));
            }
            return future;
        }
        else
        {
            return std::async(std::launch::async, [&, path]()
                              {
                                auto const hiddenRegex = std::regex("[.].*");
                                auto fileCount = std::size_t(0);
                                auto elementCount = std::size_t(0);
                                for (auto const &entry : std::filesystem::recursive_directory_iterator(path, std::filesystem::directory_options::skip_permission_denied))
                                {
                                    auto const basename = entry.path().filename().string();
                                    if (std::regex_match(basename, hiddenRegex))
                                    {
                                        continue;
                                    }
                                    auto elements = reader.readFile(entry.path());
                                    if (elements.empty())
                                    {
                                        continue;
                                    }
                                    fileCount += 1;
                                    elementCount += elements.size();
                                    executionPipe.enqueue(std::move(elements));
                                }
                                return std::make_tuple(fileCount, elementCount); });
        }
    }
}
