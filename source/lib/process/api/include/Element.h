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
#include <tuple>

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
        Element(ImageBytes &&imageBytes, std::filesystem::path path, std::uint8_t index = 0);

        Element(Element const &) = delete;
        Element(Element &&) = default;
        Element &operator=(Element const &) = delete;
        Element &operator=(Element &&) = default;

        constexpr Ident const &getIdent() const
        {
            return ident;
        }

        constexpr bool hasImage() const
        {
            return image.has_value();
        }

        constexpr ImageBytes const &getImage() const
        {
            return image.value();
        }

        constexpr bool hasBarcode() const
        {
            return barcode.has_value();
        }

        constexpr BarcodeBytes const &getBarcode() const
        {
            return barcode.value();
        }

        constexpr bool hasContent() const
        {
            return content.has_value();
        }

        constexpr Content const &getContent() const
        {
            return content.value();
        }

        std::tuple<Ident, std::optional<Content>> consume();
    };
}
