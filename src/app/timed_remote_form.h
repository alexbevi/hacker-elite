// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/caption_cues.h"
#include "app/game_entry.h"
#include "game/game_session.h"
#include "ui/pane_presentation.h"

namespace HackerElite {
class TimedRemoteForm final : public OnDemandPanePresentation {
public:
    struct Inputs {
        std::string snapshot;
        std::vector<ScriptValue> compose, start;
        std::function<void(std::span<const CaptionCues::Step>)> validate;
    };

    TimedRemoteForm(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons,
                    MessageBox &messages, const GameSession &session, std::vector<std::string> route,
                    std::string_view operation, Inputs inputs, const ContentSet &views, CaptionCues::Clock clock = {});
    ~TimedRemoteForm() override;
    void start() noexcept;
    std::string_view operation() const;
    std::string_view snapshot() const;
    std::string_view address() const;
    std::string_view tag() const;
    bool current() const;
    void reload(const ContentSet &content, std::uint32_t now);
    void update(std::uint32_t now = static_cast<std::uint32_t>(SDL_GetTicks()));
    void draw() override;
    bool animating() const override;
    std::optional<int> nextWakeDelay() const override;
    bool takeRedrawRequest() override;
    TutorialRemotePage observation() const;
    std::vector<std::shared_ptr<Button>> registrations() const override;
    std::vector<SoundCommand> takeSoundCommands() override;

private:
    struct State;
    std::unique_ptr<State> _state;
};
} // namespace HackerElite
