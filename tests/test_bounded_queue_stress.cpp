#include "core/bounded_drop_oldest_queue.hpp"
#include "core/scoped_thread.hpp"
#include "core/virtual_frame_buffer.hpp"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <thread>
#include <type_traits>
#include <utility>
#include <vector>

namespace {

using Clock = std::chrono::steady_clock;
using embedded_ai::core::BoundedDropOldestQueue;
using embedded_ai::core::ScopedThread;
using embedded_ai::core::VirtualFrameBuffer;

// Move-only metadata wrapper (preserves VirtualFrameBuffer SRP; aligns with w05 FrameEnvelope)
struct TimestampedFrame {
    std::uint64_t frame_id;
    Clock::time_point created_at;
    VirtualFrameBuffer buffer;
};

static_assert(!std::is_copy_constructible_v<TimestampedFrame>,
              "TimestampedFrame must be move-only");
static_assert(!std::is_copy_assignable_v<TimestampedFrame>,
              "TimestampedFrame must be move-only");
static_assert(std::is_nothrow_move_constructible_v<TimestampedFrame>,
              "TimestampedFrame must be nothrow move-constructible");
static_assert(std::is_nothrow_move_assignable_v<TimestampedFrame>,
              "TimestampedFrame must be nothrow move-assignable");

static_assert(!std::is_copy_constructible_v<BoundedDropOldestQueue<TimestampedFrame>>,
              "Queue must not be copyable");
static_assert(!std::is_move_constructible_v<BoundedDropOldestQueue<TimestampedFrame>>,
              "Queue must not be movable");

void require(bool condition, const char* message) {
    if (!condition) {
        std::cerr << "[FAIL] " << message << '\n';
        std::exit(EXIT_FAILURE);
    }
}

double percentile_ms(const std::vector<double>& sorted_ms, double fraction) {
    require(!sorted_ms.empty(), "Latency sample vector must not be empty");
    const double raw_idx = std::ceil(fraction * static_cast<double>(sorted_ms.size()));
    const std::size_t idx =
        (raw_idx <= 1.0) ? 0U : std::min(static_cast<std::size_t>(raw_idx) - 1U, sorted_ms.size() - 1U);
    return sorted_ms[idx];
}

void test_zero_capacity_rejected() {
    bool threw = false;
    try {
        BoundedDropOldestQueue<int> invalid_queue(0);
        (void)invalid_queue;
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    require(threw, "Capacity 0 must throw std::invalid_argument");
    std::cout << "[PASS] test_zero_capacity_rejected\n";
}

void test_scoped_thread_raii_and_move_assign() {
    // 1) Exception stack unwinding auto-join
    std::atomic<bool> unwind_worker_done{false};
    bool caught = false;
    try {
        ScopedThread worker{std::thread([&unwind_worker_done] {
            std::this_thread::sleep_for(std::chrono::milliseconds(15));
            unwind_worker_done.store(true, std::memory_order_release);
        })};
        require(worker.joinable(), "ScopedThread should be joinable after construction");
        throw std::runtime_error("Simulated scope failure");
    } catch (const std::runtime_error&) {
        caught = true;
    }
    require(caught, "Expected simulated exception to be caught");
    require(unwind_worker_done.load(std::memory_order_acquire),
            "ScopedThread destructor must join worker before leaving catch/try scope");

    // 2) Move assignment joins previous thread before taking ownership (std::jthread policy)
    std::atomic<bool> first_done{false};
    std::atomic<bool> second_done{false};
    {
        ScopedThread t1{std::thread([&first_done] {
            std::this_thread::sleep_for(std::chrono::milliseconds(15));
            first_done.store(true, std::memory_order_release);
        })};
        ScopedThread t2{std::thread([&second_done] {
            std::this_thread::sleep_for(std::chrono::milliseconds(15));
            second_done.store(true, std::memory_order_release);
        })};

        t1 = std::move(t2);
        require(first_done.load(std::memory_order_acquire),
                "Move assignment must join existing thread before adopting new thread");
        require(!t2.joinable(), "Moved-from ScopedThread must not be joinable");
        require(t1.joinable(), "Moved-to ScopedThread must own second thread");

        // Self move-assignment guard (indirect pointer avoids -Wself-move under -Werror)
        ScopedThread* self_alias = &t1;
        *self_alias = std::move(t1);
        require(t1.joinable(), "Self move-assignment must preserve running thread");
    }
    require(second_done.load(std::memory_order_acquire),
            "Second thread must have joined on scope exit");
    std::cout << "[PASS] test_scoped_thread_raii_and_move_assign\n";
}

void test_immediate_abort_and_multi_consumer_close() {
    // 1) Immediate Abort leaves remaining frames observable via size() and rejects push()
    {
        BoundedDropOldestQueue<TimestampedFrame> queue(2);
        for (std::uint64_t id = 1; id <= 3; ++id) {
            TimestampedFrame f{
                id, Clock::now(),
                VirtualFrameBuffer(VirtualFrameBuffer::kDefaultWidth,
                                   VirtualFrameBuffer::kDefaultHeight,
                                   VirtualFrameBuffer::kDefaultChannels)};
            require(queue.push(std::move(f)), "Push before close must succeed");
        }
        require(queue.dropped_count() == 1U, "3 pushes into Cap=2 must drop exactly 1");
        require(queue.size() == 2U, "Queue size must be capped at 2");

        queue.close();
        require(queue.is_closed(), "Queue must report closed after close()");

        TimestampedFrame rejected{
            4U, Clock::now(),
            VirtualFrameBuffer(VirtualFrameBuffer::kDefaultWidth,
                               VirtualFrameBuffer::kDefaultHeight,
                               VirtualFrameBuffer::kDefaultChannels)};
        require(!queue.push(std::move(rejected)), "Push after close must return false");

        const auto aborted = queue.pop();
        require(!aborted.has_value(),
                "Immediate Abort pop() must return std::nullopt even when frames remain");
        require(queue.size() == 2U,
                "Remaining frames must stay observable via size() until queue destruction");
    }

    // 2) Multi-consumer notify_all() prevents Hang on close()
    {
        constexpr std::size_t kConsumers = 3U;
        BoundedDropOldestQueue<int> queue(2);
        std::atomic<std::size_t> exited_consumers{0U};

        {
            std::vector<ScopedThread> consumers;
            consumers.reserve(kConsumers);
            for (std::size_t i = 0; i < kConsumers; ++i) {
                consumers.emplace_back(std::thread([&queue, &exited_consumers] {
                    while (auto val = queue.pop()) {
                        (void)val;
                    }
                    exited_consumers.fetch_add(1U, std::memory_order_relaxed);
                }));
            }

            std::this_thread::sleep_for(std::chrono::milliseconds(20));
            queue.close();
        }

        require(exited_consumers.load() == kConsumers,
                "All waiting consumers must wake and exit on close() via notify_all()");
    }

    std::cout << "[PASS] test_immediate_abort_and_multi_consumer_close\n";
}

void test_120hz_producer_vs_30hz_consumer_stress() {
    constexpr std::size_t kQueueCapacity = 2U;
    constexpr std::uint64_t kTotalFrames = 600U;  // ~5.0s at 120Hz
    constexpr auto kProducerPeriod = std::chrono::microseconds(8333);   // ~120 Hz
    constexpr auto kConsumerPeriod = std::chrono::microseconds(33333);  // ~30 Hz

    // Declaration order invariant: shared queue BEFORE ScopedThread workers (UAF prevention)
    BoundedDropOldestQueue<TimestampedFrame> queue(kQueueCapacity);

    std::atomic<std::uint64_t> produced_count{0U};
    std::atomic<std::uint64_t> consumed_count{0U};
    std::atomic<std::size_t> max_observed_size{0U};
    std::atomic<std::size_t> last_observed_drops{0U};
    std::atomic<bool> monitor_stop{false};

    std::vector<double> latencies_ms;
    latencies_ms.reserve(kTotalFrames);

    // Observer thread concurrently polls size() & dropped_count() under TSan
    ScopedThread monitor{std::thread([&] {
        while (!monitor_stop.load(std::memory_order_acquire)) {
            const std::size_t cur_size = queue.size();
            std::size_t prev_max = max_observed_size.load(std::memory_order_relaxed);
            while (cur_size > prev_max &&
                   !max_observed_size.compare_exchange_weak(
                       prev_max, cur_size, std::memory_order_relaxed)) {
            }
            last_observed_drops.store(queue.dropped_count(), std::memory_order_relaxed);
            std::this_thread::sleep_for(std::chrono::milliseconds(2));
        }
    })};

    // 30Hz consumer
    ScopedThread consumer{std::thread([&] {
        std::uint64_t prev_id = 0U;
        while (auto frame_opt = queue.pop()) {
            const auto popped_at = Clock::now();
            const TimestampedFrame& frame = *frame_opt;

            // Validate ownership, pixel integrity, and strict monotonic ordering
            require(frame.buffer.valid(), "Consumed VirtualFrameBuffer must be valid");
            require(frame.buffer.size_bytes() ==
                        VirtualFrameBuffer::kDefaultWidth * VirtualFrameBuffer::kDefaultHeight *
                            VirtualFrameBuffer::kDefaultChannels,
                    "Unexpected VirtualFrameBuffer byte size");
            require(frame.frame_id > prev_id,
                    "Consumed frame_id must be strictly monotonically increasing");

            const auto expected_lo = static_cast<std::uint8_t>(frame.frame_id & 0xFFU);
            const auto expected_hi = static_cast<std::uint8_t>((frame.frame_id >> 8U) & 0xFFU);
            require(frame.buffer.data()[0] == expected_lo &&
                        frame.buffer.data()[frame.buffer.size_bytes() - 1U] == expected_hi,
                    "Pixel sentinel mismatch (corrupted or racing buffer handoff)");

            const double wait_ms =
                std::chrono::duration<double, std::milli>(popped_at - frame.created_at).count();
            latencies_ms.push_back(wait_ms);

            prev_id = frame.frame_id;
            consumed_count.fetch_add(1U, std::memory_order_relaxed);

            // Simulate 30Hz inference workload (33.33ms)
            std::this_thread::sleep_until(popped_at + kConsumerPeriod);
        }
    })};

    // 120Hz producer
    ScopedThread producer{std::thread([&] {
        auto next_tick = Clock::now();
        for (std::uint64_t id = 1U; id <= kTotalFrames; ++id) {
            next_tick += kProducerPeriod;

            VirtualFrameBuffer buffer(VirtualFrameBuffer::kDefaultWidth,
                                      VirtualFrameBuffer::kDefaultHeight,
                                      VirtualFrameBuffer::kDefaultChannels);
            buffer.data()[0] = static_cast<std::uint8_t>(id & 0xFFU);
            buffer.data()[buffer.size_bytes() - 1U] =
                static_cast<std::uint8_t>((id >> 8U) & 0xFFU);

            TimestampedFrame frame{id, Clock::now(), std::move(buffer)};
            require(queue.push(std::move(frame)), "Producer push failed unexpectedly");
            produced_count.fetch_add(1U, std::memory_order_relaxed);

            std::this_thread::sleep_until(next_tick);
        }
    })};

    // Deterministic deadlock-free shutdown sequence:
    // 1) Wait for producer -> 2) Close queue (Immediate Abort) -> 3) Join consumer & monitor
    producer.join();
    queue.close();
    consumer.join();
    monitor_stop.store(true, std::memory_order_release);
    monitor.join();

    const std::uint64_t produced = produced_count.load();
    const std::uint64_t consumed = consumed_count.load();
    const std::uint64_t dropped = static_cast<std::uint64_t>(queue.dropped_count());
    const std::uint64_t remaining = static_cast<std::uint64_t>(queue.size());

    require(produced == kTotalFrames, "Produced count mismatch");
    require(consumed > 0U, "Consumer must process at least one frame");
    require(dropped > 0U, "120Hz vs 30Hz mismatch must trigger Drop-Oldest drops");
    require(remaining <= kQueueCapacity, "Remaining queue size must never exceed capacity");
    require(max_observed_size.load() <= kQueueCapacity,
            "Observed queue size exceeded bounded capacity");
    require(produced == consumed + dropped + remaining,
            "Frame conservation invariant violated: Produced != Consumed + Dropped + Remaining");

    std::sort(latencies_ms.begin(), latencies_ms.end());
    const double p50_ms = percentile_ms(latencies_ms, 0.50);
    const double p95_ms = percentile_ms(latencies_ms, 0.95);
    const double max_ms = latencies_ms.back();
    const double drop_rate_pct =
        (100.0 * static_cast<double>(dropped)) / static_cast<double>(produced);

    std::cout << std::fixed << std::setprecision(2)
              << "[PASS] test_120hz_producer_vs_30hz_consumer_stress\n"
              << "  - Produced          : " << produced << " frames\n"
              << "  - Consumed          : " << consumed << " frames\n"
              << "  - Dropped           : " << dropped << " frames (" << drop_rate_pct << "%)\n"
              << "  - RemainingInQueue  : " << remaining << " frames (Immediate Abort)\n"
              << "  - Conservation Check: " << produced << " == " << consumed << " + " << dropped
              << " + " << remaining << " (EXACT MATCH)\n"
              << "  - Max Observed Size : " << max_observed_size.load() << " / " << kQueueCapacity
              << " (last polled drops=" << last_observed_drops.load() << ")\n"
              << "  - Queue Wait Latency: p50=" << p50_ms << " ms, p95=" << p95_ms
              << " ms, Max=" << max_ms << " ms\n";
}

}  // namespace

int main() {
    test_zero_capacity_rejected();
    test_scoped_thread_raii_and_move_assign();
    test_immediate_abort_and_multi_consumer_close();
    test_120hz_producer_vs_30hz_consumer_stress();
    std::cout << "ALL w03 TESTS PASSED.\n";
    return EXIT_SUCCESS;
}
