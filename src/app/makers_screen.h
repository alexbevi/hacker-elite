// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "app/catalog_login_options.h"
#include "ui/message_box.h"
#include "ui/remote_text.h"

namespace HackerElite {

class MakersScreen {
public:
    MakersScreen(SDL_Renderer &renderer, const CatalogLoginData &shared);
    void event(const SDL_Event &event, std::uint32_t now);
    void update(std::uint32_t now);
    void draw();
    bool animating() const;
    bool takeExitRequest();

    ButtonManager buttons;
    MessageBox messages;

private:
    struct Member {
        std::shared_ptr<Button> control;
        RemoteText label;
        RemoteText detail;
        CatalogSelection name;
    };

    RemoteText prepare(const CatalogSelection &selection, RemoteTextStyle style, SDL_Rect bounds) const;
    void select(std::size_t member, std::uint32_t now);

    SDL_Renderer &_renderer;
    const CatalogLoginData &_shared;
    RemoteTextPainter _painter;
    MessageBoxView _dialogs;
    RemoteText _title, _exit;
    std::vector<Member> _members;
    std::shared_ptr<Button> _exitControl;
    std::shared_ptr<bool> _exitRequested = std::make_shared<bool>(false);
    std::optional<std::size_t> _selected;
    std::optional<TextBuffer> _name;
    std::optional<RemoteText> _visibleName;
    std::uint32_t _selectedAt = 0;
    std::size_t _visibleCount = 0;
};

} // namespace HackerElite
