#include "edge_ai/frame_buffer.hpp"

#include <limits>
#include <stdexcept>

VirtualFrameBuffer::VirtualFrameBuffer(size_t width, size_t height, size_t channels)
    : width_(width),
      height_(height),
      channels_(channels),
      size_(0),
      data_(nullptr) {
  if (width_ == 0 || height_ == 0 || channels_ == 0) {
    throw std::invalid_argument("Frame dimensions and channels must be greater than 0.");
  }
  if (width_ > std::numeric_limits<size_t>::max() / height_ ||
      (width_ * height_) > std::numeric_limits<size_t>::max() / channels_) {
    throw std::overflow_error("Frame buffer byte size overflow.");
  }

  size_ = width_ * height_ * channels_;
  data_ = new uint8_t[size_];
}

VirtualFrameBuffer::~VirtualFrameBuffer() {
  delete[] data_;
}

void VirtualFrameBuffer::fill_gradient(uint32_t frame_id) {
  for (size_t y = 0; y < height_; ++y) {
    for (size_t x = 0; x < width_; ++x) {
      const size_t base = (y * width_ + x) * channels_;
      for (size_t c = 0; c < channels_; ++c) {
        data_[base + c] = static_cast<uint8_t>(
            (x + y + static_cast<size_t>(frame_id) + c * 40U) & 0xFFU);
      }
    }
  }

  // [예제 1 역검증 시나리오 1: 1바이트 힙 범위 초과 쓰기 — 확인 후 반드시 다시 주석 처리]
  // data_[size_] = 0xFF;
}

uint64_t VirtualFrameBuffer::checksum() const {
  uint64_t sum = 0;
  for (size_t i = 0; i < size_; ++i) {
    sum += static_cast<uint64_t>(data_[i]);
  }
  return sum;
}

double VirtualFrameBuffer::mean_pixel() const {
  return static_cast<double>(checksum()) / static_cast<double>(size_);
}
