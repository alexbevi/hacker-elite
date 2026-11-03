/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#include "ui/login_controls.h"

namespace HackerElite {

LoginControls::LoginControls(const IcuData &data, const FontSet &fonts, const CatalogSet &catalogs,
                             std::string_view locale, const CatalogLogin &scene)
    : messages(data, buttons, fonts, catalogs, locale, 1024, 768, !scene.referenceEnglish()) {
    buttons.enableTooltips(data, fonts, std::string(locale), 768, scene.referenceEnglish());
    const auto text = [&](std::string_view id) { return catalogs.lookup(locale, "org.hackerelite.base:" + std::string(id)).message.text; };
    const auto passive = [&](std::string id, SDL_Rect bounds) {
        auto b = buttons.add(std::move(id), bounds);
        b->on(PointerAction::Move, {}); b->on(PointerAction::Down, {});
    };
    passive("mainmenu_background", {342, 75, 425, 60});
    constexpr std::string_view keys[]{"login.new-user", "login.retire", "login.options", "login.exit"};
    constexpr int offsets[]{95, 68, 81, 45}, widths[]{100, 50, 80, 50};
    for (std::size_t i = 0; i < 4; ++i) {
        const int y = 432 + static_cast<int>(i) * 40;
        auto icon = buttons.add(std::string(loginImageControls[i]), {960, y, 32, 32});
        icon->tooltip = text(std::string(keys[i]) + (i == 1 ? ".icon-tooltip" : ".tooltip"));
        const auto bounds = scene.referenceEnglish() ? SDL_Rect{960 - offsets[i], y + 5, widths[i], 20} : scene.boxes()[i].bounds;
        auto label = buttons.add(icon->id() + "_text", bounds);
        label->caption = text(std::string(keys[i]) + ".label");
        label->tooltip = text(std::string(keys[i]) + (i == 1 ? ".label-tooltip" : ".tooltip"));
    }
    const bool native = scene.referenceEnglish();
    buttons.add("userid_image", native ? SDL_Rect{402, 424, 220, 120} : SDL_Rect{362, 424, 300, 180});
    auto name = buttons.add("userid_name", native ? SDL_Rect{461, 479, 147, 15} : SDL_Rect{374, 486, 276, 18});
    name->tooltip = text("login.username.tooltip");
    auto code = buttons.add("userid_code", native ? SDL_Rect{461, 505, 147, 15} : SDL_Rect{374, 530, 276, 18});
    code->tooltip = text("login.password.tooltip");
    passive("userid_message", {402, 549, 120, 15});
    auto proceed = buttons.add("userid_proceed", native ? SDL_Rect{542, 549, 80, 15} : SDL_Rect{512, 562, 138, 28});
    proceed->caption = text("login.proceed.label"); proceed->tooltip = text("login.proceed.tooltip");
    passive("texthelp", native ? SDL_Rect{402, 320, 240, 80} : scene.boxes()[5].bounds);
    passive("usernames_title", native ? SDL_Rect{56, 432, 272, 32} : scene.boxes()[4].bounds);
    buttons.makeEditable("userid_name");
    buttons.makeEditable("userid_code");
    passive("login_int_version", {984, 753, 40, 15});
}

} // namespace HackerElite
