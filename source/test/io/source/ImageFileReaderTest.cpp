// SPDX-FileCopyrightText: (C) 2022 user4223 and (other) contributors to ticket-decoder <https://github.com/user4223/ticket-decoder>
// SPDX-License-Identifier: GPL-3.0-or-later

#include <gtest/gtest.h>
#include <gmock/gmock.h>

#include <fstream>

#include "test/support/include/TestSupport.h"
#include "test/support/include/TempPath.h"

#include "lib/input/detail/image/include/ImageFileReader.h"

namespace input::detail
{
    static auto const x = 1050;
    static auto const y = 1485;

    TEST(ImageFileReader, readFileInvalidThrows)
    {
        auto const tempPath = ::test::support::TempPath(false);
        auto const pdfPath = tempPath.get() / "invalid.png";
        {
            auto output = std::ofstream(pdfPath, std::ios::binary);
            output << "not a PNG";
        }
        auto reader = ImageFileReader(::test::support::getContext(), {});

        EXPECT_THROW(reader.readFile(pdfPath), std::runtime_error);
    }

    TEST(ImageFileReader, readFileJpg)
    {
        auto reader = ImageFileReader(::test::support::getContext());
        auto const path = ::test::support::get().getIOPath() / "minimal.jpg";
        auto const elements = reader.readFile(path);
        ASSERT_EQ(1, elements.size());

        EXPECT_EQ(path.string(), elements[0].getIdent().annotation);
        EXPECT_EQ(path, elements[0].getIdent().path);
        EXPECT_FALSE(elements[0].getIdent().position);

        auto const &image = elements[0].getImage();
        EXPECT_EQ(x, image.columns);
        EXPECT_EQ(y, image.lines);
        EXPECT_EQ(0, image.value(x / 2, 100));       // black
        EXPECT_EQ(76, image.value(100, y / 2));      // red
        EXPECT_EQ(255, image.value(x / 2, y / 2));   // white
        EXPECT_EQ(29, image.value(x - 100, y / 2));  // blue
        EXPECT_EQ(150, image.value(x / 2, y - 100)); // green
    }

    TEST(ImageFileReader, readFilePng)
    {
        auto reader = ImageFileReader(::test::support::getContext());
        auto const path = ::test::support::get().getIOPath() / "minimal.png";
        auto const elements = reader.readFile(path);
        ASSERT_EQ(1, elements.size());

        EXPECT_EQ(path.string(), elements[0].getIdent().annotation);
        EXPECT_EQ(path, elements[0].getIdent().path);
        EXPECT_FALSE(elements[0].getIdent().position);

        auto const &image = elements[0].getImage();
        EXPECT_EQ(x, image.columns);
        EXPECT_EQ(y, image.lines);
        EXPECT_EQ(0, image.value(x / 2, 100));       // black
        EXPECT_EQ(76, image.value(100, y / 2));      // red
        EXPECT_EQ(255, image.value(x / 2, y / 2));   // white
        EXPECT_EQ(29, image.value(x - 100, y / 2));  // blue
        EXPECT_EQ(149, image.value(x / 2, y - 100)); // green
    }
}
