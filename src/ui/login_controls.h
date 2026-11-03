// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "ui/catalog_login.h"
#include "ui/message_box.h"

namespace HackerElite {

class LoginControls {
public:
    LoginControls(const IcuData &data, const FontSet &fonts, const CatalogSet &catalogs,
                  std::string_view locale, const CatalogLogin &scene);
    ButtonManager buttons;
    MessageBox messages;
};

} // namespace HackerElite
