// SPDX-FileCopyrightText: (C) 2026 user4223 and (other) contributors to ticket-decoder <https://github.com/user4223/ticket-decoder>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "../include/Element.h"

#include <utility>

namespace process::api
{

    Element::Element(BarcodeBytes &&barcodeBytes, std::string annotation)
        : ident{std::move(annotation), std::nullopt},
          image(std::nullopt),
          barcode(std::move(barcodeBytes))
    {
    }

    Element::Element(ImageBytes &&imageBytes, std::string annotation)
        : ident{std::move(annotation), std::nullopt},
          image(std::move(imageBytes)),
          barcode(std::nullopt)
    {
    }

    Element::Element(ImageBytes &&imageBytes, std::filesystem::path p, std::uint8_t index)
        : ident{p.string(), std::move(p), index == 0 ? std::nullopt : std::make_optional(index)},
          image(std::move(imageBytes)),
          barcode(std::nullopt)
    {
    }

    std::tuple<Ident, std::optional<Content>> Element::consume()
    {
        auto result = std::optional<Content>(std::nullopt);
        std::swap(content, result);
        return std::make_tuple(std::move(ident), std::move(result));
    }
}
