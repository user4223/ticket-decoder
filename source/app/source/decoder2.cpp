// SPDX-FileCopyrightText: (C) 2026 user4223 and (other) contributors to ticket-decoder <https://github.com/user4223/ticket-decoder>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "lib/infrastructure/include/Context.h"

#include "lib/utility/include/FileSystem.h"

#include "lib/api/include/Version.h"
#include "lib/api/include/DecoderFacade.h"

#include <tclap/CmdLine.h>

#include <ostream>

int main(int argc, char **argv)
{
    auto cmd = TCLAP::CmdLine("ticket-decoder", ' ', TICKET_DECODER_VERSION);
    auto const inputPathArg = TCLAP::ValueArg<std::filesystem::path>(
        "i", "input-path",
        "Path to input file or directory containing aztec codes to process",
        false, "images", "File or directory path [pdf, png, jpeg]", cmd);

    try
    {
        cmd.parse(argc, argv);
    }
    catch (TCLAP::ArgException const &e)
    {
        std::cerr << e.what() << std::endl
                  << cmd.getOutput();
        return -1;
    }

    auto context = infrastructure::Context(infrastructure::LoggerFactory::create(false, true));
    auto decoderFacade = api::DecoderFacade::create(context)
                             .withFailOnDecoderError(false)
                             .withFailOnInterpreterError(false)
                             .withJsonIndent(-1)
                             .build();

    auto [files, elements, decoded] = decoderFacade.decodeToJson(inputPathArg.getValue(), [](auto element)
        { std::cout << element.getContent().toString() << std::endl; });

    std::cout << "files: " << files << ", elements: " << elements << ", decoded: " << decoded << std::endl;
    return 0;
}
