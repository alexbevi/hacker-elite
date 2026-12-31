// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/security_bypass_panel.h"
#include "app/view_arguments.h"
#include "game/game_session.h"
#include "ui/panel_motion.h"
#include <utility>

namespace HackerElite {
namespace {
enum class Placement { Hidden, Fixed, Follow };
struct PlacementFacts {
    SecurityBypassPhase phase;
    bool selected;
    unsigned speed;
    bool analysisVisible;
    bool operator==(const PlacementFacts &) const = default;
};
struct MotionSettings {
    std::uint32_t duration;
    SDL_Point pickupOffset;
};

MotionSettings resolveMotion(const ContentSet &content, std::int32_t kind) {
    using enum ScriptKind;
    using ViewArguments::number;
    std::optional<MotionSettings> settings;
    auto policy = content.activateView("hacker-elite:security-bypass-motion", {
        {"motion", {Integer, Integer, Integer}, Nil, [&](auto args) -> ScriptValue {
            if (settings) throw std::runtime_error("Duplicate Security Bypass motion settings");
            settings = MotionSettings{std::uint32_t(number(args[0], 1, 60000)),
                                      {number(args[1], -1024, 1024), number(args[2], -768, 768)}};
            return {};
        }},
    });
    static const std::array<std::string, 1> exports{"motion"};
    policy->requireExports(exports);
    const std::array<ScriptValue, 1> args{std::int64_t(kind)};
    if (!std::holds_alternative<std::monostate>(policy->invoke("motion", args)) || !settings)
        throw std::runtime_error("Incomplete Security Bypass motion settings");
    return *settings;
}

Placement resolvePlacement(const ContentSet &content, const PlacementFacts &facts) {
    static constexpr std::array<std::string_view, 3> phases{"idle", "active", "paused"};
    const std::array<ScriptValue, 4> args{
        std::string(phases.at(static_cast<std::size_t>(facts.phase))), facts.selected,
        std::int64_t(facts.speed), facts.analysisVisible,
    };
    auto policy = content.activateView("hacker-elite:security-bypass-placement");
    static const std::array<std::string, 1> exports{"placement"};
    policy->requireExports(exports);
    const auto choice = std::get<std::string>(policy->invoke("placement", args));
    if (choice == "hidden") return Placement::Hidden;
    if (choice == "fixed") return Placement::Fixed;
    if (choice == "follow") return Placement::Follow;
    throw std::runtime_error("Invalid Security Bypass placement");
}

class BypassLayout final : public CanvasTaskWindow::PanelLayout {
public:
    BypassLayout(GameSession &session, TaskHandle task, const ButtonManager &buttons,
                 std::function<bool()> analysisVisible, const ContentSet &content, const BypassLayout *previous)
        : _session(session), _task(task), _buttons(buttons), _analysisVisible(std::move(analysisVisible)),
          _facts(facts(previous ? previous->_facts.analysisVisible : _analysisVisible())),
          _placement(resolvePlacement(content, _facts)), _motion(resolveMotion(content, device().kind)) {
        if (previous) {
            _origin = previous->_origin;
            _movement = previous->_movement;
        }
    }

    void bind(const ContentSet &content, std::string_view target, std::string_view locale,
              std::vector<ScriptValue> &args, std::vector<ScriptHostFunction> &hosts) override {
        using enum ScriptKind;
        args.emplace_back(std::int64_t(device().kind));
        hosts.push_back({"program_name", {String}, Nil, [this, &content, target, locale](auto values) -> ScriptValue {
            if (!_caption.empty())
                throw std::runtime_error("Duplicate Security Bypass program label");
            _caption.emplace("program", content.viewText(
                target, locale, ViewArguments::string(values[0])).message.text);
            return {};
        }});
    }

    const MessageArguments &captionArguments() const override {
        if (_caption.empty()) throw std::runtime_error("Missing Security Bypass program label");
        return _caption;
    }

