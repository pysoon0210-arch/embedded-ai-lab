#pragma once

#include <condition_variable>
#include <cstddef>
#include <deque>
#include <mutex>
#include <optional>
#include <stdexcept>
#include <type_traits>
#include <utility>

namespace embedded_ai::core {

template <typename T>
class BoundedDropOldestQueue {
    static_assert(std::is_move_constructible_v<T>,
                  "BoundedDropOldestQueue<T> requires move-constructible T");

public:
    explicit BoundedDropOldestQueue(std::size_t capacity) : capacity_(capacity) {
        if (capacity_ == 0) {
            throw std::invalid_argument(
                "BoundedDropOldestQueue capacity must be greater than zero");
        }
    }

    BoundedDropOldestQueue(const BoundedDropOldestQueue&) = delete;
    BoundedDropOldestQueue& operator=(const BoundedDropOldestQueue&) = delete;
    BoundedDropOldestQueue(BoundedDropOldestQueue&&) = delete;
    BoundedDropOldestQueue& operator=(BoundedDropOldestQueue&&) = delete;

    ~BoundedDropOldestQueue() = default;

    // Returns false if the queue is already closed; otherwise moves `item` in,
    // evicting the oldest element outside the lock if the queue is at capacity.
    [[nodiscard]] bool push(T&& item) {
        std::optional<T> evicted;
        {
            std::lock_guard<std::mutex> lock(mtx_);
            if (closed_) {
                return false;
            }
            if (queue_.size() == capacity_) {
                evicted.emplace(std::move(queue_.front()));
                queue_.pop_front();
                ++dropped_count_;
            }
            queue_.push_back(std::move(item));
        }
        cv_.notify_one();
        return true;
    }

    // Immediate Abort shutdown policy: returns std::nullopt immediately once closed,
    // even if frames remain queued (remaining count stays observable via size()).
    [[nodiscard]] std::optional<T> pop() {
        std::unique_lock<std::mutex> lock(mtx_);
        cv_.wait(lock, [this] { return !queue_.empty() || closed_; });

        if (closed_) {
            return std::nullopt;
        }

        std::optional<T> item(std::in_place, std::move(queue_.front()));
        queue_.pop_front();
        return item;
    }

    void close() {
        {
            std::lock_guard<std::mutex> lock(mtx_);
            closed_ = true;
        }
        cv_.notify_all();
    }

    [[nodiscard]] bool is_closed() const {
        std::lock_guard<std::mutex> lock(mtx_);
        return closed_;
    }

    [[nodiscard]] std::size_t dropped_count() const {
        std::lock_guard<std::mutex> lock(mtx_);
        return dropped_count_;
    }

    [[nodiscard]] std::size_t size() const {
        std::lock_guard<std::mutex> lock(mtx_);
        return queue_.size();
    }

    [[nodiscard]] std::size_t capacity() const noexcept { return capacity_; }

private:
    std::size_t capacity_;
    mutable std::mutex mtx_{};
    std::condition_variable cv_{};
    std::deque<T> queue_{};
    bool closed_{false};
    std::size_t dropped_count_{0};
};

}  // namespace embedded_ai::core
