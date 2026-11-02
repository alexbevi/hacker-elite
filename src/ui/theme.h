// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "ui/color.h"

#include <map>
#include <string>
#include <string_view>

namespace HackerElite {

struct ThemeColor {
    float red = 0, green = 0, blue = 0;
    Rgb rgb() const;
};

class Theme {
public:
    // Successful loads replace metadata and merge colors. Failure preserves both.
    void load(std::string_view bytes);
    const std::string &name() const { return _name; }
    const std::string &author() const { return _author; }
    const std::string &description() const { return _description; }
    // Missing names return black. References expire on successful load/destruction.
    const ThemeColor &color(std::string_view name) const;

private:
    std::string _name, _author, _description;
    std::map<std::string, ThemeColor, std::less<>> _colors;
};

} // namespace HackerElite
