// SPDX-FileCopyrightText: (C) 2026 user4223 and (other) contributors to ticket-decoder <https://github.com/user4223/ticket-decoder>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "../include/ExecutionPipe.h"

#include "lib/process/detail/include/Queue.h"

#include "lib/infrastructure/include/Context.h"
#include "lib/infrastructure/include/Logging.h"

#include <atomic>
#include <vector>
#include <algorithm>
#include <thread>

namespace process::api
{

    class ExecutionPipe::Internal
    {
    public:
        std::atomic_bool terminated = false;
        std::atomic_bool started = false;
        std::atomic_int inFlight = 0;
        process::detail::Queue<Element> inputQueue;
        process::detail::Queue<Element> outputQueue;
        std::size_t threadCount;
        std::chrono::milliseconds dutyCycle;
        std::vector<std::thread> processors;
        PreparatorTransformer preparatorTransformer = DISABLED_PREPARATOR;
        DetectorTransformer detectorTransformer = DISABLED_DETECTOR;
        DecoderTransformer decoderTransformer = DISABLED_DECODER;
        InterpreterTransformer interpreterTransformer = DISABLED_INTERPRETER;

        Internal(std::size_t tc, std::chrono::milliseconds dc)
            : threadCount(tc == 0 ? std::thread::hardware_concurrency() : tc),
              dutyCycle(dc),
              processors()
        {
            if (threadCount == 0 || threadCount > 100)
            {
                throw new std::runtime_error("Thread count out of range: " + std::to_string(threadCount));
            }
        }

        ~Internal()
        {
            if (started)
            {
                if (!terminated)
                {
                    shutdown();
                }
                std::for_each(std::begin(processors), std::end(processors), [](auto &processor)
                              {
                                if (processor.joinable())
                                {
                                    processor.join();
                                } });
            }
        }

        void start()
        {
            for (int i = 0; i < threadCount; ++i)
            {
                processors.emplace_back(std::thread([this]()
                                                    {
                                while (!terminated)
                                {
                                    auto element = inputQueue.popOrWait(dutyCycle);
                                    if (terminated)
                                    {
                                        return;
                                    }
                                    if (element)
                                    {
                                        auto result = execute(std::move(*element));
                                        outputQueue.push(std::move(result));
                                    }
                                } }));
            }
            started = true;
        }

        void shutdown()
        {
            terminated = true;
        }

        Element execute(Element &&e)
        {
            auto element = std::move(e);

            if (element.image)
            {
                auto preparatorResult = preparatorTransformer(*element.image);
                if (preparatorResult)
                {
                    element.image.emplace(std::move(*preparatorResult));
                }
                auto detectorResult = detectorTransformer(*element.image);
                if (detectorResult)
                {
                    element.image.emplace(std::move(*detectorResult));
                }
                auto decoderResult = decoderTransformer(*element.image);
                if (decoderResult)
                {
                    element.barcode.emplace(std::move(*decoderResult));
                }
            }

            if (element.barcode)
            {
                auto interpreterResult = interpreterTransformer(*element.barcode);
                if (interpreterResult)
                {
                    element.content.emplace(std::move(*interpreterResult));
                }
            }

            return std::move(element);
        }
    };

    ExecutionPipe::ExecutionPipe(
        infrastructure::Context &context,
        std::size_t threadCount,
        std::chrono::milliseconds dutyCycle)
    {
        internal = std::make_shared<Internal>(threadCount, dutyCycle);
    }

    bool ExecutionPipe::empty() const
    {
        return internal->inFlight.load() == 0;
    }

    Element ExecutionPipe::execute(Element &&element)
    {
        return internal->execute(std::move(element));
    }

    ExecutionPipe &ExecutionPipe::startExecution()
    {
        if (internal->terminated)
        {
            throw std::runtime_error("Termination in progress, start of execution not possible anymore");
        }
        internal->start();
        return *this;
    }

    ExecutionPipe &ExecutionPipe::shutdownExecution()
    {
        internal->shutdown();
        return *this;
    }

    ExecutionPipe &ExecutionPipe::enqueue(Element &&element)
    {
        if (internal->terminated)
        {
            throw std::runtime_error("Termination in progress, enqueue not possible anymore");
        }
        if (!internal->started)
        {
            startExecution();
        }
        internal->inFlight++;
        internal->inputQueue.push(std::move(element));
        return *this;
    }

    ExecutionPipe &ExecutionPipe::enqueue(std::vector<Element> &&elements)
    {
        if (internal->terminated)
        {
            throw std::runtime_error("Termination in progress, enqueue not possible anymore");
        }
        if (!internal->started)
        {
            startExecution();
        }
        internal->inFlight += elements.size();
        std::for_each(std::begin(elements), std::end(elements), [this](auto &element)
                      { internal->inputQueue.push(std::move(element)); });
        return *this;
    }

    std::optional<Element> ExecutionPipe::dequeue(std::chrono::milliseconds timeout)
    {
        auto result = internal->outputQueue.popOrWait(timeout);
        if (result)
        {
            internal->inFlight--;
        }
        return result;
    }

    ExecutionPipe &ExecutionPipe::withPreparator(PreparatorTransformer transformer)
    {
        internal->preparatorTransformer = std::move(transformer);
        return *this;
    }

    ExecutionPipe &ExecutionPipe::withDetector(DetectorTransformer transformer)
    {
        internal->detectorTransformer = std::move(transformer);
        return *this;
    }

    ExecutionPipe &ExecutionPipe::withDecoder(DecoderTransformer transformer)
    {
        internal->decoderTransformer = std::move(transformer);
        return *this;
    }

    ExecutionPipe &ExecutionPipe::withInterpreter(InterpreterTransformer transformer)
    {
        internal->interpreterTransformer = std::move(transformer);
        return *this;
    }

    const ExecutionPipe::PreparatorTransformer ExecutionPipe::DISABLED_PREPARATOR = [](auto const &input)
    {
        return std::nullopt;
    };

    const ExecutionPipe::DetectorTransformer ExecutionPipe::DISABLED_DETECTOR = [](auto const &input)
    {
        return std::nullopt;
    };

    const ExecutionPipe::DecoderTransformer ExecutionPipe::DISABLED_DECODER = [](auto const &input)
    {
        return std::nullopt;
    };

    const ExecutionPipe::InterpreterTransformer ExecutionPipe::DISABLED_INTERPRETER = [](auto const &input)
    {
        return std::nullopt;
    };
}
