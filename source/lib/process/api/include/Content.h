// SPDX-FileCopyrightText: (C) 2026 user4223 and (other) contributors to ticket-decoder <https://github.com/user4223/ticket-decoder>
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <string>

namespace process::api
{
    class Content
    {
        std::string json;

    public:
        Content(std::string j) : json(std::move(j)) {}

        constexpr std::string toString() const
        {
            return json;
        }
    };
}
