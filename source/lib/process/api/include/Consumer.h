// SPDX-FileCopyrightText: (C) 2026 user4223 and (other) contributors to ticket-decoder <https://github.com/user4223/ticket-decoder>
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <vector>

namespace process::api
{
    class Element;

    class Consumer
    {

    public:
        virtual ~Consumer() = default;

        virtual Consumer &enqueue(Element &&element) = 0;

        virtual Consumer &enqueue(std::vector<Element> &&element) = 0;
    };
}
