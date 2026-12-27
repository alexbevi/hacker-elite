// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "app/view_canvas.h"
#include "ui/task_window.h"

namespace HackerElite {
class GameSession;

class GatewayDeviceWindow : public ReloadableTaskWindow {
public:
    enum class Request { Replace, Close };
    GatewayDeviceWindow(SDL_Renderer &renderer, ViewSource source, ButtonManager &buttons, MessageBox &messages,
                        GameSession &session, TaskHandle task, std::uint32_t now, std::string target,
                        std::shared_ptr<const ContentSet> accepted = {});
    ~GatewayDeviceWindow() override;

    TaskHandle task() const override { return _task; }
    bool active() const override;
    bool animating() const override;
    std::string_view layoutView() const override { return _target; }
    bool ownsLayoutControl(const std::shared_ptr<Button> &button) const override;
    void reload(std::shared_ptr<const ContentSet> content, std::uint32_t now) override;
    void update(std::uint32_t now);
    void draw() override;
    void raise() override;
    std::optional<Request> takeRequest(std::uint32_t now, bool canReplace);
    std::optional<Request> deviceUnavailable(std::uint32_t now);

private:
    enum class Intent { Confirm, Cancel };
    struct Presentation {
        std::shared_ptr<const ContentSet> accepted;
        std::shared_ptr<std::optional<Intent>> intent = std::make_shared<std::optional<Intent>>();
        std::unique_ptr<ViewCanvas> canvas;
    };
    const ContentSet &content(const Presentation &view) const;
    std::unique_ptr<Presentation> compose(std::shared_ptr<const ContentSet> accepted, std::uint32_t now);
    std::optional<Request> respond(std::string_view event, std::uint32_t now);
    void updateSensorAppearance(Presentation &view, std::optional<std::int32_t> proximity);

    SDL_Renderer &_renderer;
    ViewSource _source;
    ButtonManager &_buttons;
    MessageBox &_messages;
    GameSession &_session;
    TaskHandle _task;
    std::uint32_t _now;
    std::string _target, _viewState;
    std::optional<std::int32_t> _proximity;
    struct Reveal { std::string name; std::uint32_t started; };
    std::optional<Reveal> _titleReveal;
    bool _sensor = false, _replacementPending = false;
    std::unique_ptr<Presentation> _view;
};
} // namespace HackerElite
