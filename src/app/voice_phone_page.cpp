// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/voice_phone_page.h"
#include "app/view_arguments.h"
#include "app/view_list.h"
#include "game/session_random.h"
#include "i18n/utf8.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <utility>

namespace HackerElite {
namespace {
std::string_view destination(const SessionState &state) {
    if (!state.connected || state.route.size() < 2)
        throw std::invalid_argument("Voice phone requires a connected destination");
    return state.route.back();
}
bool soundPath(const std::string &path) {
    return path.size() <= 128 && path.starts_with("sounds/") && path.ends_with(".wav") &&
           path.find('.') == path.size() - 4 && path.find("//") == path.npos && !path.ends_with("/.wav") &&
           path.find_first_not_of("abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789/_-.") == path.npos;
}
} // namespace
struct VoicePhonePage::State {
    struct Step {
        ViewCanvas::Caption caption;
        Phase phase;
        std::string sound;
        int delay;
    };
    struct Display {
        Display(SDL_Renderer &renderer, ViewSource source, ButtonManager &buttons, MessageBox &messages)
            : form(source.content, operation, "", "Phone"),
              view(renderer, source, buttons, messages, form.target, [](const std::string &, int) {}) {}
        GameEntry::Form form;
        ViewList view;
        std::vector<Step> steps;
    };
    SDL_Renderer &renderer;
    const CatalogLoginData &shared;
    const GameSession &session;
    ButtonManager &buttons;
    MessageBox &messages;
    VoicePhoneFacts facts;
    std::vector<std::string> route;
    std::uint64_t revision, connectionEpoch;
    Clock clock;
    std::int64_t ringRoll, speechRoll;
    std::unique_ptr<Display> display;
    std::vector<SoundCommand> sounds;
    std::size_t position = 0;
    bool started = false;
    double deadline;
    State(SDL_Renderer &renderer, const CatalogLoginData &s, ButtonManager &b, MessageBox &m, const GameSession &g,
          const SessionState &snapshot, std::uint32_t seed, Clock timer)
        : renderer(renderer), shared(s), session(g), buttons(b), messages(m),
          facts(prepareVoicePhone(*s.content, snapshot, destination(snapshot))), route(snapshot.route),
          revision(g.revision()), connectionEpoch(g.remoteAccessEpoch()), clock(std::move(timer)) {
        if (!clock)
            clock = [] { return double(SDL_GetTicksNS()) / 1000000.0; };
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
    void schedule(Display &next, std::size_t captionIndex) {
        using namespace ViewArguments;
        using enum ScriptKind;
        std::string textProvider = "hacker-elite";
        const auto &form = next.form;
        auto &steps = next.steps;
        const auto captionText = [&](std::span<const ScriptValue> a) -> ScriptValue {
            auto entry = form.content.viewText(form.target, shared.locale, string(a[0]));
            if (entry.provider != "hacker-elite") textProvider = std::move(entry.provider);
            return std::move(entry.message.text);
        };
        const auto cue = [&](std::span<const ScriptValue> a) -> ScriptValue {
            constexpr std::array<std::string_view, 5> names{"ringing", "connecting", "speaking", "hung-up", "complete"};
            const auto it = std::ranges::find(names, string(a[0]));
            if (it == names.end() || steps.size() >= maxSoundCommandsPerInvocation)
                throw std::runtime_error("Invalid phone cue");
            const auto phase = static_cast<Phase>(it - names.begin());
            const auto &sound = string(a[2]);
            const int delay = number(a[3], 0, 60000);
            if ((phase == Phase::Complete) != (delay == 0) ||
                (steps.empty() ? phase != Phase::Ringing || !sound.empty()
                               : !follows(steps.back().phase, phase) || !soundPath(sound)))
                throw std::runtime_error("Invalid phone sequence");

            const auto &text = string(a[1]);
            if (text.size() > 65536 || text.find('\0') != text.npos || !validUtf8(text))
                throw std::runtime_error("Invalid phone caption");
            const CatalogSelection captionValue{{text, shared.locale, false}, "hacker-elite", textProvider};
            auto caption = next.view.prepareCaption(captionIndex, captionValue, RemoteTextStyle::LocalText);
            steps.push_back({std::move(caption), phase, sound, delay});
            return {};
        };
        const std::array<ScriptValue, 6> args{form.page, std::string("start"), facts.answered,
                                             std::int64_t(facts.voice), ringRoll, speechRoll};
        if (form.content.invokeView(form.target, "handle", args,
                                    {{"caption_text", {String}, String, captionText},
                                     {"caption_cue", {String, String, String, Integer}, Nil, cue}}) != form.page ||
            steps.empty() || steps.back().phase != Phase::Complete)
            throw std::runtime_error("Incomplete phone sequence");
        if (display && !std::ranges::equal(steps, display->steps, [](const Step &a, const Step &b) {
                return a.phase == b.phase && a.delay == b.delay;
            }))
            throw std::runtime_error("Changed phone timing requires a new call");
    }
    void build(const ContentSet &content, std::uint32_t now) {
        auto next = std::make_unique<Display>(renderer, ViewSource(shared, content), buttons, messages);
        ViewList::Model model{0, false, false, {}, {}};
        model.layout = ViewList::Layout::Form;
        model.extra = {facts.name};
        std::optional<std::size_t> captionIndex;
        model.bindings.push_back(next->view.captionRegionBinding(captionIndex));
        next->view.compose(next->form.page, facts.address, model, now);
        if (!captionIndex) throw std::runtime_error("Missing phone transcript region");
        schedule(*next, *captionIndex);
        next->view.publishCaption(std::move(next->steps[position].caption));
        if (display) next->view.draw();
        else deadline = std::trunc(clock() + next->steps.front().delay);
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
                               const ContentSet *views)
    : _state(std::make_unique<State>(r, s, b, m, g, snapshot, seed, std::move(timer))) {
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
    if (s.deadline < 0 || !(s.deadline < s.clock()))
        return;
    auto &step = s.display->steps.at(s.position + 1);
    SoundCommand sound = PlaySound{step.sound, 1};
    if (s.sounds.size() >= maxPendingSoundCommands)
        throw std::runtime_error("Voice phone sound queue is full");
    s.sounds.reserve(s.sounds.size() + 1);
    const auto deadline = step.delay == 0 ? -1 : std::trunc(s.clock() + step.delay);
    s.sounds.push_back(std::move(sound));
    s.display->view.publishCaption(std::move(step.caption));
    s.deadline = deadline;
    ++s.position;
}
void VoicePhonePage::draw() {
    auto &s = *_state;
    if (!s.registered() || (s.started && !s.current()))
        return;
    s.display->view.draw();
}
bool VoicePhonePage::animating() const {
    return _state->current() && (_state->deadline >= 0 || _state->display->view.animating());
}
VoicePhonePage::Phase VoicePhonePage::phase() const {
    return _state->display->steps[_state->position].phase;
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
    auto sounds = std::exchange(_state->sounds, {});
    return _state->current() ? std::move(sounds) : std::vector<SoundCommand>{};
}
} // namespace HackerElite
