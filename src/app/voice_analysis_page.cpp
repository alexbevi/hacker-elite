// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/voice_analysis_page.h"
#include "app/view_list.h"
#include "game/high_security.h"
#include "game/voice_waveform.h"
#include <algorithm>
#include <cmath>

namespace HackerElite {
namespace {
constexpr std::array<std::string_view, 4> phases{"awaiting", "playing", "granted", "denied"};

struct PlaybackPresentation {
    std::string_view waveform;
    bool indicator = false;
};

PlaybackPresentation selectPresentation(const ContentSet &content, VoiceAnalysisPage::Phase phase,
                                         std::string_view event, std::string_view previous) {
    const auto checkedPhase = phases.at(static_cast<unsigned>(phase));
    PlaybackPresentation presentation{checkedPhase};
    const std::array<ScriptValue, 3> args{std::string(checkedPhase), std::string(event), std::string(previous)};
    bool selectedWaveform = false;
    using enum ScriptKind;
    const auto indicator = content.invokeView("hacker-elite:voice-analysis-indicator", "handle", args,
        {{"waveform", {String}, Nil, [&](auto values) -> ScriptValue {
            const auto &name = std::get<std::string>(values.front());
            const auto selected = std::ranges::find(phases, std::string_view(name));
            if (selectedWaveform || selected == phases.end())
                throw std::runtime_error("Invalid Voice Analysis waveform profile");
            selectedWaveform = true;
            presentation.waveform = *selected;
            return {};
        }}});
    if (indicator != "on" && indicator != "off")
        throw std::runtime_error("Invalid Voice Analysis indicator");
    presentation.indicator = indicator == "on";
    return presentation;
}

struct Commit final : VoiceAnalyserCommit {
    std::function<bool()> valid;
    std::function<void()> operation;
    Commit(std::function<bool()> v, std::function<void()> f) : valid(std::move(v)), operation(std::move(f)) {}
    bool current() const noexcept override { return valid(); }
    void publish() noexcept override { operation(); }
};
} // namespace
struct VoiceAnalysisPage::State {
    // A new playback retires the preceding result even while the same controls remain registered.
    struct Proof final : HighSecurityPresentation {
        std::weak_ptr<State> owner;
        std::optional<SessionAuthentication> identity;
        bool live = true;
        explicit Proof(std::weak_ptr<State> state) : owner(std::move(state)) {}
        bool active() const noexcept override {
            const auto s = owner.lock();
            return live && s && s->active();
        }
        bool belongsTo(const GameSession &session) const noexcept override {
            const auto s = owner.lock();
            return s && &s->session == &session;
        }
        std::optional<SecurityChallengeKind> challenge() const noexcept override {
            return SecurityChallengeKind::Voice;
        }
    };
    SDL_Renderer &renderer;
    const CatalogLoginData &shared;
    ButtonManager &buttons;
    GameSession &session;
    MessageBox &messages;
    std::optional<GameEntry::Form> form;
    std::unique_ptr<ViewList> view;
    std::optional<std::string> error;
    std::uint64_t layout = 0;
    std::weak_ptr<State> self;
    std::vector<std::string> route;
    std::uint64_t revision, epoch = 0, serial = 0;
    std::optional<std::uint64_t> lanConnection;
    std::optional<std::uint32_t> lanNode;
    std::uint32_t opened;
    VoiceAnalyserClock clock;
    double observed = 0, sampled = 0;
    SessionRandom random;
    VoiceWaveformRule waveform;
    VoiceWaveHeights wave{};
    std::string_view waveformProfile;
    Phase phase = Phase::Awaiting;
    bool started = false, request = false;
    std::shared_ptr<Proof> proof;
    State(SDL_Renderer &r, const CatalogLoginData &s, ButtonManager &b, MessageBox &m, GameSession &g,
          const SessionState &snapshot, std::uint32_t tick, std::uint32_t seed, VoiceAnalyserClock timer)
        : renderer(r), shared(s), buttons(b), session(g), messages(m), route(snapshot.route),
          revision(g.revision()), opened(tick), clock(std::move(timer)), random(seed), waveform(*s.content) {
        if (const auto *node = g.lanMainServerPage()) lanNode = node->id;
        const auto initial = waveform.sample("initial", 0, 0, wave, random);
        if (!initial) throw std::runtime_error("Voice page requires an initial waveform frame");
        wave = initial->heights;
        random = initial->random;
        if (!clock)
            clock = [] { return double(SDL_GetTicksNS()) / 1000000.; };
    }
    bool registered() const {
        return std::ranges::all_of(view->registrations(), [&](const auto &b) { return buttons.contains(b); });
    }
    bool attached() const {
        const auto *state = session.state();
        return state && state->bootComplete && state->connected && state->route == route &&
            session.revision() == revision;
    }
    bool retainedOnLan() const {
        const auto *node = session.currentLanNode();
        return lanConnection && session.lanConnectionEpoch() == lanConnection &&
            node && node->kind == LanNodeKind::FileServer && attached();
    }
    bool active() const noexcept {
        if (!started || !attached() || !registered()) return false;
        if (!lanNode) return session.remoteAccessEpoch() == epoch;
        const auto *node = session.lanMainServerPage();
        return node && node->id == *lanNode && session.lanConnectionEpoch() == lanConnection &&
            (session.remoteAccessEpoch() == epoch || session.retainsLanPage(*lanNode));
    }
    void publish(std::shared_ptr<Proof> next, Phase result) noexcept {
        if (proof) proof->live = false;
        proof = std::move(next);
        phase = result;
        request = false;
        ++serial;
    }
    void select(const std::string &action) {
        if (!active() || messages.visible() || request) return;
        try {
            const auto command = form->dispatch({"action", action}, session.state()->speed > 0, false,
                                                std::string(phases[static_cast<unsigned>(phase)])).command;
            if (!command) return;
            if (command->name != "access" || !command->argument.empty())
                throw std::runtime_error("Invalid voice action");
            request = phase == Phase::Granted;
        } catch (const std::exception &failure) {
            error = failure.what();
        }
    }
    void build(const SessionState &snapshot, const GameEntry::SelectView &selectView,
               std::uint32_t now, std::string_view operation) {
        const auto *computer = route.empty() ? nullptr : snapshot.computerAt(route.back());
        const auto *requirements = session.highSecurityRequirements(snapshot);
        if (!snapshot.connected || route.size() < 2 || !computer || !requirements ||
            std::ranges::none_of(*requirements,
                                 [](const auto &v) { return v.kind == SecurityChallengeKind::Voice; }))
            throw std::logic_error("Voice page requires its configured child connection");
        std::string site = "computer";
        if (lanNode) site = "lan-main-server";
        else if (computer->security.type == 4) site = "mainframe";
        else if (hasBankAdministration(snapshot, computer->address)) site = "bank";

        const auto name = operation.empty() ? site + ".voice" : std::string(operation);
        GameEntry::Form candidate(*shared.content, selectView, name, "", "Voice");
        auto next = std::make_unique<ViewList>(renderer, ViewSource(shared, candidate.content), buttons, messages,
            candidate.target, [weak = self, generation = layout + 1](const std::string &action, int) {
                if (const auto owner = weak.lock(); owner && owner->layout == generation)
                    owner->select(action);
            });
        ViewList::Model model{0, false, false, {}, {}};
        model.layout = ViewList::Layout::Form;
        model.extra = {site, site == "computer" ? computer->name : computer->company};
        const auto presentation = selectPresentation(candidate.content, phase, view ? "reload" : "attach",
                                                     waveformProfile);
        model.indicator = presentation.indicator;
        next->compose(candidate.page, route.back(), model, opened);
        if (!next->hasSamplePlot()) throw std::runtime_error("Missing Voice Analysis sample plot");
        if (view) {
            next->update(now);
            next->draw(0, wave);
        }
        form.emplace(std::move(candidate));
        ++layout;
        view = std::move(next);
        waveformProfile = presentation.waveform;
    }
};
VoiceAnalysisPage::VoiceAnalysisPage(SDL_Renderer &r, const CatalogLoginData &s, ButtonManager &b, MessageBox &m,
                                     GameSession &g, const SessionState &snapshot, std::uint32_t now,
                                     std::uint32_t seed, VoiceAnalyserClock clock,
                                     const GameEntry::SelectView &select, std::string_view operation)
    : _state(std::make_shared<State>(r, s, b, m, g, snapshot, now, seed, std::move(clock))) {
    _state->self = _state;
    ButtonManager::Replacement replacement(b, {});
    _state->build(snapshot, select, now, operation);
    replacement.commit(ButtonManager::Replacement::Interaction::Retain);
}
VoiceAnalysisPage::~VoiceAnalysisPage() {
    _state->started = false;
}
void VoiceAnalysisPage::reload(const ContentSet &content, std::uint32_t now) {
    auto &s = *_state;
    if (!s.active() || s.messages.visible() || s.serial == UINT64_MAX)
        throw std::logic_error("Voice reload requires its current child");

    auto proof = std::make_shared<State::Proof>(_state);
    if (s.proof && s.proof->identity)
        proof->identity.emplace(s.session.prepareVoiceReturn(*s.proof->identity, proof));
    ButtonManager::Replacement replacement(s.buttons, registrations());
    s.build(*s.session.state(), [&content](std::string_view) { return &content; }, now, s.form->operation);
    s.publish(std::move(proof), s.phase);
    replacement.commit(ButtonManager::Replacement::Interaction::Reset,
                       ButtonManager::Replacement::Placement::PreviousLayer);
}
std::optional<std::string> VoiceAnalysisPage::takeError() {
    return std::exchange(_state->error, {});
}
void VoiceAnalysisPage::start() noexcept {
    _state->epoch = _state->session.remoteAccessEpoch();
    _state->lanConnection = _state->session.lanConnectionEpoch();
    _state->started = true;
}
bool VoiceAnalysisPage::current() const noexcept {
    return _state->active();
}
VoiceAnalysisPage::Phase VoiceAnalysisPage::phase() const {
    return _state->phase;
}
std::string_view VoiceAnalysisPage::routeName() const { return _state->form->operation; }
TutorialRemotePage VoiceAnalysisPage::observation() const { return _state->form->observation; }
bool VoiceAnalysisPage::animating() const {
    return current();
}
std::vector<std::shared_ptr<Button>> VoiceAnalysisPage::registrations() const {
    return _state->view->registrations();
}
std::unique_ptr<VoiceAnalyserCommit> VoiceAnalysisPage::preparePlayback(VoicePlaybackAction action,
                                                                        std::string_view sampleName) {
    auto &s = *_state;
    if (!s.active() || s.serial == UINT64_MAX || action == VoicePlaybackAction::None)
        throw std::logic_error("Voice playback requires its current child");
    auto proof = std::make_shared<State::Proof>(_state);
    std::shared_ptr<SessionState> before;
    Phase phase = Phase::Playing;
    if (action == VoicePlaybackAction::Finish) {
        before = std::make_shared<SessionState>(*s.session.state());
        auto result = s.session.prepareVoiceAuthentication(sampleName, proof);
        if (result)
            proof->identity.emplace(std::move(*result));
        phase = proof->identity ? Phase::Granted : Phase::Denied;
    }
    const auto presentation = selectPresentation(s.form->content, phase,
        action == VoicePlaybackAction::Finish ? "finish" : "start", s.waveformProfile);
    const std::weak_ptr<State> weak = _state;
    return std::make_unique<Commit>(
        [weak, serial = s.serial, before] {
            const auto s = weak.lock();
            return s && s->active() && s->serial == serial && (!before || s->session.state()->sameWorld(*before));
        },
        [weak, serial = s.serial, proof, phase, presentation] {
            if (const auto owner = weak.lock(); owner && owner->serial == serial && owner->active()) {
                owner->view->setIndicator(presentation.indicator);
                owner->waveformProfile = presentation.waveform;
                owner->publish(proof, phase);
            }
        });
}
bool VoiceAnalysisPage::takeAccessRequest() {
    return std::exchange(_state->request, false) && current() && _state->phase == Phase::Granted;
}
std::optional<SessionAuthentication> VoiceAnalysisPage::authenticate() const {
    if (!current())
        throw std::logic_error("Voice child retired before Access");
    if (_state->phase != Phase::Granted || !_state->proof || !_state->proof->identity)
        return {};
    return _state->session.prepareVoiceReturn(*_state->proof->identity);
}
std::shared_ptr<HighSecurityPresentation> VoiceAnalysisPage::presentation() const {
    return _state->proof;
}
void VoiceAnalysisPage::update(std::uint32_t now) {
    auto &s = *_state;
    if (!current())
        return;
    const auto time = s.clock();
    if (!std::isfinite(time) || time < s.observed || time > 9007199254730000.)
        throw std::runtime_error("Invalid voice presentation clock");
    const auto sample = s.waveform.sample(s.waveformProfile, time, s.sampled, s.wave, s.random);
    s.view->update(now);
    if (sample) {
        s.wave = sample->heights;
        s.random = sample->random;
        s.sampled = sample->sampledAt;
    }
    s.observed = time;
}
void VoiceAnalysisPage::draw() {
    auto &s = *_state;
    if (!s.registered() || (s.started && !current() && !s.retainedOnLan()))
        return;
    s.view->draw(0, s.wave);
}

} // namespace HackerElite
