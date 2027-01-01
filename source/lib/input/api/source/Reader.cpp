// SPDX-FileCopyrightText: (C) 2026 user4223 and (other) contributors to ticket-decoder <https://github.com/user4223/ticket-decoder>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "../include/Reader.h"

#include "lib/infrastructure/include/Context.h"

#ifdef WITH_IMAGE_INPUT
#include "lib/input/detail/image/include/ImageFileReader.h"
#endif
#ifdef WITH_PDF_INPUT
#include "lib/input/detail/pdf/include/PdfFileReader.h"
#endif

namespace input::api
{
    struct Reader::Internal
    {
        std::map<std::string, std::shared_ptr<detail::FileReader>> readersMap;

        Internal(std::vector<std::shared_ptr<detail::FileReader>> readers)
        {
            std::for_each(std::begin(readers), std::end(readers), [&](auto reader)
                          { 
                            auto const extensions = reader->supportedExtensions(); 
                            std::for_each(std::begin(extensions), std::end(extensions), [&](auto extension)
                            {  readersMap.emplace(extension, reader); }); });
        }

        std::optional<std::shared_ptr<detail::FileReader>> getFileReader(std::filesystem::path const &path)
        {
            auto extension = path.extension().string();
            std::transform(extension.begin(), extension.end(), extension.begin(), [](unsigned char c)
                           { return std::tolower(c); });

            auto reader = readersMap.find(extension);
            return reader == std::end(readersMap)
                       ? std::nullopt
                       : std::make_optional(reader->second);
        }
    };

    Reader::Reader(infrastructure::Context &context, api::LoadOptions options)
        : internal(std::make_shared<Internal>(std::vector<std::shared_ptr<detail::FileReader>>{
#ifdef WITH_IMAGE_INPUT
              std::shared_ptr<detail::FileReader>(new detail::ImageFileReader(context, std::move(options))),
#endif
#ifdef WITH_PDF_INPUT
              std::shared_ptr<detail::FileReader>(new detail::PdfFileReader(context, std::move(options))),
#endif
          }))
    {
    }

    std::vector<process::api::Element> Reader::readFile(std::filesystem::path path) const
    {
        if (!std::filesystem::is_regular_file(path))
        {
            return {};
        }

        auto reader = internal->getFileReader(path);
        return reader.has_value()
                   ? (*reader)->readFile(path)
                   : std::vector<process::api::Element>{};
    }
}
