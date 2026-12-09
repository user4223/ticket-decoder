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

    static auto addTo(std::vector<Element> &results)
    {
        return [&results](auto const &input)
        { results.emplace_back(std::move(input)); };
    }

    static auto removeFrom(std::vector<Element> &results)
    {
        return [&results]()
        {
            if (results.empty())
            {
                return std::optional<Element>();
            }
            auto element = std::move(results.back());
            results.pop_back();
            return std::make_optional(element);
        };
    }

    TEST(ExecutionPipe, fullSynchronousChain)
    {
        auto &testSupport = ::test::support::get();
        auto const result = ExecutionPipe(testSupport.getContext())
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
        auto &testSupport = ::test::support::get();
        auto const result = ExecutionPipe(testSupport.getContext())
                                .withDecoder(testDecoder)
                                .withInterpreter(testInterpreter)
                                .execute(Element(ImageBytes{1, 1, 1, std::vector<std::uint8_t>{0}}, std::string("test")));

        EXPECT_TRUE(result.get());
        EXPECT_EQ(result.get()->json, "1");
    }

    TEST(ExecutionPipe, emptyAsynchronousChain)
    {
        auto &testSupport = ::test::support::get();
        auto pipe = ExecutionPipe(testSupport.getContext())
                        .withDecoder(testDecoder)
                        .withInterpreter(testInterpreter);
        pipe.startExecution();
        pipe.shutdownExecution();
    }

    TEST(ExecutionPipe, minimalAsynchronousChain)
    {
        auto input = std::vector<Element>{Element(ImageBytes{1, 1, 1, std::vector<std::uint8_t>{0}}, std::string("test"))};
        auto result = std::vector<Element>();
        auto pipe = ExecutionPipe(::test::support::get().getContext())
                        .withDecoder(testDecoder)
                        .withInterpreter(testInterpreter)
                        .withSupplier(removeFrom(input))
                        .withConsumer(addTo(result));
        pipe.startExecution();
        for (auto i = 0; result.empty(); i++)
        {
            if (i >= 10)
            {
                FAIL();
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(500));
        }
        pipe.shutdownExecution();
        EXPECT_EQ(input.size(), 0);
        EXPECT_EQ(result.size(), 1);
        EXPECT_EQ(result[0].get()->json, "1");
    }
}
