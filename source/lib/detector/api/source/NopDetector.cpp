// SPDX-FileCopyrightText: (C) 2022 user4223 and (other) contributors to ticket-decoder <https://github.com/user4223/ticket-decoder>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "../include/NopDetector.h"

#include "lib/detector/api/include/Descriptor.h"

#include "lib/infrastructure/include/Context.h"

namespace detector::api
{
    NopDetector::NopDetector(infrastructure::Context &context, DetectorOptions o)
        : options(std::move(o))
    {
    }

    std::string NopDetector::getName() const { return "Forward"; }

    DetectorType NopDetector::getType() const { return DetectorType::NOP_DETECTOR; }

    Result NopDetector::detect(cv::Mat const &input)
    {
        auto const size = input.size();
        return Result{
            {api::Descriptor{0, {}, cv::Rect{0, 0, size.width, size.height}, std::move(input)}},
            std::nullopt,
            std::nullopt};
    }
}
