// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "resources/resources.h"
#include "ui/image_texture.h"

namespace HackerElite {
inline bool viewAssetName(std::string_view name) {
    return !name.empty() && name.size() <= 128 && name.find("..") == name.npos &&
           !name.starts_with('/') && name.find("//") == name.npos && name.find("/.") == name.npos &&
           name.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_.-/") == name.npos;
}

inline constexpr std::size_t viewImageByteBudget = 16 * 1024 * 1024;

inline Image loadViewImage(const auto &resources, const std::string &name, int opacity,
                           std::size_t count, std::size_t &bytes, std::size_t limit = 16) {
    if (count >= limit || !name.ends_with(".tif") || !viewAssetName(name))
        throw std::runtime_error("Invalid view image or image budget exceeded");
    const auto path = "graphics/" + name;
    auto decoded = decodeTiff(resources.read(path), path);
    if (bytes + decoded.rgba.size() > viewImageByteBudget) throw std::runtime_error("View image budget exceeded");
    bytes += decoded.rgba.size();
    if (opacity != -1) decoded.setAlpha(float(opacity) / 100.0f);
    return decoded;
}
} // namespace HackerElite
