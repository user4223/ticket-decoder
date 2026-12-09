// SPDX-FileCopyrightText: (C) 2026 user4223 and (other) contributors to ticket-decoder <https://github.com/user4223/ticket-decoder>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "lib/api/include/ExecutionPipe.h"

#include "test/support/include/TestSupport.h"

#include <gtest/gtest.h>

#include <thread>

namespace api
{

    static auto testPreparator = [](auto const &input)
    { return std::make_optional(ImageBytes{1, 1, 1, std::vector<std::uint8_t>{static_cast<std::uint8_t>(input.bytes.at(0) + 1u)}}); };

    static auto testDetector = [](auto const &input)
    { return std::make_optional(ImageBytes{1, 1, 1, std::vector<std::uint8_t>{static_cast<std::uint8_t>(input.bytes.at(0) + 1u)}}); };

    static auto testDecoder = [](auto const &input)
    { return std::make_optional(BarcodeBytes{std::vector<std::uint8_t>{static_cast<std::uint8_t>(input.bytes.at(0) + 1u)}}); };

    static auto testInterpreter = [](auto const &input)
    { return std::make_optional(Content{std::string(1, input.bytes.at(0) + '0')}); };

    TEST(ExecutionPipe, fullSynchronousChain)
    {
        auto const result = ExecutionPipe(::test::support::getContext())
                                .withPreparator(testPreparator)
                                .withDetector(testDetector)
                                .withDecoder(testDecoder)
                                .withInterpreter(testInterpreter)
                                .execute(Element(ImageBytes{1, 1, 1, std::vector<std::uint8_t>{0}}, std::string("test")));

        EXPECT_TRUE(result.get());
        EXPECT_EQ(result.get()->json, "3");
    }

    TEST(ExecutionPipe, minimalSynchronousChain)
    {
        auto const result = ExecutionPipe(::test::support::getContext())
                                .withDecoder(testDecoder)
                                .withInterpreter(testInterpreter)
                                .execute(Element(ImageBytes{1, 1, 1, std::vector<std::uint8_t>{0}}, std::string("test")));

        EXPECT_TRUE(result.get());
        EXPECT_EQ(result.get()->json, "1");
    }

    TEST(ExecutionPipe, emptyAsynchronousChain)
    {
        auto result = ExecutionPipe(::test::support::getContext())
                          .withDecoder(testDecoder)
                          .withInterpreter(testInterpreter)
                          .startExecution()
                          .shutdownExecution()
                          .dequeue(std::chrono::milliseconds(5));
        EXPECT_FALSE(result);
    }

    TEST(ExecutionPipe, minimalAsynchronousChain)
    {
        auto result = ExecutionPipe(::test::support::getContext(), 1)
                          .withDecoder(testDecoder)
                          .withInterpreter(testInterpreter)
                          .startExecution()
                          .enqueue(Element(ImageBytes{1, 1, 1, std::vector<std::uint8_t>{0}}, std::string("test")))
                          .dequeue(std::chrono::milliseconds(500));

        EXPECT_TRUE(result);
        EXPECT_EQ(result->get()->json, "1");
    }

    TEST(ExecutionPipe, fullAsynchronousChain)
    {
        auto result = ExecutionPipe(::test::support::getContext(), 1)
                          .withPreparator(testPreparator)
                          .withDetector(testDetector)
                          .withDecoder(testDecoder)
                          .withInterpreter(testInterpreter)
                          .startExecution()
                          .enqueue(Element(ImageBytes{1, 1, 1, std::vector<std::uint8_t>{0}}, std::string("test")))
                          .dequeue(std::chrono::milliseconds(500));

        EXPECT_TRUE(result);
        EXPECT_EQ(result->get()->json, "3");
    }
}
