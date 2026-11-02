// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/text_paragraph.h"
#include "i18n/text_buffer.h"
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
        require(std::string_view(error.what()).find(diagnostic) != std::string_view::npos, "Unexpected wrapping diagnostic");
        return;
    }
    throw std::runtime_error("Expected wrap error was accepted");
}

void partitions(const IcuData &data, const TextParagraph &text, const std::vector<TextLine> &lines, std::int64_t width) {
    const TextBuffer buffer(data, std::string(text.text()));
    std::size_t offset = 0;
    for (const auto &line : lines) {
        require(line.first == offset && line.last >= line.first && line.contentLast <= line.last,
                "Lines lost or overlapped source bytes");
        for (const auto boundary : {line.first, line.last, line.contentLast})
            require(std::binary_search(buffer.byteOffsets().begin(), buffer.byteOffsets().end(), boundary),
                    "Line split a grapheme");
        require(line.overflow == (line.advanceX > width), "Overflow reporting lost measured width");
        std::int64_t advance = 0;
        for (const auto &run : line.runs) {
            advance += run.shaped.advanceX;
            for (const auto &glyph : run.shaped.glyphs)
                require(glyph.cluster >= line.first && glyph.cluster < line.contentLast,
                        "Line glyph lost its absolute source cluster");
        }
        require(advance == line.advanceX, "Line width does not match its returned shaping");
        offset = line.last;
    }
    require(offset == text.text().size(), "Lines did not consume the entire source");
}

