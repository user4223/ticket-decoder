// SPDX-FileCopyrightText: (C) 2026 user4223 and (other) contributors to ticket-decoder <https://github.com/user4223/ticket-decoder>
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <lib/infrastructure/include/ContextFwd.h>

#include <string>
#include <vector>
#include <optional>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <memory>
#include <chrono>

namespace api
{
    struct Ident
    {
        std::string annotation;
        std::optional<std::filesystem::path> path;
    };

    struct ImageBytes
    {
        std::size_t columns;
        std::size_t lines;
        std::size_t feed;
        std::vector<std::uint8_t> bytes;
    };

    struct BarcodeBytes
    {
        std::vector<std::uint8_t> bytes;
    };

    struct Content
    {
        std::string json;
    };

    class Element
    {
        Ident ident;
        std::optional<ImageBytes> image;
        std::optional<BarcodeBytes> decoded;
        std::optional<Content> content;

        friend class ExecutionPipe;

    public:
        Element(BarcodeBytes &&barcodeBytes, std::string annotation);

        Element(ImageBytes &&imageBytes, std::string annotation);

        Element(ImageBytes &&imageBytes, std::filesystem::path path);

        std::optional<Content> get() const;
    };

    class ExecutionPipe {

        struct Internal;
        std::shared_ptr<Internal> internal;

        using PreparatorTransformer = std::function<std::optional<ImageBytes>(ImageBytes const &image)>;
        using DetectorTransformer = std::function<std::optional<ImageBytes>(ImageBytes const &image)>;
        using DecoderTransformer = std::function<std::optional<BarcodeBytes>(ImageBytes const &image)>;
        using InterpreterTransformer = std::function<std::optional<Content>(BarcodeBytes const &barcode)>;

    public:
        static const PreparatorTransformer DISABLED_PREPARATOR;
        static const DetectorTransformer DISABLED_DETECTOR;
        static const DecoderTransformer DISABLED_DECODER;
        static const InterpreterTransformer DISABLED_INTERPRETER;

        ExecutionPipe(
            infrastructure::Context &context,
            std::size_t threadCount = 0, // 0 means no of possible cores
            std::chrono::milliseconds dutyCycle = std::chrono::milliseconds(500));

        /* Executes the given element synchronously.
         */
        Element execute(Element &&element);

        /* Starts asynchronous execution reading from supplier and writing to consumer.
         */
        ExecutionPipe &startExecution();

        /* Shuts asynchronous execution down.
         */
        ExecutionPipe &shutdownExecution();

        ExecutionPipe &enqueue(Element &&element);

        std::optional<Element> dequeue(std::chrono::milliseconds timeout);

        ExecutionPipe &withPreparator(PreparatorTransformer transformer);

        ExecutionPipe &withDetector(DetectorTransformer transformer);

        ExecutionPipe &withDecoder(DecoderTransformer transformer);

        ExecutionPipe &withInterpreter(InterpreterTransformer transformer);
    };
}
