// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/text_paragraph.h"
#include "resources/detail.h"

#include <algorithm>
#include <array>
#include <fstream>
#include <iostream>
#include <sstream>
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
        require(std::string_view(error.what()).find(diagnostic) != std::string_view::npos,
                "Paragraph error did not identify its contract");
        return;
    }
    throw std::runtime_error("Expected paragraph error was accepted");
}

void append(std::string &text, unsigned scalar) {
    if (scalar < 0x80) text += static_cast<char>(scalar);
    else if (scalar < 0x800) {
        text += static_cast<char>(0xc0 | (scalar >> 6));
        text += static_cast<char>(0x80 | (scalar & 63));
    } else if (scalar < 0x10000) {
        text += static_cast<char>(0xe0 | (scalar >> 12));
        text += static_cast<char>(0x80 | ((scalar >> 6) & 63));
        text += static_cast<char>(0x80 | (scalar & 63));
    } else {
        text += static_cast<char>(0xf0 | (scalar >> 18));
        text += static_cast<char>(0x80 | ((scalar >> 12) & 63));
        text += static_cast<char>(0x80 | ((scalar >> 6) & 63));
        text += static_cast<char>(0x80 | (scalar & 63));
    }
}

void conformance(const IcuData &data, const std::filesystem::path &path) {
    std::ifstream file(path);
    require(file.good(), "Missing pinned bidi test data");
    std::string line;
    std::size_t checked = 0, rejected = 0, lineNumber = 0;
    while (std::getline(file, line)) {
        ++lineNumber;
        if (line.empty() || line[0] == '#') continue;
        std::array<std::string, 5> fields;
        std::istringstream row(line);
        for (auto &field : fields) std::getline(row, field, ';');
        std::string text;
        std::vector<std::size_t> bytes;
        unsigned scalar;
        bool unsupported = false;
        std::istringstream values(fields[0]);
        while (values >> std::hex >> scalar) {
            bytes.push_back(text.size());
            unsupported |= scalar == 0 || scalar == 9 || scalar == 10 || scalar == 11 || scalar == 12
                || scalar == 13 || scalar == 0x85 || scalar == 0x2028 || scalar == 0x2029
                || (scalar >= 0x1c && scalar <= 0x1e);
            append(text, scalar);
        }
        const auto base = std::stoi(fields[1]);
        const auto direction = base == 2 ? automatic : base == 1 ? ParagraphDirection::RightToLeft : ParagraphDirection::LeftToRight;
        if (unsupported) {
            fails([&] { TextParagraph paragraph(data, text, direction); },
                  text.find('\0') != text.npos ? "without NUL" : "separator");
            ++rejected;
            continue;
        }
        const TextParagraph paragraph(data, text, direction);
        std::vector<bool> omitted;
        std::istringstream levels(fields[3]);
        std::string value;
        while (levels >> value) omitted.push_back(value == "x");
        std::vector<int> actual;
        for (const auto index : paragraph.visualOrder()) {
            const auto &run = paragraph.runs()[index];
            std::vector<int> part;
            const auto first = std::lower_bound(bytes.begin(), bytes.end(), run.first) - bytes.begin();
            const auto last = std::lower_bound(bytes.begin(), bytes.end(), run.last) - bytes.begin();
            for (auto i = first; i < last; ++i) if (!omitted[i]) part.push_back(static_cast<int>(i));
            if (run.level & 1) std::reverse(part.begin(), part.end());
            actual.insert(actual.end(), part.begin(), part.end());
        }
        std::vector<int> expected;
        std::istringstream order(fields[4]);
        int index;
        while (order >> index) expected.push_back(index);
        if (actual != expected || paragraph.baseLevel() != std::stoi(fields[2]))
            throw std::runtime_error("BidiCharacterTest order/base mismatch at line " + std::to_string(lineNumber));
        ++checked;
    }
    require(checked > 90000, "Pinned bidi vectors were not exercised");
    std::cout << "BidiCharacterTest: " << checked << " orders/base levels matched; " << rejected << " unsupported inputs rejected\n";
}

