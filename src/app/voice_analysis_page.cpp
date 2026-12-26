// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/voice_analysis_page.h"
#include "app/view_list.h"
#include "game/high_security.h"
#include "game/voice_waveform.h"
#include <algorithm>
#include <cmath>

namespace HackerElite {
namespace {
constexpr std::array phases{"awaiting", "playing", "granted", "denied"};

void check(bool ok) {
    if (!ok)
        throw std::runtime_error(SDL_GetError());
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
        view->setIndicator(phase == Phase::Granted);
        ++serial;
    }
    void drawWave(SDL_Rect bounds);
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
    void build(const SessionState &snapshot, const GameEntry::SelectView &selectView, std::uint32_t now) {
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

        GameEntry::Form candidate(*shared.content, selectView, site + ".voice", "", "Voice");
        auto next = std::make_unique<ViewList>(renderer, ViewSource(shared, candidate.content), buttons, messages,
            candidate.target, [weak = self, generation = layout + 1](const std::string &action, int) {
                if (const auto owner = weak.lock(); owner && owner->layout == generation)
                    owner->select(action);
            });
        ViewList::Model model{0, false, false, {}, {}};
        model.layout = ViewList::Layout::Form;
        model.extra = {site, site == "computer" ? computer->name : computer->company};
        model.surface = [this](SDL_Rect bounds, ButtonState) { drawWave(bounds); };
        model.indicator = phase == Phase::Granted;
        next->compose(candidate.page, route.back(), model, opened);
        if (view) {
            next->update(now);
            next->draw();
        }
        form.emplace(std::move(candidate));
        ++layout;
        view = std::move(next);
    }
};
VoiceAnalysisPage::VoiceAnalysisPage(SDL_Renderer &r, const CatalogLoginData &s, ButtonManager &b, MessageBox &m,
                                     GameSession &g, const SessionState &snapshot, std::uint32_t now,
                                     std::uint32_t seed, VoiceAnalyserClock clock, const GameEntry::SelectView &select)
    : _state(std::make_shared<State>(r, s, b, m, g, snapshot, now, seed, std::move(clock))) {
    _state->self = _state;
    ButtonManager::Replacement replacement(b, {});
    _state->build(snapshot, select, now);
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
    s.build(*s.session.state(), [&content](std::string_view) { return &content; }, now);
    s.publish(std::move(proof), s.phase);
    replacement.commit();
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
    const std::weak_ptr<State> weak = _state;
    return std::make_unique<Commit>(
        [weak, serial = s.serial, before] {
            const auto s = weak.lock();
            return s && s->active() && s->serial == serial && (!before || s->session.state()->sameWorld(*before));
        },
        [weak, serial = s.serial, proof, phase] {
            if (const auto owner = weak.lock(); owner && owner->serial == serial)
                owner->publish(proof, phase);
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
    const auto sample = s.waveform.sample(phases[static_cast<unsigned>(s.phase)], time, s.sampled, s.wave, s.random);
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
    s.view->draw();
}

void VoiceAnalysisPage::State::drawWave(SDL_Rect bounds) {
    check(SDL_SetRenderDrawColor(&renderer, 0, 0, 0, 255));
    const SDL_FRect box{float(bounds.x), float(bounds.y), float(bounds.w), float(bounds.h)};
    check(SDL_RenderFillRect(&renderer, &box));
    constexpr std::array<int, 6> indices{0, 1, 2, 1, 3, 2};
    const auto x = [&](std::size_t i) { return box.x + i * box.w / wave.size(); };
    const auto y = [&](std::size_t i) { return box.y + box.h - wave[i] * box.h / 50.f; };
    for (std::size_t i = 1; i < wave.size(); ++i) {
        const float x0 = x(i - 1), x1 = x(i), y0 = y(i - 1), y1 = y(i);
        const float length = std::hypot(x1 - x0, y1 - y0), nx = -(y1 - y0) / length * .5f,
                    ny = (x1 - x0) / length * .5f;
        const SDL_FColor c0{.1f, .1f, wave[i - 1] / 40.f, 1}, c1{.1f, .1f, wave[i] / 40.f, 1};
        const std::array<SDL_Vertex, 4> line{{{{x0 + nx, y0 + ny}, c0, {}},
                                              {{x1 + nx, y1 + ny}, c1, {}},
                                              {{x0 - nx, y0 - ny}, c0, {}},
                                              {{x1 - nx, y1 - ny}, c1, {}}}};
        check(SDL_RenderGeometry(&renderer, nullptr, line.data(), 4, indices.data(), 6));
    }
    check(SDL_SetRenderDrawColor(&renderer, 255, 255, 255, 255));
    const SDL_FRect edge{box.x, box.y, box.w - 1, box.h - 1};
    check(SDL_RenderRect(&renderer, &edge));
}
} // namespace HackerElite
