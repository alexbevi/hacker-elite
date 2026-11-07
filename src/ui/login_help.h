// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "ui/catalog_login.h"
#include "ui/caption_reveal.h"

namespace HackerElite {

class LoginHelp {
public:
    LoginHelp(const LoginHelp &) = delete;
    LoginHelp &operator=(const LoginHelp &) = delete;
    // Owner thread. Fonts outlive this screen adapter.
    LoginHelp(const IcuData &data, const CatalogSet &catalogs, std::string_view locale,
              const FontSet &fonts, std::uint32_t now, bool forceLocalized = false);
    void update(std::uint32_t now);
    void cancel();
    bool active() const { return _caption.active(); }
    const std::string &text() const { return _caption.text(); }
    const CatalogLogin &scene() const { return _scene; }

private:
    CatalogLogin _scene;
    CaptionReveal _caption;
};

} // namespace HackerElite
