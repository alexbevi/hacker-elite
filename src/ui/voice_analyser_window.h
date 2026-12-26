// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "ui/task_window.h"
#include "audio/sound_command.h"
#include "game/game_session.h"
#include "resources/resources.h"
#include "ui/remote_text.h"
#include "ui/button_manager.h"

namespace HackerElite {
class VoiceAnalyserWindow : public ReloadableTaskWindow {
  public:
    // Shared services, Desktop's phone observer and pending audio outlive this view.
    // Destruction hides the controls; Close removes the transient task.
    VoiceAnalyserWindow(SDL_Renderer &renderer, const IcuData &data, const ContentSet &content, std::string locale,
        const FontSet &fonts, const Theme &theme, const Resources &resources, ButtonManager &buttons,
        GameSession &session, TaskHandle task, std::vector<SoundCommand> &audio, std::uint32_t now, bool localized,
        std::function<std::optional<VoicePhoneObservation>()> phone, VoiceAnalyserClock clock = {},
        VoicePlaybackPreparation playback = {}, std::string target = "hacker-elite:voice-analyser-window",
        std::shared_ptr<const ContentSet> accepted = {});
    ~VoiceAnalyserWindow() override;
    VoiceAnalyserWindow(const VoiceAnalyserWindow &) = delete;
    VoiceAnalyserWindow &operator=(const VoiceAnalyserWindow &) = delete;
    TaskHandle task() const override;
    bool active() const override;
    bool animating() const override;
    std::string_view layoutView() const override;
    bool ownsLayoutControl(const std::shared_ptr<Button> &button) const override;
    void reload(std::shared_ptr<const ContentSet> content, std::uint32_t now) override;
    void setEventTime(std::uint32_t now) noexcept;
    void update(std::uint32_t now, bool inputBlocked);
    void draw() override;
    void raise() override;
  private:
    struct State;
    std::shared_ptr<State> _state;
};
} // namespace HackerElite
