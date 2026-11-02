// SPDX-License-Identifier: GPL-3.0-or-later

#include "resources/archive.h"
#include "resources/resources.h"
#include "resources/image.h"
#include "app/image_options.h"

#include <miniz.h>

#include <exception>
#include <iomanip>
#include <iostream>
#include <string>

#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
#else
int main(int argc, char *argv[]) {
#endif
    try {
        const auto argument = [&](int index) {
            const auto utf8 = std::filesystem::path(argv[index]).u8string();
            return std::string(utf8.begin(), utf8.end());
        };
        const bool imageMode = argc > 1 && argument(1) == "--image";
        int first = imageMode ? 2 : 1;
        const auto options = imageMode ? HackerElite::ImageOptions::parse(argc, first, argument) : HackerElite::ImageOptions{};
        const int count = argc - first;
        std::vector<std::uint8_t> bytes;
        if (count == 2) {
            bytes = HackerElite::ResourceArchive(std::filesystem::path(argv[first])).read(argument(first + 1));
        } else if (count == 4 && argument(first) == "--dataset"
                   && (argument(first + 1) == "windows-linux" || argument(first + 1) == "macos")) {
            HackerElite::Resources resources;
            const auto variant = argument(first + 1) == "macos" ? HackerElite::ResourceVariant::MacOS
                                                               : HackerElite::ResourceVariant::WindowsLinux;
            resources.load(std::filesystem::path(argv[first + 2]), variant);
            bytes = resources.read(argument(first + 3));
        } else {
            std::cerr << "Usage: hacker-elite-probe [--image [--scale WIDTH HEIGHT] [--alpha OPACITY]]\n"
                         "       {ARCHIVE MEMBER | --dataset windows-linux|macos DIRECTORY MEMBER}\n";
            return 2;
        }
        if (imageMode) {
            auto image = HackerElite::decodeTiff(bytes, argument(argc - 1));
            options.apply(image);
            std::cout << "width=" << image.width << "\nheight=" << image.height << '\n';
            bytes = std::move(image.rgba);
        }
        std::cout << "bytes=" << bytes.size() << "\ncrc32=" << std::hex << std::setfill('0')
                  << std::setw(8) << mz_crc32(MZ_CRC32_INIT, bytes.data(), bytes.size()) << '\n';
        return 0;
    } catch (const std::exception &error) {
        std::cerr << "asset probe: " << error.what() << '\n';
        return 1;
    }
}
