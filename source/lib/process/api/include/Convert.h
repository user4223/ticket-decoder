// SPDX-FileCopyrightText: (C) 2026 user4223 and (other) contributors to ticket-decoder <https://github.com/user4223/ticket-decoder>
// SPDX-License-Identifier: GPL-3.0-or-later

#include <opencv2/core/mat.hpp>

#include "ImageBytes.h"

namespace process::api
{
    ImageBytes fromOpenvCv(cv::Mat const& input);

    cv::Mat toOpenCv(ImageBytes const& input);
}
