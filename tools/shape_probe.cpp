// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/font.h"
#include "resources/detail.h"
#include "app/font_options.h"

#include <nlohmann/json.hpp>
#include <miniz.h>

#include <iostream>
#include <stdexcept>

#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
#else
int main(int argc, char *argv[]) {
#endif
    try {
        if (argc != 7) {
            std::cerr << "Usage: hacker-elite-shape-probe FONT_FILE POINTS ltr|rtl SCRIPT LANGUAGE UTF8_FILE\n";
            return 2;
        }
        const auto argument = [&](int i) { return HackerElite::Detail::pathString(std::filesystem::path(argv[i])); };
        const auto direction = argument(3);
        if (direction != "ltr" && direction != "rtl")
            throw std::runtime_error("Direction must be ltr or rtl");
        const HackerElite::RunProperties properties{
            direction == "rtl" ? HackerElite::TextDirection::RightToLeft : HackerElite::TextDirection::LeftToRight,
            argument(4), argument(5)};
        HackerElite::Font font(HackerElite::Detail::readFile(std::filesystem::path(argv[1]), HackerElite::Detail::maxResourceBytes),
                               HackerElite::parseFontNumber(argument(2), 10));
        const auto bytes = HackerElite::Detail::readFile(std::filesystem::path(argv[6]), 65536);
        const std::string text(bytes.begin(), bytes.end());
        const auto shaped = font.shapeRun(text, properties);
        auto glyphs = nlohmann::json::array();
        for (const auto &position : shaped.glyphs) {
            const auto &glyph = font.glyphByIndex(position.index);
            glyphs.push_back({{"index", position.index}, {"cluster", position.cluster},
                {"advance", {position.xAdvance, position.yAdvance}}, {"offset", {position.xOffset, position.yOffset}},
                {"unsafe_to_break", position.unsafeToBreak},
                {"bitmap", {glyph.left, glyph.top, glyph.width, glyph.height}},
                {"mask_crc32", mz_crc32(MZ_CRC32_INIT, glyph.mask.data(), glyph.mask.size())}});
        }
        const auto &metrics = font.metrics();
        nlohmann::json output{{"direction", direction}, {"script", properties.script}, {"language", properties.language},
            {"ppem", {metrics.xPpem, metrics.yPpem}}, {"advance", {shaped.advanceX, shaped.advanceY}},
            {"glyphs", std::move(glyphs)}};
        std::cout << output.dump(2) << '\n';
        return 0;
    } catch (const std::exception &error) {
        std::cerr << "Shape probe: " << error.what() << '\n';
        return 1;
    }
}
