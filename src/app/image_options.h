// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "resources/image.h"

#include <cerrno>
#include <charconv>
#include <cmath>
#include <cstdlib>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>

namespace HackerElite {

// Shared preparation flags for the developer preview and console image probe.
struct ImageOptions {
    std::optional<std::pair<int, int>> size;
    std::optional<float> opacity;

    template<class Argument>
    static ImageOptions parse(int argc, int &first, Argument argument) {
        ImageOptions options;
        const auto dimension = [](const std::string &text) {
            int value = 0;
            const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
            if (error != std::errc{} || end != text.data() + text.size() || value <= 0 || value > 32767)
                throw std::invalid_argument("Scale dimensions must be integers between 1 and 32767");
            return value;
        };
        while (first < argc) {
            const auto flag = argument(first);
            if (flag == "--scale") {
                if (options.size || first + 2 >= argc)
                    throw std::invalid_argument("--scale requires one width and height, once");
                options.size = {dimension(argument(first + 1)), dimension(argument(first + 2))};
                first += 3;
            } else if (flag == "--alpha") {
                if (options.opacity || first + 1 >= argc)
                    throw std::invalid_argument("--alpha requires one opacity, once");
                const auto text = argument(first + 1);
                char *end = nullptr;
                errno = 0;
                const float value = std::strtof(text.c_str(), &end);
                if (errno || end == text.c_str() || end != text.c_str() + text.size()
                    || !std::isfinite(value) || value < 0 || value > 1)
                    throw std::invalid_argument("Alpha must be finite and between 0 and 1");
                options.opacity = value;
                first += 2;
            } else {
                break;
            }
        }
        return options;
    }

    void apply(Image &image) const {
        if (size)
            image = image.scaled(size->first, size->second);
        if (opacity)
            image.setAlpha(*opacity);
    }
};

} // namespace HackerElite
