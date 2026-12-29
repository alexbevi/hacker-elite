// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/timed_remote_form.h"
#include "app/view_list.h"
#include <algorithm>
#include <utility>

namespace HackerElite {
struct TimedRemoteForm::State {
    struct Display {
        Display(SDL_Renderer &renderer, ViewSource source, ButtonManager &buttons, MessageBox &messages,
                std::string_view operation, std::string_view snapshot)
            : form(source.content, operation, "", "Timed form", "form", snapshot),
              view(renderer, source, buttons, messages, form.target, [](const std::string &, int) {}) {}
        GameEntry::Form form;
        ViewList view;
    };
    SDL_Renderer &renderer;
    const CatalogLoginData &shared;
    const GameSession &session;
    ButtonManager &buttons;
    MessageBox &messages;
    const std::string operation;
    const Inputs inputs;
    const std::vector<std::string> route;
    std::uint64_t revision, connectionEpoch;
    std::unique_ptr<Display> display;
    CaptionCues cues;
    bool started = false;
    State(SDL_Renderer &renderer, const CatalogLoginData &s, ButtonManager &b, MessageBox &m, const GameSession &g,
          std::vector<std::string> route, std::string_view operation, Inputs inputs, CaptionCues::Clock clock)
        : renderer(renderer), shared(s), session(g), buttons(b), messages(m), operation(operation),
          inputs(std::move(inputs)), route(std::move(route)), revision(g.revision()),
          connectionEpoch(g.remoteAccessEpoch()), cues(std::move(clock)) {
        if (this->route.size() < 2)
            throw std::invalid_argument("Timed remote form requires a destination");
    }
    void build(const ContentSet &content, std::uint32_t now) {
        const ViewSource source(shared, content);
        auto next = std::make_unique<Display>(renderer, source, buttons, messages, operation, inputs.snapshot);
        ViewList::Model model{0, false, false, {}, {}};
        model.layout = ViewList::Layout::Form;
        model.extra = inputs.compose;
        std::optional<std::size_t> captionIndex;
        model.bindings.push_back(next->view.captionRegionBinding(captionIndex));
        next->view.compose(next->form.page, route.back(), model, now);
        if (!captionIndex) throw std::runtime_error("Missing timed form caption region");
        const auto &form = next->form;
        std::vector<ScriptValue> args{form.page, std::string("start")};
        args.insert(args.end(), inputs.start.begin(), inputs.start.end());
        auto sequence = CaptionCues::prepare(next->view, *captionIndex, source, form.target, form.page, args);
        if (inputs.validate) inputs.validate(sequence.steps());
        cues.install(std::move(sequence));
        display = std::move(next);
    }
    bool registered() const {
        return std::ranges::all_of(display->view.registrations(),
                                   [&](const auto &b) { return buttons.contains(b); });
    }
    bool current() const {
        const auto *s = session.state();
        return started && session.revision() == revision && session.remoteAccessEpoch() == connectionEpoch &&
               s && s->bootComplete && s->connected && s->route == route && registered();
    }
};
TimedRemoteForm::TimedRemoteForm(SDL_Renderer &r, const CatalogLoginData &s, ButtonManager &b, MessageBox &m,
                                 const GameSession &g, std::vector<std::string> route, std::string_view operation,
                                 Inputs inputs, const ContentSet &views, CaptionCues::Clock clock)
    : _state(std::make_unique<State>(r, s, b, m, g, std::move(route), operation, std::move(inputs), std::move(clock))) {
    ButtonManager::Replacement replacement(b, {});
    _state->build(views, SDL_GetTicks());
    replacement.commit(ButtonManager::Replacement::Interaction::Retain);
}
TimedRemoteForm::~TimedRemoteForm() = default;
void TimedRemoteForm::start() noexcept {
    if (_state->started)
        return;
    _state->connectionEpoch = _state->session.remoteAccessEpoch();
    _state->started = true;
}
std::string_view TimedRemoteForm::operation() const { return _state->operation; }
void TimedRemoteForm::reload(const ContentSet &content, std::uint32_t now) {
    auto &s = *_state;
    if (!s.current() || s.messages.visible()) throw std::logic_error("Timed form reload requires an active page");
    ButtonManager::Replacement replacement(s.buttons, registrations());
    s.build(content, now);
    replacement.commit();
}
void TimedRemoteForm::update(std::uint32_t now) {
    auto &s = *_state;
    if (!s.current()) return;
    s.display->view.update(now);
    try {
        s.cues.update();
    } catch (const std::exception &) {
        const auto &catalogs = s.shared.content->catalogs();
        s.display->view.showError(catalogs.lookup(s.shared.locale, "hacker-elite:ui.action.failed.title"),
                                  catalogs.lookup(s.shared.locale, "hacker-elite:ui.action.failed.body"), now);
    }
}
void TimedRemoteForm::draw() {
    auto &s = *_state;
    if (!s.registered() || (s.started && !s.current()))
        return;
    s.display->view.draw();
}
bool TimedRemoteForm::animating() const {
    return _state->current() && _state->display->view.animating();
}
std::optional<int> TimedRemoteForm::nextWakeDelay() const {
    return _state->current() ? _state->cues.nextWakeDelay() : std::nullopt;
}
bool TimedRemoteForm::takeRedrawRequest() {
    return _state->cues.takeRedrawRequest() && _state->current();
}
std::string_view TimedRemoteForm::snapshot() const { return _state->inputs.snapshot; }
std::string_view TimedRemoteForm::address() const { return _state->route.back(); }
std::string_view TimedRemoteForm::tag() const { return _state->cues.tag(); }
bool TimedRemoteForm::current() const { return _state->current(); }
TutorialRemotePage TimedRemoteForm::observation() const { return _state->display->form.observation; }
std::vector<std::shared_ptr<Button>> TimedRemoteForm::registrations() const {
    return _state->display->view.registrations();
}
std::vector<SoundCommand> TimedRemoteForm::takeSoundCommands() {
    auto sounds = _state->cues.takeSoundCommands();
    return _state->current() ? std::move(sounds) : std::vector<SoundCommand>{};
}
} // namespace HackerElite
