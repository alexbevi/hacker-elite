// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/password_screen_page.h"
#include "app/game_entry.h"
#include "game/high_security.h"
#include "app/view_arguments.h"
#include "app/view_list.h"
#include "content/view_action.h"
#include "ui/login_input.h"
#include <algorithm>
#include <array>
#include <ctime>
#include <utility>

namespace HackerElite {
namespace {
std::optional<std::string_view> firstQuoted(std::string_view value) {
    const auto first = value.find('\'');
    if (first == value.npos) return {};
    const auto last = value.find('\'', first + 1);
    if (last == value.npos) return {};
    return value.substr(first + 1, last - first - 1);
}
}
struct PasswordScreenPage::State final : PasswordTargetPresentation {
    struct Source final : HighSecurityPresentation {
        std::weak_ptr<State> owner;
        explicit Source(std::weak_ptr<State> value):owner(std::move(value)){}
        bool active() const noexcept override {const auto s=owner.lock();return s && s->active();}
        bool belongsTo(const GameSession &g) const noexcept override {const auto s=owner.lock();return s && &s->session==&g;}
        std::optional<SecurityChallengeKind> challenge() const noexcept override {return SecurityChallengeKind::Password;}
    };
    SDL_Renderer &renderer;
    const CatalogLoginData &shared;
    ButtonManager &buttons;
    GameSession &session;
    MessageBox &messages;
    const ContentSet *content;
    std::string operation, target;
    TutorialRemotePage observation;
    std::unique_ptr<ViewList> view;
    std::string page, fieldId;
    int pace = 0;
    std::weak_ptr<State> self;
    std::vector<std::string> route;
    std::optional<SessionInitializedWorld> roles;
    SessionPasswordChallenge challenge;
    std::optional<std::vector<SessionSecurityChallenge>> requirements;
    std::shared_ptr<HighSecurityPresentation> source;
    std::string company;
    bool bank = false, lan = false, lanAuthentication = false, plotPersonal = false;
    std::optional<InitializedComputerRole> siteRole;
    std::optional<LanNodeKind> lanPassword;
    std::optional<std::uint32_t> lanPasswordNodeId;
    std::uint64_t revision, access = 0;
    std::optional<std::uint64_t> lanConnection;
    std::uint32_t now;
    bool started = false, failed = false, poll = false;
    std::unique_ptr<LoginInput> input;
    std::optional<PasswordTarget> taskTarget;
    std::optional<std::string> known, error;

