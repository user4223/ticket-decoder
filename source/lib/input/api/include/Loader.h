// SPDX-FileCopyrightText: (C) 2022 user4223 and (other) contributors to ticket-decoder <https://github.com/user4223/ticket-decoder>
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "LoadOptions.h"
#include "LoadResult.h"
#include "Reader.h"

#include "lib/input/api/include/InputElement.h"

#include "lib/infrastructure/include/ContextFwd.h"
#include "lib/infrastructure/include/Logger.h"

#include <filesystem>
#include <vector>
#include <functional>
#include <future>
#include <tuple>

namespace process::api
{
    class ExecutionPipe;
}

namespace input::api
{
    class Loader
    {
    private:
        infrastructure::Logger logger;
        Reader reader;

    public:
        Loader(infrastructure::Context &context, LoadOptions options = LoadOptions::DEFAULT);
        Loader(Loader const &) = delete;
        Loader(Loader &&) = default;
        Loader &operator=(Loader const &) = delete;
        Loader &operator=(Loader &&) = default;

        LoadResult load(std::filesystem::path path) const;

        std::size_t load(std::filesystem::path path, std::function<bool(InputElement &&)> handler) const;

        LoadResult loadAsync(std::filesystem::path path) const;

        std::future<std::size_t> loadAsync(std::filesystem::path path, std::function<bool(InputElement &&)> handler) const;

        /* Loads all files from given path (single file or directory recursively) able to be processed and
           returns a future delivering 2 counter values. The first is the count of files detected to be compatible and enqueued,
           the second is the no of elements made from it while a file having 2 pages is resulting in 2 elements.
           Load elements are enqueued into given execution pipe instance for futher processing.
         */
        std::future<std::tuple<std::size_t, std::size_t>> load(std::filesystem::path path, process::api::ExecutionPipe &executionPipe) const;
    };
}
