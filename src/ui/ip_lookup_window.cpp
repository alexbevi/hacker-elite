// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/ip_lookup_window.h"
#include "ui/button_background.h"
#include "ui/login_input.h"
#include <algorithm>

namespace HackerElite {
namespace {
struct Commit final : IpLookupPresentationCommit {
    std::unique_ptr<InputFieldPublication> field;
    explicit Commit(std::unique_ptr<InputFieldPublication> value) : field(std::move(value)) {}
    bool current() const noexcept override { return field && field->current(); }
    void publish() noexcept override { field->publish(); }
};
} // namespace
struct IpLookupWindow::State final : IpLookupPresentation {
    SDL_Renderer &renderer;
    const IcuData &data;
    const ContentSet &content;
    std::string locale;
    ButtonManager &buttons;
    GameSession &session;
    TaskHandle handle;
    std::uint64_t revision;
    std::uint32_t now;
    bool alive = true, closeRequested = false;
    std::array<std::shared_ptr<Button>, 3> controls;
    std::unique_ptr<ImageTexture> go, background;
    std::array<std::unique_ptr<ImageTexture>, 3> close;
    std::unique_ptr<LoginInput> input;
    std::function<void(const SessionState &, const std::function<void()> &)> publish;
    State(SDL_Renderer &r, const IcuData &d, const ContentSet &c, std::string l, ButtonManager &b,
          GameSession &s, TaskHandle h, std::uint32_t time, decltype(publish) p)
        : renderer(r), data(d), content(c), locale(std::move(l)), buttons(b), session(s), handle(h),
          revision(s.revision()), now(time), publish(std::move(p)) {}
    ~State() { retire(); }
    void retire() noexcept {
        alive = false;
        for (auto &control : controls)
            buttons.remove(control);
    }
    bool active() const noexcept override {
        return alive && session.revision() == revision && session.ipLookup(handle) &&
               std::ranges::all_of(controls, [&](const auto &b) { return b && buttons.contains(b); });
    }
    std::string text() const override {
        if (!active())
            throw std::runtime_error("IP Lookup view is inactive");
        return controls[1]->caption;
    }
    std::string caption(std::string_view key) const {
        return content.catalogs()
            .lookup(locale, "org.hackerelite.base:ip-lookup.ui." + std::string(key))
            .message.text;
    }
    std::unique_ptr<IpLookupPresentationCommit> prepare(const IpLookupChange &change) override {
        if (!active())
            throw std::runtime_error("IP Lookup view is inactive");
        if (change.caption == IpLookupCaption::Host && !change.name)
            throw std::logic_error("IP Lookup result lacks a name");
        auto value = change.caption == IpLookupCaption::Host
                         ? formatSessionText(content, locale, *change.name)
                         : caption(change.caption == IpLookupCaption::Enter ? "enter" : "not-found");
        TextBuffer text(data, value);
        if (text.graphemes() > INT32_MAX / 50)
            throw std::runtime_error("IP Lookup caption is too long");
        const std::array edits{InputFieldReplacement{controls[1]->id(), value}};
        return std::make_unique<Commit>(input->prepareReplacements(
            edits, InputFieldReveal{controls[1]->id(), value, std::uint32_t(text.graphemes() * 50), now}));
    }
    void publishWorld(const SessionState &preview, const std::function<void()> &operation) override {
        if (!active() || !publish)
            throw std::runtime_error("IP Lookup publication is unavailable");
        publish(preview, operation);
    }
};
IpLookupWindow::IpLookupWindow(
    SDL_Renderer &renderer, const IcuData &data, const ContentSet &content, std::string locale,
    const FontSet &fonts, const Theme &theme, const Resources &resources, ButtonManager &buttons,
    MessageBox &messages, GameSession &session, TaskHandle task, std::uint32_t now, bool localized,
    std::function<void(const SessionState &, const std::function<void()> &)> publishWorld)
    : _state(std::make_shared<State>(renderer, data, content, std::move(locale), buttons, session, task, now,
                                     std::move(publishWorld))) {
    auto &s = *_state;
    if (!session.ipLookup(task))
        throw std::runtime_error("IP Lookup task is unavailable");
    ButtonManager::Replacement replacement(buttons, {});
    const auto suffix = std::to_string(task.instance);
    const std::array ids{"iplookup_go " + suffix, "iplookup_display " + suffix, "iplookup_close " + suffix};
    const std::array bounds{SDL_Rect{305, 444, 20, 15}, SDL_Rect{325, 444, 185, 14},
                            SDL_Rect{510, 445, 13, 13}};
    const std::array keys{"go.tooltip", "display.tooltip", "close.tooltip"};
    for (unsigned i = 0; i < 3; ++i) {
        s.controls[i] = buttons.add(ids[i], bounds[i]);
        s.controls[i]->tooltip = s.caption(keys[i]);
        buttons.validateTooltip(s.controls[i]->tooltip);
    }
    s.controls[1]->caption = s.caption("enter");
    const auto image = [&](const std::string &path) {
        return std::make_unique<ImageTexture>(renderer, decodeTiff(resources.read("graphics/" + path), path));
    };
    s.go = image("software/go.tif");
    s.close = {image("close.tif"), image("close_h.tif"), image("close_c.tif")};
    s.background = std::make_unique<ImageTexture>(
        renderer, makeButtonBackground(185, 14, {.4f, .4f, .4f}, {.6f, .6f, .6f}));
    buttons.makeEditable(ids[1]);
    const auto weak = std::weak_ptr<State>(_state);
    s.controls[0]->on(PointerAction::Up, [weak](Button &) {
        if (auto s = weak.lock(); s && s->active())
            s->session.goIpLookup(s->handle);
    });
    s.controls[1]->on(PointerAction::Up, {});
    s.controls[2]->on(PointerAction::Up, [weak](Button &) {
        if (auto s = weak.lock(); s && s->active())
            s->closeRequested = true;
    });
    s.input = std::make_unique<LoginInput>(
        *SDL_GetRenderWindow(&renderer), renderer, data, fonts, buttons, messages, content.catalogs(), theme,
        s.locale, !localized && s.locale == "en",
        InputConfiguration{{{ids[1], InputFieldStyle::OverlayText}}, ids[0], InputReturnAction::Newline});
    session.attachIpLookup(task, _state);
    replacement.commit(ButtonManager::Replacement::Interaction::Retain);
}
IpLookupWindow::~IpLookupWindow() { _state->retire(); }
TaskHandle IpLookupWindow::task() const { return _state->handle; }
bool IpLookupWindow::active() const { return _state->active(); }
bool IpLookupWindow::animating() const { return active() && _state->input->animating(); }
bool IpLookupWindow::event(const SDL_Event &event, std::uint32_t now) {
    auto &s = *_state;
    s.now = now;
    return s.active() && s.session.state()->speed && s.input->event(event);
}
void IpLookupWindow::update(std::uint32_t now, bool blocked) {
    auto &s = *_state;
    s.now = now;
    if (s.closeRequested && s.active()) {
        s.session.tasks()->remove(s.handle, TaskRetirement::Closed);
        s.retire();
        return;
    }
    if (s.active())
        s.input->updateCaptions(now, !blocked && s.session.state()->speed);
}
void IpLookupWindow::draw() {
    auto &s = *_state;
    if (!s.active())
        return;
    s.go->draw(s.controls[0]->bounds.x, s.controls[0]->bounds.y, ImageDrawMode::Blend);
    s.background->draw(s.controls[1]->bounds.x, s.controls[1]->bounds.y, ImageDrawMode::Blend,
                       {255, 255, 255}, 217);
    const auto state = s.buttons.state(s.controls[2]);
    s.close[state == ButtonState::Pressed       ? 2
            : state == ButtonState::Highlighted ? 1
                                                : 0]
        ->draw(s.controls[2]->bounds.x, s.controls[2]->bounds.y, ImageDrawMode::Blend);
    s.input->draw(s.now / 1000);
}
void IpLookupWindow::raise() {
    if (active())
        for (auto &button : _state->controls)
            _state->buttons.bringToFront(button->id());
}
} // namespace HackerElite
