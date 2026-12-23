// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "app/catalog_login_options.h"

namespace HackerElite {

struct ViewSource {
    ViewSource(const CatalogLoginData &login, const ContentSet &selection)
        : data(login.data), content(selection), assets(*login.assets), locale(login.locale),
          localized(login.localized), resources(*login.resources) {}

    const IcuData &data;
    const ContentSet &content;
    const LoginAssets &assets;
    const std::string &locale;
    bool localized;
    const Resources &resources;
};

} // namespace HackerElite
