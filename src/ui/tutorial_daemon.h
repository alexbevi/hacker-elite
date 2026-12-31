// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "ui/task_window.h"
#include "game/game_session.h"
#include "resources/resources.h"
#include "ui/button_background.h"
#include "ui/remote_text.h"

namespace HackerElite {
// Presentation only. Shared services and session outlive this task view.
class TutorialDaemon : public ReloadableTaskWindow {
public:
    struct FrameServices {
        std::function<TutorialObservation()> observe;
        std::function<void(std::string_view)> reportFailure;
    };
    TutorialDaemon(SDL_Renderer &renderer, const IcuData &data, const ContentSet &content, std::string locale,
                   const FontSet &fonts, const Theme &theme, const Resources &resources, ButtonManager &buttons,
                   GameSession &session, TaskHandle task, std::uint32_t now, bool forceLocalized,
                   std::string target, std::optional<TutorialObservation> recreate, TaskWindowActionHandler routeAction,
                   FrameServices services, std::shared_ptr<const ContentSet> accepted = {});
    ~TutorialDaemon() override;
    TutorialDaemon(const TutorialDaemon &) = delete;
    TutorialDaemon &operator=(const TutorialDaemon &) = delete;
    TaskHandle task() const override;
    // Processes UI intents and displays the last accepted rule outcome. Never
    // ticks the rule.
    TaskWindowService updateService() const override { return {"tutorial"}; }
    void serviceUpdate(std::uint32_t now, bool inputBlocked) override;
    // After shared pointer dispatch, including releases outside the title.
    void pointerEvent(const SDL_Event &event, bool inputBlocked) override;
    bool capturingPointer() const override;
    void draw() override;
    void appendHintBounds(std::vector<SDL_Rect> &bounds) const;
    void raise() override;
    bool active() const override;
    bool animating() const override;
    std::string_view layoutView() const override;
    bool ownsLayoutControl(const std::shared_ptr<Button> &button) const override;
    void reload(std::shared_ptr<const ContentSet> content, std::uint32_t now) override;
    void cancel();

private:
    struct State;
    std::shared_ptr<State> _state;
    FrameServices _services;
};
} // namespace HackerElite
