#pragma once

#include <cstddef>
#include <mutex>
#include <semaphore>
#include <vector>

#include <ka/common/assert.hpp>
#include <ka/common/cast.hpp>

namespace ka
{

template <typename T, std::size_t HardLimit>
class MPMCBoundedQueue final
{
public:
    explicit MPMCBoundedQueue(const std::size_t limit)
        : items_ { limit }
        , read_pos_ { 0 }
        , write_pos_ { 0 }
        , free_item_semaphore_ { exact_cast<std::ptrdiff_t>(limit) }
        , used_item_semaphore_ { 0 }
    {
        AR_PRE(items_.size() <= HardLimit);
    }

    explicit MPMCBoundedQueue(std::vector<T> && initial_items)
        : items_ { std::move(initial_items) }
        , read_pos_ { 0 }
        , write_pos_ { 0 }
        , free_item_semaphore_ { 0 }
        , used_item_semaphore_ { exact_cast<std::ptrdiff_t>(items_.size()) }
    {
        AR_PRE(items_.size() <= HardLimit);
    }

public:
    [[nodiscard]] std::size_t size() const noexcept
    {
        return items_.size();
    }

    void push(std::convertible_to<T> auto && value)
    {
        free_item_semaphore_.acquire();
        {
            std::lock_guard lock { mutex_ };
            items_[write_pos_] = std::move(value);
            write_pos_ = (write_pos_ + 1) % items_.size();
        }
        used_item_semaphore_.release();
    }

    [[nodiscard]] T pop()
    {
        used_item_semaphore_.acquire();
        T value;
        {
            std::lock_guard lock { mutex_ };
            value = std::move(items_[read_pos_]);
            read_pos_ = (read_pos_ + 1) % items_.size();
        }
        free_item_semaphore_.release();
        return value;
    }

private:
    std::vector<T> items_;
    std::size_t read_pos_;
    std::size_t write_pos_;
    std::mutex mutex_;
    std::counting_semaphore<HardLimit> free_item_semaphore_;
    std::counting_semaphore<HardLimit> used_item_semaphore_;
};

} // namespace ka
