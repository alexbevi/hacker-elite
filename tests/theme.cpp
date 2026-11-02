// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/theme.h"

#include <cmath>
#include <iostream>
#include <limits>
#include <locale>
#include <stdexcept>

namespace {

void require(bool condition, const char *message) {
    if (!condition)
        throw std::runtime_error(message);
}

void run() {
    HackerElite::Theme theme;
    theme.load("  NAME:  First  \r\n\tAUTHOR:\tAuthor\r\nCOMMENT: Description\r\n\r\n"
               "\t; comment\r\nA -0.25 0.5 1.25\r\nB 0 1 0\r\nA 0.5 0.7 0.9 ; trailing comment");
    require(theme.name() == "First  " && theme.author() == "Author" && theme.description() == "Description",
            "Theme metadata changed whitespace");
    auto rgb = theme.color("A").rgb();
    require(rgb.r == 128 && rgb.g == 179 && rgb.b == 230, "Duplicate or RGB rounding changed");
    require(theme.color("a").rgb().r == 0 && theme.color("a").rgb().g == 0, "Lookup is not case sensitive/black");
    theme.load("NAME: Second\rAUTHOR: Other\rCOMMENT: Merge\rA -0.25 0.5 1.25\r");
    rgb = theme.color("A").rgb();
    require(rgb.r == 0 && rgb.g == 128 && rgb.b == 255, "RGB channels were not clamped");
    require(theme.color("A").red == -0.25f && theme.color("A").blue == 1.25f, "Packing mutated floats");
    require(theme.color("B").green == 1 && theme.name() == "Second", "Reload replaced rather than merged colors");
    const std::string header = "NAME: Broken\nAUTHOR: Other\nCOMMENT: Invalid\n";
    for (const std::string &invalid : {std::string{}, std::string("NAME: Missing\nAUTHOR: Comment\n"),
            std::string("AUTHOR: Wrong\nNAME: Order\nCOMMENT: Invalid\n"),
            header + "A 0 0 1\nB 1 broken 0\n", header + "A 1 0\n",
            header + "A nan 0 0\n", header + "A 0 inf 0\n", header + "A 1e99 0 0\n",
            header + std::string("A 0\0 0 0", 9)}) {
        bool failed = false;
        try {
            theme.load(invalid);
        } catch (const std::exception &) {
            failed = true;
        }
        require(failed, "Malformed theme was accepted");
        require(theme.name() == "Second" && theme.description() == "Merge"
                && theme.color("A").red == -0.25f && theme.color("B").green == 1,
                "Failed load changed the active theme");
    }
    theme.load("NAME:\nAUTHOR:\nCOMMENT:\n");
    require(theme.name().empty() && theme.color("B").green == 1, "Empty metadata lost merge semantics");
    struct Comma : std::numpunct<char> {
        char do_decimal_point() const override { return ','; }
    };
    const auto previousLocale = std::locale::global(std::locale(std::locale::classic(), new Comma));
    theme.load("NAME: Locale\nAUTHOR:\nCOMMENT:\nA +0.25 5e-1 1.0 extra fields\n");
    std::locale::global(previousLocale);
    rgb = theme.color("A").rgb();
    require(rgb.r == 64 && rgb.g == 128 && rgb.b == 255, "Decimal/exponent/trailing fields changed");
    try {
        HackerElite::ThemeColor{std::numeric_limits<float>::infinity(), 0, 0}.rgb();
        throw std::runtime_error("Nonfinite direct color was accepted");
    } catch (const std::invalid_argument &) {
    }
}

} // namespace

int main() {
    try {
        run();
        std::cout << "Theme contracts passed\n";
        return 0;
    } catch (const std::exception &error) {
        std::cerr << "Theme: " << error.what() << '\n';
        return 1;
    }
}
