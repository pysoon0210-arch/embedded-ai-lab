#pragma once

#include <thread>
#include <type_traits>
#include <utility>

namespace embedded_ai::core {

class ScopedThread {
public:
    ScopedThread() noexcept = default;

    explicit ScopedThread(std::thread thread) noexcept
        : thread_(std::move(thread)) {}

    ScopedThread(const ScopedThread&) = delete;
    ScopedThread& operator=(const ScopedThread&) = delete;

    ScopedThread(ScopedThread&&) noexcept = default;

    ScopedThread& operator=(ScopedThread&& other) noexcept {
        if (this == &other) {
            return *this;
        }
        if (thread_.joinable()) {
            thread_.join();
        }
        thread_ = std::move(other.thread_);
        return *this;
    }

    ~ScopedThread() noexcept {
        if (thread_.joinable()) {
            thread_.join();
        }
    }

    [[nodiscard]] bool joinable() const noexcept {
        return thread_.joinable();
    }

    void join() {
        if (thread_.joinable()) {
            thread_.join();
        }
    }

private:
    std::thread thread_{};
};

static_assert(!std::is_copy_constructible_v<ScopedThread>,
              "ScopedThread must not be copy-constructible");
static_assert(!std::is_copy_assignable_v<ScopedThread>,
              "ScopedThread must not be copy-assignable");
static_assert(std::is_nothrow_move_constructible_v<ScopedThread>,
              "ScopedThread must be nothrow move-constructible");
static_assert(std::is_nothrow_move_assignable_v<ScopedThread>,
              "ScopedThread must be nothrow move-assignable");

}  // namespace embedded_ai::core
