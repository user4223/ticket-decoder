// SPDX-FileCopyrightText: (C) 2026 user4223 and (other) contributors to ticket-decoder <https://github.com/user4223/ticket-decoder>
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "LoadOptions.h"

#include "lib/infrastructure/include/ContextFwd.h"
#include "lib/process/api/include/Element.h"

#include <filesystem>
#include <vector>
#include <memory>

namespace input::api
{
    class Reader
    {
        struct Internal;
        std::shared_ptr<Internal> internal;

    public:
        Reader(infrastructure::Context &context, api::LoadOptions options = api::LoadOptions::DEFAULT);
        Reader(Reader const &) = delete;
        Reader(Reader &&) = default;
        Reader &operator=(Reader const &) = delete;
        Reader &operator=(Reader &&) = default;

        std::vector<process::api::Element> readFile(std::filesystem::path path) const;
    };
}
