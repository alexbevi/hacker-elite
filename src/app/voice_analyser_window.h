// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "ui/task_window.h"
#include "audio/sound_command.h"
#include "game/game_session.h"

struct SDL_Renderer;

namespace HackerElite {
struct CatalogLoginData;
class ButtonManager;
class MessageBox;
class VoiceAnalyserWindow : public TaskWindow {
  public:
    // Shared services, Desktop's phone observer and pending audio outlive this view.
    // Destruction hides the controls; Close removes the transient task.
    VoiceAnalyserWindow(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons,
        MessageBox &messages, GameSession &session, TaskHandle task, std::vector<SoundCommand> &audio,
        std::uint32_t now, TaskWindowActionHandler routeAction,
        std::function<std::optional<VoicePhoneObservation>()> phone, VoiceAnalyserClock clock = {},
        VoicePlaybackPreparation playback = {}, std::string target = "hacker-elite:voice-analyser-window",
        std::shared_ptr<const ContentSet> accepted = {});
    ~VoiceAnalyserWindow() override;
    VoiceAnalyserWindow(const VoiceAnalyserWindow &) = delete;
    VoiceAnalyserWindow &operator=(const VoiceAnalyserWindow &) = delete;
    TaskHandle task() const override;
    bool active() const override;
    bool animating() const override;
    bool followsPointer() const override;
    void onFocusSelection() override;
    std::string_view layoutView() const override;
    std::string_view inputPreparationPhase() const override;
    void prepareInput(std::uint32_t now) noexcept override;
    TaskWindowService updateService() const override { return {"voice-analyser"}; }
    void serviceUpdate(std::uint32_t now, bool inputBlocked) override { update(now, inputBlocked); }
    void update(std::uint32_t now, bool inputBlocked);
    void draw() override;
    void raise() override;
  private:
    LayoutControls layoutControls() const override;
    void reloadLayout(std::shared_ptr<const ContentSet> content, std::uint32_t now) override;
    struct State;
    std::shared_ptr<State> _state;
};
} // namespace HackerElite
