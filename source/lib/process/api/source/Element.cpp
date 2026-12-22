// SPDX-FileCopyrightText: (C) 2026 user4223 and (other) contributors to ticket-decoder <https://github.com/user4223/ticket-decoder>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "../include/Element.h"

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

    Element::Element(ImageBytes &&imageBytes, std::filesystem::path p)
        : ident{p.string(), std::move(p)},
          image(std::move(imageBytes)),
          barcode(std::nullopt)
    {
    }

    std::optional<Content> Element::get() const
    {
        return content;
    }
}
