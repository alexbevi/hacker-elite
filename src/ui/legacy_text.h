// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "ui/font.h"

namespace HackerElite {

// Recovered byte wrapping. Callers use this only for validated reference ASCII.
std::vector<std::string> wrapLegacyText(std::string_view text, int width, const Font &font);

} // namespace HackerElite
