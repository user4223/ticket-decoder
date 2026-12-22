// SPDX-FileCopyrightText: (C) 2026 user4223 and (other) contributors to ticket-decoder <https://github.com/user4223/ticket-decoder>
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "Ident.h"
#include "BarcodeBytes.h"
#include "ImageBytes.h"
#include "Content.h"

#include <string>
#include <filesystem>
#include <optional>

namespace process::api
{
    class Element
    {
        Ident ident;
        std::optional<ImageBytes> image;
        std::optional<BarcodeBytes> barcode;
        std::optional<Content> content;

        friend class ExecutionPipe;

    public:
        Element(BarcodeBytes &&barcodeBytes, std::string annotation);

        Element(ImageBytes &&imageBytes, std::string annotation);

        Element(ImageBytes &&imageBytes, std::filesystem::path path);

        std::optional<Content> get() const;
    };
}
