// SPDX-FileCopyrightText: (C) 2022 user4223 and (other) contributors to ticket-decoder <https://github.com/user4223/ticket-decoder>
// SPDX-License-Identifier: GPL-3.0-or-later

#ifdef WITH_PDF_INPUT

#include <gtest/gtest.h>
#include <gmock/gmock.h>

#include <fstream>

#include "test/support/include/TestSupport.h"
#include "test/support/include/TempPath.h"

#include "lib/input/detail/pdf/include/PdfReader.h"

namespace input::detail
{
    static auto const x = 2480; // 300 dpi -> change when you change dpi values
    static auto const y = 3508;

    TEST(PdfReader, readColoredPdf)
    {
        auto &testSupport = ::test::support::get();
        auto reader = PdfReader(testSupport.getContext(), api::LoadOptions{300, {}, false});
        auto const real = reader.read(testSupport.getIOPath() / "minimal.pdf").getImage();

        EXPECT_EQ(x, real.size().width);
        EXPECT_EQ(y, real.size().height);
        EXPECT_EQ(4, real.channels());
        EXPECT_EQ(cv::Vec4b(0, 0, 0, 255), real.at<cv::Vec4b>(100, x / 2));         // black
        EXPECT_EQ(cv::Vec4b(0, 0, 255, 255), real.at<cv::Vec4b>(y / 2, 100));       // red
        EXPECT_EQ(cv::Vec4b(255, 255, 255, 255), real.at<cv::Vec4b>(y / 2, x / 2)); // white
        EXPECT_EQ(cv::Vec4b(255, 0, 0, 255), real.at<cv::Vec4b>(y / 2, x - 100));   // blue
        EXPECT_EQ(cv::Vec4b(0, 255, 0, 255), real.at<cv::Vec4b>(y - 100, x / 2));   // green
    }

    TEST(PdfReader, readGrayPdf)
    {
        auto &testSupport = ::test::support::get();
        auto reader = PdfReader(testSupport.getContext(), {});
        auto const real = reader.read(testSupport.getIOPath() / "minimal.pdf").getImage();

        EXPECT_EQ(x, real.size().width);
        EXPECT_EQ(y, real.size().height);
        EXPECT_EQ(1, real.channels());
        EXPECT_EQ(0, real.at<std::uint8_t>(100, x / 2));       // black
        EXPECT_EQ(77, real.at<std::uint8_t>(y / 2, 100));      // red
        EXPECT_EQ(255, real.at<std::uint8_t>(y / 2, x / 2));   // white
        EXPECT_EQ(28, real.at<std::uint8_t>(y / 2, x - 100));  // blue
        EXPECT_EQ(150, real.at<std::uint8_t>(y - 100, x / 2)); // green
    }

    TEST(PdfReader, readMultiPagePdf)
    {
        auto &testSupport = ::test::support::get();
        auto reader = PdfReader(testSupport.getContext(), {300, {}, false});
        auto result = reader.read(testSupport.getIOPath() / "two-page.pdf");
        EXPECT_TRUE(result.isMultiPart());
        EXPECT_EQ(2, result.getImages().size());

        auto const first = result.getImages()[0];
        EXPECT_EQ(cv::Vec4b(0, 0, 0, 255), first.at<cv::Vec4b>(100, x / 2));         // black
        EXPECT_EQ(cv::Vec4b(0, 0, 255, 255), first.at<cv::Vec4b>(y / 2, 100));       // red
        EXPECT_EQ(cv::Vec4b(255, 255, 255, 255), first.at<cv::Vec4b>(y / 2, x / 2)); // white
        EXPECT_EQ(cv::Vec4b(255, 0, 0, 255), first.at<cv::Vec4b>(y / 2, x - 100));   // blue
        EXPECT_EQ(cv::Vec4b(0, 255, 0, 255), first.at<cv::Vec4b>(y - 100, x / 2));   // green

        auto const second = result.getImages()[1];
        EXPECT_EQ(cv::Vec4b(0, 255, 0, 255), second.at<cv::Vec4b>(100, x / 2));       // green
        EXPECT_EQ(cv::Vec4b(0, 0, 255, 255), second.at<cv::Vec4b>(y / 2, 100));       // red
        EXPECT_EQ(cv::Vec4b(255, 255, 255, 255), second.at<cv::Vec4b>(y / 2, x / 2)); // white
        EXPECT_EQ(cv::Vec4b(255, 0, 0, 255), second.at<cv::Vec4b>(y / 2, x - 100));   // blue
        EXPECT_EQ(cv::Vec4b(0, 0, 0, 255), second.at<cv::Vec4b>(y - 100, x / 2));     // black
    }

