// SPDX-FileCopyrightText: (C) 2026 user4223 and (other) contributors to ticket-decoder <https://github.com/user4223/ticket-decoder>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "../include/ExecutionPipe.h"
#include "../include/Queue.h"

#include "lib/infrastructure/include/Context.h"
#include "lib/infrastructure/include/Logging.h"

#include <future>
#include <atomic>
#include <vector>
#include <algorithm>

namespace api
{

    Element::Element(BarcodeBytes &&barcodeBytes, std::string annotation)
        : annotation(std::move(annotation)),
          image(std::nullopt),
          path(std::nullopt),
          decoded(std::move(barcodeBytes))
    {
    }

    Element::Element(ImageBytes &&imageBytes, std::string annotation)
        : annotation(std::move(annotation)),
          image(std::move(imageBytes)),
          path(std::nullopt),
          decoded(std::nullopt)
    {
    }

    Element::Element(ImageBytes &&imageBytes, std::filesystem::path p)
        : annotation(p.string()),
          image(std::move(imageBytes)),
          path(std::move(p)),
          decoded(std::nullopt)
    {
    }

    std::optional<Content> Element::get() const
    {
        return content;
    }

    class ExecutionPipe::Internal
    {
        std::atomic_bool terminated = false;
        std::atomic_bool started = false;

    public:
        Queue<Element> inputQueue;
        Queue<Element> outputQueue;
        std::size_t threadCount;
        std::chrono::milliseconds dutyCycle;
        Executor executor;
        std::vector<std::future<void>> processors;
        PreparatorTransformer preparatorTransformer = [](auto const &input)
        { return std::nullopt; };
        DetectorTransformer detectorTransformer = [](auto const &input)
        { return std::nullopt; };
        DecoderTransformer decoderTransformer = [](auto const &input)
        { return std::nullopt; };
        InterpreterTransformer interpreterTransformer = [](auto const &input)
        { return std::nullopt; };

        Internal(std::size_t tc, std::chrono::milliseconds dc, Executor e)
            : threadCount(tc),
              dutyCycle(dc),
              executor(std::move(e)),
              processors(threadCount)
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
                if (terminated)
                {
                    shutdown();
                }
                std::for_each(std::begin(processors), std::end(processors), [](auto &processor)
                              { processor.wait(); });
            }
        }

        void start()
        {
            std::generate(std::begin(processors), std::end(processors), [&]()
                          { return std::async(std::launch::async, [&terminated = this->terminated,
                                                                   &inputQueue = this->inputQueue,
                                                                   &outputQueue = this->outputQueue,
                                                                   dutyCycle = this->dutyCycle,
                                                                   executor = this->executor]
                                              {
                                       if (terminated) { return; }
                                       auto element = inputQueue.popOrWait(dutyCycle);
                                       if (element) { outputQueue.push(executor(std::move(*element))); }; }); });
            started = true;
        }

        void shutdown()
        {
            terminated = true;
        }
    };

    ExecutionPipe::ExecutionPipe(
        infrastructure::Context &context,
        std::size_t threadCount,
        std::chrono::milliseconds dutyCycle)
    {
        internal = std::make_shared<Internal>(threadCount, dutyCycle, [this](auto &&element)
                                              { return execute(std::move(element)); });
    }

    Element ExecutionPipe::execute(Element &&e)
    {
        auto element = std::move(e);

        if (element.image)
        {
            auto preparatorResult = internal->preparatorTransformer(*element.image);
            if (preparatorResult)
            {
                element.image.emplace(std::move(*preparatorResult));
            }
            auto detectorResult = internal->detectorTransformer(*element.image);
            if (detectorResult)
            {
                element.image.emplace(std::move(*detectorResult));
            }
            auto decoderResult = internal->decoderTransformer(*element.image);
            if (decoderResult)
            {
                element.decoded.emplace(std::move(*decoderResult));
            }
        }

        if (element.decoded)
        {
            auto interpreterResult = internal->interpreterTransformer(*element.decoded);
            if (interpreterResult)
            {
                element.content.emplace(std::move(*interpreterResult));
            }
        }

        return std::move(element);
    }

    ExecutionPipe &ExecutionPipe::startExecution()
    {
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
        internal->inputQueue.push(std::move(element));
        return *this;
    }

    std::optional<Element> ExecutionPipe::dequeue(std::chrono::milliseconds timeout)
    {
        return internal->outputQueue.popOrWait(timeout);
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
}
