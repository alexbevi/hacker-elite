// SPDX-License-Identifier: GPL-3.0-or-later

#include "resources/detail.h"

#include <fstream>
#include <stdexcept>

namespace HackerElite::Detail {

std::string pathString(const std::filesystem::path &path) {
    const auto utf8 = path.u8string();
    return {utf8.begin(), utf8.end()};
}

std::size_t imageByteCount(std::uint32_t width, std::uint32_t height, std::string_view context) {
    if (!width || !height || width > 32767 || height > 32767
        || std::uint64_t{width} * height * 4 > maxResourceBytes)
        throw std::invalid_argument(std::string(context) + ": Image dimensions require 1..32767 per axis and at most 64 MiB of RGBA pixels");
    return static_cast<std::size_t>(width) * height * 4;
}

std::string normalizeResourceName(std::string_view name, const std::string &context) {
    if (name.empty() || name.find('\0') != std::string_view::npos)
        throw std::runtime_error(context + ": Invalid resource name");
    std::string result(name);
    for (char &c : result) {
        if (c == '\\')
            c = '/';
        else if (c >= 'A' && c <= 'Z')
            c += 'a' - 'A';
    }
    return result;
}

std::vector<std::uint8_t> readFile(const std::filesystem::path &path, std::uint64_t limit) {
    const auto label = pathString(path);
    std::ifstream input(path, std::ios::binary | std::ios::ate);
    if (!input)
        throw std::runtime_error(label + ": Could not open file");
    const std::streamoff size = input.tellg();
    if (size < 0)
        throw std::runtime_error(label + ": Could not determine file size");
    if (static_cast<std::uint64_t>(size) > limit)
        throw std::runtime_error(label + ": File exceeds the " + std::to_string(limit / (1024 * 1024))
                                 + " MiB limit");
    std::vector<std::uint8_t> bytes(static_cast<std::size_t>(size));
    input.seekg(0);
    if (!input.read(reinterpret_cast<char *>(bytes.data()), size))
        throw std::runtime_error(label + ": Could not read complete file");
    return bytes;
}

} // namespace HackerElite::Detail
