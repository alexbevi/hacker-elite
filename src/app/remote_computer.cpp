// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/remote_computer.h"
#include "app/game_entry.h"
#include "app/view_list.h"
#include "app/view_arguments.h"
#include "game/access_codes.h"
#include <algorithm>
#include <ctime>
#include <map>
#include <utility>

namespace HackerElite {
std::string_view remoteSiteKey(RemoteComputerKind kind) {
    using enum RemoteComputerKind;
    switch (kind) {
    case Uplink: return "internal";
    case TestMachine: return "test";
    case CompanyInternal: return "company";
    case Mainframe: return "mainframe";
    case LanMainServer: return "lan-main-server";
    case Academic: return "academic";
    case SocialSecurity: return "social-security";
    case Criminal: return "criminal";
    case StockMarket: return "stock-market";
    case Bank: return "bank";
    case FileServer: return "files";
    case PlotPersonal: return "plot-personal";
    default: throw std::logic_error("Computer has no service menu");
    }
}
std::string remoteTitleArgument(RemoteComputerKind kind, const SessionState &world, std::string_view address) {
    using enum RemoteComputerKind;
    switch (kind) {
    case CompanyInternal:
    case Mainframe:
    case Bank:
    case FileServer: return world.findComputer(address)->company;
    case Academic:
    case Criminal: return world.findComputer(address)->name;
    default: return {};
    }
}
namespace {
std::optional<RemoteComputerKind> selectRemoteComputer(const ContentSet &content, bool initializedRole,
                                                       std::span<const RemoteComputerKind> available) {
    if (available.empty()) return {};
    std::vector<ScriptValue> facts{std::string(initializedRole ? "initialized" : "unassigned")};
    for (const auto kind : available) facts.emplace_back(remoteSiteName(kind));
    const auto selected = content.invokeView("hacker-elite:remote-computer-kind", "handle", facts, {});
    if (selected.empty()) return {};
    const auto found = std::ranges::find(available, selected, remoteSiteKey);
    if (found == available.end()) throw std::runtime_error("Unavailable remote computer screen");
    return *found;
}
} // namespace

std::optional<RemoteComputerKind> remoteComputerKind(const ContentSet &content, const SessionState &state,
                                                     std::string_view address) {
    if (!state.findHost(address)) return {};
    using enum RemoteComputerKind;
    std::vector<RemoteComputerKind> available;
    const auto role = state.initializedWorld ? state.initializedWorld->role(address) : std::nullopt;
    if (state.findFinancialBank(address)) available.push_back(Bank);
    if (role == InitializedComputerRole::UplinkInternal) available.push_back(Uplink);
    if (role == InitializedComputerRole::UplinkTest) available.push_back(TestMachine);
    if (role == InitializedComputerRole::StockMarket) available.push_back(StockMarket);
    if (const auto *computer = state.findComputer(address)) {
        if (computer->layout == ComputerLayout::FileServer) available.push_back(FileServer);
        if (computer->layout == ComputerLayout::PlotPersonal) available.push_back(PlotPersonal);
        if (state.criminal && state.criminal->host == address) available.push_back(Criminal);
        if (state.population && state.population->academicHost == address) available.push_back(Academic);
        if (state.socialSecurity && state.socialSecurity->host == address) available.push_back(SocialSecurity);
        if (computer->security.type == 4 && computer->highSecurity) available.push_back(Mainframe);
        if (computer->security.type == 2) available.push_back(CompanyInternal);
    } else if (!state.initializedWorld) {
        if (state.isInternalServices(address)) available.push_back(Uplink);
        if (address == "128.185.0.4") available.push_back(TestMachine);
    }
    return selectRemoteComputer(content, role.has_value(), available);
}

std::optional<RemoteComputerKind> connectedRemoteComputerKind(const ContentSet &content, const GameSession &session,
                                                              const SessionState &state) {
    if (state.connected && session.lanMainServerPage() && state.route == session.state()->route) {
        const std::array available{RemoteComputerKind::LanMainServer};
        return selectRemoteComputer(content, false, available);
    }
    return remoteComputerKind(content, state, state.route.empty() ? "" : state.route.back());
}
namespace {
RemoteComputerKind requireSite(const ContentSet &content, const GameSession &session, const SessionState &snapshot) {
    const auto site = connectedRemoteComputerKind(content, session, snapshot);
    if (!snapshot.connected || snapshot.route.size() < 2 || !site || *site == RemoteComputerKind::LanMainServer)
        throw std::logic_error("Remote page requires its prepared connection and screen");
    return *site;
}
} // namespace

RemoteComputerPage::Screen::Screen(Entry role, RemoteComputerKind site, std::string route)
    : entry(role), kind(site), operation(std::move(route)) {}

RemoteComputerPage::Screen RemoteComputerPage::Screen::connect(const ContentSet &content, const GameSession &session,
                                                              const SessionState &snapshot,
                                                              std::string_view requested) {
    const auto site = requireSite(content, session, snapshot);
    const auto prefix = remoteSiteName(site) + ".";
    const auto form = requested.starts_with(prefix) ? requested.substr(prefix.size()) : std::string_view{};
    if (form != "welcome" && form != "userid")
        throw std::runtime_error("Unsupported connection landing for " + remoteSiteName(site));
    const auto entry = form == "welcome" ? Entry::Welcome : Entry::UserId;
    if (entry == Entry::UserId && session.highSecurityRequirements(snapshot))
        throw std::runtime_error("Cannot skip a required security challenge");
    return {entry, site, std::string(requested)};
}

RemoteComputerPage::Screen RemoteComputerPage::Screen::login(const ContentSet &content, const GameSession &session,
                                                            const SessionState &snapshot) {
    const auto site = requireSite(content, session, snapshot);
    return {Entry::UserId, site, remoteSiteName(site) + ".userid"};
}

struct RemoteComputerPage::State : PasswordTargetPresentation {
    struct Source final : HighSecurityPresentation {
        std::weak_ptr<State> owner;
        std::uint64_t epoch = 0;
        explicit Source(std::weak_ptr<State> value):owner(std::move(value)) {
            if (const auto s = owner.lock()) epoch = s->session->remoteAccessEpoch();
        }
        bool active() const noexcept override { const auto s=owner.lock();return s && s->live(); }
        bool belongsTo(const GameSession &game) const noexcept override {
            const auto s = owner.lock();
            return s && s->session == &game && epoch == game.remoteAccessEpoch();
        }
        std::optional<SecurityChallengeKind> challenge() const noexcept override {
            const auto s = owner.lock();
            if (!s || !s->input) return {};
            if (s->screen.kind == RemoteComputerKind::Criminal || s->screen.kind == RemoteComputerKind::Mainframe)
                return SecurityChallengeKind::Password;
            return {};
        }
    };
    const CatalogLoginData *shared;
    GameSession *session;
    SDL_Renderer *renderer;
    ButtonManager *buttons;
    PublicServerControls controls;
    std::weak_ptr<State> self;
    std::shared_ptr<HighSecurityPresentation> source;
    std::vector<std::string> route;
    std::uint64_t revision;
    std::uint32_t now;
    bool started = false, failed = false;
    Screen screen;
    std::optional<GameEntry::Form> form;
    std::unique_ptr<ViewList> view;
    std::string company;
    struct LoginFields {
        std::string name, code, submit;
        int pace = 0;
    } fields;
    bool handlesReturn = false;
    struct Shortcut {
        std::size_t index;
        std::string fallback;
        int pace;
    };
    std::vector<std::string> codes;
    std::map<std::string, Shortcut> shortcuts;
    std::unique_ptr<LoginInput> input;
    std::unique_ptr<FieldCaptions> prefill;
    std::optional<AgentRegistration> credentials;
    std::optional<std::string> error;
    std::optional<std::string> userIdRequest;
    std::optional<PasswordTarget> passwordTarget;
    State(SDL_Renderer &r, const CatalogLoginData &s, ButtonManager &b, MessageBox &m, GameSession &game,
          const SessionState &snapshot, std::uint32_t time, Screen selected,
          const ContentSet *views)
        : shared(&s), session(&game), renderer(&r), buttons(&b),
          controls(s.data, *s.content, s.assets->fonts, s.locale, s.localized, {&b, &m}),
          route(snapshot.route), revision(game.revision()), now(time),
          screen(std::move(selected)) {
        const auto &content = views ? *views : *s.content;
        if (views && !game.usesGameplay(content))
            throw std::logic_error("Remote view does not match the current session");

        if (screen.entry == Entry::UserId) {
            form.emplace(content, screen.operation, "codes", "UserID");
            for (const auto &code : snapshot.codes)
                if (!code.lanNode && code.address == route.back()) codes.push_back(code.value);
        } else {
            form.emplace(content, screen.operation, "", "A welcome");
        }
        company = remoteTitleArgument(screen.kind, snapshot, route.back());
    }
    const auto &registrations() const {
        return view->registrations();
    }
    bool registered() const {
        return std::ranges::all_of(registrations(), [&](const auto &b) { return buttons->contains(b); });
    }
    bool current() const {
        const auto *state = session->state();
        return state && state->bootComplete && revision == session->revision() && state->connected &&
               state->route == route;
    }
    bool live() const {
        return started && !failed && registered() && current();
    }
    bool active() const noexcept override { return input && live(); }
    std::unique_ptr<PasswordPresentationCommit> prepare(std::optional<std::string_view> name,
                                                        std::optional<std::string_view> code) override {
        if (!active()) throw std::runtime_error("Password target form is no longer current");
        std::vector<InputFieldReplacement> values;
        if (name) values.push_back({fields.name, std::string(*name)});
        std::optional<InputFieldReveal> reveal;
        if (code)
            reveal =
                InputFieldReveal{fields.code, std::string(*code), static_cast<std::uint32_t>(code->size() * fields.pace), now};
        struct Commit final : PasswordPresentationCommit {
            std::unique_ptr<InputFieldPublication> fields;
            explicit Commit(std::unique_ptr<InputFieldPublication> value) : fields(std::move(value)) {}
            void publish() noexcept override { fields->publish(); }
        };
        return std::make_unique<Commit>(input->prepareReplacements(values, std::move(reveal)));
    }
    void targetSelected() {
        if (!active() || controls.messages().visible() || credentials || !session->tasks()) return;
        const auto task = session->tasks()->selected();
        if (!session->passwordBreaker(task)) return;
        try {
            if (!passwordTarget) passwordTarget.emplace(session->openUserIdPasswordTarget(self.lock()));
            session->targetPasswordBreaker(task, *passwordTarget, buttons->get(fields.name)->caption);
        } catch (...) {
            error = "Password targeting failed";
        }
    }
    bool dispatch(const Engine::Input &event, bool repeated = false) {
        if (!live() || controls.messages().visible() || userIdRequest) return false;
        try {
            const bool running = session->state()->speed > 0;
            const auto [next, command] = screen.entry == Entry::Welcome
                ? form->dispatch(event, running, repeated, remoteSiteName(screen.kind))
                : form->dispatch(event, running, repeated);
            if (!command) return !next.empty();
            if (input)
                loginAction(*command);
            else if (command->name == "continue" && screen.entry == Entry::Welcome)
                userIdRequest = command->argument;
            else
                throw std::runtime_error("Invalid remote view action");
        } catch (const std::exception &failure) {
            error = failure.what();
        }
        return true;
    }
    bool returnKey(bool keypad, bool repeated) {
        if (!live() || controls.messages().visible() || credentials) return true;
        try {
            const auto action = keypad ? "keypad-enter" : "return";
            const std::array<ScriptValue, 4> args{form->page, std::string(action), session->state()->speed > 0, repeated};
            const auto result = form->submit(args);
            if (result.command) loginAction(*result.command);
        } catch (const std::exception &failure) {
            error = failure.what();
        }
        return true;
    }
    void showView() {
        view = std::make_unique<ViewList>(*renderer, ViewSource(*shared, form->content), *buttons, controls.messages(),
            form->target, [weak = self](const std::string &action, int) {
                if (const auto s = weak.lock()) s->dispatch({"action", action});
            }, [weak = self](Button &button) {
                if (const auto s = weak.lock(); s && s->live() && !s->controls.messages().visible())
                    s->buttons->hover(s->buttons->get(button.id()), s->now);
            });
        auto model = viewModel();
        model.layout = ViewList::Layout::Form;
        view->compose(form->page, route.back(), model, now);
        if (screen.entry == Entry::UserId) bindInput();
    }
    ViewList::Model viewModel() {
        if (screen.entry == Entry::Welcome)
            return {0, false, false, {}, {}, {}, {remoteSiteName(screen.kind), company}};
        return loginModel(false);
    }
    ViewList::Model loginModel(bool denied) {
        using namespace ViewArguments;
        ViewList::Model model{int(codes.size()), false, false, {}, [this](int index, std::string_view field) {
            if (field != "value") throw std::runtime_error("Unknown shortcut field");
            return CatalogSelection{{codes.at(index - 1), "en", false}, {}, {}};
        }};
        model.layout = ViewList::Layout::Form;
        model.extra = {remoteSiteName(screen.kind), company, denied};
        if (!denied) {
            using enum ScriptKind;
            model.bindings.push_back({"inputs", {String, String, String, Integer}, Nil, [this](auto a) -> ScriptValue {
                LoginFields next{string(a[0]), string(a[1]), string(a[2]), number(a[3], 1, 60000)};
                if (!fields.name.empty() || next.name.empty() || next.code.empty() || next.submit.empty() ||
                    next.name == next.code || next.name == next.submit || next.code == next.submit)
                    throw std::runtime_error("Expected three distinct form controls");
                fields = std::move(next);
                return {};
            }});
            model.bindings.push_back({"return_action", {}, Nil, [this](auto) -> ScriptValue {
                if (std::exchange(handlesReturn, true))
                    throw std::runtime_error("Duplicate UserID Return action binding");
                return {};
            }});
            model.bindings.push_back({"shortcut", {String, Integer, String, Integer}, Nil, [this](auto a) -> ScriptValue {
                const auto &key = string(a[0]);
                const auto index = number(a[1], 1, int(codes.size()));
                const auto &fallback = string(a[2]);
                const int pace = number(a[3], 0, 60000);
                if (key.empty() || key.size() > 128 || fallback.size() > 127 || shortcuts.size() >= 256 ||
                    !shortcuts.emplace(key, Shortcut{std::size_t(index - 1), fallback, pace}).second)
                    throw std::runtime_error("Invalid or duplicate shortcut");
                return {};
            }});
        }
        return model;
    }
    void bindInput() {
        if (!view->inputRegion(fields.name) || !view->inputRegion(fields.code) ||
            std::ranges::find(view->registrations(), buttons->get(fields.submit)) == view->registrations().end())
            throw std::runtime_error("Missing UserID controls");
        buttons->makeEditable(fields.name);
        buttons->makeEditable(fields.code);
        input = std::make_unique<LoginInput>(
            *SDL_GetRenderWindow(renderer), *renderer, shared->data, shared->assets->fonts, *buttons,
            controls.messages(), form->content.catalogs(), shared->assets->theme, shared->locale, !view->localized(),
            InputConfiguration{{{fields.name, InputFieldStyle::LoginName}, {fields.code, InputFieldStyle::LoginCode}},
                               fields.submit});
    }
    void loginAction(const ViewCommand &command) {
        if (credentials) return;
        if (command.name == "target" && command.argument.empty()) return targetSelected();
        if (command.name == "prefill") {
            const auto &shortcut = shortcuts.at(command.argument);
            const auto parsed = parseAccessCode(codes[shortcut.index]);
            if (!parsed) return;
            auto name = parsed->hasName ? std::string(parsed->key) : shortcut.fallback;
            prefill = input->animateFields(std::move(name), std::string(parsed->code), shortcut.pace, now);
            return;
        }
        if (command.name != "submit" || !command.argument.empty())
            throw std::runtime_error("Invalid UserID command");

        const auto bounded = [&](const std::string &id, std::size_t limit) {
            const auto &value = buttons->get(id)->caption;
            const TextBuffer buffer(shared->data, value);
            const auto end = std::upper_bound(buffer.byteOffsets().begin(), buffer.byteOffsets().end(), limit);
            return value.substr(0, *std::prev(end));
        };
        AgentRegistration value{bounded(fields.name, 127), bounded(fields.code, 63)};
        if (input->replace(fields.name, value.name) && input->replace(fields.code, value.password))
            credentials = std::move(value);
    }
};
RemoteComputerPage::RemoteComputerPage(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons,
                                       MessageBox &messages, GameSession &session, const SessionState &snapshot,
                                       std::uint32_t now, Screen screen,
                                       const ContentSet *views)
    : _state(std::make_shared<State>(renderer, shared, buttons, messages, session, snapshot, now, std::move(screen), views)) {
    _state->self = _state;
    _state->source=std::make_shared<State::Source>(_state);
    ButtonManager::Replacement replacement(buttons, std::span<const std::shared_ptr<Button>>{});
    _state->showView();
    replacement.commit(ButtonManager::Replacement::Interaction::Retain);
}
RemoteComputerPage::~RemoteComputerPage() {
    _state->passwordTarget.reset();
    _state->started = false;
}
void RemoteComputerPage::start() noexcept { _state->started = true; }
bool RemoteComputerPage::isUserId() const { return _state->screen.entry == Entry::UserId; }
bool RemoteComputerPage::isWelcome() const { return _state->screen.entry == Entry::Welcome; }
TutorialRemotePage RemoteComputerPage::observation() const { return _state->form->observation; }
std::string_view RemoteComputerPage::routeName() const { return _state->screen.operation; }
void RemoteComputerPage::reload(const ContentSet &content, std::uint32_t now) {
    auto &s = *_state;
    if (!s.live() || s.controls.messages().visible() ||
        connectedRemoteComputerKind(*s.shared->content, *s.session, *s.session->state()) != s.screen.kind)
        throw std::logic_error("Remote view is no longer current");
    ButtonManager::Replacement replacement(*s.buttons, registrations());
    RemoteComputerPage next(*s.renderer, *s.shared, *s.buttons, s.controls.messages(), *s.session,
                            *s.session->state(), now, s.screen, &content);
    next.draw();
    _state.swap(next._state);
    start();
    replacement.commit();
}
bool RemoteComputerPage::event(const SDL_Event &event, std::uint32_t now) {
    auto &s = *_state;
    s.now = now;
    if (s.input) {
        if (!s.live()) return false;
        if (!s.handlesReturn) return s.input->event(event);
        return s.input->event(event, [&s](const SDL_KeyboardEvent &key) -> std::optional<bool> {
            if (key.key != SDLK_RETURN && key.key != SDLK_KP_ENTER) return {};
            return s.returnKey(key.key == SDLK_KP_ENTER, key.repeat);
        });
    }
    if (event.type == SDL_EVENT_KEY_DOWN &&
        event.key.windowID == SDL_GetWindowID(SDL_GetRenderWindow(s.renderer)))
        return s.dispatch({"key", SDL_GetKeyName(event.key.key)}, event.key.repeat);
    return s.buttons->event(*s.renderer, event);
}
void RemoteComputerPage::update(std::uint32_t now) {
    auto &s = *_state;
    s.now = now;
    if (!s.live()) return;
    try {
        s.view->update(now);
        if (s.input) s.input->updateCaptions(now);
    } catch (...) {
        s.failed = true;
        s.error = "Remote presentation failed";
    }
}
bool RemoteComputerPage::animating() const {
    const auto &s = *_state;
    return s.live() && (s.view->animating() || (s.input && s.input->animating()));
}
void RemoteComputerPage::invalidCredentials(std::uint32_t now) {
    auto &s = *_state;
    if (!s.active()) throw std::logic_error("Invalid credentials require the live UserID form");
    s.view->compose(s.form->page, s.route.back(), s.loginModel(true), now);
}
std::optional<AgentRegistration> RemoteComputerPage::takeCredentials() {
    auto value = std::exchange(_state->credentials, {});
    return _state->live() ? std::move(value) : std::nullopt;
}
std::optional<std::string> RemoteComputerPage::takeUserIdRequest() {
    auto request = std::exchange(_state->userIdRequest, {});
    return _state->live() ? std::move(request) : std::nullopt;
}
std::shared_ptr<HighSecurityPresentation> RemoteComputerPage::presentation() const { return _state->source; }
std::optional<std::string> RemoteComputerPage::takeError() {
    if (_state->error)
        _state->controls.showError(_state->shared->content->catalogs().lookup(_state->shared->locale,
                                                                         "hacker-elite:ui.action.failed.title"),
                              _state->shared->content->catalogs().lookup(_state->shared->locale,
                                                                         "hacker-elite:ui.action.failed.body"),
                              _state->now);
    return std::exchange(_state->error, {});
}
std::vector<std::shared_ptr<Button>> RemoteComputerPage::registrations() const {
    return _state->registrations();
}
void RemoteComputerPage::draw() {
    auto &s = *_state;
    if (!s.registered() || (s.started && !s.current())) return;
    s.view->draw();
    if (s.input) s.input->draw(std::time(nullptr));
}
} // namespace HackerElite
