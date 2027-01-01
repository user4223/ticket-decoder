// SPDX-FileCopyrightText: (C) 2026 user4223 and (other) contributors to ticket-decoder <https://github.com/user4223/ticket-decoder>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "../include/Convert.h"

#include <vector>

namespace process::api
{
    ImageBytes fromOpenvCv(cv::Mat const& image)
    {
        auto destination = std::vector<std::uint8_t>(image.step * image.rows);
        image.copyTo(cv::Mat(image.rows, image.cols, CV_8UC1, destination.data(), image.step));
        return process::api::ImageBytes{(std::size_t)image.cols,
                                        (std::size_t)image.rows,
                                        image.step,
                                        std::move(destination)};
    }

    cv::Mat toOpenCv(ImageBytes const& image)
    {
        auto const view = cv::Mat((int)image.lines, (int)image.columns, CV_8UC1, (void *)image.bytes.data(), image.feed);
        return view.clone();
    }
}
