#include "core/virtual_frame_buffer.hpp"

#include <limits>
#include <stdexcept>
#include <type_traits>

namespace embedded_ai::core {

static_assert(!std::is_copy_constructible_v<VirtualFrameBuffer>,
              "VirtualFrameBuffer must not be copy-constructible");
static_assert(!std::is_copy_assignable_v<VirtualFrameBuffer>,
              "VirtualFrameBuffer must not be copy-assignable");
static_assert(std::is_nothrow_move_constructible_v<VirtualFrameBuffer>,
              "VirtualFrameBuffer must be nothrow move-constructible");
static_assert(std::is_nothrow_move_assignable_v<VirtualFrameBuffer>,
              "VirtualFrameBuffer must be nothrow move-assignable");

VirtualFrameBuffer::VirtualFrameBuffer(std::size_t width,
                                       std::size_t height,
                                       std::size_t channels)
    : width_(width), height_(height), channels_(channels) {
    if (width == 0 || height == 0 || channels == 0) {
        throw std::invalid_argument("VirtualFrameBuffer dimensions must be non-zero");
    }

    constexpr std::size_t kMaxSize = std::numeric_limits<std::size_t>::max();
    if (width > kMaxSize / height) {
        throw std::overflow_error("VirtualFrameBuffer width * height overflow");
    }
    const std::size_t pixel_count = width * height;
    if (pixel_count > kMaxSize / channels) {
        throw std::overflow_error("VirtualFrameBuffer byte size overflow");
    }

    size_bytes_ = pixel_count * channels;
    buffer_ = std::make_unique<std::uint8_t[]>(size_bytes_);
}

}  // namespace embedded_ai::core
