// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/voice_phone_page.h"
#include "game/session_random.h"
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
} // namespace
struct VoicePhonePage::State {
    struct Step {
        RemoteText text;
        Phase phase;
        std::string sound;
        double delay;
    };
    SDL_Renderer &renderer;
    const GameSession &session;
    ButtonManager &buttons;
    PublicServerControls controls;
    RemoteTextPainter painter;
    VoicePhoneFacts facts;
    std::vector<std::string> route;
    std::uint64_t revision, connectionEpoch;
    Clock clock;
    RemoteText title, subtitle, initial;
    std::vector<Step> steps;
    std::vector<SoundCommand> sounds;
    std::size_t next = 0;
    bool started = false;
    double deadline;
    State(SDL_Renderer &renderer, const CatalogLoginData &s, ButtonManager &b, MessageBox &m, const GameSession &g,
          const SessionState &snapshot, std::uint32_t seed, Clock timer)
        : renderer(renderer), session(g), buttons(b),
          controls(s.data, s.content->catalogs(), s.assets->fonts, s.locale, s.localized, {&b, &m}),
          painter(renderer, s.assets->fonts, s.assets->theme),
          facts(prepareVoicePhone(*s.content, snapshot, destination(snapshot))), route(snapshot.route),
          revision(g.revision()), connectionEpoch(g.remoteAccessEpoch()), clock(std::move(timer)) {
        if (!clock)
            clock = [] { return double(SDL_GetTicksNS()) / 1000000.0; };
        const bool reference = !s.localized && s.locale == "en";
        const auto prepare = [&](const CatalogSelection &value, RemoteTextStyle style, SDL_Rect bounds) {
            return prepareRemoteText(s.data, s.assets->fonts, value, style, bounds, reference);
        };
        const auto format = [&](std::string_view key, const MessageArguments &args) {
            return s.content->catalogs().format(
                s.locale, "org.hackerelite.base:remote.phone." + std::string(key), args);
        };
        title = prepare(format("title", {{"person", facts.name}}), RemoteTextStyle::Title, {80, 60, 350, 25});
        subtitle = prepare(format("subtitle", {{"address", facts.address}}), RemoteTextStyle::Subtitle,
                           {80, 80, 350, 20});
        CatalogSelection transcript{{" ", s.locale, false}, "org.hackerelite.base", "org.hackerelite.base"};
        const auto body = [&] {
            return prepare(transcript, RemoteTextStyle::LocalText, {40, 140, 300, 250});
        };
        initial = body();
        const auto append = [&](std::string_view key) {
            const auto fragment = s.content->catalogs().lookup(
                s.locale, "org.hackerelite.base:remote.phone." + std::string(key));
            transcript.message.text += fragment.message.text;
            if (fragment.provider != "org.hackerelite.base")
                transcript.provider = fragment.provider;
        };
        const auto step = [&](Phase phase, std::string sound, double delay) {
            steps.push_back({body(), phase, std::move(sound), delay});
        };
        SessionRandom random(seed);
        const auto rings = (facts.answered ? 2 : 6) + random.draw(0, 2);
        const auto speech = 3 + random.draw(0, 1);
        for (int n = rings; n > 0; --n) {
            append("ringing");
            step(n > 1            ? Phase::Ringing
                 : facts.answered ? Phase::Connecting
                                  : Phase::HungUp,
                 "sounds/ringout.wav", 2500);
        }
        if (facts.answered) {
            append("connected");
            step(Phase::Speaking, "sounds/phonepickup.wav", 1500);
            for (int n = speech - 1; n >= 0; --n)
                step(n ? Phase::Speaking : Phase::HungUp,
                     "sounds/analyser/hello" + std::to_string(facts.voice) + "_" +
                         std::to_string(n > 2 ? n - 3 : n) + ".wav",
                     2500);
        }
        append(facts.answered ? "lost" : "unanswered");
        step(Phase::Complete, "sounds/phonepickup.wav", -1);
        for (const auto &[id, value] :
             std::array<std::pair<const char *, const RemoteText *>, 3>{{{"voicescreen_maintitle", &title},
                                                                         {"voicescreen_subtitle", &subtitle},
                                                                         {"voicescreen_text", &initial}}}) {
            auto control = controls.add(id, value->bounds);
            control->caption = value->text;
            for (const auto action : {PointerAction::Up, PointerAction::Down, PointerAction::Move})
                control->on(action, {});
        }
        deadline = std::trunc(clock() + 1000);
    }
    bool registered() const {
        return std::ranges::all_of(controls.registrations(),
                                   [&](const auto &b) { return buttons.contains(b); });
    }
    bool current() const {
        const auto *s = session.state();
        return started && session.revision() == revision && session.remoteAccessEpoch() == connectionEpoch &&
               s && s->bootComplete && s->connected && s->route == route && registered();
    }
};
VoicePhonePage::VoicePhonePage(SDL_Renderer &r, const CatalogLoginData &s, ButtonManager &b, MessageBox &m,
                               const GameSession &g, const SessionState &snapshot, std::uint32_t seed, Clock timer)
    : _state(std::make_unique<State>(r, s, b, m, g, snapshot, seed, std::move(timer))) {}
VoicePhonePage::~VoicePhonePage() = default;
void VoicePhonePage::start() noexcept {
    if (_state->started)
        return;
    _state->connectionEpoch = _state->session.remoteAccessEpoch();
    _state->started = true;
}
void VoicePhonePage::update() {
    auto &s = *_state;
    if (!s.current() || s.deadline < 0 || !(s.deadline < s.clock()))
        return;
    const auto &step = s.steps.at(s.next);
    auto caption = step.text.text;
    SoundCommand sound = PlaySound{step.sound, 1};
    if (s.sounds.size() >= maxPendingSoundCommands)
        throw std::runtime_error("Voice phone sound queue is full");
    s.sounds.reserve(s.sounds.size() + 1);
    const auto deadline = step.delay < 0 ? -1 : std::trunc(s.clock() + step.delay);
    s.sounds.push_back(std::move(sound));
    s.controls.registrations().back()->caption.swap(caption);
    s.deadline = deadline;
    ++s.next;
}
void VoicePhonePage::draw() {
    auto &s = *_state;
    if (!s.registered() || (s.started && !s.current()))
        return;
    const bool clipped = SDL_RenderClipEnabled(&s.renderer);
    SDL_Rect previous{};
    if (!SDL_GetRenderClipRect(&s.renderer, &previous))
        throw std::runtime_error(SDL_GetError());
    struct Restore {
        SDL_Renderer &renderer;
        bool clipped;
        SDL_Rect previous;
        ~Restore() { SDL_SetRenderClipRect(&renderer, clipped ? &previous : nullptr); }
    } restore{s.renderer, clipped, previous};
    s.painter.draw(s.title);
    s.painter.draw(s.subtitle);
    s.painter.draw(s.next ? s.steps[s.next - 1].text : s.initial);
}
bool VoicePhonePage::animating() const { return _state->current() && _state->deadline >= 0; }
VoicePhonePage::Phase VoicePhonePage::phase() const {
    return _state->next ? _state->steps[_state->next - 1].phase : Phase::Ringing;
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
const std::vector<std::shared_ptr<Button>> &VoicePhonePage::registrations() const {
    return _state->controls.registrations();
}
std::vector<SoundCommand> VoicePhonePage::takeSoundCommands() {
    auto sounds = std::exchange(_state->sounds, {});
    return _state->current() ? std::move(sounds) : std::vector<SoundCommand>{};
}
} // namespace HackerElite
