// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/font.h"
#include "ui/text_paragraph.h"
#include "resources/detail.h"
#include "app/font_options.h"

#include <nlohmann/json.hpp>
#include <miniz.h>

#include <iostream>
#include <charconv>
#include <stdexcept>

namespace {

nlohmann::json glyphs(const HackerElite::Font &font, const HackerElite::ShapedRun &shaped) {
    auto result = nlohmann::json::array();
    for (const auto &position : shaped.glyphs) {
        const auto &glyph = font.glyphByIndex(position.index);
        result.push_back({{"index", position.index}, {"cluster", position.cluster},
            {"advance", {position.xAdvance, position.yAdvance}}, {"offset", {position.xOffset, position.yOffset}},
            {"unsafe_to_break", position.unsafeToBreak},
            {"bitmap", {glyph.left, glyph.top, glyph.width, glyph.height}},
            {"mask_crc32", mz_crc32(MZ_CRC32_INIT, glyph.mask.data(), glyph.mask.size())}});
    }
    return result;
}

nlohmann::json runs(const HackerElite::FontCascade &fonts, const std::vector<HackerElite::ShapedParagraphRun> &shaped) {
    auto result = nlohmann::json::array();
    for (const auto &run : shaped)
        result.push_back({{"bytes", {run.source.first, run.source.last}}, {"level", run.source.level},
            {"script", run.source.script}, {"advance", {run.shaped.advanceX, run.shaped.advanceY}},
            {"font", run.font}, {"glyphs", glyphs(fonts.get(run.font), run.shaped)}});
    return result;
}

} // namespace

#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
#else
int main(int argc, char *argv[]) {
#endif
    try {
        const auto argument = [&](int i) { return HackerElite::Detail::pathString(std::filesystem::path(argv[i])); };
        const bool wrapping = argc >= 9 && argument(1) == "--wrap";
        if ((argc >= 8 && argument(1) == "--paragraph") || wrapping) {
            const auto base = argument(5);
            HackerElite::ParagraphDirection direction;
            if (base == "ltr") direction = HackerElite::ParagraphDirection::LeftToRight;
            else if (base == "rtl") direction = HackerElite::ParagraphDirection::RightToLeft;
            else if (base == "auto-ltr") direction = HackerElite::ParagraphDirection::AutoLeftToRight;
            else if (base == "auto-rtl") direction = HackerElite::ParagraphDirection::AutoRightToLeft;
            else throw std::runtime_error("Base direction must be ltr, rtl, auto-ltr or auto-rtl");
            std::vector<std::filesystem::path> paths{std::filesystem::path(argv[3])};
            for (int i = wrapping ? 9 : 8; i < argc; i += 2) {
                if (argument(i) != "--fallback" || i + 1 == argc)
                    throw std::runtime_error("Expected --fallback FONT_FILE");
                if (paths.size() == 16) throw std::runtime_error("Font cascade requires 1..16 explicit faces");
                paths.emplace_back(argv[i + 1]);
            }
            std::vector<std::vector<std::uint8_t>> files;
            std::size_t total = 0;
            for (const auto &path : paths) {
                auto file = HackerElite::Detail::readFile(path, HackerElite::Detail::maxResourceBytes - total);
                total += file.size();
                files.push_back(std::move(file));
            }
            const HackerElite::IcuData data{std::filesystem::path(argv[2])};
            HackerElite::FontCascade fonts(std::move(files), HackerElite::parseFontNumber(argument(4), 10));
            const auto bytes = HackerElite::Detail::readFile(std::filesystem::path(argv[wrapping ? 8 : 7]), 1024 * 1024);
            const HackerElite::TextParagraph paragraph(data, {bytes.begin(), bytes.end()}, direction);
            if (wrapping) {
                const auto value = argument(7);
                std::int64_t pixels = 0;
                const auto parsed = std::from_chars(value.data(), value.data() + value.size(), pixels);
                if (parsed.ec != std::errc{} || parsed.ptr != value.data() + value.size() || pixels <= 0 || pixels > 32767)
                    throw std::runtime_error("Wrap width requires an integer from 1..32767 pixels");
                auto lines = nlohmann::json::array();
                for (const auto &line : paragraph.wrap(fonts, argument(6), pixels * 64))
                    lines.push_back({{"bytes", {line.first, line.last}}, {"content_last", line.contentLast},
                        {"advance", line.advanceX}, {"overflow", line.overflow}, {"runs", runs(fonts, line.runs)}});
                std::cout << nlohmann::json{{"base_level", paragraph.baseLevel()}, {"width", pixels * 64},
                    {"font_count", fonts.size()}, {"line_breaks", paragraph.lineBreaks(argument(6))}, {"lines", std::move(lines)}}.dump(2) << '\n';
            } else {
                std::cout << nlohmann::json{{"base_level", paragraph.baseLevel()},
                    {"font_count", fonts.size()}, {"runs", runs(fonts, paragraph.shape(fonts, argument(6)))}}.dump(2) << '\n';
            }
            return 0;
        }
        if (argc != 7) {
            std::cerr << "Usage: hacker-elite-shape-probe FONT_FILE POINTS ltr|rtl SCRIPT LANGUAGE UTF8_FILE\n"
                         "       hacker-elite-shape-probe --paragraph ICU_DATA_FILE FONT_FILE POINTS BASE LANGUAGE UTF8_FILE [--fallback FONT_FILE]...\n"
                         "       hacker-elite-shape-probe --wrap ICU_DATA_FILE FONT_FILE POINTS BASE LANGUAGE WIDTH_PIXELS UTF8_FILE [--fallback FONT_FILE]...\n";
            return 2;
        }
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
        const auto &metrics = font.metrics();
        nlohmann::json output{{"direction", direction}, {"script", properties.script}, {"language", properties.language},
            {"ppem", {metrics.xPpem, metrics.yPpem}}, {"advance", {shaped.advanceX, shaped.advanceY}},
            {"glyphs", glyphs(font, shaped)}};
        std::cout << output.dump(2) << '\n';
        return 0;
    } catch (const std::exception &error) {
        std::cerr << "Shape probe: " << error.what() << '\n';
        return 1;
    }
}
