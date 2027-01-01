// SPDX-FileCopyrightText: (C) 2026 user4223 and (other) contributors to ticket-decoder <https://github.com/user4223/ticket-decoder>
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <vector>
#include <cstdint>

namespace process::api
{
    class BarcodeBytes
    {
        std::vector<std::uint8_t> bytes;

    public:
        BarcodeBytes(std::vector<std::uint8_t> &&b)
            : bytes(std::move(b))
        {
        }

        constexpr std::vector<std::uint8_t> const &getBytes() const
        {
            return bytes;
        }
    };
}
