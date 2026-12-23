// SPDX-FileCopyrightText: (C) 2026 user4223 and (other) contributors to ticket-decoder <https://github.com/user4223/ticket-decoder>
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <vector>
#include <cstdint>

namespace process::api
{
    struct ImageBytes
    {
        std::size_t columns;
        std::size_t lines;
        std::size_t feed;
        std::vector<std::uint8_t> bytes;

        constexpr std::uint8_t value(std::size_t x, std::size_t y) const
        {
            return bytes.at(y * feed + x);
        }
    };
}