    State(SDL_Renderer &r, const CatalogLoginData &s, ButtonManager &b, MessageBox &m, GameSession &game,
          const SessionState &snapshot, std::uint32_t time, Entry entry, const SelectView &select)
        : renderer(r), shared(s), buttons(b), session(game), messages(m), content(s.content.get()),
          route(snapshot.route), roles(snapshot.initializedWorld), revision(game.revision()), now(time) {
        const auto *computer = route.empty() ? nullptr : snapshot.computerAt(route.back());
        const bool reset = entry == Entry::LanReset;
        const bool direct = entry == Entry::Direct;
        const bool logServer = entry == Entry::LanLogServer;
        const auto role = roles && computer ? roles->role(computer->address) : std::nullopt;
        plotPersonal = computer && computer->layout == ComputerLayout::PlotPersonal;
        if (isScopedPasswordRole(role)) siteRole = role;
        if (direct && role != InitializedComputerRole::Protovision && !plotPersonal)
            throw std::logic_error("Direct password entry requires a standalone site");
        bank=computer && hasBankAdministration(snapshot,computer->address);
        const auto *mainServer = direct || reset ? nullptr : game.lanMainServerPage();
        const auto *authenticationNode = direct || reset ? nullptr : game.lanAuthenticationPage();
        lan = mainServer != nullptr;
        lanAuthentication = authenticationNode != nullptr;
        const auto *node = direct ? nullptr : reset ? game.lanEntryNode() :
            logServer ? game.lanLogServerPage() : game.lanPasswordNode();
        if (node) lanPassword = node->kind;
        if (reset && (!node || node->kind != LanNodeKind::Modem || !node->passwordChallenge))
            throw std::logic_error("LAN reset requires its dialled modem challenge");
        if (logServer && !node)
            throw std::logic_error("LAN log-server entry requires its welcome");
        if (node) lanPasswordNodeId = node->id;
        else if (authenticationNode) lanPasswordNodeId = authenticationNode->id;
        else if (mainServer) lanPasswordNodeId = mainServer->id;
        const auto *captured = direct ? (computer && computer->passwordChallenge ? &*computer->passwordChallenge : nullptr)
            : node ? &*node->passwordChallenge : game.passwordScreenChallenge();
        const auto *parent = direct || lanPassword ? nullptr : game.highSecurityRequirements(snapshot);
        const bool standalone = computer && !computer->highSecurity &&
            (siteRole || plotPersonal || role == InitializedComputerRole::InterNic);
        const bool protectedSite = bank || lan || lanAuthentication;
        const bool parentPassword = parent && std::ranges::any_of(*parent,
            [](const auto &requirement) { return requirement.kind == SecurityChallengeKind::Password; });
        if (!snapshot.connected || route.size() < 2 || !computer || !captured ||
            (!lanPassword && !(protectedSite ? parentPassword : standalone)))
            throw std::logic_error("Password screen requires its known captured challenge");
        challenge = *captured;
        if (parent) requirements = *parent;
        company = computer->company;
        operation = site() + ".password";
        if (select) {
            if (const auto *views = select(operation)) content = views;
        }
        target = GameEntry::loginTarget(*content, operation, "Password");
        observation = GameEntry::observe(*content, operation, "form");

        const auto key = direct || reset || logServer ? std::string_view(route.back()) : game.passwordScreenKey();
        const auto nodeScope = direct || reset ? std::nullopt : game.passwordScreenNodeScope();
        const auto code = std::ranges::find_if(snapshot.codes, [&](const SessionCode &saved) {
            return saved.address == key && saved.lanNode == nodeScope;
        });
        if (code != snapshot.codes.end()) known = code->value;
    }
    bool registered() const {
        return std::ranges::all_of(view->registrations(), [&](const auto &button) { return buttons.contains(button); });
    }
    bool attached() const {
        const auto *state = session.state();
        return state && state->bootComplete && state->connected && state->route == route &&
            session.revision() == revision && state->initializedWorld == roles;
    }
    bool retainedOnLan() const {
        const auto *node = session.currentLanNode();
        return lanConnection && session.lanConnectionEpoch() == lanConnection &&
            node && node->kind == LanNodeKind::FileServer && attached();
    }
    bool valid() const {
        if (!attached() || (session.remoteAccessEpoch() != access && (!lanPasswordNodeId || !retainedOnLan()))) return false;
        const auto *state = session.state();
        const auto *computer = state->computerAt(route.back());
        const auto *captured = session.passwordScreenChallenge();
        const auto *node = lan ? session.lanMainServerPage() :
            lanAuthentication ? session.lanAuthenticationPage() : session.lanPasswordNode();
        const auto *parent = lanPassword ? nullptr : session.highSecurityRequirements(*state);
        return computer && captured && *captured == challenge &&
            (!plotPersonal || computer->layout == ComputerLayout::PlotPersonal) &&
            (parent ? requirements && *parent == *requirements : !requirements) &&
            (!bank || hasBankAdministration(*state, computer->address)) &&
            (!lanPassword || (node && node->kind == *lanPassword)) &&
            (!lanPasswordNodeId || (node && node->id == *lanPasswordNodeId));
    }
    bool active() const noexcept override { return started && !failed && input && registered() && valid(); }
    std::string site() const {
        if (plotPersonal) return "plot-personal";
        if (lanPassword == LanNodeKind::Terminal) return "lan-terminal";
        if (lanPassword == LanNodeKind::LogServer) return "lan-log-server";
        if (lanPassword) return "lan-modem";
        if (lanAuthentication) return "lan-authentication";
        if (lan) return "lan-main-server";
        if (bank) return "bank";
        return siteRole ? std::string(initializedComputerRoleName(*siteRole)) : "internic";
    }
    InputFieldReveal revealCode(std::string_view code) const {
        return {fieldId, std::string(code), static_cast<std::uint32_t>(code.size() * pace), now};
    }
    void prefill() {
        if (!known) return;
        if (const auto code = firstQuoted(*known)) {
            auto pending = input->prepareReplacements({}, revealCode(*code));
            if (!active() || !pending->current()) throw std::runtime_error("Password prefill became stale");
            pending->publish();
        }
    }
    std::unique_ptr<PasswordPresentationCommit> prepare(std::optional<std::string_view> name,
                                                       std::optional<std::string_view> code) override {
        if (!active() || name) throw std::runtime_error("Password-only field is no longer current");
        std::optional<InputFieldReveal> reveal;
        if (code) reveal = revealCode(*code);
        struct Commit final : PasswordPresentationCommit {
            std::unique_ptr<InputFieldPublication> value;
            explicit Commit(std::unique_ptr<InputFieldPublication> v):value(std::move(v)){}
            void publish() noexcept override { value->publish(); }
        };
        return std::make_unique<Commit>(input->prepareReplacements({},std::move(reveal)));
    }
    void targetSelected() {
        if (!session.tasks()) return;
        const auto selected = session.tasks()->selected();
        if (!session.passwordBreaker(selected)) return;
        if (!taskTarget) taskTarget.emplace(session.openPasswordScreenTarget(self.lock(), source));
        session.targetPasswordBreaker(selected, *taskTarget);
    }
    void select(const std::string &control) {
        if (!active() || messages.visible()) return;
        const bool running = session.state()->speed > 0;
        try {
            const auto action = GameEntry::handle(*content, operation, {"action", control}, false);
            if (action.empty()) return;
            const std::array<ScriptValue, 3> args{page, action, running};
            const auto [next, command] = handleView(*content, target, args);
            if (!command) {
                if (!next.empty() && next != page) throw std::runtime_error("Unexpected password view state");
                return;
            }
            if (!running) return;
            if (!command->argument.empty()) throw std::runtime_error("Unexpected password argument");
            if (command->name == "target") return targetSelected();
            if (command->name == "prefill") return prefill();
            throw std::runtime_error("Invalid password action");
        } catch (...) {
            error = "Password action failed";
        }
    }
    ViewList::Model model() {
        using namespace ViewArguments;
        using enum ScriptKind;
        ViewList::Model form{known ? 1 : 0, false, false, {}, [this](int index, std::string_view field) {
            if (!known || index != 1 || field != "value") throw std::runtime_error("Unknown password shortcut");
            return CatalogSelection{{*known, "en", false}, {}, {}};
        }};
        form.layout = ViewList::Layout::Form;
        form.extra = {site(), company};
        form.bindings.push_back({"input", {String, Integer}, Nil, [this](auto a) -> ScriptValue {
            if (!fieldId.empty() || string(a[0]).empty()) throw std::runtime_error("Expected one password input");
            fieldId = string(a[0]);
            pace = number(a[1], 1, 60000);
            return {};
        }});
        return form;
    }
    void present() {
        page = content->invokeView(target, "open", {}, {});
        if (page.empty() || page.size() > 256) throw std::runtime_error("Invalid password view state");
        view = std::make_unique<ViewList>(renderer, ViewSource(shared, *content), buttons, messages,
            target, [weak = self](const std::string &action, int) {
                if (auto owner = weak.lock()) owner->select(action);
            }, [weak = self](Button &button) {
                if (auto owner = weak.lock(); owner && owner->active())
                    owner->buttons.hover(owner->buttons.get(button.id()), owner->now);
            });
        view->compose(page, route.back(), model(), now);
        if (!view->inputRegion(fieldId)) throw std::runtime_error("Missing stationary password field");
        buttons.makeEditable(fieldId);
        input = std::make_unique<LoginInput>(*SDL_GetRenderWindow(&renderer), renderer, shared.data, shared.assets->fonts,
            buttons, messages, content->catalogs(), shared.assets->theme, shared.locale, !view->localized(),
            InputConfiguration{{{fieldId, InputFieldStyle::LoginCode}}, {}, InputReturnAction::Newline});
    }
};
PasswordScreenPage::PasswordScreenPage(SDL_Renderer &r, const CatalogLoginData &s, ButtonManager &b, MessageBox &m,
    GameSession &game, const SessionState &snapshot, std::uint32_t now, Entry entry, const SelectView &select)
    : _state(std::make_shared<State>(r, s, b, m, game, snapshot, now, entry, select)) {
    _state->self = _state;
    if (_state->bank || _state->lan || _state->lanAuthentication || _state->lanPassword || _state->siteRole || _state->plotPersonal)
        _state->source=std::make_shared<State::Source>(_state);
    ButtonManager::Replacement replacement(b, {});
    _state->present();
    replacement.commit(ButtonManager::Replacement::Interaction::Retain);
}
PasswordScreenPage::~PasswordScreenPage() { _state->started = false; }
void PasswordScreenPage::reload(const ContentSet &content, std::uint32_t now) {
    auto &s = *_state;
    if (!s.active() || s.messages.visible()) throw std::logic_error("Password form is no longer current");
    ButtonManager::Replacement replacement(s.buttons, registrations());
    PasswordScreenPage next(s.renderer, s.shared, s.buttons, s.messages, s.session, *s.session.state(),
                            now, Entry::Current, [&content](std::string_view) { return &content; });
    next.draw();
    _state.swap(next._state);
    start();
    replacement.commit();
}
void PasswordScreenPage::start() noexcept {
    _state->access = _state->session.remoteAccessEpoch();
    _state->lanConnection = _state->session.lanConnectionEpoch();
    _state->started = true;
}
std::string_view PasswordScreenPage::routeName() const { return _state->operation; }
TutorialRemotePage PasswordScreenPage::observation() const { return _state->observation; }
bool PasswordScreenPage::current() const noexcept { return _state->active(); }
std::shared_ptr<HighSecurityPresentation> PasswordScreenPage::presentation() const { return _state->source; }
bool PasswordScreenPage::event(const SDL_Event &event, std::uint32_t now) {
    auto &s = *_state;
    s.now = now;
    return s.active() && s.session.state()->speed && s.input->event(event);
}
void PasswordScreenPage::update(std::uint32_t now) {
    auto &s = *_state;
    s.now = now;
    if (!s.active()) return;
    try {
        s.view->update(now);
        s.input->updateCaptions(now);
        s.poll = true;
    } catch (...) {
        s.failed = true;
        s.error = "Password presentation failed";
    }
}
std::optional<std::string> PasswordScreenPage::takeAttempt() {
    auto &s = *_state;
    if (!s.active() || !s.poll || s.messages.visible() || !s.session.state()->speed) return {};
    s.poll = false;
    return s.buttons.get(s.fieldId)->caption;
}
std::optional<std::string> PasswordScreenPage::takeError() {
    auto &s = *_state;
    if (s.error) s.view->showError("hacker-elite:ui.action.failed.title", "hacker-elite:ui.action.failed.body", s.now);
    return std::exchange(s.error, {});
}
bool PasswordScreenPage::animating() const {
    return _state->active() && (_state->view->animating() || _state->input->animating());
}
std::vector<std::shared_ptr<Button>> PasswordScreenPage::registrations() const { return _state->view->registrations(); }
void PasswordScreenPage::draw() {
    auto &s = *_state;
    if (!s.registered() || (s.started && !s.valid() && !s.retainedOnLan())) return;
    s.view->draw();
    s.input->draw(std::time(nullptr));
}
} // namespace HackerElite
