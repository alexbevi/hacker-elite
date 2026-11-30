// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/voice_analysis_page.h"
#include "game/high_security.h"
#include "ui/caption_reveal.h"
#include "ui/image_texture.h"
#include "ui/remote_text.h"
#include <algorithm>
#include <cmath>

namespace HackerElite {
namespace {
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
struct RenderState {
    SDL_Renderer &renderer;
    SDL_Rect clip{};
    bool clipped;
    SDL_BlendMode blend;
    float r, g, b, a;
    explicit RenderState(SDL_Renderer &value) : renderer(value), clipped(SDL_RenderClipEnabled(&value)) {
        check(SDL_GetRenderClipRect(&renderer, &clip));
        check(SDL_GetRenderDrawBlendMode(&renderer, &blend));
        check(SDL_GetRenderDrawColorFloat(&renderer, &r, &g, &b, &a));
    }
    ~RenderState() {
        SDL_SetRenderClipRect(&renderer, clipped ? &clip : nullptr);
        SDL_SetRenderDrawBlendMode(&renderer, blend);
        SDL_SetRenderDrawColorFloat(&renderer, r, g, b, a);
    }
    RenderState(const RenderState &) = delete;
    RenderState &operator=(const RenderState &) = delete;
};
} // namespace
struct VoiceAnalysisPage::State {
    // A new playback retires the preceding result even while the same controls remain registered.
    struct Proof final : HighSecurityPresentation {
        std::weak_ptr<State> owner;
        std::shared_ptr<bool> live;
        Proof(std::weak_ptr<State> state, std::shared_ptr<bool> token)
            : owner(std::move(state)), live(std::move(token)) {}
        bool active() const noexcept override {
            const auto s = owner.lock();
            return *live && s && s->active();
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
    PublicServerControls controls;
    RemoteTextPainter painter;
    std::weak_ptr<State> self;
    std::vector<std::string> route;
    std::uint64_t revision, epoch = 0, serial = 0;
    std::optional<std::uint64_t> lanConnection;
    std::optional<std::uint32_t> lanNode;
    std::uint32_t now;
    VoiceAnalyserClock clock;
    double observed = 0, sampled = 0;
    SessionRandom random;
    std::array<int, 25> wave{};
    std::array<std::unique_ptr<ImageTexture>, 2> access;
    std::array<RemoteText, 2> resultText;
    std::vector<RemoteText> labels;
    CatalogSelection sentenceSelection;
    std::unique_ptr<CaptionReveal> reveal;
    std::optional<RemoteText> sentence;
    Phase phase = Phase::Awaiting;
    bool started = false, request = false, reference;
    std::optional<SessionAuthentication> identity;
    std::shared_ptr<bool> live;
    std::shared_ptr<HighSecurityPresentation> proof;
    State(SDL_Renderer &r, const CatalogLoginData &s, ButtonManager &b, MessageBox &m, GameSession &g,
          const SessionState &snapshot, std::uint32_t tick, std::uint32_t seed, VoiceAnalyserClock timer)
        : renderer(r), shared(s), buttons(b), session(g),
          controls(s.data, s.content->catalogs(), s.assets->fonts, s.locale, s.localized, {&b, &m}),
          painter(r, s.assets->fonts, s.assets->theme), route(snapshot.route), revision(g.revision()), now(tick),
          clock(std::move(timer)), random(seed), reference(!s.localized && s.locale == "en") {
        const auto *computer = route.empty() ? nullptr : snapshot.computerAt(route.back());
        const auto *requirements = g.highSecurityRequirements(snapshot);
        if (!snapshot.connected || route.size() < 2 || !computer || !requirements ||
            std::ranges::none_of(*requirements,
                                 [](const auto &v) { return v.kind == SecurityChallengeKind::Voice; }))
            throw std::logic_error("Voice page requires its configured child connection");
        if (const auto *node = g.lanMainServerPage()) lanNode = node->id;
        for (auto &height : wave)
            height = random.draw(0, 39);
        if (!clock)
            clock = [] { return double(SDL_GetTicksNS()) / 1000000.; };
    }
    bool registered() const {
        return std::ranges::all_of(controls.registrations(), [&](const auto &b) { return buttons.contains(b); });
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
    CatalogSelection lookup(std::string_view key) const {
        return shared.content->catalogs().lookup(shared.locale,
                                                 "org.hackerelite.base:remote.voice." + std::string(key));
    }
    RemoteText text(const CatalogSelection &value, RemoteTextStyle style, SDL_Rect box) {
        RenderState restore(renderer);
        auto result = prepareRemoteText(shared.data, shared.assets->fonts, value, style, box, reference);
        painter.draw(result, 0);
        return result;
    }
    void label(std::string id, CatalogSelection value, RemoteTextStyle style, SDL_Rect box) {
        auto prepared = text(value, style, box);
        auto b = controls.add(std::move(id), box);
        b->caption = prepared.text;
        for (const auto action : {PointerAction::Up, PointerAction::Down, PointerAction::Move})
            b->on(action, {});
        labels.push_back(std::move(prepared));
    }
    void build(const SessionState &snapshot) {
        RenderState restore(renderer);
        const auto *computer = snapshot.computerAt(route.back());
        auto heading = session.lanMainServerPage()
            ? shared.content->catalogs().lookup(shared.locale, "org.hackerelite.base:remote.lan-main-server.title")
            : computer->security.type == 4
            ?shared.content->catalogs().format(shared.locale,"org.hackerelite.base:remote.company.title",{{"company",computer->company}})
            :hasBankAdministration(snapshot,computer->address)
            ?shared.content->catalogs().format(shared.locale,"org.hackerelite.base:public-service.bank.title",{{"company",computer->company}})
            :shared.content->catalogs().format(shared.locale, "org.hackerelite.base:remote.voice.title",{{"computer", computer->name}});
        label("voicescreen_maintitle", heading, RemoteTextStyle::Title, {80, 60, 350, 25});
        label("voicescreen_subtitle", lookup("subtitle"), RemoteTextStyle::Subtitle, {80, 80, 350, 20});
        label("voicescreen_instructions", lookup("instructions"), RemoteTextStyle::ClippedText, {50, 130, 400, 15});
        controls.add("voicescreen_background", {50, 180, 380, 150});
        controls.add("voicescreen_analysis", {75, 225, 100, 50});
        auto line = controls.add("voicescreen_sentence", {185, 225, 250, 50});
        sentenceSelection = lookup("sentence");
        const auto full = text(sentenceSelection, RemoteTextStyle::ClippedBody, line->bounds);
        const TextBuffer target(shared.data, full.text);
        if (target.graphemes() > UINT32_MAX / 50)
            throw std::runtime_error("Voice sentence duration is exhausted");
        reveal = std::make_unique<CaptionReveal>(shared.data, " ");
        reveal->start(full.text, now, static_cast<std::uint32_t>(target.graphemes() * 50));
        auto selection = sentenceSelection;
        selection.message.text = reveal->text();
        sentence = text(selection, RemoteTextStyle::ClippedBody, line->bounds);
        line->caption = sentence->text;
        auto button = controls.add("voicescreen_access", {300, 300, 100, 20});
        for (unsigned i = 0; i < 2; ++i) {
            resultText[i] = text(lookup(i ? "granted" : "denied"), RemoteTextStyle::Button, button->bounds);
            if (resultText[i].legacy) {
                const auto name = std::string("graphics/") + (i ? "accessgranted.tif" : "accessdenied.tif");
                access[i] = std::make_unique<ImageTexture>(renderer, decodeTiff(shared.resources->read(name), name));
            }
        }
        button->caption = resultText[0].text;
        button->on(PointerAction::Up, [weak = self](Button &) {
            if (const auto s = weak.lock();
                s && s->active() && !s->controls.messages().visible() && s->phase == Phase::Granted)
                s->request = true;
        });
    }
};
VoiceAnalysisPage::VoiceAnalysisPage(SDL_Renderer &r, const CatalogLoginData &s, ButtonManager &b, MessageBox &m,
                                     GameSession &g, const SessionState &snapshot, std::uint32_t now,
                                     std::uint32_t seed, VoiceAnalyserClock clock)
    : _state(std::make_shared<State>(r, s, b, m, g, snapshot, now, seed, std::move(clock))) {
    _state->self = _state;
    ButtonManager::Replacement replacement(b, {});
    _state->build(snapshot);
    replacement.commit(ButtonManager::Replacement::Interaction::Retain);
}
VoiceAnalysisPage::~VoiceAnalysisPage() {
    _state->started = false;
    if (_state->live)
        *_state->live = false;
    _state->controls.cancel();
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
bool VoiceAnalysisPage::animating() const {
    return current();
}
const std::vector<std::shared_ptr<Button>> &VoiceAnalysisPage::registrations() const {
    return _state->controls.registrations();
}
std::unique_ptr<VoiceAnalyserCommit> VoiceAnalysisPage::preparePlayback(VoicePlaybackAction action,
                                                                        std::string_view sampleName) {
    auto &s = *_state;
    if (!s.active() || s.serial == UINT64_MAX || action == VoicePlaybackAction::None)
        throw std::logic_error("Voice playback requires its current child");
    auto live = std::make_shared<bool>(true);
    auto proof = std::make_shared<State::Proof>(_state, live);
    auto identity = std::make_shared<std::optional<SessionAuthentication>>();
    std::shared_ptr<SessionState> before;
    Phase phase = Phase::Playing;
    if (action == VoicePlaybackAction::Finish) {
        before = std::make_shared<SessionState>(*s.session.state());
        auto result = s.session.prepareVoiceAuthentication(sampleName, proof);
        if (result)
            identity->emplace(std::move(*result));
        phase = *identity ? Phase::Granted : Phase::Denied;
    }
    auto caption = s.resultText[phase == Phase::Granted].text;
    const std::weak_ptr<State> weak = _state;
    return std::make_unique<Commit>(
        [weak, serial = s.serial, before] {
            const auto s = weak.lock();
            return s && s->active() && s->serial == serial && (!before || s->session.state()->sameWorld(*before));
        },
        [weak, live, proof, identity, phase, caption = std::move(caption)]() mutable {
            const auto s = weak.lock();
            if (s->live)
                *s->live = false;
            s->identity.reset();
            if (*identity)
                s->identity.emplace(std::move(**identity));
            s->live = std::move(live);
            s->proof = std::move(proof);
            s->phase = phase;
            s->request = false;
            s->buttons.get("voicescreen_access")->caption.swap(caption);
            ++s->serial;
        });
}
bool VoiceAnalysisPage::takeAccessRequest() {
    return std::exchange(_state->request, false) && current() && _state->phase == Phase::Granted;
}
std::optional<SessionAuthentication> VoiceAnalysisPage::authenticate() const {
    if (!current())
        throw std::logic_error("Voice child retired before Access");
    if (_state->phase != Phase::Granted || !_state->identity)
        return {};
    return _state->session.prepareVoiceReturn(*_state->identity);
}
std::shared_ptr<HighSecurityPresentation> VoiceAnalysisPage::presentation() const {
    return _state->proof;
}
void VoiceAnalysisPage::update(std::uint32_t now) {
    auto &s = *_state;
    s.now = now;
    if (!current())
        return;
    const auto time = s.clock();
    if (!std::isfinite(time) || time < s.observed || time > 9007199254730000.)
        throw std::runtime_error("Invalid voice presentation clock");
    auto wave = s.wave;
    auto random = s.random;
    if (time > s.sampled + 75) {
        const int density = s.phase == Phase::Playing ? 40 : 10;
        for (auto &height : wave)
            height = std::clamp(height - (density >> 2) + random.draw(0, (density >> 1) - 1), 0, density);
    }
    s.reveal->update(now);
    if (s.reveal->text() != s.sentence->text) {
        auto selected = s.sentenceSelection;
        selected.message.text = s.reveal->text();
        auto next = s.text(selected, RemoteTextStyle::ClippedBody, {185, 225, 250, 50});
        auto caption = next.text;
        s.sentence = std::move(next);
        s.buttons.get("voicescreen_sentence")->caption.swap(caption);
    }
    s.wave = wave;
    s.random = random;
    if (time > s.sampled + 75)
        s.sampled = std::trunc(time);
    s.observed = time;
}
void VoiceAnalysisPage::draw() {
    auto &s = *_state;
    if (!s.registered() || (s.started && !current() && !s.retainedOnLan()))
        return;
    RenderState restore(s.renderer);
    check(SDL_SetRenderClipRect(&s.renderer, nullptr));
    check(SDL_SetRenderDrawBlendMode(&s.renderer, SDL_BLENDMODE_BLEND));
    const SDL_FColor dark{8 / 255.f, 20 / 255.f, 0, 1}, blue{8 / 255.f, 20 / 255.f, 124 / 255.f, 1};
    const std::array<SDL_Vertex, 4> background{
        {{{50, 180}, blue, {}}, {{430, 180}, dark, {}}, {{50, 330}, dark, {}}, {{430, 330}, blue, {}}}};
    constexpr std::array<int, 6> indices{0, 1, 2, 1, 3, 2};
    check(SDL_RenderGeometry(&s.renderer, nullptr, background.data(), 4, indices.data(), 6));
    check(SDL_SetRenderDrawColor(&s.renderer, 81, 138, 215, 255));
    const SDL_FRect border{50, 180, 379, 149};
    check(SDL_RenderRect(&s.renderer, &border));
    check(SDL_SetRenderDrawColor(&s.renderer, 0, 0, 0, 255));
    const SDL_FRect box{75, 225, 100, 50};
    check(SDL_RenderFillRect(&s.renderer, &box));
    for (std::size_t i = 1; i < s.wave.size(); ++i) {
        const float x0 = 75 + float((i - 1) * 4), x1 = 75 + float(i * 4), y0 = 275.f - s.wave[i - 1],
                    y1 = 275.f - s.wave[i];
        const float length = std::hypot(x1 - x0, y1 - y0), nx = -(y1 - y0) / length * .5f,
                    ny = (x1 - x0) / length * .5f;
        const SDL_FColor c0{.1f, .1f, s.wave[i - 1] / 40.f, 1}, c1{.1f, .1f, s.wave[i] / 40.f, 1};
        const std::array<SDL_Vertex, 4> line{{{{x0 + nx, y0 + ny}, c0, {}},
                                              {{x1 + nx, y1 + ny}, c1, {}},
                                              {{x0 - nx, y0 - ny}, c0, {}},
                                              {{x1 - nx, y1 - ny}, c1, {}}}};
        check(SDL_RenderGeometry(&s.renderer, nullptr, line.data(), 4, indices.data(), 6));
    }
    check(SDL_SetRenderDrawColor(&s.renderer, 255, 255, 255, 255));
    const SDL_FRect edge{75, 225, 99, 49};
    check(SDL_RenderRect(&s.renderer, &edge));
    for (const auto &label : s.labels)
        s.painter.draw(label);
    s.painter.draw(*s.sentence);
    const auto index = s.phase == Phase::Granted ? 1U : 0U;
    check(SDL_SetRenderClipRect(&s.renderer, nullptr));
    if (s.access[index])
        s.access[index]->draw(300, 300, ImageDrawMode::Opaque);
    else
        s.painter.draw(s.resultText[index]);
}
} // namespace HackerElite