    TEST(PdfReader, readInvalidPdfThrows)
    {
        auto &testSupport = ::test::support::get();
        auto const tempPath = ::test::support::TempPath(false);
        auto const pdfPath = tempPath.get() / "invalid.pdf";
        {
            auto output = std::ofstream(pdfPath, std::ios::binary);
            output << "not a PDF";
        }
        auto reader = PdfReader(testSupport.getContext(), {});

        EXPECT_THROW(reader.read(pdfPath), std::runtime_error);
    }

    TEST(PdfReader, singlePageNoSelection)
    {
        EXPECT_EQ(std::vector<unsigned int>({0}), PdfReader::selectedPages({}, 1));
    }

    TEST(PdfReader, multiplePagesNoSelection)
    {
        EXPECT_EQ(std::vector<unsigned int>({0, 1, 2, 3, 4}), PdfReader::selectedPages({}, 5));
    }

    TEST(PdfReader, noPagesNoSelection)
    {
        EXPECT_TRUE(PdfReader::selectedPages({}, 0).empty());
    }

    TEST(PdfReader, singlePageSingleSelection)
    {
        EXPECT_EQ(std::vector<unsigned int>({0}), PdfReader::selectedPages({0}, 1));
        EXPECT_EQ(std::vector<unsigned int>({}), PdfReader::selectedPages({1}, 1));
        EXPECT_EQ(std::vector<unsigned int>({}), PdfReader::selectedPages({(unsigned int)-1}, 1));
    }

    TEST(PdfReader, multiplePagesSingleSelection)
    {
        EXPECT_EQ(std::vector<unsigned int>({0}), PdfReader::selectedPages({0}, 5));
        EXPECT_EQ(std::vector<unsigned int>({2}), PdfReader::selectedPages({2}, 5));
        EXPECT_EQ(std::vector<unsigned int>({4}), PdfReader::selectedPages({4}, 5));
        EXPECT_EQ(std::vector<unsigned int>({}), PdfReader::selectedPages({5}, 5));
    }

    TEST(PdfReader, noPagesSingleSelection)
    {
        EXPECT_EQ(std::vector<unsigned int>({}), PdfReader::selectedPages({0}, 0));
        EXPECT_EQ(std::vector<unsigned int>({}), PdfReader::selectedPages({1}, 0));
        EXPECT_EQ(std::vector<unsigned int>({}), PdfReader::selectedPages({23}, 0));
    }

    TEST(PdfReader, multiplePagesMultipleSelections)
    {
        EXPECT_EQ(std::vector<unsigned int>({0, 2, 4}), PdfReader::selectedPages({0, 2, 4}, 5));
        EXPECT_EQ(std::vector<unsigned int>({0, 1}), PdfReader::selectedPages({0, 1}, 2));
        EXPECT_EQ(std::vector<unsigned int>({1, 3}), PdfReader::selectedPages({1, 3, 5}, 5));
        EXPECT_EQ(std::vector<unsigned int>({0, 1, 2, 3, 4}), PdfReader::selectedPages({0, 1, 2, 3, 4}, 5));
    }

    TEST(PdfReader, readFilePdf)
    {
        auto reader = PdfReader(::test::support::getContext());
        auto const path = ::test::support::get().getIOPath() / "minimal.pdf";
        auto const elements = reader.readFile(path);
        ASSERT_EQ(1, elements.size());

        EXPECT_EQ(path.string(), elements[0].getIdent().annotation);
        EXPECT_EQ(path, elements[0].getIdent().path);
        EXPECT_EQ(0, elements[0].getIdent().position.value());

        auto const &image = elements[0].getImage();
        EXPECT_EQ(x, image.columns);
        EXPECT_EQ(y, image.lines);
        EXPECT_EQ(0, image.value(x / 2, 100));       // black
        EXPECT_EQ(77, image.value(100, y / 2));      // red
        EXPECT_EQ(255, image.value(x / 2, y / 2));   // white
        EXPECT_EQ(28, image.value(x - 100, y / 2));  // blue
        EXPECT_EQ(150, image.value(x / 2, y - 100)); // green
    }
}
#endif
