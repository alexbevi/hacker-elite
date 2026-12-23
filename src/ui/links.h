// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/game_session.h"
#include "game/tutorial_progression.h"
#include "resources/resources.h"
#include "ui/button_background.h"
#include "ui/message_box.h"
#include "ui/remote_text.h"
#include <functional>

namespace HackerElite {
struct LinkRequest {
    std::size_t index;
    std::string address;
};
class Links {
public:
    enum class Source { Saved, Directory, Company };
    struct Browser {
        const ContentSet &views;
        std::string target, page;
        TutorialRemotePage observation;
        std::function<std::string(std::string, bool)> command;
    };
    Links(SDL_Renderer &renderer, const Theme &theme, const IcuData &data, const ContentSet &content,
          std::string locale, const FontSet &fonts, ButtonManager &buttons, MessageBox &messages, GameSession &session,
          const SessionState &initial, const Resources &resources, int screenHeight, bool forceLocalized = false,
          ScriptCancellation cancellation = {}, Source source = Source::Saved,
          std::optional<Browser> browser = {}, const Links *previous = nullptr);
    ~Links();
    Links(const Links &) = delete;
    Links &operator=(const Links &) = delete;
    void start() noexcept;
    void setEventTime(std::uint32_t now) noexcept;
    void event(const SDL_Event &event, std::uint32_t now);
    void update(std::uint32_t now);
    bool animating() const;
    std::optional<LinkRequest> takeRequest();
    bool accepts(const LinkRequest &request) const;
    bool takeCloseRequest();
    Source source() const;
    TutorialRemotePage observation() const;
    bool filterFocused() const;
    void focusFilter();
    std::optional<std::string> takeError();
    void cancel();

private:
    friend class Desktop;
    std::vector<std::shared_ptr<Button>> registrations() const;
    friend class LinksView;
    struct State;
    std::shared_ptr<State> _state;
};
class LinksView {
public:
    LinksView(SDL_Renderer &renderer, const FontSet &fonts, const Theme &theme, const Links &links);
    void draw(const Links &links);

private:
    SDL_Renderer *_renderer;
    const FontSet *_fonts;
    RemoteTextPainter _headings;
    ButtonBackgrounds _backgrounds;
    TextRenderer _legacy, _shaped;
    std::array<std::array<std::unique_ptr<ImageTexture>, 3>, 3> _icons;
    std::array<std::unique_ptr<ImageTexture>, 2> _rows;
    Rgb _background, _foreground, _border;
};
}
