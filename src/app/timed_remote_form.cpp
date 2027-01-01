// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/timed_remote_form.h"
#include "app/view_list.h"
#include <algorithm>
#include <utility>

namespace HackerElite {
struct TimedRemoteForm::State {
    struct Display {
        Display(SDL_Renderer &renderer, ViewSource source, ButtonManager &buttons, MessageBox &messages, View form)
            : form(std::move(form)),
              view(renderer, source, buttons, messages, this->form.target, [](const std::string &, int) {}) {}
        View form;
        ViewList view;
    };
    SDL_Renderer &renderer;
    ButtonManager &buttons;
    MessageBox &messages;
    const IcuData &data;
    const ViewSource::Assets assets;
    const Resources &resources;
    const std::string locale;
    const bool localized;
    const Binding binding;
    std::unique_ptr<Lifetime> lifetime;
    std::unique_ptr<Display> display;
    CaptionCues cues;
    bool started = false;
    State(SDL_Renderer &renderer, const ViewSource &source, ButtonManager &buttons, MessageBox &messages,
          Binding binding, std::unique_ptr<Lifetime> lifetime, CaptionCues::Clock clock)
        : renderer(renderer), buttons(buttons), messages(messages), data(source.data), assets(source.assets),
          resources(source.resources), locale(source.locale), localized(source.localized), binding(std::move(binding)),
          lifetime(std::move(lifetime)), cues(std::move(clock)) {
        if (!this->lifetime || !this->binding.select)
            throw std::invalid_argument("Timed form requires a lifetime and a view selector");
    }
    void build(const ContentSet &content, std::uint32_t now) {
        const ViewSource source(data, content, assets, resources, locale, localized);
        auto selection = binding.select(content, binding.operation, binding.inputs.snapshot);
        auto next = std::make_unique<Display>(renderer, source, buttons, messages, std::move(selection));
        const auto &inputs = binding.inputs;
        ViewList::Model model{0, false, false, {}, {}};
        model.layout = ViewList::Layout::Form;
        model.extra = inputs.compose;
        std::optional<std::size_t> captionIndex;
        model.bindings.push_back(next->view.captionRegionBinding(captionIndex));
        next->view.compose(next->form.page, binding.address, model, now);
        if (!captionIndex) throw std::runtime_error("Missing timed form caption region");
        const auto &form = next->form;
        std::vector<ScriptValue> args{form.page, std::string("start")};
        args.insert(args.end(), inputs.start.begin(), inputs.start.end());
        auto sequence = CaptionCues::prepare(next->view, *captionIndex, source, form.target, form.page, args,
                                             inputs.phasePolicy);
        cues.install(std::move(sequence));
        display = std::move(next);
    }
    bool registered() const {
        return std::ranges::all_of(display->view.registrations(),
                                   [&](const auto &b) { return buttons.contains(b); });
    }
    bool current() const {
        return started && lifetime->current() && registered();
    }
};
TimedRemoteForm::TimedRemoteForm(SDL_Renderer &r, ViewSource source, ButtonManager &b, MessageBox &m,
                                 Binding binding, std::unique_ptr<Lifetime> lifetime, CaptionCues::Clock clock)
    : _state(std::make_unique<State>(r, source, b, m, std::move(binding), std::move(lifetime), std::move(clock))) {
    ButtonManager::Replacement replacement(b, {});
    _state->build(source.content, SDL_GetTicks());
    replacement.commit(ButtonManager::Replacement::Interaction::Retain);
}
TimedRemoteForm::~TimedRemoteForm() = default;
void TimedRemoteForm::start() noexcept {
    if (_state->started)
        return;
    _state->lifetime->start();
    _state->started = true;
}
std::string_view TimedRemoteForm::operation() const { return _state->binding.operation; }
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
        s.display->view.showError(s.binding.failureTitle, s.binding.failureBody, now);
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
std::string_view TimedRemoteForm::snapshot() const { return _state->binding.inputs.snapshot; }
std::string_view TimedRemoteForm::address() const { return _state->binding.address; }
std::string_view TimedRemoteForm::tag() const { return _state->cues.tag(); }
std::string_view TimedRemoteForm::cueObservation() const { return _state->cues.observation(); }
bool TimedRemoteForm::current() const { return _state->current(); }
std::string_view TimedRemoteForm::observation() const { return _state->display->form.observation; }
std::vector<std::shared_ptr<Button>> TimedRemoteForm::registrations() const {
    return _state->display->view.registrations();
}
std::vector<SoundCommand> TimedRemoteForm::takeSoundCommands() {
    auto sounds = _state->cues.takeSoundCommands();
    return _state->current() ? std::move(sounds) : std::vector<SoundCommand>{};
}
} // namespace HackerElite
