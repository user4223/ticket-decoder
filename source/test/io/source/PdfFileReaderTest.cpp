// SPDX-FileCopyrightText: (C) 2022 user4223 and (other) contributors to ticket-decoder <https://github.com/user4223/ticket-decoder>
// SPDX-License-Identifier: GPL-3.0-or-later

#ifdef WITH_PDF_INPUT

#include <gtest/gtest.h>
#include <gmock/gmock.h>

#include <fstream>

#include "test/support/include/TestSupport.h"
#include "test/support/include/TempPath.h"

#include "lib/input/detail/pdf/include/PdfFileReader.h"

namespace input::detail
{
    static auto const x = 2480; // 300 dpi -> change when you change dpi values
    static auto const y = 3508;

    TEST(PdfFileReader, readFileInvalidThrows)
    {
        auto const tempPath = ::test::support::TempPath(false);
        auto const pdfPath = tempPath.get() / "invalid.pdf";
        {
            auto output = std::ofstream(pdfPath, std::ios::binary);
            output << "not a PDF";
        }
        auto reader = PdfFileReader(::test::support::getContext(), {});

        EXPECT_THROW(reader.readFile(pdfPath), std::runtime_error);
    }

    TEST(PdfFileReader, singlePageNoSelection)
    {
        EXPECT_EQ(std::vector<unsigned int>({0}), PdfFileReader::selectedPages({}, 1));
    }

    TEST(PdfFileReader, multiplePagesNoSelection)
    {
        EXPECT_EQ(std::vector<unsigned int>({0, 1, 2, 3, 4}), PdfFileReader::selectedPages({}, 5));
    }

    TEST(PdfFileReader, noPagesNoSelection)
    {
        EXPECT_TRUE(PdfFileReader::selectedPages({}, 0).empty());
    }

    TEST(PdfFileReader, singlePageSingleSelection)
    {
        EXPECT_EQ(std::vector<unsigned int>({0}), PdfFileReader::selectedPages({0}, 1));
        EXPECT_EQ(std::vector<unsigned int>({}), PdfFileReader::selectedPages({1}, 1));
        EXPECT_EQ(std::vector<unsigned int>({}), PdfFileReader::selectedPages({(unsigned int)-1}, 1));
    }

    TEST(PdfFileReader, multiplePagesSingleSelection)
    {
        EXPECT_EQ(std::vector<unsigned int>({0}), PdfFileReader::selectedPages({0}, 5));
        EXPECT_EQ(std::vector<unsigned int>({2}), PdfFileReader::selectedPages({2}, 5));
        EXPECT_EQ(std::vector<unsigned int>({4}), PdfFileReader::selectedPages({4}, 5));
        EXPECT_EQ(std::vector<unsigned int>({}), PdfFileReader::selectedPages({5}, 5));
    }

    TEST(PdfFileReader, noPagesSingleSelection)
    {
        EXPECT_EQ(std::vector<unsigned int>({}), PdfFileReader::selectedPages({0}, 0));
        EXPECT_EQ(std::vector<unsigned int>({}), PdfFileReader::selectedPages({1}, 0));
        EXPECT_EQ(std::vector<unsigned int>({}), PdfFileReader::selectedPages({23}, 0));
    }

    TEST(PdfFileReader, multiplePagesMultipleSelections)
    {
        EXPECT_EQ(std::vector<unsigned int>({0, 2, 4}), PdfFileReader::selectedPages({0, 2, 4}, 5));
        EXPECT_EQ(std::vector<unsigned int>({0, 1}), PdfFileReader::selectedPages({0, 1}, 2));
        EXPECT_EQ(std::vector<unsigned int>({1, 3}), PdfFileReader::selectedPages({1, 3, 5}, 5));
        EXPECT_EQ(std::vector<unsigned int>({0, 1, 2, 3, 4}), PdfFileReader::selectedPages({0, 1, 2, 3, 4}, 5));
    }

    TEST(PdfFileReader, readFilePdf)
    {
        auto reader = PdfFileReader(::test::support::getContext());
        auto const path = ::test::support::get().getIOPath() / "minimal.pdf";
        auto const elements = reader.readFile(path);
        ASSERT_EQ(1, elements.size());

        EXPECT_EQ(path.string(), elements[0].getIdent().annotation);
        EXPECT_EQ(path, elements[0].getIdent().path);
        EXPECT_FALSE(elements[0].getIdent().position);

        auto const &image = elements.at(0).getImage();
        EXPECT_EQ(x, image.columns);
        EXPECT_EQ(y, image.lines);
        EXPECT_EQ(0, image.value(x / 2, 100));       // black
        EXPECT_EQ(77, image.value(100, y / 2));      // red
        EXPECT_EQ(255, image.value(x / 2, y / 2));   // white
        EXPECT_EQ(28, image.value(x - 100, y / 2));  // blue
        EXPECT_EQ(150, image.value(x / 2, y - 100)); // green
    }

    TEST(PdfFileReader, readFileMultiPagePdf)
    {
        auto reader = PdfFileReader(::test::support::getContext());
        auto const path = ::test::support::get().getIOPath() / "two-page.pdf";
        auto const elements = reader.readFile(path);
        ASSERT_EQ(2, elements.size());

        auto const &first = elements.at(0).getImage();
        EXPECT_EQ(0, first.value(x / 2, 100));       // black
        EXPECT_EQ(77, first.value(100, y / 2));      // red
        EXPECT_EQ(255, first.value(x / 2, y / 2));   // white
        EXPECT_EQ(28, first.value(x - 100, y / 2));  // blue
        EXPECT_EQ(150, first.value(x / 2, y - 100)); // green

        auto const &second = elements.at(1).getImage();
        EXPECT_EQ(150, second.value(x / 2, 100));    // green
        EXPECT_EQ(77, second.value(100, y / 2));     // red
        EXPECT_EQ(255, second.value(x / 2, y / 2));  // white
        EXPECT_EQ(28, second.value(x - 100, y / 2)); // blue
        EXPECT_EQ(0, second.value(x / 2, y - 100));  // black
    }
}
#endif
