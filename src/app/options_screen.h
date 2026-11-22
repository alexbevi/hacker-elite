// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "app/catalog_login_options.h"
#include "ui/button_background.h"
#include "ui/message_box.h"
#include "ui/remote_text.h"

namespace HackerElite {

class OptionsScreen {
public:
    enum class Request { Apply, Cancel };

    OptionsScreen(SDL_Renderer &renderer, const CatalogLoginData &shared, PreferenceValues initial);
    void event(const SDL_Event &event);
    void update(std::uint32_t now);
    void draw();
    std::optional<Request> takeRequest();
    const PreferenceValues &values() const { return _values; }

    ButtonManager buttons;
    MessageBox messages;

private:
    struct Control {
        std::shared_ptr<Button> button;
        std::vector<RemoteText> labels;
        unsigned selected = 0;
    };
    RemoteText label(std::string_view key, SDL_Rect bounds, RemoteTextStyle style) const;
    Control &add(std::string id, SDL_Rect bounds, std::string_view label, Button::Callback action);
    void select(std::string_view id, unsigned index);

    SDL_Renderer &_renderer;
    const CatalogLoginData &_shared;
    PreferenceValues _values;
    std::optional<Request> _request;
    ButtonBackgrounds _backgrounds;
    RemoteTextPainter _text;
    MessageBoxView _messageView;
    Rgb _border;
    std::vector<RemoteText> _labels;
    std::vector<Control> _controls;
};

} // namespace HackerElite
