// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "content/content_set.h"
#include "ui/catalog_login.h"
#include "ui/caption_reveal.h"

namespace HackerElite {

class LoginHelp {
public:
    LoginHelp(const LoginHelp &) = delete;
    LoginHelp &operator=(const LoginHelp &) = delete;
    // Owner thread. Selection/fonts outlive this screen adapter; construction stages start atomically.
    LoginHelp(const IcuData &data, const ContentSet &content, std::string_view locale,
              const FontSet &fonts, std::uint32_t now, bool forceLocalized = false, ScriptCancellation cancellation = {});
    void update(std::uint32_t now);
    void cancel();
    bool active() const { return _caption->active(); }
    const std::string &text() const { return _caption->text(); }
    const std::string &provider() const { return _instance->provider(); }
    const CatalogLogin &scene() const { return *_scene; }

private:
    std::unique_ptr<CatalogLogin> _scene;
    std::unique_ptr<CaptionReveal> _caption;
    std::unique_ptr<BehaviorInstance> _instance;
};

} // namespace HackerElite
