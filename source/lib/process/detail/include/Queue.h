// SPDX-FileCopyrightText: (C) 2026 user4223 and (other) contributors to ticket-decoder <https://github.com/user4223/ticket-decoder>
// SPDX-License-Identifier: GPL-3.0-or-later

#include <mutex>
#include <queue>
#include <condition_variable>
#include <optional>

namespace process::detail {

    template <typename T>
    class Queue
    {
        typedef T value_type;

        bool canceled = false;
        std::queue<value_type> queue;
        std::mutex mutex;
        std::condition_variable condition;

        constexpr auto lockMe()
        {
            return std::unique_lock<std::mutex>(mutex);
        }

        constexpr std::optional<value_type> popUnlocked()
        {
            auto task(std::move(queue.front()));
            queue.pop();
            return std::make_optional(std::move(task));
        }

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

            return popUnlocked();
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

            return popUnlocked();
        }
    };
}
