// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/font.h"
#include "resources/detail.h"
#include "resources/resources.h"
#include "app/font_options.h"

#include <miniz.h>

#include <exception>
#include <iomanip>
#include <iostream>
#include <limits>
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
        int first = 0;
        if (argc == 4) {
            bytes = HackerElite::Detail::readFile(std::filesystem::path(argv[1]), HackerElite::Detail::maxResourceBytes);
            first = 2;
        } else if (argc == 6 && argument(1) == "--dataset"
                   && (argument(2) == "windows-linux" || argument(2) == "macos")) {
            HackerElite::Resources resources;
            resources.load(std::filesystem::path(argv[3]), argument(2) == "macos"
                ? HackerElite::ResourceVariant::MacOS : HackerElite::ResourceVariant::WindowsLinux);
            bytes = resources.read("fonts/dungeon.ttf");
            first = 4;
        } else {
            std::cerr << "Usage: hacker-elite-font-probe FONT_FILE POINTS HEX_BYTES\n"
                         "       hacker-elite-font-probe --dataset windows-linux|macos DIRECTORY POINTS HEX_BYTES\n";
            return 2;
        }
        const unsigned points = HackerElite::parseFontNumber(argument(first), 10);
        const auto text = HackerElite::decodeLegacyHex(argument(first + 1));
        HackerElite::Font font(std::move(bytes), points);
        const auto &metrics = font.metrics();
        const auto layout = font.layoutLegacy(text);
        std::cout << std::setprecision(std::numeric_limits<float>::max_digits10)
                  << "points=" << metrics.points << "\ndpi=" << metrics.dpi
                  << "\nppem=" << metrics.xPpem << ',' << metrics.yPpem
                  << "\nmetrics=" << metrics.ascent << ',' << metrics.descent << ',' << metrics.height
                  << "\nbounds=" << layout.xMin << ',' << layout.yMin << ',' << layout.xMax << ',' << layout.yMax
                  << "\nwidth=" << layout.width << "\nadvance=" << layout.advance << '\n';
        for (std::size_t i = 0; i < layout.glyphs.size(); ++i) {
            const auto &position = layout.glyphs[i];
            const auto &glyph = font.glyph(position.codepoint);
            std::cout << "glyph=" << static_cast<std::uint32_t>(position.codepoint) << ',' << glyph.index << ','
                      << position.x << ',' << position.y << ',' << glyph.width << ',' << glyph.height << ','
                      << std::hex << std::setfill('0') << std::setw(8)
                      << mz_crc32(MZ_CRC32_INIT, glyph.mask.data(), glyph.mask.size()) << std::dec << ','
                      << glyph.xMin << ',' << glyph.yMin << ',' << glyph.xMax << ',' << glyph.yMax << ',' << glyph.advance << ','
                      << font.kerning(position.codepoint, i + 1 < layout.glyphs.size() ? layout.glyphs[i + 1].codepoint : 0) << '\n';
        }
        return 0;
    } catch (const std::exception &error) {
        std::cerr << "font probe: " << error.what() << '\n';
        return 1;
    }
}
