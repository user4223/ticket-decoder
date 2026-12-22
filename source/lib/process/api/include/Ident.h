// SPDX-FileCopyrightText: (C) 2026 user4223 and (other) contributors to ticket-decoder <https://github.com/user4223/ticket-decoder>
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <string>
#include <optional>
#include <filesystem>

namespace process::api
{
    struct Ident
    {
        std::string annotation;
        std::optional<std::filesystem::path> path;
        std::optional<std::uint8_t> position;
    };
}