    void place(Controls controls) override {
        const auto base = controls.front()->bounds;
        if (!_origin) _origin = SDL_Point{base.x, base.y};
        _offsets.reserve(controls.size());
        for (const auto &control : controls) {
            const auto bounds = control->bounds;
            _offsets.push_back({bounds.x - base.x, bounds.y - base.y, bounds.w, bounds.h});
        }
        position(controls);
    }

    bool visible() const override { return _placement != Placement::Hidden; }

    void anchor(SDL_Rect target, std::uint32_t now) override {
        const auto destination = offsetPanelPoint({target.x, target.y}, 0,
                                                   std::int64_t(target.h) - _offsets.front().h);
        _movement.emplace(*_origin, destination, now, _motion.duration, PanelMotion::Sampling::IntegerOffset);
    }

    void update(const ContentSet &content, Controls controls, std::uint32_t now) override {
        const auto current = facts(_analysisVisible());
        if (_placementFailed) {
            _facts = current;
            return;
        }
        if (_facts != current) {
            _facts = current;
            try {
                _placement = resolvePlacement(content, _facts);
            } catch (...) {
                _placementFailed = true;
                throw;
            }
        }
        if (visible()) {
            if (_movement) {
                _origin = _movement->position(now);
                if (_movement->finished(now)) _movement.reset();
            }
            if (_placement == Placement::Follow) {
                if (const auto pointer = _buttons.pointerPosition()) {
                    _origin = offsetPanelPoint(*pointer, _motion.pickupOffset.x, _motion.pickupOffset.y);
                    _movement.reset();
                }
            }
        }
        position(controls);
    }

private:
    const SecurityBypassState &device() const {
        const auto *current = _session.securityBypass(_task);
        if (!current) throw std::logic_error("Security Bypass task is unavailable");
        return *current;
    }

    PlacementFacts facts(bool analysisVisible) const {
        return {device().phase, _session.tasks()->selected() == _task, _session.state()->speed, analysisVisible};
    }

    void position(Controls controls) const {
        for (std::size_t i = 0; i < _offsets.size(); ++i) {
            const auto &offset = _offsets[i];
            const auto bounds = SDL_Rect{_origin->x + offset.x, _origin->y + offset.y, offset.w, offset.h};
            controls[i]->bounds = visible() ? bounds : SDL_Rect{-1, -1, 0, 0};
        }
    }

    GameSession &_session;
    TaskHandle _task;
    const ButtonManager &_buttons;
    std::function<bool()> _analysisVisible;
    PlacementFacts _facts;
    Placement _placement;
    MotionSettings _motion;
    bool _placementFailed = false;
    MessageArguments _caption;
    std::vector<SDL_Rect> _offsets;
    std::optional<SDL_Point> _origin;
    std::optional<PanelMotion> _movement;
};
} // namespace

CanvasTaskWindow::AnchoredPanel securityBypassPanel(GameSession &session, TaskHandle task, const ButtonManager &buttons,
                                                    std::function<bool()> analysisVisible, TaskWindowActionHandler route) {
    static constexpr std::array<std::string_view, 3> actions{"select", "pause", "close"};
    return {
        .service = {securityBypassService, "security-bypass.control"},
        .current = [&session, task] { return session.securityBypass(task) != nullptr; },
        .signal = [&session, task] { return session.securityBypass(task)->effective; },
        .actions = actions,
        .layout = [&session, task, &buttons, analysisVisible = std::move(analysisVisible)](
                      const ContentSet &content, const CanvasTaskWindow::PanelLayout *previous) {
            return std::make_unique<BypassLayout>(session, task, buttons, analysisVisible, content,
                                                  static_cast<const BypassLayout *>(previous));
        },
        .action = [&session, task, route = std::move(route)](const ContentSet &content, std::string_view action) {
            if (!session.tasks()->active()) return;
            if (action == "select") route(content, TaskWindowAction::Select);
            else if (action == "pause") session.toggleSecurityBypass(task);
            else if (action == "close") route(content, TaskWindowAction::Close);
        },
    };
}
} // namespace HackerElite
