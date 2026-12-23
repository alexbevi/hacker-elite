// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "resources/resources.h"
#include "resources/image.h"
#include "ui/font_set.h"
#include "ui/theme.h"

namespace HackerElite {
class LoginAssets {
public:
    explicit LoginAssets(const Resources &resources, const std::vector<std::vector<std::uint8_t>> &fallbacks = {},
                         int fontPointAdjustment = 0);
    LoginAssets(const LoginAssets &source, int fontPointAdjustment);
    Theme theme;
    FontSet fonts;
    Resources::Reader graphics;
    Image terminalLogo() const;
};
} // namespace HackerElite
