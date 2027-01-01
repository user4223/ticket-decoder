// SPDX-FileCopyrightText: (C) 2026 user4223 and (other) contributors to ticket-decoder <https://github.com/user4223/ticket-decoder>
// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "lib/infrastructure/include/ContextFwd.h"

#include "Element.h"
#include "Consumer.h"

#include <optional>
#include <functional>
#include <memory>
#include <chrono>

namespace process::api
{
    class ExecutionPipe : public Consumer
    {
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
            std::chrono::milliseconds dutyCycle = std::chrono::milliseconds(100));

        bool empty() const;

        /* Executes the given element synchronously.
         */
        Element execute(Element &&element);

        /* Starts asynchronous execution reading from supplier and writing to consumer.
         */
        ExecutionPipe &startExecution();

        /* Shuts asynchronous execution down.
         */
        ExecutionPipe &shutdownExecution();

        virtual Consumer &enqueue(Element &&element) override;

        virtual Consumer &enqueue(std::vector<Element> &&element) override;

        std::optional<Element> dequeue(std::chrono::milliseconds timeout = std::chrono::milliseconds(100));

        ExecutionPipe &withPreparator(PreparatorTransformer transformer);

        ExecutionPipe &withDetector(DetectorTransformer transformer);

        ExecutionPipe &withDecoder(DecoderTransformer transformer);

        ExecutionPipe &withInterpreter(InterpreterTransformer transformer);
    };
}
