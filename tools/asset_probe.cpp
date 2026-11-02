// SPDX-License-Identifier: GPL-3.0-or-later

#include "resources/archive.h"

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
    if (argc != 3) {
        std::cerr << "Usage: hacker-elite-probe ARCHIVE MEMBER\n";
        return 2;
    }
    try {
        const auto name = std::filesystem::path(argv[2]).u8string();
        const auto bytes = HackerElite::ResourceArchive(std::filesystem::path(argv[1]))
                               .read(std::string(name.begin(), name.end()));
        std::cout << "bytes=" << bytes.size() << "\ncrc32=" << std::hex << std::setfill('0')
                  << std::setw(8) << mz_crc32(MZ_CRC32_INIT, bytes.data(), bytes.size()) << '\n';
        return 0;
    } catch (const std::exception &error) {
        std::cerr << "asset probe: " << error.what() << '\n';
        return 1;
    }
}
