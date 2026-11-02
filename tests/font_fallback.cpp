// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/text_paragraph.h"
#include "resources/detail.h"

#include <algorithm>
#include <iostream>
#include <stdexcept>

namespace {

using namespace HackerElite;
constexpr auto automatic = ParagraphDirection::AutoLeftToRight;

void require(bool condition, const char *reason) {
    if (!condition) throw std::runtime_error(reason);
}

template<class F> void fails(F operation, std::string_view diagnostic) {
    try { operation(); }
    catch (const std::exception &error) {
        require(std::string_view(error.what()).find(diagnostic) != std::string_view::npos, "Unexpected fallback diagnostic");
        return;
    }
    throw std::runtime_error("Expected font failure was accepted");
}

void run(const IcuData &data, const std::filesystem::path &directory) {
    auto primary = Detail::readFile(directory / "primary.ttf", Detail::maxResourceBytes);
    auto fallback = Detail::readFile(directory / "fallback.ttf", Detail::maxResourceBytes);
    const auto marks = Detail::readFile(directory / "marks-only.ttf", Detail::maxResourceBytes);
    const auto broken = Detail::readFile(directory / "broken-liga.ttf", Detail::maxResourceBytes);
    FontCascade fonts({primary, fallback}, 12);
    primary.assign(primary.size(), 0);
    fallback.assign(fallback.size(), 0);
    const TextParagraph mixed(data, "AΑA", automatic);
    const auto shaped = mixed.shape(fonts, "en");
    require(shaped.size() == 3 && shaped[0].font == 0 && shaped[1].font == 1 && shaped[2].font == 0,
            "Fallback ignored primary preference or mixed script coverage");
    require(shaped[0].shaped.advanceX == 640 && shaped[1].shaped.advanceX == 768
            && shaped[2].shaped.glyphs[0].cluster == 3, "Fallback metrics or absolute UTF-8 clusters changed");
    require(fonts.get(1).glyphByIndex(shaped[1].shaped.glyphs[0].index).advance == 12,
            "Fallback glyph ID was not loaded from its selected face");
    const auto attached = TextParagraph(data, "A\u0301", automatic).shape(fonts, "en");
    require(attached.size() == 1 && attached[0].font == 1 && attached[0].source.last == 3
            && attached[0].shaped.glyphs.size() == 2 && attached[0].shaped.glyphs[1].index == 7
            && attached[0].shaped.glyphs[1].xOffset == -512, "Base and mark did not use one font/anchor");
    require(TextParagraph(data, "fi", automatic).shape(fonts, "en")[0].shaped.glyphs[0].index == 6,
            "Per-grapheme selection broke a primary ligature");
    require(TextParagraph(data, "AV", automatic).shape(fonts, "en")[0].shaped.advanceX == 1216,
            "Coalesced primary text lost kerning");
    const auto arabic = TextParagraph(data, "بب\u064eب", automatic).shape(fonts, "ar");
    require(arabic.size() == 3 && arabic[0].source.first == 6 && arabic[0].font == 0
            && arabic[1].source.first == 2 && arabic[1].font == 1 && arabic[2].source.first == 0
            && arabic[2].font == 0, "RTL font spans were not in visual order");
    require(arabic[0].shaped.glyphs[0].index == 11
            && std::any_of(arabic[1].shaped.glyphs.begin(), arabic[1].shaped.glyphs.end(), [](const auto &glyph) { return glyph.index == 10; })
            && arabic[2].shaped.glyphs[0].index == 9, "Arabic joining broke at font changes");
    const auto wrapped = TextParagraph(data, "ΑΑ", automatic).wrap(fonts, "el", 1280);
    require(wrapped.size() == 2 && wrapped[0].advanceX == 768 && wrapped[1].advanceX == 768
            && wrapped[0].runs[0].font == 1 && wrapped[1].runs[0].shaped.glyphs[0].cluster == 2,
            "Wrapping measured the primary face instead of the selected fallback");
    const auto defaultOnly = Detail::readFile(directory / "primary.ttf", Detail::maxResourceBytes);
    const auto complete = Detail::readFile(directory / "fallback.ttf", Detail::maxResourceBytes);
    FontCascade reversed({complete, defaultOnly}, 12);
    require(TextParagraph(data, "A", automatic).shape(reversed, "en")[0].shaped.advanceX == 768,
            "Explicit font order did not determine preference");
    FontCascade incomplete({defaultOnly, marks}, 12);
    fails([&] { TextParagraph(data, "A\u0301", automatic).shape(incomplete, "en"); }, "missing glyph");
    FontCascade third({defaultOnly, marks, complete}, 12);
    require(TextParagraph(data, "A\u0301", automatic).shape(third, "en")[0].font == 2,
            "Fallback assembled a grapheme from separate partial faces");
    FontCascade substituted({broken, complete}, 12);
    const auto repaired = TextParagraph(data, "AfiA", automatic).shape(substituted, "en");
    require(repaired.size() == 3 && repaired[0].font == 0 && repaired[1].font == 1
            && repaired[1].source.first == 1 && repaired[1].source.last == 3
            && repaired[1].shaped.glyphs[0].index == 6 && repaired[2].font == 0,
            "Post-substitution coverage did not retry the complete shaping cluster");
    const auto split = TextParagraph(data, "fi", automatic).wrap(substituted, "en", 512);
    require(split.size() == 2 && split[0].runs[0].font == 1 && split[1].runs[0].font == 1,
            "Font choices were not stable after full-paragraph coverage repair");
    try {
        Font invalidLigature(broken, 12);
        invalidLigature.shapeRun("fi", {TextDirection::LeftToRight, "Latn", "en"});
        throw std::runtime_error("Missing ligature did not report coverage");
    } catch (const FontCoverageError &error) {
        require(error.range().first == 0 && error.range().last == 2, "Coverage error lost the complete cluster range");
    }
    fails([&] { TextParagraph(data, "B", automatic).shape(fonts, "en"); }, "missing glyph");
    require(mixed.shape(fonts, "en")[1].font == 1, "Rejected coverage corrupted reusable font selection");
    fails([&] { FontCascade invalid({}, 12); }, "1..16");
    fails([&] { FontCascade invalid(std::vector<std::vector<std::uint8_t>>(17), 12); }, "1..16");
    fails([&] { FontCascade invalid({defaultOnly, {0, 1, 2}}, 12); }, "Open font");
    Font only(defaultOnly, 12);
    FontCascade one({defaultOnly}, 12);
    const auto original = TextParagraph(data, "AV AV", automatic).wrap(only, "en", 1216);
    const auto cascade = TextParagraph(data, "AV AV", automatic).wrap(one, "en", 1216);
    require(original.size() == cascade.size() && original[0].advanceX == cascade[0].advanceX
            && original[0].last == cascade[0].last && cascade[0].runs[0].font == 0,
            "Single-face cascade changed the existing layout contract");
    const auto retained = [&] {
        FontCascade temporary({complete}, 12);
        return mixed.shape(temporary, "en");
    }();
    require(retained[0].shaped.advanceX == 768 && retained[1].shaped.glyphs[0].index == 2,
            "Numeric fallback results borrowed destroyed font storage");
}

} // namespace

#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
#else
int main(int argc, char *argv[]) {
#endif
    try {
        if (argc != 3) return 2;
        const IcuData data{std::filesystem::path(argv[1])};
        run(data, std::filesystem::path(argv[2]));
        std::cout << "Font fallback contracts passed\n";
        return 0;
    } catch (const std::exception &error) {
        std::cerr << "Font fallback contract: " << error.what() << '\n';
        return 1;
    }
}
