// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/login_controls.h"
#include "ui/tooltip_layout.h"

namespace HackerElite {

LoginControls::LoginControls(const IcuData &data, const FontSet &fonts, const CatalogSet &catalogs,
                             std::string_view locale, const CatalogLogin &scene)
    : messages(data, buttons, fonts, catalogs, locale, 1024, 768, !scene.referenceEnglish()) {
    buttons.enableTooltips(data, fonts, std::string(locale), scene.tooltipLayout(), scene.referenceEnglish());
    for (const auto &area : scene.areas()) {
        if (area.mode == CatalogLogin::Area::Mode::Paint) continue;
        auto button = buttons.add(area.id, area.bounds);
        button->caption = area.caption;
        button->tooltip = area.tooltip;
        if (area.mode == CatalogLogin::Area::Mode::Passive) {
            button->on(PointerAction::Move, {});
            button->on(PointerAction::Down, {});
        }
    }
    buttons.makeEditable("userid_name");
    buttons.makeEditable("userid_code");
}

} // namespace HackerElite
