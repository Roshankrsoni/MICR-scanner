#include "reader.hpp"
#include <chrono>
#include <iostream>

// Keep pixels in memory. Only the parent process sees the raw scan result.
int main() {
    int w, h;
    while (std::cin >> w >> h) {
        if (w < 1 || h < 1 || w > 4096 || h > 4096 || std::cin.get() != '\n') return 1;
        std::vector<unsigned char> pixels(w * h);
        if (!std::cin.read(reinterpret_cast<char*>(pixels.data()), pixels.size())) return 2;
        const auto start = std::chrono::steady_clock::now();
        const auto result = micr::readImage(pixels.data(), w, h, "");
        const auto elapsed = std::chrono::steady_clock::now() - start;
        std::cout << std::chrono::duration<double, std::milli>(elapsed).count()
                  << ' ' << result << std::endl;
    }
    return std::cin.eof() ? 0 : 3;
}
