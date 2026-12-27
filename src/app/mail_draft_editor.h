// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "app/local_pane.h"
#include <functional>

struct SDL_Renderer;
union SDL_Event;

namespace HackerElite {
struct CatalogLoginData;
class GameSession;
class ButtonManager;
class MessageBox;
class ViewForm;

class MailDraftEditor {
public:
    // The pane owns the form and disposes of the editor first.
    MailDraftEditor(SDL_Renderer &renderer, const CatalogLoginData &shared, ViewForm &view,
                    ButtonManager &buttons, MessageBox &messages, GameSession &session, const SessionDraft &draft,
                    std::uint32_t now, std::function<bool()> current, const MailPrefill *reply = nullptr);
    ~MailDraftEditor();

    void prepareReload(const MailDraftEditor &previous);
    void retainReveals(MailDraftEditor &previous) noexcept;
    std::optional<std::size_t> focusedField() const;
    void restoreFocus(std::size_t field);
    void setEventTime(std::uint32_t now);
    void activate(const std::string &action);
    bool event(const SDL_Event &event);
    void synchronizeInput();
    void update(std::uint32_t now);
    void draw();
    bool animating() const;
    void storeState();
    SessionDraft draft() const;
    bool reloadable() const;
    GameSession &session() const;
    std::optional<LocalPane::Command> takeCommand();
    const std::optional<PlaySound> &closeSound() const;
    std::optional<std::string> takeError();
    std::vector<std::shared_ptr<Button>> registrations() const;
    void cancel();

private:
    struct State;
    std::shared_ptr<State> _state;
};
}
