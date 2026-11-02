// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/font.h"
#include "resources/detail.h"

#include <algorithm>
#include <cmath>
#include <iostream>
#include <stdexcept>

namespace {

void require(bool success, const char *message) {
    if (!success)
        throw std::runtime_error(message);
}

template<class Operation>
void rejects(Operation operation) {
    try {
        operation();
    } catch (const std::exception &) {
        return;
    }
    throw std::runtime_error("Invalid font operation was accepted");
}

void run(const std::filesystem::path &path) {
    auto bytes = HackerElite::Detail::readFile(path, HackerElite::Detail::maxResourceBytes);
    HackerElite::Font font(bytes, 12);
    std::fill(bytes.begin(), bytes.end(), 0);
    bytes.clear();
    bytes.shrink_to_fit();
    const auto &a = font.glyph(U'A');
    const auto saved = a.mask;
    require(a.xMin == -2 && a.xMax == 8 && a.yMin == 0 && a.yMax == 12 && a.advance == 10,
            "Outline bounds/advance differ from fixture geometry");
    require(a.width == 10 && a.height == 12 && a.left == -2 && a.top == 12,
            "Wrong monochrome bitmap geometry");
    require(std::all_of(a.mask.begin(), a.mask.end(), [](auto value) { return value == 255; }), "Rectangle has missing pixels");
    require(font.glyph(U'V').height == 16, "Descender was lost");
    require(a.mask == saved, "FreeType slot reuse changed a cached bitmap");
    require(&font.glyph(U'\u0100') == &a, "Unicode mapping did not reuse the glyph index");
    require(font.glyph(U'\U0010ffff').index == 0, "Missing scalar did not select .notdef");
    const auto &space = font.glyph(U' ').mask;
    require(std::all_of(space.begin(), space.end(), [](auto value) { return value == 0; }), "Space has ink pixels");
    require(font.kerning(U'A', U'V') == -1 && font.kerning(U'A', U'\U0010ffff') == 0,
            "Wrong unfitted kerning or missing-glyph handling");
    const auto av = font.layoutLegacy("AV");
    require(av.width == 20 && av.advance == 19 && av.xMin == -2 && av.xMax == 18 && av.yMin == -4 && av.yMax == 12,
            "Bounds were replaced with summed advances");
    require(av.glyphs.size() == 2 && av.glyphs[0].x == -2 && av.glyphs[0].y == -11
            && av.glyphs[1].x == 10 && av.glyphs[1].y == -11, "Wrong baseline positions");
    require(font.layoutLegacy(std::string_view("A\0V", 3)).width == 10, "Legacy layout passed NUL");
    require(font.layoutLegacy(std::string(1, static_cast<char>(255))).glyphs.front().codepoint == 255,
            "Legacy byte was sign extended");
    require(font.layoutLegacy("").width == 0 && font.layoutLegacy("").glyphs.empty(), "Empty text changed bounds");
    require(font.layoutLegacy(" ").width == 0 && font.layoutLegacy("  ").width == 4
            && font.layoutLegacy("A ").width == 12, "Space bounds lost native pen semantics");
    rejects([&] { font.glyph(0xd800); });
    rejects([&] { font.kerning(0x110000, U'A'); });
    rejects([&] { font.layoutLegacy(std::string(65537, 'A')); });
    const auto valid = HackerElite::Detail::readFile(path, HackerElite::Detail::maxResourceBytes);
    for (unsigned points : {7, 8, 12}) {
        HackerElite::Font another(valid, points);
        require(another.metrics().dpi == 96, "Font resolution changed");
        if (points == 7)
            require(another.kerning(U'A', U'V') == -37.0f / 64, "Kerning was fitted to whole pixels");
    }
    require(a.mask == saved && font.layoutLegacy("AV").width == 20, "Another font changed the first instance");
    rejects([&] { HackerElite::Font invalid(valid, 0); });
    rejects([&] { HackerElite::Font invalid(valid, 257); });
    rejects([&] { HackerElite::Font invalid(valid, 12, 0); });
    rejects([&] { HackerElite::Font invalid(valid, 12, 601); });
    rejects([&] { HackerElite::Font invalid({}, 12); });
    rejects([&] { HackerElite::Font invalid({1, 2, 3, 4}, 12); });
}

} // namespace

#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
#else
int main(int argc, char *argv[]) {
#endif
    try {
        if (argc != 2)
            return 2;
        run(std::filesystem::path(argv[1]));
        std::cout << "Font contracts passed\n";
        return 0;
    } catch (const std::exception &error) {
        std::cerr << "Font contracts: " << error.what() << '\n';
        return 1;
    }
}
