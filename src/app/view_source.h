// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "app/catalog_login_options.h"

namespace HackerElite {

struct ViewSource {
    struct Assets {
        const FontSet &fonts;
        const Theme &theme;
    };
    ViewSource(const IcuData &icu, const ContentSet &selection, Assets display, const Resources &files,
               const std::string &language, bool localize = false)
        : data(icu), content(selection), assets(display), locale(language), localized(localize), resources(files) {}
    ViewSource(const CatalogLoginData &login, const ContentSet &selection)
        : ViewSource(login.data, selection, {login.assets->fonts, login.assets->theme}, *login.resources,
                     login.locale, login.localized) {}

    const IcuData &data;
    const ContentSet &content;
    Assets assets;
    std::string locale;
    bool localized;
    const Resources &resources;
};

} // namespace HackerElite
