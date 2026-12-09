// SPDX-FileCopyrightText: (C) 2026 user4223 and (other) contributors to ticket-decoder <https://github.com/user4223/ticket-decoder>
// SPDX-License-Identifier: GPL-3.0-or-later

#include "../include/ExecutionPipe.h"

#include "lib/infrastructure/include/Context.h"
#include "lib/infrastructure/include/Logging.h"

#include <mutex>
#include <future>
#include <atomic>
#include <condition_variable>

namespace api {

    template <typename T>
    class Queue
    {
        typedef T value_type;

        bool canceled = false;
        std::queue<value_type> queue;
        mutable std::mutex mutex;
        std::condition_variable condition;

        auto lockMe() const { return std::unique_lock<std::mutex>(mutex); }

    public:
        ~Queue()
        {
            {
                auto lock = lockMe();
                canceled = true;
                condition.notify_all();
            }
            while (pop())
            {
            }
        }

        void push(value_type &&item)
        {
            auto lock = lockMe();
            if (canceled)
            {
                throw std::logic_error("Queue already canceled");
            }

            queue.emplace(std::move(item));
            condition.notify_one();
        }

        std::optional<value_type> pop()
        {
            auto lock = lockMe();
            if (queue.empty())
            {
                return std::nullopt;
            }

            auto task(std::move(queue.front()));
            queue.pop();
            return std::make_optional(std::move(task));
        }

        template <typename DurationType = std::chrono::seconds>
        std::optional<value_type> popOrWait(DurationType duration = std::chrono::seconds(8736))
        {
            auto lock = lockMe();
            if (queue.empty())
            {
                condition.wait_for(lock, duration, [this]
                                   { return canceled || !queue.empty(); });

                if (queue.empty())
                {
                    return std::nullopt;
                }
            }

            auto task(std::move(queue.front()));
            queue.pop();
            return std::make_optional(std::move(task));
        }
    };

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
        std::function<Element(Element &&e)> executor;
        std::atomic_bool terminate = false;
        Queue<Element> inputQueue;
        Queue<Element> outputQueue;
        std::future<void> supplierPoller;
        std::future<void> processor;
        std::future<void> consumerPusher;

    public:
        Supplier supplier;
        PreparatorTransformer preparatorTransformer = [](auto const& input) { return std::nullopt; };
        DetectorTransformer detectorTransformer = [](auto const& input) { return std::nullopt; };
        DecoderTransformer decoderTransformer = [](auto const& input) { return std::nullopt; };
        InterpreterTransformer interpreterTransformer = [](auto const& input) { return std::nullopt; };
        Consumer consumer = [](auto&& input) {};

        Internal(std::function<Element(Element &&e)> e) : executor(e) {}

        void start()
        {
            supplierPoller = std::async(std::launch::async, [&terminate = this->terminate, supplier = this->supplier, &inputQueue = this->inputQueue]()
                                        {
                                            if (terminate)
                                            {
                                                return;
                                            }

                                            auto element = supplier();
                                            if (element)
                                            {
                                                inputQueue.push(std::move(*element));
                                            } });

            processor = std::async(std::launch::async, [&terminate = this->terminate, &inputQueue = this->inputQueue, &executor = this->executor, &outputQueue = this->outputQueue]
                                   {
                                       if (terminate)
                                       {
                                           return;
                                       }

                                       auto element = inputQueue.popOrWait(std::chrono::seconds(1));
                                       if (element)
                                       {
                                            outputQueue.push(std::move(executor(std::move(*element))));
                                       } });
            consumerPusher = std::async(std::launch::async, [&terminate = this->terminate, &outputQueue = this->outputQueue, consumer = this->consumer]
                                        {
                                            if (terminate)
                                            {
                                                return;
                                            }

                                            auto element = outputQueue.popOrWait(std::chrono::seconds(1));
                                            if (element) {
                                                consumer(std::move(*element));
                                            } });
        }

        void shutdown()
        {
            terminate = true;
        }
    };

    ExecutionPipe::ExecutionPipe(infrastructure::Context &context)
        : internal(std::make_shared<Internal>(std::bind(&ExecutionPipe::execute, this, std::placeholders::_1)))
    {
    }

    ExecutionPipe::~ExecutionPipe()
    {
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

    void ExecutionPipe::startExecution()
    {
        internal->start();
    }

    void ExecutionPipe::shutdownExecution()
    {
        internal->shutdown();
    }

    ExecutionPipe &ExecutionPipe::withSupplier(Supplier supplier)
    {
        internal->supplier = std::move(supplier);
        return *this;
    }

    ExecutionPipe &ExecutionPipe::withConsumer(Consumer consumer)
    {
        internal->consumer = std::move(consumer);
        return *this;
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
