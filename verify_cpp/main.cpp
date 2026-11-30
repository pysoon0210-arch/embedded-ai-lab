#include <cstdint>
#include <iostream>
#include <memory>
#include <vector>

int main() {
    auto buffer = std::make_unique<std::vector<std::uint8_t>>(640 * 480 * 3, 128);
    std::cout << "C++17 + RAII OK | Buffer bytes: " << buffer->size() << "\n";
    return 0;
}
