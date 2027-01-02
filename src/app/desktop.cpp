// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/phone_presentation.h"
#include "app/timed_form_session.h"
#include "app/view_tooltip.h"
#include "app/desktop.h"
#include "app/password_breaker_window.h"
#include "app/task_input_preparation.h"
#include "app/canvas_task_window.h"
#include "app/decypher_panel.h"
#include "app/ip_lookup_input.h"
#include "app/task_panel.h"
#include "app/progress_tool_panel.h"
#include "app/view_arguments.h"
#include "app/view_audio.h"
#include "content/view_action.h"
#include "app/remote_page_input.h"
#include "debug/log.h"
#include "engine/state_key.h"
#include "game/trace_tracker.h"
#include "game/plot.h"
#include "game/game_date.h"
#include "game/world_limits.h"
#include <algorithm>
#include <charconv>
#include <cmath>
#include <set>
#include <sstream>
#include <utility>
#include <type_traits>

namespace HackerElite {
namespace {
constexpr std::string_view bankCustomerMenu = "bank.customer-menu";
constexpr std::string_view securityBypassService = "security-bypass";

class DialSiteError : public std::runtime_error {
public:
    using std::runtime_error::runtime_error;
};

constexpr std::string_view reloadPolicy = "hacker-elite:desktop-reload";
constexpr auto taskPresenterTarget = "hacker-elite:task-window-presenter";
constexpr auto taskPresenterBinding = "hacker-elite:task-window-presenter-binding";
constexpr auto taskPresenterCompatibility = "hacker-elite:task-window-presenter-compatibility";
constexpr auto taskRoleTarget = "hacker-elite:task-window-role";

std::string selectGatewayPolicy(const ContentSet &content, std::string_view selector,
                                std::span<const ScriptValue> facts, const char *unavailable) {
    const auto policy = content.activateView(selector);
    auto target = std::get<std::string>(policy->invoke("select", facts));
    if (!content.canReferenceView(selector, target))
        throw std::runtime_error(unavailable);
    return target;
}

std::string selectDesktopForm(const ContentSet &content, std::string_view policy, std::string_view kind,
                              std::string_view context) {
    const std::array<ScriptValue, 2> args{std::string(kind), std::string(context)};
    auto operation = content.invokeView(policy, "handle", args, {});
    if (operation.empty() || operation.size() > 257)
        throw std::runtime_error("Invalid desktop view operation");
    return operation;
}

std::string selectDesktopMapForm(const ContentSet &content, std::string_view kind, const SessionState &state) {
    return selectDesktopForm(content, "hacker-elite:desktop-map-form", kind,
                             state.connected ? "connected" : "disconnected");
}

struct TaskWindowRouteFacts {
    std::string_view capability, phase, role;
    bool visible;
    bool following = false;
    bool running = false;
    bool front = false;
};

struct TaskWindowPresentation {
    TaskHandle handle;
    TaskWindowKind kind;
    std::uint32_t now;
    std::string target;
    bool reopening;
};

struct TaskWindowPresenter {
    std::string_view name;
    bool (*accepts)(const GameSession &, const TaskRecord &);
    void (*present)(Desktop &, TaskWindowPresentation);
};

template<TaskWindowKind Kind>
bool acceptsWindowKind(const GameSession &, const TaskRecord &task) {
    return task.window == Kind;
}

template<auto Present, TaskWindowKind Kind>
constexpr TaskWindowPresenter taskPresenter(std::string_view name) {
    return {name, acceptsWindowKind<Kind>, [](Desktop &desktop, TaskWindowPresentation request) {
        (desktop.*Present)(request.handle, request.now, std::move(request.target));
    }};
}

std::string selectTaskWindowRole(const ContentSet &content, std::string_view nativeKind) {
    if (nativeKind.empty()) return {};
    const auto policy = content.activateView(taskRoleTarget);
    const std::array<ScriptValue, 1> args{std::string(nativeKind)};
    auto role = std::get<std::string>(policy->invoke("resolve", args));
    if (!role.empty() && !validStateKey(role)) throw std::runtime_error("Invalid task window role");
    return role;
}

void validateTaskPresenterPolicies(const ContentSet &content) {
    const auto check = [&](std::string_view target, const char *entry, std::vector<ScriptHostFunction> hosts = {}) {
        try {
            const std::array<std::string, 1> exports{entry};
            content.activateView(target, std::move(hosts))->requireExports(exports);
        } catch (const std::exception &error) {
            throw std::runtime_error(std::string(target) + ": " + error.what());
        }
    };
    std::optional<ViewCommand> binding;
    check(taskPresenterTarget, "select");
    check(taskPresenterBinding, "resolve", {Engine::commandBinding(binding)});
    check(taskPresenterCompatibility, "normalize");
    check(taskRoleTarget, "resolve");
}

ViewAction taskWindowRoute(const ContentSet &content, TaskWindowRouteFacts facts) {
    const auto route = GameEntry::lookup(content, "desktop.task-window");
    if (!route.collection.empty() || !route.snapshot.empty() || !route.parent.empty())
        throw std::runtime_error("Task window routing cannot request a data source or parent");
    std::string_view router = route.target;
    if (router.empty()) router = "hacker-elite:task-window-routing";

    std::vector<ScriptHostFunction> bindings;
    if (!facts.visible && (facts.phase == "launch" || facts.phase == "reopen" || facts.phase == "attach")) {
        bindings.push_back({"registered_view", {}, ScriptKind::String, [&content, role = facts.role](auto) -> ScriptValue {
            auto registry = content.activateView("hacker-elite:task-window-registration");
            const std::array<ScriptValue, 1> args{std::string(role)};
            return registry->invoke("resolve", args);
        }});
    }
    if (facts.phase == "attach") {
        bindings.push_back({"attaching", {}, ScriptKind::Boolean, [](auto) -> ScriptValue { return true; }});
        facts.phase = "reopen";
    }
    if (facts.phase == "foreground") {
        bindings.push_back({"window_in_front", {}, ScriptKind::Boolean,
                            [front = facts.front](auto) -> ScriptValue { return front; }});
    }
    const std::array<ScriptValue, 6> args{std::string(facts.capability), std::string(facts.phase), facts.visible,
                                        facts.following, facts.running, std::string(facts.role)};
    auto choice = handleView(content, router, args, std::move(bindings));
    if (choice.state != facts.capability)
        throw std::runtime_error("Unexpected task window route state");
    return choice;
}

TaskWindowCommand taskWindowCommand(const ViewCommand &command, bool closing) {
    using enum TaskWindowCommand;
    const auto &[name, argument] = command;
    if (argument.empty()) {
        if (closing && name == "close") return Close;
        if (!closing) {
            if (name == "select") return Select;
            if (name == "raise") return Raise;
            if (name == "select-and-raise") return SelectAndRaise;
        }
    }
    throw std::runtime_error("Incompatible task window action");
}

std::optional<TaskWindowCommand> taskWindowCommand(const ContentSet &content, std::string_view capability,
                                                   std::string_view role, TaskWindowAction action) {
    const bool closing = action == TaskWindowAction::Close;
    const auto choice = taskWindowRoute(content, {capability, closing ? "close" : "focus", role, true});
    if (!choice.command) return std::nullopt;
    return taskWindowCommand(*choice.command, closing);
}

constexpr auto owner = "Desktop navigation";
constexpr std::uint32_t worldUpdateOperation = 1u << 1;
void check(bool ok) {
    if (!ok)
        throw std::runtime_error(SDL_GetError());
}

template<class Action>
struct DesktopOperation {
    std::string_view name;
    Action action;
    bool needsInputPreparation = true;
};

template<class Action, std::size_t Count>
std::vector<Action> desktopSelection(std::string names, const DesktopOperation<Action> (&operations)[Count]) {
    std::istringstream order(std::move(names));
    std::vector<Action> candidate;
    candidate.reserve(Count);
    for (std::string name; order >> name;) {
        const auto operation = std::ranges::find(operations, name, &DesktopOperation<Action>::name);
        if (operation == std::end(operations) || std::ranges::find(candidate, operation->action) != candidate.end())
            throw std::runtime_error("Unknown or repeated Desktop operation");
        candidate.push_back(operation->action);
    }
    return candidate;
}

template<class Action, std::size_t Count>
std::vector<Action> checkedDesktopOrder(std::vector<Action> order, const DesktopOperation<Action> (&)[Count]) {
    if (order.size() != Count)
        throw std::runtime_error("Desktop order omitted operations");
    return order;
}

template<class Action, std::size_t Count, class ReportRecovery>
std::vector<Action> desktopOrderWithRecovery(const ContentSet &content, std::string_view target,
                                        const DesktopOperation<Action> (&operations)[Count],
                                        bool recover, ReportRecovery reportRecovery) {
    try {
        const auto view = content.activateView(target);
        return checkedDesktopOrder(desktopSelection(std::get<std::string>(view->invoke("order", {})), operations),
                                   operations);
    } catch (const std::exception &error) {
        if (!recover) throw std::runtime_error(std::string(target) + ": " + error.what());
        reportRecovery();
        std::vector<Action> order;
        order.reserve(Count);
        for (const auto &operation : operations)
            order.push_back(operation.action);
        return order;
    }
}

template<class Action, std::size_t Count, class ReportRecovery>
std::vector<Action> desktopInputOrder(const ContentSet &content, std::string_view target, std::string_view phase,
                                     const DesktopOperation<Action> (&operations)[Count],
                                     bool recover, ReportRecovery reportRecovery) {
    constexpr auto policyTarget = "hacker-elite:desktop-input-order-policy";
    try {
        const auto view = content.activateView(target);
        auto order = desktopSelection(std::get<std::string>(view->invoke("order", {})), operations);
        if (order.size() == Count) return order;

        const auto policy = content.activateView(policyTarget);
        std::vector<ScriptValue> args{std::string(phase)};
        args.reserve(order.size() + 1);
        for (const auto action : order) {
            const auto selected = std::ranges::find(operations, action, &DesktopOperation<Action>::action);
            args.emplace_back(std::string(selected->name));
        }
        auto completed = std::get<std::string>(policy->invoke("complete", args));
        return checkedDesktopOrder(desktopSelection(std::move(completed), operations), operations);
    } catch (const std::exception &error) {
        if (!recover) throw std::runtime_error(std::string(target) + ": " + error.what());
        reportRecovery();
    }
    try {
        const auto policy = content.activateView(policyTarget);
        const std::array<ScriptValue, 1> args{std::string(phase)};
        auto order = std::get<std::string>(policy->invoke("order", args));
        return checkedDesktopOrder(desktopSelection(std::move(order), operations), operations);
    } catch (const std::exception &error) {
        throw std::runtime_error(std::string(policyTarget) + " (" + std::string(phase) + "): " + error.what());
    }
}
} // namespace
struct Desktop::HostedForm final : PanePresentation {
    struct Registration {
        PublicServiceKind kind;
        bool confirmed;

        std::string_view entry() const {
            return kind == PublicServiceKind::Bank ? "bank.registration" : "stock-market.registration";
        }
        std::string_view confirmation() const {
            return kind == PublicServiceKind::Bank ? "bank.registration-confirmation" : "stock-market.registration-confirmation";
        }
    };

    Desktop &desktop;
    std::optional<Registration> registration;
    std::optional<BankMenuAccess> bank;
    std::vector<std::string> route;
    std::uint64_t revision = 0, access = 0;
    bool started = false;
    std::optional<ViewForm::Event> pending;
    std::optional<BankNavigation> bankRequest;
    std::optional<std::string> error;
    std::shared_ptr<const ContentSet> retained;
    ViewForm form;
    std::optional<ViewForm::Model> returnTo;
    bool failed = false;

    HostedForm(Desktop &owner, const ContentSet &content, ViewForm::Model model,
               std::optional<Registration> scope = {}, std::optional<BankMenuAccess> menu = {},
               std::shared_ptr<const ContentSet> source = {})
        : desktop(owner), registration(scope), bank(menu),
          route(scope ? owner._session->state()->route : std::vector<std::string>{}),
          revision(scope ? owner._session->revision() : 0),
          retained(std::move(source)),
          form(*owner._renderer, *owner._shared, content, owner._buttons, owner._messages,
               std::move(model), [this](ViewForm::Event event) {
                   if (bank) activateBank(event);
                   else if (!registration || interactive()) pending = std::move(event);
               }) {}

    void start() noexcept {
        access = desktop._session->remoteAccessEpoch();
        started = true;
    }
    bool scoped() const { return registration || bank; }
    bool authorized() const {
        if (bank) return started && (!bank->customer || desktop.bankAvailable());
        if (!registration) return true;
        const auto &session = *desktop._session;
        const auto *state = session.state();
        return started && state && state->connected && state->route == route &&
            session.revision() == revision && session.remoteAccessEpoch() == access;
    }
    bool registered() const {
        return std::ranges::all_of(form.registrations(), [this](const auto &button) {
            return desktop._buttons.contains(button);
        });
    }
    bool current() const { return authorized() && (!scoped() || registered()); }
    bool interactive() const { return current() && !failed && !desktop._messages.visible() && !pending && !bankRequest; }
    bool activateBank(const ViewForm::Event &event) {
        if (!interactive()) return false;
        try {
            const auto result = form.handle(event, {bank->customer, bank->manageAccount, bank->readAccount, bank->readStatement});
            if (result.command) bankRequest = Desktop::bankMenuAction(*bank, form.content(), *result.command);
            return result.handled;
        } catch (const std::exception &why) {
            error = why.what();
            return true;
        }
    }
    bool bankKey(const SDL_Event &event) {
        return event.type == SDL_EVENT_KEY_DOWN &&
            event.key.windowID == SDL_GetWindowID(SDL_GetRenderWindow(desktop._renderer)) &&
            activateBank({{"key", SDL_GetKeyName(event.key.key)}, event.key.repeat});
    }
    std::optional<BankNavigation> takeBankRequest() {
        auto request = std::exchange(bankRequest, {});
        return current() && !failed ? std::move(request) : std::nullopt;
    }
    void showMessage(const CatalogSelection &title, const CatalogSelection &body, std::uint32_t now) {
        form.showError(title, body, now);
    }
    void event(const SDL_Event &event) {
        if (interactive()) form.event(event);
        else desktop._buttons.event(*desktop._renderer, event);
    }
    void update(std::uint32_t now) {
        if (!scoped() || failed || !authorized()) return;
        if (!registered()) {
            if (bank) {
                failed = true;
                bankRequest.reset();
                error = "Bank registrations changed";
            }
            return;
        }
        try { form.update(now); }
        catch (const std::exception &why) { error = why.what(); }
    }
    std::string_view routeName() const {
        if (bank && !desktop.bankAvailable()) return {};
        return registration ? registration->entry() : form.operation();
    }
    void reload(const ContentSet &content, std::uint32_t now) {
        if (scoped() && !interactive()) throw std::logic_error("Form is unavailable");
        form.reload(content, now);
    }
    std::optional<ViewForm::Event> takeRequest() {
        auto event = std::exchange(pending, {});
        return current() ? std::move(event) : std::nullopt;
    }
    std::vector<std::shared_ptr<Button>> registrations() const override {
        auto controls = form.registrations();
        std::erase_if(controls, [this](const auto &button) { return !desktop._buttons.contains(button); });
        return controls;
    }
    bool animating() const override { return !failed && current() && form.animating(); }
    void draw() override { if (current() && !(bank && failed)) form.draw(); }
};
struct Desktop::Disconnection {
    SessionState candidate;
    std::vector<std::string> before;
    HudHeader::LocationPresentation location;
    std::optional<SessionConnectionChange> change;
    ViewForm::Model notice;
    std::shared_ptr<const ContentSet> views;
};
struct Desktop::Connection {
    SessionState candidate;
    std::vector<std::string> before;
    HudHeader::LocationPresentation location;
    std::string mapCaption;
    bool connectedBefore = false;
    SessionConnectionChange change;
    DialSite site{Destination::Unavailable, {}};
};
struct Desktop::PaneNavigation {
    std::shared_ptr<const ContentSet> retained;
    GameEntry::Form form;
    std::optional<PlaySound> closeSound;

    explicit PaneNavigation(const ContentSet &content, std::shared_ptr<const ContentSet> owner = {})
        : retained(std::move(owner)), form(content, "desktop.panes", "", "Desktop panes") {
        const std::array<ScriptValue, 1> args{form.page};
        if (content.invokeView(form.target, "compose", args, {ViewAudio::cue("close_sound", closeSound)}) != "form")
            throw std::runtime_error("Invalid desktop pane route");
    }
};

const Desktop::Entry Desktop::Entry::Booted{};
const Desktop::Entry Desktop::Entry::Restored{.restored = true};
const Desktop::Entry Desktop::Entry::GatewayExchanged{.restored = true, .gatewayExchanged = true};

Desktop::Entry Desktop::restoredEntry(const SessionOpening &opening) {
    return {.restored = true, .gatewayExchanged = opening.gatewayExchanged(),
            .gatewayRecovered = opening.gatewayRecovered()};
}
Desktop::Desktop(SDL_Renderer &renderer, const CatalogLoginData &shared, GameSession &session,
                 const SessionState &initial, std::uint32_t now, Entry entry, TaskClock taskClock,
                 WorldUpdateExecution worldExecution)
    : _renderer(&renderer), _shared(&shared), _session(&session), _worldUpdates(session, worldExecution), _now(now),
      _taskClock(std::move(taskClock)),
      _messages(shared.data, _buttons, shared.assets->fonts, *shared.content, shared.locale, 1024, 768,
                shared.localized),
      _quicksaves(renderer, shared, _buttons, _messages, QuicksaveBar::Placement::Desktop),
      _paneRoute(std::make_unique<PaneNavigation>(*shared.content)),
      _tooltips(renderer, shared.assets->fonts, shared.assets->theme),
      _messageView(renderer, shared.assets->fonts, shared.assets->theme) {
    if (!initial.bootComplete || !shared.resources)
        throw std::runtime_error("Desktop requires a completed candidate and selected resources");
    const auto &content = *shared.content;
    const auto &fonts = shared.assets->fonts;
    _buttons.enableTooltips(shared.data, fonts, shared.locale, selectTooltipLayout(content, "desktop", 1024, 768),
                            !shared.localized && shared.locale == "en");
    const auto mapOperation = selectDesktopMapForm(content, "compact", initial);
    _map = std::make_unique<CompactMap>(renderer, ViewSource(shared, content), _buttons, _messages, session,
                                        initial, 1024, mapOperation);
    _toolbar = std::make_unique<HudToolbar>(renderer, shared, _buttons, _messages, 768, now);
    _toolbar->configureUpgrades(initial.gateway.upgrades, now);
    const auto setSpeed = [this](unsigned speed) {
        if (!live())
            throw std::runtime_error("Cannot change speed for an inactive desktop");
        prepareSessionCommand(*_session, SetSessionSpeed{speed}).commit(*_session);
    };
    _header = std::make_unique<HudHeader>(renderer, shared, _buttons, _messages, setSpeed, sessionHudHeader(initial));
    _cpu = std::make_unique<HudCpu>(renderer, ViewSource(shared, content), _buttons);
    _notifications = std::make_unique<HudNotifications>(renderer, content, shared.locale, _buttons, _messages,
                                                        sessionHudNotifications(initial), *shared.resources, 1024, 768,
                                                        now);
    prepareOverlayStacking(content);
    _candidate = &initial;
    try {
        dispatch(entry, now);
        _candidate = nullptr;
    } catch (...) {
        _candidate = nullptr;
        throw;
    }
    if (!_remotePage)
        throw std::runtime_error("Desktop start did not prepare a remote page");
    _errorNoticePolicy = selectErrorNoticePolicy(content, true);
    _framePolicies = selectFramePolicies(content);
    _tutorialHalo = selectTutorialHalo(content);
    try {
        prepareDrawLayers(content);
    } catch (const std::exception &) {
        recoverDrawLayers();
    }
    _inputRouting = selectInputRouting(content, true);
    _requests = selectRequestOrders(content, true);
    prepareTutorialViews(content);
    _taskViewServices = selectTaskViewServices(content, true);
    prepareCpuPanelService(content);
    _taskAttachment = selectTaskViewAttachment(content, true);
    _attachTaskViews = admitTaskViewAttachment("entry");
}
Desktop::~Desktop() {
    _taskWindows.clear();
    _software.reset();
    _toolbar.reset();
    _dialler.reset();
    _layout.reset();
    _localPane.reset();
    _remotePage.reset();
    _lanNavigation.reset();
}
bool Desktop::live() const {
    return _started && _session->revision() == _revision && _session->state() && _session->state()->bootComplete;
}
void Desktop::prepareRestoredHud(unsigned speed) { _header->restore(_now, speed); }
void Desktop::start(std::uint32_t now) noexcept {
    if (_started)
        return;
    _revision = _session->revision();
    _started = true;
    _map->start();
    if (auto *links = linksPage())
        links->start();
    _notifications->start();
    _toolbar->rebaseClock(now);
    _notifications->rebaseClock(now);
    if (auto target = std::exchange(_recoveryConnection, {})) {
        try {
            const auto &state = *_session->state();
            if (!state.findHost(*target) || destination(*target) != Destination::PublicServer) return;
            auto route = state.route;
            route.push_back(std::move(*target));
            auto change = _session->prepareConnection(std::move(route), true, *_shared->content);
            if (!change.connected()) return;
            auto location = _header->prepareLocation(sessionHudLocation(*change.state()));
            auto mapCaption = _map->connectionCaption(true);
            _session->commitConnection(change);
            _header->publishLocation(std::move(location));
            _map->publishConnectionCaption(std::move(mapCaption));
        } catch (const std::exception &error) {
            HE_DEBUG(1, Debug::Component::Ui, "Gateway recovery could not open the public server: %s", error.what());
        }
    }
}
void Desktop::record(std::string_view target, const std::string &why) {
    auto text = std::string(target) + ": " + why;
    if (_error)
        *_error += '\n' + text;
    else
        _error = std::move(text);
}
void Desktop::request(const NavigationRequest &navigation, std::uint32_t now) {
    if (!live() || _navigationFailed || _messages.visible())
        return;
    dispatch(navigation, now);
}
void Desktop::dispatch(const NavigationRequest &navigation, std::uint32_t now) {
    auto failure = FailureRoute::Navigation;
    _now = now;
    _dispatching = true;
    struct Call {
        Desktop &owner;
        explicit Call(Desktop &d) : owner(d) {}
        Call(const Call &) = delete;
        Call &operator=(const Call &) = delete;
        ~Call() {
            owner._dispatching = false;
            owner._sounds.discardStaged();
        }
    } call(*this);
    try {
        if (_candidate && !std::holds_alternative<Entry>(navigation))
            throw std::runtime_error("Desktop start must supply a remote page");
        const bool expanded = _expandedActive;
        std::visit([&](const auto &action) { handleAction(action, failure); }, navigation);
        raiseEventOverlays(OverlayStackEvent::Navigation, expanded != _expandedActive);
        _sounds.publish();
    } catch (const DialSiteError &error) {
        if (_candidate) throw;
        record("hacker-elite:desktop-dial-site", error.what());
        showActionFailure(FailureRoute::Desktop, now);
    } catch (const std::exception &why) {
        if (_candidate)
            throw;
        if (failure != FailureRoute::Navigation && (failure != FailureRoute::Bank || _bankCustomer)) {
            // Failed view preparation keeps the current page and connection.
            record(owner, failure == FailureRoute::Password ? "Password destination preparation failed" : why.what());
            showActionFailure(failure, now);
            return;
        }
        navigationFailure(why, now);
    }
}
void Desktop::handleAction(Entry entry, FailureRoute &) {
    if (!_candidate)
        throw std::logic_error("Desktop entry requires a candidate");
    const auto &content = *_shared->content;
    const std::array<ScriptValue, 3> facts{entry.restored, entry.gatewayExchanged, entry.gatewayRecovered};
    const auto policy = content.activateView("hacker-elite:desktop-entry-reason");
    auto reason = std::get<std::string>(policy->invoke("handle", facts));
    if (reason.empty() || reason.size() > 128 || reason.find('\0') != reason.npos)
        throw std::runtime_error("Invalid Desktop entry reason");
    std::optional<std::string> reconnect;
    const std::array<ScriptValue, 1> args{std::move(reason)};
    const auto operation = content.invokeView("hacker-elite:desktop-entry", "handle", args, {
        {"reconnect", {ScriptKind::String}, ScriptKind::Nil, [&](std::span<const ScriptValue> values) -> ScriptValue {
            const auto &address = std::get<std::string>(values.front());
            if (!entry.gatewayRecovered || reconnect || address.empty() || address.size() > 128)
                throw std::runtime_error("Invalid desktop recovery connection request");
            reconnect = address;
            return {};
        }},
    });
    _sounds.preparePublication();
    _remotePage.install(prepareHostedForm({operation, _candidate->route.front(), {}, {}, _now}));
    _recoveryConnection = std::move(reconnect);
}
void Desktop::handleAction(const ViewForm::Event &event, FailureRoute &failure) {
    auto *gateway = _remotePage.get<HostedForm>();
    if (!gateway) return;
    if (gateway->registration) {
        std::optional<ViewCommand> command;
        try {
            command = gateway->form.handle(event).command;
        } catch (const std::exception &why) {
            record("desktop.account-registration", why.what());
            _fileFailure = true;
            return;
        }
        if (command) {
            failure = FailureRoute::Desktop;
            prepareAccountRegistration(*gateway, *command);
        }
        return;
    }
    const auto &state = *_session->state();
    const auto result = gateway->form.handle(event, {state.speed != 0, state.connected});
    if (!result.command) return;
    const auto &command = *result.command;
    if (command.name == "open" || command.name == "tutorial" || command.name == "dialog") {
        openGatewayDestination(gateway->form.operation(), command, failure);
        return;
    }
    if (state.connected)
        throw std::runtime_error("Gateway dialogs require a disconnected session");
    if (command.name == "pack.form.open") {
        failure = FailureRoute::Desktop;
        if (command.argument.empty() || command.argument.size() > 128 || command.argument.find(':') != std::string::npos)
            throw std::runtime_error("Pack form requires a local view name");
        const auto &provider = gateway->form.provider();
        auto operation = provider.substr(0, provider.find(':')) + ":" + command.argument;
        ViewForm::Model model{std::move(operation), state.route.front(), {}, {}, _now};
        model.desktopForm = true;
        model.requireControls = true;
        installPackDesktopForm(std::move(model), gateway->returnTo.value_or(gateway->form.model()));
        return;
    }
    if (command.name == "pack.form.back") {
        failure = FailureRoute::Desktop;
        if (!command.argument.empty() || !gateway->returnTo)
            throw std::runtime_error("Pack form has no return destination");
        auto model = *gateway->returnTo;
        model.start = _now;
        installPackDesktopForm(std::move(model), std::nullopt);
        return;
    }
    if (command.name == "pack.action") {
        failure = FailureRoute::Desktop;
        runViewPackAction(gateway->form.provider(), command.argument);
        return;
    }
    throw std::runtime_error("Invalid gateway destination");
}

void Desktop::openGatewayDestination(std::string_view source, const ViewCommand &request, FailureRoute &failure) {
    failure = FailureRoute::Desktop;
    const bool connected = _session->state()->connected;
    const bool tutorial = request.name == "tutorial";
    const bool dialog = request.name == "dialog";
    if (tutorial && connected)
        throw std::runtime_error("Tutorial launch requires a disconnected session");
    if (dialog && connected)
        throw std::runtime_error("Gateway dialogs require a disconnected session");

    const auto views = _paneRoute->retained;
    const auto &content = views ? *views : *_shared->content;
    const std::array<ScriptValue, 4> facts{request.name, std::string(source), request.argument, connected};
    const auto target = selectGatewayPolicy(content, "hacker-elite:gateway-destination-policy", facts,
                                            "Gateway destination policy is unavailable");

    const std::array<ScriptValue, 3> args{std::string(source), request.argument, connected};
    const auto choice = handleView(content, target, args).command;
    if (!choice) throw std::runtime_error("Invalid gateway destination");

    const bool launchTutorial = tutorial && choice->argument == "tutorial";
    if (choice->name == "form") {
        installGatewayDialog(choice->argument, views);
    } else if (dialog) {
        throw std::runtime_error("Invalid gateway destination");
    } else if (choice->name == "saved-links" && (choice->argument.empty() || launchTutorial)) {
        installLinks(source, launchTutorial, views);
    } else if (choice->name == "public-server" && PublicServerForm::acceptsPage(source, choice->argument)) {
        handleAction(PublicServerForm::Route{choice->argument}, failure);
    } else {
        throw std::runtime_error("Invalid gateway destination");
    }
}

void Desktop::handleAction(const PublicNavigation &action, FailureRoute &failure) {
    if (!_session->state()->connected || destination() != Destination::PublicServer)
        throw std::runtime_error("Public navigation requires the connected public server");
    failure = FailureRoute::Desktop;
    prepareNavigationPublication();
    installPublic(action, _now);
}
void Desktop::handleAction(const PasswordSubmission &action, FailureRoute &failure) {
    failure = FailureRoute::Password;
    preparePasswordSubmission(action.attempt);
}
void Desktop::handleAction(VoiceAccess, FailureRoute &) {
    prepareVoiceAccess();
}
void Desktop::handleAction(HighSecurityPage::Request action, FailureRoute &failure) {
    failure = FailureRoute::Desktop;
    prepareHighSecurity(action);
}
void Desktop::navigationFailure(const std::exception &why, std::uint32_t now) {
    if (_navigationFailed)
        return;
    _navigationFailed = true;
    retireDialler();
    if (auto *gateway = _remotePage.get<HostedForm>(); gateway && !gateway->scoped()) gateway->failed = true;
    record(owner, why.what());
    showActionFailure(FailureRoute::Navigation, now);
}

void Desktop::showActionFailure(FailureRoute failure, std::uint32_t now) {
    if (_messages.visible()) return;

    using enum ScriptKind;
    constexpr auto target = "hacker-elite:desktop-action-failure";
    constexpr std::array<std::string_view, 5> names{"navigation", "desktop", "bank", "password", "public-service"};
    const bool recoverable = failure != FailureRoute::Navigation;
    const bool bank = recoverable && (bankMenu() || bankAccount());
    const bool service = recoverable && publicService();
    const auto &content = *_shared->content;
    struct Notice {
        MessageOwner owner;
        DialogText text;
    };
    std::optional<Notice> notice;
    try {
        const auto view = content.activateView(target, {
            {"notice", {String, String, String}, Nil, [&](auto args) -> ScriptValue {
                if (notice) throw std::runtime_error("Repeated action failure notice");
                const auto &destination = ViewArguments::string(args[0]);
                auto owner = MessageOwner::Desktop;
                if (destination == "bank" && bank) owner = MessageOwner::Bank;
                else if (destination == "public-service" && service) owner = MessageOwner::PublicService;
                else if (destination != "desktop") throw std::runtime_error("Action failure destination is unavailable");
                notice.emplace(Notice{owner, {
                    content.viewText(target, _shared->locale, ViewArguments::string(args[1])),
                    content.viewText(target, _shared->locale, ViewArguments::string(args[2])),
                }});
                return {};
            }},
        });
        const std::array<ScriptValue, 3> args{std::string(names[static_cast<std::size_t>(failure)]), bank, service};
        if (!std::holds_alternative<std::monostate>(view->invoke("handle", args)) || !notice)
            throw std::runtime_error("Expected an action failure notice");
        publishNavigationMessage(notice->text, notice->owner, now);
    } catch (const std::exception &) {
        record(target, "Action failure notice could not be shown");
        publishNavigationMessage(defaultActionFailureText(), MessageOwner::Desktop, now);
    }
}

Desktop::DialogText Desktop::defaultActionFailureText() const {
    const auto &catalogs = _shared->content->catalogs();
    return {catalogs.lookup(_shared->locale, "hacker-elite:ui.action.failed.title"),
            catalogs.lookup(_shared->locale, "hacker-elite:ui.action.failed.body")};
}

namespace {
std::pair<CatalogSelection, CatalogSelection> selectNoticeText(const ContentSet &content, std::string_view locale,
                                                               std::string_view target,
                                                               std::span<const ScriptValue> args) {
    using enum ScriptKind;
    std::optional<std::pair<CatalogSelection, CatalogSelection>> notice;
    const auto result = content.invokeView(target, "handle", args, {
        {"notice", {String, String}, Nil, [&](auto values) -> ScriptValue {
            if (notice) throw std::runtime_error("Repeated error notice");
            notice.emplace(content.viewText(target, locale, ViewArguments::string(values[0])),
                           content.viewText(target, locale, ViewArguments::string(values[1])));
            return {};
        }},
    });
    if (result != "notice" || !notice) throw std::runtime_error("Invalid error notice");
    return std::move(*notice);
}
} // namespace

void Desktop::showNavigationNotice(NavigationNotice outcome, std::string_view context, MessageOwner owner,
                                   std::string_view operation) {
    prepareNavigationPublication();

    constexpr auto target = "hacker-elite:desktop-navigation-notice";
    constexpr std::array<std::string_view, 4> outcomes{
        "destination-unavailable", "bank-page-unavailable", "remote-denied", "remote-unavailable",
    };
    try {
        const std::array<ScriptValue, 3> args{
            std::string(outcomes[static_cast<std::size_t>(outcome)]), std::string(context), std::string(operation),
        };
        auto [title, body] = selectNoticeText(*_shared->content, _shared->locale, target, args);
        publishNavigationMessage({std::move(title), std::move(body)}, owner, _now);
    } catch (const std::exception &) {
        record(target, "Navigation notice could not be shown");
        publishNavigationMessage(defaultActionFailureText(), owner, _now);
    }
}

void Desktop::publishNavigationMessage(const DialogText &message, MessageOwner owner, std::uint32_t now) {
    if (auto *bank = bankMenu(); owner == MessageOwner::Bank && bank)
        bank->showMessage(message.title, message.body, now);
    else if (auto *account = bankAccount(); owner == MessageOwner::Bank && account)
        account->showMessage(message.title, message.body, now);
    else if (auto *service = publicService(); owner == MessageOwner::PublicService && service)
        service->showMessage(message.title, message.body, now);
    else
        _messages.showError(message.title, message.body, now);
}
std::unique_ptr<FilteredList> Desktop::prepareLinks(const SessionState &state, std::string_view operation,
                                                    const ContentSet *views, const FilteredList *previous,
                                                    std::shared_ptr<const ContentSet> fallback) {
    if (!views) views = selectedView(operation);
    if (views) fallback.reset();
    else views = fallback.get();
    auto list = LinkSource::prepare(*_renderer, _shared->assets->theme, _shared->data, *_shared->content,
        _shared->locale, _shared->assets->fonts, _buttons, _messages, *_session, state, *_shared->resources,
        768, _shared->localized, {}, operation, views, previous, std::move(fallback));
    list->draw();
    return list;
}
Desktop::Disconnection Desktop::prepareDisconnect(const SessionState *preview, std::span<const std::string> lostLogins,
                                std::optional<SessionConnectionChange> prepared) {
    const auto &model = *_session->state();
    if (!model.connected && !preview)
        throw std::runtime_error("Disconnect requires a live connected session");
    if (prepared && (preview || prepared->connected() || !prepared->state()))
        throw std::logic_error("Disconnect requires its prepared destination");
    auto candidate = prepared ? *prepared->state() : preview ? *preview : model;
    candidate.connected = false;
    candidate.route.resize(1);
    candidate.validate(*_shared->content);
    auto location = _header->prepareLocation(sessionHudLocation(candidate));
    auto change =
        prepared ? std::move(prepared) : preview ? std::optional<SessionConnectionChange>{}
                : std::optional(_session->prepareConnection(candidate.route, candidate.connected, *_shared->content));
    if (!preview) lostLogins = change->lostLogins();
    const bool remote = preview != nullptr;
    const bool lost = !lostLogins.empty();
    const std::array<ScriptValue, 2> args{std::string(remote ? "remote" : "manual"), lost};
    auto views = _paneRoute->retained;
    const auto &routing = views ? *views : *_shared->content;
    auto operation = routing.invokeView("hacker-elite:disconnect-notice", "handle", args, {});
    ViewForm::Model notice{std::move(operation), candidate.route.front(), {remote, lost}, {}, _now};
    for (const auto &address : lostLogins) {
        const auto *host = candidate.findHost(address);
        if (!host) continue;
        const auto *computer = candidate.findComputer(address);
        notice.items.push_back(computer ? computer->name : formatSessionText(*_shared->content, _shared->locale, host->name));
    }
    return {std::move(candidate), model.route, std::move(location), std::move(change), std::move(notice),
            std::move(views)};
}
void Desktop::disconnect(std::optional<SessionConnectionChange> prepared) {
    auto change = prepareDisconnect(nullptr, {}, std::move(prepared));
    prepareNavigationPublication();
    installDisconnection(change);
}
void Desktop::handleAction(const PublicServicePage::Request &request, FailureRoute &failure) {
    failure = FailureRoute::PublicService;
    using enum PublicServiceRequest;
    const bool fromMap = request.action == LanConnect || request.action == LanReset;
    auto *service = fromMap && _lanNavigation ? _lanNavigation.get() : publicService();
    const auto *state = _session->state();
    if (!service || !service->currentConnection())
        throw std::logic_error("Public service requires its current connection");
    const auto kind = service->kind();
    const auto topics = PublicServicePage::topicSite(kind);
    switch (request.action) {
    case OpenSimulation: {
        if (!service->canLaunchSimulation())
            break;
        const auto *principal = _session->remotePrincipal();
        if (!principal || !_session->permitsRemote(RemoteOperation::BrowseGames))
            throw std::logic_error("Simulation requires its authorized briefing");
        installPublicService(_now, {.topic = PublicServicePage::TopicAccess{*principal, true, "simulation"}});
        return;
    }
    case CloseSimulation:
        if (!service->isSimulation())
            break;
        disconnect(_session->prepareProtovisionClose(*_shared->content));
        return;
    case ViewPersonalMail:
    case CancelPersonalMail:
    case BackToPersonalMail: {
        const auto *principal = _session->remotePrincipal();
        if (!service->isPersonalMail() || !principal || !_session->permitsRemote(RemoteOperation::BrowsePersonalComputer))
            throw std::logic_error("Personal mail action requires the current Mail settings page");
        const auto message = service->requestedPersonalMessage();
        if (request.action != BackToPersonalMail && !message)
            throw std::logic_error("Personal mail action requires a message");
        std::optional<SessionPersonalMailCancel> change;
        if (request.action == CancelPersonalMail)
            change.emplace(_session->preparePersonalMailCancel(*message));

        const auto rows = service->personalMailRows();
        PublicServicePage::TopicAccess access{*principal, true, "mail",
            request.action == ViewPersonalMail ? message : std::nullopt, std::vector(rows.begin(), rows.end())};
        if (change)
            std::erase(*access.personalMailRows, *message);
        installPublicService(_now, {.topic = std::move(access), .transition = change ? &*change : nullptr});
        return;
    }
    case Menu: {
        std::optional<PublicServicePage::TopicAccess> access;
        if (topics && (service->isTopic() || (service->isWelcome() && !topics->permission))) {
            if (topics->permission) {
                const auto *principal = _session->remotePrincipal();
                if (!principal) throw std::logic_error("Topic return requires its authenticated connection");
                access = PublicServicePage::TopicAccess{*principal, _session->permitsRemote(*topics->permission), {}};
            } else {
                access = PublicServicePage::TopicAccess{std::nullopt, true, {}};
            }
        } else if (kind == PublicServiceKind::LanRouter || kind == PublicServiceKind::AccessTerminal ||
                   kind == PublicServiceKind::FixedNotice || topics ||
                   (!service->isWelcome() && !service->isAdministration())) {
            break;
        }
        installPublicService(_now, {.operation = request.operation, .topic = std::move(access)});
        return;
    }
    case Browse:
        if (kind != PublicServiceKind::InterNic || service->isWelcome() || service->isAdministration())
            break;
        installRemoteLinks(request.operation);
        return;
    case Password:
        if ((kind == PublicServiceKind::InterNic && !service->isWelcome() && !service->isAdministration()) ||
            (kind == PublicServiceKind::Introversion && service->isWelcome())) {
            installPasswordScreen(_now, CurrentRemotePage{}, request.operation);
            return;
        }
        break;
    case LanNodePassword:
        if (!service->currentLan() || !(_session->lanPasswordNode() || _session->lanLogServerPage()))
            break;
        installPasswordScreen(_now);
        return;
    case LanConnect:
        if (!service->currentLan() || !service->lanViewOpen())
            break;
        if (!request.lanDestination) throw std::logic_error("LAN Connect requires a staged destination");
        service->prepareLanConnect(*request.lanDestination, [&](const auto &presentation, const auto &commit) {
            publishLanArrival(*service, presentation, *_session->state(), commit);
        });
        return;
    case PublicServiceRequest::LanReset:
        if (!service->currentLan() || !service->lanViewOpen() || _session->lanPath().size() <= 1)
            break;
        publishLanReset(*service);
        return;
    case LanEnableLocks:
    case LanDisableLocks: {
        if (!service->currentLan())
            break;
        const bool enable = request.action == LanEnableLocks;
        auto change = _session->prepareLanLocks(service->presentation(), enable);
        auto [title, body] = service->lockConfirmation(enable);
        publishLanLocks(*service, change, {std::move(title), std::move(body)});
        return;
    }
    case LanAuthenticate: {
        if (kind != PublicServiceKind::LanRouter || !service->currentLan() ||
            !(_session->lanMainServerPage() || _session->lanAuthenticationPage()))
            break;
        auto change = _session->prepareHighSecurityReview(service->presentation());
        installHighSecurity(_now, HighSecurityPage::Kind::Parent, PendingHighSecurityChange{change},
                            HighSecurityPage::ChallengeEntry::Review);
        return;
    }
    case Administration: {
        if (kind != PublicServiceKind::Bank || service->isAdministration())
            break;
        auto change = _session->prepareHighSecurityReview(service->presentation());
        installHighSecurity(_now, HighSecurityPage::Kind::Parent, PendingHighSecurityChange{change},
                            HighSecurityPage::ChallengeEntry::Review);
        return;
    }
    case Logs:
        if (!service->isAdministration())
            break;
        if (!_session->permitsRemote(RemoteOperation::ReadLogs))
            throw std::runtime_error("Administration log permission changed");
        installLogs(nullptr, nullptr, request.operation);
        return;
    case Records:
        if (!service->isAdministration() || kind != PublicServiceKind::Bank)
            break;
        if (!_session->permitsRemote(RemoteOperation::ReadRecords))
            throw std::runtime_error("Bank record permission changed");
        installRecords(RemoteComputerKind::Bank, request.operation);
        return;
    case ContactAdd: {
        if (!service->isContact() || !request.contactRole) break;
        auto change = _session->prepareCompanyPhoneLink(service->contactFacts(), *request.contactRole, *_shared->content);
        installPublicService(_now, {.entry = PublicServicePage::Entry::Contact, .operation = service->routeName(),
                                    .contact = service->afterContactAdd(*request.contactRole), .transition = &change});
        return;
    }
    case ContactBack:
        if (!service->isContact() || kind != PublicServiceKind::Bank) break;
        installPublicService(_now, {.operation = request.operation});
        return;
    case About:
        if (!service->isContact() && !service->isAdministration() &&
            ((kind == PublicServiceKind::Bank && !service->isWelcome()) ||
             (kind == PublicServiceKind::Company && service->isWelcome()))) {
            const std::string_view legacy = kind == PublicServiceKind::Bank ? "bank.contacts" : "company.contacts";
            installPublicService(_now, {.entry = PublicServicePage::Entry::Contact,
                                        .operation = request.operation.empty() ? legacy : request.operation});
            return;
        }
        break;
    case Manage:
        if (kind != PublicServiceKind::Bank || remoteComputerKind(*_shared->content, *state, state->route.back()) != RemoteComputerKind::Bank)
            break;
        installComputer(_now, request.operation);
        return;
    case StockLogin:
        if (kind != PublicServiceKind::StockMarket || service->isWelcome())
            break;
        installComputer(_now, request.operation);
        return;
    case StockInformation:
        if (kind != PublicServiceKind::StockMarket || service->isWelcome() || service->isAdministration())
            break;
        installPublicService(_now, {.entry = PublicServicePage::Entry::Welcome, .operation = request.operation});
        return;
    case StockRegister:
        if (kind != PublicServiceKind::StockMarket || service->isWelcome())
            break;
        installAccountRegistration(PublicServiceKind::StockMarket, request.operation);
        return;
    case BankOpen:
        if (kind != PublicServiceKind::Bank || service->isAdministration() || !_session->canOpenBankAccount())
            break;
        installAccountRegistration(PublicServiceKind::Bank, request.operation);
        return;
    case Unavailable:
        showNavigationNotice(kind == PublicServiceKind::Bank ? NavigationNotice::BankPageUnavailable :
                             NavigationNotice::DestinationUnavailable, "public-service", MessageOwner::PublicService);
        return;
    case Topic: {
        const auto id = service->requestedTopic();
        if (!topics || service->isWelcome() || service->isTopic() ||
            service->isSimulation() || id.empty())
            throw std::logic_error("Topic requires its current menu");
        std::optional<RemotePrincipal> authority;
        if (topics->permission) {
            const auto *principal = _session->remotePrincipal();
            if (!principal || !_session->permitsRemote(*topics->permission))
                throw std::logic_error("Topic requires its authorized menu");
            authority = *principal;
        }
        if (kind == PublicServiceKind::PlotPersonal && id == "files") {
            if (!_session->permitsRemote(RemoteOperation::ListFiles))
                throw std::logic_error("Personal files require their current grant");
            installFiles();
        } else {
            PublicServicePage::TopicAccess access{std::move(authority), true, std::string(id)};
            installPublicService(_now, {.topic = std::move(access)});
        }
        return;
    }
    }
    throw std::logic_error("Unsupported public service navigation");
}
void Desktop::stageAuthenticationCue(const ContentSet &views, std::string_view method, std::string_view site) {
    const std::array<ScriptValue, 2> args{std::string(method), std::string(site)};
    const auto result = views.invokeView("hacker-elite:authentication-audio", "handle", args,
                                         {ViewAudio::play(_sounds)});
    if (!result.empty())
        throw std::runtime_error("Authentication audio must return an empty string");
}

void Desktop::preparePasswordSubmission(std::string_view attempt) {
    auto *passwordScreen = _remotePage.get<PasswordScreenPage>();
    if (!passwordScreen || !passwordScreen->current())
        throw std::logic_error("Password publication requires its current field");
    auto authentication = _session->preparePasswordAuthentication(attempt, passwordScreen->presentation());
    if (!authentication)
        return;

    const auto &state = *_session->state();
    const auto &address = state.route.back();
    const auto site = dialSite(address);
    const auto kind = publicServiceKind(*_shared->content, state, address);
    const auto topics = kind ? PublicServicePage::topicSite(*kind) : std::nullopt;
    std::string_view scope = "standalone";
    std::string_view available = "administration";
    if (const auto *node = _session->lanPasswordNode()) {
        if (node->kind == LanNodeKind::LogServer) {
            scope = "lan-log-server";
            available = "logs";
        } else {
            scope = "lan-node";
            available = "resume-lan";
        }
    } else if (site.kind == Destination::BankPublic || _session->lanMainServerPage() || _session->lanAuthenticationPage()) {
        scope = "challenge";
        available = "challenges";
    } else if (topics && topics->permission) {
        scope = "topics";
        available = "topic-index";
    }

    std::vector<ScriptValue> args{std::string(site.key), std::string(scope), std::string(available)};
    const bool internic = scope == "standalone" && site.kind == Destination::InterNic;
    if (internic)
        args.emplace_back(std::string("logs"));
    const auto *accepted = selectedView(passwordScreen->routeName());
    const auto &views = accepted ? *accepted : *_shared->content;
    const auto landing = views.invokeView("hacker-elite:password-landing", "handle", args, {});
    std::string_view destination = landing;
    std::string_view operation;
    if (internic && landing == "internic.public-admin") {
        destination = "administration";
        operation = landing;
    } else if (internic && landing == "logs.read") {
        destination = "logs";
        operation = landing;
    }

    const auto offered = std::span(args).subspan(2);
    if (std::ranges::find(offered, ScriptValue{std::string(destination)}) == offered.end())
        throw std::runtime_error("Unsupported Password landing for " + std::string(site.key));
    stageAuthenticationCue(views, "password", site.key);

    if (destination == "logs") {
        installLogs(&*authentication, nullptr, operation);
    } else if (destination == "resume-lan") {
        prepareNavigationPublication();
        if (!_lanNavigation || !_lanNavigation->currentLan() || !_session->lanPasswordNode())
            throw std::logic_error("LAN node status requires its accepted password");
        _session->commitAuthentication(*authentication);
        resumeLanAfterAuthentication();
    } else if (destination == "challenges") {
        publishAuthenticationReturn(passwordScreen->presentation(), std::move(*authentication), "password");
    } else if (destination == "topic-index") {
        PublicServicePage::TopicAccess access{authentication->principal(),
            _session->permitsRemote(*authentication, *topics->permission), {}};
        installPublicService(_now, {.topic = std::move(access), .transition = &*authentication});
    } else {
        auto access = serviceAdministrationAccess(&*authentication);
        installPublicService(_now, {.entry = PublicServicePage::Entry::Administration, .operation = operation,
                                    .administration = std::move(access), .transition = &*authentication});
    }
}
void Desktop::prepareVoiceAccess() {
    auto *voiceAnalysis = _remotePage.get<VoiceAnalysisPage>();
    if (!voiceAnalysis || !voiceAnalysis->current())
        throw std::logic_error("Voice return requires its current child");
    if (auto authentication = voiceAnalysis->authenticate())
        publishAuthenticationReturn(voiceAnalysis->presentation(), std::move(*authentication), "voice");
}
void Desktop::publishAuthenticationReturn(std::shared_ptr<HighSecurityPresentation> source,
                                          SessionAuthentication authentication, std::string_view method) {
    auto change = _session->prepareHighSecurityReturn(std::move(source), std::move(authentication));
    installHighSecurity(_now, HighSecurityPage::Kind::Parent, PendingHighSecurityChange{change},
                        HighSecurityPage::AuthenticationReturn{method});
}
void Desktop::prepareHighSecurity(HighSecurityPage::Request action) {
    auto *highSecurity = _remotePage.get<HighSecurityPage>();
    if (!highSecurity || (destination() != Destination::Criminal && destination() != Destination::InternalServices &&
        destination() != Destination::BankPublic && destination() != Destination::Mainframe && !_session->lanMainServerPage() &&
        !_session->lanAuthenticationPage()))
        throw std::logic_error("Cypher navigation requires its current page");

    using enum HighSecurityPage::Request;
    using Kind = HighSecurityPage::Kind;
    const auto kind = highSecurity->kind();
    switch (action) {
    case Password:
    case Voice:
    case Cypher:
        if (kind != Kind::Parent)
            break;
        openHighSecurityChild(*highSecurity, action);
        return;
    case Proceed: {
        if (kind == Kind::AdministrationCypher) {
            if (auto authentication = highSecurity->authenticateCypher())
                installComputerMenu(RemoteMenu::Administration, {&*authentication});
            return;
        }
        if (kind == Kind::Cypher) {
            if (auto authentication = highSecurity->authenticateCypher())
                publishAuthenticationReturn(highSecurity->presentation(), std::move(*authentication), "cypher");
            return;
        }
        if (kind != Kind::Parent)
            break;
        auto change = _session->prepareHighSecurityFinish(highSecurity->presentation());
        if (const auto *authentication = change.authentication()) {
            publishHighSecurityLanding(change, *authentication);
        } else {
            prepareNavigationPublication();
            highSecurity->publishDenial(change, _now);
        }
        return;
    }
    case Target:
        if (kind == Kind::Parent)
            break;
        if (const auto selected = _session->tasks()->selected()) {
            if (_session->decypher(selected))
                _session->targetDecypher(selected);
            else
                _session->tasks()->completeTarget(selected);
        }
        return;
    }
    throw std::logic_error("Unsupported high-security navigation");
}
void Desktop::openHighSecurityChild(const HighSecurityPage &parent, HighSecurityPage::Request action) {
    using Request = HighSecurityPage::Request;
    using Challenge = SecurityChallengeKind;
    enum class Screen { UserId, Password, Voice, Cypher };
    struct Child {
        std::string_view adapter;
        Screen screen;
        Challenge challenge;
        bool supported;
    };
    std::string_view requested;
    switch (action) {
    case Request::Password: requested = "password"; break;
    case Request::Voice: requested = "voice"; break;
    case Request::Cypher: requested = "cypher"; break;
    default: throw std::logic_error("Unsupported high-security child");
    }

    const auto site = parent.siteKey();
    const auto source = parent.presentation();
    const bool bank = destination() == Destination::BankPublic;
    const bool lanMainServer = _session->lanMainServerPage() != nullptr;
    const bool scopedPassword = _session->usesScopedChallengePassword();
    const std::array children{
        Child{"userid", Screen::UserId, Challenge::Password, !scopedPassword},
        Child{"password", Screen::Password, Challenge::Password, scopedPassword},
        Child{"voice", Screen::Voice, Challenge::Voice, bank || lanMainServer || destination() == Destination::Mainframe},
        Child{"cypher", Screen::Cypher, Challenge::Cypher, true},
    };
    const auto available = [&](const Child &child) {
        return child.supported && parent.offersChallenge(child.challenge);
    };
    std::vector<ScriptValue> facts{std::string(site), std::string(requested)};
    for (const auto &child : children) {
        if (available(child)) facts.emplace_back(std::string(child.adapter));
    }
    const auto &content = *_shared->content;
    const auto chosen = content.invokeView("hacker-elite:high-security-child-route", "handle", facts, {});
    if (chosen.empty()) return;

    const std::string_view selection = chosen;
    const auto separator = selection.find(' ');
    const auto adapter = selection.substr(0, separator);
    const auto child = std::ranges::find(children, adapter, &Child::adapter);
    if (child == children.end() || !available(*child))
        throw std::runtime_error("Unavailable high-security child adapter");

    std::string operation;
    const bool named = separator != selection.npos;
    if (named) {
        operation = selection.substr(separator + 1);
        if (operation.find_first_of(" \t\r\n") != operation.npos)
            throw std::runtime_error("Invalid high-security child view operation");
    } else {
        const std::array<ScriptValue, 2> args{std::string(site), std::string(adapter)};
        operation = content.invokeView("hacker-elite:high-security-child", "handle", args, {});
    }
    if (operation.empty() || operation.size() > 128 || operation.find('\0') != operation.npos)
        throw std::runtime_error("Invalid high-security child view operation");

    const auto *selected = selectedView(operation);
    const auto route = GameEntry::lookup(selected ? *selected : content, operation);
    if (route.target.empty())
        throw std::runtime_error("The requested view is no longer registered");
    if ((named || !route.adapter.empty()) && route.adapter != adapter)
        throw std::runtime_error("High-security child operation does not match its adapter");
    if (!live() || _remotePage.get<HighSecurityPage>() != &parent || !source->active())
        throw std::logic_error("High-security child source became stale");
    switch (child->screen) {
    case Screen::UserId:
        installComputer(_now, operation);
        break;
    case Screen::Password:
        installPasswordScreen(_now, CurrentRemotePage{}, operation);
        break;
    case Screen::Voice:
        installVoiceAnalysis(_now, operation);
        break;
    case Screen::Cypher:
        installHighSecurity(_now, HighSecurityPage::Kind::Cypher, CurrentRemotePage{}, operation);
        break;
    }
    _challengeChildAdapter = named ? child->adapter : std::string_view{};
}
void Desktop::publishHighSecurityLanding(SessionHighSecurityChange &change, const SessionAuthentication &authentication) {
    const auto site = dialSite(_session->state()->route.back());
    const bool lanAuthentication = _session->lanAuthenticationPage() != nullptr;
    const bool mainframeFiles = site.kind == Destination::Mainframe || _session->lanMainServerPage();
    std::vector<ScriptValue> args{std::string(site.key)};
    if (lanAuthentication) {
        args.emplace_back(std::string("resume-lan"));
    } else if (site.kind == Destination::BankPublic) {
        args.emplace_back(std::string("administration"));
    } else {
        args.emplace_back(std::string("main-menu"));
        if (mainframeFiles) args.emplace_back(std::string("files"));
    }
    const auto landing = _shared->content->invokeView("hacker-elite:high-security-landing", "handle", args, {});
    const auto offered = std::span(args).subspan(1);
    if (std::ranges::find(offered, ScriptValue{landing}) == offered.end())
        throw std::runtime_error("Unsupported high-security landing for " + std::string(site.key));

    if (landing == "resume-lan") {
        prepareNavigationPublication();
        if (!_lanNavigation || !_lanNavigation->currentLan())
            throw std::logic_error("LAN authentication status requires its current server");
        _session->commitHighSecurity(change);
        resumeLanAfterAuthentication();
    } else if (landing == "administration") {
        installPublicService(_now, {.entry = PublicServicePage::Entry::Administration,
                                    .administration = serviceAdministrationAccess(&authentication),
                                    .transition = &change});
    } else if (landing == "files") {
        installFiles({PendingHighSecurityChange{change}});
    } else {
        installComputerMenu(RemoteMenu::Main, {PendingHighSecurityChange{change}});
    }
}
void Desktop::prepareAccountRegistration(HostedForm &registration, const ViewCommand &command) {
    const auto &scope = registration.registration.value();
    const bool bank = scope.kind == PublicServiceKind::Bank;
    if (!registration.current() || destination() != (bank ? Destination::BankPublic : Destination::StockMarket))
        throw std::logic_error("Registration requires its connected service");

    if (command.name == (scope.confirmed ? "continue" : "cancel")) {
        const std::string_view publicMenu = bank ? "bank.public-menu" : "stock-market.public-menu";
        const std::string_view accountMenu = bank ? bankCustomerMenu : "stock-market.menu";
        std::vector<ScriptValue> facts{std::string(bank ? "bank" : "stock-market"),
                                      std::string(scope.confirmed ? "confirmed" : "editing"),
                                      command.argument, std::string(publicMenu)};
        if (scope.confirmed) facts.emplace_back(std::string(accountMenu));
        const auto offered = std::span(facts).subspan(3);
        const auto available = [&](const std::string &operation) {
            return std::ranges::find(offered, ScriptValue{operation}) != offered.end();
        };
        if (!command.argument.empty() && !available(command.argument))
            throw std::runtime_error("Invalid registration destination");

        const auto target = registration.form.content().invokeView(
            "hacker-elite:account-registration-navigation", "handle", facts, {});
        if (target.empty())
            return;
        if (!available(target))
            throw std::runtime_error("Unavailable registration destination");
        if (_remotePage.registration() != &registration || !registration.current())
            throw std::logic_error("Registration navigation lost its source");

        if (target == publicMenu)
            installPublicService(_now, {.operation = target});
        else if (bank)
            installCustomerBank(_now);
        else
            installComputerMenu();
    } else if (command.name == "submit" && !scope.confirmed) {
        const auto &form = registration.form;
        const auto confirmation = scope.confirmation();
        if (!command.argument.empty() && command.argument != form.operation() && command.argument != confirmation)
            throw std::runtime_error("Invalid registration confirmation");
        const auto &name = form.field("name")->caption;
        const auto &password = form.field("password")->caption;
        const auto &repeat = form.field("confirm")->caption;
        auto change = bank ? _session->prepareBankAccountOpening(name, password, repeat, *_shared->content)
                           : _session->prepareStockRegistration(name, password, repeat, *_shared->content);
        if (change) {
            const auto operation = command.argument.empty() ? form.operation() : std::string_view(command.argument);
            installAccountRegistration(scope.kind, operation, &*change);
        } else {
            prepareNavigationPublication();
            registration.form.show("rejected", _now);
        }
    } else {
        throw std::logic_error("Unsupported account registration navigation");
    }
}
void Desktop::requireRemoteComputer(FailureRoute &failure) {
    failure = FailureRoute::Desktop;
    if (!computer() || !_session->state()->connected ||
        (destination() != Destination::InternalServices && destination() != Destination::CompanyInternal &&
         destination() != Destination::FileServer && destination() != Destination::Mainframe &&
         destination() != Destination::TestMachine && destination() != Destination::Academic && destination() != Destination::SocialSecurity &&
         destination() != Destination::Criminal && destination() != Destination::BankPublic && destination() != Destination::StockMarket))
        throw std::runtime_error("Remote page requires its current connection");
}
void Desktop::handleAction(OpenUserId action, FailureRoute &failure) {
    requireRemoteComputer(failure);
    auto *welcome = computer();
    if (!welcome->isWelcome())
        throw std::logic_error("Invalid remote page request");
    const auto source = welcome->presentation();
    const auto kind = connectedRemoteComputerKind(*_shared->content, *_session, *_session->state());
    if (!kind || !source->active())
        throw std::logic_error("Remote sign-in requires its current welcome");
    const auto site = remoteSiteName(*kind);
    const bool challengesRequired = _session->highSecurityRequired();
    std::vector<ScriptValue> facts{site, action.operation};
    if (challengesRequired) {
        if (!_session->highSecurityRequirements(*_session->state()))
            throw std::logic_error("High-security requirements are unknown");
        facts.emplace_back(std::string("challenges"));
        facts.emplace_back(site + ".challenges");
    } else {
        facts.emplace_back(site + ".userid");
    }
    const auto offered = std::span(facts).subspan(2);
    const auto available = [&](const std::string &operation) {
        return std::ranges::find(offered, ScriptValue{operation}) != offered.end();
    };
    if (!action.operation.empty() && !available(action.operation))
        throw std::runtime_error("Invalid remote sign-in operation");

    const auto *views = selectedView(welcome->routeName());
    const auto &content = views ? *views : *_shared->content;
    const auto operation = content.invokeView("hacker-elite:remote-welcome-sign-in", "handle", facts, {});
    if (operation.empty())
        return;
    if (!available(operation))
        throw std::runtime_error("Unavailable remote sign-in operation");
    if (!live() || computer() != welcome || !source->active() || _session->highSecurityRequired() != challengesRequired)
        throw std::logic_error("Remote sign-in source became stale");

    if (challengesRequired) {
        HighSecurityPage::FormRoute route = HighSecurityPage::ChallengeEntry::Review;
        if (operation != "challenges") route = std::string_view(operation);
        auto change = _session->prepareHighSecurityReview(source);
        installHighSecurity(_now, HighSecurityPage::Kind::Parent, PendingHighSecurityChange{change}, route);
    } else {
        auto screen = RemoteComputerPage::Screen::connect(*_shared->content, *_session, *_session->state(), operation);
        installComputer(_now, std::move(screen), nullptr);
    }
}
void Desktop::handleAction(const AgentRegistration &credentials, FailureRoute &failure) {
    requireRemoteComputer(failure);
    if (!computer()->isUserId())
        throw std::runtime_error("Invalid remote page request");
    prepareRemoteLogin(credentials);
}
void Desktop::handleAction(RemoteOperation operation, FailureRoute &failure) {
    failure = FailureRoute::Desktop;
    const auto *view = _remotePage.get<RemoteView>();
    const auto *menu = view ? std::get_if<RemoteMenu>(&view->destination()) : nullptr;
    if (!menu) throw std::runtime_error("Invalid remote page request");
    prepareRemoteOperation(operation, *menu, *view);
}
void Desktop::prepareRemoteLogin(const AgentRegistration &credentials) {
    auto *menu = computer();
    const auto site = dialSite(_session->state()->route.back());
    const auto presentation = menu->presentation();
    const bool challenge = presentation && presentation->challenge().has_value();
    auto authentication = _session->prepareAuthentication(credentials.name, credentials.password,
        challenge ? presentation : nullptr);
    if (!authentication) {
        prepareNavigationPublication();
        menu->invalidCredentials(_now);
        return;
    }

    const auto *accepted = selectedView(menu->routeName());
    const auto &views = accepted ? *accepted : *_shared->content;
    const std::array<ScriptValue, 1> siteFacts{std::string(site.key)};
    std::istringstream options(views.invokeView("hacker-elite:userid-landing-options", "handle", siteFacts, {}));
    const auto available = [&](std::string_view option) {
        if (challenge) return option == "challenges";
        if (site.kind == Destination::BankPublic) return option == "customer-menu";
        return option == "main-menu" || option == "files";
    };
    std::vector<ScriptValue> args{siteFacts.front()};
    for (std::string option; options >> option;) {
        if (!available(option) || std::ranges::find(args.begin() + 1, args.end(), ScriptValue{option}) != args.end())
            throw std::runtime_error("Unsupported or repeated UserID landing option");
        args.emplace_back(std::move(option));
    }
    if (args.size() == 1)
        throw std::runtime_error("No UserID landing options");
    const auto landing = views.invokeView("hacker-elite:userid-landing", "handle", args, {});
    const auto offered = std::span(args).subspan(1);
    if (std::ranges::find(offered, ScriptValue{landing}) == offered.end())
        throw std::runtime_error("Unsupported UserID landing for " + std::string(site.key));
    if (landing == "files" && !_session->permitsRemote(*authentication, RemoteOperation::ListFiles))
        throw std::runtime_error("File server admission was denied");
    stageAuthenticationCue(views, "userid", site.key);

    if (landing == "files") {
        installFiles({&*authentication});
    } else if (landing == "customer-menu") {
        installCustomerBank(_now, &*authentication);
    } else if (landing == "challenges") {
        publishAuthenticationReturn(presentation, std::move(*authentication), "userid");
    } else {
        installComputerMenu(RemoteMenu::Main, {&*authentication});
    }
}
void Desktop::prepareRemoteOperation(RemoteOperation operation, RemoteMenu menu, const RemoteView &view) {
    const auto choice = view.retainedChoice(operation);
    const bool admin = menu == RemoteMenu::Administration;
    const auto site = destination();
    const auto report = [&](NavigationNotice outcome, RemoteOperation attempted) {
        const auto context = site == Destination::LanMainServer ? remoteSiteKey(RemoteComputerKind::LanMainServer) :
                             dialSite(_session->state()->route.back()).key;
        showNavigationNotice(outcome, context, MessageOwner::Desktop, remoteOperationName(attempted));
    };
    const auto authorized = [&](RemoteOperation target, const std::optional<RetainedLanMenuChoice> &retained) {
        const bool marketLogs = target == RemoteOperation::ReadLogs && site == Destination::StockMarket;
        return (retained || _session->permitsRemote(target)) &&
            (!marketLogs || (admin && _session->permitsRemote(RemoteOperation::AdministerHost)));
    };
    if (!authorized(operation, choice)) {
        report(NavigationNotice::RemoteDenied, operation);
        return;
    }
    using enum RemoteOperation;
    const auto &world = *_session->state();
    const auto kind = connectedRemoteComputerKind(*_shared->content, *_session, world);
    if (!kind) throw std::logic_error("Missing remote computer");

    const bool internalMain = site == Destination::InternalServices && !admin;
    const bool company = site == Destination::CompanyInternal;
    const bool market = site == Destination::StockMarket;
    const auto *computer = world.computerAt(world.route.back());

    struct Adapter {
        RemoteOperation operation;
        void (*open)(Desktop &, RemoteComputerKind, ExpandedMapHandoff);
    };
    static constexpr std::array adapters{
        Adapter{ReadRecords, [](Desktop &desktop, RemoteComputerKind site, ExpandedMapHandoff map) {
            desktop.installRecords(site, {}, map);
        }},
        Adapter{ListLinks, [](Desktop &desktop, RemoteComputerKind, ExpandedMapHandoff) {
            desktop.installRemoteLinks();
        }},
        Adapter{BrowseStocks, [](Desktop &desktop, RemoteComputerKind, ExpandedMapHandoff map) {
            desktop.installStockQuotes(map);
        }},
    };
    const auto adapterFor = [&](RemoteOperation child) {
        return std::ranges::find(adapters, child, &Adapter::operation);
    };

    struct Child {
        RemoteOperation operation;
        std::string_view name;
    };
    std::vector<Child> children;
    const auto offer = [&](RemoteOperation child, std::string_view name = {}) {
        children.push_back({child, name.empty() ? remoteOperationName(child) : name});
    };
    for (const auto child : view.allowedSelections()) {
        if (!authorized(child, view.retainedChoice(child)))
            continue;
        if (child == AdministerHost) {
            if (internalMain) {
                const auto *content = selectedView(remoteOperationName(child));
                if (!RemoteView::lookup(content ? *content : *_shared->content, child).target.empty())
                    offer(child);
                offer(child, "administration-cypher");
            }
            if (company || market)
                offer(child, "administration-menu");
            if (company || site == Destination::Criminal || (admin && site == Destination::InternalServices))
                offer(child, "security");
        } else if (internalMain || child == OpenConsole || child == ListFiles ||
                   (child == ReadLogs && computer && computer->logs) || adapterFor(child) != adapters.end()) {
            offer(child);
        }
    }

    const std::vector<ScriptValue> context{remoteSiteName(*kind), admin, std::string(remoteOperationName(operation))};
    auto facts = context;
    for (const auto &child : children)
        facts.emplace_back(std::string(child.name));

    const auto &content = *_shared->content;
    auto eligibility = content.activateView("hacker-elite:remote-menu-child-eligibility");
    std::istringstream order(std::get<std::string>(eligibility->invoke("handle", facts)));
    std::vector<const Child *> offered;
    auto args = context;
    for (std::string name; order >> name;) {
        const auto child = std::ranges::find(children, name, &Child::name);
        if (child == children.end() || std::ranges::find(offered, &*child) != offered.end())
            throw std::runtime_error("Unavailable or repeated remote child destination in eligibility policy");
        offered.push_back(&*child);
        args.emplace_back(std::move(name));
    }
    if (std::ranges::none_of(offered, [operation](const Child *child) { return child->operation == operation; })) {
        report(NavigationNotice::RemoteUnavailable, operation);
        return;
    }

    auto policy = content.activateView("hacker-elite:remote-menu-child");
    const auto result = std::get<std::string>(policy->invoke("handle", args));
    const std::string_view selection = result;
    const auto separator = selection.find(' ');
    const auto selected = selection.substr(0, separator);
    const auto child = std::ranges::find_if(offered, [selected](const Child *entry) { return entry->name == selected; });
    if (child == offered.end())
        throw std::runtime_error("Unsupported remote menu child");

    const auto target = (*child)->operation;
    const auto retained = view.retainedChoice(target);
    if (!authorized(target, retained))
        throw std::logic_error("Remote menu child requires current access");

    const bool list = target == ListFiles || target == ReadLogs;
    RemoteBranch branch;
    const ContentSet *routeSource = nullptr;
    if (separator != selection.npos) {
        const auto name = selection.substr(separator + 1);
        if (!list || name.empty() || name.size() > 128 || name.find_first_of(" \t\r\n") != name.npos ||
            name.find('\0') != name.npos)
            throw std::runtime_error("Invalid remote menu destination name");
        if (name != selected) {
            if (!name.starts_with(selected) || name.size() <= selected.size() + 1 || name[selected.size()] != '.')
                throw std::runtime_error("Invalid remote menu destination name");
            branch.name = name;
            branch.namedAdapter = true;
            routeSource = selectedView(view.routeName());
        }
    }

    const auto *lan = retained ? &*retained : nullptr;
    auto map = ExpandedMapHandoff::Select;
    if (_expandedActive && (target != ListLinks || internalMain)) {
        const std::array<ScriptValue, 3> inputs{remoteSiteName(*kind), admin, std::string(selected)};
        const auto mapPolicy = content.activateView("hacker-elite:remote-child-map-handoff");
        const auto handoff = std::get<std::string>(mapPolicy->invoke("handle", inputs));
        if (handoff != "keep" && handoff != "collapse")
            throw std::runtime_error("Invalid remote menu child map handoff");
        map = handoff == "keep" ? ExpandedMapHandoff::Keep : ExpandedMapHandoff::Collapse;
    }

    if (selected == "administration-cypher") {
        installHighSecurity(_now, HighSecurityPage::Kind::AdministrationCypher, CurrentRemotePage{}, {}, map);
    } else if (selected == "administration-menu") {
        installComputerMenu(RemoteMenu::Administration, {}, map);
    } else if (selected == "security") {
        installRemoteView({.destination = target, .branch = RemoteBranch::devices(*_session, *_shared->content), .map = map});
    } else if (list) {
        if (!installRemoteView({.destination = target, .branch = std::move(branch), .retainedChoice = lan,
                                .map = map, .routeSource = routeSource})) {
            if (!internalMain)
                throw std::runtime_error(target == ListFiles ? "No File Server view registered" : "No Logs view registered");
            report(NavigationNotice::RemoteUnavailable, target);
        }
    } else if (internalMain || target == OpenConsole) {
        if (!installRemoteView({.destination = target, .retainedChoice = lan, .map = map}))
            report(NavigationNotice::RemoteUnavailable, target);
    } else {
        const auto adapter = adapterFor(target);
        if (adapter == adapters.end())
            throw std::logic_error("Unknown remote menu child");
        adapter->open(*this, *kind, map);
    }
}
void Desktop::handleAction(RemoteMenuReturn action, FailureRoute &failure) {
    using enum RemoteMenuReturn;
    const auto &world = *_session->state();
    if (!world.connected || world.route.size() < 2)
        throw std::runtime_error("Remote menu return requires its current connection");

    const auto site = destination();
    std::string_view source, branch;
    std::optional<RemoteMenu> parent;
    auto map = ExpandedMapHandoff::Select;
    switch (action) {
    case LinkList: {
        failure = FailureRoute::Desktop;
        const auto *links = linksPage();
        if (!links || links->form().operation == LinkSource::saved)
            throw std::runtime_error("Remote Links close requires its current source");
        const auto &operation = links->form().operation;
        if (_expandedActive) {
            const std::array<ScriptValue, 2> facts{operation, std::string("close")};
            const auto choice = _shared->content->invokeView("hacker-elite:remote-links-map-handoff", "handle", facts, {});
            if (choice == "stay") return;
            if (choice != "keep" && choice != "collapse")
                throw std::runtime_error("Invalid remote Links return map handoff");
            map = choice == "keep" ? ExpandedMapHandoff::Keep : ExpandedMapHandoff::Collapse;
        }
        source = operation;
        break;
    }
    case StockQuotes:
        if (!_remotePage.get<StockMarketPage>() || site != Destination::StockMarket)
            throw std::runtime_error("Stock quotes return requires its current connection");
        source = "stocks.browse";
        break;
    case View: {
        const auto *view = _remotePage.get<RemoteView>();
        if (!view) throw std::logic_error("Remote view requires its current connection");
        if (view->stopsOnError()) failure = FailureRoute::Desktop;
        parent = view->parentMenu();
        const auto *operation = std::get_if<RemoteOperation>(&view->destination());
        source = operation ? remoteOperationName(*operation) : "remote-menu";
        branch = view->branch().name;
        break;
    }
    }

    const auto &content = *_shared->content;
    const std::array<ScriptValue, 2> sourceFacts{std::string(source), std::string(branch)};
    const auto classification = handleView(content, "hacker-elite:remote-return-source", sourceFacts).command;
    if (!classification || classification->name.empty() || classification->name.size() > 128 ||
        classification->name.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789-") != std::string::npos ||
        (!classification->argument.empty() && classification->argument != "native-child"))
        throw std::runtime_error("Invalid remote return source classification");
    const auto &page = classification->name;
    const bool nativeChild = classification->argument == "native-child";

    const std::string siteKey{site == Destination::LanMainServer ? "lan-main-server" : dialSite(world.route.back()).key};
    const std::string parentKey = !parent ? "" : *parent == RemoteMenu::Main ? "main-menu" : "administration";
    enum class ReturnMenu { Main, Administration, Public, Personal, Bank, PublicAdministration };
    static constexpr DesktopOperation<ReturnMenu> destinations[]{
        {"main-menu", ReturnMenu::Main},
        {"administration", ReturnMenu::Administration},
        {"public-menu", ReturnMenu::Public},
        {"personal-menu", ReturnMenu::Personal},
        {"bank-menu", ReturnMenu::Bank},
        {"public-administration", ReturnMenu::PublicAdministration},
    };
    const bool computerMenu = connectedRemoteComputerKind(*_shared->content, *_session, world).has_value();
    const auto *principal = _session->remotePrincipal();
    const auto available = [&](ReturnMenu target) {
        switch (target) {
        case ReturnMenu::Main: return computerMenu;
        case ReturnMenu::Administration:
            if (site == Destination::InternalServices) return principal != nullptr;
            return (site == Destination::CompanyInternal || site == Destination::StockMarket) &&
                _session->permitsRemote(RemoteOperation::AdministerHost);
        case ReturnMenu::Public: return site == Destination::InterNic;
        case ReturnMenu::Personal: return site == Destination::PlotPersonal && principal;
        case ReturnMenu::Bank: return site == Destination::BankPublic && bankAvailable();
        case ReturnMenu::PublicAdministration:
            return (site == Destination::InterNic || site == Destination::BankPublic) && principal;
        }
        return false;
    };

    std::vector<ScriptValue> facts{page, siteKey, parentKey, nativeChild};
    for (const auto &destination : destinations)
        if (available(destination.action)) facts.emplace_back(std::string(destination.name));
    auto eligibility = content.activateView("hacker-elite:remote-return-eligibility");
    const auto offered = desktopSelection(std::get<std::string>(eligibility->invoke("handle", facts)), destinations);
    if (!std::ranges::all_of(offered, available))
        throw std::runtime_error("Unavailable remote return destination in eligibility policy");

    std::vector<ScriptValue> args{page, siteKey, parentKey};
    for (const auto route : offered) {
        const auto destination = std::ranges::find(destinations, route, &DesktopOperation<ReturnMenu>::action);
        args.emplace_back(std::string(destination->name));
    }
    auto policy = content.activateView("hacker-elite:remote-return");
    const auto selected = std::get<std::string>(policy->invoke("handle", args));
    const auto destination = std::ranges::find(destinations, selected, &DesktopOperation<ReturnMenu>::name);
    if (destination == std::end(destinations) ||
        std::ranges::find(offered, destination->action) == offered.end() || !available(destination->action))
        throw std::runtime_error("Unsupported remote return destination");

    switch (destination->action) {
    case ReturnMenu::Main:
        installComputerMenu(RemoteMenu::Main, {}, map);
        break;
    case ReturnMenu::Administration:
        installComputerMenu(RemoteMenu::Administration, {}, map);
        break;
    case ReturnMenu::Public:
        installPublicService(_now, {.map = map});
        break;
    case ReturnMenu::Personal: {
        PublicServicePage::TopicAccess access{*principal,
            _session->permitsRemote(RemoteOperation::BrowsePersonalComputer), {}};
        installPublicService(_now, {.topic = std::move(access)});
        break;
    }
    case ReturnMenu::Bank:
        handleAction(BankNavigation{BankAction::ReturnToMenu, "bank.customer-menu"}, failure);
        break;
    case ReturnMenu::PublicAdministration:
        installPublicService(_now, {.entry = PublicServicePage::Entry::Administration,
                                    .administration = serviceAdministrationAccess(), .map = map});
        break;
    }
}
void Desktop::handleAction(const FinanceAccountAction &action, FailureRoute &failure) {
    const auto &account = action.account;
    const auto &current = _session->state()->account;
    const bool selected = account.bank == current.bank && account.number == current.number;
    if (action.kind == FinanceAccountAction::Kind::Select) {
        if (selected) return;
        auto *finance = financePane();
        if (!finance)
            throw std::logic_error("Finance selection is missing");
        auto change = _session->prepareCurrentAccount(account);
        prepareNavigationPublication();
        finance->preflight(change.state());
        _session->commitSecurity(change);
    } else if (selected && accountAvailable()) {
        startAccountDial(failure);
    } else {
        showNavigationNotice(NavigationNotice::DestinationUnavailable, "finance");
    }
}
void Desktop::handleAction(BankAction action, FailureRoute &failure) {
    handleAction(BankNavigation{action}, failure);
}
void Desktop::handleAction(const BankNavigation &navigation, FailureRoute &failure) {
    using enum BankAction;
    failure = FailureRoute::Bank;
    if (!bankAvailable()) {
        showNavigationNotice(NavigationNotice::DestinationUnavailable, "bank", MessageOwner::Bank);
        return;
    }

    const auto routes = bankRoutes();
    const auto requested = navigation.action;
    const bool fromMenu = bankMenu() != nullptr;
    const bool customer = bool(_bankCustomer);
    const auto access = fromMenu && customer ? customerMenuAccess() : BankMenuAccess{};
    const auto available = [&](BankAction action) {
        if (!fromMenu)
            return action == ReturnToMenu || (customer && action == requested && (action == Borrow || action == Repay));
        return bankMenuAllows(access, action);
    };
    const auto unavailable = [&] {
        showNavigationNotice(NavigationNotice::BankPageUnavailable, "bank", MessageOwner::Bank);
    };
    if (requested != Unavailable && !available(requested))
        return unavailable();

    const auto request = std::ranges::find(routes, requested, &BankRoute::action);
    const std::string_view actionName = request == routes.end() ? "unavailable" : request->actionName;
    const char *source = fromMenu ? "menu" : bankAccount() ? "account" :
                         _remotePage.get<DialogForm>() ? "payment" : "statement";
    std::vector<ScriptValue> facts{std::string(source), std::string(actionName), customer};
    for (const auto &route : routes) {
        if (available(route.action))
            facts.emplace_back(std::string(route.actionName));
    }

    const auto policy = _shared->content->activateView("hacker-elite:bank-navigation");
    const auto selected = std::get<std::string>(policy->invoke("handle", facts));
    if (selected.empty())
        return unavailable();
    const auto target = std::ranges::find(routes, selected, &BankRoute::actionName);
    if (target == std::end(routes) || !available(target->action) || !bankAvailable())
        throw std::runtime_error("Unavailable bank navigation destination");

    const std::string_view operation = target->action == requested && !navigation.operation.empty()
        ? std::string_view(navigation.operation) : target->operation;
    const bool alias = fromMenu && operation != target->operation;
    bool newAlias = false;
    if (alias) {
        const auto [entry, inserted] = _bankRouteAdapters.try_emplace(std::string(operation), target->operation);
        if (entry->second != target->operation)
            throw std::runtime_error("Bank route adapter changed");
        newAlias = inserted;
    }

    try {
        if (alias) {
            const auto *views = selectedView(operation);
            const auto &content = views ? *views : *_shared->content;
            if (GameEntry::lookup(content, operation).adapter != target->operation)
                throw std::runtime_error("Bank route adapter changed");
        }
        if (target->action == Leave)
            installPublicService(_now, {.operation = operation});
        else
            installBankPage(target->action, _now, operation);
    } catch (...) {
        if (newAlias) _bankRouteAdapters.erase(_bankRouteAdapters.find(operation));
        throw;
    }
}
void Desktop::handleAction(CompactMapAction action, FailureRoute &failure) {
    if (action == CompactMapAction::Expand)
        handleAction(LocalNavigation{LocalAction::Expand}, failure);
    else
        disconnect();
}
void Desktop::handleAction(ExpandedMapAction action, FailureRoute &failure) {
    switch (action) {
    case ExpandedMapAction::Close:
        handleAction(LocalNavigation{LocalAction::Collapse}, failure);
        break;
    case ExpandedMapAction::Connect:
        installDial(nullptr, {}, failure);
        break;
    case ExpandedMapAction::Disconnect:
        disconnect();
        break;
    }
}
void Desktop::handleAction(const LinkRequest &link, FailureRoute &failure) {
    installDial(&link, {}, failure);
}
std::string_view Desktop::dialModeName(DialMode mode) {
    switch (mode) {
    case DialMode::Map: return "map";
    case DialMode::Link: return "saved-link";
    case DialMode::Account: return "account";
    }
    throw std::logic_error("Unknown dial mode");
}

void Desktop::handleAction(DialCompletion, FailureRoute &failure) {
    if (!_finishingDial || _session->state()->connected)
        throw std::runtime_error("Connection publication requires dialler completion");
    const bool savedLink = _dialMode == DialMode::Link;
    if (savedLink && (_candidate || !live() || _dialTarget.empty()))
        throw std::runtime_error("Saved-link completion requires a live captured address");

    const bool account = _dialMode == DialMode::Account;
    auto kind = Destination::Unavailable;
    if (!account) kind = savedLink ? destination(_dialTarget) : destination();
    const bool available = account ? accountAvailable() : kind != Destination::Unavailable;
    const auto &target = _dialHandoff.arrival;
    const auto &content = *_shared->content;
    std::optional<DialogText> notice;
    try {
        using enum ScriptKind;
        const auto policy = content.activateView(target, {
            {"notice", {String, String}, Nil, [&](auto args) -> ScriptValue {
                if (notice) throw std::runtime_error("Repeated dial arrival notice");
                const auto lookup = [&](const ScriptValue &key) {
                    return content.viewText(target, _shared->locale, ViewArguments::string(key));
                };
                notice = DialogText{lookup(args[0]), lookup(args[1])};
                return {};
            }},
        });
        const std::array<ScriptValue, 2> args{std::string(dialModeName(_dialMode)), available};
        const auto action = std::get<std::string>(policy->invoke("handle", args));
        const bool valid = notice ? action == "notice" : available && action == (account ? "account" : "connect");
        if (!valid) throw std::runtime_error("Invalid dial arrival operation");
    } catch (const std::exception &) {
        failure = FailureRoute::Desktop;
        throw std::runtime_error("Dial arrival selection failed");
    }

    if (notice) {
        prepareNavigationPublication();
        _messages.showError(notice->title, notice->body, _now);
        return;
    }

    auto connection = account ? prepareAccountConnection() : prepareConnection(kind);
    prepareNavigationPublication();
    if (account && connection.change.outcome() == ConnectionOutcome::Allowed)
        installBank(connection, _now);
    else
        installConnection(connection, _now);
}
void Desktop::installMap(bool expanded, PaneHandoff handoff) {
    if (_layout) {
        if (expanded)
            throw std::runtime_error("Cannot expand a hidden map");
        return;
    }
    if (expanded == _expandedActive)
        return;
    auto removed = _expandedActive ? _expanded->registrations() : _map->registrations();
    if (expanded && handoff == PaneHandoff::Retire) {
        const auto local = _localPane.registrations();
        removed.insert(removed.end(), local.begin(), local.end());
    }
    const auto animation = _expandedActive ? _expanded->animation() : _map->animation();
    ButtonManager::Replacement replacement(_buttons, removed);
    if (expanded) {
        if (!_expanded) {
            const auto &world = *_session->state();
            const auto &routingContent = _paneRoute->form.content;
            const auto operation = selectDesktopMapForm(routingContent, "expanded", world);
            const auto *selected = selectedView(operation);
            const auto &content = selected ? *selected : routingContent;
            auto next = std::make_unique<ExpandedMap>(*_renderer, _shared->data, content, _shared->locale,
                                                      _shared->assets->fonts, _shared->assets->theme, _buttons,
                                                      _messages, *_session, world, *_shared->resources,
                                                      1024, _now, operation, _shared->localized, ScriptCancellation{},
                                                      selected ? nullptr : _paneRoute->retained);
            next->setAnimation(animation);
            next->draw();
            _expanded = std::move(next);
        } else {
            replacement.attach(_expanded->registrations());
            _expanded->prepareResume(*_session->state());
            _expanded->setAnimation(animation);
            _expanded->draw();
        }
        if (handoff == PaneHandoff::Retire)
            installLocal(HudToolbar::ClosePane{});
        replacement.commit();
        _expanded->clearStatus();
        _expanded->start();
    } else {
        replacement.attach(_map->registrations());
        _map->setAnimation(animation);
        _map->draw();
        replacement.commit();
    }
    _expandedActive = expanded;
}
bool Desktop::matchesAccount(const AccountIdentity &identity) const {
    const auto *model = _session->state();
    if (!model || model->profile.registration.name != identity.agent || !model->findHost(identity.bank))
        return false;
    if (model->financial && model->financial->playerAccounts)
        return std::ranges::find(*model->financial->playerAccounts,
                                 FinancialAccountReference{identity.bank, identity.number}) !=
               model->financial->playerAccounts->end();
    return model->account.bank == identity.bank && model->account.number == identity.number;
}
bool Desktop::BankCustomerAccess::current(GameSession &session) const {
    const auto *model = session.state();
    const auto *identity = session.remotePrincipal();
    return model && model->connected && session.revision() == revision &&
           session.remoteAccessEpoch() == epoch && !model->route.empty() && model->route.back() == bank &&
           identity && *identity == principal;
}
Desktop::BankMenuAccess Desktop::customerMenuAccess(SessionAuthentication *pending) {
    const auto permits = [&](RemoteOperation operation) {
        return pending ? _session->permitsRemote(*pending, operation) : _session->permitsRemote(operation);
    };
    return {permits(RemoteOperation::ReadBankAccount), permits(RemoteOperation::ManageBankAccount),
            permits(RemoteOperation::ReadBankStatement), true};
}
std::span<const Desktop::BankRoute> Desktop::bankRoutes() {
    static constexpr BankRoute routes[]{
        {"account", bankOverviewOperation, BankAction::Account},
        {"statement", "bank.statement.read", BankAction::Statement},
        {"transfer", bankPaymentOperation, BankAction::Transfer},
        {"done", "bank.public-menu", BankAction::Leave},
        {"menu", bankCustomerMenu, BankAction::ReturnToMenu},
        {"borrow", bankLoanOperation(LoanOperation::Borrow), BankAction::Borrow},
        {"repay", bankLoanOperation(LoanOperation::Repay), BankAction::Repay},
    };
    return routes;
}

bool Desktop::bankMenuAllows(const BankMenuAccess &access, BankAction action) {
    if (!access.manageAccount) return false;
    switch (action) {
    case BankAction::Account: return access.readAccount;
    case BankAction::Statement: return access.customer && access.readStatement;
    case BankAction::Transfer:
    case BankAction::Leave: return access.customer;
    default: return false;
    }
}

Desktop::BankNavigation Desktop::bankMenuAction(const BankMenuAccess &access, const ContentSet &views,
                                               const ViewCommand &command) {
    if (access.manageAccount && command.name == "unavailable" && command.argument.empty())
        return {BankAction::Unavailable};

    const auto routes = bankRoutes();
    if (command.name == "navigate" && !command.argument.empty()) {
        const auto route = GameEntry::lookup(views, command.argument);
        const auto adapter = route.adapter.empty() ? std::string_view(command.argument) : std::string_view(route.adapter);
        const auto canonical = std::ranges::find(routes, command.argument, &BankRoute::operation);
        if (canonical != routes.end() && adapter != canonical->operation)
            throw std::runtime_error("Invalid bank menu destination");
        const auto target = std::ranges::find(routes, adapter, &BankRoute::operation);
        if (!route.target.empty() && target != routes.end() && bankMenuAllows(access, target->action))
            return {target->action, command.argument};
    } else {
        const auto target = std::ranges::find(routes, command.name, &BankRoute::actionName);
        if (target != routes.end() && bankMenuAllows(access, target->action) &&
            (command.argument.empty() || command.argument == target->operation))
            return {target->action, command.argument};
    }
    throw std::runtime_error("Invalid bank menu destination");
}
std::unique_ptr<Desktop::HostedForm> Desktop::prepareBankMenu(const SessionHost &bank, std::uint32_t now, BankMenuAccess access) {
    ViewForm::Model model{std::string(bankCustomerMenu), bank.address, {}, {}, now};
    model.values = [label = bank.owner, locale = _shared->locale, access](const ContentSet &content) -> std::vector<ScriptValue> {
        return {formatSessionText(content, locale, label), access.customer, access.manageAccount,
                access.readAccount, access.readStatement};
    };
    const auto *views = selectedView(bankCustomerMenu);
    return std::make_unique<HostedForm>(*this, views ? *views : *_shared->content, std::move(model), std::nullopt, access);
}
class Desktop::RemotePageReplacement {
public:
    enum class SourceControls { Replace, Keep };

    RemotePageReplacement(Desktop &desktop, std::string_view destination,
                          SourceControls source = SourceControls::Replace,
                          ExpandedMapHandoff map = ExpandedMapHandoff::Select,
                          std::string_view transition = {})
        : _desktop(desktop),
          _collapse(collapseMap(desktop, destination, map, transition)),
          _controls(desktop._buttons, controlsToRemove(desktop, source, _collapse)) {
        if (_collapse) {
            _controls.attach(_desktop._map->registrations());
            _desktop._map->draw();
        }
    }

    void layerPage(const PanePresentation &page) {
        if (_desktop._expandedActive && !_collapse)
            _desktop._buttons.sendGroupToBack(page.registrations());
    }

    void commitConnection(Connection &connection) {
        const auto publish = [&] { _desktop._session->commitConnection(connection.change); };
        if (_desktop._expandedActive && !_collapse)
            _desktop._expanded->prepareResume(connection.candidate, publish);
        else
            publish();
    }

    template <typename Page>
    void publish(std::unique_ptr<Page> page, std::string_view handoff = "navigation") {
        _desktop.clearRemote();
        auto &installed = _desktop._remotePage.install(std::move(page));
        if constexpr (requires { installed.start(); }) {
            static_assert(noexcept(installed.start()), "Publication requires a non-throwing page start");
            installed.start();
        }
        commit(handoff);
    }

    void commit(std::string_view handoff = "navigation") {
        if (_collapse) {
            _desktop._map->setAnimation(_desktop._expanded->animation());
            _desktop._expanded->clearStatus();
            _desktop._expandedActive = false;
        }
        _desktop.commitRemotePage(_controls, handoff);
    }

private:
    static bool collapseMap(const Desktop &desktop, std::string_view destination, ExpandedMapHandoff handoff,
                            std::string_view transition) {
        if (!desktop._expandedActive) return false;
        if (handoff != ExpandedMapHandoff::Select) return handoff == ExpandedMapHandoff::Collapse;

        const std::array<ScriptValue, 3> facts{
            std::string(desktop._remotePage.kind()), std::string(destination), std::string(transition),
        };
        const auto args = std::span(facts).first(transition.empty() ? 2 : facts.size());
        const auto choice = desktop._shared->content->invokeView("hacker-elite:remote-page-map-handoff", "handle", args, {});
        if (choice == "keep") return false;
        if (choice == "collapse") return true;
        throw std::runtime_error("Invalid remote page map handoff");
    }

    static std::vector<std::shared_ptr<Button>> controlsToRemove(const Desktop &desktop, SourceControls source,
                                                                 bool collapse) {
        auto removed = source == SourceControls::Keep ? std::vector<std::shared_ptr<Button>>{}
                                                      : desktop._remotePage.registrations();
        if (collapse) {
            const auto map = desktop._expanded->registrations();
            removed.insert(removed.end(), map.begin(), map.end());
        }
        return removed;
    }

    Desktop &_desktop;
    bool _collapse;
    ButtonManager::Replacement _controls;
};

void Desktop::installCustomerBank(std::uint32_t now, SessionAuthentication *authentication) {
    prepareNavigationPublication();
    if (!live() || destination() != Destination::BankPublic)
        throw std::logic_error("Customer menu requires its connected bank");

    const auto *login = computer();
    const auto *registration = _remotePage.registration();
    if (authentication) {
        if (!login || !login->isUserId())
            throw std::logic_error("Customer menu requires its accepted bank login");
    } else if (!registration || !registration->registration->confirmed || !registration->current() ||
               registration->registration->kind != PublicServiceKind::Bank) {
        throw std::logic_error("Customer menu requires its opened account");
    }

    const auto *principal = authentication ? &authentication->principal() : _session->remotePrincipal();
    if (!principal)
        throw std::logic_error("Customer menu requires an authenticated principal");

    auto scope = std::make_shared<BankCustomerAccess>(
        BankCustomerAccess{_session->state()->route.back(), *principal, _session->revision()});
    auto access = customerMenuAccess(authentication);
    RemotePageReplacement replacement(*this, bankCustomerMenu);
    auto menu = prepareBankMenu(*_session->state()->findHost(scope->bank), now, std::move(access));
    replacement.layerPage(*menu);
    if (authentication)
        _session->commitAuthentication(*authentication);
    scope->epoch = _session->remoteAccessEpoch();
    clearRemote();
    _bankCustomer = std::move(scope);
    _remotePage.install(std::move(menu)).start();
    replacement.commit(authentication ? "authentication" : "account-opening");
}
bool Desktop::bankAvailable() const {
    const auto *view = _remotePage.get<RemoteView>();
    const bool statement = view && view->destination() == RemoteRoute{RemoteOperation::ReadBankStatement};
    const bool atBank = bankMenu() || bankAccount();
    if (live() && _bankCustomer && (atBank || _remotePage.get<DialogForm>() || statement))
        return _bankCustomer->current(*_session);
    if (!live() || !_bankAccess || !matchesAccount(*_bankAccess) || !atBank)
        return false;
    const auto &model = *_session->state();
    return model.connected && !model.route.empty() && model.route.back() == _bankAccess->bank;
}
void Desktop::installBankPage(BankAction action, std::uint32_t now, std::string_view operation) {
    prepareNavigationPublication();
    if (!bankAvailable())
        throw std::runtime_error("Bank grant changed before page publication");
    if (action == BankAction::Statement) {
        if (!_bankCustomer) throw std::logic_error("Statements require a canonical customer login");
        if (!installRemoteView({.destination = RemoteOperation::ReadBankStatement,
                                .branch = {std::string(operation), {}}}))
            throw std::runtime_error("No statement view registered");
        return;
    }
    auto access = _bankAccess;
    auto customer = _bankCustomer;
    const auto address = customer ? customer->bank : access->bank;
    const bool payment = action == BankAction::Transfer || action == BankAction::Repay || action == BankAction::Borrow;
    RemotePageReplacement replacement(*this, operation);
    std::unique_ptr<HostedForm> menu;
    std::unique_ptr<SnapshotForm> account;
    std::unique_ptr<DialogForm> transfer;
    const auto &shared = *_shared;
    if (payment) {
        if (!customer) throw std::logic_error("Transfers require a canonical customer login");
        std::optional<LoanOperation> loan;
        if (action != BankAction::Transfer)
            loan = action == BankAction::Borrow ? LoanOperation::Borrow : LoanOperation::Repay;
        transfer = prepareBankPayment(*_renderer, shared, _buttons, _messages, *_session, now, loan,
                                      selectedView(operation), operation);
        replacement.layerPage(*transfer);
    } else if (action == BankAction::Account) {
        std::optional<FinancialAccountReference> remote;
        if (customer) {
            const auto snapshot = _session->remoteBankAccount();
            if (!snapshot)
                throw std::runtime_error("Customer account view is unavailable");
            remote = snapshot->reference;
        }
        account = prepareBankOverview(*_renderer, ViewSource(shared, *shared.content), _buttons,
            _messages, *_session, now, remote, ScriptCancellation{}, selectedView(operation), operation);
        replacement.layerPage(*account);
    } else {
        menu = prepareBankMenu(*_session->state()->findHost(address), now,
                               customer ? customerMenuAccess() : BankMenuAccess{});
        replacement.layerPage(*menu);
    }
    if (!bankAvailable()) throw std::runtime_error("Bank grant changed before page publication");
    clearRemote();
    _bankAccess = std::move(access);
    _bankCustomer = std::move(customer);
    if (account) {
        _remotePage.install(std::move(account));
    } else if (transfer) {
        _remotePage.install(std::move(transfer)).start();
    } else {
        _remotePage.install(std::move(menu)).start();
    }
    replacement.commit();
    if (_dialler)
        _dialler->raise();
}
bool Desktop::accountAvailable() const {
    if (!_dispatching || _candidate || !live())
        throw std::runtime_error("Account lookup requires a live navigation call");
    const auto &account = _session->state()->account;
    if (_session->state()->route.empty() || account.bank == _session->state()->route.front() ||
        !_session->state()->findHost(account.bank))
        return false;
    return !_finishingDial || _dialMode != DialMode::Account || (_dialAccount && matchesAccount(*_dialAccount));
}
Desktop::Connection Desktop::prepareDialDisconnect() {
    const auto &model = *_session->state();
    auto candidate = model;
    candidate.connected = false;
    candidate.route.resize(1);
    candidate.validate(*_shared->content);
    return {candidate, model.route, _header->prepareLocation(sessionHudLocation(candidate)),
            _map->connectionCaption(false), model.connected,
            _session->prepareConnection(candidate.route, candidate.connected, *_shared->content)};
}
void Desktop::startAccountDial(FailureRoute &failure) {
    const auto &model = *_session->state();
    AccountIdentity account{model.profile.registration.name, model.account.bank, model.account.number};
    installDial(nullptr, std::move(account), failure);
}
Desktop::Connection Desktop::prepareAccountConnection() {
    if (!_dialAccount || !matchesAccount(*_dialAccount))
        throw std::runtime_error("Dialled account changed before completion");
    const auto &model = *_session->state();
    auto candidate = model;
    candidate.route.resize(1);
    if (_dialAccount->bank != candidate.route.front())
        candidate.route.push_back(_dialAccount->bank);
    candidate.connected = true;
    candidate.validate(*_shared->content);
    auto change =
        model.financial && model.financial->playerAccounts
            ? _session->prepareBankConnection({_dialAccount->bank, _dialAccount->number}, *_shared->content)
            : _session->prepareConnection(candidate.route, candidate.connected, *_shared->content);
    candidate.route = change.route();
    candidate.connected = change.connected();
    return {candidate, model.route, _header->prepareLocation(sessionHudLocation(candidate)),
            _map->connectionCaption(candidate.connected), model.connected, std::move(change)};
}
void Desktop::installBank(Connection &connection, std::uint32_t now) {
    if (!live() || !_dialAccount || !matchesAccount(*_dialAccount) ||
        _session->state()->route != connection.before ||
        _session->state()->connected != connection.connectedBefore)
        throw std::runtime_error("Bank connection changed before publication");
    auto access = *_dialAccount;
    const auto *host = connection.candidate.findHost(access.bank);
    if (!host)
        throw std::runtime_error("Connected bank is missing");
    RemotePageReplacement replacement(*this, bankCustomerMenu);
    std::shared_ptr<BankCustomerAccess> customer;
    BankMenuAccess permissions;
    if (const auto *identity = connection.change.bankIdentity()) {
        customer = std::make_shared<BankCustomerAccess>(
            BankCustomerAccess{access.bank, identity->principal, _session->revision()});
        permissions = {identity->readAccount, identity->manageAccount, identity->readStatement, true};
    }
    auto menu = prepareBankMenu(*host, now, std::move(permissions));
    replacement.layerPage(*menu);
    replacement.commitConnection(connection);
    if (customer)
        customer->epoch = _session->remoteAccessEpoch();
    _header->publishLocation(std::move(connection.location));
    _map->publishConnectionCaption(std::move(connection.mapCaption));
    clearRemote();
    if (customer)
        _bankCustomer = std::move(customer);
    else
        _bankAccess = std::move(access);
    _remotePage.install(std::move(menu)).start();
    replacement.commit("connection");
    if (_dialler)
        _dialler->raise();
}
Desktop::Destination Desktop::destination() const {
    const auto *model = _session->state();
    if (model && _session->lanMainServerPage()) {
        const auto site = connectedRemoteComputerKind(*_shared->content, *_session, *model);
        return site == RemoteComputerKind::LanMainServer ? Destination::LanMainServer : Destination::Unavailable;
    }
    return model && !model->route.empty() ? destination(model->route.back()) : Destination::Unavailable;
}
Desktop::DialSite Desktop::dialSite(std::string_view address) const {
    const auto *model = _session->state();
    if (!model || !model->findHost(address))
        return {Destination::Unavailable, ""};
    const DialSite unavailable{Destination::Unavailable, {}};
    const auto *computer = model->findComputer(address);
    const bool publicServer = model->initializedWorld
        ? model->initializedWorld->role(address) == InitializedComputerRole::UplinkPublic
        : address == "234.773.0.666";

    const auto remote = [&]() -> DialSite {
        if (const auto kind = remoteComputerKind(*_shared->content, *model, address)) {
            const auto key = remoteSiteKey(*kind);
            switch (*kind) {
            case RemoteComputerKind::Bank: return {Destination::BankPublic, key};
            case RemoteComputerKind::Uplink: return {Destination::InternalServices, key};
            case RemoteComputerKind::TestMachine: return {Destination::TestMachine, key};
            case RemoteComputerKind::FileServer: return {Destination::FileServer, key};
            case RemoteComputerKind::PlotPersonal: return {Destination::PlotPersonal, key};
            case RemoteComputerKind::Academic: return {Destination::Academic, key};
            case RemoteComputerKind::SocialSecurity: return {Destination::SocialSecurity, key};
            case RemoteComputerKind::Criminal: return {Destination::Criminal, key};
            case RemoteComputerKind::Mainframe: return {Destination::Mainframe, key};
            case RemoteComputerKind::StockMarket: return {Destination::StockMarket, key};
            case RemoteComputerKind::CompanyInternal:
            case RemoteComputerKind::LanMainServer: return {Destination::CompanyInternal, key};
            }
        }
        return unavailable;
    };
    const auto publicService = [&]() -> DialSite {
        std::optional<PublicServiceKind> kind;
        try {
            kind = publicServiceKind(*_shared->content, *model, address);
        } catch (const std::exception &) {
            throw DialSiteError("Public service selection failed");
        }
        if (!kind) return unavailable;
        const auto key = publicServiceKey(*kind);
        switch (*kind) {
        case PublicServiceKind::InterNic: return {Destination::InterNic, key};
        case PublicServiceKind::Protovision: return {Destination::Protovision, key};
        case PublicServiceKind::Bank: return {Destination::BankPublic, key};
        case PublicServiceKind::StockMarket: return {Destination::StockMarket, key};
        case PublicServiceKind::PlotPersonal: return {Destination::PlotPersonal, key};
        default: return {Destination::PublicService, key};
        }
    };

    const std::array sites{
        address == "127.0.0.1" ? DialSite{Destination::Gateway, "gateway"} : unavailable,
        computer && computer->security.type == 32 ? DialSite{Destination::VoicePhone, "phone"} : unavailable,
        publicServer ? DialSite{Destination::PublicServer, "public-server"} : unavailable,
        remote(),
        publicService(),
    };
    if (std::ranges::none_of(sites, [](const auto &site) { return !site.key.empty(); })) return unavailable;
    std::array<ScriptValue, sites.size()> args;
    for (std::size_t i = 0; i < sites.size(); ++i)
        args[i] = std::string(sites[i].key);

    std::string key;
    try {
        key = _shared->content->invokeView("hacker-elite:desktop-dial-site", "handle", args, {});
    } catch (const std::exception &) {
        throw DialSiteError("Dial site selection failed");
    }
    if (key.empty()) return unavailable;
    const auto chosen = std::ranges::find(sites, key, &DialSite::key);
    if (chosen == sites.end()) throw DialSiteError("Unavailable dial site");
    return *chosen;
}
void Desktop::requireReleasedLink(const LinkRequest &request) const {
    if (!_dispatching || _candidate || !live())
        throw std::runtime_error("Link address requires a live released-row/completion call");
    const auto *links = linksPage();
    if (_expandedActive || !links || !links->accepts(request))
        throw std::runtime_error("Released link changed before publication");
}
Desktop::Connection Desktop::prepareConnection(Destination expected) {
    const auto &model = *_session->state();
    auto candidate = model;
    if (!_dialTarget.empty()) {
        candidate.route.resize(1);
        if (_dialTarget != candidate.route.front())
            candidate.route.push_back(_dialTarget);
    }
    const auto site = dialSite(candidate.route.back());
    const auto kind = site.kind;
    if (expected == Destination::LanMainServer)
        expected = Destination::PublicServer;
    if (kind == Destination::Unavailable || kind != expected)
        throw std::runtime_error("Connection page does not belong to the supported destination");
    candidate.connected = kind != Destination::Gateway;
    candidate.validate(*_shared->content);
    auto change = kind == Destination::Mainframe ? _session->prepareMainframeConnection(candidate.route, *_shared->content)
                                     : _session->prepareConnection(candidate.route, candidate.connected, *_shared->content);
    if (kind == Destination::Mainframe && change.state()) candidate = *change.state();
    candidate.route = change.route();
    candidate.connected = change.connected();
    return {candidate, model.route, _header->prepareLocation(sessionHudLocation(candidate)),
            _map->connectionCaption(candidate.connected), model.connected, std::move(change), site};
}
void Desktop::installConnection(Connection &connection, std::uint32_t now) {
    if (connection.change.outcome() != ConnectionOutcome::Allowed) {
        installConnectionFailure(connection);
        return;
    }
    const auto site = connection.site;
    const auto &content = *_shared->content;
    const auto requested = GameEntry::handle(content, "connect", {"site", std::string(site.key)}, false);
    const auto requireLanding = [&](bool valid) {
        if (!valid) throw std::runtime_error("Unsupported connection landing for " + std::string(site.key));
    };
    constexpr std::string_view legacyPolicy = "hacker-elite:high-security-entry";
    const auto &views = content.views();
    const auto policy = views.find(legacyPolicy);
    const bool legacyChallenges = site.kind == Destination::Mainframe &&
        views.find(GameEntry::target)->second == GameEntry::target && policy != views.end() && policy->second != legacyPolicy;

    struct Landing {
        std::string adapter, operation, audio;
    };
    std::optional<Landing> landing;
    const std::array<ScriptValue, 3> input{std::string(site.key), requested, legacyChallenges};
    auto policyView = content.activateView("hacker-elite:remote-landing", {
        {"present", {ScriptKind::String, ScriptKind::String, ScriptKind::String}, ScriptKind::Nil,
         [&](std::span<const ScriptValue> args) -> ScriptValue {
            if (landing) throw std::runtime_error("Connection requires exactly one landing");
            landing = Landing{std::get<std::string>(args[0]), std::get<std::string>(args[1]), std::get<std::string>(args[2])};
            return {};
        }},
    });
    const auto result = std::get<std::string>(policyView->invoke("handle", input));
    requireLanding(result.empty() && landing.has_value());

    const auto &[adapter, operation, audio] = *landing;
    const auto prepareAudio = [&] {
        const std::array<ScriptValue, 2> args{std::string(site.key), audio};
        const auto status = content.invokeView("hacker-elite:remote-landing-audio", "handle", args,
                                               {ViewAudio::cache(_sounds)});
        if (!status.empty()) throw std::runtime_error("Remote landing audio must return an empty string");
        _sounds.preparePublication();
    };
    if (adapter == "timed-form") {
        requireLanding(connection.candidate.connected);
        prepareAudio();
        installTimedRemoteForm(connection, operation);
    } else if (adapter == "password") {
        requireLanding((site.kind == Destination::Protovision || site.kind == Destination::PlotPersonal) &&
                       operation == std::string(site.key) + ".password");
        prepareAudio();
        installPasswordScreen(now, PreparedConnection{connection}, operation);
    } else if (adapter == "public-service") {
        const auto kind = publicServiceKind(*_shared->content, connection.candidate, connection.candidate.route.back());
        const bool admitted = site.kind == Destination::BankPublic || site.kind == Destination::InterNic ||
                              site.kind == Destination::StockMarket || site.kind == Destination::PublicService;
        const auto form = admitted && kind && publicServiceKey(*kind) == site.key
            ? PublicServicePage::connectionLanding(*kind, operation) : std::nullopt;
        requireLanding(form.has_value());
        prepareAudio();
        installPublicService(now, {.entry = form->entry, .operation = form->operation, .transition = &connection});
    } else if (adapter == "links") {
        requireLanding(site.kind == Destination::Gateway && operation == LinkSource::saved);
        prepareAudio();
        installPublic(GatewayLinks{operation}, now, &connection);
    } else if (adapter == "public-server") {
        requireLanding(site.kind == Destination::PublicServer &&
                       (operation == PublicServerForm::about || operation == PublicServerForm::menu));
        prepareAudio();
        installPublic(PublicServerForm::Route{operation}, now, &connection);
    } else if (adapter == "challenges") {
        requireLanding(site.kind == Destination::Mainframe &&
                       (operation == "mainframe.challenges" || operation == "challenges"));
        HighSecurityPage::FormRoute route = operation == "challenges"
            ? HighSecurityPage::FormRoute{HighSecurityPage::ChallengeEntry::Connection}
            : HighSecurityPage::FormRoute{std::string_view(operation)};
        prepareAudio();
        installHighSecurity(now, HighSecurityPage::Kind::Parent, PreparedConnection{connection}, route);
    } else if (adapter == "computer") {
        constexpr std::array loginSites{Destination::InternalServices, Destination::CompanyInternal, Destination::TestMachine,
                                       Destination::FileServer, Destination::Academic, Destination::SocialSecurity,
                                       Destination::Criminal};
        requireLanding(std::ranges::find(loginSites, site.kind) != loginSites.end());
        auto screen = RemoteComputerPage::Screen::connect(*_shared->content, *_session, connection.candidate, operation);
        prepareAudio();
        installComputer(now, std::move(screen), &connection);
    } else {
        requireLanding(false);
    }
}
Desktop::ActiveRemotePage::ActiveRemotePage() = default;
Desktop::ActiveRemotePage::~ActiveRemotePage() = default;
void Desktop::ActiveRemotePage::reset() { _page.emplace<std::monostate>(); }
Desktop::HostedForm *Desktop::ActiveRemotePage::registration() const {
    auto *form = get<HostedForm>();
    return form && form->registration ? form : nullptr;
}
Desktop::HostedForm *Desktop::ActiveRemotePage::bankMenu() const {
    auto *form = get<HostedForm>();
    return form && form->bank ? form : nullptr;
}
std::string_view Desktop::ActiveRemotePage::kind() const {
    return std::visit([](const auto &page) -> std::string_view {
        using Page = std::remove_cvref_t<decltype(*pageTarget(page))>;
        if constexpr (std::is_same_v<Page, RemoteView>) {
            if (page->consoleView()) return "console";
            return page->fileView() ? "file-server" : "remote-view";
        } else if constexpr (std::is_same_v<Page, StockMarketPage>) return "stock-market";
        else if constexpr (std::is_same_v<Page, DialogForm>) return "bank-transfer";
        else if constexpr (std::is_same_v<Page, HighSecurityPage>) return "challenges";
        else if constexpr (std::is_same_v<Page, PasswordScreenPage>) return "password";
        else if constexpr (std::is_same_v<Page, VoiceAnalysisPage>) return "voice-analysis";
        else if constexpr (std::is_same_v<Page, TimedRemoteForm>) return "timed-form";
        else if constexpr (std::is_same_v<Page, RemoteComputerPage>) return "remote-computer";
        else if constexpr (std::is_same_v<Page, PublicServicePage>) return page->isContact() ? "company-contacts" : "public-service";
        else if constexpr (std::is_same_v<Page, FilteredList>) return "links";
        else if constexpr (std::is_same_v<Page, SnapshotForm>) return "bank-account";
        else if constexpr (std::is_same_v<Page, HostedForm>) {
            if (page->registration) return "account-registration";
            if (page->bank) return "bank-menu";
            return "gateway-form";
        }
        else if constexpr (std::is_same_v<Page, PublicServerForm>) return "public-form";
        else {
            static_assert(std::is_same_v<Page, std::monostate>);
            return "";
        }
    }, _page);
}
std::array<std::string_view, 2> Desktop::ActiveRemotePage::tutorialFacts() const {
    return std::visit([](const auto &entry) -> std::array<std::string_view, 2> {
        const auto &page = *pageTarget(entry);
        using Page = std::remove_cvref_t<decltype(page)>;
        if constexpr (std::is_same_v<Page, std::monostate>) {
            return {};
        } else {
            const auto route = operation(page);
            if constexpr (std::is_same_v<Page, PublicServerForm>) return {route, ""};
            else if constexpr (std::is_same_v<Page, HostedForm>)
                return {route, tutorialRemotePageTag(page.form.observation())};
            else if constexpr (std::is_same_v<Page, FilteredList>)
                return {route, tutorialRemotePageTag(page.form().observation)};
            else if constexpr (std::is_same_v<Page, TimedRemoteForm>) return {route, page.observation()};
            else return {route, tutorialRemotePageTag(page.observation())};
        }
    }, _page);
}

std::optional<Desktop::PageReload> Desktop::ActiveRemotePage::reloadTarget(Desktop &desktop) const {
    return std::visit([&](const auto &entry) -> std::optional<PageReload> {
        auto *page = pageTarget(entry);
        using Page = std::remove_cvref_t<decltype(*page)>;
        if constexpr (std::is_same_v<Page, std::monostate>) {
            return {};
        } else if constexpr (std::is_same_v<Page, RemoteView>) {
            return PageReload{*page, page->routeName(), [&desktop, page](const ContentSet &candidate) {
                desktop.installRemoteView({.destination = page->destination(), .reload = RemoteReload{*page, candidate},
                                           .map = ExpandedMapHandoff::Keep});
            }};
        } else if constexpr (std::is_same_v<Page, FilteredList>) {
            return PageReload{*page, page->form().operation, [&desktop, page](const ContentSet &candidate) {
                desktop.reloadLinks(*page, candidate);
            }};
        } else {
            if constexpr (std::is_same_v<Page, SnapshotForm> || std::is_same_v<Page, DialogForm>) {
                if (!desktop.bankAvailable()) return {};
            }
            const auto route = [&] {
                if constexpr (std::is_same_v<Page, PublicServicePage>) return page->reloadRouteName();
                else return operation(*page);
            }();
            if (route.empty()) return {};
            return PageReload{*page, route, [&desktop, page, route](const ContentSet &candidate) {
                if (!desktop._challengeChildAdapter.empty()) {
                    const auto target = GameEntry::lookup(candidate, route);
                    if (target.target.empty())
                        throw std::runtime_error("The requested view is no longer registered");
                    if (target.adapter != desktop._challengeChildAdapter)
                        throw std::runtime_error("High-security child operation does not match its adapter");
                }
                page->reload(candidate, desktop._now);
            }};
        }
    }, _page);
}
std::vector<std::shared_ptr<Button>> Desktop::ActiveRemotePage::registrations() const {
    if (const auto *page = presentation<const PanePresentation>(_page))
        return page->registrations();
    return {};
}
bool Desktop::ActiveRemotePage::animating() const {
    const auto *page = presentation<const PanePresentation>(_page);
    return page && page->animating();
}
bool Desktop::ActiveRemotePage::redrawsOnDemand(std::uint32_t now) const {
    const auto *page = presentation<const PanePresentation>(_page);
    return page && (dynamic_cast<const OnDemandPanePresentation *>(page) || page->presentationWakeDelay(now));
}
std::optional<int> Desktop::ActiveRemotePage::nextWakeDelay(std::uint32_t now) const {
    if (const auto *page = presentation<const PanePresentation>(_page)) return page->presentationWakeDelay(now);
    return {};
}
bool Desktop::ActiveRemotePage::takeRedrawRequest() {
    auto *page = presentation<PanePresentation>(_page);
    return page && page->takeRedrawRequest();
}
std::vector<SoundCommand> Desktop::ActiveRemotePage::takeSoundCommands() {
    if (auto *page = presentation<PanePresentation>(_page))
        return page->takeSoundCommands();
    return {};
}
void Desktop::ActiveRemotePage::update(std::uint32_t now) {
    if (get<FilteredList>()) return;
    std::visit([now](const auto &page) {
        if constexpr (requires { pageTarget(page)->update(now); })
            pageTarget(page)->update(now);
        else if constexpr (requires { pageTarget(page)->update(); })
            pageTarget(page)->update();
    }, _page);
}
void Desktop::ActiveRemotePage::dispatchPresentationTimers(std::uint32_t now) {
    std::visit([now](const auto &page) {
        if constexpr (requires { pageTarget(page)->dispatchPresentationTimers(now); })
            pageTarget(page)->dispatchPresentationTimers(now);
    }, _page);
}
namespace {
constexpr auto remotePageInputTarget = "hacker-elite:desktop-remote-page-input";
}

Desktop::ActiveRemotePage::EventResult Desktop::ActiveRemotePage::earlyEvent(Desktop &desktop, const SDL_Event &event,
                                                                           std::uint32_t now) {
    auto &policy = desktop._inputRouting.remotePage;
    if (!policy) return EventResult::Unhandled;

    auto *bank = bankMenu();
    auto *service = get<PublicServicePage>();
    const bool contact = service && service->isContact();
    auto *page = dynamic_cast<RemotePageInput *>(presentation<PanePresentation>(_page));
    if (!bank && !contact && !page) return EventResult::Unhandled;

    std::string adapter = "page";
    if (bank) adapter = "bank-menu";
    else if (contact) adapter = "company-contacts";
    else if (const auto *view = get<RemoteView>(); view && view->editableForm()) adapter = "editable-page";

    bool refresh;
    try {
        const std::array<ScriptValue, 2> args{
            std::move(adapter), std::string(event.type == SDL_EVENT_KEY_DOWN ? "key-down" : "other"),
        };
        const auto route = std::get<std::string>(policy->invoke("route", args));
        if (route.empty()) return EventResult::Unhandled;
        if (route != "deliver" && route != "deliver-refresh")
            throw std::runtime_error("Unknown Desktop remote page input route");
        refresh = route == "deliver-refresh";
    } catch (const std::exception &error) {
        policy.reset();
        desktop.record(remotePageInputTarget, error.what());
        desktop._viewFailure = true;
        return EventResult::Unhandled;
    }

    const auto accepted = refresh ? EventResult::HandledWithTaskRefresh : EventResult::Handled;
    if (bank) return bank->bankKey(event) ? accepted : EventResult::Unhandled;
    if (contact) return service->event(event, now) ? accepted : EventResult::Unhandled;
    return page->event(event, now) ? accepted : EventResult::Unhandled;
}
bool Desktop::ActiveRemotePage::formEvent(Desktop &desktop, const SDL_Event &event, std::uint32_t now, bool enter) {
    const auto deliver = [&]<class Page>(FormInput owner, std::string_view operation, Page &page) {
        switch (desktop.selectFormDelivery(owner, operation, enter)) {
        case FormDelivery::Controls: return false;
        case FormDelivery::Ignore: return true;
        case FormDelivery::Form: break;
        }
        if constexpr (std::is_same_v<Page, SnapshotForm>)
            return page.event(event);
        else if constexpr (requires { page.event(event, now); })
            page.event(event, now);
        else
            page.event(event);
        return true;
    };
    if (auto *links = get<FilteredList>())
        return deliver(FormInput::Links, links->form().operation, *links);
    if (auto *computer = get<RemoteComputerPage>())
        return deliver(FormInput::Computer, computer->routeName(), *computer);
    if (auto *quotes = get<StockMarketPage>())
        return deliver(FormInput::Quotes, StockMarketPage::operation, *quotes);
    if (auto *account = get<SnapshotForm>())
        return deliver(FormInput::BankAccount, account->operation(), *account);
    if (auto *form = registration())
        return deliver(FormInput::Registration, form->form.operation(), *form);
    if (auto *page = get<PublicServerForm>(); page && page->input())
        return deliver(FormInput::PublicEditor, page->routeName(), *page);
    return false;
}
void Desktop::ActiveRemotePage::draw() {
    if (auto *page = presentation<PanePresentation>(_page))
        page->draw();
}
void Desktop::clearRemote() {
    _challengeChildAdapter = {};
    if (publicService())
        _remotePage.reset();
    if (_lanNavigation && !_lanNavigation->currentLan()) _lanNavigation.reset();
    if (_remotePage)
        _remotePage.reset();
    _bankAccess.reset();
    _bankCustomer.reset();
}
PublicServicePage::AdministrationAccess Desktop::serviceAdministrationAccess(const SessionAuthentication *pending) {
    const auto *principal=pending?&pending->principal():_session->remotePrincipal();
    if (!principal || (destination()!=Destination::InterNic && destination()!=Destination::BankPublic))
        throw std::logic_error("Public administration requires an authenticated principal");
    return {.principal=*principal,.logsPermitted=pending?_session->permitsRemote(*pending,RemoteOperation::ReadLogs):
                                _session->permitsRemote(RemoteOperation::ReadLogs),
            .recordsPermitted=destination()==Destination::BankPublic && (pending?_session->permitsRemote(*pending,RemoteOperation::ReadRecords):
                                                     _session->permitsRemote(RemoteOperation::ReadRecords))};
}
void Desktop::installPasswordScreen(std::uint32_t now, PasswordSource source, std::string_view operation) {
    prepareNavigationPublication();
    const auto *prepared = std::get_if<PreparedConnection>(&source);
    auto *connection = prepared ? &prepared->connection : nullptr;
    const auto *preparedLan = std::get_if<PreparedLanPassword>(&source);
    auto *activeService = publicService();
    auto *service = preparedLan ? &preparedLan->service : activeService;
    auto *highSecurity = _remotePage.get<HighSecurityPage>();
    const bool protectedChild = highSecurity && highSecurity->kind() == HighSecurityPage::Kind::Parent &&
        _session->usesScopedChallengePassword();
    const bool logServer = std::holds_alternative<CurrentRemotePage>(source) && service && service->currentLan() &&
        _session->lanLogServerPage();
    const bool lanPassword = !connection && (preparedLan || logServer || _session->lanPasswordNode()) &&
        ((service && service->currentLan()) || (_lanNavigation && _lanNavigation->currentLan()));
    const bool standalone = service &&
        ((service->kind() == PublicServiceKind::InterNic && !service->isWelcome() && !service->isAdministration()) ||
         (service->kind() == PublicServiceKind::Introversion && service->isWelcome()));
    if (!live() || (!connection && !protectedChild && !lanPassword && !standalone))
        throw std::logic_error("Password entry requires its current menu or authentication parent");
    using SourceControls = RemotePageReplacement::SourceControls;
    RemotePageReplacement replacement(*this, operation.empty() ? "remote-password" : operation,
                                      lanPassword && activeService ? SourceControls::Keep : SourceControls::Replace);
    using Source = PasswordScreenPage::Source;
    const auto *snapshot = _session->state();
    PasswordScreenPage::Entry entry = Source::Current;
    if (connection) {
        snapshot = &connection->candidate;
        entry = Source::Direct;
    } else if (preparedLan) {
        snapshot = &preparedLan->snapshot;
        entry.emplace<PasswordScreenPage::PreparedModem>(preparedLan->modem);
    } else if (logServer) {
        entry = Source::LanLogServer;
    }
    auto next = std::make_unique<PasswordScreenPage>(*_renderer, *_shared, _buttons, _messages, *_session,
        *snapshot, now, entry, [this](std::string_view route) { return selectedView(route); }, operation);
    next->draw();
    replacement.layerPage(*next);
    if (connection) {
        replacement.commitConnection(*connection);
        _header->publishLocation(std::move(connection->location));
        _map->publishConnectionCaption(std::move(connection->mapCaption));
    } else if (preparedLan) {
        preparedLan->publish();
    } else if (logServer && !_session->beginLanLogServerPassword()) {
        throw std::logic_error("LAN log-server challenge became stale");
    }
    if (lanPassword) {
        if (activeService) _lanNavigation = _remotePage.take<PublicServicePage>();
        if (!preparedLan) _lanNavigation->parkLan(true);
    }
    clearRemote();
    _remotePage.install(std::move(next)).start();
    replacement.commit(connection ? "connection" : "navigation");
}
void Desktop::installGatewayDialog(const std::string &operation, std::shared_ptr<const ContentSet> views) {
    const auto &state = *_session->state();
    if (state.connected)
        throw std::runtime_error("Gateway dialogs require a disconnected session");
    if (operation.empty() || operation.size() > 128)
        throw std::runtime_error("Invalid gateway destination");

    prepareNavigationPublication();
    RemotePageReplacement replacement(*this, operation);
    auto next = prepareHostedForm({operation, state.route.front(), {}, {}, _now}, std::move(views));
    replacement.layerPage(*next);
    replacement.publish(std::move(next));
}

void Desktop::installLinks(std::string_view source, bool launchTutorial, std::shared_ptr<const ContentSet> views) {
    if (linksPage())
        throw std::runtime_error("Links is already active");

    auto map = ExpandedMapHandoff::Select;
    if (_expandedActive) {
        const auto &content = views ? *views : *_shared->content;
        const std::array<ScriptValue, 2> facts{std::string(source), launchTutorial};
        const auto target = selectGatewayPolicy(content, "hacker-elite:gateway-links-map-policy", facts,
                                                "Gateway Links map handoff policy is unavailable");
        const auto choice = content.invokeView(target, "handle", std::span(facts).first<1>(), {});
        if (choice != "keep" && choice != "collapse")
            throw std::runtime_error(launchTutorial ? "Invalid Gateway Tutorial map handoff"
                                                   : "Invalid gateway notice map handoff");
        map = choice == "keep" ? ExpandedMapHandoff::Keep : ExpandedMapHandoff::Collapse;
    }

    prepareNavigationPublication();
    RemotePageReplacement replacement(*this, LinkSource::saved, RemotePageReplacement::SourceControls::Replace, map);
    auto next = prepareLinks(*_session->state(), LinkSource::saved, nullptr, nullptr, std::move(views));
    replacement.layerPage(*next);
    if (launchTutorial) startTutorial(_now);
    replacement.publish(std::move(next));
}

void Desktop::installPublicService(std::uint32_t now) {
    installPublicService(now, {});
}
void Desktop::installPublicService(std::uint32_t now, PublicServiceLanding landing) {
    prepareNavigationPublication();
    const auto *connect = std::get_if<Connection *>(&landing.transition);
    auto *connection = connect ? *connect : nullptr;
    const auto *authenticate = std::get_if<SessionAuthentication *>(&landing.transition);
    auto *authentication = authenticate ? *authenticate : nullptr;
    const auto *finish = std::get_if<SessionHighSecurityChange *>(&landing.transition);
    auto *securityChange = finish ? *finish : nullptr;
    const auto *cancel = std::get_if<SessionPersonalMailCancel *>(&landing.transition);
    auto *mailCancel = cancel ? *cancel : nullptr;
    const auto *discovery = std::get_if<SessionLinkDiscovery *>(&landing.transition);
    auto *link = discovery ? *discovery : nullptr;

    const auto *links = linksPage();
    auto *service = publicService();
    const bool stockInformation = landing.entry == PublicServicePage::Entry::Welcome && service &&
        service->kind() == PublicServiceKind::StockMarket && !service->isWelcome() && !service->isAdministration();
    const bool contactLanding = landing.entry == PublicServicePage::Entry::Contact && service &&
        !service->isAdministration() &&
        (service->isContact() ? link && landing.contact.has_value() :
            (service->kind() == PublicServiceKind::Bank && !service->isWelcome()) ||
            (service->kind() == PublicServiceKind::Company && service->isWelcome()));
    if (landing.entry == PublicServicePage::Entry::Contact && !contactLanding)
        throw std::logic_error("Company contact publication requires its current source");
    const auto *passwordScreen = _remotePage.get<PasswordScreenPage>();
    const auto *highSecurity = _remotePage.get<HighSecurityPage>();
    const bool fromAuthentication = passwordScreen || highSecurity;
    const auto *view = _remotePage.get<RemoteView>();
    const bool fromRecords = view && view->destination() == RemoteRoute{RemoteOperation::ReadRecords} &&
                             destination() == Destination::BankPublic;
    if (!live() ||
        (!connection && !stockInformation && !contactLanding && !fromAuthentication &&
         !(view && view->logView()) && !fromRecords && !_remotePage.registration() &&
         !(view && view->fileView() && landing.topic && destination() == Destination::PlotPersonal) &&
         !(links && links->form().operation==LinkSource::directory) &&
         (!service || (!service->isContact() && !service->isWelcome() && !service->isAdministration() && !landing.topic)) &&
         !(_bankCustomer && bankAvailable())))
        throw std::logic_error("Public service publication requires its current source page");
    using SourceControls = RemotePageReplacement::SourceControls;
    const auto source = (passwordScreen && authentication) || (highSecurity && securityChange)
        ? SourceControls::Keep : SourceControls::Replace;
    RemotePageReplacement replacement(*this, landing.operation.empty() ? "public-service" : landing.operation,
                                      source, landing.map);
    const auto *snapshot = _session->state();
    if (connection)
        snapshot = &connection->candidate;
    else if (securityChange)
        snapshot = &securityChange->state();
    else if (mailCancel)
        snapshot = &mailCancel->state();
    else if (link)
        snapshot = &link->state();

    auto next = std::make_unique<PublicServicePage>(*_renderer, *_shared, _buttons, _messages, *_session, *snapshot,
                                                    now, landing.entry, std::move(landing.administration),
                                                    std::move(landing.topic),
                                                    [this](std::string_view operation) { return selectedView(operation); },
                                                    landing.operation, std::move(landing.contact),
                                                    _toolbar->ownsLanView(snapshot->gateway.upgrades));
    next->draw();
    replacement.layerPage(*next);
    if (connection) {
        replacement.commitConnection(*connection);
        _header->publishLocation(std::move(connection->location));
        _map->publishConnectionCaption(std::move(connection->mapCaption));
    }
    if (authentication) {
        const auto *password = _remotePage.get<PasswordScreenPage>();
        if (!password || !password->current())
            throw std::runtime_error("Password source retired during destination preparation");
        _session->commitAuthentication(*authentication);
    } else if(securityChange) _session->commitHighSecurity(*securityChange);
    if (mailCancel) _session->commitPersonalMailCancel(*mailCancel);
    if (link) _session->commitLinkDiscovery(*link, *_shared->content);
    replacement.publish(std::move(next), connection ? "connection" : "navigation");
}
void Desktop::reloadLinks(FilteredList &previous, const ContentSet &candidate) {
    const auto &operation = previous.form().operation;
    const bool focus = previous.filterFocused();
    ButtonManager::Replacement replacement(_buttons, previous.registrations());
    auto next = prepareLinks(*_session->state(), operation, &candidate, &previous);
    auto &list = _remotePage.install(std::move(next));
    list.start();
    replacement.commit();
    if (focus) list.focusFilter();
    remotePagePublished("reload");
}
void Desktop::installRemoteLinks(std::string_view operation) {
    prepareNavigationPublication();
    const auto *menu = _remotePage.get<RemoteView>();
    auto *service = publicService();
    const bool directory = service && service->kind() == PublicServiceKind::InterNic &&
        !service->isWelcome() && !service->isAdministration();
    const bool company = menu && menu->destination() == RemoteRoute{RemoteMenu::Main} &&
        destination() == Destination::CompanyInternal;
    if (!live() || (!directory && !company))
        throw std::logic_error("Remote Links requires its current menu");
    const auto expected = directory ? LinkSource::directory : LinkSource::company;
    if (operation.empty()) operation = expected;
    if (operation != expected) throw std::logic_error("Remote Links operation does not match its current menu");

    auto map = ExpandedMapHandoff::Select;
    if (_expandedActive) {
        const std::array<ScriptValue, 2> facts{std::string(operation), std::string("open")};
        const auto choice = _shared->content->invokeView("hacker-elite:remote-links-map-handoff", "handle", facts, {});
        if (choice != "keep" && choice != "collapse")
            throw std::runtime_error("Invalid remote Links map handoff");
        map = choice == "keep" ? ExpandedMapHandoff::Keep : ExpandedMapHandoff::Collapse;
    }

    RemotePageReplacement replacement(*this, operation, RemotePageReplacement::SourceControls::Replace, map);
    auto next = prepareLinks(*_session->state(), operation);
    replacement.layerPage(*next);
    replacement.publish(std::move(next));
}
const SessionAuthentication *Desktop::RemoteLogin::grant() const {
    if (const auto *finish = std::get_if<PendingHighSecurityChange>(&source))
        return finish->change.authentication();
    return std::get<SessionAuthentication *>(source);
}
void Desktop::RemoteLogin::commit(GameSession &session) const {
    if (const auto *finish = std::get_if<PendingHighSecurityChange>(&source))
        session.commitHighSecurity(finish->change);
    else if (auto *login = std::get<SessionAuthentication *>(source))
        session.commitAuthentication(*login);
}
void Desktop::installComputerMenu(RemoteMenu menu, RemoteLogin login, ExpandedMapHandoff map) {
    const auto kind = connectedRemoteComputerKind(*_shared->content, *_session, *_session->state());
    if (!kind) throw std::logic_error("Missing remote computer");
    const std::array<ScriptValue, 2> inputs{remoteSiteName(*kind), menu == RemoteMenu::Administration};
    auto policy = _shared->content->activateView("hacker-elite:remote-menu-route");
    auto operation = std::get<std::string>(policy->invoke("handle", inputs));
    if (operation.empty() || operation.size() > 128 || operation.find('\0') != operation.npos)
        throw std::runtime_error("Invalid remote menu operation");
    installRemoteView({.destination = menu, .login = login, .branch = {std::move(operation), {}}, .map = map});
}
void Desktop::installComputer(std::uint32_t now, std::string_view operation) {
    if (!live()) throw std::logic_error("Remote login requires an active session");
    auto screen = RemoteComputerPage::Screen::login(*_shared->content, *_session, *_session->state());
    if (!operation.empty()) screen.operation = operation;
    installComputer(now, std::move(screen), nullptr);
}

void Desktop::installComputer(std::uint32_t now, RemoteComputerPage::Screen screen, Connection *connection) {
    prepareNavigationPublication();
    auto *menu = computer();
    auto *service = publicService();
    auto *highSecurity = _remotePage.get<HighSecurityPage>();
    const bool fromWelcome = menu && menu->isWelcome();
    const bool fromPublicLogin = service && !service->isWelcome() &&
        (service->kind() == PublicServiceKind::Bank || service->kind() == PublicServiceKind::StockMarket);
    if (!live() || (!connection && !highSecurity && !fromWelcome && !fromPublicLogin))
        throw std::logic_error("Remote login requires a connection, welcome page or challenge");
    using SourceControls = RemotePageReplacement::SourceControls;
    RemotePageReplacement replacement(*this, screen.operation,
                                      highSecurity ? SourceControls::Keep : SourceControls::Replace);
    const auto *snapshot = connection ? &connection->candidate : _session->state();
    const auto *views = selectedView(screen.operation);
    auto next = std::make_unique<RemoteComputerPage>(*_renderer, *_shared, _buttons, _messages, *_session,
                                                     *snapshot, now, std::move(screen), views);
    next->draw();
    replacement.layerPage(*next);
    if (connection) {
        replacement.commitConnection(*connection);
        _header->publishLocation(std::move(connection->location));
        _map->publishConnectionCaption(std::move(connection->mapCaption));
    }
    clearRemote();
    _remotePage.install(std::move(next)).start();
    replacement.commit(connection ? "connection" : "navigation");
}
void Desktop::installHighSecurity(std::uint32_t now, HighSecurityPage::Kind kind, HighSecuritySource source,
                                  HighSecurityPage::FormRoute formRoute, ExpandedMapHandoff map) {
    prepareNavigationPublication();
    const auto *prepared = std::get_if<PreparedConnection>(&source);
    auto *connection = prepared ? &prepared->connection : nullptr;
    const auto *pending = std::get_if<PendingHighSecurityChange>(&source);
    const bool fromAuthentication = _remotePage.get<HighSecurityPage>() ||
        _remotePage.get<PasswordScreenPage>() || _remotePage.get<VoiceAnalysisPage>();
    const auto *view = _remotePage.get<RemoteView>();
    const bool fromMenu = view && view->destination() == RemoteRoute{RemoteMenu::Main} &&
        kind == HighSecurityPage::Kind::AdministrationCypher;
    if (!live() || (!connection && !fromAuthentication && !computer() && !publicService() && !fromMenu))
        throw std::logic_error("High-security publication requires its source page");
    using SourceControls = RemotePageReplacement::SourceControls;
    const auto *operation = std::get_if<std::string_view>(&formRoute);
    RemotePageReplacement replacement(*this, operation ? *operation : "remote-high-security",
                                      connection ? SourceControls::Replace : SourceControls::Keep, map);
    const auto *snapshot = _session->state();
    if (connection)
        snapshot = &connection->candidate;
    else if (pending)
        snapshot = &pending->change.state();

    auto next = std::make_unique<HighSecurityPage>(*_renderer, *_shared, _buttons, _messages, *_session,
                                                   *snapshot, kind, now, static_cast<std::uint32_t>(SDL_GetTicksNS()),
                                                   CypherGrid::Clock{}, [this](std::string_view route) { return selectedView(route); },
                                                   formRoute);
    next->draw();
    replacement.layerPage(*next);
    if (connection) {
        replacement.commitConnection(*connection);
        _header->publishLocation(std::move(connection->location));
        _map->publishConnectionCaption(std::move(connection->mapCaption));
    } else if (pending) {
        _session->commitHighSecurity(pending->change);
    }
    if (auto *service = publicService(); service && service->kind() == PublicServiceKind::LanRouter &&
        (_session->lanMainServerPage() || _session->lanAuthenticationPage())) {
        service->parkLan();
        _lanNavigation = _remotePage.take<PublicServicePage>();
    }
    replacement.publish(std::move(next), connection ? "connection" : "navigation");
}
void Desktop::installVoiceAnalysis(std::uint32_t now, std::string_view operation) {
    prepareNavigationPublication();
    auto *highSecurity = _remotePage.get<HighSecurityPage>();
    if(!live() || !highSecurity || highSecurity->kind()!=HighSecurityPage::Kind::Parent ||
        (destination()!=Destination::BankPublic && destination()!=Destination::Mainframe && !_session->lanMainServerPage()))
        throw std::logic_error("Voice entry requires its current parent");
    ButtonManager::Replacement replacement(_buttons,{});
    auto next = std::make_unique<VoiceAnalysisPage>(*_renderer, *_shared, _buttons, _messages, *_session,
        *_session->state(), now, static_cast<std::uint32_t>(SDL_GetTicksNS()), VoiceAnalyserClock{},
        [this](std::string_view route) { return selectedView(route); }, operation);
    next->draw();
    clearRemote();
    _remotePage.install(std::move(next)).start();
    commitRemotePage(replacement);
}
void Desktop::resumeLanAfterAuthentication() {
    clearRemote();
    _remotePage.install(std::move(_lanNavigation)).resumeLanAfterAuthentication();
    _buttons.resetInteraction();
    remotePagePublished("lan-resume");
}
HighSecurityPage *Desktop::currentCypher() {
    auto *highSecurity = _remotePage.get<HighSecurityPage>();
    return live() && highSecurity && highSecurity->kind()!=HighSecurityPage::Kind::Parent &&
        highSecurity->presentation()->active()?highSecurity:nullptr;
}
void Desktop::installTimedRemoteForm(Connection &connection, std::string_view operation) {
    if (!live()) throw std::logic_error("Timed form publication requires a live Desktop");
    const auto *selected = selectedView(operation);
    const auto &views = selected ? *selected : *_shared->content;
    const auto route = GameEntry::lookup(views, operation);
    if (route.target.empty() || !route.collection.empty() || !route.parent.empty())
        throw std::runtime_error("Timed form requires a registered view without a collection or parent");

    TimedRemoteForm::Inputs inputs;
    if (route.snapshot == PhonePresentation::snapshot) {
        const auto facts = prepareVoicePhone(*_shared->content, connection.candidate, connection.candidate.route.back());
        inputs = PhonePresentation::inputs(facts, static_cast<std::uint32_t>(SDL_GetTicksNS()));
    } else if (!route.snapshot.empty()) {
        throw std::runtime_error("Unsupported timed form snapshot");
    }

    RemotePageReplacement replacement(*this, operation);
    auto binding = TimedFormSession::bind(*_shared, operation, connection.candidate.route.back(), std::move(inputs));
    auto lifetime = TimedFormSession::lifetime(*_session, connection.candidate.route);
    auto next = std::make_unique<TimedRemoteForm>(*_renderer, ViewSource(*_shared, views), _buttons, _messages,
        std::move(binding), std::move(lifetime));
    next->draw();
    replacement.layerPage(*next);
    replacement.commitConnection(connection);
    _header->publishLocation(std::move(connection.location));
    _map->publishConnectionCaption(std::move(connection.mapCaption));
    replacement.publish(std::move(next), "connection");
}

void Desktop::publishSoftwarePurchase(SessionSoftwarePurchase &purchase) {
    auto notifications = prepareWorldPresentation(*purchase.state());
    const auto &upgrades = purchase.state()->gateway.upgrades;
    const auto commit = [&] { _session->commitSoftwarePurchase(purchase, *_shared->content); };
    if (upgrades == _session->state()->gateway.upgrades)
        commit();
    else
        _toolbar->configureUpgrades(upgrades, _now, commit);
    if (notifications) _notifications->publishChange(*notifications);
}
void Desktop::prepareNavigationPublication() {
    if (_candidate)
        throw std::runtime_error("Desktop start must supply a remote page");
    _sounds.preparePublication();
}
void Desktop::installFiles(RemoteLogin login, const RetainedLanMenuChoice *choice, ExpandedMapHandoff map) {
    if (!installRemoteView({.destination = RemoteOperation::ListFiles, .login = login, .retainedChoice = choice, .map = map}))
        throw std::runtime_error("No File Server view registered");
}
void Desktop::installLogs(SessionAuthentication *authentication, const RetainedLanMenuChoice *choice,
                          std::string_view operation, ExpandedMapHandoff map) {
    if (!installRemoteView({.destination = RemoteOperation::ReadLogs, .login = {authentication},
                            .branch = {std::string(operation), {}}, .retainedChoice = choice, .map = map}))
        throw std::runtime_error("No Logs view registered");
}
void Desktop::installRecords(RemoteComputerKind site, std::string_view operation, ExpandedMapHandoff map) {
    auto route = selectDesktopForm(*_shared->content, "hacker-elite:remote-records-route", remoteSiteKey(site), operation);
    RemoteBranch branch{std::move(route), {}};
    if (site == RemoteComputerKind::Academic) branch.recordScanClock = &_academicScanTick;
    if (site == RemoteComputerKind::SocialSecurity) branch.recordScanClock = &_socialScanTick;
    if (!installRemoteView({.destination = RemoteOperation::ReadRecords, .branch = std::move(branch), .map = map}))
        throw std::runtime_error("No record browser registered");
}
void Desktop::installStockQuotes(ExpandedMapHandoff map) {
    prepareNavigationPublication();
    RemotePageReplacement replacement(*this, StockMarketPage::operation, RemotePageReplacement::SourceControls::Replace, map);
    auto next = std::make_unique<StockMarketPage>(*_renderer, *_shared, _buttons, _messages, *_session,
        [this](SessionStockTrade &trade) {
            auto notifications = prepareWorldPresentation(trade.state());
            _session->commitStockTrade(trade, *_shared->content);
            if (notifications) _notifications->publishChange(*notifications);
        }, _now, selectedView(StockMarketPage::operation));
    replacement.layerPage(*next);
    replacement.publish(std::move(next));
}
void Desktop::installAccountRegistration(PublicServiceKind kind, std::string_view operation,
                                         SessionAccountRegistration *change) {
    const bool bank = kind == PublicServiceKind::Bank;
    const bool confirm = change != nullptr;
    const HostedForm::Registration stage{kind, confirm};
    if (operation.empty()) operation = stage.entry();
    if (operation != stage.entry() && !(confirm && operation == stage.confirmation()))
        throw std::runtime_error("Invalid account registration operation");

    prepareNavigationPublication();
    const auto *service = publicService();
    const auto *registration = _remotePage.registration();
    if (!live() || destination() != (bank ? Destination::BankPublic : Destination::StockMarket) ||
        (confirm ? !registration || !registration->current() || registration->registration->confirmed ||
                       registration->registration->kind != kind
                 : !service || service->kind() != kind || service->isContact() || service->isWelcome() ||
                       service->isAdministration()))
        throw std::logic_error("Account registration publication lost its source");
    RemotePageReplacement replacement(*this, operation);
    ViewForm::Model model{std::string(operation), _session->state()->route.back(),
                          {confirm, std::string(bank ? "bank" : "stock")}, {}, _now};
    if (!confirm) model.editors = {{"name"}, {"password", true}, {"confirm", true}};
    const auto *views = confirm ? &registration->form.content() : selectedView(operation);
    auto next = std::make_unique<HostedForm>(*this, views ? *views : *_shared->content, std::move(model),
                                             stage);
    replacement.layerPage(*next);
    if (change) {
        if (bank) _session->commitBankAccountOpening(*change, *_shared->content);
        else _session->commitStockRegistration(*change, *_shared->content);
    }
    replacement.publish(std::move(next));
}
const ContentSet *Desktop::selectedView(std::string_view target) const {
    const auto found = _viewSources.find(target);
    if (found != _viewSources.end() && found->second) return found->second.get();
    if (_bankRouteAdapters.contains(target)) return selectedView(bankCustomerMenu);
    return nullptr;
}

std::shared_ptr<const ContentSet> Desktop::reloadViews() const {
    auto candidate = std::make_shared<const ContentSet>(ContentSet::load(_shared->developmentPacks, &_shared->data));
    if (!_session->usesGameplay(*candidate))
        throw std::runtime_error("Gameplay changed. Relaunch and restore a checkpoint.");
    return candidate;
}

RemoteActions Desktop::remoteActions() {
    return {*_shared->content, _gatewayDefinitions,
        [this](SessionSoftwarePurchase &purchase) { publishSoftwarePurchase(purchase); },
        [this](SessionHardwarePurchase &purchase) {
            auto notifications = prepareWorldPresentation(purchase.state());
            _session->commitHardwarePurchase(purchase, *_shared->content);
            if (notifications) _notifications->publishChange(*notifications);
        },
        [this](SessionGatewayPurchase &purchase) {
            auto notifications = prepareWorldPresentation(purchase.state());
            _session->commitGatewayPurchase(purchase, *_shared->content);
            if (notifications) _notifications->publishChange(*notifications);
        },
        [this](SessionMissionAdmission &admission) {
            auto notifications = prepareWorldPresentation(admission.state());
            _session->commitMissionAdmission(admission);
            if (notifications) _notifications->publishChange(*notifications);
        }};
}

bool Desktop::installRemoteView(RemoteEntry entry) {
    auto &[target, reload, login, transition, branch, choice, map, routeSource] = entry;
    auto *previous = reload ? &reload->page : nullptr;
    const bool menu = std::holds_alternative<RemoteMenu>(target);
    if (previous) {
        if (previous->destination() != target) throw std::logic_error("Cannot reload a different remote page");
        branch = previous->branch();
    }
    if (transition) branch = transition->branch;
    const auto *selection = reload ? &reload->content : selectedView(RemoteView::routeName(target, branch.name));
    if (!selection) selection = routeSource;
    const auto &content = selection ? *selection : *_shared->content;
    auto route = RemoteView::lookup(content, target, branch.name);
    if (branch.namedAdapter && route.adapter != remoteOperationName(std::get<RemoteOperation>(target)))
        throw std::runtime_error("Remote menu destination does not match its adapter");
    if (route.target.empty()) {
        if (menu || branch.open || previous || transition) throw std::runtime_error("The requested view is no longer registered");
        return false;
    }
    if (target == RemoteRoute{RemoteOperation::OpenConsole} && transition)
        throw std::logic_error("Console must open from its current remote menu");
    if (previous && previous->reloadInPlace(content, route, _now)) return true;

    prepareNavigationPublication();
    auto notifications = transition && transition->preview ? prepareWorldPresentation(*transition->preview) : std::nullopt;
    const auto *grant = login.grant();
    const bool pendingAuthentication = grant && (_remotePage.get<HighSecurityPage>() || _remotePage.get<PasswordScreenPage>());
    const auto controls = pendingAuthentication ? RemotePageReplacement::SourceControls::Keep
                                                : RemotePageReplacement::SourceControls::Replace;
    const bool statement = target == RemoteRoute{RemoteOperation::ReadBankStatement};
    if (statement && (!_bankCustomer || !bankAvailable()))
        throw std::logic_error("Statement requires its current bank grant");
    auto customer = statement ? _bankCustomer : nullptr;
    auto access = statement ? _bankAccess : std::nullopt;
    RemotePageReplacement replacement(*this, RemoteView::routeName(target, branch.name), controls, map);
    const ViewSource view(*_shared, content);
    auto next = std::make_unique<RemoteView>(*_renderer, view, _buttons, _messages, *_session, _now,
                                             target, std::move(route), previous, remoteActions(), std::move(branch), grant,
                                             choice);
    if (!previous) replacement.layerPage(*next);
    if (!live()) throw std::logic_error("Session changed before view publication");
    if (grant) login.commit(*_session);
    else if (!previous && next->fileView()) _session->recordFileServerEntry(choice);
    else if (transition && transition->preview) next->publishWorld(*transition->preview, transition->publish);
    else if (transition && transition->publish) transition->publish();
    else next->commitEntry();
    replacement.publish(std::move(next), reload ? "reload" : "navigation");
    if (statement) {
        _bankCustomer = std::move(customer);
        _bankAccess = std::move(access);
    }
    if (reload) _remotePage.get<RemoteView>()->restoreFocus();
    if (notifications) _notifications->publishChange(*notifications);
    return true;
}

bool Desktop::deliverDevelopmentShortcut(Desktop &desktop, const SDL_Event &event, std::uint32_t, bool) {
    if (desktop._shared->developmentPacks.empty() || desktop._messages.visible() ||
        event.type != SDL_EVENT_KEY_DOWN) return false;
    const auto window = SDL_GetWindowID(SDL_GetRenderWindow(desktop._renderer));
    if (!ViewReload::isShortcut(event, window, desktop._inputRouting.reloadKey)) return false;
    return desktop.reloadView(event.key.mod);
}

bool Desktop::reloadView(SDL_Keymod modifiers) {
    auto *formPane = localFormPane();
    const auto pointer = _buttons.pointerPosition();
    const auto taskControl = pointer ? _buttons.findAt(*pointer) : nullptr;
    auto *taskWindow = _taskWindows.layoutOwner(taskControl);

    const auto publish = [&](std::string_view operation, auto apply) {
        auto &accepted = _viewSources[std::string(operation)];
        auto candidate = reloadViews();
        const auto adapter = _bankRouteAdapters.find(operation);
        if (adapter != _bankRouteAdapters.end() && GameEntry::lookup(*candidate, operation).adapter != adapter->second)
            throw std::runtime_error("Bank route adapter changed during reload");
        apply(candidate);
        accepted = std::move(candidate);
        return true;
    };
    const auto reload = [&](auto &page, std::string_view operation) {
        return publish(operation, [&](const auto &candidate) { page.reload(*candidate, _now); });
    };
    const auto pressed = [&](const auto &button) { return _buttons.state(button) == ButtonState::Pressed; };
    const auto ownsPress = [&](const auto &owner) {
        return std::ranges::any_of(owner.registrations(), pressed);
    };

    enum class Registration { Hud, Context, Page };
    struct ReloadTarget {
        std::string_view owner;
        std::function<bool()> ownsPress;
        std::function<bool()> replace;
        bool available = false;
        Registration registration = Registration::Context;
        std::string_view operation{};
        std::string_view snapshot{};
    };
    std::vector<ReloadTarget> targets;
    const auto offer = [&](bool available, ReloadTarget target) {
        target.available = available;
        targets.push_back(std::move(target));
    };
    const auto offerHud = [&](bool available, ReloadTarget target) {
        target.registration = Registration::Hud;
        offer(available, std::move(target));
    };
    const auto offerContext = [&](std::string_view operation, ReloadTarget target, std::string_view snapshot = {}) {
        target.operation = operation;
        target.snapshot = snapshot;
        offer(!operation.empty(), std::move(target));
    };

    struct OfferedReload {
        std::string id;
        const ReloadTarget *target;
    };
    const auto registerTargets = [&](const ContentSet &content) {
        using enum ScriptKind;
        auto visibility = content.activateView("hacker-elite:hud-reload-visibility");
        std::vector<ScriptValue> liveHud;
        std::set<std::string, std::less<>> ids;
        std::set<std::string_view> reservedForContext{"inspection"};
        for (const auto &target : targets) {
            if (target.registration == Registration::Context || target.registration == Registration::Page)
                reservedForContext.emplace(target.owner);
            if (target.registration != Registration::Hud || !target.available) continue;
            const std::array<ScriptValue, 3> args{
                std::string(target.owner), _expandedActive, bool(_layout)};
            const auto eligible = visibility->invoke("eligible", args);
            const auto *visible = std::get_if<bool>(&eligible);
            if (!visible) throw std::runtime_error("Invalid HUD reload visibility result");
            if (*visible) liveHud.push_back(args.front());
        }
        std::map<std::string, std::string, std::less<>> registrations;
        auto registry = content.activateView("hacker-elite:hud-reload-registration", {{
            "register", {String, String}, Nil, [&](auto args) -> ScriptValue {
                const auto &owner = std::get<std::string>(args[0]);
                const auto &id = std::get<std::string>(args[1]);
                if (std::ranges::find(liveHud, args[0]) == liveHud.end())
                    throw std::runtime_error("HUD reload owner is unavailable");
                if (!validContentPackId(id) || reservedForContext.contains(id) ||
                    !ids.insert(id).second || !registrations.emplace(owner, id).second)
                    throw std::runtime_error("Invalid or duplicate HUD reload registration");
                return {};
            }
        }});
        if (!std::holds_alternative<std::monostate>(registry->invoke("register", liveHud)))
            throw std::runtime_error("Unexpected HUD reload registration result");

        auto context = content.activateView("hacker-elite:context-reload-registration");
        auto pageVisibility = content.activateView("hacker-elite:context-page-reload-visibility");
        std::vector<OfferedReload> offered;
        for (const auto &target : targets) {
            if (!target.available) continue;
            if (target.registration == Registration::Hud) {
                if (const auto registered = registrations.find(target.owner); registered != registrations.end())
                    offered.push_back({registered->second, &target});
            } else {
                if (target.registration == Registration::Page) {
                    const std::array<ScriptValue, 3> facts{
                        std::string(target.owner), std::string(target.operation), _expandedActive};
                    const auto eligible = pageVisibility->invoke("eligible", facts);
                    const auto *visible = std::get_if<bool>(&eligible);
                    if (!visible) throw std::runtime_error("Invalid page reload visibility result");
                    if (!*visible) continue;
                }
                const std::array<ScriptValue, 3> args{
                    std::string(target.owner), std::string(target.operation), std::string(target.snapshot)};
                auto result = context->invoke("resolve", args);
                auto *id = std::get_if<std::string>(&result);
                if (!id || (!id->empty() && (!validContentPackId(*id) || !ids.insert(*id).second)))
                    throw std::runtime_error("Invalid or duplicate contextual reload registration");
                if (!id->empty()) offered.push_back({std::move(*id), &target});
            }
        }
        return offered;
    };
    const auto select = [&](const ContentSet &content, const std::vector<OfferedReload> &offered,
                            bool shift, bool control, bool alt) -> const ReloadTarget * {
        std::vector<ScriptValue> args{shift, control, alt};
        for (const auto &entry : offered) args.emplace_back(entry.id);
        const auto selected = content.invokeView(reloadPolicy, "handle", args, {});
        if (selected.empty()) return nullptr;
        const auto entry = std::ranges::find(offered, selected, &OfferedReload::id);
        if (entry == offered.end()) throw std::runtime_error("Selected desktop reload target is unavailable");
        return entry->target;
    };

    offerContext(reloadPolicy, {"layers", [] { return false; }, [&] {
        return publish(reloadPolicy, [&](const auto &candidate) {
            const auto offered = registerTargets(*candidate);
            for (unsigned combination = 0; combination < 8; ++combination)
                select(*candidate, offered, (combination & 1) != 0, (combination & 2) != 0, (combination & 4) != 0);
            auto requests = selectRequestOrders(*candidate);
            auto input = selectInputRouting(*candidate);
            auto frame = selectFramePolicies(*candidate, true);
            auto attachment = selectTaskViewAttachment(*candidate, false);
            validateTaskPresenterPolicies(*candidate);
            auto taskServices = selectTaskViewServices(*candidate, false);
            auto paneRoute = std::make_unique<PaneNavigation>(*candidate, candidate);
            auto errors = selectErrorNoticePolicy(*candidate);
            errors.source = candidate;
            reloadDesktopLayers(*candidate);
            _requests = std::move(requests);
            _framePolicies = std::move(frame);
            _taskAttachment = std::move(attachment);
            _taskViewServices = std::move(taskServices);
            _paneRoute = std::move(paneRoute);
            _errorNoticePolicy = std::move(errors);
            _remotePriorityResult.reset();
            _pendingInputRouting.emplace(std::move(input));
        });
    }});
    offerHud(_quicksaves.composed(), {QuicksaveBar::operation, [&] { return ownsPress(_quicksaves); },
        [&] { return reload(_quicksaves, QuicksaveBar::operation); }});
    offerHud(bool(_cpu), {HudCpu::operation, [&] { return ownsPress(*_cpu); }, [&] {
        return publish(HudCpu::operation, [&](const auto &candidate) {
            auto *tasks = _session->tasks();
            if (!tasks || !tasks->active()) throw std::runtime_error("CPU HUD requires an active task registry");
            auto plan = selectCpuPanelService(*candidate);
            _cpu->reload(ViewSource(*_shared, *candidate), tasks->snapshot(), _now);
            _cpuPanelPlans = std::move(plan);
        });
    }});
    offerHud(bool(_header), {HudHeader::operation, [&] { return ownsPress(*_header); }, [&] {
        return publish(HudHeader::operation, [&](const auto &candidate) {
            _header->reload(*_renderer, ViewSource(*_shared, *candidate), sessionHudHeader(*_session->state()), _now);
        });
    }});
    offerHud(bool(_toolbar), {HudToolbar::operation, [&] { return ownsPress(*_toolbar); }, [&] {
        return publish(HudToolbar::operation, [&](const auto &candidate) {
            const auto &world = *_session->state();
            _toolbar->reload(*_renderer, ViewSource(*_shared, *candidate), _now, world.gateway.upgrades,
                             _session->lanPursuit().hudHighlighted);
        });
    }});
    offerHud(bool(_notifications), {HudNotifications::operation, [&] { return ownsPress(*_notifications); }, [&] {
        return publish(HudNotifications::operation, [&](const auto &candidate) {
            using Replacement = ButtonManager::Replacement;
            Replacement replacement(_buttons, _notifications->registrations());
            auto next = _notifications->prepareReload(*candidate, *_shared->resources, _now);
            next->draw();
            _notifications = std::move(next);
            replacement.commit(Replacement::Interaction::Retain, Replacement::Placement::PreviousLayer);
        });
    }});
    offerHud(bool(_map), {CompactMap::snapshot, [&] { return ownsPress(*_map); }, [&] {
        const auto candidate = reloadViews();
        const auto operation = selectDesktopMapForm(*candidate, "compact", *_session->state());
        _map->reload(*_renderer, ViewSource(*_shared, *candidate), 1024, _now, operation, candidate);
        return true;
    }});
    offerContext(taskWindow ? taskWindow->layoutView() : std::string_view{},
                 {"task", [&] { return pressed(taskControl); }, [&] {
        return publish(taskWindow->layoutView(), [&](const auto &candidate) {
            taskWindow->reload(candidate, _now);
        });
    }});
    offerContext(_software && _software->visible() ? _software->routeName() : std::string_view{},
                 {"launcher", [&] { return ownsPress(*_software); }, [&] {
        return publish(_software->routeName(), [&](const auto &candidate) {
            SoftwareLauncher::reload(_software, ViewSource(*_shared, *candidate), _now);
        });
    }});
    offerContext(_layout ? _layout->operation() : std::string_view{}, {"gateway", [&] { return ownsPress(*_layout); },
        [&] { return reload(*_layout, _layout->operation()); }});
    offerContext(formPane ? formPane->operation() : std::string_view{}, {"pane", [&] { return ownsPress(_localPane); }, [&] {
        reload(*formPane, formPane->operation());
        if (formPane->isComposer()) formPane->synchronizeInput();
        return true;
    }}, formPane ? formPane->snapshot() : std::string_view{});
    offerContext(_expandedActive && _expanded ? _expanded->routeName() : std::string_view{},
                 {"expanded-map", [&] { return ownsPress(*_expanded); }, [&] {
        const auto candidate = reloadViews();
        const auto operation = selectDesktopMapForm(*candidate, "expanded", *_session->state());
        _expanded->reload(candidate, _shared->assets->theme, *_shared->resources, _now, operation);
        return true;
    }});
    const auto offerPage = [&](std::string_view id, const std::optional<PageReload> &page) {
        ReloadTarget target{id, [&ownsPress, &page] { return ownsPress(page->owner); }, [&] {
            return publish(page->operation, [&](const auto &candidate) {
                const auto previous = page->owner.registrations();
                ButtonManager::Replacement layer(_buttons, {});
                page->apply(*candidate);
                layer.commitPreservingLayer(previous);
            });
        }};
        target.registration = Registration::Page;
        if (page) target.operation = page->operation;
        offer(!target.operation.empty(), std::move(target));
    };
    const auto remotePage = _remotePage.reloadTarget(*this);
    std::optional<PageReload> lanPage;
    if (auto *lan = _lanNavigation.get(); lan && !lan->reloadRouteName().empty()) {
        lanPage.emplace(PageReload{*lan, lan->reloadRouteName(), [this, lan](const ContentSet &candidate) {
            lan->reload(candidate, _now);
        }});
    }
    offerPage("page", remotePage);
    offerPage("lan-overlay", lanPage);

    try {
        const auto *accepted = selectedView(reloadPolicy);
        const auto &content = accepted ? *accepted : *_shared->content;
        const auto *target = select(content, registerTargets(content), (modifiers & SDL_KMOD_SHIFT) != 0,
                                    (modifiers & SDL_KMOD_CTRL) != 0, (modifiers & SDL_KMOD_ALT) != 0);
        if (!target) return false;
        if (_reload.pointerDown() && !target->ownsPress()) return false;
        if (!target->replace()) return false;
        _reload.published();
    } catch (const std::exception &error) {
        record("desktop.reload", error.what());
        const auto &catalogs = _shared->content->catalogs();
        _messages.showError(catalogs.lookup(_shared->locale, "hacker-elite:ui.action.failed.title"),
                            catalogs.lookup(_shared->locale, "hacker-elite:desktop.reload.failed"), _now);
    }
    return true;
}

std::unique_ptr<PublicServerForm> Desktop::preparePublic(const PublicNavigation &page, std::uint32_t now) {
    const auto *views = selectedView(page.operation);
    auto accepted = views ? nullptr : _paneRoute->retained;
    if (!views) views = accepted.get();
    auto *images = page.role == PublicServerForm::Role::Page && page.operation == PublicServerForm::menu ? &_menuImages : nullptr;
    auto next = std::make_unique<PublicServerForm>(*_renderer, *_shared, views ? *views : *_shared->content, now,
        PublicServerPageHost{&_buttons, &_messages}, page.operation, images, std::move(accepted), page.role);
    next->draw();
    return next;
}
void Desktop::installPublic(std::variant<PublicNavigation, GatewayLinks> page, std::uint32_t now,
                            Connection *connection) {
    if (!live() || (connection && (_session->state()->connected != connection->connectedBefore ||
                                   _session->state()->route != connection->before)))
        throw std::runtime_error("Connection source changed before publication");
    const auto operation = std::visit([](const auto &route) { return std::string_view(route.operation); }, page);
    RemotePageReplacement replacement(*this, operation);
    std::unique_ptr<PublicServerForm> nextPublic;
    std::unique_ptr<FilteredList> nextLinks;
    if (const auto *links = std::get_if<GatewayLinks>(&page)) {
        if (!connection || connection->candidate.connected)
            throw std::runtime_error("Gateway connection requires a disconnected candidate");
        nextLinks = prepareLinks(connection->candidate, links->operation);
        replacement.layerPage(*nextLinks);
    } else {
        nextPublic = preparePublic(std::get<PublicNavigation>(page), now);
        replacement.layerPage(*nextPublic);
    }
    // The old page and model survive all candidate/provider/renderer preparation.
    if (connection) {
        replacement.commitConnection(*connection);
        _header->publishLocation(std::move(connection->location));
        _map->publishConnectionCaption(std::move(connection->mapCaption));
    }
    clearRemote();
    if (nextLinks) {
        _remotePage.install(std::move(nextLinks)).start();
    } else {
        _remotePage.install(std::move(nextPublic));
    }
    replacement.commit(connection ? "connection" : "navigation");
    if (_dialler)
        _dialler->raise();
}
void Desktop::installDial(const LinkRequest *link, std::optional<AccountIdentity> account, FailureRoute &failure) {
    if (!live() || _session->state()->route.empty())
        throw std::runtime_error("Dial source changed before publication");

    const auto &model = *_session->state();
    const auto &route = model.route;
    auto mode = DialMode::Map;
    std::string target;
    if (link) {
        requireReleasedLink(*link);
        mode = DialMode::Link;
        target = link->key;
    } else if (account) {
        if (!matchesAccount(*account))
            throw std::runtime_error("Account source changed before publication");
        mode = DialMode::Account;
        target = account->bank;
    } else if (model.connected) {
        throw std::runtime_error("Map dial requires a disconnected route");
    }

    const auto &content = *_shared->content;
    const std::string source(dialModeName(mode));
    if (mode != DialMode::Account) {
        const auto site = link ? destination(target) : destination();
        const bool available = site != Destination::Unavailable;
        const std::array<ScriptValue, 2> facts{source, available};
        failure = FailureRoute::Desktop;
        const auto policy = content.activateView("hacker-elite:desktop-dialler-request");
        const auto action = std::get<std::string>(policy->invoke("handle", facts));
        if (action.empty()) return;
        if (action == "unavailable") {
            showNavigationNotice(NavigationNotice::DestinationUnavailable, source);
            return;
        }
        if (action != "dial" || !available)
            throw std::runtime_error("Invalid dial request action");
    }

    prepareNavigationPublication();
    std::optional<Connection> connection;
    if (mode != DialMode::Map) connection.emplace(prepareDialDisconnect());
    const std::array<ScriptValue, 2> args{source, _expandedActive};
    bool collapse;
    try {
        const auto presentation = content.activateView("hacker-elite:desktop-dialler-launch");
        const auto action = std::get<std::string>(presentation->invoke("handle", args));
        collapse = action == "collapse";
        if ((collapse && !_expandedActive) || (!collapse && action != "keep"))
            throw std::runtime_error("Invalid dial launch presentation");
    } catch (const std::exception &) {
        failure = FailureRoute::Desktop;
        throw std::runtime_error("Dial launch presentation selection failed");
    }

    std::string form;
    try {
        const auto selector = content.activateView("hacker-elite:desktop-dialler-form");
        const auto operation = std::get<std::string>(selector->invoke("select", args));
        if (operation.empty() || operation.size() > 128 || operation.find('\0') != operation.npos)
            throw std::runtime_error("Invalid dial form operation");
        form = GameEntry::formTarget(content, operation, "", "Desktop dialler");
    } catch (const std::exception &) {
        failure = FailureRoute::Desktop;
        throw std::runtime_error("Dial form selection failed");
    }

    std::optional<DialHandoff> handoff;
    try {
        using enum ScriptKind;
        constexpr auto key = "hacker-elite:desktop-dialler-handoff";
        const auto selector = content.activateView(key, {{
            "bind", {String, String}, Nil, [&](auto views) -> ScriptValue {
                if (handoff) throw std::runtime_error("Dial handoff already selected");
                const auto &completion = std::get<std::string>(views[0]);
                const auto &arrival = std::get<std::string>(views[1]);
                if (!content.canReferenceView(key, completion) || !content.canReferenceView(key, arrival))
                    throw std::runtime_error("Dial handoff view is unavailable");
                handoff.emplace(DialHandoff{completion, arrival});
                return {};
            },
        }});
        if (!std::holds_alternative<std::monostate>(selector->invoke("select", args)) || !handoff)
            throw std::runtime_error("Dial handoff requires completion and arrival views");
    } catch (const std::exception &) {
        failure = FailureRoute::Desktop;
        throw std::runtime_error("Dial handoff selection failed");
    }

    std::vector<std::shared_ptr<Button>> removed =
        _dialler ? _dialler->registrations() : std::vector<std::shared_ptr<Button>>{};
    const auto animation = _expandedActive ? _expanded->animation() : _map->animation();
    if (collapse) {
        const auto map = _expanded->registrations();
        removed.insert(removed.end(), map.begin(), map.end());
    }
    ButtonManager::Replacement replacement(_buttons, removed);
    if (collapse) {
        replacement.attach(_map->registrations());
        _map->draw();
    }
    auto next = std::make_unique<DesktopDialler>(
        *_renderer, _shared->assets->fonts.get(FontRole::Small), _shared->assets->theme, _buttons,
        *_shared->resources, content, std::move(form), target.empty() ? route.back() : target);
    if (_expandedActive && !collapse && connection)
        _expanded->prepareResume(connection->candidate);
    if (connection)
        _session->commitConnection(connection->change);
    _dialler.reset();
    _dialler = std::move(next);
    _dialHandoff = std::move(*handoff);
    _dialTarget = std::move(target);
    _dialMode = mode;
    _dialAccount = std::move(account);
    _bankAccess.reset();
    if (connection) {
        _header->publishLocation(std::move(connection->location));
        _map->publishConnectionCaption(std::move(connection->mapCaption));
    }
    if (collapse) {
        _map->setAnimation(animation);
        _expanded->clearStatus();
    }
    if (collapse)
        _expandedActive = false;
    replacement.commit();
    _dialler->raise();
}
void Desktop::retireDialler() noexcept {
    _dialler.reset();
    _dialHandoff = {};
    _dialTarget.clear();
    _dialAccount.reset();
    _dialMode = DialMode::Map;
}

void Desktop::updateDialler(std::uint32_t now) {
    if (!_dialler || _navigationFailed)
        return;
    const bool running = _session->state()->speed > 0;
    _dialler->update(now, running);
    const bool pending = _dialler->completionPending();
    const auto error = _dialler->takeError();
    if (!pending && !error) return;

    const auto &target = _dialHandoff.completion;
    const std::array<ScriptValue, 3> args{
        std::string(error ? "failed" : "ready"), running, _messages.visible(),
    };
    std::string action;
    try {
        action = std::get<std::string>(_shared->content->activateView(target)->invoke("handle", args));
        const bool valid = error ? action == "report-error" : action == "wait" || (running && action == "complete");
        if (!valid) throw std::runtime_error("Invalid dialler completion action");
    } catch (const std::exception &) {
        record(target, "Dialler completion selection failed");
        action = "report-error";
    }
    if (action == "wait") return;
    if (action == "report-error") {
        if (error) record("desktop.dialler", *error);
        retireDialler();
        showErrorNotice(now, ErrorNotice::Dialler);
        return;
    }
    if (!_dialler->takeCompletion()) return;

    const auto *finished = _dialler.get();
    _finishingDial = true;
    struct Completion {
        Desktop &owner;
        explicit Completion(Desktop &value) : owner(value) {}
        Completion(const Completion &) = delete;
        ~Completion() { owner._finishingDial = false; }
    } completion(*this);
    // A pending completion still routes beneath an existing Desktop-owned dialog.
    dispatch(DialCompletion{}, now);
    if (_dialler.get() == finished) retireDialler();
}
std::vector<std::shared_ptr<Button>> Desktop::ActiveLocalPane::registrations() const {
    if (_pane) return _pane->registrations();
    return {};
}
void Desktop::ActiveLocalPane::draw() {
    if (_pane) _pane->draw();
}
bool Desktop::ActiveLocalPane::animating() const { return _pane && _pane->animating(); }
void Desktop::ActiveLocalPane::retire() {
    if (_retain) _retain(*_pane);
    reset();
}
const std::optional<PlaySound> &Desktop::ActiveLocalPane::closeSound(const std::optional<PlaySound> &fallback) const {
    return _pane ? _pane->closeSound() : fallback;
}

void Desktop::handleAction(const LocalNavigation &navigation, FailureRoute &failure) {
    const auto *notification = std::get_if<NotificationRequest>(&navigation);
    const auto *reply = std::get_if<MailReplyRequest>(&navigation);
    std::string action;
    if (std::holds_alternative<HudToolbar::ClosePane>(navigation)) {
        action = "none";
    } else if (const auto *pack = std::get_if<HudToolbar::PackPane>(&navigation)) {
        failure = FailureRoute::Desktop;
        action = pack->target;
    } else if (notification) {
        if (!_notifications->current(notification->entry))
            throw std::runtime_error("Notification no longer matches its entry");
        action = notification->action;
    } else if (reply) {
        if (!notificationPane() || notificationPane()->entry() != reply->entry || !notificationPane()->current())
            throw std::runtime_error("Reply no longer matches its captured notification");
        action = "reply";
    } else {
        switch (std::get<LocalAction>(navigation)) {
        case LocalAction::Close: action = "close"; break;
        case LocalAction::Layout: action = "layout"; break;
        case LocalAction::CloseLayout: action = "close-layout"; break;
        case LocalAction::Expand: action = "expand"; break;
        case LocalAction::Collapse: action = "collapse"; break;
        }
    }
    std::string current(_toolbar->selection());
    if (auto *pane = notificationPane()) current = pane->isMission() ? "mission" : "message";
    std::string overlay = _expandedActive ? "expanded" : "compact";
    if (_layout) overlay = "layout";
    const bool launcher = _software && _software->visible();
    const auto command = _paneRoute->form.dispatch({"action", action}, launcher, false, current, overlay).command;
    if (!command) return;

    const auto &[name, argument] = *command;
    const auto prepare = [&](const std::optional<PlaySound> &cue = {}) {
        if (cue) _sounds.stage(*cue);
        prepareNavigationPublication();
    };
    if (name == "show") {
        failure = FailureRoute::Desktop;
        const auto pane = _toolbar->resolve(argument);
        if (!_toolbar->bindsForm(argument))
            throw std::runtime_error("Expected a selectable local pane");
        prepare();
        installLocal(pane);
    } else if (name == "close" && argument.empty()) {
        prepare(_localPane.closeSound(_paneRoute->closeSound));
        installLocal(HudToolbar::ClosePane{});
    } else if (name == "notification" && argument.empty() && notification && !notification->close) {
        prepare();
        failure = FailureRoute::Desktop;
        installNotification(notification->entry, current);
    } else if (name == "reply" && reply && argument.find(':') != std::string::npos) {
        prepare();
        failure = FailureRoute::Desktop;
        installLocal(HudToolbar::PackPane{argument}, &reply->fields);
    } else if (name == "launcher") {
        failure = FailureRoute::Desktop;
        prepare();
        if (argument.empty()) _software.reset();
        else if (!launcher) {
            if (!std::holds_alternative<HudToolbar::PackPane>(_toolbar->resolve(argument)))
                throw std::runtime_error("Expected a registered launcher destination");
            showSoftware(argument, overlay);
        }
    } else if (name == "compact" && argument.empty() && _layout) {
        prepare(_layout->closeSound());
        closeLayout();
    } else if (name == "compact" && argument.empty() && _expandedActive) {
        prepare(_expanded->transitionSound());
        installMap(false);
    } else if (name == "expand" && !_layout && !_expandedActive) {
        if (argument != "keep" && argument != "retire")
            throw std::runtime_error("Expected a pane handoff");
        prepare(_map->transitionSound());
        installMap(true, argument == "keep" ? PaneHandoff::Keep : PaneHandoff::Retire);
    } else if (!_layout && (name == "layout" || name == "layout-keep")) {
        const auto handoff = name == "layout-keep" ? PaneHandoff::Keep : PaneHandoff::Retire;
        if (handoff == PaneHandoff::Retire) prepare(_localPane.closeSound(_paneRoute->closeSound));
        else prepare();
        failure = FailureRoute::Desktop;
        openLayout(handoff, argument, overlay);
    } else {
        throw std::runtime_error("Invalid desktop pane transition");
    }
}
std::shared_ptr<const ContentSet> Desktop::paneFormSource(std::string_view operation) const {
    const auto accepted = _viewSources.find(HudToolbar::operation);
    if (accepted != _viewSources.end() && accepted->second && accepted->second->desktopForm(operation))
        return accepted->second;
    return _paneRoute->retained;
}
void Desktop::showSoftware(std::string_view requested, std::string_view overlay) {
    const auto &routingContent = _paneRoute->form.content;
    const auto operation = selectDesktopForm(routingContent, "hacker-elite:desktop-overlay-form", requested, overlay);
    ButtonManager::Replacement replacement(_buttons, {});
    const auto *views = selectedView(operation);
    auto retained = views ? nullptr : paneFormSource(operation);
    const auto &fallback = retained ? *retained : routingContent;
    ViewSource source(*_shared, views ? *views : fallback);
    auto next = std::make_unique<SoftwareLauncher>(*_renderer, std::move(source), _buttons, _messages, *_session, _now,
        operation, ScriptCancellation{}, [this](const auto &selection) { return launchSoftware(selection, _now); }, std::move(retained));
    next->draw();
    _software = std::move(next);
    replacement.commit(ButtonManager::Replacement::Interaction::Retain);
}
LocalFormPane::Hardware Desktop::gatewaySource(const SessionGateway &gateway, LocalFormPane::Display display) {
    if (!gateway.snapshot && _gatewayDefinitions.entries().empty())
        _gatewayDefinitions.load(*_shared->resources);
    const auto *definition = gateway.resolveDefinition(_gatewayDefinitions);
    if (!definition) throw std::runtime_error("Selected gateway definition is missing");
    return {gateway, *definition, display};
}

std::unique_ptr<LocalFormPane> Desktop::prepareLocalForm(const ContentSet &content, LocalFormPane::Source source,
                                                         std::string_view operation,
                                                         std::shared_ptr<const ContentSet> retainedContent) {
    auto isCurrent = [session = _session, revision = _session->revision(),
                      agent = _session->state()->profile.registration.name] {
        const auto *current = session->state();
        return current && current->bootComplete && session->revision() == revision &&
               current->profile.registration.name == agent;
    };
    return std::make_unique<LocalFormPane>(*_renderer, *_shared, content, _buttons, _messages, std::move(source),
                                             std::move(isCurrent), _now, operation, std::move(retainedContent));
}

namespace {
LocalPane::Phase selectPanePhase(const ContentSet &content, std::string_view operation, std::string_view snapshot) {
    const std::array<ScriptValue, 2> args{std::string(operation), std::string(snapshot)};
    const auto phase = content.invokeView("hacker-elite:desktop-pane-phase", "handle", args, {});
    if (phase == "shell") return LocalPane::Phase::Shell;
    if (phase == "before-layout") return LocalPane::Phase::BeforeLayout;
    if (phase == "after-layout") return LocalPane::Phase::AfterLayout;
    throw std::runtime_error("Invalid desktop pane command phase");
}
}

Desktop::ActiveLocalPane::Retain Desktop::selectPaneRetention(const ContentSet &content, std::string_view operation,
                                                            std::string_view snapshot) {
    const auto policy = content.activateView("hacker-elite:desktop-pane-retention");
    const std::array<ScriptValue, 2> args{std::string(operation), std::string(snapshot)};
    const auto choice = std::get<std::string>(policy->invoke("handle", args));
    if (choice == "discard") return {};
    if (choice == "draft" && snapshot == LocalFormPane::draftSnapshot)
        return [](LocalFormPane &pane) { pane.storeState(); };
    if (choice == "memory" && snapshot == LocalFormPane::filesSnapshot)
        return [this](LocalFormPane &pane) { _memoryState = pane.memoryViewState(); };
    throw std::runtime_error("Invalid Desktop pane retention");
}

void Desktop::installLocal(HudToolbar::Request pane, const MailPrefill *reply) {
    if (pane == HudToolbar::Request{HudToolbar::ClosePane{}}) {
        _localPane.retire();
    } else {
        const auto controls = _localPane.registrations();
        ButtonManager::Replacement replacement(_buttons, controls);
        const auto &paneName = std::get<HudToolbar::PackPane>(pane).target;
        const auto &routingContent = _paneRoute->form.content;
        const auto operation = selectDesktopForm(routingContent, "hacker-elite:desktop-pane-form", paneName,
                                                 reply ? "reply" : "show");
        const auto *selected = selectedView(operation);
        auto retained = selected ? nullptr : paneFormSource(operation);
        const auto &fallback = retained ? *retained : routingContent;
        const auto &content = selected ? *selected : fallback;
        ActiveLocalPane next;
        const auto registeredForm = content.desktopForm(operation);
        if (!registeredForm)
            throw std::runtime_error("The requested local form is not registered");
        const auto snapshot = *registeredForm;
        if (reply && snapshot != LocalFormPane::draftSnapshot)
            throw std::runtime_error("A reply requires a local mail composer");

        const auto source = [&]() -> LocalFormPane::Source {
            if (snapshot == LocalFormPane::draftSnapshot) {
                const auto *current = _localPane.retainsState() ? composer() : nullptr;
                const auto draft = current ? current->draft() : _session->state()->draft;
                return LocalFormPane::Draft{*_session, draft, reply};
            }
            if (snapshot == LocalFormPane::connectionSnapshot) {
                if (!_toolbar->ownsConnectionAnalysis(_session->state()->gateway.upgrades))
                    throw std::logic_error("Connection Analysis requires the purchased HUD upgrade");
                return LocalFormPane::Connection{*_session};
            }
            if (snapshot == LocalFormPane::filesSnapshot) {
                const auto *current = _localPane.retainsState() ? memoryPane() : nullptr;
                return LocalFormPane::Files{*_session, current ? current->memoryViewState() : _memoryState};
            }
            if (snapshot == LocalFormPane::accountsSnapshot)
                return LocalFormPane::Accounts{*_session};
            if (snapshot == LocalFormPane::hardwareSnapshot)
                return gatewaySource(_session->state()->gateway, LocalFormPane::Display::Pane);
            if (snapshot == LocalFormPane::statusSnapshot)
                return LocalFormPane::RegisteredForm{_paneRoute->closeSound, sessionHudStatus(*_session->state())};
            if (snapshot.empty())
                return LocalFormPane::RegisteredForm{_paneRoute->closeSound, {}};
            throw std::runtime_error("Unsupported local form snapshot");
        };
        const auto phase = selectPanePhase(content, operation, snapshot);
        auto retain = selectPaneRetention(content, operation, snapshot);
        next.install(prepareLocalForm(content, source(), operation, std::move(retained)), phase, std::move(retain));
        _localPane.retire();
        _localPane = std::move(next);
        replacement.commit();
        if (reply && !_toolbar->bindsForm(paneName)) pane = HudToolbar::ClosePane{};
    }
    _toolbar->setSelection(std::move(pane));
    _notifications->setSelection({});
}
std::pair<std::unique_ptr<LocalFormPane>, LocalPane::Phase> Desktop::prepareNotification(
        NotificationIdentity entry, std::string_view currentPane, const SessionState *candidate) {
    const auto kind = entry.kind == NotificationKind::Mission ? "mission" : "message";
    const auto &routingContent = _paneRoute->form.content;
    const auto operation = selectDesktopForm(routingContent, "hacker-elite:notification-reader-form", kind, currentPane);
    const auto *selected = selectedView(operation);
    const auto &content = selected ? *selected : routingContent;
    const auto phase = selectPanePhase(content, operation, "");
    auto reader = prepareLocalForm(content, LocalFormPane::Notification{*_session, entry, candidate},
                                   operation, selected ? nullptr : _paneRoute->retained);
    return {std::move(reader), phase};
}
void Desktop::installNotification(NotificationIdentity entry, std::string_view currentPane) {
    ButtonManager::Replacement replacement(_buttons, _localPane.registrations());
    auto [next, phase] = prepareNotification(entry, currentPane);
    _localPane.retire();
    _localPane.install(std::move(next), phase);
    _toolbar->setSelection(HudToolbar::ClosePane{});
    _notifications->setSelection(entry);
    replacement.commit();
}
void Desktop::storeState() { if (live() && composer()) composer()->storeState(); }
SessionState Desktop::quicksaveSnapshot() const {
    if (!live() || _session->state()->obituary)
        throw std::logic_error("Quicksave requires an active agent");
    auto snapshot = *_session->state();
    if (composer()) snapshot.draft = composer()->draft();
    return snapshot;
}
void Desktop::closeLayout() {
    const auto removed = _layout->registrations();
    ButtonManager::Replacement replacement(_buttons, removed);
    replacement.attach(_map->registrations());
    _map->draw();
    _layout.reset();
    replacement.commit();
}
void Desktop::openLayout(PaneHandoff handoff, std::string_view requested, std::string_view overlay) {
    const auto &routingContent = _paneRoute->form.content;
    const auto operation = selectDesktopForm(routingContent, "hacker-elite:desktop-overlay-form", requested, overlay);
    auto removed = _expandedActive ? _expanded->registrations() : _map->registrations();
    if (handoff == PaneHandoff::Retire) {
        const auto local = _localPane.registrations();
        removed.insert(removed.end(), local.begin(), local.end());
    }
    const auto animation = _expandedActive ? _expanded->animation() : _map->animation();
    ButtonManager::Replacement replacement(_buttons, removed);
    const auto *selected = selectedView(operation);
    const auto &content = selected ? *selected : routingContent;
    auto next = prepareLocalForm(content, gatewaySource(_session->state()->gateway, LocalFormPane::Display::Layout),
                                 operation, selected ? nullptr : _paneRoute->retained);
    if (handoff == PaneHandoff::Retire) installLocal(HudToolbar::ClosePane{});
    _map->setAnimation(animation);
    if (_expandedActive)
        _expanded->clearStatus();
    _expandedActive = false;
    _layout = std::move(next);
    replacement.commit();
}
void Desktop::publishLanArrival(PublicServicePage &service, const PublicServicePage::LanPresentation &presentation,
                               const SessionState &snapshot, const std::function<void()> &commit) {
    const std::function<void()> publish = [&] {
        commit();
        presentation.publish();
    };
    if (presentation.modem) {
        installPasswordScreen(_now, PreparedLanPassword{service, snapshot, *presentation.modem, publish});
        return;
    }

    prepareNavigationPublication();
    publish();
    if (!presentation.retained && _lanNavigation.get() == &service) {
        clearRemote();
        _remotePage.install(std::move(_lanNavigation));
        _buttons.resetInteraction();
        remotePagePublished("lan-resume");
    }
}
void Desktop::publishLanReset(PublicServicePage &service, SessionHighSecurityChange *change,
                              const DialogText *confirmation) {
    service.prepareLanReset([&](const PublicServicePage::LanPresentation &presentation) {
        const auto &snapshot = change ? change->state() : *_session->state();
        publishLanArrival(service, presentation, snapshot, [&] {
            if (confirmation && !_messages.show(confirmation->title, confirmation->body, _now))
                throw std::logic_error("LAN reset requires its confirmation dialog");
            if (change)
                _session->commitHighSecurity(*change);
            else if (!_session->resetLanPath())
                throw std::logic_error("LAN reset became stale");
        });
    });
}
void Desktop::publishLanLocks(PublicServicePage &service, SessionHighSecurityChange &change,
                              const DialogText &confirmation) {
    using Navigation = SessionHighSecurityChange::LanNavigation;
    try {
        const auto navigation = change.lanNavigation();
        if (navigation == Navigation::ResetToEntry) {
            publishLanReset(service, &change, &confirmation);
        } else {
            const auto publish = [&] {
                prepareNavigationPublication();
                if (!_messages.show(confirmation.title, confirmation.body, _now))
                    throw std::logic_error("LAN lock command requires its confirmation dialog");
                _session->commitHighSecurity(change);
            };
            if (navigation == Navigation::OpenView) service.openLanView(change.state(), publish);
            else publish();
        }
        _messages.raise();
    } catch (...) {
        _messages.close();
        throw;
    }
}
std::unique_ptr<Desktop::HostedForm> Desktop::prepareHostedForm(ViewForm::Model model,
                                                               std::shared_ptr<const ContentSet> fallback) {
    if (model.operation.empty() || model.operation.size() > (model.desktopForm ? 257u : 128u))
        throw std::runtime_error("Invalid gateway form operation");
    if (const auto *views = selectedView(model.operation))
        return std::make_unique<HostedForm>(*this, *views, std::move(model));
    const auto &views = fallback ? *fallback : *_shared->content;
    return std::make_unique<HostedForm>(*this, views, std::move(model), std::nullopt, std::nullopt,
                                        std::move(fallback));
}
void Desktop::installPackDesktopForm(ViewForm::Model model, std::optional<ViewForm::Model> returnTo) {
    prepareNavigationPublication();
    RemotePageReplacement replacement(*this, model.operation);
    auto next = prepareHostedForm(std::move(model));
    next->returnTo = std::move(returnTo);
    next->draw();
    replacement.layerPage(*next);
    replacement.publish(std::move(next));
}
void Desktop::installConnectionFailure(Connection &connection) {
    const auto outcome = connection.change.outcome();
    if (!live() || outcome == ConnectionOutcome::Allowed || connection.candidate.connected)
        throw std::logic_error("Connection failure requires a rejected dial");
    const std::string reason = outcome == ConnectionOutcome::Offline ? "offline" : "private";
    const std::array<ScriptValue, 1> args{reason};
    auto operation = _shared->content->invokeView("hacker-elite:rejected-dial", "handle", args, {});
    RemotePageReplacement replacement(*this, operation);
    auto notice = prepareHostedForm({std::move(operation), connection.candidate.route.front(), {reason}, {}, _now});
    replacement.layerPage(*notice);
    replacement.commitConnection(connection);
    _header->publishLocation(std::move(connection.location));
    _map->publishConnectionCaption(std::move(connection.mapCaption));
    replacement.publish(std::move(notice), "failed-connection");
}
void Desktop::installDisconnection(Disconnection &disconnect, const std::function<void()> &publishRemote) {
    if (!live() || (!_session->state()->connected && !publishRemote) ||
        _session->state()->route != disconnect.before)
        throw std::runtime_error("Disconnect source changed before publication");
    bool keepExpanded = false;
    if (_expandedActive) {
        const std::array<ScriptValue, 1> facts{std::string(publishRemote ? "remote" : "manual")};
        const auto &routing = disconnect.views ? *disconnect.views : *_shared->content;
        const auto choice = routing.invokeView("hacker-elite:disconnect-map-handoff", "handle", facts, {});
        if (choice != "keep" && choice != "collapse")
            throw std::runtime_error("Invalid disconnect map handoff");
        keepExpanded = choice == "keep";
    }
    auto removed = _remotePage.registrations();
    const auto map = _expandedActive ? _expanded->registrations() : std::vector<std::shared_ptr<Button>>{};
    removed.insert(removed.end(), map.begin(), map.end());
    ButtonManager::Replacement replacement(_buttons, removed);
    auto notice = prepareHostedForm(std::move(disconnect.notice), disconnect.views);
    const auto &candidate = disconnect.candidate;
    const auto publish = [&] {
        const auto publishWorld = [&] {
            if (publishRemote) publishRemote();
            else _session->commitConnection(*disconnect.change);
        };
        if (memoryPane() && _session->state()->gateway.files != candidate.gateway.files)
            memoryPane()->publishWorld(candidate, publishWorld);
        else
            publishWorld();
    };

    if (keepExpanded) {
        replacement.attach(map);
        _expanded->prepareResume(candidate, publish);
    } else {
        if (_expandedActive) replacement.attach(_map->registrations());
        if (_layout) publish();
        else _map->publishDisconnect(candidate, publish);
    }
    _header->publishLocation(std::move(disconnect.location));
    _map->clearDisconnectCaption();
    if (_expandedActive) {
        _expanded->clearStatus();
        if (!keepExpanded) {
            _map->setAnimation(_expanded->animation());
            _expandedActive = false;
        }
    }
    clearRemote();
    _remotePage.install(std::move(notice));
    commitRemotePage(replacement, "disconnect");
}
void Desktop::consumeRemoteViewExit(RemoteView &view, std::uint32_t now) {
    const auto exit = view.takeExit();
    if (!exit) return;
    const auto deliver = *exit == RemoteViewExit::Menu ? _requests.remoteExit.menu : _requests.remoteExit.disconnect;
    if (deliver) deliver(*this, now);
}
void Desktop::publishConsoleDisconnection(SessionConsoleChange &change) {
    try {
        const auto &after = change.state();
        auto notifications = prepareWorldPresentation(after);
        auto disconnect = prepareDisconnect(&after, change.lostLogins());
        installDisconnection(disconnect, [&] { _session->commitConsole(change); });
        if (notifications) _notifications->publishChange(*notifications);
    } catch (const std::exception &error) {
        record("desktop.console", error.what());
        _consoleFailure = true;
    }
}
void Desktop::updateGatewayForm(std::uint32_t now) {
    if (_navigationFailed) return;
    try {
        if (auto *gateway = _remotePage.get<HostedForm>(); gateway && !gateway->scoped()) gateway->form.update(now);
    } catch (const std::exception &why) {
        navigationFailure(why, now);
    }
}
template <typename Page, typename Request>
void Desktop::consumeMenuRequest(Request action, std::string_view component, bool &failure, std::uint32_t now) {
    const auto pending = _remotePage.takeMenuRequest<Page>();
    if (pending.error) {
        record(component, *pending.error);
        failure = true;
    }
    if (pending.back)
        request(action, now);
}
void Desktop::consumePublicService(PublicServicePage &page, std::uint32_t now) {
    if (auto error = page.takeError())
        record(page.isContact() ? "desktop.company-contacts" : "desktop.public-service", *error);
    if (auto action = page.takeRequest())
        request(std::move(*action), now);
}
std::vector<Desktop::RequestDelivery> Desktop::selectRemoteRequests(const ContentSet &content, bool recover) {
    static constexpr DesktopOperation<RequestDelivery> operations[]{
        {"gateway-form", [](Desktop &d, std::uint32_t now) {
            auto *gateway = d._remotePage.get<HostedForm>();
            if (!gateway || gateway->scoped()) return;
            if (auto event = gateway->takeRequest()) d.request(*event, now);
        }},
        {"voice-analysis", [](Desktop &d, std::uint32_t now) {
            if (auto error = d._remotePage.take(&VoiceAnalysisPage::takeError))
                d.record("desktop.voice-analysis", *error);
            if (d._remotePage.take(&VoiceAnalysisPage::takeAccessRequest))
                d.request(VoiceAccess{}, now);
        }},
        {"company-contacts", [](Desktop &d, std::uint32_t now) {
            auto *service = d.publicService();
            if (service && service->isContact()) d.consumePublicService(*service, now);
        }},
        {"password", [](Desktop &d, std::uint32_t now) {
            if (auto error = d._remotePage.take(&PasswordScreenPage::takeError))
                d.record("desktop.password-screen", *error);
            if (auto attempt = d._remotePage.take(&PasswordScreenPage::takeAttempt))
                d.request(PasswordSubmission{std::move(*attempt)}, now);
        }},
        {"public-service", [](Desktop &d, std::uint32_t now) {
            auto *service = d.publicService();
            if (service && !service->isContact()) d.consumePublicService(*service, now);
        }},
        {"retained-lan", [](Desktop &d, std::uint32_t now) {
            if (!d._lanNavigation) return;
            if (auto error = d._lanNavigation->takeError()) d.record("desktop.lan-view", *error);
            const auto request = d._lanNavigation->takeRequest();
            if (!request) return;
            if (request->action == PublicServiceRequest::LanReset ||
                request->action == PublicServiceRequest::LanConnect)
                d.request(*request, now);
        }},
        {"view-selection", [](Desktop &d, std::uint32_t now) {
            if (auto selection = d._remotePage.take(&RemoteView::takeSelection))
                d.request(*selection, now);
        }},
        {"view-command", [](Desktop &d, std::uint32_t) {
            if (auto command = d._remotePage.take(&RemoteView::takeCommand)) {
                try {
                    d.publishMail(*command);
                } catch (const std::exception &error) {
                    d.record("desktop.remote.command", error.what());
                    d._mailFailure = true;
                }
            }
        }},
        {"view-errors", [](Desktop &d, std::uint32_t) {
            auto *view = d._remotePage.get<RemoteView>();
            if (!view || view->consoleView()) return;
            if (auto error = view->takeError()) {
                d.record("desktop.remote.view", *error);
                d._viewFailure = true;
            }
        }},
        {"view-return", [](Desktop &d, std::uint32_t now) {
            auto *view = d._remotePage.get<RemoteView>();
            if (!view || view->consoleView()) return;
            if (view->takeTaskRevealRequest() && d.admitTaskViewAttachment("reveal"))
                d._attachTaskViews = true;
            d.consumeRemoteViewExit(*view, now);
        }},
        {"view-transition", [](Desktop &d, std::uint32_t) {
            auto *view = d._remotePage.get<RemoteView>();
            if (!view) return;
            if (auto transition = view->takeTransition()) {
                try {
                    d.installRemoteView({.destination = view->destination(), .transition = &*transition});
                } catch (const std::exception &error) {
                    d.record("desktop.remote.transition", error.what());
                    d._viewFailure = true;
                }
            }
        }},
        {"stock-market", [](Desktop &d, std::uint32_t now) {
            d.consumeMenuRequest<StockMarketPage>(RemoteMenuReturn::StockQuotes, "desktop.stock-market", d._fileFailure, now);
        }},
        {"account-registration", [](Desktop &d, std::uint32_t now) {
            auto *registration = d._remotePage.registration();
            if (!registration) return;
            if (auto error = std::exchange(registration->error, {})) {
                d.record("desktop.account-registration", *error);
                d._fileFailure = true;
            }
            if (auto event = registration->takeRequest()) d.request(*event, now);
        }},
        {"bank-transfer", [](Desktop &d, std::uint32_t now) {
            if (auto *payment = d._remotePage.get<DialogForm>()) {
                if (auto error = payment->takeError()) {
                    d.record("desktop.bank-transfer", *error);
                    d._fileFailure = true;
                }
                if (auto operation = payment->takeReturn())
                    d.request(BankNavigation{BankAction::ReturnToMenu, std::move(*operation)}, now);
            }
        }},
        {"console", [](Desktop &d, std::uint32_t now) {
            auto *view = d._remotePage.get<RemoteView>();
            if (!view || !view->consoleView()) return;
            if (auto error = view->takeError()) {
                d.record("desktop.console", *error);
                d._consoleFailure = true;
            }
            if (view->takeRedrawRequest()) d._consoleRedrawRequested = true;
            if (auto change = view->takeConsoleDisconnection())
                d.publishConsoleDisconnection(*change);
            else
                d.consumeRemoteViewExit(*view, now);
        }},
        {"challenge-errors", [](Desktop &d, std::uint32_t) {
            if (auto error = d._remotePage.take(&HighSecurityPage::takeError))
                d.record("desktop.challenges", *error);
        }},
        {"computer-errors", [](Desktop &d, std::uint32_t) {
            if (auto error = d._remotePage.take(&RemoteComputerPage::takeError))
                d.record("desktop.remote-computer", *error);
        }},
        {"computer-continue", [](Desktop &d, std::uint32_t now) {
            if (auto operation = d._remotePage.take(&RemoteComputerPage::takeUserIdRequest))
                d.request(OpenUserId{std::move(*operation)}, now);
        }},
        {"computer-login", [](Desktop &d, std::uint32_t now) {
            if (auto credentials = d._remotePage.take(&RemoteComputerPage::takeCredentials))
                d.request(std::move(*credentials), now);
        }},
        {"challenge-choice", [](Desktop &d, std::uint32_t now) {
            if (const auto action = d._remotePage.take(&HighSecurityPage::takeRequest))
                d.request(*action, now);
        }},
    };
    constexpr auto target = "hacker-elite:desktop-remote-requests";
    return desktopOrderWithRecovery(content, target, operations, recover, [&] {
        record(target, "Invalid Desktop remote request order; using recovery order");
    });
}

void Desktop::runViewPackAction(std::string_view provider, std::string name) {
    const auto owner = provider.substr(0, provider.find(':'));
    auto prepared = prepareSessionCommand(*_session,
        RunPackAction{std::string(owner), std::move(name), *_shared->content});
    prepared.commit(*_session);
    _worldUpdates.discard();
}
void Desktop::consumeLocalPane(LocalPane::Phase phase, std::uint32_t now) {
    auto *pane = _localPane.get(phase);
    if (!pane) return;
    if (auto error = pane->takeError()) {
        record(pane->diagnosticSource(), *error);
        if (pane == analysisPane()) {
            _viewFailure = true;
            return;
        }
    }
    auto command = pane->takeCommand();
    if (!command) return;

    std::visit([&]<typename Command>(Command &action) {
        if constexpr (std::is_same_v<Command, LocalPane::Close>)
            request(LocalNavigation{LocalAction::Close}, now);
        else if constexpr (std::is_same_v<Command, LocalPane::ShowGatewayLayout>)
            request(LocalNavigation{LocalAction::Layout}, now);
        else if constexpr (std::is_same_v<Command, SessionDraft>)
            sendMail(std::move(action));
        else if constexpr (std::is_same_v<Command, LocalPane::AbandonMission>)
            abandonMission(action.entry);
        else if constexpr (std::is_same_v<Command, LocalPane::DeleteMessage>)
            deleteMail(action, now);
        else if constexpr (std::is_same_v<Command, MailReplyRequest>)
            request(LocalNavigation{std::move(action)}, now);
        else if constexpr (std::is_same_v<Command, LocalPane::PackAction>) {
            if (!live() || _navigationFailed || _messages.visible()) return;
            try {
                runViewPackAction(action.provider, std::move(action.name));
            } catch (const std::exception &error) {
                record(pane->diagnosticSource(), error.what());
                _viewFailure = true;
            }
        } else
            request(std::move(action), now);
    }, *command);
}
void Desktop::consume(std::uint32_t now) {
    const bool expanded = _expandedActive;
    for (const auto deliver : _requests.desktop)
        deliver(*this, now);
    raiseEventOverlays(OverlayStackEvent::Requests, expanded != _expandedActive);
}

constexpr std::string_view Desktop::overlayStackPhaseName(OverlayStackPhase phase) {
    constexpr std::array names{"navigation", "launcher-requests", "gateway", "tasks", "expanded", "compact"};
    static_assert(names.size() == static_cast<std::size_t>(OverlayStackPhase::Count));
    return names[static_cast<std::size_t>(phase)];
}

Desktop::OverlayPhaseOrder Desktop::selectOverlayPhases(std::string names) {
    using enum OverlayStackPhase;
    static constexpr DesktopOperation<OverlayStackPhase> phases[]{
        {overlayStackPhaseName(Navigation), Navigation},
        {overlayStackPhaseName(LauncherRequests), LauncherRequests},
        {overlayStackPhaseName(Gateway), Gateway},
        {overlayStackPhaseName(Tasks), Tasks},
        {overlayStackPhaseName(MapExpanded), MapExpanded},
        {overlayStackPhaseName(MapCompact), MapCompact},
    };
    return desktopSelection(std::move(names), phases);
}

Desktop::OverlayStacking Desktop::selectOverlayStacking(ScriptProgram &overlay, ScriptProgram &map) {
    static constexpr DesktopOperation<OverlayRaise> groups[]{
        {"gateway-layout", [](Desktop &d) { if (d._layout) d._layout->raise(); }},
        {"launcher", [](Desktop &d) { if (d._software) d._software->raise(); }},
        {"dialler", [](Desktop &d) { if (d._dialler) d._dialler->raise(); }},
        {"task-windows", [](Desktop &d) { d._taskWindows.raise(); }},
        {"local-pane", [](Desktop &d) { d._buttons.raiseGroup(d._localPane.registrations()); }},
        {"map", [](Desktop &d) {
            if (d._layout) return;
            const auto controls = d._expandedActive ? d._expanded->registrations() : d._map->registrations();
            d._buttons.raiseGroup(controls);
        }},
    };
    OverlayStacking candidate;
    for (std::size_t i = 0; i < candidate.size(); ++i) {
        auto &policy = i < static_cast<std::size_t>(OverlayStackPhase::MapExpanded) ? overlay : map;
        const std::array<ScriptValue, 1> args{std::string(overlayStackPhaseName(static_cast<OverlayStackPhase>(i)))};
        candidate[i] = desktopSelection(std::get<std::string>(policy.invoke("order", args)), groups);
    }
    return candidate;
}

namespace {
constexpr std::size_t launcherPresent = 1, layoutPresent = 2, mapExpanded = 4, mapModeChanged = 8;
}

Desktop::OverlayEventOrders Desktop::selectOverlayEventOrders(ScriptProgram &view, std::string_view entry) {
    constexpr std::array events{"navigation", "requests", "launcher-requests", "gateway", "tasks"};
    static_assert(events.size() == static_cast<std::size_t>(OverlayStackEvent::Count));
    OverlayEventOrders orders;
    for (std::size_t i = 0; i < events.size(); ++i) {
        for (std::size_t facts = 0; facts < orders[i].size(); ++facts) {
            const std::array<ScriptValue, 5> args{std::string(events[i]), (facts & launcherPresent) != 0,
                (facts & layoutPresent) != 0, (facts & mapExpanded) != 0, (facts & mapModeChanged) != 0};
            orders[i][facts] = selectOverlayPhases(std::get<std::string>(view.invoke(entry, args)));
        }
    }
    return orders;
}

Desktop::OverlayPolicy Desktop::selectOverlayPolicy(const ContentSet &content) {
    const auto overlay = content.activateView("hacker-elite:desktop-overlay-stacking");
    const auto map = content.activateView("hacker-elite:desktop-map-stacking");
    auto phases = selectOverlayStacking(*overlay, *map);
    constexpr auto target = "hacker-elite:desktop-overlay-events";
    try {
        const auto events = content.activateView(target);
        return {std::move(phases), selectOverlayEventOrders(*events, "order")};
    } catch (const std::exception &error) {
        throw std::runtime_error(std::string(target) + ": " + error.what());
    }
}

void Desktop::prepareOverlayStacking(const ContentSet &content) {
    try {
        _overlayPolicy = selectOverlayPolicy(content);
    } catch (const std::exception &) {
        record("hacker-elite:desktop-overlay-stacking", "Invalid Desktop overlay stacking order; using recovery order");
        constexpr auto target = "hacker-elite:desktop-overlay-recovery";
        try {
            const auto recovery = content.activateView(target);
            _overlayPolicy = {selectOverlayStacking(*recovery, *recovery), selectOverlayEventOrders(*recovery, "event")};
        } catch (const std::exception &) {
            _overlayPolicy = {};
            record(target, "Invalid Desktop overlay recovery order; retaining control registration order");
        }
    }
}

void Desktop::raiseOverlays(std::span<const OverlayRaise> order) {
    for (const auto raise : order)
        raise(*this);
    _messages.raise();
}

void Desktop::raiseOverlays(OverlayStackPhase phase) {
    raiseOverlays(_overlayPolicy.phases[static_cast<std::size_t>(phase)]);
}

void Desktop::raiseEventOverlays(OverlayStackEvent event, bool mapChanged) {
    const auto facts = (_software ? launcherPresent : 0) | (_layout ? layoutPresent : 0) |
                       (_expandedActive ? mapExpanded : 0) | (mapChanged ? mapModeChanged : 0);
    const auto &order = _overlayPolicy.events[static_cast<std::size_t>(event)][facts];
    if (order.empty()) _messages.raise();
    for (const auto phase : order)
        raiseOverlays(phase);
}

std::vector<Desktop::RequestDelivery> Desktop::selectDesktopRequests(const ContentSet &content, bool recover) {
    static constexpr DesktopOperation<RequestDelivery> operations[]{
        {"remote", [](Desktop &d, std::uint32_t now) {
            for (const auto deliver : d._requests.remote)
                deliver(d, now);
        }},
        {"view-errors", [](Desktop &d, std::uint32_t) {
            if (d._software)
                if (auto error = d._software->takeError()) d.record("desktop.software", *error);
            if (auto error = d._header->takeError()) d.record("desktop.header", *error);
            if (auto error = d._toolbar->takeError()) d.record("desktop.toolbar", *error);
            if (auto error = d._notifications->takeError()) d.record("desktop.notifications", *error);
            if (auto error = d._map->takeError()) d.record("desktop.compact-map", *error);
            if (d._expanded)
                if (auto error = d._expanded->takeError()) d.record("desktop.expanded-map", *error);
            if (auto *links = d.linksPage())
                if (auto error = links->takeError()) d.record("desktop.links", *error);
        }},
        {"shell", [](Desktop &d, std::uint32_t now) {
            for (const auto deliver : d._requests.shell)
                deliver(d, now);
        }},
        {"bank-menu", [](Desktop &d, std::uint32_t now) {
            if (auto *bank = d.bankMenu()) {
                if (auto error = std::exchange(bank->error, {})) {
                    const auto &catalogs = d._shared->content->catalogs();
                    bank->showMessage(catalogs.lookup(d._shared->locale, "hacker-elite:ui.action.failed.title"),
                                      catalogs.lookup(d._shared->locale, "hacker-elite:ui.action.failed.body"), now);
                    d.record("desktop.bank-menu", *error);
                }
                if (auto action = bank->takeBankRequest()) d.request(*action, now);
            }
        }},
        {"bank-account", [](Desktop &d, std::uint32_t now) {
            if (auto *account = d.bankAccount()) {
                if (auto error = account->takeError(now))
                    d.record("desktop.bank-account", *error);
                if (auto command = account->takeRequest()) {
                    using enum BankAction;
                    if (command->name == "menu") d.request(ReturnToMenu, now);
                    else d.request(BankNavigation{command->name == "repay" ? Repay : Borrow,
                                                  std::move(command->argument)}, now);
                }
            }
        }},
        {"local-before-layout", [](Desktop &d, std::uint32_t now) {
            d.consumeLocalPane(LocalPane::Phase::BeforeLayout, now);
        }},
        {"gateway-layout", [](Desktop &d, std::uint32_t now) {
            if (d._layout) {
                if (auto error = d._layout->takeError())
                    d.record("desktop.gateway-layout", *error);
                if (const auto action = d._layout->takeCommand(); action && std::holds_alternative<LocalPane::Close>(*action))
                    d.request(LocalNavigation{LocalAction::CloseLayout}, now);
            }
        }},
        {"local-after-layout", [](Desktop &d, std::uint32_t now) {
            d.consumeLocalPane(LocalPane::Phase::AfterLayout, now);
        }},
        {"links", [](Desktop &d, std::uint32_t now) {
            if (auto *links = d.linksPage()) {
                if (auto link = links->takeRequest())
                    d.request(std::move(*link), now);
                if (auto *current = d.linksPage(); current && current->takeCloseRequest())
                    d.request(RemoteMenuReturn::LinkList, now);
            }
        }},
        {"public-form", [](Desktop &d, std::uint32_t now) {
            if (auto *page = d.publicPage()) {
                const auto action = page->takeRequest(d._session->state()->speed, now);
                if (auto error = page->takeError())
                    d.record("public-server", *error);
                if (action) d.request(std::get<PublicNavigation>(*action), now);
            }
        }},
        {"raise-overlays", [](Desktop &d, std::uint32_t) {
            d.raiseEventOverlays(OverlayStackEvent::LauncherRequests);
        }},
    };
    constexpr auto target = "hacker-elite:desktop-requests";
    return desktopOrderWithRecovery(content, target, operations, recover, [&] {
        record(target, "Invalid Desktop request order; using recovery order");
    });
}

namespace {
constexpr auto pointerCaptureTarget = "hacker-elite:desktop-pointer-capture";
constexpr auto secondaryReleaseTarget = "hacker-elite:desktop-input";
}

bool Desktop::deliverCapturedPointer(Desktop &desktop, const SDL_Event &event, std::uint32_t, bool) {
    if (event.type != SDL_EVENT_MOUSE_MOTION && event.type != SDL_EVENT_MOUSE_BUTTON_UP) return false;
    const auto window = SDL_GetWindowID(SDL_GetRenderWindow(desktop._renderer));
    return desktop.routeCapturedPointer(event, window);
}

bool Desktop::routeCapturedPointer(const SDL_Event &event, SDL_WindowID window) {
    const bool motion = event.type == SDL_EVENT_MOUSE_MOTION && event.motion.windowID == window;
    const bool release = event.type == SDL_EVENT_MOUSE_BUTTON_UP && event.button.windowID == window &&
                         event.button.button == SDL_BUTTON_LEFT;
    if (!motion && !release) return false;

    auto captures = _taskWindows.pointerCaptures();
    if (captures.empty()) return false;
    auto *owner = captures.front();

    bool routingFailed = false;
    try {
        if (!_inputRouting.capture) {
            const auto *layers = selectedView(reloadPolicy);
            const auto &content = layers ? *layers : *_shared->content;
            _inputRouting.capture = content.activateView(pointerCaptureTarget);
        }
        const std::array<ScriptValue, 2> args{
            std::string(motion ? "motion" : "primary-release"), std::string(owner->capability()),
        };
        const auto action = std::get<std::string>(_inputRouting.capture->invoke("route", args));
        if (action == "desktop") {
            owner->pointerEvent(event, true);
            return false;
        }
        if (action != "capture") throw std::runtime_error("Unavailable desktop pointer route");
    } catch (const std::exception &error) {
        _inputRouting.capture.reset();
        record(pointerCaptureTarget, error.what());
        _viewFailure = true;
        routingFailed = true;
    }

    _buttons.event(*_renderer, event, PointerRouting::TrackOnly);
    owner->pointerEvent(event, routingFailed || _messages.visible());
    serviceTasks(_now);
    if (routingFailed) serviceErrors(_now);
    return true;
}

bool Desktop::deliverSimulationInput(Desktop &desktop, const SDL_Event &event, std::uint32_t now, bool) {
    auto *service = desktop.publicService();
    if (!service || !service->simulationInput(event, now)) return false;
    desktop.consume(now);
    desktop.serviceErrors(now);
    return true;
}

bool Desktop::deliverSecondaryRelease(Desktop &desktop, const SDL_Event &event, std::uint32_t, bool) {
    if (event.type != SDL_EVENT_MOUSE_BUTTON_UP || event.button.button != SDL_BUTTON_RIGHT ||
        event.button.windowID != SDL_GetWindowID(SDL_GetRenderWindow(desktop._renderer)) ||
        !desktop._session->tasks()) return false;

    try {
        const auto *layers = desktop.selectedView(reloadPolicy);
        const auto &content = layers ? *layers : *desktop._shared->content;
        const std::array<ScriptValue, 2> args{
            std::string("secondary-release"), std::int64_t(desktop._session->state()->speed),
        };
        auto policy = content.activateView(secondaryReleaseTarget);
        const auto action = std::get<std::string>(policy->invoke("handle", args));
        if (action == "deselect-task")
            desktop._session->tasks()->deselect();
        else if (!action.empty())
            throw std::runtime_error("Unknown desktop input action");
    } catch (const std::exception &error) {
        desktop.record(secondaryReleaseTarget, error.what());
        desktop._viewFailure = true;
    }
    return false;
}

std::vector<Desktop::InputPreparation> Desktop::selectInputPreparation(const ContentSet &content, bool recover) {
    static constexpr DesktopOperation<InputPreparation> operations[]{
        {"hud-header", [](Desktop &d, std::uint32_t now) { d._header->setEventTime(now); }},
        {TaskInputPreparation::decypherPanels, [](Desktop &d, std::uint32_t now) {
            d._taskWindows.prepareInput(TaskInputPreparation::decypherPanels, now);
        }},
        {TaskInputPreparation::voiceAnalysers, [](Desktop &d, std::uint32_t now) {
            d._taskWindows.prepareInput(TaskInputPreparation::voiceAnalysers, now);
        }},
        {"notifications", [](Desktop &d, std::uint32_t now) { d._notifications->setEventTime(now); }},
        {"compact-map", [](Desktop &d, std::uint32_t now) { d._map->setEventTime(now); }},
        {"public-service", [](Desktop &d, std::uint32_t now) {
            if (auto *service = d.publicService()) service->setEventTime(now);
        }},
        {"lan-navigation", [](Desktop &d, std::uint32_t now) {
            if (d._lanNavigation) d._lanNavigation->setEventTime(now);
        }},
        {"expanded-map", [](Desktop &d, std::uint32_t now) {
            if (d._expandedActive) d._expanded->setEventTime(now);
        }},
        {"links-page", [](Desktop &d, std::uint32_t now) {
            if (auto *links = d.linksPage()) links->setEventTime(now);
        }},
        {"local-pane", [](Desktop &d, std::uint32_t now) {
            if (auto *pane = d.localFormPane()) pane->setEventTime(now);
        }},
        {"software-launcher", [](Desktop &d, std::uint32_t now) {
            if (d._software) d._software->setEventTime(now);
        }},
        {"gateway-layout", [](Desktop &d, std::uint32_t now) {
            if (d._layout) d._layout->setEventTime(now);
        }},
        {TaskInputPreparation::fileTools, [](Desktop &d, std::uint32_t now) {
            d._taskWindows.prepareInput(TaskInputPreparation::fileTools, now);
        }},
    };
    constexpr auto target = "hacker-elite:desktop-input-preparation";
    return desktopInputOrder(content, target, "preparation", operations, recover, [&] {
        record(target, "Invalid Desktop input preparation order; using recovery order");
    });
}

void Desktop::event(const SDL_Event &event, std::uint32_t now) {
    if (!live())
        return;
    _now = now;
    const auto window = SDL_GetWindowID(SDL_GetRenderWindow(_renderer));
    if (!_shared->developmentPacks.empty() && _reload.discardRetiredRelease(event, window)) {
        _buttons.event(*_renderer, event, PointerRouting::TrackOnly);
        return;
    }
    const bool enter = event.type == SDL_EVENT_KEY_DOWN && (event.key.key == SDLK_RETURN || event.key.key == SDLK_KP_ENTER);
    _localInputSlot.reset();
    const bool delivered = std::ranges::any_of(_inputRouting.early, [&](const auto handler) {
        return handler(*this, event, now, enter);
    });
    if (delivered) {
        if (_pendingInputRouting) {
            _inputRouting = std::move(*_pendingInputRouting);
            _pendingInputRouting.reset();
            _formInputRoute.reset();
            _earlyFormRoute.reset();
        }
        return;
    }
    for (const auto handler : _inputRouting.fallback)
        if (handler(*this, event, now, enter)) break;
    for (const auto followup : _inputRouting.followups) {
        if (!live()) break;
        followup(*this, event, now);
    }
}
namespace {
constexpr auto localInputTarget = "hacker-elite:desktop-local-form-input";
constexpr auto localInputRecoveryTarget = "hacker-elite:desktop-local-form-input-recovery";
}

void Desktop::reportLocalInputFailure() {
    _inputRouting.local.reset();
    record(localInputTarget, "Invalid Desktop local form route; using recovery input");
}

Desktop::LocalInputSlot Desktop::evaluateLocalInput(ScriptProgram &view, const LocalInputFacts &facts) {
    static constexpr std::array<std::string_view, 5> slots{
        "notification-pane", "memory-pane", "composer-edit", "composer-enter", "",
    };
    const auto route = std::get<std::string>(view.invoke("route", facts));
    const auto slot = std::ranges::find(slots, route);
    if (slot == slots.end()) throw std::runtime_error("Unknown local input slot");
    return static_cast<LocalInputSlot>(slot - slots.begin());
}

Desktop::LocalInputSlot Desktop::selectLocalInput(const LocalFormPane &pane, const SDL_Event &event, bool enter) {
    const bool cleanup = event.type == SDL_EVENT_MOUSE_BUTTON_UP || event.type == SDL_EVENT_WINDOW_FOCUS_LOST;
    const auto &facts = _localInputFacts.emplace(LocalInputFacts{
        std::string(pane.kind()), enter, _messages.visible(), cleanup,
        std::string(pane.operation()), std::string(pane.snapshot()),
    });
    if (_inputRouting.local) {
        try {
            return evaluateLocalInput(*_inputRouting.local, facts);
        } catch (const std::exception &) {
            reportLocalInputFailure();
        }
    }
    if (_inputRouting.localRecovery) {
        try {
            return evaluateLocalInput(*_inputRouting.localRecovery, facts);
        } catch (const std::exception &error) {
            _inputRouting.localRecovery.reset();
            record(localInputRecoveryTarget, error.what());
        }
    }
    return LocalInputSlot::Skip;
}

bool Desktop::deliverLocalInput(LocalInputSlot slot, const SDL_Event &event, std::uint32_t now, bool enter) {
    auto *pane = localFormPane();
    if (!pane) return false;
    if (!_localInputSlot.has_value()) _localInputSlot = selectLocalInput(*pane, event, enter);
    if (*_localInputSlot != slot || !pane->event(event)) return false;
    static constexpr std::array routes{EarlyInputRoute::Notification, EarlyInputRoute::Memory,
                                       EarlyInputRoute::ComposerEdit, EarlyInputRoute::ComposerEnter};
    return finishEarlyInput(routes.at(static_cast<std::size_t>(slot)), now);
}

namespace {
constexpr auto taskInputTarget = "hacker-elite:task-window-input";

std::string_view taskInputKind(const SDL_Event &event) {
    switch (event.type) {
    case SDL_EVENT_KEY_DOWN:
    case SDL_EVENT_KEY_UP: return "key";
    case SDL_EVENT_TEXT_EDITING: return "composition";
    case SDL_EVENT_TEXT_INPUT: return "text";
    case SDL_EVENT_MOUSE_MOTION: return "motion";
    case SDL_EVENT_MOUSE_BUTTON_DOWN: return "press";
    case SDL_EVENT_MOUSE_BUTTON_UP: return "release";
    case SDL_EVENT_MOUSE_WHEEL: return "wheel";
    default: return "other";
    }
}
}

bool Desktop::deliverTaskInput(TaskInputSlot slot, std::string_view policySlot, const SDL_Event &event, std::uint32_t now) {
    auto windows = _taskWindows.inputWindows(slot);
    if (windows.empty()) return false;

    if (event.type == SDL_EVENT_WINDOW_FOCUS_LOST || event.type == SDL_EVENT_WINDOW_FOCUS_GAINED) {
        for (auto *window : windows)
            if (window->inputEvent(event, now)) return true;
        return false;
    }
    if (!_inputRouting.task) return false;

    std::vector<ScriptValue> facts{std::string(policySlot), std::string(taskInputKind(event)), _messages.visible()};
    std::vector<TaskHandle> candidates;
    for (const auto *window : windows) {
        if (!window->active()) continue;
        candidates.push_back(window->task());
        facts.emplace_back(std::string(window->capability()));
    }
    if (candidates.empty()) return false;

    std::vector<TaskHandle> order;
    try {
        std::istringstream result(std::get<std::string>(_inputRouting.task->invoke("order", facts)));
        for (std::string token; result >> token;) {
            std::size_t index = 0;
            const auto [end, error] = std::from_chars(token.data(), token.data() + token.size(), index);
            if (error != std::errc{} || end != token.data() + token.size() || index == 0 || index > candidates.size())
                throw std::runtime_error("Unavailable task input binding");
            const auto task = candidates[index - 1];
            if (std::ranges::find(order, task) != order.end())
                throw std::runtime_error("Repeated task input binding");
            order.push_back(task);
        }
    } catch (const std::exception &error) {
        _inputRouting.task.reset();
        record(taskInputTarget, error.what());
        _viewFailure = true;
        return false;
    }

    for (auto task : order) {
        auto *window = _taskWindows.find(task);
        if (window && window->inputSlot() == slot && window->active() && window->inputEvent(event, now)) return true;
    }
    return false;
}

std::vector<Desktop::InputHandler> Desktop::selectEarlyInput(const ContentSet &content, bool recover) {
    constexpr InputHandler tracker = [](Desktop &d, const SDL_Event &event, std::uint32_t now, bool) {
        for (auto *view : d._taskWindows.inputWindows(TaskInputSlot::Document)) view->inputEvent(event, now);
        return false;
    };
    constexpr InputHandler notification = [](Desktop &d, const SDL_Event &event, std::uint32_t now, bool enter) {
        return d.deliverLocalInput(LocalInputSlot::Notification, event, now, enter);
    };
    constexpr InputHandler launcher = [](Desktop &d, const SDL_Event &event, std::uint32_t now, bool) {
        if (d._software) d._software->event(event, now);
        return false;
    };
    constexpr InputHandler memory = [](Desktop &d, const SDL_Event &event, std::uint32_t now, bool enter) {
        return d.deliverLocalInput(LocalInputSlot::Memory, event, now, enter);
    };
    static constexpr DesktopOperation<InputHandler> handlers[]{
        {"development-shortcut", deliverDevelopmentShortcut, false},
        {"remote-simulation", deliverSimulationInput, false},
        {"secondary-release", deliverSecondaryRelease, false},
        {"captured-pointer", deliverCapturedPointer, false},
        {"revelation-tracker", tracker},
        {"notification-pane", notification},
        {"software-launcher", launcher},
        {"memory-pane", memory},
        {"file-tool", [](Desktop &d, const SDL_Event &event, std::uint32_t now, bool) {
            if (!d.deliverTaskInput(TaskInputSlot::FileTool, "file-tool", event, now)) return false;
            return d.finishEarlyInput(EarlyInputRoute::FileTool, now);
        }},
        {"ip-lookup", [](Desktop &d, const SDL_Event &event, std::uint32_t now, bool) {
            if (!d.deliverTaskInput(TaskInputSlot::AddressEditor, "ip-lookup", event, now)) return false;
            return d.finishEarlyInput(EarlyInputRoute::IpLookup, now);
        }},
        {"remote-page", [](Desktop &d, const SDL_Event &event, std::uint32_t now, bool) {
            using RemoteEvent = ActiveRemotePage::EventResult;
            const auto result = d._remotePage.earlyEvent(d, event, now);
            if (result == RemoteEvent::Unhandled) return false;
            const auto route = result == RemoteEvent::HandledWithTaskRefresh
                ? EarlyInputRoute::RemotePageRefresh : EarlyInputRoute::RemotePage;
            return d.finishEarlyInput(route, now);
        }},
        {"composer-edit", [](Desktop &d, const SDL_Event &event, std::uint32_t now, bool enter) {
            return d.deliverLocalInput(LocalInputSlot::ComposerEdit, event, now, enter);
        }},
        {"public-form", [](Desktop &d, const SDL_Event &event, std::uint32_t now, bool enter) {
            return d.deliverEarlyRemoteForm(EarlyRemoteForm::PublicForm, event, now, enter);
        }},
        {"computer-menu", [](Desktop &d, const SDL_Event &event, std::uint32_t now, bool enter) {
            return d.deliverEarlyRemoteForm(EarlyRemoteForm::Computer, event, now, enter);
        }},
        {"public-service", [](Desktop &d, const SDL_Event &event, std::uint32_t now, bool enter) {
            return d.deliverEarlyRemoteForm(EarlyRemoteForm::PublicService, event, now, enter);
        }},
        {"password", [](Desktop &d, const SDL_Event &event, std::uint32_t now, bool) {
            auto *password = d._remotePage.get<PasswordScreenPage>();
            if (!password || !password->event(event, now)) return false;
            return d.finishEarlyInput(EarlyInputRoute::Password, now);
        }},
        {"composer-enter", [](Desktop &d, const SDL_Event &event, std::uint32_t now, bool enter) {
            return d.deliverLocalInput(LocalInputSlot::ComposerEnter, event, now, enter);
        }},
    };
    constexpr auto target = "hacker-elite:desktop-early-input";
    auto order = desktopInputOrder(content, target, "early", handlers, recover, [&] {
        record(target, "Invalid Desktop early input order; using recovery order");
    });
    const auto ordinary = std::ranges::find_if(order, [&](InputHandler handler) {
        return std::ranges::find(handlers, handler, &DesktopOperation<InputHandler>::action)->needsInputPreparation;
    });
    order.insert(ordinary, [](Desktop &d, const SDL_Event &, std::uint32_t now, bool) {
        for (const auto prepare : d._inputRouting.preparation) prepare(d, now);
        return false;
    });
    return order;
}

Desktop::EarlyInputServices Desktop::selectEarlyInputServices(const ContentSet &content, bool recover) {
    static constexpr DesktopOperation<EarlyInputService> operations[]{
        {"consume-actions", &Desktop::consume},
        {"report-errors", &Desktop::serviceErrors},
        {"task-views", &Desktop::serviceTasks},
    };
    static constexpr std::string_view routes[]{
        "notification-pane", "memory-pane", "composer-edit", "composer-enter", "public-form", "computer-menu",
        "public-service", "file-tool", "ip-lookup", "remote-page", "remote-page-refresh", "password",
    };
    static_assert(std::size(routes) == static_cast<std::size_t>(EarlyInputRoute::Count));
    constexpr auto target = "hacker-elite:desktop-early-input-services";
    constexpr auto recoveryTarget = "hacker-elite:desktop-early-input-services-recovery";
    const auto select = [&](std::string_view viewTarget) {
        EarlyInputServices orders;
        const auto view = content.activateView(viewTarget);
        for (std::size_t i = 0; i < std::size(routes); ++i) {
            const std::array<ScriptValue, 1> args{std::string(routes[i])};
            orders[i] = desktopSelection(std::get<std::string>(view->invoke("order", args)), operations);
        }
        return orders;
    };
    if (content.views().contains(target)) {
        try {
            return select(target);
        } catch (const std::exception &error) {
            if (!recover) throw std::runtime_error(std::string(target) + ": " + error.what());
            record(target, "Invalid Desktop early input service order; using recovery order");
        }
    }
    try {
        return select(recoveryTarget);
    } catch (const std::exception &error) {
        if (!recover) throw std::runtime_error(std::string(recoveryTarget) + ": " + error.what());
        record(recoveryTarget, error.what());
        EarlyInputServices emergency;
        emergency.fill({&Desktop::consume, &Desktop::serviceErrors, &Desktop::serviceTasks});
        return emergency;
    }
}

bool Desktop::finishEarlyInput(EarlyInputRoute route, std::uint32_t now) {
    for (const auto service : _inputRouting.earlyServices[static_cast<std::size_t>(route)]) {
        if (!live()) break;
        (this->*service)(now);
    }
    return true;
}

std::vector<Desktop::InputHandler> Desktop::selectFallbackInput(const ContentSet &content, bool recover) {
    static constexpr DesktopOperation<InputHandler> handlers[]{
        {"form", [](Desktop &d, const SDL_Event &event, std::uint32_t now, bool enter) {
            return d._remotePage.formEvent(d, event, now, enter);
        }},
        {"controls", [](Desktop &d, const SDL_Event &event, std::uint32_t, bool) {
            const bool handled = d._buttons.event(*d._renderer, event);
            if (handled) {
                if (auto *links = d.linksPage())
                    links->observeScrollInput(event);
            }
            return handled;
        }},
    };
    constexpr auto target = "hacker-elite:desktop-fallback-input";
    return desktopInputOrder(content, target, "fallback", handlers, recover, [&] {
        record(target, "Invalid Desktop fallback input order; using recovery order");
    });
}

std::vector<Desktop::InputFollowup> Desktop::selectInputFollowup(const ContentSet &content, bool recover) {
    static constexpr DesktopOperation<InputFollowup> operations[]{
        {"tutorial-pointer", [](Desktop &d, const SDL_Event &event, std::uint32_t) {
            for (auto *owner : d._taskWindows.pointerCaptures())
                owner->pointerEvent(event, d._messages.visible());
        }},
        {"composer-focus", [](Desktop &d, const SDL_Event &, std::uint32_t) {
            if (auto *pane = d.localFormPane())
                pane->synchronizeInput();
        }},
        {"consume-actions", [](Desktop &d, const SDL_Event &, std::uint32_t now) { d.consume(now); }},
        {"revelation-release", [](Desktop &d, const SDL_Event &, std::uint32_t) { d.serviceRevelationRelease(); }},
        {"report-errors", [](Desktop &d, const SDL_Event &, std::uint32_t now) { d.serviceErrors(now); }},
        {"task-views", [](Desktop &d, const SDL_Event &, std::uint32_t now) { d.serviceTasks(now); }},
    };
    constexpr auto target = "hacker-elite:desktop-input-followup";
    return desktopInputOrder(content, target, "followup", operations, recover, [&] {
        record(target, "Invalid Desktop input follow-up order; using recovery order");
    });
}

void Desktop::consumeLanViewRequest() {
    if (!_toolbar->takeLanViewRequest() || !live() || !_toolbar->ownsLanView(_session->state()->gateway.upgrades)) return;

    auto *retained = _lanNavigation.get();
    auto *remote = publicService();
    const bool hasRetained = retained && retained->currentLan();
    const bool hasRemote = remote && remote->currentLan();
    const bool modal = _messages.visible();
    const std::array<ScriptValue, 5> facts{
        modal, hasRetained, hasRemote, hasRetained && retained->lanViewOpen(), hasRemote && remote->lanViewOpen(),
    };
    try {
        const auto selected = std::get<std::string>(_requests.lanView->invoke("handle", facts));
        if (selected.empty()) return;
        if (modal) throw std::runtime_error("A dialog blocks the LAN View request");

        const std::string_view request = selected;
        const auto separator = request.find(':');
        const auto target = request.substr(0, separator);
        PublicServicePage *page = nullptr;
        if (target == "retained" && hasRetained) page = retained;
        if (target == "remote" && hasRemote) page = remote;
        if (!page) throw std::runtime_error("Selected LAN View target is unavailable");

        if (separator == std::string_view::npos) {
            page->setLanViewOpen(!page->lanViewOpen());
            return;
        }
        const auto action = request.substr(separator + 1);
        if (action != "open" && action != "close")
            throw std::runtime_error("Invalid LAN View action");
        page->setLanViewOpen(action == "open");
    } catch (const std::exception &error) {
        record("desktop.lan-view", error.what());
    }
}

std::vector<Desktop::RequestDelivery> Desktop::selectShellRequests(const ContentSet &content, bool recover) {
    static constexpr DesktopOperation<RequestDelivery> operations[]{
        {"logoff", [](Desktop &d, std::uint32_t) {
            if (d._header->takeLogoffRequest())
                d._logoff = true;
        }},
        {"toolbar", [](Desktop &d, std::uint32_t now) {
            auto action = d._toolbar->takeRequest();
            if (action)
                std::visit([&](auto &&pane) { d.request(LocalNavigation{std::move(pane)}, now); }, *action);
        }},
        {"lan-view", [](Desktop &d, std::uint32_t) { d.consumeLanViewRequest(); }},
        {"connection-analysis", [](Desktop &d, std::uint32_t now) {
            d.consumeLocalPane(LocalPane::Phase::Shell, now);
        }},
        {"notifications", [](Desktop &d, std::uint32_t now) {
            const auto notification = d._notifications->takeRequest();
            if (!notification || !d.live())
                return;
            const auto &state = *d._session->state();
            const auto [kind, index, id] = notification->entry;
            const bool current = kind == NotificationKind::Message
                ? index < state.messages.size() && state.messages[index].id == id
                : index < state.missions.size() && state.missions[index].id == id;
            if (current)
                d.request(LocalNavigation{*notification}, now);
        }},
        {"compact-map", [](Desktop &d, std::uint32_t now) {
            const auto request = d._map->takeRequest();
            if (request && d.admitsMapRequest(d._requests.maps.compact))
                d.request(*request, now);
        }},
        {"expanded-map", [](Desktop &d, std::uint32_t now) {
            const auto request = d._expanded ? d._expanded->takeRequest() : std::nullopt;
            if (request && d.admitsMapRequest(d._requests.maps.expanded))
                d.request(*request, now);
        }},
    };
    constexpr auto target = "hacker-elite:desktop-shell-requests";
    return desktopOrderWithRecovery(content, target, operations, recover, [&] {
        record(target, "Invalid Desktop shell request order; using recovery order");
    });
}

namespace {
constexpr auto earlyFormTarget = "hacker-elite:desktop-early-remote-form";
constexpr auto formInputTarget = "hacker-elite:desktop-form-input";
constexpr auto formInputRecoveryTarget = "hacker-elite:desktop-form-input-recovery";
}

Desktop::FormDelivery Desktop::checkedFormDelivery(std::string_view action, bool formAvailable, bool canIgnore) {
    if (action == "controls") return FormDelivery::Controls;
    if (action == "form" && formAvailable) return FormDelivery::Form;
    if (action == "ignore" && canIgnore) return FormDelivery::Ignore;
    throw std::runtime_error("Unavailable Desktop form delivery");
}

void Desktop::reportEarlyFormFailure() {
    _inputRouting.earlyForm.reset();
    _earlyFormRoute.reset();
    record(earlyFormTarget, "Invalid Desktop early remote form route; using fallback input");
}

Desktop::FormDelivery Desktop::evaluateEarlyFormDelivery(ScriptProgram &view, const EarlyFormContext &context) {
    const std::array<ScriptValue, 4> args{std::string(context.kind), context.enter, context.running, context.operation};
    const auto action = std::get<std::string>(view.invoke("route", args));
    return checkedFormDelivery(action, true, context.enter && !context.running);
}

Desktop::FormDelivery Desktop::selectEarlyFormDelivery(std::string_view kind, std::string_view operation, bool enter) {
    if (!_inputRouting.earlyForm) return FormDelivery::Controls;
    EarlyFormContext context{kind, std::string(operation), enter, _session->state()->speed > 0};
    if (_earlyFormRoute && _earlyFormRoute->first == context) return _earlyFormRoute->second;

    try {
        const auto delivery = evaluateEarlyFormDelivery(*_inputRouting.earlyForm, context);
        _earlyFormRoute.emplace(std::move(context), delivery);
        return delivery;
    } catch (const std::exception &) {
        reportEarlyFormFailure();
        return FormDelivery::Controls;
    }
}

bool Desktop::deliverEarlyRemoteForm(EarlyRemoteForm slot, const SDL_Event &event, std::uint32_t now, bool enter) {
    if (event.type != SDL_EVENT_KEY_DOWN || _messages.visible()) return false;

    const auto deliver = [&](std::string_view kind, std::string_view operation, auto send) {
        switch (selectEarlyFormDelivery(kind, operation, enter)) {
        case FormDelivery::Controls: return false;
        case FormDelivery::Ignore: return true;
        case FormDelivery::Form: break;
        }
        if (!send()) return false;
        static constexpr std::array routes{EarlyInputRoute::PublicForm, EarlyInputRoute::ComputerMenu,
                                           EarlyInputRoute::PublicService};
        return finishEarlyInput(routes.at(static_cast<std::size_t>(slot)), now);
    };

    switch (slot) {
    case EarlyRemoteForm::PublicForm:
        if (auto *gateway = _remotePage.get<HostedForm>(); gateway && !gateway->scoped())
            return deliver("gateway-form", gateway->form.operation(), [&] {
                gateway->form.event(event);
                return true;
            });
        if (auto *page = publicPage(); page && !page->input())
            return deliver("public-menu", page->routeName(), [&] {
                page->form.event(event);
                return true;
            });
        return false;
    case EarlyRemoteForm::Computer:
        if (auto *menu = computer())
            return deliver("computer", menu->routeName(), [&] {
                menu->event(event, now);
                return true;
            });
        return false;
    case EarlyRemoteForm::PublicService:
        if (auto *service = publicService(); service && !service->isContact() && !service->isSimulation()) {
            const auto operation = service->routeName();
            std::string_view kind = "service-page";
            if (!operation.empty()) kind = "routed-service";
            else if (service->isWelcome()) kind = "service-welcome";
            else if (service->isTopic()) kind = "service-topic";
            return deliver(kind, operation, [&] { return service->event(event, now); });
        }
        return false;
    }
    return false;
}

Desktop::InputRouting Desktop::selectInputRouting(const ContentSet &content, bool recover) {
    const auto load = [&](std::string_view target, const char *entry) {
        auto view = content.activateView(target);
        const std::array<std::string, 1> exports{entry};
        view->requireExports(exports);
        return view;
    };
    const auto select = [&](std::string_view target, const char *entry, auto report,
                            auto probe) -> std::unique_ptr<ScriptProgram> {
        try {
            auto view = load(target, entry);
            probe();
            return view;
        } catch (const std::exception &error) {
            if (!recover) throw std::runtime_error(std::string(target) + ": " + error.what());
            report(error);
            return {};
        }
    };

    InputRouting routing;
    constexpr auto reloadTrigger = "hacker-elite:desktop-reload-trigger";
    try {
        auto policy = content.activateView(reloadTrigger);
        const auto name = std::get<std::string>(policy->invoke("key"));
        const auto key = name.find('\0') == std::string::npos ? SDL_GetKeyFromName(name.c_str()) : SDLK_UNKNOWN;
        if (key == SDLK_UNKNOWN) throw std::runtime_error("Invalid Desktop reload key");
        routing.reloadKey = key;
    } catch (const std::exception &error) {
        if (!recover) throw;
        record(reloadTrigger, error.what());
        routing.reloadKey = SDLK_F5;
    }
    (void)select(secondaryReleaseTarget, "handle", [&](const auto &error) {
        record(secondaryReleaseTarget, error.what());
    }, [] {});
    routing.capture = select(pointerCaptureTarget, "route", [&](const auto &error) {
        record(pointerCaptureTarget, error.what());
    }, [] {});
    routing.remotePage = select(remotePageInputTarget, "route", [&](const auto &error) {
        record(remotePageInputTarget, error.what());
    }, [] {});
    const auto probeLocal = [&](std::string_view target) {
        const auto *pane = localFormPane();
        if (recover || !_localInputFacts || !pane) return;
        const auto &[kind, enter, modal, cleanup, operation, snapshot] = *_localInputFacts;
        if (std::get<std::string>(kind) == pane->kind() && std::get<std::string>(operation) == pane->operation() &&
            std::get<std::string>(snapshot) == pane->snapshot())
            evaluateLocalInput(*load(target, "route"), *_localInputFacts);
    };
    routing.local = select(localInputTarget, "route", [&](const auto &) { reportLocalInputFailure(); }, [&] {
        probeLocal(localInputTarget);
    });
    routing.localRecovery = select(localInputRecoveryTarget, "route", [&](const auto &error) {
        record(localInputRecoveryTarget, error.what());
    }, [&] { probeLocal(localInputRecoveryTarget); });
    routing.task = select(taskInputTarget, "order", [&](const auto &error) { record(taskInputTarget, error.what()); }, [] {});
    routing.preparation = selectInputPreparation(content, recover);
    routing.early = selectEarlyInput(content, recover);
    routing.earlyServices = selectEarlyInputServices(content, recover);
    const auto probeForm = [&](std::string_view target) {
        if (!recover && _formInputRoute)
            evaluateFormDelivery(*load(target, "route"), _formInputRoute->first);
    };
    routing.form = select(formInputTarget, "route", [&](const auto &) { reportFormInputFailure(); }, [&] {
        probeForm(formInputTarget);
    });
    routing.formRecovery = select(formInputRecoveryTarget, "route", [&](const auto &error) {
        record(formInputRecoveryTarget, error.what());
    }, [&] { probeForm(formInputRecoveryTarget); });
    routing.earlyForm = select(earlyFormTarget, "route", [&](const auto &) { reportEarlyFormFailure(); }, [&] {
        if (!recover && _earlyFormRoute)
            evaluateEarlyFormDelivery(*load(earlyFormTarget, "route"), _earlyFormRoute->first);
    });
    routing.fallback = selectFallbackInput(content, recover);
    routing.followups = selectInputFollowup(content, recover);
    return routing;
}

void Desktop::reportFormInputFailure() {
    _inputRouting.form.reset();
    _formInputRoute.reset();
    record(formInputTarget, "Invalid Desktop form route; using recovery input");
}

Desktop::FormDelivery Desktop::evaluateFormDelivery(ScriptProgram &view, const FormInputContext &context) {
    static constexpr std::array<std::string_view, 6> names{
        "links", "computer", "quotes", "bank-account", "registration", "public-editor",
    };
    const std::array<ScriptValue, 5> args{
        std::string(names[static_cast<std::size_t>(context.owner)]), context.enter,
        context.running, context.modal, context.operation,
    };
    const auto action = std::get<std::string>(view.invoke("route", args));
    const bool publicEditor = context.owner == FormInput::PublicEditor;
    const bool pausedEnter = publicEditor && !context.modal && context.enter && !context.running;
    return checkedFormDelivery(action, !(publicEditor && context.modal) && !pausedEnter, pausedEnter);
}

Desktop::FormDelivery Desktop::selectFormDelivery(FormInput owner, std::string_view operation, bool enter) {
    FormInputContext context{owner, std::string(operation), enter, _session->state()->speed > 0, _messages.visible()};
    if (_formInputRoute && _formInputRoute->first == context) return _formInputRoute->second;

    const auto route = [&](ScriptProgram &view) {
        const auto delivery = evaluateFormDelivery(view, context);
        _formInputRoute.emplace(std::move(context), delivery);
        return delivery;
    };
    if (_inputRouting.form) {
        try {
            return route(*_inputRouting.form);
        } catch (const std::exception &) {
            reportFormInputFailure();
        }
    }
    if (_inputRouting.formRecovery) {
        try {
            return route(*_inputRouting.formRecovery);
        } catch (const std::exception &error) {
            _inputRouting.formRecovery.reset();
            _formInputRoute.reset();
            record(formInputRecoveryTarget, error.what());
        }
    }
    return FormDelivery::Controls;
}

void Desktop::updateLocalForm(std::string_view expectedKind) {
    auto *pane = localFormPane();
    if (!pane) return;
    const auto kind = pane->kind();
    if (!expectedKind.empty() && kind != expectedKind) return;

    if (pane->isConnectionAnalysis()) {
        try {
            pane->update(_now);
        } catch (const std::exception &error) {
            _localPane.reset();
            _toolbar->setSelection(HudToolbar::ClosePane{});
            record("desktop.connection-analysis", error.what());
        }
        return;
    }

    const bool registered = kind == "registered";
    pane->update(_now, !registered || _buttonAnimations);
    if (registered) {
        if (auto error = pane->takeError())
            record(pane->diagnosticSource(), *error);
    }
}

namespace {
constexpr auto remotePriorityTarget = "hacker-elite:desktop-remote-presentation";
}

void Desktop::reportRemotePriorityFailure() {
    _framePolicies.remotePriority.reset();
    _remotePriorityResult.reset();
    record(remotePriorityTarget, "Invalid Desktop remote presentation priority; updating retained LAN first");
}

bool Desktop::remoteUpdatesFirst() {
    if (!_framePolicies.remotePriority) return false;
    const auto kind = _remotePage.kind();
    if (_remotePriorityResult && _remotePriorityResult->first == kind)
        return _remotePriorityResult->second;

    const std::array<ScriptValue, 1> facts{std::string(kind)};
    try {
        const auto result = std::get<bool>(_framePolicies.remotePriority->invoke("remote_first", facts));
        _remotePriorityResult.emplace(kind, result);
        return result;
    } catch (const std::exception &) {
        reportRemotePriorityFailure();
        return false;
    }
}

Desktop::HudUpdates Desktop::selectHudUpdates(const ContentSet &content) {
    constexpr HudUpdate moveNotifications = [](Desktop &d, std::uint32_t now) {
        d.updateHudNotifications(now, false);
    };
    constexpr HudUpdate refreshNotifications = [](Desktop &d, std::uint32_t now) {
        d.updateHudNotifications(now, true);
    };
    static constexpr DesktopOperation<HudUpdate> operations[]{
        {"toolbar", [](Desktop &d, std::uint32_t now) { d._toolbar->update(now, d._buttonAnimations); }},
        {"header", [](Desktop &d, std::uint32_t now) {
            d._header->update(now, sessionHudHeader(*d._session->state()));
        }},
        {"notification-motion", moveNotifications},
        {"notifications", refreshNotifications},
    };
    constexpr auto target = "hacker-elite:desktop-hud-update";
    const auto view = content.activateView(target);
    HudUpdates plans;
    for (const bool running : {false, true}) {
        const std::array<ScriptValue, 1> args{running};
        auto order = desktopSelection(std::get<std::string>(view->invoke("order", args)), operations);
        if (std::ranges::find(order, moveNotifications) != order.end() &&
            std::ranges::find(order, refreshNotifications) != order.end())
            throw std::runtime_error("Desktop HUD update ordered notifications twice");
        plans[running] = std::move(order);
    }
    return plans;
}

void Desktop::updateHudNotifications(std::uint32_t now, bool refresh) {
    const auto &published = *_session->state();
    std::optional<HudNotificationState> notifications;
    if (refresh && !sameHudNotifications(_notifications->published(), published))
        notifications.emplace(sessionHudNotifications(published));
    _notifications->update(now, refresh, std::move(notifications), _buttonAnimations);
}

std::vector<ScriptHostFunction> Desktop::presentationUpdateHosts(bool probe) {
    const auto update = [this, probe](auto action) {
        return [this, probe, action](auto) -> ScriptValue {
            if (probe) return {};
            if (!_updatingFrame) throw std::logic_error("Desktop presentation update is inactive");
            if (live()) action(_now);
            return {};
        };
    };
    const auto updateLayout = [this](auto now) {
        if (_layout && _layout->animating()) _layout->update(now);
    };
    const auto localFormFact = [this, probe](auto fact) {
        return [this, probe, fact](auto) -> ScriptValue {
            if (!probe) {
                if (!_updatingFrame) throw std::logic_error("Desktop presentation update is inactive");
                _localFormScheduledByView = true;
            }
            const auto *pane = live() ? localFormPane() : nullptr;
            return pane ? std::string((pane->*fact)()) : std::string{};
        };
    };
    using enum ScriptKind;
    return {
        {"hud", {}, Nil, update([this](auto now) {
            for (const auto step : _framePolicies.hudUpdates[_session->state()->speed != 0])
                step(*this, now);
        })},
        {"expanded_map", {}, Nil, update([this](auto now) { if (_expandedActive) _expanded->update(now); })},
        {"compact_map", {}, Nil, update([this](auto now) { if (!_expandedActive && !_layout) _map->update(now); })},
        {"launcher", {}, Nil, update([this](auto now) { if (_software) _software->update(now); })},
        {"active_local_form", {}, String, localFormFact(&LocalFormPane::kind)},
        {"local_form_operation", {}, String, localFormFact(&LocalFormPane::operation)},
        {"local_form_snapshot", {}, String, localFormFact(&LocalFormPane::snapshot)},
        {"local_form_update_phase", {}, String, localFormFact(&LocalFormPane::updatePhase)},
        {"update_local_form", {}, Nil, update([this](auto) {
            _localFormScheduledByView = true;
            updateLocalForm();
        })},
        {"gateway_layout", {}, Nil, update(updateLayout)},
        {"finance", {}, Nil, update([this](auto) { updateLocalForm("finance"); })},
        {"inspection", {}, Nil, update([this, updateLayout](auto now) {
            updateLocalForm("inspection");
            updateLayout(now);
            updateLocalForm("connection-analysis");
        })},
        {"notification_pane", {}, Nil, update([this](auto) { updateLocalForm("notification"); })},
        {"composer", {}, Nil, update([this](auto) { updateLocalForm("composer"); })},
        {"memory", {}, Nil, update([this](auto) { updateLocalForm("memory"); })},
        {"links", {}, Nil, update([this](auto now) { if (auto *pane = linksPage()) pane->update(now); })},
        {"public_form", {}, Nil, update([this](auto now) {
            if (auto *pane = publicPage()) pane->update(now, _buttonAnimations);
        })},
        {"remote", {}, Nil, update([this](auto now) { _remotePage.update(now); })},
        {"lan", {}, Nil, update([this](auto now) { if (_lanNavigation) _lanNavigation->update(now); })},
        {"bank_account", {}, Nil, update([this](auto now) { if (auto *pane = bankAccount()) pane->advance(now); })},
    };
}

ScriptHostFunction Desktop::frameOperation(const char *name, std::uint32_t &used, std::uint32_t bit,
                                            std::function<void()> action) {
    return {name, {}, ScriptKind::Boolean, [this, &used, bit, action = std::move(action)](auto) -> ScriptValue {
        if (!_updatingFrame) throw std::logic_error("Desktop frame update is inactive");
        if (!live()) return false;
        if (used & bit) throw std::logic_error("Desktop operation already ran this frame");
        used |= bit;
        action();
        return live();
    }};
}

std::vector<ScriptHostFunction> Desktop::serviceUpdateHosts() {
    std::vector<ScriptHostFunction> operations;
    const auto add = [&](const char *name, auto action) {
        const auto bit = std::uint32_t{1} << operations.size();
        operations.push_back(frameOperation(name, _frameServicesUsed, bit, action));
    };
    add("consume_actions", [this] { consume(_now); });
    add("revelation_release", [this] { serviceRevelationRelease(); });
    add("report_errors", [this] { serviceErrors(_now); });
    add("dialler", [this] { updateDialler(_now); });
    add("gateway_form", [this] { updateGatewayForm(_now); });
    add("prepare_task_views", [this] { serviceTasks(_now); });
    add("deferred_campaign_tasks", [this] { serviceDeferredCampaignTasks(); });
    add("tick_tasks", [this] { tickTasks(); });
    add("refresh_task_views", [this] { serviceTasks(_now); });
    add("dialogs", [this] { _messages.update(_now); });
    add("tooltips", [this] { _buttons.updateTooltip(_now); });

    return operations;
}

std::vector<ScriptHostFunction> Desktop::frameUpdateHosts() {
    auto timers = frameOperation("presentation_timers", _frameOperationsUsed, 1u << 0, [this] {
        _remotePage.dispatchPresentationTimers(_now);
    });
    auto legacyTimers = timers;
    legacyTimers.name = "lan_radio_timers";
    return {
        std::move(timers), std::move(legacyTimers),
        frameOperation("update_world", _frameOperationsUsed, worldUpdateOperation, [this] { serviceSecurity(); }),
        frameOperation("update_presentation", _frameOperationsUsed, 1u << 2, [this] { updatePresentation(); }),
        frameOperation("service_desktop", _frameOperationsUsed, 1u << 3, [this] {
            _frameServicesUsed = 0;
            invokeFrameUpdate(_framePolicies.services, "desktop-services", "Desktop service update failed");
            if (!_framePolicies.services && live() && _viewFailure) serviceErrors(_now);
        }),
    };
}

Desktop::FramePolicies Desktop::selectFramePolicies(const ContentSet &content, bool validate) {
    constexpr auto selector = "hacker-elite:desktop-frame-policies";
    using enum ScriptKind;
    struct Targets {
        std::string frame, presentation, services;
    };
    std::optional<Targets> selected;
    const auto policy = content.activateView(selector, {{
        "bind", {String, String, String}, Nil, [&](auto args) -> ScriptValue {
            if (selected) throw std::runtime_error("Desktop frame policies already selected");
            for (const auto &argument : args) {
                if (!content.canReferenceView(selector, std::get<std::string>(argument)))
                    throw std::runtime_error("Selected Desktop frame policy is unavailable");
            }
            selected.emplace(Targets{std::get<std::string>(args[0]), std::get<std::string>(args[1]),
                                     std::get<std::string>(args[2])});
            return {};
        },
    }});
    if (!std::holds_alternative<std::monostate>(policy->invoke("select", {})) || !selected)
        throw std::runtime_error("Desktop frame policies must be selected together");

    const auto activate = [&](std::string_view target, const char *entry, std::vector<ScriptHostFunction> hosts = {}) {
        auto view = content.activateView(target, std::move(hosts));
        const std::array<std::string, 1> exports{entry};
        view->requireExports(exports);
        return view;
    };
    const auto checkUpdate = [](ScriptProgram &view, std::string_view target, std::span<const ScriptValue> facts = {}) {
        if (view.invoke("update", facts) != ScriptValue{std::string("updated")})
            throw std::runtime_error(std::string(target) + ": invalid live frame result");
    };
    const auto probeOperations = [&](std::string_view target, std::vector<ScriptHostFunction> hosts,
                                     bool requireWorldUpdate) {
        std::set<std::string> called;
        for (auto &host : hosts) {
            host.call = [&, name = host.name](auto) -> ScriptValue {
                const auto operation = name == "lan_radio_timers" ? "presentation_timers" : name;
                if (!called.insert(operation).second)
                    throw std::logic_error("Desktop operation already ran this frame");
                return true;
            };
        }
        auto view = activate(target, "update", std::move(hosts));
        checkUpdate(*view, target);
        if (requireWorldUpdate && !called.contains("update_world"))
            throw std::runtime_error("Desktop frame omitted world update");
    };

    FramePolicies policies;
    bool remoteFirst = false;
    try {
        policies.remotePriority = activate(remotePriorityTarget, "remote_first");
        if (validate) {
            auto probe = activate(remotePriorityTarget, "remote_first");
            const std::array<ScriptValue, 1> facts{std::string(_remotePage.kind())};
            remoteFirst = std::get<bool>(probe->invoke("remote_first", facts));
        }
    } catch (const std::exception &) {
        if (validate) throw;
        reportRemotePriorityFailure();
    }

    if (validate) {
        const std::array<ScriptValue, 4> facts{
            _session->state()->speed != 0, _expandedActive, bool(_layout), remoteFirst,
        };
        auto presentation = activate(selected->presentation, "update", presentationUpdateHosts(true));
        checkUpdate(*presentation, selected->presentation, facts);
        probeOperations(selected->services, serviceUpdateHosts(), false);
        probeOperations(selected->frame, frameUpdateHosts(), true);
    }
    policies.presentation = activate(selected->presentation, "update", presentationUpdateHosts());
    policies.services = activate(selected->services, "update", serviceUpdateHosts());
    policies.frame = activate(selected->frame, "update", frameUpdateHosts());
    policies.redrawSources = selectFrameActivity(content);
    policies.soundOrders = selectSoundOrders(content, !validate);
    policies.hudUpdates = selectHudUpdates(content);
    return policies;
}

void Desktop::invokeFrameUpdate(std::unique_ptr<ScriptProgram> &program, std::string_view target,
                                const char *failure, std::span<const ScriptValue> arguments) {
    if (!program || !live()) return;
    const bool nested = std::exchange(_updatingFrame, true);
    try {
        const auto result = std::get<std::string>(program->invoke("update", arguments));
        if (&program == &_framePolicies.frame && live() && !(_frameOperationsUsed & worldUpdateOperation))
            throw std::runtime_error("Desktop frame omitted world update");
        if (result != "updated" && (result != "retired" || live()))
            throw std::runtime_error("Invalid Desktop frame update result");
    } catch (const std::exception &) {
        program.reset();
        record(target, failure);
        _viewFailure = true;
    }
    _updatingFrame = nested;
}

void Desktop::updatePresentation() {
    const std::array<ScriptValue, 4> facts{
        _session->state()->speed != 0, _expandedActive, bool(_layout), remoteUpdatesFirst(),
    };
    _localFormScheduledByView = false;
    invokeFrameUpdate(_framePolicies.presentation, "desktop-update", "Desktop presentation update failed", facts);
    // Older replacements leave registered form updates to the host.
    if (live() && !_localFormScheduledByView) updateLocalForm("registered");
}

void Desktop::update(std::uint32_t now) {
    if (!live())
        return;
    _now = now;
    _frameOperationsUsed = 0;
    invokeFrameUpdate(_framePolicies.frame, "desktop-frame", "Desktop frame update failed");
    if (_framePolicies.frame || !live()) return;
    _worldUpdates.discard();
    serviceErrors(now);
    _messages.update(now);
}

void Desktop::tickTasks() {
    try {
        const auto campaign = campaignTaskServices();
        if (_taskClock) _session->updateTasks(_taskClock, tutorialObservation(), &campaign);
        else _session->updateTasks([this] { return _now; }, tutorialObservation(), &campaign);
    } catch (Debug::DiagnosticError &error) {
        error.report.frames.emplace_back("Desktop task update");
        error.report.log();
        if (!_taskDiagnostic)
            _taskDiagnostic = DiagnosticNotice{error.report.reference, std::move(error.report.code)};
        _diagnosticFailure = true;
    } catch (const std::exception &error) {
        record("tasks", error.what());
        _taskFailure = true;
    }
}

namespace {
struct CampaignFeedback {
    std::optional<PlaySound> cue;
    std::optional<std::pair<CatalogSelection, CatalogSelection>> notice;
};

CampaignFeedback campaignFeedback(const CatalogLoginData &shared, std::string_view event) {
    using enum ScriptKind;
    constexpr auto target = "hacker-elite:campaign-task-feedback";
    const auto &content = *shared.content;
    CampaignFeedback feedback;
    const std::array<ScriptValue, 1> args{std::string(event)};
    const auto result = content.invokeView(target, "handle", args, {
        ViewAudio::cue("play", feedback.cue),
        {"notice", {String, String}, Nil, [&](auto values) -> ScriptValue {
            if (feedback.notice || event == "revelation-release")
                throw std::runtime_error("Invalid campaign task notice");
            const auto lookup = [&](const ScriptValue &key) {
                return content.viewText(target, shared.locale, ViewArguments::string(key));
            };
            feedback.notice.emplace(lookup(values[0]), lookup(values[1]));
            return {};
        }}
    });
    if (result != event) throw std::runtime_error("Unexpected campaign feedback result");
    return feedback;
}

std::string_view faithFeedbackEvent(FaithOutcome outcome) {
    switch (outcome) {
    case FaithOutcome::Waiting: return "faith-waiting";
    case FaithOutcome::NoRevelation: return "faith-absent";
    case FaithOutcome::Purged: return "faith-purged";
    }
    throw std::logic_error("Unknown Faith outcome");
}
}

void Desktop::serviceRevelationRelease() {
    if (!live() || !_session->pendingRevelationReleases())
        return;

    const auto batch = _session->dispatchRevelationReleases(*_shared->content,
        [this] { return _taskClock ? _taskClock() : _now; });
    for (std::size_t i = 0; i < batch.launched; ++i) {
        try {
            auto feedback = campaignFeedback(*_shared, "revelation-release");
            if (feedback.cue) _sounds.stage(std::move(*feedback.cue));
            _sounds.preparePublication();
            _sounds.publish();
        } catch (const std::exception &error) {
            _sounds.discardStaged();
            record("desktop.campaign-feedback", error.what());
            _viewFailure = true;
        }
    }
    if (batch.launchError)
        record("desktop.revelation-release", *batch.launchError);
    if (batch.dispatchFailed) {
        record("hacker-elite:tasks.revelation-dispatch", "Revelation release dispatch failed");
        _taskFailure = true;
    }
}

void Desktop::serviceDeferredCampaignTasks() {
    if (live())
        _session->dispatchDeferredCampaignTasks(campaignTaskServices());
}

CampaignTaskServices Desktop::campaignTaskServices() {
    return {
        *_shared->content,
        [this] { return _worldUpdates.backgroundPending(); },
        [this](SessionSecurityChange &change) { publishGatewayDestruction(change); },
        [this](const CampaignTaskResult &result) { presentCampaignTask(result); },
    };
}

void Desktop::presentCampaignTask(const CampaignTaskResult &result) {
    if (const auto *failure = std::get_if<CampaignTaskFailure>(&result)) {
        using enum CampaignTaskStage;
        switch (failure->stage) {
        case DeferredOrder: record("hacker-elite:tasks.campaign-deferred", failure->error); break;
        case Routing: record("desktop.campaign-task-routing", failure->error); break;
        case Faith: record("desktop.faith", failure->error); break;
        case GatewayLoss: record("desktop.revelation-release", failure->error); break;
        }
        if (failure->cleanupError)
            record("tasks", *failure->cleanupError);
        _taskFailure = true;
        return;
    }

    const auto *faith = std::get_if<FaithOutcome>(&result);
    if (!faith) return;
    try {
        auto feedback = campaignFeedback(*_shared, faithFeedbackEvent(*faith));
        if (feedback.cue) _taskSounds.emplace_back(std::move(*feedback.cue));
        if (feedback.notice)
            _messages.show(feedback.notice->first, feedback.notice->second, _now);
    } catch (const std::exception &error) {
        record("desktop.campaign-feedback", error.what());
        _viewFailure = true;
    }
}
std::optional<HudNotifications::Change> Desktop::prepareWorldPresentation(const SessionState &after) {
    const auto &before = *_session->state();
    auto *pane = localFormPane();
    bool needsNotifications = !sameHudNotifications(_notifications->published(), after);
    const bool finance = pane && pane->isFinance();
    const bool status = pane && pane->isStatus();
    const bool accountChanged = before.account != after.account;
    const auto financeChanged = [&] { return before.financial != after.financial; };
    const bool activeFinanceChanged = finance && financeChanged();
    const bool uplinkChanged = before.uplinkRating != after.uplinkRating;
    const bool neuromancerChanged = before.neuromancerRating != after.neuromancerRating;
    bool financePending = finance && (accountChanged || activeFinanceChanged);
    bool statusPending = status && (uplinkChanged || neuromancerChanged);
    if (!needsNotifications && !financePending && !statusPending) return {};

    std::optional<HudNotifications::Change> notifications;
    const auto prepare = [](bool &needed, auto action) {
        return [&needed, action](auto) -> ScriptValue {
            if (!needed) throw std::runtime_error("Duplicate or unavailable world refresh");
            action();
            needed = false;
            return {};
        };
    };
    std::string paneKind;
    if (finance) paneKind = "finance";
    else if (status) paneKind = "status";
    const std::array<ScriptValue, 12> args{
        needsNotifications, financePending, statusPending, finance && accountChanged, activeFinanceChanged,
        status && uplinkChanged, status && neuromancerChanged,
        std::move(paneKind),
        accountChanged, finance ? activeFinanceChanged : financeChanged(), uplinkChanged, neuromancerChanged,
    };
    using enum ScriptKind;
    const auto result = _shared->content->invokeView("hacker-elite:desktop-world-refresh", "handle", args, {
        {"prepare_notifications", {}, Nil, prepare(needsNotifications, [&] {
            notifications.emplace(_notifications->prepareChange(sessionHudNotifications(after), _now));
        })},
        {"prepare_finance", {}, Nil, prepare(financePending, [&] { pane->preflight(after); })},
        {"prepare_status", {}, Nil, prepare(statusPending, [&] {
            pane->preflight({after.uplinkRating, after.neuromancerRating});
        })},
    });
    std::string_view expected = "prepared";
    if (financePending) expected = "finance-poll";
    if (statusPending) expected = "status-reopen";
    if (result != expected || needsNotifications)
        throw std::runtime_error("Incomplete world refresh preparation");
    return notifications;
}
void Desktop::publishMail(PreparedSessionCommand &change) {
    auto notifications = prepareWorldPresentation(change.state());
    change.commit(*_session);
    if (notifications) _notifications->publishChange(*notifications);
}
std::optional<NotificationIdentity> Desktop::selectMailNotification(std::string_view policy,
                                                                    const SessionState &candidate) {
    using enum ScriptKind;
    std::optional<NotificationIdentity> selected;
    const std::array<ScriptValue, 2> facts{
        std::int64_t(candidate.messages.size()), std::int64_t(candidate.missions.size()),
    };
    const auto choose = [&](auto args) -> ScriptValue {
        if (selected) throw std::runtime_error("Duplicate mail handoff destination");
        const auto &kind = ViewArguments::string(args[0]);
        if (kind == "message") {
            const auto index = ViewArguments::number(args[1], 1, candidate.messages.size()) - 1;
            selected = {NotificationKind::Message, std::uint32_t(index), candidate.messages[index].id};
        } else if (kind == "mission") {
            const auto index = ViewArguments::number(args[1], 1, candidate.missions.size()) - 1;
            selected = {NotificationKind::Mission, std::uint32_t(index), candidate.missions[index].id};
        } else {
            throw std::runtime_error("Invalid mail handoff notification kind");
        }
        return {};
    };
    const auto result = _shared->content->invokeView(policy, "handle", facts,
                                                    {{"open_notification", {String, Integer}, Nil, choose}});
    if (result != (selected ? "notification" : "close"))
        throw std::runtime_error("Invalid mail handoff");
    return selected;
}

void Desktop::publishMailHandoff(PreparedSessionCommand &change, std::string_view policy,
                                 std::string_view currentPane, std::optional<PlaySound> cue) {
    const auto &candidate = change.state();
    const auto selected = selectMailNotification(policy, candidate);
    ButtonManager::Replacement replacement(_buttons, _localPane.registrations());
    ActiveLocalPane next;
    if (selected) {
        auto [reader, phase] = prepareNotification(*selected, currentPane, &candidate);
        next.install(std::move(reader), phase);
    }
    if (cue) {
        _sounds.stage(*cue);
        _sounds.preparePublication();
    }
    auto notifications = prepareWorldPresentation(candidate);
    if (notifications)
        notifications->select(selected);
    else if (selected && !_notifications->current(*selected))
        throw std::runtime_error("Mail handoff requires a current notification");

    change.commit(*_session);
    if (notifications)
        _notifications->publishChange(*notifications);
    else
        _notifications->setSelection(selected);
    // The accepted Send already owns the cleared draft. Retiring the editor
    // through ordinary navigation would store its old fields over that result.
    _localPane = std::move(next);
    _toolbar->setSelection(HudToolbar::ClosePane{});
    replacement.commit();
    if (cue) _sounds.publish();
}

void Desktop::abandonMission(NotificationIdentity entry) {
    const auto *pane = notificationPane();
    if (!pane || !pane->isMission() || pane->entry() != entry || !live() || _messages.visible()) return;
    if (!_notifications->current(entry)) { request(LocalNavigation{LocalAction::Close}, _now); return; }
    try {
        auto change = prepareSessionCommand(*_session, AbandonSessionMission{entry.id});
        publishMailHandoff(change, "hacker-elite:mission-abandonment-handoff", "mission", pane->closeSound());
    } catch (const std::exception &error) {
        _sounds.discardStaged();
        record("desktop.mission.abandon", error.what());
        _mailFailure = true;
    }
}
void Desktop::deleteMail(LocalPane::DeleteMessage deletion, std::uint32_t now) {
    const auto *pane = notificationPane();
    if (!live() || _navigationFailed || _messages.visible() ||
        !pane || pane->isMission() || pane->entry() != deletion.entry || deletion.revision != _session->revision())
        return;
    if (!pane->current()) {
        request(LocalNavigation{LocalAction::Close}, now);
        return;
    }
    try {
        auto change = prepareSessionCommand(*_session,
            DeleteInboxMessage{deletion.revision, deletion.entry.index, deletion.entry.id});
        publishMailHandoff(change, "hacker-elite:mail-deletion-handoff", "message", pane->closeSound());
        _worldUpdates.discard();
    } catch (const std::exception &error) {
        _sounds.discardStaged();
        record("desktop.mail.delete", error.what());
        _mailFailure = true;
    }
}
void Desktop::sendMail(SessionDraft draft) {
    if (!composer() || !live() || _messages.visible()) return;
    try {
        auto change = prepareSessionCommand(*_session, SendSessionMail{std::move(draft), _shared->locale});
        publishMailHandoff(change, "hacker-elite:composer-send-handoff", _toolbar->selection());
    } catch (const std::exception &error) {
        record("desktop.compose.send", error.what());
        _mailFailure = true;
    }
}
void Desktop::acceptWorldUpdate(WorldUpdateId id) {
    if (!_worldUpdates.reply(id, WorldUpdateDecision::Accept))
        throw std::logic_error("World update proposal is no longer current");
}

void Desktop::publishTerminalWorld(WorldUpdateId id, const SessionState &after) {
    if (!_terminalPublication || !_shared->sessions)
        throw std::logic_error("Terminal presenter is unavailable");
    bool accepted = false;
    _terminalPublication(LiveEnding::Fatal, after, _now, [this, id, &accepted] {
        auto result = _worldUpdates.acceptTerminal(id, *_shared->sessions, *_shared->content);
        accepted = true;
        return result;
    });
    if (!accepted)
        throw std::logic_error("Terminal presenter did not accept the world update");
}

void Desktop::publishRemoteWorld(const SessionSecurityChange &change, const SessionState &after,
                                 std::span<const PlotMailDelivery> mailDeliveries, const std::function<void()> &accept) {
    const auto replace = [&](std::string_view operation, auto makePage) {
        RemotePageReplacement replacement(*this, operation, RemotePageReplacement::SourceControls::Replace,
                                          ExpandedMapHandoff::Select, "world");
        auto page = makePage();
        page->draw();
        accept();
        replacement.publish(std::move(page), "world");
    };

    const auto *beforeSite = after.connected ? _session->state()->computerAt(after.route.back()) : nullptr;
    const auto *afterSite = beforeSite ? after.computerAt(after.route.back()) : nullptr;
    const bool closed = change.dispatchesWorld() && afterSite && afterSite->siteNotice && !beforeSite->siteNotice;
    const bool revoked = change.revokesAuthentication();
    if (closed || revoked) {
        const auto site = connectedRemoteComputerKind(*_shared->content, *_session, after);
        const bool hadPrincipal = bool(_session->remotePrincipal());
        const std::array<ScriptValue, 4> args{
            site ? std::string(remoteSiteKey(*site)) : std::string{}, closed, revoked, hadPrincipal
        };
        const auto operation = _shared->content->invokeView("hacker-elite:remote-world-replacement", "handle", args, {});
        const bool challenge = revoked && site == RemoteComputerKind::Mainframe;
        const bool signIn = revoked && hadPrincipal &&
                            (site == RemoteComputerKind::CompanyInternal || site == RemoteComputerKind::FileServer);
        const auto selectView = [this](std::string_view target) { return selectedView(target); };

        if (closed || operation == "service.notice") {
            if (!closed || operation != "service.notice")
                throw std::runtime_error("Invalid remote site notice replacement");
            replace(operation, [&] {
                return std::make_unique<PublicServicePage>(*_renderer, *_shared, _buttons, _messages, *_session, after,
                    _now, PublicServicePage::Entry::Welcome, std::nullopt, std::nullopt, selectView, operation,
                    std::nullopt, _toolbar->ownsLanView(after.gateway.upgrades));
            });
        } else if (operation == "challenges" || operation == "mainframe.challenges") {
            if (!challenge) throw std::runtime_error("Invalid remote challenge replacement");
            HighSecurityPage::FormRoute route = std::string_view(operation);
            if (operation == "challenges") route = HighSecurityPage::ChallengeEntry::SecurityReset;
            replace(operation, [&] {
                return std::make_unique<HighSecurityPage>(*_renderer, *_shared, _buttons, _messages, *_session, after,
                    HighSecurityPage::Kind::Parent, _now, 0, CypherGrid::Clock{}, selectView, route);
            });
        } else if (signIn) {
            auto screen = RemoteComputerPage::Screen::login(*_shared->content, *_session, after);
            if (operation != screen.operation)
                throw std::runtime_error("Invalid remote sign-in replacement");
            replace(operation, [&] {
                const auto *views = selectedView(operation);
                return std::make_unique<RemoteComputerPage>(*_renderer, *_shared, _buttons, _messages, *_session, after,
                    _now, std::move(screen), views);
            });
        } else if (challenge || !operation.empty()) {
            throw std::runtime_error("Invalid remote world replacement");
        }
        if (!operation.empty()) return;
    }

    auto *service = publicService();
    const bool personalMail = service && service->isPersonalMail() && !mailDeliveries.empty();
    const bool dispatched = change.dispatchesWorld();
    auto *view = dispatched ? _remotePage.get<RemoteView>() : nullptr;
    if (view && view->consoleView()) view = nullptr;
    if (!personalMail && !view) {
        accept();
        return;
    }

    const std::array<ScriptValue, 2> args{personalMail, bool(view)};
    const auto route = _shared->content->invokeView("hacker-elite:remote-world-refresh", "handle", args, {});
    if (route == "personal-mail" && personalMail)
        service->publishPersonalMail(after, mailDeliveries, accept);
    else if (route == "remote-view" && view)
        view->publishWorld(after, accept);
    else
        throw std::runtime_error("Invalid remote world refresh route");
}

void Desktop::publishWorldViews(WorldUpdateId id, const SessionSecurityChange &change, const SessionState &after,
                                LocalFormPane *memory) {
    const std::function<void()> accept = [&] { acceptWorldUpdate(id); };
    const auto mailDeliveries = change.personalMailDeliveries();
    const auto publishRemote = [&] { publishRemoteWorld(change, after, mailDeliveries, accept); };
    if (memory)
        memory->publishWorld(after, publishRemote);
    else
        publishRemote();
}

void Desktop::serviceSecurity() {
    const char *stage = "evaluation";
    std::optional<WorldUpdateId> proposal;
    try {
        proposal = _worldUpdates.advance(_now);
        if (!proposal)
            return;

        const auto id = *proposal;
        const auto &change = _worldUpdates.preview(id);
        const auto *after = change.preview();
        if (!after) {
            stage = "world-publication";
            acceptWorldUpdate(id);
            _securityFailureReported = false;
            return;
        }
        if (after->obituary) {
            stage = "terminal-publication";
            publishTerminalWorld(id, *after);
            return;
        }

        stage = "world-presentation";
        const bool disconnect = change.outcome() == SecurityCaughtOutcome::Disconnect;
        const bool dispatched = change.dispatchesWorld();
        bool refreshPending = dispatched;
        auto *memory = memoryPane();
        const auto completed = change.completedMissions();
        const bool alarm = change.lanAlarm();
        bool cuesPending = completed || alarm;
        std::optional<HudNotifications::Change> notifications;
        std::string route = "remote";
        if (refreshPending || cuesPending || disconnect) {
            const bool filesChanged = _session->state()->gateway.files != after->gateway.files;
            const bool legacyMemoryRefresh = !disconnect && dispatched && memory && filesChanged;
            const std::array<ScriptValue, 6> args{
                refreshPending, cuesPending, legacyMemoryRefresh, disconnect, bool(memory), filesChanged,
            };
            route = _shared->content->invokeView("hacker-elite:world-update-presentation", "handle", args, {
                {"prepare_refresh", {}, ScriptKind::Nil, [&](auto) -> ScriptValue {
                    if (!std::exchange(refreshPending, false))
                        throw std::runtime_error("Duplicate or unavailable world-update refresh");
                    if (auto prepared = prepareWorldPresentation(*after))
                        notifications.emplace(std::move(*prepared));
                    return {};
                }},
                {"prepare_cues", {}, ScriptKind::Nil, [&](auto) -> ScriptValue {
                    if (!std::exchange(cuesPending, false))
                        throw std::runtime_error("Duplicate or unavailable world-update cues");
                    const std::array<ScriptValue, 2> cueArgs{std::int64_t(completed), alarm};
                    const auto result = _shared->content->invokeView("hacker-elite:world-update-audio", "handle", cueArgs,
                                                                    {ViewAudio::play(_sounds)});
                    if (!result.empty())
                        throw std::runtime_error("World-update audio must return an empty string");
                    return {};
                }},
            });
            if (refreshPending || cuesPending)
                throw std::runtime_error("Incomplete world-update presentation");
            const bool validRoute = disconnect ? route == "disconnect"
                : route == "remote" || (route == "memory-and-remote" && dispatched && memory);
            if (!validRoute)
                throw std::runtime_error("Invalid world-update presentation route");
        }
        _sounds.preparePublication();

        if (route == "disconnect") {
            stage = "disconnect-presentation";
            auto disconnect = prepareDisconnect(after, change.lostLogins());
            stage = "disconnect-publication";
            installDisconnection(disconnect, [&] { acceptWorldUpdate(id); });
        } else {
            stage = "world-publication";
            publishWorldViews(id, change, *after, route == "memory-and-remote" ? memory : nullptr);
        }

        if (notifications)
            _notifications->publishChange(*notifications);
        _sounds.publish();
        _securityFailureReported = false;
    } catch (const std::exception &error) {
        if (proposal)
            _worldUpdates.reply(*proposal, WorldUpdateDecision::Reject);
        _sounds.discardStaged();
        if (!_securityFailureReported) {
            const auto &state = *_session->state();
            HE_DEBUG(1, Debug::Component::Tracing,
                     "World security update rejected stage=%s target=%s game-date=%u",
                     stage, state.route.empty() ? "none" : state.route.back().c_str(), state.date);
            record("world", error.what());
            _taskFailure = true;
            _securityFailureReported = true;
        }
    }
}

void Desktop::reportSaveFailure(std::uint32_t now, Debug::ErrorReference reference) {
    if (!_saveFailure) _saveFailure = reference;
    serviceErrors(now);
}
void Desktop::reportClockFailure(std::uint32_t now) {
    if (!_clockReported) {
        _clockReported = true;
        _clockFailure = true;
    }
    serviceErrors(now);
}
namespace {
constexpr auto taskFailureNoticeTarget = "hacker-elite:task-failure-notice";
constexpr auto desktopErrorNoticeTextTarget = "hacker-elite:desktop-error-notice-text";
constexpr auto desktopErrorNoticeSelectionTarget = "hacker-elite:desktop-error-notice-selection";
}

bool Desktop::showErrorNotice(std::uint32_t now, ErrorNotice kind, Debug::ErrorReference reference,
                              std::optional<std::string_view> taskCode) {
    const auto referenceText = reference ? Debug::errorReferenceText(reference) : std::string{};
    const auto &source = _errorNoticePolicy.source ? *_errorNoticePolicy.source : *_shared->content;
    const auto publish = [&](const std::pair<CatalogSelection, CatalogSelection> &notice) {
        if (reference) return _messages.showDiagnostic(notice.first, notice.second, referenceText, now);
        return _messages.showError(notice.first, notice.second, now);
    };
    if (taskCode) {
        try {
            const std::array<ScriptValue, 2> args{std::string(*taskCode), referenceText};
            return publish(selectNoticeText(source, _shared->locale, taskFailureNoticeTarget, args));
        } catch (const std::exception &) {
            record(taskFailureNoticeTarget, "Task failure notice selection failed");
        }
    }

    try {
        const std::array<ScriptValue, 2> args{std::string(errorNoticeName(kind)), referenceText};
        return publish(selectNoticeText(source, _shared->locale, desktopErrorNoticeTextTarget, args));
    } catch (const std::exception &) {
        record(desktopErrorNoticeTextTarget, "Error notice text could not be shown");
    }
    const auto &catalogs = _shared->content->catalogs();
    return publish({catalogs.lookup(_shared->locale, "hacker-elite:ui.action.failed.title"),
                    catalogs.lookup(_shared->locale, "hacker-elite:ui.action.failed.body")});
}

constexpr std::string_view Desktop::errorNoticeName(ErrorNotice kind) {
    constexpr std::array<std::string_view, 9> names{
        "save", "clock", "task-diagnostic", "file", "console", "view", "mail", "task", "dialler",
    };
    return names[static_cast<std::size_t>(kind)];
}

template<auto Pending, Desktop::ErrorNotice Kind>
constexpr Desktop::ErrorDelivery Desktop::errorDelivery() {
    return {
        Kind,
        [](const Desktop &desktop) { return bool(desktop.*Pending); },
        [](Desktop &desktop, std::uint32_t now) {
            auto &pending = desktop.*Pending;
            using Source = std::remove_reference_t<decltype(pending)>;
            bool shown;
            if constexpr (std::is_same_v<Source, bool>)
                shown = desktop.showErrorNotice(now, Kind);
            else if constexpr (std::is_same_v<Source, std::optional<DiagnosticNotice>>)
                shown = desktop.showErrorNotice(now, Kind, pending->reference, pending->code);
            else
                shown = desktop.showErrorNotice(now, Kind, *pending);
            if (shown) pending = {};
        },
    };
}

Desktop::ErrorNoticePolicy Desktop::selectErrorNoticePolicy(const ContentSet &content, bool recover) {
    static constexpr DesktopOperation<ErrorDelivery> operations[]{
        {errorNoticeName(ErrorNotice::Save), errorDelivery<&Desktop::_saveFailure, ErrorNotice::Save>()},
        {errorNoticeName(ErrorNotice::Clock), errorDelivery<&Desktop::_clockFailure, ErrorNotice::Clock>()},
        {errorNoticeName(ErrorNotice::TaskDiagnostic), errorDelivery<&Desktop::_taskDiagnostic, ErrorNotice::TaskDiagnostic>()},
        {errorNoticeName(ErrorNotice::File), errorDelivery<&Desktop::_fileFailure, ErrorNotice::File>()},
        {errorNoticeName(ErrorNotice::Console), errorDelivery<&Desktop::_consoleFailure, ErrorNotice::Console>()},
        {errorNoticeName(ErrorNotice::View), errorDelivery<&Desktop::_viewFailure, ErrorNotice::View>()},
        {errorNoticeName(ErrorNotice::Mail), errorDelivery<&Desktop::_mailFailure, ErrorNotice::Mail>()},
        {errorNoticeName(ErrorNotice::Task), errorDelivery<&Desktop::_taskFailure, ErrorNotice::Task>()},
    };
    constexpr auto orderTarget = "hacker-elite:desktop-error-notices";
    ErrorNoticePolicy policy;
    policy.order = desktopOrderWithRecovery(content, orderTarget, operations, recover, [&] {
        record(orderTarget, "Invalid Desktop error notice order; using recovery order");
    });
    try {
        auto selector = content.activateView(desktopErrorNoticeSelectionTarget);
        const std::array<std::string, 1> exports{"select"};
        selector->requireExports(exports);
        policy.selector = std::move(selector);
    } catch (const std::exception &error) {
        if (!recover) throw std::runtime_error(std::string(desktopErrorNoticeSelectionTarget) + ": " + error.what());
        record(desktopErrorNoticeSelectionTarget, "Invalid Desktop error notice selector; using notice order");
    }
    return policy;
}

void Desktop::serviceErrors(std::uint32_t now) {
    if (!live() || _messages.visible()) return;

    auto &policy = _errorNoticePolicy;
    const auto pending = [this](const ErrorDelivery &notice) { return notice.pending(*this); };
    const auto first = std::ranges::find_if(policy.order, pending);
    if (first == policy.order.end()) return;

    auto selected = first;
    if (policy.selector) {
        try {
            std::vector<ScriptValue> args;
            args.reserve(policy.order.size());
            for (auto notice = first; notice != policy.order.end(); ++notice)
                if (pending(*notice)) args.emplace_back(std::string(errorNoticeName(notice->kind)));
            const auto name = std::get<std::string>(policy.selector->invoke("select", args));
            if (name.empty()) return;

            const auto candidate = std::ranges::find_if(policy.order, [&](const ErrorDelivery &notice) {
                return errorNoticeName(notice.kind) == name && pending(notice);
            });
            if (candidate == policy.order.end())
                throw std::runtime_error("Expected a pending Desktop error notice");
            selected = candidate;
        } catch (const std::exception &) {
            policy.selector.reset();
            record(desktopErrorNoticeSelectionTarget, "Invalid Desktop error notice selection; using notice order");
        }
    }
    selected->publish(*this, now);
}
bool Desktop::takeLogoffRequest() {
    const auto value = std::exchange(_logoff, false);
    return value && live();
}
std::optional<std::string> Desktop::takeError() { return std::exchange(_error, {}); }
bool Desktop::takeDiagnosticFailure() { return std::exchange(_diagnosticFailure, false); }
Desktop::SoundOrders Desktop::selectSoundOrders(const ContentSet &content, bool recover) {
    static constexpr auto append = [](std::vector<SoundCommand> &out, std::vector<SoundCommand> &&commands) {
        out.insert(out.end(), std::make_move_iterator(commands.begin()), std::make_move_iterator(commands.end()));
        commands.clear();
    };
    static constexpr SoundSource map = [](Desktop &d, std::vector<SoundCommand> &out) {
        if (d._expanded) append(out, d._expanded->takeSoundCommands());
    };
    static constexpr DesktopOperation<SoundSource> sources[]{
        {"desktop", [](Desktop &d, auto &out) { append(out, d._sounds.take()); }},
        {"tasks", [](Desktop &d, auto &out) { append(out, std::move(d._taskSounds)); }},
        {"remote-page", [](Desktop &d, auto &out) { append(out, d._remotePage.takeSoundCommands()); }},
        {"notifications", [](Desktop &d, auto &out) {
            if (d._notifications && d.live()) append(out, d._notifications->takeSoundCommands());
        }},
        {"launcher", [](Desktop &d, auto &out) {
            if (d._software) append(out, d._software->takeSoundCommands());
        }},
        {"expanded-map", map},
        {"dialler", [](Desktop &d, auto &out) {
            if (d._dialler) append(out, d._dialler->takeSoundCommands());
        }},
    };
    constexpr auto target = "hacker-elite:desktop-sound-order";
    SoundOrders orders;
    try {
        auto view = content.activateView(target);
        for (const bool layout : {false, true}) {
            const std::array<ScriptValue, 1> args{layout};
            auto order = desktopSelection(std::get<std::string>(view->invoke("order", args)), sources);
            const bool defersMap = layout && order.size() + 1 == std::size(sources) &&
                                   std::ranges::find(order, map) == order.end();
            if (order.size() != std::size(sources) && !defersMap)
                throw std::runtime_error("Desktop sound order omitted active sources");
            orders[layout] = std::move(order);
        }
    } catch (const std::exception &error) {
        if (!recover) throw std::runtime_error(std::string(target) + ": " + error.what());
        record(target, "Invalid Desktop sound order; using recovery order");
        orders[0].clear();
        for (const auto &source : sources) orders[0].push_back(source.action);
        orders[1] = orders[0];
        std::erase(orders[1], map);
    }
    return orders;
}

std::vector<SoundCommand> Desktop::takeSoundCommands() {
    std::vector<SoundCommand> commands;
    for (const auto source : _framePolicies.soundOrders[bool(_layout)])
        source(*this, commands);
    return live() ? std::move(commands) : std::vector<SoundCommand>{};
}
Desktop::FrameActivity Desktop::frameActivity() const {
    if (!live()) return {};
    const auto *form = localFormPane();
    return {true, _session->state()->connected, _remotePage.redrawsOnDemand(_now),
            form && form->isInspection(), !_taskWindows.empty()};
}
std::optional<int> Desktop::nextWakeDelay(std::uint32_t now) const {
    if (!_framePolicies.frame || !live()) return {};
    return _remotePage.nextWakeDelay(now);
}
bool Desktop::takeRedrawRequest() {
    if (!_framePolicies.frame || !live()) return false;
    const bool console = std::exchange(_consoleRedrawRequested, false);
    return _remotePage.takeRedrawRequest() || console;
}
bool Desktop::simulationRunning() const {
    return live() && _framePolicies.frame && _session->state()->speed != 0;
}

bool Desktop::worldWorkerPending() const {
    return live() && _framePolicies.frame && _worldUpdates.backgroundPending();
}

std::vector<Desktop::AnimationSource> Desktop::selectFrameActivity(const ContentSet &content) {
    static constexpr DesktopOperation<AnimationSource> sources[]{
        {"session-clock", [](const Desktop &d) { return d.simulationRunning(); }},
        {"world-worker", [](const Desktop &d) { return d._worldUpdates.backgroundPending(); }},
        {"cpu", [](const Desktop &d) { return d._cpu->animating(); }},
        {"task-windows", [](const Desktop &d) { return d._taskWindows.animating(); }},
        {"expanded-map", [](const Desktop &d) { return d._expandedActive && d._expanded->animating(); }},
        {"local-pane", [](const Desktop &d) { return d._localPane.animating(); }},
        {"gateway", [](const Desktop &d) { return d._layout && d._layout->animating(); }},
        {"launcher", [](const Desktop &d) { return d._software && d._software->animating(); }},
        {"toolbar", [](const Desktop &d) { return d._toolbar->animating(); }},
        {"notifications", [](const Desktop &d) { return d._notifications->animating(); }},
        {"remote-page", [](const Desktop &d) { return d._remotePage.animating(); }},
        {"lan", [](const Desktop &d) { return d._lanNavigation && d._lanNavigation->animating(); }},
        {"messages", [](const Desktop &d) { return d._messages.animating(); }},
        {"tooltip", [](const Desktop &d) { return d._buttons.tooltipAnimating(); }},
    };
    using enum ScriptKind;
    bool choosing = false;
    std::optional<std::vector<AnimationSource>> selected;
    const auto view = content.activateView("hacker-elite:desktop-frame-activity", {
        {"select_redraw_sources", {String}, Nil, [&](auto args) -> ScriptValue {
            if (!choosing || selected) throw std::runtime_error("Desktop redraw sources must be selected once");
            selected = desktopSelection(std::get<std::string>(args[0]), sources);
            return {};
        }},
    });
    choosing = true;
    const auto result = view->invoke("sources");
    if (selected && std::holds_alternative<std::monostate>(result)) {
        return std::move(*selected);
    }
    if (const auto *legacy = std::get_if<std::string>(&result); legacy && !selected)
        return desktopSelection("session-clock world-worker " + *legacy, sources);
    throw std::runtime_error("Invalid Desktop redraw source declaration");
}

bool Desktop::animating() const {
    if (!live()) return false;
    if (!_framePolicies.frame) return _messages.animating();
    return std::ranges::any_of(_framePolicies.redrawSources, [this](auto active) { return active(*this); });
}
std::vector<Desktop::DrawLayer> Desktop::selectDrawLayers(std::optional<std::string> names, bool complete) {
    static constexpr DesktopOperation<DrawLayer> layers[]{
        {"button-flash", [](Desktop &d) { d.drawTutorialHints(); }},
        {"compact-map", [](Desktop &d) {
            if (d._drawLayerPolicy || !d._layout) d._map->draw();
        }},
        {"toolbar", [](Desktop &d) { d._toolbar->draw(); }},
        {"header", [](Desktop &d) { d._header->draw(); }},
        {"cpu", [](Desktop &d) { d._cpu->draw(); }},
        {"quicksaves", [](Desktop &d) { d._quicksaves.draw(); }},
        {"notices", [](Desktop &d) { d._notifications->draw(); }},
        {"remote-page", [](Desktop &d) {
            const auto *service = d.publicService();
            if (d._remotePage && (!service || !service->isSimulation())) d._remotePage.draw();
        }},
        {"lan-navigation", [](Desktop &d) { if (d._lanNavigation) d._lanNavigation->draw(); }},
        {"lan-toolbar", [](Desktop &d) { d._toolbar->drawLanView(d._session->lanPursuit().hudHighlighted); }},
        {"expanded-map", [](Desktop &d) {
            if (d._expanded && (d._drawLayerPolicy || d._expandedActive)) d._expanded->draw();
        }},
        {"local-pane", [](Desktop &d) { d._localPane.draw(); }},
        {"gateway-layout", [](Desktop &d) { if (d._layout) d._layout->draw(); }},
        {"launcher", [](Desktop &d) { if (d._software) d._software->draw(); }},
        {"dialler", [](Desktop &d) { if (d._dialler) d._dialler->draw(); }},
        {"task-windows", [](Desktop &d) { d._taskWindows.draw(); }},
        {"simulation", [](Desktop &d) {
            if (auto *service = d.publicService(); service && service->isSimulation()) service->draw();
        }},
        {"tooltips", [](Desktop &d) { d._tooltips.draw(d._buttons); }},
        {"messages", [](Desktop &d) { d._messageView.draw(d._messages); }},
    };
    if (names) {
        auto selected = desktopSelection(std::move(*names), layers);
        if (complete && selected.size() != std::size(layers))
            throw std::runtime_error("Desktop order omitted layers");
        return selected;
    }
    std::vector<DrawLayer> recovery;
    recovery.reserve(std::size(layers));
    for (const auto &layer : layers)
        recovery.push_back(layer.action);
    return recovery;
}

void Desktop::prepareDrawLayers(const ContentSet &content, std::optional<DrawLayerFacts> facts) {
    auto policy = content.activateView("hacker-elite:desktop-layers");
    auto order = policy->invoke("order", {});
    std::vector<DrawLayer> layers;
    if (std::holds_alternative<std::monostate>(order)) {
        if (facts) layers = evaluateDrawLayers(*policy, *facts);
    } else {
        layers = selectDrawLayers(std::get<std::string>(std::move(order)), true);
        policy.reset();
        facts.reset();
    }

    _drawLayerPolicy = std::move(policy);
    _drawLayerFacts = facts;
    _drawLayers = std::move(layers);
}

Desktop::MapRequests Desktop::selectMapRequests(const ContentSet &content) {
    constexpr auto target = "hacker-elite:desktop-map-requests";
    try {
        const auto view = content.activateView(target);
        const auto select = [&](std::string_view source) {
            constexpr std::array overlays{
                std::pair{MapRequestOverlay::Compact, "compact"},
                std::pair{MapRequestOverlay::Expanded, "expanded"},
                std::pair{MapRequestOverlay::Layout, "layout"},
            };
            MapRequestEligibility eligibility{};
            for (const auto &[overlay, name] : overlays) {
                const std::array<ScriptValue, 2> args{std::string(source), std::string(name)};
                const auto result = std::get<std::string>(view->invoke("handle", args));
                if (!result.empty() && result != "deliver")
                    throw std::runtime_error("Invalid map request eligibility");
                eligibility[static_cast<std::size_t>(overlay)] = result == "deliver";
            }
            return eligibility;
        };
        return {select("compact"), select("expanded")};
    } catch (const std::exception &error) {
        throw std::runtime_error(std::string(target) + ": " + error.what());
    }
}

bool Desktop::admitsMapRequest(const MapRequestEligibility &eligibility) const {
    if (_layout) return eligibility[static_cast<std::size_t>(MapRequestOverlay::Layout)];
    if (_expandedActive) return eligibility[static_cast<std::size_t>(MapRequestOverlay::Expanded)];
    return eligibility[static_cast<std::size_t>(MapRequestOverlay::Compact)];
}

Desktop::RemoteExitRoutes Desktop::selectRemoteExitRoutes(const ContentSet &content) {
    const auto view = content.activateView("hacker-elite:desktop-remote-exit");
    const auto select = [&](std::string intent) -> RequestDelivery {
        const std::array<ScriptValue, 1> args{std::move(intent)};
        const auto route = std::get<std::string>(view->invoke("handle", args));
        if (route.empty()) return nullptr;
        if (route == "menu") return [](Desktop &desktop, std::uint32_t now) {
            desktop.request(RemoteMenuReturn::View, now);
        };
        if (route == "disconnect") return [](Desktop &desktop, std::uint32_t now) {
            desktop.request(CompactMapAction::Disconnect, now);
        };
        throw std::runtime_error("Invalid Desktop remote exit route");
    };
    return {select("menu"), select("disconnect")};
}

Desktop::RequestOrders Desktop::selectRequestOrders(const ContentSet &content, bool recover) {
    auto lanView = content.activateView("hacker-elite:desktop-lan-view-request");
    const std::array<std::string, 1> exports{"handle"};
    lanView->requireExports(exports);
    return {selectRemoteRequests(content, recover), selectShellRequests(content, recover),
            selectDesktopRequests(content, recover), selectMapRequests(content), selectRemoteExitRoutes(content),
            std::move(lanView)};
}

Desktop::TutorialHalo Desktop::selectTutorialHalo(const ContentSet &content) {
    using enum ScriptKind;
    using ViewArguments::number;
    std::optional<TutorialHalo> halo;
    std::uint32_t legacyPeak = 0;
    const auto unit = [](const ScriptValue &arg) {
        const auto value = std::get<double>(arg);
        if (!(value >= 0 && value <= 1)) throw std::runtime_error("Tutorial halo value outside supported range");
        return static_cast<float>(value);
    };
    const auto view = content.activateView("hacker-elite:tutorial-halo", {
        {"halo", {Integer, Integer, Integer, Number, Number, Number, Number, Number, Number, Number}, Nil,
            [&](auto args) -> ScriptValue {
                if (halo) throw std::runtime_error("Duplicate tutorial halo");
                const auto width = static_cast<float>(number(args[0], 1, 16));
                const auto period = std::uint32_t(number(args[1], 2, 60000));
                legacyPeak = std::uint32_t(number(args[2], 1, period - 1));
                const auto alpha = unit(args[3]);
                halo = TutorialHalo{{width, {unit(args[4]), unit(args[5]), unit(args[6]), alpha},
                                            {unit(args[7]), unit(args[8]), unit(args[9]), alpha}}, period, {}};
                return {};
            }},
        {"pulse_point", {Integer, Number}, Nil, [&](auto args) -> ScriptValue {
            if (!halo || halo->pulse.size() >= 8)
                throw std::runtime_error("Expected a tutorial halo with room for a pulse point");
            const auto time = std::uint32_t(number(args[0], 0, halo->period));
            auto &pulse = halo->pulse;
            if (pulse.empty() ? time != 0 : time <= pulse.back().time)
                throw std::runtime_error("Tutorial halo pulse points must start at zero and strictly advance");
            pulse.push_back({time, unit(args[1])});
            return {};
        }},
    });
    if (!std::holds_alternative<std::monostate>(view->invoke("compose")) || !halo)
        throw std::runtime_error("Incomplete tutorial halo");
    if (halo->pulse.empty()) {
        halo->pulse = {{0, 0.f}, {legacyPeak, 1.f}, {halo->period, 0.f}};
    } else if (halo->pulse.back().time != halo->period) {
        throw std::runtime_error("Tutorial halo pulse must end at its period");
    }
    return std::move(*halo);
}

void Desktop::drawTutorialHints() {
    std::vector<SDL_Rect> bounds;
    for (auto *tutorial : _taskWindows.ofType<TutorialDaemon>()) tutorial->appendHintBounds(bounds);
    if (bounds.empty()) return;

    const auto &halo = _tutorialHalo;
    auto elapsed = _tutorialHaloStart ? _now - *_tutorialHaloStart : halo.period;
    if (elapsed >= halo.period) {
        _tutorialHaloStart = _now;
        elapsed = 0;
    }
    const auto next = std::ranges::upper_bound(halo.pulse, elapsed, {}, &TutorialHalo::Point::time);
    const auto &previous = *(next - 1);
    const auto progress = float(elapsed - previous.time) / float(next->time - previous.time);
    ViewCanvas::drawHalos(*_renderer, bounds, halo.style, std::lerp(previous.intensity, next->intensity, progress));
}

void Desktop::reloadDesktopLayers(const ContentSet &content) {
    auto overlay = selectOverlayPolicy(content);
    auto halo = selectTutorialHalo(content);
    const auto policy = content.activateView("hacker-elite:desktop-reload-stacking");
    const std::array<ScriptValue, 3> facts{bool(_software), bool(_layout), _expandedActive};
    const auto order = selectOverlayPhases(std::get<std::string>(policy->invoke("order", facts)));
    if (const auto *tasks = _session->tasks())
        selectTaskStacking(content, observeTaskStacking(tasks->selected()));
    ButtonManager::Replacement controls(_buttons, {});
    for (const auto phase : order)
        raiseOverlays(overlay.phases[static_cast<std::size_t>(phase)]);
    prepareDrawLayers(content, drawLayerFacts());
    _tutorialHalo = std::move(halo);
    _overlayPolicy = std::move(overlay);
    _taskStacking = {};
    controls.commit(ButtonManager::Replacement::Interaction::Retain);
}

std::vector<Desktop::DrawLayer> Desktop::evaluateDrawLayers(ScriptProgram &policy, const DrawLayerFacts &facts) {
    const std::array<ScriptValue, 8> args{
        facts.gatewayLayout, facts.expandedMap, std::string(facts.remoteKind), facts.lanNavigation,
        facts.localPane, facts.launcher, facts.dialler, facts.taskWindows,
    };
    auto selected = policy.invoke("visible", args);
    return selectDrawLayers(std::get<std::string>(std::move(selected)));
}

Desktop::DrawLayerFacts Desktop::drawLayerFacts() const {
    const auto *service = publicService();
    std::string_view remoteKind = "none";
    if (service && service->isSimulation())
        remoteKind = "simulation";
    else if (_remotePage)
        remoteKind = "page";

    return {bool(_layout), _expandedActive, remoteKind, bool(_lanNavigation),
            bool(_localPane), bool(_software), bool(_dialler), !_taskWindows.empty()};
}

void Desktop::refreshDrawLayers() {
    if (!_drawLayerPolicy)
        return;

    const auto facts = drawLayerFacts();
    if (facts == _drawLayerFacts)
        return;

    try {
        _drawLayers = evaluateDrawLayers(*_drawLayerPolicy, facts);
        _drawLayerFacts = facts;
    } catch (const std::exception &) {
        recoverDrawLayers();
    }
}

void Desktop::recoverDrawLayers() {
    _drawLayerPolicy.reset();
    _drawLayerFacts.reset();
    _drawLayers = selectDrawLayers(std::nullopt);
    record("hacker-elite:desktop-layers", "Invalid Desktop draw order; using recovery order");
}

void Desktop::draw() {
    if (_started && !live())
        return;
    refreshDrawLayers();
    const bool clipped = SDL_RenderClipEnabled(_renderer);
    SDL_Rect rect{};
    check(SDL_GetRenderClipRect(_renderer, &rect));
    SDL_BlendMode blend;
    check(SDL_GetRenderDrawBlendMode(_renderer, &blend));
    struct Restore {
        SDL_Renderer *r;
        bool clipped;
        SDL_Rect rect;
        SDL_BlendMode blend;
        ~Restore() {
            SDL_SetRenderClipRect(r, clipped ? &rect : nullptr);
            SDL_SetRenderDrawBlendMode(r, blend);
        }
    } restore{_renderer, clipped, rect, blend};
    check(SDL_SetRenderClipRect(_renderer, nullptr));
    check(SDL_SetRenderDrawBlendMode(_renderer, SDL_BLENDMODE_NONE));
    const auto background = _shared->assets->theme.color("Background").rgb();
    check(SDL_SetRenderDrawColor(_renderer, background.r, background.g, background.b, 255));
    // Keep preflight draws out of this frame's batch. The pinned Metal clear path
    // starts a new encoder without resetting its cached sampler bindings.
    check(SDL_FlushRenderer(_renderer));
    check(SDL_RenderClear(_renderer));
    for (const auto drawLayer : _drawLayers) drawLayer(*this);
}
namespace {
constexpr auto tutorialPaneTarget = "hacker-elite:desktop-tutorial-pane";
constexpr auto tutorialRemotePageTarget = "hacker-elite:desktop-tutorial-remote-page";
}

void Desktop::reportTutorialPaneFailure() {
    _tutorialPaneView.reset();
    _tutorialPaneResult.reset();
    record(tutorialPaneTarget, "Invalid tutorial pane classification");
}

TutorialPane Desktop::selectTutorialPane() {
    const auto *pane = localFormPane();
    if (!_tutorialPaneView || !pane) return TutorialPane::None;
    std::string_view document;
    if (pane->isNotification()) document = pane->isMission() ? "mission" : "message";
    const std::array<std::string_view, 3> facts{pane->operation(), pane->snapshot(), document};
    if (_tutorialPaneResult && std::ranges::equal(_tutorialPaneResult->first, facts))
        return _tutorialPaneResult->second;

    std::array<std::string, 3> identity{std::string(facts[0]), std::string(facts[1]), std::string(facts[2])};
    const std::array<ScriptValue, 3> args{identity[0], identity[1], identity[2]};
    try {
        const auto result = tutorialPane(std::get<std::string>(_tutorialPaneView->invoke("classify", args)));
        _tutorialPaneResult.emplace(std::move(identity), result);
        return result;
    } catch (const std::exception &) {
        reportTutorialPaneFailure();
        return TutorialPane::None;
    }
}

void Desktop::reportTutorialRemotePageFailure() {
    _tutorialRemotePageView.reset();
    _tutorialRemotePageResult.reset();
    record(tutorialRemotePageTarget, "Invalid tutorial remote page classification");
}

TutorialRemotePage Desktop::selectTutorialRemotePage() {
    if (!_tutorialRemotePageView || !_remotePage) return TutorialRemotePage::None;
    const auto facts = _remotePage.tutorialFacts();
    if (_tutorialRemotePageResult && std::ranges::equal(_tutorialRemotePageResult->first, facts))
        return _tutorialRemotePageResult->second;

    std::array<std::string, 2> identity{std::string(facts[0]), std::string(facts[1])};
    const std::array<ScriptValue, 2> args{identity[0], identity[1]};
    try {
        const auto result = tutorialRemotePage(std::get<std::string>(_tutorialRemotePageView->invoke("classify", args)));
        _tutorialRemotePageResult.emplace(std::move(identity), result);
        return result;
    } catch (const std::exception &) {
        reportTutorialRemotePageFailure();
        return TutorialRemotePage::None;
    }
}

TutorialObservation Desktop::tutorialObservation() {
    const auto pane = selectTutorialPane();
    const auto page = selectTutorialRemotePage();
    const auto *editor = composer();
    const auto attachment = pane == TutorialPane::Composer && editor ? editor->draft().attachment : std::nullopt;
    return {pane,
            _layout           ? TutorialMap::Hidden
            : _expandedActive ? TutorialMap::Expanded
                              : TutorialMap::Compact,
            page, _software && _software->visible(), attachment ? attachment->title : ""};
}
void Desktop::runTutorial(std::uint32_t now) {
    if (!live()) return;
    try {
        startTutorial(now);
    } catch (const std::exception &error) {
        record("tutorial", error.what());
        _taskFailure = true;
    }
}
void Desktop::startTutorial(std::uint32_t now) {
    const auto *tasks = _session->tasks();
    const auto previous = tasks ? tasks->selected() : TaskHandle{};
    installTask(_session->startTutorial(*_shared->content, _shared->locale), now, previous);
}
bool Desktop::launchSoftware(const SoftwareLauncher::Selection &selection, std::uint32_t now) {
    auto *tasks = _session->tasks();
    if (!live() || !tasks)
        throw std::runtime_error("Software launch requires a live Desktop and task registry");
    try {
        for (const auto &cue : selection.cues) _sounds.stage(cue);
        _sounds.preparePublication();
        const auto launchClock = [this, now] { return _taskClock ? _taskClock() : now; };
        const auto previous = tasks->selected();
        const auto handle = _session->runInstalledSoftware(selection.program, *_shared->content,
                                                           _shared->locale, &_gatewayDefinitions, launchClock,
                                                           _shared->resources->reader());
        if (!handle) {
            _sounds.discardStaged();
            return false;
        }
        installTask(*handle, now, previous);
        _sounds.publish();
        return true;
    } catch (...) {
        _sounds.discardStaged();
        throw;
    }
}
void Desktop::installTask(TaskHandle handle, std::uint32_t now, TaskHandle previous) {
    const auto audioSize = _taskSounds.size();
    try {
        presentTaskWindow(handle, now, TaskWindowEntry::Launch);
        const auto *tasks = _session->tasks();
        if (!tasks || !tasks->contains(handle))
            throw std::runtime_error("Task disappeared during presentation");
        _cpu->synchronize(tasks->snapshot(), now);
        _session->completeTaskStartup(handle, previous, *_shared->content);
    } catch (...) {
        _taskSounds.resize(audioSize);
        _taskWindows.remove(handle);
        try {
            if (_session->rollbackTaskStartup(handle, previous))
                _cpu->synchronize(_session->tasks()->snapshot(), now);
        } catch (const std::exception &cleanup) {
            record("tasks", cleanup.what());
        }
        throw;
    }
}
void Desktop::presentPasswordBreaker(TaskHandle task, std::uint32_t, std::string target) {
    const auto accepted = _viewSources.find(target);
    _taskWindows.add(std::make_unique<PasswordBreakerWindow>(
        *_renderer, *_shared, _buttons, _messages, *_session, task, _taskSounds, std::move(target),
        taskWindowActions(task), accepted == _viewSources.end() ? nullptr : accepted->second));
}
void Desktop::presentFileTool(FileToolState state, std::uint32_t now, std::string target) {
    FileToolWindowOptions options;
    const auto identity = state.interaction.identity;
    options.resolveAction = [this, identity](
                                 const ContentSet &content, TaskWindowAction action) -> std::optional<TaskWindowCommand> {
        auto *tasks = _session->tasks();
        const auto *window = _taskWindows.find(identity.task);
        if (!live() || _session->revision() != identity.revision || !tasks || !tasks->active() ||
            !window || !window->active() || !tasks->contains(identity.task))
            return std::nullopt;
        return taskWindowCommand(content, window->capability(), window->role(), action);
    };
    options.raise = [this, task = identity.task] { _taskWindows.place(task, TaskWindows::StackPlacement::Front); };
    options.observeInteraction = [this, task = identity.task] { return sessionFileToolInteraction(*_session, task); };
    options.execute = [this](FileToolCommand command) {
        if (!live()) throw std::logic_error("File tool command requires a live Desktop");
        prepareSessionCommand(*_session, std::move(command)).commit(*_session);
    };
    options.reportViewFailure = [this](std::string_view view, const std::string &error) {
        record(view, error);
        _viewFailure = true;
    };
    options.publishFileBank = [this](std::optional<std::string_view> address, const FileBank &preview,
                                     const std::function<void()> &publish) {
        if (!live()) throw std::logic_error("File mutation requires a live Desktop");
        if (!address && memoryPane()) memoryPane()->publishFileBank(preview, publish);
        else if (auto *view = _remotePage.get<RemoteView>(); address && view && view->fileView())
            view->publishFileBank(*address, preview, publish);
        else publish();
    };
    options.publishWorld = [this](const SessionState &preview, const std::function<void()> &publish) {
        if (!live()) throw std::logic_error("File mutation requires a live Desktop");
        const auto remote = [&] {
            if (auto *view = _remotePage.get<RemoteView>(); view && (view->fileView() || view->logView()))
                view->publishWorld(preview, publish);
            else publish();
        };
        if (memoryPane()) memoryPane()->publishWorld(preview, remote);
        else remote();
    };
    options.supportsFrameService = taskFrameServiceCheck();
    const auto accepted = _viewSources.find(target);
    auto window = std::make_unique<FileToolWindow>(
        *_renderer, ViewSource(*_shared, *_shared->content), _buttons, _messages, state, now,
        std::move(options), std::move(target), accepted == _viewSources.end() ? nullptr : accepted->second);
    attachFileToolPresentation(*_session, state, window->presentation());
    _taskWindows.add(std::move(window));
}
void Desktop::presentDecypher(TaskHandle task, std::uint32_t now, std::string target) {
    const auto accepted = _viewSources.find(target);
    _taskWindows.add(makeDecypherPanel(
        *_renderer, *_shared, _buttons, *_session, task, now, std::move(target), [this] {
            const auto *page = currentCypher();
            return page ? page->decypherGrid() : nullptr;
        }, taskWindowActions(task), taskFrameServiceCheck(), accepted == _viewSources.end() ? nullptr : accepted->second));
}
void Desktop::presentProgressTool(TaskHandle task, std::uint32_t now, std::string target) {
    const auto accepted = _viewSources.find(target);
    _taskWindows.add(makeProgressToolPanel(
        *_renderer, *_shared, _buttons, *_session, task, now, std::move(target),
        [this](const SessionState &preview, const std::function<void()> &publish) {
            if (!live()) throw std::logic_error("Security publication requires a live Desktop");
            if (auto *view = _remotePage.get<RemoteView>(); view && view->fileView())
                view->publishWorld(preview, publish);
            else publish();
        }, taskWindowActions(task), taskFrameServiceCheck(), &_taskSounds,
        accepted == _viewSources.end() ? nullptr : accepted->second));
}
TaskWindowActionHandler Desktop::taskWindowActions(TaskHandle task) {
    return [this, task](const ContentSet &content, TaskWindowAction action) {
        return applyTaskWindowAction(content, task, action);
    };
}
std::function<bool(std::string_view)> Desktop::taskFrameServiceCheck() const {
    return [this](std::string_view phase) {
        return std::ranges::any_of(_taskViewServices, [phase](const TaskViewService &service) {
            const auto *name = std::get_if<std::string_view>(&service);
            return name && *name == phase;
        });
    };
}
bool Desktop::applyTaskWindowAction(const ContentSet &content, TaskHandle task, TaskWindowAction action) {
    auto *tasks = _session->tasks();
    if (!live() || !tasks || !tasks->active()) return false;
    const auto *window = _taskWindows.find(task);
    if (!window || !window->active()) return false;
    if (!tasks->contains(task)) return false;
    const auto command = taskWindowCommand(content, window->capability(), window->role(), action);
    return command && applyTaskWindowCommand(task, *command, action == TaskWindowAction::Select);
}

bool Desktop::applyTaskWindowCommand(TaskHandle task, TaskWindowCommand command, bool fromFocus) {
    auto *tasks = _session->tasks();
    auto *window = _taskWindows.find(task);
    if (!live() || !tasks || !tasks->active() || !tasks->contains(task) || !window || !window->active())
        return false;
    using enum TaskWindowCommand;
    if (command == Close) {
        try {
            return tasks->remove(task, TaskRetirement::Closed);
        } catch (...) {
            if (!tasks->active()) tasks->cancel();
            throw;
        }
    }
    if (command == Select || command == SelectAndRaise) {
        if (fromFocus) window->onFocusSelection();
        tasks->select(task);
    }
    if (command == Raise || command == SelectAndRaise) _taskWindows.place(task, TaskWindows::StackPlacement::Front);
    return true;
}

void Desktop::presentVoiceAnalyser(TaskHandle task, std::uint32_t now, std::string target) {
    const auto accepted = _viewSources.find(target);
    _taskWindows.add(std::make_unique<VoiceAnalyserWindow>(
        *_renderer, *_shared, _buttons, _messages, *_session, task, _taskSounds, now,
        taskWindowActions(task), [this] {
            return PhonePresentation::observe(_remotePage.get<TimedRemoteForm>());
        }, VoiceAnalyserClock{},
        [this](VoicePlaybackAction action,std::string_view name)->std::unique_ptr<VoiceAnalyserCommit>{
            auto *voice = _remotePage.get<VoiceAnalysisPage>();
            return voice && voice->current() ? voice->preparePlayback(action, name) : nullptr;
        }, std::move(target), accepted == _viewSources.end() ? nullptr : accepted->second));
}
void Desktop::publishIpLookupWorld(const SessionState &preview, const std::function<void()> &commit) {
    if (!live())
        throw std::logic_error("IP Lookup requires a live Desktop");
    if (preview.messages != _session->state()->messages) {
        auto notifications = prepareWorldPresentation(preview);
        commit();
        if (notifications) _notifications->publishChange(*notifications);
        return;
    }
    const auto *links = linksPage();
    if (!links || links->form().operation != LinkSource::saved || _session->state()->links == preview.links) {
        commit();
        return;
    }
    ButtonManager::Replacement replacement(_buttons, links->registrations());
    auto next = prepareLinks(preview);
    commit();
    _remotePage.install(std::move(next)).start();
    replacement.commit(ButtonManager::Replacement::Interaction::Retain);
    remotePagePublished("world");
}
namespace {
CanvasTaskWindow::Rows directoryRows(GameSession &session, TaskHandle task) {
    return {
        [&session, task]() -> std::optional<std::int64_t> {
            const auto *rows = session.agentDirectory(task);
            if (!rows) return {};
            return std::int64_t(rows->size());
        },
        [&session, task](const CanvasTaskWindow::Caption &caption) -> std::vector<ScriptHostFunction> {
            using enum ScriptKind;
            using namespace ViewArguments;
            const auto *rows = session.agentDirectory(task);
            if (!rows) throw std::logic_error("Agent Directory is unavailable");
            const auto row = [rows](const ScriptValue &index) -> const AgentDirectoryRow & {
                return (*rows)[number(index, 1, static_cast<int>(rows->size())) - 1];
            };
            return {
                {"encrypted", {Integer}, Boolean, [row](auto args) -> ScriptValue {
                    return row(args[0]).encrypted;
                }},
                {"cell", {Integer, String, String}, String, [row, &caption](auto args) -> ScriptValue {
                    const auto &entry = row(args[0]);
                    const auto &column = string(args[1]);
                    if (column == "handle") return caption(string(args[2]), entry.handle);
                    if (column == "identity") return caption(string(args[2]), entry.name);
                    throw std::runtime_error("Unknown Agent Directory column");
                }},
            };
        },
    };
}

CanvasTaskWindow::Document trackerReport(GameSession &session, TaskHandle task) {
    using Phase = CanvasTaskWindow::ReportPhase;
    using Snapshot = std::optional<std::vector<RevelationTrackerSite>>;
    return {
        [&session, task] { return session.revelationTracker(task); },
        [&session, shown = Snapshot{}](Phase phase, const CanvasTaskWindow::Document::Present &present) mutable {
            using enum ScriptKind;
            auto next = phase == Phase::Reload ? Snapshot{} : sessionRevelationTrackerSites(*session.state());
            if (phase == Phase::Update && next == shown) return;
            const auto &sites = phase == Phase::Reload ? shown : next;
            const int count = sites ? static_cast<int>(sites->size()) : 0;
            const auto site = [&](const ScriptValue &index) -> const RevelationTrackerSite & {
                return (*sites)[ViewArguments::number(index, 1, count) - 1];
            };
            present(sites.has_value(), count, {
                {"version", {Integer}, Number, [&](auto args) -> ScriptValue { return double(site(args[0]).version); }},
                {"dated", {Integer}, Boolean, [&](auto args) -> ScriptValue { return site(args[0]).date.has_value(); }},
            }, [&](int index) {
                MessageArguments named;
                if (index == 0) return named;
                const auto &entry = (*sites)[index - 1];
                named.emplace("address", entry.address);
                if (entry.date) {
                    const auto fields = GameDate(*entry.date).fields();
                    named.emplace("hour", std::to_string(fields.hour));
                    named.emplace("minute", std::to_string(fields.minute));
                }
                return named;
            });
            if (phase != Phase::Reload) shown = std::move(next);
        },
        ScriptLimits{.hostCalls = 3 * maxWorldHosts + 8},
    };
}

} // namespace

void Desktop::presentSecurityBypass(TaskHandle task, std::uint32_t now, std::string target) {
    if (!_shared->resources) throw std::logic_error("Security bypass needs mounted graphics");
    static constexpr std::array<std::string_view, 3> actions{"select", "pause", "close"};
    const auto state = [session = _session, task]() -> const SecurityBypassState & {
        const auto *current = session->securityBypass(task);
        if (!current) throw std::logic_error("Security Bypass task is unavailable");
        return *current;
    };
    CanvasTaskWindow::AnchoredPanel model{
        .service = {securityBypassService, "security-bypass.control"},
        .current = [session = _session, task] { return session->securityBypass(task) != nullptr; },
        .signal = [state] { return state().effective; },
        .actions = actions,
        .variant = [state] { return state().kind; },
        .facts = [this, task, state] {
            static constexpr std::array<std::string_view, 3> phases{"idle", "active", "paused"};
            return CanvasTaskWindow::AnchoredPanel::Facts{
                phases.at(static_cast<std::size_t>(state().phase)), _session->tasks()->selected() == task,
                _session->state()->speed, bool(analysisPane()),
            };
        },
        .placementView = "hacker-elite:security-bypass-placement",
        .motionView = "hacker-elite:security-bypass-motion",
        .captionOperation = "program_name",
        .captionArgument = "program",
        .diagnosticName = "Security Bypass",
        .action = [session = _session, task, route = taskWindowActions(task)](
                      const ContentSet &content, std::string_view action) {
            if (!session->tasks()->active()) return;
            if (action == "select") route(content, TaskWindowAction::Select);
            else if (action == "pause") session->toggleSecurityBypass(task);
            else if (action == "close") route(content, TaskWindowAction::Close);
        },
    };
    const auto accepted = _viewSources.find(target);
    _taskWindows.add(std::make_unique<CanvasTaskWindow>(
        *_renderer, *_shared, _buttons, _messages, task, now, std::move(target),
        accepted == _viewSources.end() ? nullptr : accepted->second, std::move(model), TaskWindowActionHandler{}));
}
auto Desktop::traceTrackerStatus(TaskHandle task) {
    const auto tracker = [session = _session, task]() -> const TraceTrackerState & {
        const auto *state = session->traceTracker(task);
        if (!state) throw std::runtime_error("Trace Tracker task is not current");
        return *state;
    };
    const auto tracing = [session = _session] {
        const auto *security = session->security();
        return security && security->progress.tracing;
    };
    auto clock = _taskClock ? _taskClock : TaskClock([this] { return _now; });
    return CanvasTaskWindow::Status{
        .current = [session = _session, task, revision = _session->revision()] {
            auto *tasks = session->tasks();
            return session->revision() == revision && tasks && tasks->active() && tasks->contains(task);
        },
        .phases = traceTrackerPhases,
        .caption = [tracker](bool opening) {
            auto state = tracker();
            if (opening) state.recreate();
            return state.panelStatus();
        },
        .attach = [session = _session, task](auto view) { session->attachTraceTracker(task, std::move(view)); },
        .animating = tracing,
        .signals = [tracker, tracing, clock = std::move(clock)](const auto &style) {
            constexpr TaskPanelSignalStyle legacyHighlight{100, .8f, .7f};
            const auto &state = tracker();
            return std::pair{state.highlight(clock, tracing(), style.value_or(legacyHighlight)), state.audio};
        },
        .audioEnabled = [tracker] { return tracker().audio; },
        .command = [session = _session, task, tracker](std::string_view name, std::string_view argument) {
            if (name == "toggle-audio" && argument.empty()) {
                session->setTraceTrackerAudio(task, !tracker().audio);
                return;
            }
            if (name != "set-audio" || (argument != "on" && argument != "off"))
                throw std::runtime_error("Invalid Trace Tracker audio command");
            session->setTraceTrackerAudio(task, argument == "on");
        },
        .sounds = _taskSounds,
    };
}

auto Desktop::gatewayDevicePanel(TaskHandle task) {
    if (!_shared->resources) throw std::logic_error("Gateway device needs mounted graphics");
    const auto *device = _session->gatewayDevice(task);
    if (!device) throw std::logic_error("Gateway driver window requires a current task");
    const bool sensor = device->kind == GatewaySecurityDevice::MotionSensor;

    using Result = CanvasTaskWindow::CommandResult;
    using Source = CanvasTaskWindow::CommandSource;
    CanvasTaskWindow::Interactive model{
        .service = {"gateway-devices", "gateway.device"},
        .current = [session = _session, task] { return session->gatewayDevice(task) != nullptr; },
        .visibility = [session = _session, task](bool visible) { session->setGatewayDeviceVisible(task, visible); },
        .observation = {},
        .command = [this, task](Source source, const ViewCommand &command) {
            if (!command.argument.empty() || command.name != "replace" || source != Source::Control)
                throw std::runtime_error("Invalid Gateway device command");
            if (_worldUpdates.backgroundPending()) return Result::Deferred;
            auto change = _session->prepareGatewayDestruction(task, *_shared->content);
            if (!change) return Result::Unavailable;
            publishGatewayDestruction(*change);
            if (live()) _session->tasks()->remove(task, TaskRetirement::Closed);
            return Result::Applied;
        },
        .unavailableEvent = "device-unavailable",
    };
    if (sensor) {
        model.observation.emplace(CanvasTaskWindow::Interactive::Observation{"proximity", [session = _session, task] {
            const auto *state = session->gatewayDevice(task);
            if (!state) throw std::logic_error("Motion Sensor task is unavailable");
            return state->proximity;
        }});
    }
    return model;
}

void Desktop::presentTutorial(TaskHandle handle, std::uint32_t now, std::string target,
                              std::optional<TutorialObservation> recreate) {
    TutorialDaemon::FrameServices services{
        .observe = [this] { return tutorialObservation(); },
        .reportFailure = [this, handle](std::string_view error) { retireFailedTutorial(handle, error); },
    };
    const auto accepted = _viewSources.find(target);
    _taskWindows.add(std::make_unique<TutorialDaemon>(*_renderer, _shared->data, *_shared->content, _shared->locale,
        _shared->assets->fonts, _shared->assets->theme, *_shared->resources, _buttons, *_session, handle, now,
        _shared->localized, std::move(target), recreate, [this, handle](const ContentSet &content, TaskWindowAction action) {
            try {
                return applyTaskWindowAction(content, handle, action);
            } catch (const std::exception &error) {
                record("tutorial.window", error.what());
                _taskFailure = true;
                return false;
            }
        }, std::move(services), accepted == _viewSources.end() ? nullptr : accepted->second));
}
void Desktop::presentTaskWindow(TaskHandle handle, std::uint32_t now, TaskWindowEntry entry,
                                std::string_view attachedRole) {
    auto *tasks = _session->tasks();
    if (!tasks || !tasks->active()) return;
    const auto task = tasks->record(handle);
    if (!task) return;

    const bool reopening = entry != TaskWindowEntry::Launch;
    std::string component = taskPresenterTarget;
    try {
        const auto kind = taskWindowKindId(task->window);
        if (kind.empty())
            return;

        const auto *window = _taskWindows.find(handle);
        const bool visible = window != nullptr;
        const auto *layers = selectedView(reloadPolicy);
        const auto &presentersContent = layers ? *layers : *_shared->content;
        auto role = window ? std::string(window->role()) : std::string(attachedRole);
        if (!window && attachedRole.empty()) role = selectTaskWindowRole(presentersContent, kind);
        if (role.empty()) return;
        const char *phase = "launch";
        if (entry == TaskWindowEntry::Attach) phase = "attach";
        else if (reopening) phase = "reopen";
        const std::array<ScriptValue, 4> facts{
            task->title, std::string(phase), visible, std::string(kind)};

        auto policy = presentersContent.activateView(taskPresenterTarget);
        const auto result = policy->invoke("select", facts);
        const auto &requested = std::get<std::string>(result);
        if (requested.empty())
            return;

        std::optional<ViewCommand> binding;
        auto resolver = presentersContent.activateView(taskPresenterBinding, {Engine::commandBinding(binding)});
        const std::array<ScriptValue, 4> args{std::string(kind), requested, std::string(phase), visible};
        if (!std::holds_alternative<std::monostate>(resolver->invoke("resolve", args)) ||
            !binding || !validContentPackId(binding->argument))
            throw std::runtime_error("Invalid task window presenter binding");

        using enum TaskWindowKind;
        struct CanvasSource {
            TaskWindowKind kind;
            CanvasTaskWindow::Model (*observe)(Desktop &, TaskHandle);
        };
        static constexpr auto gatewayDevice = [](Desktop &desktop, TaskHandle task) -> CanvasTaskWindow::Model {
            return desktop.gatewayDevicePanel(task);
        };
        static constexpr CanvasSource canvasSources[]{
            {TraceTracker, [](Desktop &desktop, TaskHandle task) -> CanvasTaskWindow::Model {
                return desktop.traceTrackerStatus(task);
            }},
            {MotionSensor, gatewayDevice},
            {SelfDestruct, gatewayDevice},
            {AgentDirectory, [](Desktop &desktop, TaskHandle handle) -> CanvasTaskWindow::Model {
                return directoryRows(*desktop._session, handle);
            }},
            {RevelationTracker, [](Desktop &desktop, TaskHandle handle) -> CanvasTaskWindow::Model {
                return trackerReport(*desktop._session, handle);
            }},
            {IpLookup, [](Desktop &desktop, TaskHandle handle) -> CanvasTaskWindow::Model {
                return ipLookupInput(*desktop._shared, *desktop._session, handle,
                    [&desktop](const SessionState &preview, const std::function<void()> &commit) {
                        desktop.publishIpLookupWorld(preview, commit);
                    });
            }},
        };
        static constexpr auto canvasSource = [](TaskWindowKind kind) -> const CanvasSource * {
            const auto source = std::ranges::find(canvasSources, kind, &CanvasSource::kind);
            return source == std::end(canvasSources) ? nullptr : source;
        };
        static constexpr TaskWindowPresenter presenters[]{
            taskPresenter<&Desktop::presentVoiceAnalyser, VoiceAnalyser>("voice-analyser"),
            {"canvas-task", [](const GameSession &, const TaskRecord &record) {
                    return canvasSource(record.window) != nullptr;
                },
                [](Desktop &desktop, TaskWindowPresentation request) {
                    auto model = canvasSource(request.kind)->observe(desktop, request.handle);
                    const auto accepted = desktop._viewSources.find(request.target);
                    desktop._taskWindows.add(std::make_unique<CanvasTaskWindow>(
                        *desktop._renderer, *desktop._shared, desktop._buttons, desktop._messages, request.handle,
                        request.now, std::move(request.target),
                        accepted == desktop._viewSources.end() ? nullptr : accepted->second,
                        std::move(model), desktop.taskWindowActions(request.handle)));
                }},
            taskPresenter<&Desktop::presentSecurityBypass, SecurityBypass>("security-bypass"),
            taskPresenter<&Desktop::presentProgressTool, ProgressTool>("progress-tool"),
            taskPresenter<&Desktop::presentDecypher, Decypher>("decypher"),
            taskPresenter<&Desktop::presentPasswordBreaker, PasswordBreaker>("password-breaker"),
            {"file-tool",
                [](const GameSession &, const TaskRecord &record) {
                    return fileToolKind(record.window).has_value();
                },
                [](Desktop &desktop, TaskWindowPresentation request) {
                    auto tool = sessionFileTool(*desktop._session, request.handle);
                    if (!tool) throw std::logic_error("File tool is no longer available");
                    desktop.presentFileTool(std::move(*tool), request.now, std::move(request.target));
                }},
            {"tutorial", acceptsWindowKind<Tutorial>,
                [](Desktop &desktop, TaskWindowPresentation request) {
                    const auto observation = request.reopening ? std::optional{desktop.tutorialObservation()} : std::nullopt;
                    desktop.presentTutorial(request.handle, request.now, std::move(request.target), observation);
                }},
        };
        const auto &[presenter, capability] = *binding;
        auto adapter = std::ranges::find(presenters, presenter, &TaskWindowPresenter::name);
        if (adapter == std::end(presenters)) {
            const std::array<ScriptValue, 2> legacy{std::string(kind), presenter};
            auto compatibility = presentersContent.activateView(taskPresenterCompatibility);
            const auto name = std::get<std::string>(compatibility->invoke("normalize", legacy));
            adapter = std::ranges::find(presenters, name, &TaskWindowPresenter::name);
        }
        if (adapter == std::end(presenters) || !adapter->accepts(*_session, *task))
            throw std::runtime_error("Unavailable task window presenter");

        component = capability;
        if (window && window->capability() != capability)
            throw std::runtime_error("Task window presenter does not match the live window");

        const auto &views = window && entry == TaskWindowEntry::Reopen
            ? window->actionSelection(*_shared->content) : *_shared->content;
        auto choice = taskWindowRoute(views, {capability, phase, role, visible});
        if (!choice.command) return;
        if (visible && entry == TaskWindowEntry::Reopen) {
            applyTaskWindowCommand(handle, taskWindowCommand(*choice.command, false));
            return;
        }
        auto &[action, target] = *choice.command;
        if (action == "raise" && visible && target.empty()) {
            _taskWindows.place(handle, TaskWindows::StackPlacement::Front);
            return;
        }
        if (action != "show" || visible || target.empty())
            throw std::runtime_error("Incompatible task window route");

        std::string windowCapability(capability);
        const auto accepted = _viewSources.find(target);
        auto actionSelection = accepted == _viewSources.end() ? nullptr : accepted->second;
        adapter->present(*this, {handle, task->window, now, std::move(target), reopening});
        if (auto *installed = _taskWindows.find(handle)) {
            installed->setRouting(std::move(windowCapability), std::move(role));
            installed->setActionSelection(std::move(actionSelection));
        }
    } catch (const std::exception &error) {
        if (!reopening) throw;
        record(component, error.what());
        _taskFailure = true;
    }
}
void Desktop::publishGatewayDestruction(SessionSecurityChange &change) {
    const bool endingAvailable = _terminalPublication && _shared->sessions;
    const std::array<ScriptValue, 1> facts{endingAvailable};
    const auto destination = _shared->content->invokeView("hacker-elite:gateway-loss-destination", "handle", facts, {});
    if (destination == "connection-lost" && endingAvailable) {
        bool accepted = false;
        _terminalPublication(LiveEnding::GatewayLoss, change.state(), _now, [&] {
            auto result = _session->completeGatewayLoss(change, *_shared->sessions, *_shared->content);
            accepted = true;
            return result;
        });
        if (!accepted)
            throw std::logic_error("Gateway loss presenter did not accept the replacement");
        return;
    }
    if (destination != "desktop")
        throw std::runtime_error("Invalid gateway loss destination");
    const auto &after = change.state();
    bool closePane = false;
    if (const auto *pane = localFormPane()) {
        const std::array<ScriptValue, 2> args{std::string(pane->snapshot()),
                                              std::string(after.connected ? "connected" : "disconnected")};
        const auto choice = _shared->content->invokeView("hacker-elite:gateway-loss-pane", "handle", args, {});
        if (choice != "keep" && choice != "close")
            throw std::runtime_error("Invalid gateway loss pane decision");
        closePane = choice == "close";
    }
    const auto reopen = [&](std::string_view snapshot, std::string_view operation) {
        const std::array<ScriptValue, 2> args{std::string(snapshot), std::string(operation)};
        const auto choice = _shared->content->invokeView("hacker-elite:gateway-loss-overlay", "handle", args, {});
        if (choice == "reopen") return true;
        if (choice == "close") return false;
        throw std::runtime_error("Invalid gateway loss overlay decision");
    };
    const bool reopenLayout = _layout && reopen(_layout->snapshot(), _layout->operation());
    const bool reopenSoftware = _software && _software->visible() &&
                                reopen(SoftwareLauncher::snapshot, _software->routeName());

    std::optional<ButtonManager::Replacement> overlayControls;
    std::unique_ptr<LocalFormPane> layout;
    std::unique_ptr<SoftwareLauncher> software;
    if (_layout || _software) {
        auto removed = _layout ? _layout->registrations() : std::vector<std::shared_ptr<Button>>{};
        if (_software) {
            const auto controls = _software->registrations();
            removed.insert(removed.end(), controls.begin(), controls.end());
        }
        overlayControls.emplace(_buttons, removed);
        if (reopenLayout) {
            layout = _layout->prepareHardware(gatewaySource(after.gateway, LocalFormPane::Display::Layout), _now);
        } else if (_layout) {
            overlayControls->attach(_map->registrations());
            _map->draw();
        }
        if (reopenSoftware)
            software = _software->prepareForGateway(*_shared, after.gateway.files, _now);
    }
    const auto commit = [&] {
        auto disconnect = prepareDisconnect(&after, change.lostLogins());
        installDisconnection(disconnect, [&] { _session->commitSecurity(change); });
    };
    const bool lostSelection = _toolbar->configureUpgrades(after.gateway.upgrades, _now, commit,
                                                           HudToolbar::SelectionLoss::Clear);
    _layout = std::move(layout);
    _software = std::move(software);
    if (overlayControls) overlayControls->commit(ButtonManager::Replacement::Interaction::Retain);
    raiseEventOverlays(OverlayStackEvent::Gateway);
    if (lostSelection || closePane)
        installLocal(HudToolbar::ClosePane{});
}

void Desktop::serviceAnalysisTarget(const LocalFormPane::TargetRequest &target, std::uint32_t now) {
    auto &tasks = *_session->tasks();
    const auto selected = tasks.selected();
    if (!selected || !tasks.active()) return;
    const auto &world = *_session->state();
    if (!world.connected || world.route.empty() || world.route.back() != target.endpoint) return;

    constexpr auto policy = "hacker-elite:connection-analysis-target";
    bool applying = false;
    try {
        const auto *computer = _session->securityComputer();
        if (!computer || target.ordinal >= computer->systems.size()) return;
        const bool bypass = _session->securityBypass(selected) != nullptr;
        const auto *window = _taskWindows.find(selected);
        const std::string_view capability = bypass ? "security-bypass" :
            window ? window->capability() : "unpresented";
        const std::array<ScriptValue, 4> facts{
            std::string(capability), target.endpoint, std::int64_t(target.ordinal + 1),
            std::int64_t(computer->systems[target.ordinal].type),
        };
        auto program = _shared->content->activateView(policy);
        static const std::array<std::string, 1> exports{"route"};
        program->requireExports(exports);
        const auto route = std::get<std::string>(program->invoke("route", facts));
        if (route.empty()) return;
        if (route == "consume") {
            tasks.completeTarget(selected);
            return;
        }
        if (route != "target" || !bypass) throw std::runtime_error("Unavailable Connection Analysis target action");
        applying = true;
        if (_session->targetSecurityBypass(selected, target.endpoint, target.ordinal))
            if (auto *view = dynamic_cast<CanvasTaskWindow *>(_taskWindows.find(selected)))
                view->anchor(target.bounds, now);
    } catch (const std::exception &error) {
        record(policy, error.what());
        _taskFailure = true;
        if (applying && tasks.selected() == selected) tasks.deselect();
    }
}

void Desktop::serviceAnalysisTargetRequest(std::uint32_t now) {
    if (!_session->tasks()) return;
    if (auto *analysis = analysisPane()) {
        if (const auto target = analysis->takeTargetRequest(); target && !_messages.visible())
            serviceAnalysisTarget(*target, now);
    }
}
void Desktop::serviceTaskWindows(std::string_view phase, std::uint32_t now) {
    for (auto *view : _taskWindows.updating(phase)) {
        const auto component = view->updateService().diagnostic;
        try {
            view->serviceUpdate(now, _messages.visible());
        } catch (const std::exception &error) {
            record(component.empty() ? phase : component, error.what());
            _taskFailure = true;
        }
        if (!live()) return;
    }
    _taskWindows.removeInactive(phase);
}

namespace {
constexpr auto taskAttachmentTarget = "hacker-elite:desktop-task-view-attachment";
constexpr auto taskAttachmentLifecycle = "hacker-elite:desktop-task-attachment-lifecycle";
constexpr auto taskAttachmentSelection = "hacker-elite:desktop-task-attachment-selection";

struct TaskAttachment {
    TaskHandle task;
    std::string role;
};

std::vector<TaskAttachment> selectTaskAttachments(const ContentSet &content, std::span<const TaskRecord> records,
                                                  const TaskWindows &windows,
                                                  bool validateOnly = false) {
    using enum ScriptKind;
    std::vector<TaskAttachment> selected;
    selected.reserve(records.size());
    std::vector<bool> requested(records.size());
    std::vector<std::optional<std::string>> roles(records.size());
    bool selecting = false;
    const auto index = [&](const ScriptValue &argument) {
        const auto value = std::get<std::int64_t>(argument);
        if (!selecting || value < 1 || std::uint64_t(value) > records.size())
            throw std::runtime_error("Invalid task attachment candidate index");
        return static_cast<std::size_t>(value - 1);
    };
    const auto roleAt = [&](std::size_t at) -> const std::string & {
        auto &role = roles[at];
        if (!role) {
            const auto &record = records[at];
            const auto *window = windows.find(record.handle);
            role = window ? std::string(window->role()) : selectTaskWindowRole(content, taskWindowKindId(record.window));
        }
        return *role;
    };
    auto policy = content.activateView(taskAttachmentSelection, {
        {"task_kind", {Integer}, String, [&](auto args) -> ScriptValue {
            return roleAt(index(args[0]));
        }},
        {"task_visible", {Integer}, Boolean, [&](auto args) -> ScriptValue {
            return windows.find(records[index(args[0])].handle) != nullptr;
        }},
        {"attach_task", {Integer}, Nil, [&](auto args) -> ScriptValue {
            const auto at = index(args[0]);
            const auto &role = roleAt(at);
            if (requested[at] || role.empty())
                throw std::runtime_error("Unavailable or duplicate task attachment");
            requested[at] = true;
            selected.push_back({records[at].handle, role});
            return {};
        }},
    }, {.hostCalls = 4 * TaskCpuPolicy::maxTasks});
    if (validateOnly) {
        static const std::array<std::string, 1> exports{"select"};
        policy->requireExports(exports);
        return {};
    }
    const std::array<ScriptValue, 1> args{std::int64_t(records.size())};
    selecting = true;
    if (!std::holds_alternative<std::monostate>(policy->invoke("select", args)))
        throw std::runtime_error("Invalid task attachment selection result");
    return selected;
}
}

void Desktop::reportTaskAttachmentFailure() {
    _taskAttachment.handoff.reset();
    record(taskAttachmentTarget, "Invalid Desktop task view attachment; keeping pending requests");
}

Desktop::TaskAttachmentPolicies Desktop::selectTaskViewAttachment(const ContentSet &content, bool recover) {
    const auto load = [&](const char *target, const char *entry) -> std::unique_ptr<ScriptProgram> {
        try {
            auto view = content.activateView(target);
            const std::array<std::string, 1> exports{entry};
            view->requireExports(exports);
            return view;
        } catch (const std::exception &error) {
            if (!recover) throw std::runtime_error(std::string(target) + ": " + error.what());
            record(target, error.what());
            return {};
        }
    };
    TaskAttachmentPolicies policies{load(taskAttachmentTarget, "attach"), load(taskAttachmentLifecycle, "admit")};
    if (!recover) {
        try {
            selectTaskAttachments(content, {}, _taskWindows, true);
        } catch (const std::exception &error) {
            throw std::runtime_error(std::string(taskAttachmentSelection) + ": " + error.what());
        }
    }
    return policies;
}

bool Desktop::admitTaskViewAttachment(std::string_view phase, std::size_t taskCount) {
    if (!_taskAttachment.lifecycle) return true;
    try {
        const std::array<ScriptValue, 2> facts{std::string(phase), std::int64_t(taskCount)};
        return std::get<bool>(_taskAttachment.lifecycle->invoke("admit", facts));
    } catch (const std::exception &error) {
        _taskAttachment.lifecycle.reset();
        record(taskAttachmentLifecycle, error.what());
        return true;
    }
}

void Desktop::commitRemotePage(ButtonManager::Replacement &controls, std::string_view handoff) {
    using Replacement = ButtonManager::Replacement;
    controls.commit(Replacement::Interaction::Reset,
                    handoff == "reload" ? Replacement::Placement::PreviousLayer : Replacement::Placement::Front);
    remotePagePublished(handoff);
}

void Desktop::remotePagePublished(std::string_view handoff) {
    if (!_taskAttachment.handoff || !live()) return;

    try {
        std::string_view operation;
        if (const auto *view = _remotePage.get<RemoteView>(); view && !view->consoleView()) {
            if (const auto *entry = std::get_if<RemoteOperation>(&view->destination()))
                operation = remoteOperationName(*entry);
            else
                operation = "menu";
        }
        const std::array<ScriptValue, 3> facts{
            std::string(_remotePage.kind()), std::string(handoff), std::string(operation),
        };
        const auto result = std::get<std::string>(_taskAttachment.handoff->invoke("attach", facts));
        if (result == "attach") _attachTaskViews = true;
        else if (result == "clear") _attachTaskViews = false;
        else if (result != "keep") throw std::runtime_error("Unknown task view attachment");
    } catch (const std::exception &) {
        reportTaskAttachmentFailure();
    }
}

void Desktop::prepareTutorialViews(const ContentSet &content) {
    try {
        _tutorialPaneView = content.activateView(tutorialPaneTarget);
        static const std::array<std::string, 1> exports{"classify"};
        _tutorialPaneView->requireExports(exports);
    } catch (const std::exception &) {
        reportTutorialPaneFailure();
    }

    try {
        _tutorialRemotePageView = content.activateView(tutorialRemotePageTarget);
        static const std::array<std::string, 1> exports{"classify"};
        _tutorialRemotePageView->requireExports(exports);
    } catch (const std::exception &) {
        reportTutorialRemotePageFailure();
    }
}

std::vector<Desktop::TaskViewService> Desktop::selectTaskViewServices(const ContentSet &content, bool recover) {
    constexpr auto windowPhase = [](std::string_view name) -> DesktopOperation<TaskViewService> {
        return {name, name};
    };
    static constexpr DesktopOperation<TaskViewService> operations[]{
        windowPhase("gateway-devices"),
        {securityBypassService, +[](Desktop &d, std::uint32_t now) {
            d.serviceAnalysisTargetRequest(now);
            d.serviceTaskWindows(securityBypassService, now);
        }},
        windowPhase("file-tools"),
        windowPhase("voice-analyser"),
        windowPhase("ip-lookup"),
        windowPhase("agent-directory"),
        windowPhase("revelation-tracker"),
        windowPhase("task-panel"),
        windowPhase("decypher"),
        windowPhase("progress-tools"),
        windowPhase("password-breaker"),
        windowPhase("tutorial"),
        {"cpu", +[](Desktop &d, std::uint32_t now) {
            d.serviceCpuPanel(now);
        }},
        {"stacking", +[](Desktop &d, std::uint32_t) {
            if (const auto *tasks = d._session->tasks())
                d.serviceTaskStacking(tasks->selected());
        }},
    };
    constexpr auto target = "hacker-elite:desktop-task-view-services";
    return desktopOrderWithRecovery(content, target, operations, recover, [&] {
        record(target, "Invalid Desktop task view service order; using recovery order");
    });
}

void Desktop::serviceTasks(std::uint32_t now) {
    if (!live()) return;
    for (const auto &service : _taskViewServices) {
        if (const auto *phase = std::get_if<std::string_view>(&service))
            serviceTaskWindows(*phase, now);
        else
            std::get<RequestDelivery>(service)(*this, now);
        if (!live()) return;
    }
    raiseEventOverlays(OverlayStackEvent::Tasks);
}

void Desktop::retireFailedTutorial(TaskHandle task, std::string_view error) {
    record("tutorial", std::string(error));
    _taskFailure = true;
    auto *tasks = _session->tasks();
    if (!tasks || !tasks->active()) return;
    try {
        tasks->remove(task, TaskRetirement::Failed);
    } catch (const std::exception &cleanup) {
        record("tasks", cleanup.what());
    }
}

const std::array<Desktop::CpuRequestKind, 4> Desktop::cpuRequestKinds{{
    {std::nullopt, "none", CpuPanelStep::Synchronize},
    {HudCpu::TaskRequest::Action::Show, "show", CpuPanelStep::Reopen},
    {HudCpu::TaskRequest::Action::IncreasePriority, "increase", CpuPanelStep::Increase},
    {HudCpu::TaskRequest::Action::DecreasePriority, "decrease", CpuPanelStep::Decrease},
}};

Desktop::CpuPanelPlans Desktop::selectCpuPanelService(const ContentSet &content) {
    using enum CpuPanelStep;
    auto view = content.activateView("hacker-elite:desktop-cpu-service");
    CpuPanelPlans plans;
    for (std::size_t kind = 0; kind < cpuRequestKinds.size(); ++kind) {
        const auto &request = cpuRequestKinds[kind];
        const DesktopOperation<CpuPanelStep> operations[]{
            {"show", Reopen},
            {"increase", Increase},
            {"decrease", Decrease},
            {"sync", Synchronize},
            {"attach", Attach},
            {"sync-after-presentation", SynchronizeAfterPresentation},
            {request.action ? "request" : "", request.legacy},
        };
        for (std::size_t pending = 0; pending < plans[kind].size(); ++pending) {
            const std::array<ScriptValue, 2> facts{std::string(request.name), bool(pending)};
            auto plan = desktopSelection(std::get<std::string>(view->invoke("order", facts)), operations);
            const auto commands = std::ranges::count_if(plan, [](auto step) {
                return step == Reopen || step == Increase || step == Decrease;
            });
            if (commands > (request.action ? 1 : 0) ||
                (!pending && std::ranges::find(plan, Attach) != plan.end()))
                throw std::runtime_error("CPU service selected an unavailable operation");
            plans[kind][pending] = std::move(plan);
        }
    }
    return plans;
}

void Desktop::prepareCpuPanelService(const ContentSet &content) {
    try {
        _cpuPanelPlans = selectCpuPanelService(content);
    } catch (const std::exception &) {
        for (auto &plans : _cpuPanelPlans)
            for (auto &plan : plans)
                plan = {CpuPanelStep::Synchronize};
        record("hacker-elite:desktop-cpu-service", "Invalid Desktop CPU service order; refreshing rows only");
    }
}

void Desktop::serviceCpuPanel(std::uint32_t now) {
    auto *tasks = _session->tasks();
    if (!tasks)
        return;

    try {
        const auto request = _cpu->takeTaskRequest([&](TaskHandle task) {
            return !_messages.visible() && tasks->active() && tasks->contains(task);
        });
        const auto action = request ? std::optional(request->action) : std::nullopt;
        const auto kind = std::ranges::find(cpuRequestKinds, action, &CpuRequestKind::action);
        const auto &plan = _cpuPanelPlans.at(kind - cpuRequestKinds.begin())[_attachTaskViews];
        bool presented = false;
        for (const auto step : plan) {
            using enum CpuPanelStep;
            switch (step) {
            case Reopen:
                presentTaskWindow(request->task, now, TaskWindowEntry::Reopen);
                presented = true;
                break;
            case Increase:
                tasks->changePriority(request->task, TaskPriorityChange::Increase);
                break;
            case Decrease:
                tasks->changePriority(request->task, TaskPriorityChange::Decrease);
                break;
            case Synchronize:
                _cpu->synchronize(tasks->snapshot(), now);
                break;
            case Attach: {
                const auto records = tasks->snapshot();
                if (!admitTaskViewAttachment("service", records.size()))
                    break;
                _attachTaskViews = false;
                const auto *layers = selectedView(reloadPolicy);
                const auto &content = layers ? *layers : *_shared->content;
                const auto batch = selectTaskAttachments(content, records, _taskWindows);
                for (const auto &task : batch)
                    presentTaskWindow(task.task, now, TaskWindowEntry::Attach, task.role);
                presented = true;
                break;
            }
            case SynchronizeAfterPresentation:
                if (presented) _cpu->synchronize(tasks->snapshot(), now);
                break;
            }
        }
    } catch (const std::exception &error) {
        record("desktop.cpu", error.what());
        _taskFailure = true;
    }
}

Desktop::TaskStacking Desktop::observeTaskStacking(TaskHandle selected) const {
    const auto *window = _taskWindows.find(selected);
    if (!window || !window->active() || window->capability().empty()) return {};
    return {selected, _taskWindows.frontTask(), window->followsPointer(), _session->state()->speed > 0};
}

std::optional<TaskWindows::StackPlacement> Desktop::selectTaskStacking(const ContentSet &content,
                                                                     const TaskStacking &facts) const {
    const auto *window = _taskWindows.find(facts.selected);
    const auto *tasks = _session->tasks();
    if (!window || !tasks || !tasks->contains(facts.selected)) return {};

    const auto choice = taskWindowRoute(content,
        {window->capability(), "foreground", window->role(), true, facts.following, facts.running,
         facts.front == facts.selected});
    if (!choice.command) return {};
    if (choice.command->argument.empty()) {
        if (choice.command->name == "raise") return TaskWindows::StackPlacement::Front;
        if (choice.command->name == "lower") return TaskWindows::StackPlacement::Back;
    }
    throw std::runtime_error("Incompatible task window stacking action");
}

void Desktop::serviceTaskStacking(TaskHandle selected) {
    const auto observed = observeTaskStacking(selected);
    if (observed == _taskStacking) return;
    _taskStacking = observed;

    try {
        auto *tasks = _session->tasks();
        if (!tasks || !tasks->active()) return;
        const auto source = _viewSources.find(reloadPolicy);
        const auto &content = source != _viewSources.end() && source->second ? *source->second : *_shared->content;
        const auto placement = selectTaskStacking(content, observed);
        if (!placement) return;
        _taskWindows.place(selected, *placement);
        _taskStacking.front = _taskWindows.frontTask();
    } catch (const std::exception &error) {
        record("desktop.task-window", error.what());
        _taskFailure = true;
    }
}
} // namespace HackerElite
