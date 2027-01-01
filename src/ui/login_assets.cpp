// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/login_assets.h"

namespace HackerElite {
namespace {
Theme loadTheme(const Resources &resources) {
    const auto bytes = resources.read("graphics/theme.txt");
    Theme theme;
    theme.load(std::string_view(reinterpret_cast<const char *>(bytes.data()), bytes.size()));
    return theme;
}
} // namespace

LoginAssets::LoginAssets(const Resources &resources, const std::vector<std::vector<std::uint8_t>> &fallbacks,
                         FontSet::PointSizes sizes)
    : theme(loadTheme(resources)), fonts(resources.read("fonts/dungeon.ttf"), fallbacks, sizes),
      graphics(resources.reader()) {}

LoginAssets::LoginAssets(const LoginAssets &source, FontSet::PointSizes sizes)
    : theme(source.theme), fonts(source.fonts, sizes), graphics(source.graphics) {}

} // namespace HackerElite