void contracts(const IcuData &data, const std::filesystem::path &path) {
    Font font(Detail::readFile(path, Detail::maxResourceBytes), 12);
    const ShapingText context("ببب");
    const RunProperties arabic{TextDirection::RightToLeft, "Arab", "ar"};
    for (std::size_t i = 0; i < 3; ++i) {
        const auto shaped = font.shapeRange(context, i * 2, i * 2 + 2, arabic);
        require(shaped.glyphs.size() == 1 && shaped.glyphs[0].index == 9 + i
                && shaped.glyphs[0].cluster == i * 2, "Cross-run Arabic context or absolute byte clusters failed");
    }
    require(font.shapeRun("ب", arabic).glyphs[0].index == 8, "Isolated Arabic fixture changed");
    fails([&] { font.shapeRange(context, 1, 2, arabic); }, "scalar-aligned");
    fails([&] { font.shapeRange(context, 4, 2, arabic); }, "scalar-aligned");
    fails([&] { ShapingText invalid(std::string("A\xff", 2)); }, "invalid UTF-8");
    fails([&] { ShapingText invalid(std::string(1024 * 1024 + 1, 'A')); }, "1 MiB");
    const ShapingText large(std::string(65537, 'A'));
    fails([&] { font.shapeRange(large, 0, large.text().size(), {TextDirection::LeftToRight, "Latn", "en"}); }, "65536");
    const TextParagraph paragraph(data, "AبببΑ", automatic);
    require(paragraph.baseLevel() == 0 && paragraph.runs().size() == 3, "Mixed paragraph itemization failed");
    const auto shaped = paragraph.shape(font, "en");
    require(shaped.size() == 3 && shaped[1].source.script == "Arab" && shaped[1].source.level == 1
            && shaped[1].shaped.glyphs[0].cluster == 5 && shaped[2].shaped.glyphs[0].cluster == 7,
            "Paragraph shaping lost script/direction or UTF-8 coordinates");
    const TextParagraph brackets(data, "A(Α)A", automatic);
    require(brackets.runs().size() == 3 && brackets.runs()[0].last == 2
            && brackets.runs()[2].first == 4 && brackets.runs()[2].script == "Latn",
            "Closing bracket did not retain its opener's enclosing script");
    for (const auto text : {"A(Α]Α)A", "A\u3008Α\u232aA"}) {
        const TextParagraph paired(data, text, automatic);
        require(paired.runs().back().script == "Latn" && paired.runs().back().last - paired.runs().back().first > 1,
                "Unmatched/canonically equivalent brackets lost enclosing script");
    }
    const TextParagraph isolatedBracket(data, "A(\u2067Α)\u2069)A", automatic);
    bool isolatedCloser = false;
    for (const auto &run : isolatedBracket.runs())
        if (run.first <= 7 && run.last > 7) isolatedCloser = run.script == "Grek";
    require(isolatedCloser, "Bracket matching crossed an isolate boundary");
    const auto mirrored = TextParagraph(data, "(ب)", automatic).shape(font, "ar");
    require(mirrored.size() == 1 && mirrored[0].shaped.glyphs[0].index == 12
            && mirrored[0].shaped.glyphs[2].index == 13, "RTL shaping did not mirror paired glyphs");
    const TextParagraph inherited(data, "A\u05b0", automatic);
    require(inherited.runs().size() == 1 && inherited.runs()[0].script == "Latn", "Combining mark split from its base script");
    const TextParagraph extensions(data, "ーア", automatic);
    require(extensions.runs().size() == 1 && extensions.runs()[0].script == "Kana", "Script_Extensions did not follow compatible context");
    const TextParagraph supplementary(data, "A𐐀Α", automatic);
    require(supplementary.runs().size() == 3 && supplementary.runs()[1].first == 1
            && supplementary.runs()[1].last == 5 && supplementary.runs()[1].script == "Dsrt",
            "UTF-16 supplementary offsets escaped into byte ranges");
    const TextParagraph neutral(data, " ", ParagraphDirection::AutoRightToLeft);
    require(neutral.baseLevel() == 1, "Neutral paragraph ignored explicit auto fallback");
    const TextParagraph empty(data, "", automatic);
    require(empty.runs().empty() && empty.visualOrder().empty() && empty.shape(font, "en").empty(), "Empty paragraph failed");
    fails([&] { empty.shape(font, "en_US"); }, "language tag");
    for (const auto text : {"A\n", "A\t", "A\u2029"})
        fails([&] { TextParagraph invalid(data, text, automatic); }, "separator");
    const TextParagraph missing(data, "AB", automatic);
    fails([&] { missing.shape(font, "en"); }, "missing glyph");
    require(paragraph.shape(font, "en")[1].shaped.glyphs[0].index == 11, "Rejected paragraph corrupted reusable font");
}

} // namespace

#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
#else
int main(int argc, char *argv[]) {
#endif
    try {
        if (argc != 4) return 2;
        const auto file = std::filesystem::path(argv[1]);
        {
            const auto retained = [&] {
                const IcuData data(file);
                contracts(data, std::filesystem::path(argv[2]));
                conformance(data, std::filesystem::path(argv[3]));
                return TextParagraph(data, "Aب", automatic);
            }();
            const auto copy = retained;
            require(copy.text() == "Aب" && copy.runs().size() == 2, "Copied paragraph lost its input/runs");
            fails([&] { IcuData duplicate(file); }, "One runtime");
        }
        const IcuData reopened(file);
        require(TextParagraph(reopened, "A", automatic).runs().size() == 1, "Paragraph runtime did not clean up/reinitialize");
        std::cout << "Paragraph contracts passed\n";
        return 0;
    } catch (const std::exception &error) {
        std::cerr << "Paragraph contract: " << error.what() << '\n';
        return 1;
    }
}
