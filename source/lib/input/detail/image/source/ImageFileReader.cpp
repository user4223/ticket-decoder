// SPDX-FileCopyrightText: (C) 2022 user4223 and (other) contributors to ticket-decoder <https://github.com/user4223/ticket-decoder>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "../include/ImageFileReader.h"

#include "lib/infrastructure/include/Context.h"
#include "lib/infrastructure/include/Logging.h"

#include "lib/process/api/include/Convert.h"

#include <opencv2/imgcodecs.hpp>

namespace input::detail
{
    ImageFileReader::ImageFileReader(infrastructure::Context &context, api::LoadOptions o)
        : logger(CREATE_LOGGER(context.getLoggerFactory())), options(std::move(o))
    {
    }

    std::vector<std::string> ImageFileReader::supportedExtensions() const
    {
        return {".png", ".jpeg", ".jpg"};
    }

    std::vector<process::api::Element> ImageFileReader::readFile(std::filesystem::path path) const
    {
        FileReader::validate(path, supportedExtensions());
        LOG_DEBUG(logger) << "Reading input: " << path;
        auto image = cv::imread(path.string(), cv::ImreadModes::IMREAD_GRAYSCALE);
        if (image.empty())
        {
            throw std::runtime_error("Failed to load image: " + path.string());
        }

        auto result = std::vector<process::api::Element>{};
        result.emplace_back(process::api::Element(process::api::fromOpenvCv(image), path));
        return result;
    }
}
