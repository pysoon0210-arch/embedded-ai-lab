#ifndef EDGE_AI_FRAME_BUFFER_HPP
#define EDGE_AI_FRAME_BUFFER_HPP

#include <cstddef>
#include <cstdint>

class VirtualFrameBuffer {
 public:
  explicit VirtualFrameBuffer(size_t width, size_t height, size_t channels = 3);
  ~VirtualFrameBuffer();

  // 얕은 복사(Double Free 및 메모리 누수) 원천 차단
  VirtualFrameBuffer(const VirtualFrameBuffer&) = delete;
  VirtualFrameBuffer& operator=(const VirtualFrameBuffer&) = delete;

  void fill_gradient(uint32_t frame_id);
  uint64_t checksum() const;
  double mean_pixel() const;

  size_t width() const { return width_; }
  size_t height() const { return height_; }
  size_t channels() const { return channels_; }
  size_t size() const { return size_; }

 private:
  size_t width_;
  size_t height_;
  size_t channels_;
  size_t size_;
  uint8_t* data_;
};

#endif  // EDGE_AI_FRAME_BUFFER_HPP
