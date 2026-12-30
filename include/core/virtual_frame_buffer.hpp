#pragma once

#include <cstddef>
#include <cstdint>
#include <memory>

namespace embedded_ai::core {

// w01~w02 baseline: Move-only RAII frame buffer (default 640x480x3 RGB, ~0.9MB)
class VirtualFrameBuffer {
public:
    static constexpr std::size_t kDefaultWidth = 640;
    static constexpr std::size_t kDefaultHeight = 480;
    static constexpr std::size_t kDefaultChannels = 3;

    explicit VirtualFrameBuffer(std::size_t width,
                                std::size_t height,
                                std::size_t channels = kDefaultChannels);

    VirtualFrameBuffer(const VirtualFrameBuffer&) = delete;
    VirtualFrameBuffer& operator=(const VirtualFrameBuffer&) = delete;

    VirtualFrameBuffer(VirtualFrameBuffer&&) noexcept = default;
    VirtualFrameBuffer& operator=(VirtualFrameBuffer&&) noexcept = default;

    ~VirtualFrameBuffer() = default;

    [[nodiscard]] const std::uint8_t* data() const noexcept { return buffer_.get(); }
    [[nodiscard]] std::uint8_t* data() noexcept { return buffer_.get(); }

    [[nodiscard]] std::size_t width() const noexcept { return width_; }
    [[nodiscard]] std::size_t height() const noexcept { return height_; }
    [[nodiscard]] std::size_t channels() const noexcept { return channels_; }
    [[nodiscard]] std::size_t size_bytes() const noexcept { return size_bytes_; }
    [[nodiscard]] bool valid() const noexcept { return buffer_ != nullptr; }

private:
    std::size_t width_{0};
    std::size_t height_{0};
    std::size_t channels_{0};
    std::size_t size_bytes_{0};
    std::unique_ptr<std::uint8_t[]> buffer_{};
};

}  // namespace embedded_ai::core
