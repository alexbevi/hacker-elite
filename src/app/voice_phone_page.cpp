// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/voice_phone_page.h"
#include "app/caption_cues.h"
#include "app/view_list.h"
#include "game/session_random.h"
#include <algorithm>
#include <array>
#include <utility>

namespace HackerElite {
namespace {
std::string_view destination(const SessionState &state) {
    if (!state.connected || state.route.size() < 2)
        throw std::invalid_argument("Voice phone requires a connected destination");
    return state.route.back();
}
VoicePhonePage::Phase phonePhase(std::string_view tag) {
    constexpr std::array<std::string_view, 5> phases{"ringing", "connecting", "speaking", "hung-up", "complete"};
    const auto phase = std::ranges::find(phases, tag);
    if (phase == phases.end()) throw std::runtime_error("Invalid phone cue phase");
    return static_cast<VoicePhonePage::Phase>(phase - phases.begin());
}
} // namespace
struct VoicePhonePage::State {
    struct Display {
        Display(SDL_Renderer &renderer, ViewSource source, ButtonManager &buttons, MessageBox &messages,
                std::string_view operation)
            : form(source.content, operation, "", "Phone"),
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
    VoicePhoneFacts facts;
    std::vector<std::string> route;
    std::uint64_t revision, connectionEpoch;
    std::int64_t ringRoll, speechRoll;
    std::unique_ptr<Display> display;
    CaptionCues cues;
    bool started = false;
    State(SDL_Renderer &renderer, const CatalogLoginData &s, ButtonManager &b, MessageBox &m, const GameSession &g,
          const SessionState &snapshot, std::uint32_t seed, Clock timer, std::string_view formOperation)
        : renderer(renderer), shared(s), session(g), buttons(b), messages(m),
          operation(formOperation), facts(prepareVoicePhone(*s.content, snapshot, destination(snapshot))), route(snapshot.route),
          revision(g.revision()), connectionEpoch(g.remoteAccessEpoch()), cues(std::move(timer)) {
        SessionRandom random(seed);
        ringRoll = random.draw(0, 2);
        speechRoll = random.draw(0, 1);
    }
    bool follows(Phase previous, Phase phase) const {
        switch (previous) {
        case Phase::Ringing:
            return phase == Phase::Ringing || phase == (facts.answered ? Phase::Connecting : Phase::HungUp);
        case Phase::Connecting: return phase == Phase::Speaking;
        case Phase::Speaking: return phase == Phase::Speaking || phase == Phase::HungUp;
        case Phase::HungUp: return phase == Phase::Complete;
        case Phase::Complete: return false;
        }
        return false;
    }
    void validate(const CaptionCues::Sequence &sequence) const {
        const auto steps = sequence.steps();
        if (phonePhase(steps.front().tag) != Phase::Ringing)
            throw std::runtime_error("Phone must start with a ringing cue");
        auto previous = Phase::Ringing;
        for (std::size_t i = 1; i < steps.size(); ++i) {
            const auto &step = steps[i];
            const auto phase = phonePhase(step.tag);
            if (!step.sound || !follows(previous, phase) || (phase == Phase::Complete) != (step.delay == 0))
                throw std::runtime_error("Invalid phone sequence");
            previous = phase;
        }
    }
    void build(const ContentSet &content, std::uint32_t now) {
        const ViewSource source(shared, content);
        auto next = std::make_unique<Display>(renderer, source, buttons, messages, operation);
        ViewList::Model model{0, false, false, {}, {}};
        model.layout = ViewList::Layout::Form;
        model.extra = {facts.name};
        std::optional<std::size_t> captionIndex;
        model.bindings.push_back(next->view.captionRegionBinding(captionIndex));
        next->view.compose(next->form.page, facts.address, model, now);
        if (!captionIndex) throw std::runtime_error("Missing phone transcript region");
        const auto &form = next->form;
        const std::array<ScriptValue, 6> args{form.page, std::string("start"), facts.answered,
                                             std::int64_t(facts.voice), ringRoll, speechRoll};
        auto sequence = CaptionCues::prepare(next->view, *captionIndex, source, form.target, form.page, args);
        validate(sequence);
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
VoicePhonePage::VoicePhonePage(SDL_Renderer &r, const CatalogLoginData &s, ButtonManager &b, MessageBox &m,
                               const GameSession &g, const SessionState &snapshot, std::uint32_t seed, Clock timer,
                               const ContentSet *views, std::string_view operation)
    : _state(std::make_unique<State>(r, s, b, m, g, snapshot, seed, std::move(timer), operation)) {
    ButtonManager::Replacement replacement(b, {});
    _state->build(views ? *views : *s.content, SDL_GetTicks());
    replacement.commit(ButtonManager::Replacement::Interaction::Retain);
}
VoicePhonePage::~VoicePhonePage() = default;
void VoicePhonePage::start() noexcept {
    if (_state->started)
        return;
    _state->connectionEpoch = _state->session.remoteAccessEpoch();
    _state->started = true;
}
std::string_view VoicePhonePage::operation() const { return _state->operation; }
void VoicePhonePage::reload(const ContentSet &content, std::uint32_t now) {
    auto &s = *_state;
    if (!s.current() || s.messages.visible()) throw std::logic_error("Phone reload requires an active call");
    ButtonManager::Replacement replacement(s.buttons, registrations());
    s.build(content, now);
    replacement.commit();
}
void VoicePhonePage::update(std::uint32_t now) {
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
void VoicePhonePage::draw() {
    auto &s = *_state;
    if (!s.registered() || (s.started && !s.current()))
        return;
    s.display->view.draw();
}
bool VoicePhonePage::animating() const {
    return _state->current() && _state->display->view.animating();
}
std::optional<int> VoicePhonePage::nextWakeDelay() const {
    return _state->current() ? _state->cues.nextWakeDelay() : std::nullopt;
}
bool VoicePhonePage::takeRedrawRequest() {
    return _state->cues.takeRedrawRequest() && _state->current();
}
VoicePhonePage::Phase VoicePhonePage::phase() const {
    return phonePhase(_state->cues.tag());
}
TutorialRemotePage VoicePhonePage::tutorialObservation() const {
    return _state->display->form.observation;
}
std::optional<VoicePhoneObservation> VoicePhonePage::observation() const {
    if (!_state->current()) return {};
    const auto current = phase();
    const auto stage = current == Phase::Speaking ? VoicePhoneObservation::Stage::Speaking
        : current == Phase::HungUp || current == Phase::Complete ? VoicePhoneObservation::Stage::HungUp
        : VoicePhoneObservation::Stage::Other;
    return VoicePhoneObservation{_state->facts.address, stage};
}
const VoicePhoneFacts &VoicePhonePage::facts() const { return _state->facts; }
std::vector<std::shared_ptr<Button>> VoicePhonePage::registrations() const {
    return _state->display->view.registrations();
}
std::vector<SoundCommand> VoicePhonePage::takeSoundCommands() {
    auto sounds = _state->cues.takeSoundCommands();
    return _state->current() ? std::move(sounds) : std::vector<SoundCommand>{};
}
} // namespace HackerElite
