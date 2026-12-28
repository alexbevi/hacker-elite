// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "profiles/profile_directory.h"
#include "ui/login_input.h"

namespace HackerElite {

class CatalogLogin;

class LoginRoster {
public:
    // Owner thread. Scene, fonts, controls, messages and input outlive this owner.
    LoginRoster(const IcuData &data, const FontSet &fonts, const CatalogSet &catalogs, std::string locale,
                ButtonManager &buttons, MessageBox &messages, LoginInput &input, ProfileListing listing,
                const CatalogLogin &scene);
    ~LoginRoster();
    LoginRoster(const LoginRoster &) = delete;
    LoginRoster &operator=(const LoginRoster &) = delete;
    // Failure clears rows and reports fixed catalog feedback; no partial snapshot.
    // Refresh keeps any previously accepted field animation.
    bool refresh(ProfileListing listing);
    void cancel();
    // Diagnostics stay out of automatic logs and visible feedback.
    std::optional<std::string> takeError();
    bool animating() const;
    std::shared_ptr<Button> rowNamed(std::string_view name) const;

private:
    friend class LoginRosterView;
    struct State;
    std::shared_ptr<State> _state;
};

class LoginRosterView {
public:
    // Renderer/fonts outlive the glyph cache. Draw before message boxes.
    LoginRosterView(SDL_Renderer &renderer, const FontSet &fonts, const Theme &theme, const CatalogLogin &scene);
    void draw(const LoginRoster &roster);

private:
    SDL_Renderer *_renderer;
    TextRenderer _text;
    Rgb _background, _foreground;
    std::optional<Rgb> _highlight;
};

} // namespace HackerElite
