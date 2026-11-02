// SPDX-License-Identifier: GPL-3.0-or-later

#include "resources/archive.h"
#include "resources/resources.h"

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
        std::vector<std::uint8_t> bytes;
        if (argc == 3) {
            bytes = HackerElite::ResourceArchive(std::filesystem::path(argv[1])).read(argument(2));
        } else if (argc == 5 && argument(1) == "--dataset"
                   && (argument(2) == "windows-linux" || argument(2) == "macos")) {
            HackerElite::Resources resources;
            const auto variant = argument(2) == "macos" ? HackerElite::ResourceVariant::MacOS
                                                       : HackerElite::ResourceVariant::WindowsLinux;
            resources.load(std::filesystem::path(argv[3]), variant);
            bytes = resources.read(argument(4));
        } else {
            std::cerr << "Usage: hacker-elite-probe ARCHIVE MEMBER\n"
                         "       hacker-elite-probe --dataset windows-linux DIRECTORY MEMBER\n"
                         "       hacker-elite-probe --dataset macos DIRECTORY MEMBER\n";
            return 2;
        }
        std::cout << "bytes=" << bytes.size() << "\ncrc32=" << std::hex << std::setfill('0')
                  << std::setw(8) << mz_crc32(MZ_CRC32_INIT, bytes.data(), bytes.size()) << '\n';
        return 0;
    } catch (const std::exception &error) {
        std::cerr << "asset probe: " << error.what() << '\n';
        return 1;
    }
}
