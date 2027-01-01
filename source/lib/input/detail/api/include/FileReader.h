// SPDX-FileCopyrightText: (C) 2022 user4223 and (other) contributors to ticket-decoder <https://github.com/user4223/ticket-decoder>
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "lib/input/api/include/LoadOptions.h"

#include "lib/infrastructure/include/ContextFwd.h"

#include "lib/process/api/include/Element.h"

#include <filesystem>
#include <vector>
#include <string>

namespace input::detail
{
    class FileReader
    {
    public:
        virtual ~FileReader() = default;

        virtual std::vector<std::string> supportedExtensions() const = 0;

        virtual std::vector<process::api::Element> readFile(std::filesystem::path path) const = 0;

        static void validate(std::filesystem::path path, std::vector<std::string> allowedLowerCaseExtensions);
    };
}
