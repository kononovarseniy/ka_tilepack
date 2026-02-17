#pragma once

#include <concepts>
#include <cstddef>
#include <thread>
#include <utility>
#include <vector>

#include <gsl/util>

#include <ka/tilepack/core/MPMCBoundedQueue.hpp>

namespace ka
{

template <typename T, std::size_t HardLimit>
class TaskPool final
{
public:
    TaskPool(const size_t queue_size, const size_t thread_count, std::invocable<T &> auto visitor)
        : workers_ {}
        , storage_ { queue_size }
        , free_queue_ { make_free_items(storage_) }
        , used_queue_ { free_queue_.size() }
    {
        workers_.reserve(thread_count);
        for (std::size_t i = 0; i < thread_count; ++i)
        {
            workers_.emplace_back(
                [this, visitor]
                {
                    while (take(visitor))
                        ;
                });
        }
    }

    ~TaskPool() noexcept
    {
        for (std::size_t i = 0; i < storage_.size(); ++i)
        {
            std::ignore = free_queue_.pop();
            used_queue_.push(nullptr);
        }
        for (auto & worker : workers_)
        {
            worker.join();
        }
    }

public:
    auto put(std::invocable<T &> auto visitor)
    {
        const auto task = free_queue_.pop();
        const auto push_task_on_exit = gsl::finally(
            [&]
            {
                used_queue_.push(task);
            });
        return std::invoke(visitor, *task);
    }

private:
    [[nodiscard]] bool take(std::invocable<T &> auto visitor)
    {
        const auto task = used_queue_.pop();
        if (task == nullptr)
        {
            return false;
        }
        const auto push_task_on_exit = gsl::finally(
            [&]
            {
                free_queue_.push(task);
            });
        std::invoke(visitor, *task);
        return true;
    }

private:
    struct alignas(128) StorageItem final
    {
        T item;
    };

    [[nodiscard]] static auto make_free_items(std::vector<StorageItem> & storage)
    {
        std::vector<T *> result;
        result.reserve(storage.size());
        for (auto & item : storage)
        {
            result.push_back(&item.item);
        }
        return result;
    }

private:
    std::vector<std::jthread> workers_;
    std::vector<StorageItem> storage_;
    MPMCBoundedQueue<T *, HardLimit> free_queue_;
    MPMCBoundedQueue<T *, HardLimit> used_queue_;
};

} // namespace ka
