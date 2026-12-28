// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/voice_phone_page.h"
#include "app/view_arguments.h"
#include "app/view_list.h"
#include "game/session_random.h"
#include "i18n/utf8.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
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
        Display(SDL_Renderer &renderer, ViewSource source, ButtonManager &buttons, MessageBox &messages,
                std::string_view operation)
            : form(source.content, operation, "", "Phone"),
              view(renderer, source, buttons, messages, form.target, [](const std::string &, int) {}) {}
        GameEntry::Form form;
        ViewList view;
        std::vector<Step> steps;
        std::unique_ptr<ScriptProgram> timing;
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
    Clock clock;
    std::int64_t ringRoll, speechRoll;
    std::unique_ptr<Display> display;
    std::vector<SoundCommand> sounds;
    std::size_t position = 0;
    bool started = false;
    bool redrawRequested = false;
    double deadline = -1;
    State(SDL_Renderer &renderer, const CatalogLoginData &s, ButtonManager &b, MessageBox &m, const GameSession &g,
          const SessionState &snapshot, std::uint32_t seed, Clock timer, std::string_view formOperation)
        : renderer(renderer), shared(s), session(g), buttons(b), messages(m),
          operation(formOperation), facts(prepareVoicePhone(*s.content, snapshot, destination(snapshot))), route(snapshot.route),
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
    double cueDeadline(Display &target, double time, int delay) const {
        const std::array<ScriptValue, 2> args{time, std::int64_t(delay)};
        const auto result = target.timing->invoke("cue_deadline", args);
        const auto *integer = std::get_if<std::int64_t>(&result);
        const double due = integer ? double(*integer) : std::get<double>(result);
        if (delay == 0 ? due != -1 : due < 0)
            throw std::runtime_error("Invalid phone cue deadline");
        return due;
    }
    void build(const ContentSet &content, std::uint32_t now) {
        auto next = std::make_unique<Display>(renderer, ViewSource(shared, content), buttons, messages, operation);
        ViewList::Model model{0, false, false, {}, {}};
        model.layout = ViewList::Layout::Form;
        model.extra = {facts.name};
        std::optional<std::size_t> captionIndex;
        model.bindings.push_back(next->view.captionRegionBinding(captionIndex));
        next->view.compose(next->form.page, facts.address, model, now);
        if (!captionIndex) throw std::runtime_error("Missing phone transcript region");
        schedule(*next, *captionIndex);
        next->timing = content.activateView(next->form.target);
        static const std::array<std::string, 2> timingExports{"next_cue", "cue_deadline"};
        next->timing->requireExports(timingExports);
        next->view.publishCaption(std::move(next->steps[position].caption));
        if (display) next->view.draw();
        else deadline = cueDeadline(*next, clock(), next->steps.front().delay);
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
    auto &display = *s.display;
    if (!display.timing || s.deadline < 0) return;
    const auto time = s.clock();
    if (time < s.deadline) return;

    try {
        const std::array<ScriptValue, 3> args{std::int64_t(s.position + 1), s.deadline, time};
        const auto choice = display.timing->invoke("next_cue", args);
        if (std::holds_alternative<std::monostate>(choice)) return;
        const auto cursor = ViewArguments::number(choice, 1, int(display.steps.size()));
        if (std::size_t(cursor) != s.position + 2)
            throw std::runtime_error("Expected the next phone cue");

        auto &step = display.steps[cursor - 1];
        SoundCommand sound = PlaySound{step.sound, 1};
        if (s.sounds.size() >= maxPendingSoundCommands)
            throw std::runtime_error("Voice phone sound queue is full");
        s.sounds.reserve(s.sounds.size() + 1);
        const auto deadline = s.cueDeadline(display, step.delay == 0 ? time : s.clock(), step.delay);

        s.sounds.push_back(std::move(sound));
        display.view.publishCaption(std::move(step.caption));
        s.deadline = deadline;
        s.position = cursor - 1;
        s.redrawRequested = true;
    } catch (const std::exception &) {
        display.timing.reset();
        const auto &catalogs = s.shared.content->catalogs();
        display.view.showError(catalogs.lookup(s.shared.locale, "hacker-elite:ui.action.failed.title"),
                               catalogs.lookup(s.shared.locale, "hacker-elite:ui.action.failed.body"), now);
        s.redrawRequested = true;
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
    const auto &s = *_state;
    if (!s.current() || !s.display->timing || s.deadline < 0) return {};
    const auto delay = std::ceil(s.deadline - s.clock());
    return static_cast<int>(std::clamp(delay, 1.0, double(std::numeric_limits<int>::max())));
}
bool VoicePhonePage::takeRedrawRequest() {
    return std::exchange(_state->redrawRequested, false) && _state->current();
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