void run(const IcuData &data, const std::filesystem::path &file) {
    Font font(Detail::readFile(file, Detail::maxResourceBytes), 12);
    const TextParagraph words(data, "AV AV", automatic);
    const auto lines = words.wrap(font, "en", 1216);
    require(lines.size() == 2 && lines[0].last == 3 && lines[0].contentLast == 2
            && lines[0].advanceX == 1216 && !lines[0].overflow, "Words or hanging-space width failed");
    partitions(data, words, lines, 1216);
    const TextParagraph ligature(data, "fi", automatic);
    require(ligature.wrap(font, "en", 640).size() == 1, "Whole ligature was not measured as a ligature");
    const auto split = ligature.wrap(font, "en", 512);
    require(split.size() == 2 && split[0].last == 1 && split[0].advanceX == 512
            && split[1].advanceX == 256 && split[0].runs[0].shaped.glyphs[0].index == 4
            && split[1].runs[0].shaped.glyphs[0].index == 5, "Emergency break reused a ligature instead of reshaping");
    partitions(data, ligature, split, 512);
    const auto partial = TextParagraph(data, "Afi", automatic).wrap(font, "en", 1200);
    require(partial.size() == 2 && partial[0].last == 2 && partial[0].advanceX == 1152,
            "Ligature prediction left a fitting emergency grapheme on the next line");
    const auto backedOff = TextParagraph(data, "AVAV", automatic).wrap(font, "en", 1800);
    require(backedOff.size() == 2 && backedOff[0].last == 2 && backedOff[0].advanceX == 1216,
            "Wrapping did not back off after cross-break kerning changed the measured line");
    const auto kern = TextParagraph(data, "AV", automatic).wrap(font, "en", 600);
    require(kern.size() == 2 && kern[0].advanceX == 640 && kern[0].overflow,
            "Line retained cross-break kerning or hid an oversized grapheme");
    const TextParagraph mark(data, "A\u0301A", automatic);
    const auto marked = mark.wrap(font, "en", 640);
    require(marked.size() == 2 && marked[0].last == 3 && marked[0].runs[0].shaped.glyphs.size() == 2,
            "Combining sequence split during wrapping");
    partitions(data, mark, marked, 640);
    const TextParagraph arabic(data, "ببب", automatic);
    const auto joined = arabic.wrap(font, "ar", 640);
    require(joined.size() == 3, "Arabic emergency wrapping failed");
    for (std::size_t i = 0; i < joined.size(); ++i)
        require(joined[i].runs[0].shaped.glyphs[0].index == 9 + i,
                "Soft wrapping disconnected Arabic joining context");
    partitions(data, arabic, joined, 640);
    const TextParagraph mixed(data, "Aب A", automatic);
    const auto bidi = mixed.wrap(font, "en", 1280);
    require(bidi.size() == 2 && bidi[0].last == 4 && bidi[0].runs.back().source.level == 0
            && bidi[0].runs.back().shaped.glyphs.empty(), "Line bidi did not reset trailing whitespace to the paragraph base");
    partitions(data, mixed, bidi, 1280);
    const auto rtlLines = TextParagraph(data, "ب Aب", automatic).wrap(font, "ar", 640);
    require(rtlLines.size() == 3 && rtlLines[1].runs[0].source.level == 2,
            "A wrapped line was rebased from its substring instead of the parent paragraph");
    const auto overridden = TextParagraph(data, "ب\u202dب\u202cبA", automatic).shape(font, "ar");
    std::size_t arabicGlyphs = 0;
    for (const auto &run : overridden)
        for (const auto &glyph : run.shaped.glyphs)
            if (run.source.script == "Arab") {
                require(glyph.index == 8, "Shaping joined across resolved embedding-level boundaries");
                ++arabicGlyphs;
            }
    require(arabicGlyphs == 3, "Override fixture did not exercise all level runs");
    const TextParagraph isolated(data, "\u2067ببب\u2069 A", automatic);
    const auto isolatedLines = isolated.wrap(font, "en", 640);
    require(isolatedLines[0].advanceX == 640, "Leading isolate produced an empty line");
    partitions(data, isolated, isolatedLines, 640);
    const TextParagraph cjk(data, "一二一", automatic);
    require(cjk.lineBreaks("ja") == std::vector<std::size_t>({0, 3, 6, 9}), "CJK break opportunities were not byte offsets");
    require(cjk.wrap(font, "ja", 640).size() == 3, "CJK wrapping used spaces or bytes as characters");
    require(TextParagraph(data, "A\u00a0A", automatic).lineBreaks("en") == std::vector<std::size_t>({0, 4}),
            "NBSP became an ordinary word break");
    require(TextParagraph(data, "f\u00adi", automatic).lineBreaks("en") == std::vector<std::size_t>({0, 4}),
            "A hidden soft hyphen enabled an unpainted discretionary break");
    const auto spaces = TextParagraph(data, "   ", automatic).wrap(font, "en", 1);
    require(spaces.size() == 1 && spaces[0].advanceX == 0 && spaces[0].contentLast == 0, "Blank space paragraph did not progress");
    const auto empty = TextParagraph(data, "", automatic).wrap(font, "en", 64);
    require(empty.size() == 1 && empty[0].first == 0 && empty[0].last == 0, "Empty paragraph needs one empty line");
    for (auto width : {std::int64_t{0}, std::int64_t{-1}, std::int64_t{32767 * 64 + 1}})
        fails([&] { words.wrap(font, "en", width); }, "Wrap width");
    fails([&] { words.wrap(font, "zz", 640); }, "Language is absent");
    fails([&] { TextParagraph(data, "AB", automatic).wrap(font, "en", 640); }, "missing glyph");
    require(words.wrap(font, "en", 1216).size() == 2, "Rejected wrap corrupted the paragraph/font");
    const ShapingText context("ببب");
    const auto clipped = font.shapeRange(context, {2, 4}, {TextDirection::RightToLeft, "Arab", "ar"}, {2, 4});
    require(clipped.glyphs[0].index == 8 && clipped.glyphs[0].cluster == 2, "Context clipping lost joining bounds or absolute clusters");
    fails([&] { font.shapeRange(context, {2, 4}, {TextDirection::RightToLeft, "Arab", "ar"}, {3, 5}); }, "scalar-aligned");
    const TextParagraph longWord(data, std::string(70000, 'A'), automatic);
    const auto longLines = longWord.wrap(font, "en", 32000 * 64);
    require(longLines.size() > 1 && longLines.back().last == 70000, "Long word failed before wrapping could split the shaping range");
    partitions(data, longWord, longLines, 32000 * 64);
}

} // namespace

#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
#else
int main(int argc, char *argv[]) {
#endif
    try {
        if (argc != 3) return 2;
        const auto retained = [&] {
            const IcuData data{std::filesystem::path(argv[1])};
            run(data, std::filesystem::path(argv[2]));
            return TextParagraph(data, "AV AV", automatic);
        }();
        const auto copy = retained;
        Font font(Detail::readFile(std::filesystem::path(argv[2]), Detail::maxResourceBytes), 12);
        require(copy.wrap(font, "en", 1216).size() == 2, "Copied paragraph lost the runtime needed for later wrapping");
        std::cout << "Wrapping contracts passed\n";
        return 0;
    } catch (const std::exception &error) {
        std::cerr << "Wrapping contract: " << error.what() << '\n';
        return 1;
    }
}
