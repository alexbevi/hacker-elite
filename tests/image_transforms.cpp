// SPDX-License-Identifier: GPL-3.0-or-later

#include "resources/image.h"

#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string_view>
#include <utility>

namespace {

void require(bool value, const char *message) {
    if (!value)
        throw std::runtime_error(message);
}

template<class Operation>
void rejects(Operation operation) {
    try {
        operation();
    } catch (const std::invalid_argument &) {
        return;
    }
    throw std::runtime_error("Invalid image preparation was accepted");
}

void sample(int width, int height, int newWidth, int newHeight, std::string_view hex) {
    HackerElite::Image image{static_cast<unsigned>(width), static_cast<unsigned>(height), {}};
    for (int i = 0; i < width * height * 4; ++i)
        image.rgba.push_back(static_cast<std::uint8_t>(i * 37));
    const auto original = image.rgba;
    auto result = image.scaled(newWidth, newHeight);
    require(result.width == static_cast<unsigned>(newWidth) && result.height == static_cast<unsigned>(newHeight),
            "Wrong scaled dimensions");
    require(result.rgba.size() * 2 == hex.size(), "Wrong scaled payload size");
    const std::string_view digits = "0123456789abcdef";
    for (std::size_t i = 0; i < result.rgba.size(); ++i) {
        if (digits[result.rgba[i] >> 4] != hex[i * 2] || digits[result.rgba[i] & 15] != hex[i * 2 + 1])
            throw std::runtime_error("Scaled pixels differ from bundled GLU reference");
    }
    require(image.rgba == original, "Scaling changed the source");
    result.rgba.front() ^= 255;
    require(image.rgba == original, "Scaling retained borrowed pixel data");
}

void run() {
    // Bytes recorded from the shipped 32-bit GLU with independent synthetic inputs.
    sample(2, 1, 4, 1, "254a6f54254a6f546f94b91e6f94b91e");
    sample(2, 2, 1, 1, "5e83684d");
    sample(3, 2, 2, 1, "658a59537f4f746e");
    sample(2, 1, 2, 1, "00254a6f94b9de03");
    // Retaining the vertical ratio is observable at the integer row centre.
    HackerElite::Image boundary{3, 8, std::vector<std::uint8_t>(3 * 8 * 4)};
    boundary.rgba[(5 * 3 + 0) * 4 + 1] = 138;
    boundary.rgba[(5 * 3 + 2) * 4 + 1] = 197;
    boundary.rgba[(6 * 3 + 0) * 4 + 1] = 192;
    boundary.rgba[(6 * 3 + 2) * 4 + 1] = 28;
    require(boundary.scaled(7, 14).rgba[305] == 128, "Vertical ratio precision changed");
    HackerElite::Image product{6, 8, std::vector<std::uint8_t>(6 * 8 * 4)};
    product.rgba[(5 * 6 + 1) * 4 + 3] = 107;
    product.rgba[(5 * 6 + 2) * 4 + 3] = 128;
    product.rgba[(6 * 6 + 1) * 4 + 3] = 197;
    product.rgba[(6 * 6 + 2) * 4 + 3] = 128;
    require(product.scaled(7, 13).rgba[291] == 151, "Sample product precision changed");
    HackerElite::Image impulse{4, 4, std::vector<std::uint8_t>(4 * 4 * 4)};
    impulse.rgba.front() = 255;
    require(impulse.scaled(1, 1).rgba == std::vector<std::uint8_t>({15, 0, 0, 0}),
            "Area reduction lost the corner sample");
    HackerElite::Image constant{1, 1, {17, 33, 65, 129}};
    const auto enlarged = constant.scaled(7, 5);
    for (std::size_t i = 0; i < enlarged.rgba.size(); ++i)
        require(enlarged.rgba[i] == constant.rgba[i % 4], "Constant channels changed during scaling");

    HackerElite::Image image{2, 1, {10, 20, 30, 64, 40, 50, 60, 255}};
    image.setAlpha(0.85f);
    require(image.rgba == std::vector<std::uint8_t>({10, 20, 30, 216, 40, 50, 60, 216}),
            "Alpha was multiplied or rounded instead of overwritten and truncated");
    image.setAlpha(0);
    image.setAlpha(1);
    require(image.rgba[3] == 255 && image.rgba[7] == 255, "Alpha overwrite retained previous transparency");
    // Exercise a channel boundary as well as values on either side of a half byte.
    image.setAlpha(1.0f / 255);
    require(image.rgba[3] == 1, "Alpha threshold conversion changed");
    image.setAlpha(0.7f);
    require(image.rgba[3] == 178, "Alpha truncation changed");

    const auto original = image.rgba;
    for (float invalid : {-0.1f, 1.1f, std::numeric_limits<float>::infinity(), std::numeric_limits<float>::quiet_NaN()}) {
        rejects([&] { image.setAlpha(invalid); });
        require(image.rgba == original, "Rejected opacity changed pixels");
    }
    for (auto size : {std::pair{0, 1}, {-1, 1}, {1, -1}, {32768, 1}, {8192, 8192},
                     {std::numeric_limits<int>::max(), 1}}) {
        rejects([&] { image = image.scaled(size.first, size.second); });
        require(image.width == 2 && image.height == 1 && image.rgba == original,
                "Rejected scaling changed the source");
    }
    for (auto invalid : {HackerElite::Image{}, HackerElite::Image{2, 2, {1}}, HackerElite::Image{1, 1, {1, 2, 3, 4, 5}}}) {
        rejects([&] { invalid.setAlpha(0.5f); });
        rejects([&] { invalid.scaled(1, 1); });
    }
}

} // namespace

int main() {
    try {
        run();
        std::cout << "Image transform checks passed\n";
        return 0;
    } catch (const std::exception &error) {
        std::cerr << "Image transforms: " << error.what() << '\n';
        return 1;
    }
}
