#include "edge_ai/frame_buffer.hpp"

#include <cstddef>
#include <cstdint>
#include <exception>
#include <iomanip>
#include <iostream>
#include <string>

namespace {

void print_usage(const char* prog) {
  std::cerr << "Usage: " << prog
            << " [--frames <N>] [--width <W>] [--height <H>]\n";
}

bool parse_positive_size(const std::string& arg, size_t& out) {
  if (arg.empty() || arg[0] == '-') {
    return false;
  }
  try {
    size_t pos = 0;
    const unsigned long long val = std::stoull(arg, &pos);
    if (pos != arg.size() || val == 0) {
      return false;
    }
    out = static_cast<size_t>(val);
    return true;
  } catch (const std::exception&) {
    return false;
  }
}

}  // namespace

int main(int argc, char* argv[]) {
  size_t frames = 100;
  size_t width = 640;
  size_t height = 480;
  constexpr size_t kChannels = 3;

  for (int i = 1; i < argc; ++i) {
    const std::string opt = argv[i];
    if (i + 1 >= argc) {
      std::cerr << "[Error] Missing value for option: " << opt << '\n';
      print_usage(argv[0]);
      return 1;
    }

    const std::string val = argv[++i];
    if (opt == "--frames") {
      if (!parse_positive_size(val, frames)) {
        std::cerr << "[Error] Invalid --frames value: " << val << '\n';
        return 1;
      }
    } else if (opt == "--width") {
      if (!parse_positive_size(val, width)) {
        std::cerr << "[Error] Invalid --width value: " << val << '\n';
        return 1;
      }
    } else if (opt == "--height") {
      if (!parse_positive_size(val, height)) {
        std::cerr << "[Error] Invalid --height value: " << val << '\n';
        return 1;
      }
    } else {
      std::cerr << "[Error] Unknown option: " << opt << '\n';
      print_usage(argv[0]);
      return 1;
    }
  }

  try {
    uint64_t last_checksum = 0;
    double last_mean = 0.0;
    size_t bytes_per_frame = 0;

    for (size_t i = 0; i < frames; ++i) {
      // 매 반복 스코프마다 힙 할당 → 스코프 종료 시 ~VirtualFrameBuffer() 자동 해제
      VirtualFrameBuffer frame(width, height, kChannels);
      frame.fill_gradient(static_cast<uint32_t>(i));

      last_checksum = frame.checksum();
      last_mean = frame.mean_pixel();
      bytes_per_frame = frame.size();
    }

    // [예제 1 역검증 시나리오 2: 1줄 힙 메모리 누수 — 확인 후 반드시 다시 주석 처리]
    // uint8_t* leak = new uint8_t[128]; (void)leak;

    std::cout << "Processed " << frames << " frames ("
              << width << "x" << height << "x" << kChannels
              << ", " << bytes_per_frame << " bytes/frame)\n";
    std::cout << "Last frame checksum: " << last_checksum
              << ", mean_pixel: " << std::fixed << std::setprecision(2)
              << last_mean << '\n';
  } catch (const std::exception& e) {
    std::cerr << "[Error] " << e.what() << '\n';
    return 1;
  }

  return 0;
}
