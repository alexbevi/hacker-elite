// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "ui/text_paragraph.h"

namespace HackerElite {

struct UnicodePreview {
    // Explicit developer inputs, prepared before SDL starts. No retail or catalog lookup.
    UnicodePreview(int argc, char *const argv[], int first);
    FontCascade fonts;
    std::vector<TextLine> lines;
    int width, ascent, lineHeight;
};

} // namespace HackerElite
