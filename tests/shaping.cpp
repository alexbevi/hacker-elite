// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/font.h"
#include "resources/detail.h"

#include <iostream>
#include <limits>
#include <stdexcept>

namespace {

using namespace HackerElite;
const RunProperties latin{TextDirection::LeftToRight, "Latn", "en"};
const RunProperties arabic{TextDirection::RightToLeft, "Arab", "ar"};

void require(bool condition, const char *reason) {
    if (!condition) throw std::runtime_error(reason);
}

template<class F> void fails(F operation, std::string_view diagnostic) {
    try { operation(); }
    catch (const std::exception &error) {
        require(std::string_view(error.what()).find(diagnostic) != std::string_view::npos,
                "Shaping failure did not identify the expected contract");
        return;
    }
    throw std::runtime_error("Expected shaping failure was accepted");
}

void run(const std::filesystem::path &path) {
    auto retained = [&] {
        auto bytes = Detail::readFile(path, Detail::maxResourceBytes);
        Font font(bytes, 12);
        bytes.assign(bytes.size(), 0);
        const auto legacy = font.layoutLegacy("AV");
        const auto kerning = font.shapeRun("AV", latin);
        require(kerning.glyphs.size() == 2 && kerning.advanceX == 1216 && kerning.advanceY == 0,
                "GPOS pair kerning was not applied");
        require(kerning.glyphs[0].index == 2 && kerning.glyphs[0].xAdvance == 576
                && kerning.glyphs[1].index == 3 && kerning.glyphs[1].cluster == 1
                && kerning.glyphs[1].unsafeToBreak, "Kerning glyph positions or break flags changed");
        std::string input = "fi";
        const auto ligature = font.shapeRun(input, latin);
        input.assign(4096, 'V');
        require(ligature.glyphs.size() == 1 && ligature.glyphs[0].index == 6
                && ligature.glyphs[0].cluster == 0 && ligature.advanceX == 640,
                "Ligature substitution or copied output ownership failed");
        const auto &bitmap = font.glyphByIndex(ligature.glyphs[0].index);
        require(bitmap.index == 6 && bitmap.width == 7 && bitmap.height == 12
                && bitmap.mask.size() == 84, "Shaped glyph ID did not address the ligature bitmap");
        const auto mask = bitmap.mask;
        font.glyphByIndex(11);
        font.glyph(U'A');
        const auto mark = font.shapeRun("A\u0301", latin);
        require(mark.glyphs.size() == 2 && mark.glyphs[0].cluster == 0 && mark.glyphs[1].cluster == 0
                && mark.glyphs[1].index == 7 && mark.glyphs[1].xAdvance == 0
                && mark.glyphs[1].xOffset == -384 && mark.glyphs[1].yOffset == 768,
                "Mark attachment or shared UTF-8 cluster failed");
        const auto joined = font.shapeRun("ببب", arabic);
        require(joined.glyphs.size() == 3 && joined.advanceX == 1920, "Arabic run advance failed");
        for (std::size_t i = 0; i < 3; ++i)
            require(joined.glyphs[i].index == 11 - i && joined.glyphs[i].cluster == 4 - 2 * i,
                    "Arabic contextual forms or RTL visual/byte order failed");
        const auto greek = font.shapeRun("Α", {TextDirection::LeftToRight, "Grek", "el"});
        require(greek.glyphs.size() == 1 && greek.glyphs[0].index == 2, "Explicit non-Latin script failed");
        require(font.shapeRun("i", latin).glyphs[0].index == 5
                && font.shapeRun("i", {TextDirection::LeftToRight, "Latn", "tr"}).glyphs[0].index == 3,
                "Explicit language did not select the font's locl feature");
        require(font.shapeRun("", latin).glyphs.empty(), "Empty run emitted glyphs");
        require(font.shapeRun("\u200d", latin).glyphs.empty(), "Default-ignorable glyph was retained");
        require(font.shapeRun("A\u200d", latin).advanceX == 640, "Ignorable affected visible advance");

        for (const auto &text : {std::string("\xff", 1), std::string("\xc0\xaf", 2),
                                 std::string("\xed\xa0\x80", 3), std::string("\xe2\x82", 2)})
            fails([&] { font.shapeRun(text, latin); }, "invalid UTF-8");
        fails([&] { font.shapeRun("\ufffd", latin); }, "missing glyph");
        fails([&] { font.shapeRun("B", latin); }, "missing glyph");
        fails([&] { font.shapeRun("AΑ", latin); }, "another script");
        fails([&] { font.shapeRun("A\n", latin); }, "line separator");
        fails([&] { font.shapeRun("A\u202b", latin); }, "bidi controls");
        fails([&] { font.shapeRun(std::string("A\0V", 3), latin); }, "without NUL");
        fails([&] { font.shapeRun(std::string(65537, 'A'), latin); }, "65536");
        fails([&] { font.shapeRun("A", {}); }, "horizontal direction");
        fails([&] { font.shapeRun("A", {TextDirection::LeftToRight, "latn", "en"}); }, "script tag");
        fails([&] { font.shapeRun("A", {TextDirection::LeftToRight, "Latn", "en_US"}); }, "language tag");
        fails([&] { font.glyphByIndex(std::numeric_limits<std::uint32_t>::max()); }, "glyph count");
        require(font.glyphByIndex(6).mask == mask, "Shaping changed an owned cached mask");
        const auto after = font.layoutLegacy("AV");
        require(legacy.advance == after.advance && legacy.width == after.width
                && legacy.glyphs[1].x == after.glyphs[1].x,
                "Shaping or failures changed the legacy font path");
        require(font.shapeRun("fi", latin).glyphs[0].index == 6, "A failed run corrupted the reusable shaper");
        return ligature;
    }();
    require(retained.glyphs[0].index == 6 && retained.advanceX == 640, "Result borrowed destroyed font storage");
    Font small(Detail::readFile(path, Detail::maxResourceBytes), 8);
    require(small.shapeRun("A", latin).advanceX == static_cast<std::int64_t>(small.glyph(U'A').advance * 64),
            "Shaper advance loading differs from the monochrome glyph cache");
}

} // namespace

#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
#else
int main(int argc, char *argv[]) {
#endif
    try {
        if (argc != 2) return 2;
        run(std::filesystem::path(argv[1]));
        std::cout << "Shaping contracts passed\n";
        return 0;
    } catch (const std::exception &error) {
        std::cerr << "Shaping contract: " << error.what() << '\n';
        return 1;
    }
}
