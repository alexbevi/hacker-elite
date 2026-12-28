// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/view_canvas.h"
#include "game/security_bypass_task.h"
#include "ui/panel_motion.h"
#include "ui/task_window.h"

namespace HackerElite {
class GameSession;

class SecurityBypassWindow : public ReloadableTaskWindow {
public:
    enum class Request { Select, Pause, Close };
    SecurityBypassWindow(SDL_Renderer &renderer, ViewSource source, ButtonManager &buttons,
                         MessageBox &messages, GameSession &session, TaskHandle task,
                         std::uint32_t now, std::string target, bool analysisVisible,
                         std::shared_ptr<const ContentSet> accepted = {});
    TaskHandle task() const override { return _task; }
    bool active() const override;
    std::string_view layoutView() const override { return _target; }
    bool ownsLayoutControl(const std::shared_ptr<Button> &button) const override;
    void reload(std::shared_ptr<const ContentSet> content, std::uint32_t now) override;
    const ContentSet &actionContent() const;
    std::optional<Request> takeRequest();
    void anchor(SDL_Rect device, std::uint32_t now);
    void update(std::uint32_t now, bool analysisVisible);
    void raise() override;
    void draw() override;

private:
    enum class Placement { Hidden, Fixed, Follow };
    struct PlacementFacts {
        SecurityBypassPhase phase = SecurityBypassPhase::Idle;
        bool selected = false;
        unsigned speed = 0;
        bool analysisVisible = false;
        bool operator==(const PlacementFacts &) const = default;
    };
    struct MotionSettings {
        std::uint32_t duration;
        SDL_Point pickupOffset;
    };
    struct Presentation {
        std::shared_ptr<const ContentSet> accepted;
        std::shared_ptr<std::optional<Request>> request = std::make_shared<std::optional<Request>>();
        std::unique_ptr<ViewCanvas> canvas;
        std::vector<SDL_Rect> offsets;
        SDL_Point origin{};
        PlacementFacts facts;
        MotionSettings motion;
        Placement placement = Placement::Fixed;
        bool placementFailed = false;
    };
    std::unique_ptr<Presentation> compose(std::shared_ptr<const ContentSet> accepted, std::uint32_t now,
                                          bool analysisVisible);
    PlacementFacts placementFacts(const SecurityBypassState &device, bool analysisVisible) const;
    static MotionSettings resolveMotion(const ContentSet &content, std::int32_t kind);
    static Placement resolvePlacement(const ContentSet &content, const PlacementFacts &facts);
    static void place(Presentation &view, SDL_Point origin);
    void position(SDL_Point origin);

    SDL_Renderer &_renderer;
    ViewSource _source;
    ButtonManager &_buttons;
    MessageBox &_messages;
    GameSession &_session;
    TaskHandle _task;
    std::string _target;
    std::unique_ptr<Presentation> _view;
    SDL_Point _origin{};
    std::optional<PanelMotion> _movement;
};
} // namespace HackerElite
