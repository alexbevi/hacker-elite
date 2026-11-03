// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "content/content_set.h"
#include "profiles/profile_directory.h"
#include "ui/login_input.h"

namespace HackerElite {

class LoginRoster {
public:
    // Owner thread. Fonts, content, controls, messages and input outlive this owner.
    LoginRoster(const IcuData &data, const FontSet &fonts, const ContentSet &content, std::string locale,
                ButtonManager &buttons, MessageBox &messages, LoginInput &input, ProfileListing listing,
                bool referenceEnglish, ScriptCancellation cancellation = {});
    ~LoginRoster();
    LoginRoster(const LoginRoster &) = delete;
    LoginRoster &operator=(const LoginRoster &) = delete;
    // Failure clears rows and reports fixed catalog feedback; no partial snapshot.
    // Refresh keeps the selected VM and any previously accepted field animation.
    bool refresh(ProfileListing listing);
    void cancel();
    // Detail may contain a name echoed by Lua; automatic logs must use provider identity only.
    std::optional<std::string> takeError();
    const std::string &provider() const;
    bool animating() const;

private:
    friend class LoginRosterView;
    struct State;
    std::shared_ptr<State> _state;
};

class LoginRosterView {
public:
    // Renderer/fonts outlive the glyph cache. Draw before message boxes.
    LoginRosterView(SDL_Renderer &renderer, const FontSet &fonts, const Theme &theme);
    void draw(const LoginRoster &roster);

private:
    SDL_Renderer *_renderer;
    TextRenderer _text;
    Rgb _background, _foreground, _border;
};

} // namespace HackerElite
