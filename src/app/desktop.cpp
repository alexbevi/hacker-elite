// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/desktop.h"
#include "debug/log.h"
#include "game/plot.h"
#include "ui/caption_reveal.h"
#include "ui/login_input.h"
#include "ui/public_server_controls.h"
#include <ctime>
#include <utility>

namespace HackerElite {
namespace {
bool ownsConnectionAnalysis(const SessionState &state) {
    return std::ranges::find(state.gateway.upgrades, "HUD_ConnectionAnalysis") != state.gateway.upgrades.end();
}
bool ownsLanView(const SessionState &state) {
    return std::ranges::find(state.gateway.upgrades, "HUD_LANView") != state.gateway.upgrades.end();
}

constexpr auto owner = "Desktop navigation";
void check(bool ok) {
    if (!ok)
        throw std::runtime_error(SDL_GetError());
}
class PublicRegistrationForm {
public:
    PublicRegistrationForm(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons,
                           MessageBox &messages)
        : controls(shared.data, shared.content->catalogs(), shared.assets->fonts, shared.locale, shared.localized,
                   {&buttons, &messages}),
          _painter(renderer, shared.assets->fonts, shared.assets->theme),
          _backgrounds(renderer, shared.assets->theme), _buttons(buttons) {
        const auto &fonts = shared.assets->fonts;
        const auto &catalogs = shared.content->catalogs();
        const bool reference = !shared.localized && shared.locale == "en";
        const auto text = [&](std::string_view id, RemoteTextStyle style, SDL_Rect bounds) {
            return prepareRemoteText(shared.data, fonts, catalogs.lookup(shared.locale, id), style, bounds, reference);
        };
        _captions.push_back(text("org.hackerelite.base:registration.title", RemoteTextStyle::Title, {80, 60, 350, 25}));
        _captions.push_back(text("org.hackerelite.base:registration.subtitle", RemoteTextStyle::Subtitle, {80, 80, 350, 20}));
        _captions.push_back(text("org.hackerelite.base:desktop.public.registration.privacy", RemoteTextStyle::Body, {80, 270, 360, 100}));

        constexpr auto submit = "publicserver_registration_done";
        constexpr std::array ids{"publicserver_registration_name", "publicserver_registration_password",
                                 "publicserver_registration_confirmation"};
        constexpr std::array labels{"org.hackerelite.base:registration.name.label",
                                    "org.hackerelite.base:registration.password.label",
                                    "org.hackerelite.base:registration.confirmation.label"};
        InputConfiguration layout{{}, submit};
        for (std::size_t i = 0; i < ids.size(); ++i) {
            const auto y = 140 + static_cast<int>(i) * 30;
            _captions.push_back(text(labels[i], RemoteTextStyle::Button, {80, y, 170, 20}));
            controls.add(ids[i], {270, y, 170, 20});
            buttons.makeEditable(ids[i]);
            layout.fields.push_back({ids[i], i == 0 ? InputFieldStyle::BoxedText : InputFieldStyle::Password});
        }
        _doneText = text("org.hackerelite.base:registration.done", RemoteTextStyle::Button, {270, 400, 100, 20});
        _done = controls.add(submit, _doneText->bounds);
        _done->caption = _doneText->text;
        _done->on(PointerAction::Up, [weak = std::weak_ptr<bool>(_submitted)](Button &) {
            if (const auto submitted = weak.lock())
                *submitted = true;
        });
        _input = std::make_unique<LoginInput>(*SDL_GetRenderWindow(&renderer), renderer, shared.data, fonts, buttons,
            messages, catalogs, shared.assets->theme, shared.locale, reference, std::move(layout));
    }

    void event(const SDL_Event &event) { _input->event(event); }
    bool takeSubmit() { return std::exchange(*_submitted, false); }
    bool animating() const { return _input->animating(); }
    void draw() {
        for (const auto &caption : _captions)
            _painter.draw(caption);
        _backgrounds.button(_done->bounds, _buttons.state(_done));
        _painter.draw(*_doneText);
        _input->draw(std::time(nullptr));
    }

    PublicServerControls controls;
private:
    RemoteTextPainter _painter;
    ButtonBackgrounds _backgrounds;
    ButtonManager &_buttons;
    std::vector<RemoteText> _captions;
    std::optional<RemoteText> _doneText;
    std::shared_ptr<Button> _done;
    std::shared_ptr<bool> _submitted = std::make_shared<bool>(false);
    std::unique_ptr<LoginInput> _input;
};
} // namespace
struct Desktop::Gateway {
    struct LostLogins {
        CatalogSelection message;
        RemoteText text;
        std::unique_ptr<CaptionReveal> reveal;
        std::shared_ptr<Button> control;
    };
    std::string kind;
    std::array<RemoteText, 5> text;
    std::array<std::string, 2> tips;
    std::vector<std::shared_ptr<Button>> controls;
    bool second = false, messageScreen = false;
    std::unique_ptr<CaptionReveal> reveal;
    std::optional<CatalogSelection> message;
    std::optional<LostLogins> lost;
};
struct Desktop::Disconnection {
    enum class Reason { User, Remote };
    SessionState candidate;
    std::vector<std::string> before;
    HudHeader::LocationPresentation location;
    std::optional<SessionConnectionChange> change;
    Reason reason;
};
struct Desktop::Connection {
    SessionState candidate;
    std::vector<std::string> before;
    HudHeader::LocationPresentation location;
    std::string mapCaption;
    bool connectedBefore = false;
    SessionConnectionChange change;
};
struct Desktop::PublicPage {
    std::unique_ptr<PublicServerAbout> about;
    std::unique_ptr<PublicServerMenu> menu;
    std::unique_ptr<PublicServerMembership> membership;
    std::unique_ptr<PublicRegistrationForm> registration;
    std::unique_ptr<PublicServerAboutView> aboutView;
    std::unique_ptr<PublicServerMenuView> menuView;
    std::unique_ptr<PublicServerMembershipView> membershipView;
    const std::vector<std::shared_ptr<Button>> &registrations() const {
        if (registration)
            return registration->controls.registrations();
        return about ? about->registrations() : menu ? menu->registrations() : membership->registrations();
    }
    void update(std::uint32_t now, bool animateButtons) {
        if (about)
            about->update(now);
        else if (menu)
            menu->update(now, animateButtons);
        else if (membership)
            membership->update(now);
    }
    void draw() {
        if (about)
            aboutView->draw(*about);
        else if (menu)
            menuView->draw(*menu);
        else if (membership)
            membershipView->draw(*membership);
        else
            registration->draw();
    }
    void message(const CatalogSelection &title, const CatalogSelection &body, std::uint32_t now) {
        if (registration) {
            registration->controls.showError(title, body, now);
            return;
        }
        auto *controls = about ? about->_controls.get() : menu ? menu->_controls.get() : membership->_controls.get();
        controls->show(title, body, now);
    }
    bool animating() const { if (registration) return registration->animating(); return about ? about->animating() : menu ? menu->animating() : membership->animating(); }
    std::optional<std::string> takeError() {
        if (registration)
            return {};
        return about ? about->takeError() : menu ? menu->takeError() : membership->takeError();
    }
    std::optional<std::string> takeRequest() {
        if (registration && registration->takeSubmit())
            return "refuse-registration";
        if (about && about->takeMenuRequest())
            return "menu";
        if (menu)
            if (auto request = menu->takeRequest())
                return *request == PublicServerDestination::About ? "about" : "membership";
        if (membership)
            if (auto request = membership->takeRequest())
                return *request == MembershipDestination::Menu ? "menu" : "registration";
        return {};
    }
    void enter(SDL_Renderer &renderer, const SDL_Event &event, std::uint32_t now) {
        if (about)
            about->event(renderer, event, now);
        else if (membership)
            membership->event(renderer, event, now);
    }
};
Desktop::Desktop(SDL_Renderer &renderer, const CatalogLoginData &shared, GameSession &session,
                 const SessionState &initial, std::uint32_t now, Entry entry, TaskClock taskClock,
                 WorldUpdateExecution worldExecution)
    : _renderer(&renderer), _shared(&shared), _session(&session), _worldUpdates(session, worldExecution), _now(now),
      _taskClock(std::move(taskClock)),
      _messages(shared.data, _buttons, shared.assets->fonts, shared.content->catalogs(), shared.locale, 1024, 768,
                shared.localized),
      _quicksaves(renderer, shared, _buttons, _messages, QuicksaveBar::Placement::Desktop),
      _gatewayPainter(renderer, shared.assets->fonts, shared.assets->theme),
      _gatewayLegacy(renderer, shared.assets->fonts.get(FontRole::Small)),
      _gatewayBackgrounds(renderer, shared.assets->theme),
      _tooltips(renderer, shared.assets->fonts, shared.assets->theme),
      _messageView(renderer, shared.assets->fonts, shared.assets->theme) {
    if (!initial.bootComplete || !shared.resources)
        throw std::runtime_error("Desktop requires a completed candidate and selected resources");
    const auto &content = *shared.content;
    const auto &fonts = shared.assets->fonts;
    _tutorials.reserve(TaskCpuPolicy::maxTasks);
    _passwordBreakers.reserve(TaskCpuPolicy::maxTasks);
    _voiceAnalysers.reserve(TaskCpuPolicy::maxTasks);
    _traceTrackers.reserve(TaskCpuPolicy::maxTasks);
    _gatewayDevices.reserve(TaskCpuPolicy::maxTasks);
    _ipLookups.reserve(TaskCpuPolicy::maxTasks);
    _agentDirectories.reserve(TaskCpuPolicy::maxTasks);
    _revelationTrackers.reserve(TaskCpuPolicy::maxTasks);
    _progressTools.reserve(TaskCpuPolicy::maxTasks);
    _decyphers.reserve(TaskCpuPolicy::maxTasks);
    _fileTools.reserve(TaskCpuPolicy::maxTasks);
    _taskViewOrder.reserve(TaskCpuPolicy::maxTasks);
    _buttons.enableTooltips(shared.data, fonts, shared.locale, 768, !shared.localized && shared.locale == "en");
    _map = std::make_unique<CompactMap>(shared.data, content, shared.locale, fonts, _buttons, _messages, session,
                                        initial, *shared.resources, 1024, shared.localized);
    _toolbar = std::make_unique<HudToolbar>(content, shared.locale, _buttons, _messages, *shared.resources, 768, now);
    if (ownsConnectionAnalysis(initial))
        _toolbar->installConnectionAnalysis(content, shared.locale, now);
    if (ownsLanView(initial)) _lanViewToggle = prepareLanViewToggle();
    const auto setSpeed = [this](unsigned speed) {
        if (!live())
            throw std::runtime_error("Cannot change speed for an inactive desktop");
        prepareSessionCommand(*_session, SetSessionSpeed{speed}).commit(*_session);
    };
    _header = std::make_unique<HudHeader>(shared.data, content, shared.locale, fonts, _buttons, _messages, setSpeed,
                                         sessionHudHeader(initial), *shared.resources, shared.localized);
    _cpu = std::make_unique<HudCpu>(shared.data, content.catalogs(), shared.locale, fonts, _buttons, shared.localized);
    _notifications = std::make_unique<HudNotifications>(content, shared.locale, _buttons, _messages,
                                                        sessionHudNotifications(initial), *shared.resources, 1024, 768,
                                                        now);
    _mapView = std::make_unique<CompactMapView>(renderer, fonts, shared.assets->theme, *_map);
    _toolbarView = std::make_unique<HudToolbarView>(renderer, *_toolbar);
    _headerView = std::make_unique<HudHeaderView>(renderer, fonts, shared.assets->theme, *_header);
    _cpuView = std::make_unique<HudCpuView>(renderer, fonts);
    _notificationView = std::make_unique<HudNotificationsView>(renderer, *_notifications);
    _reconnectRecoveredGateway = entry == Entry::GatewayRecovered;
    _candidate = &initial;
    try {
        dispatch("entry", entry == Entry::GatewayExchanged || entry == Entry::GatewayRecovered ? "upgrade" :
                          entry == Entry::Restored ? "login" : "started", now);
        _candidate = nullptr;
    } catch (...) {
        _candidate = nullptr;
        throw;
    }
    if (!_gateway && !_links)
        throw std::runtime_error("Desktop start did not prepare a remote page");
}
Desktop::~Desktop() {
    _fileTools.clear();
    _voiceAnalysers.clear();
    _traceTrackers.clear();
    _gatewayDevices.clear();
    _securityBypasses.clear();
    _ipLookups.clear();
    _agentDirectories.clear();
    _revelationTrackers.clear();
    _progressTools.clear();
    _decyphers.clear();
    _passwordBreakers.clear();
    _tutorials.clear();
    _software.reset();
    _dialler.reset();
    _layout.reset();
    retireMemory();
    retireStatus();
    _composer.reset();
    _mail.reset(); _mission.reset();
    _hardwareView.reset();
    _hardware.reset();
    _financeView.reset();
    _finance.reset();
    _accountView.reset();
    _account.reset();
    _bankView.reset();
    _bank.reset();
    _records.reset();
    _hostRecords.reset();
    _stockQuotes.reset();
    _registration.reset();
    _criminalRecords.reset();
    _files.reset();
    _logs.reset();
    _console.reset();
    _transfer.reset();
    _gateways.reset();
    _help.reset();
    _news.reset();
    _board.reset();
    _contact.reset();
    _market.reset();
    _hardwareMarket.reset();
    _computer.reset();
    _highSecurity.reset();
    _companyContacts.reset();
    _phone.reset();
    _service.reset();
    _lanNavigation.reset();
    _passwordScreen.reset();
    _public.reset();
    removeGateway();
}
bool Desktop::live() const {
    return _started && _session->revision() == _revision && _session->state() && _session->state()->bootComplete;
}
void Desktop::prepareRestoredPause() { _header->showPause(_now); }
void Desktop::start(std::uint32_t now) noexcept {
    if (_started)
        return;
    _revision = _session->revision();
    _started = true;
    _map->start();
    if (_links)
        _links->start();
    _notifications->start();
    _toolbar->rebaseClock(now);
    _notifications->rebaseClock(now);
    if (_reconnectRecoveredGateway) {
        try {
            constexpr std::string_view publicServer = "234.773.0.666";
            const auto &state = *_session->state();
            if (!state.findHost(publicServer) || destination(publicServer) != "public-server") return;
            auto route = state.route;
            route.push_back(std::string(publicServer));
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
void Desktop::request(std::string source, std::string action, std::uint32_t now) {
    if (!live() || _navigationFailed || _messages.visible())
        return;
    dispatch(source, action, now);
}
void Desktop::dispatch(std::string_view source, std::string_view action, std::uint32_t now) {
    _now = now;
    _dispatching = true;
    _messageOwner = MessageOwner::Desktop;
    if (source == "public-server")
        _messageOwner = MessageOwner::Public;
    else if (source == "bank")
        _messageOwner = MessageOwner::Bank;
    else if (source == "public-service" || source == "public-topic")
        _messageOwner = MessageOwner::PublicService;
    struct Call {
        Desktop &owner;
        explicit Call(Desktop &d) : owner(d) {}
        Call(const Call &) = delete;
        Call &operator=(const Call &) = delete;
        ~Call() {
            owner._dispatching = false;
            owner._messageOwner = MessageOwner::Desktop;
            owner._effect = Effect::None;
            owner._staged.reset();
            owner._sounds.discardStaged();
            owner._nextGateway.reset();
            owner._nextDisconnect.reset();
            owner._nextConnection.reset();
            owner._nextDialRoute.clear();
            owner._nextDialTarget.clear();
            owner._nextPublic.clear();
            owner._nextLocal.clear();
            owner._mailRequest.reset();
            owner._nextBank.clear();
            owner._financeRequest.reset();
            owner._nextAccountSelection.reset();
            owner._nextDialAccount.reset();
            owner._nextDialMode = DialMode::Map;
            owner._nextLinksView.reset();
            owner._nextLinks.reset();
            owner._nextAuthentication.reset();
            owner._nextRegistration.reset();
            owner._nextHighSecurity.reset();
            owner._nextRemoteAccess.reset();
            owner._nextRetainedLanChoice.reset();
            owner._nextServiceAccess.reset();
            owner._nextTopicAccess.reset();
            owner._nextPersonalMailCancel.reset();
            owner._nextCompanyPhone.reset();
            owner._passwordAttempt.reset();
        }
    } call(*this);
    try {
        prepareNavigation(source, action);
        if (_candidate && _effect != Effect::Gateway && _effect != Effect::Links)
            throw std::runtime_error("Desktop start must supply a remote page");
        _sounds.preparePublication();
        installEffect(now);
        if (_layout)
            _layout->raise();
        if (_software)
            _software->raise();
        if (_dialler)
            _dialler->raise();
        if (_software)
            _messages.raise();
        _sounds.publish();
    } catch (const std::exception &why) {
        if (_candidate)
            throw;
        if (source == "remote-computer" || source == "high-security" || source == "software-market" ||
            source == "public-service" || source == "stock-registration" || source == "company-contact" ||
            source == "password-screen" || (source == "bank" && _bankCustomer)) {
            // Failed view preparation keeps the current page and connection.
            record(owner, source == "password-screen" ? "Password destination preparation failed" : why.what());
            const auto title=_shared->content->catalogs().lookup(_shared->locale,"org.hackerelite.base:ui.action.failed.title");
            const auto body=_shared->content->catalogs().lookup(_shared->locale,"org.hackerelite.base:ui.action.failed.body");
            if(source=="company-contact" && _companyContacts)_companyContacts->showError(now);
            else if(source=="public-service" && _service)_service->showMessage(title,body,now);
            else if (source == "bank" && _bank)
                _bank->showMessage(title, body, now);
            else if (source == "bank" && _account)
                _account->showMessage(title, body, now);
            else _messages.showError(title,body,now);
            return;
        }
        navigationFailure(why, now);
    }
}
void Desktop::navigationFailure(const std::exception &why, std::uint32_t now) {
    if (_navigationFailed)
        return;
    _navigationFailed = true;
    _dialler.reset();
    _dialTarget.clear();
    _dialAccount.reset();
    _dialMode = DialMode::Map;
    if (_gateway && _gateway->reveal)
        _gateway->reveal->cancel();
    if (_gateway && _gateway->lost)
        _gateway->lost->reveal->cancel();
    record(owner, why.what());
    _messages.showError(_shared->content->catalogs().lookup(_shared->locale, "org.hackerelite.base:ui.action.failed.title"),
                   _shared->content->catalogs().lookup(_shared->locale, "org.hackerelite.base:ui.action.failed.body"),
                   now);
}
void Desktop::stageMessage(std::string_view key) {
    const auto prefix = "org.hackerelite.base:" + std::string(key);
    _staged = std::pair{_shared->content->catalogs().lookup(_shared->locale, prefix + ".title"),
                        _shared->content->catalogs().lookup(_shared->locale, prefix + ".body")};
    _effect = Effect::Message;
}
void Desktop::prepareLinks() {
    if (_links)
        throw std::runtime_error("Links is already active");
    _nextLinks = std::make_unique<Links>(*_renderer, _shared->assets->theme, _shared->data, *_shared->content,
                                         _shared->locale, _shared->assets->fonts, _buttons, _messages,
                                         *_session, _candidate ? *_candidate : *_session->state(),
                                         *_shared->resources, 768, _shared->localized);
    _nextLinksView =
        std::make_unique<LinksView>(*_renderer, _shared->assets->fonts, _shared->assets->theme, *_nextLinks);
    _nextLinksView->draw(*_nextLinks);
    _effect = Effect::Links;
}
void Desktop::prepareDisconnect(const SessionState *preview, std::span<const std::string> lostLogins,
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
    const std::vector<std::string> lost = preview ? std::vector<std::string>(lostLogins.begin(), lostLogins.end())
                                                  : change->lostLogins();
    _nextDisconnect = std::make_unique<Disconnection>(
        Disconnection{candidate, model.route, std::move(location), std::move(change),
                      preview ? Disconnection::Reason::Remote : Disconnection::Reason::User});
    prepareGateway("disconnected", lost);
    _effect = Effect::Disconnect;
}
void Desktop::prepareNavigation(std::string_view source, std::string_view action) {
    const auto closeLocal = [&] {
        _nextLocal = "none";
        _effect = Effect::Local;
        _sounds.stage(PlaySound{"sounds/close.wav", 0.25f});
    };
    if (source == "entry") {
        if (!_candidate)
            throw std::logic_error("Desktop entry requires a candidate");
        prepareGateway(action);
        _effect = Effect::Gateway;
    } else if (source == "toolbar" && action == "send-mail") {
        if (_composer)
            closeLocal();
        else
            _effect = Effect::Composer;
    } else if ((source == "composer" || source == "notification" || source == "mail" || source == "mission" ||
                source == "finance" || source == "hardware" || source == "memory" || source == "status" ||
                source == "connection-analysis") &&
               action == "close") {
        closeLocal();
    } else if (source == "notification" && action == "mail") {
        if (!_mailRequest || _mailRequest->kind != NotificationKind::Message ||
            !_notifications->current(*_mailRequest))
            throw std::runtime_error("Mail selection requires its current notification");
        _effect = Effect::Mail;
    } else if (source == "notification" && action == "mission") {
        if (!_mailRequest || _mailRequest->kind != NotificationKind::Mission ||
            !_notifications->current(*_mailRequest))
            throw std::runtime_error("Mission selection requires its current notification");
        _effect = Effect::Mission;
    } else if ((source == "mail" || source == "mission") && action == "reply") {
        if (!_replyRequest)
            throw std::runtime_error("Reply requires its captured notification");
        _effect = Effect::Composer;
    } else if (source == "toolbar" && action == "software") {
        _nextSoftwareOpen = !_software || !_software->visible();
        _effect = Effect::Software;
    } else if (source == "toolbar" && (action == "finance" || action == "hardware" || action == "memory" ||
                                       action == "status" || action == "connection-analysis" || action == "none")) {
        if (action == "none")
            closeLocal();
        else {
            _nextLocal = action;
            _effect = Effect::Local;
        }
    } else if (source == "hardware" && action == "layout") {
        if (!_layout) {
            _nextLayoutOpen = true;
            _effect = Effect::Layout;
            _sounds.stage(PlaySound{"sounds/close.wav", 0.25f});
        }
    } else if (source == "gateway-layout" && action == "close") {
        _nextLayoutOpen = false;
        _effect = Effect::Layout;
        _sounds.stage(PlaySound{"sounds/close.wav", 0.25f});
    } else if (source == "finance" && action == "select-account") {
        if (!_finance || !_financeView || !_financeRequest)
            throw std::logic_error("Finance selection is missing");
        _nextAccountSelection =
            std::make_unique<SessionSecurityChange>(_session->prepareCurrentAccount(*_financeRequest));
        _effect = Effect::CurrentAccount;
    } else if (source == "finance" && action == "account") {
        if (!accountAvailable())
            stageMessage("desktop.destination.unavailable");
        else {
            prepareAccountDial();
            _effect = Effect::Dial;
        }
    } else if (source == "bank") {
        if (!bankAvailable())
            stageMessage("desktop.destination.unavailable");
        else if (action == "done" && _bankCustomer)
            _effect = Effect::PublicService;
        else if (action == "account" || action == "menu" || ((action == "statement" || action == "transfer" || action == "repayment" || action == "borrowing") && _bankCustomer)) {
            _nextBank = action;
            _effect = Effect::BankPage;
        } else
            stageMessage("desktop.bank.unavailable");
    } else if (source == "gateway") {
        if (!_gateway)
            throw std::runtime_error("Gateway action requires its current page");
        if (_gateway->kind == "started" && action == "continue") {
            prepareGateway("setup");
            _effect = Effect::Gateway;
        } else if (_reconnectRecoveredGateway && _gateway->kind == "upgrade" && action == "continue" &&
                   _session->state()->connected) {
            _nextPublic = "menu";
            _effect = Effect::Public;
        } else if ((_gateway->kind == "login" || _gateway->kind == "disconnected" || _gateway->messageScreen) && action == "continue") {
            prepareLinks();
        } else if (_gateway->kind == "setup" && (action == "skip" || action == "tutorial")) {
            prepareLinks();
            if (action == "tutorial")
                _effect = Effect::LinksWithTutorial;
        }
    } else if (source == "links" && action == "connect") {
        const auto address = linkAddress();
        if (destination(address) == "unavailable")
            stageMessage("desktop.destination.unavailable");
        else {
            const auto &model = *_session->state();
            auto candidate = model;
            candidate.connected = false;
            candidate.route.resize(1);
            candidate.validate(*_shared->content);
            _nextConnection = std::make_unique<Connection>(
                Connection{candidate, model.route, _header->prepareLocation(sessionHudLocation(candidate)),
                           _map->connectionCaption(false), model.connected,
                           _session->prepareConnection(candidate.route, candidate.connected, *_shared->content)});
            _nextDialRoute = model.route;
            _nextDialTarget = address;
            _nextDialMode = DialMode::Link;
            _effect = Effect::Dial;
        }
    } else if (source == "map" && action == "connect") {
        if (_session->state()->connected)
            throw std::runtime_error("Map dial requires a disconnected route");
        if (destination() == "unavailable")
            stageMessage("desktop.destination.unavailable");
        else {
            _nextDialMode = DialMode::Map;
            _nextDialRoute = _session->state()->route;
            _effect = Effect::Dial;
        }
    } else if (source == "connection") {
        if (!_finishingDial || _session->state()->connected)
            throw std::runtime_error("Connection publication requires dialler completion");
        if (action == "account-complete" && _dialMode == DialMode::Account) {
            if (!accountAvailable())
                stageMessage("desktop.destination.unavailable");
            else {
                prepareAccountConnection();
                _effect = _nextConnection->change.outcome() == ConnectionOutcome::Allowed ? Effect::Bank
                                                                                          : Effect::Connect;
            }
        } else if ((action == "quick-complete" && _dialMode == DialMode::Link) ||
                   (action == "complete" && _dialMode == DialMode::Map)) {
            const auto kind = _dialMode == DialMode::Link ? destination(linkAddress()) : destination();
            if (kind == "unavailable")
                stageMessage("desktop.destination.unavailable");
            else {
                prepareConnection(kind == "mainframe" ? "mainframe-parent" : kind == "gateway" ? "links" : kind == "internal-services" || kind == "company-internal" || kind == "file-server" ? "userid" :
                                  kind == "criminal" ? "criminal-welcome" : kind == "academic" ? "academic-welcome" : kind == "social-security" ? "social-welcome" : kind == "test-machine" ? "test-welcome" :
                                  kind == "internic" ? "internic-welcome" : kind == "bank-public" ? "bank-menu" : kind == "company-public" ? "company-welcome" :
                                  kind == "stock-market" ? "stock-market-welcome" :
                                  kind == "voice-phone" || kind == "lan-router" || kind == "access-terminal" ||
                                  kind == "fixed-notice" || kind == "introversion" || kind == "protovision" ||
                                  kind == "andromeda" || kind == "plot-personal" ? kind : "about");
                if (_nextConnection->candidate.connected &&
                    (kind == "mainframe" || kind == "internal-services" || kind == "company-internal" || kind == "file-server" || kind == "test-machine" || kind == "academic" || kind == "social-security" || kind=="criminal"))
                    _sounds.stage(CacheSound{"sounds/login.wav"});
                _effect = Effect::Connect;
            }
        } else
            throw std::runtime_error("Connection completion mode changed");
    } else if (source == "public-service") {
        if (!_service || !_session->state()->connected || !publicServiceKind(*_session->state(),_session->state()->route.back()))
            throw std::logic_error("Public service requires its current connection");
        if (action == "open-simulation" && _service->canLaunchSimulation()) {
            const auto *principal = _session->remotePrincipal();
            if (!principal || !_session->permitsRemote(RemoteOperation::BrowseGames))
                throw std::logic_error("Simulation requires its authorized briefing");
            _nextTopicAccess = PublicServicePage::TopicAccess{*principal, true, "simulation"};
            _effect = Effect::PublicService;
        } else if (action == "close-simulation" && _service->isSimulation()) {
            prepareDisconnect(nullptr, {}, _session->prepareProtovisionClose(*_shared->content));
        } else if (action == "personal-mail-view" || action == "personal-mail-cancel" || action == "personal-mail-back") {
            const auto *principal = _session->remotePrincipal();
            if (!_service->isPersonalMail() || !principal || !_session->permitsRemote(RemoteOperation::BrowsePersonalComputer))
                throw std::logic_error("Personal mail action requires the current Mail settings page");
            const auto message = _service->requestedPersonalMessage();
            if (action != "personal-mail-back" && !message) throw std::logic_error("Personal mail action requires a message");
            if (action == "personal-mail-cancel")
                _nextPersonalMailCancel.emplace(_session->preparePersonalMailCancel(*message));
            const auto rows = _service->personalMailRows();
            _nextTopicAccess = PublicServicePage::TopicAccess{*principal, true, "mail",
                action == "personal-mail-view" ? message : std::nullopt, std::vector(rows.begin(), rows.end())};
            if (_nextPersonalMailCancel) std::erase(*_nextTopicAccess->personalMailRows, *message);
            _effect = Effect::PublicService;
        } else if (action == "menu" && _service->kind() == PublicServiceKind::Andromeda &&
                   (_service->isWelcome() || _service->isTopic())) {
            _nextTopicAccess = PublicServicePage::TopicAccess{std::nullopt, true, {}};
            _effect = Effect::PublicService;
        } else if (action == "menu" && _service->isTopic()) {
            const auto *principal = _session->remotePrincipal();
            if (!principal) throw std::logic_error("Topic return requires its authenticated connection");
            _nextTopicAccess = PublicServicePage::TopicAccess{*principal,
                _session->permitsRemote(PublicServicePage::topicOperation(_service->kind())), {}};
            _effect = Effect::PublicService;
        } else if (action=="menu" && _service->kind() != PublicServiceKind::LanRouter &&
            _service->kind() != PublicServiceKind::AccessTerminal && _service->kind() != PublicServiceKind::FixedNotice &&
            PublicServicePage::topics(_service->kind()).empty() &&
            (_service->isWelcome() || _service->isAdministration())) _effect=Effect::PublicService;
        else if (action=="browse" && _service->kind()==PublicServiceKind::InterNic && !_service->isWelcome() && !_service->isAdministration())
            _effect=Effect::RemoteLinks;
        else if (action=="password" &&
                 ((_service->kind()==PublicServiceKind::InterNic && !_service->isWelcome() && !_service->isAdministration()) ||
                  (_service->kind()==PublicServiceKind::Introversion && _service->isWelcome()))) _effect=Effect::PasswordScreen;
        else if (action == "lan-node-password" && _service->currentLan() &&
                 (_session->lanPasswordNode() || _session->lanLogServerPage()))
            _effect = Effect::PasswordScreen;
        else if ((action == "lan-enable-locks" || action == "lan-disable-locks" ||
                  action == "lan-enable-bridge" || action == "lan-disable-bridge") && _service->currentLan()) {
            const bool bridge = action == "lan-enable-bridge" || action == "lan-disable-bridge";
            const auto *node = _session->currentLanNode();
            if (!node || (node->kind == LanNodeKind::IsolationBridge) != bridge)
                throw std::logic_error("LAN lock command requires its current node");
            const bool enable = action == "lan-enable-locks" || action == "lan-enable-bridge";
            _nextHighSecurity.emplace(_session->prepareLanLocks(_service->presentation(), enable));
            if (bridge) stageMessage(enable ? "desktop.lan-bridge.enabled" : "desktop.lan-bridge.disabled");
            else stageMessage(enable ? "desktop.lan-locks.enabled" : "desktop.lan-locks.disabled");
            _effect = Effect::LanLocks;
        } else if (action == "lan-authenticate" && _service->kind() == PublicServiceKind::LanRouter &&
                   _service->currentLan() && (_session->lanMainServerPage() || _session->lanAuthenticationPage())) {
            _nextHighSecurity.emplace(_session->prepareHighSecurityReview(_service->presentation()));
            _effect = Effect::HighParent;
        }
        else if (action=="administration" && _service->kind()==PublicServiceKind::Bank && !_service->isAdministration()) {
            _nextHighSecurity.emplace(_session->prepareHighSecurityReview(_service->presentation()));
            _effect=Effect::HighParent;
        }
        else if (action=="logs" && _service->isAdministration()) {
            if (!_session->permitsRemote(RemoteOperation::ReadLogs))
                throw std::runtime_error("Administration log permission changed");
            _effect=Effect::Logs;
        }
        else if (action=="records" && _service->isAdministration() && _service->kind()==PublicServiceKind::Bank) {
            if (!_session->permitsRemote(RemoteOperation::ReadRecords))
                throw std::runtime_error("Bank record permission changed");
            _effect=Effect::Records;
        }
        else if (action == "about" && !_service->isAdministration() &&
                 ((_service->kind() == PublicServiceKind::Bank && !_service->isWelcome()) ||
                  (_service->kind() == PublicServiceKind::Company && _service->isWelcome()))) _effect = Effect::CompanyContacts;
        else if (action == "manage" && _service->kind() == PublicServiceKind::Bank &&
                 remoteComputerKind(*_session->state(), _session->state()->route.back()) ==
                     RemoteComputerKind::Bank)
            _effect = Effect::RemoteUserId;
        else if (action == "stock-login" && _service->kind() == PublicServiceKind::StockMarket && !_service->isWelcome())
            _effect = Effect::RemoteUserId;
        else if (action == "stock-information" && _service->kind() == PublicServiceKind::StockMarket &&
                 !_service->isWelcome() && !_service->isAdministration())
            _effect = Effect::StockInformation;
        else if (action == "stock-register" && _service->kind() == PublicServiceKind::StockMarket && !_service->isWelcome()) {
            _registrationService = AccountRegistrationPage::Service::StockMarket;
            _effect = Effect::AccountRegistration;
        } else if (action == "bank-open" && _service->kind() == PublicServiceKind::Bank && !_service->isAdministration() &&
                   _session->canOpenBankAccount()) {
            _registrationService = AccountRegistrationPage::Service::Bank;
            _effect = Effect::AccountRegistration;
        }
        else if (action == "unavailable")
            stageMessage(_service->kind() == PublicServiceKind::Bank ? "desktop.bank.unavailable"
                                                                     : "desktop.destination.unavailable");
        else throw std::logic_error("Unsupported public service navigation");
    } else if (source == "public-topic") {
        if (!_service || _service->isWelcome() || _service->isTopic())
            throw std::logic_error("Topic requires its current menu");
        const auto topics = PublicServicePage::topics(_service->kind());
        const auto topic = std::ranges::find(topics, action);
        if (topic == topics.end()) throw std::logic_error("Unknown public service topic");
        std::optional<RemotePrincipal> authority;
        if (_service->kind() != PublicServiceKind::Andromeda) {
            const auto *principal = _session->remotePrincipal();
            if (!principal || !_session->permitsRemote(PublicServicePage::topicOperation(_service->kind())))
                throw std::logic_error("Topic requires its authorized menu");
            authority = *principal;
        }
        if (_service->kind() == PublicServiceKind::PlotPersonal && *topic == "files") {
            if (!_session->permitsRemote(RemoteOperation::ListFiles))
                throw std::logic_error("Personal files require their current grant");
            _effect = Effect::Files;
        } else {
            _nextTopicAccess = PublicServicePage::TopicAccess{std::move(authority), true, std::string(*topic)};
            _effect = Effect::PublicService;
        }
    } else if (source == "lan-view") {
        if (!_lanNavigation || action != "password" || !_lanNavigation->currentLan() || !_session->lanPasswordNode())
            throw std::logic_error("LAN node password requires its current node");
        _effect = Effect::PasswordScreen;
    } else if (source == "remote-links" && action == "close") {
        if (!_links || _links->source() == Links::Source::Saved)
            throw std::runtime_error("Remote Links close requires its current source");
        if (_links->source() == Links::Source::Directory) {
            _effect = Effect::PublicService;
        } else {
            _nextRemoteAccess = remoteMenuAccess(RemoteComputerPage::Entry::UserId);
            _effect = Effect::RemoteMenu;
        }
    } else if (source == "company-contact") {
        if (!_companyContacts || !_companyContacts->current())
            throw std::runtime_error("Company contact source retired");
        if (action == "back") _effect = Effect::PublicService;
        else if (action == "director" || action == "administrator") {
            _nextCompanyPhone = action == "director" ? CompanyContactRole::ManagingDirector : CompanyContactRole::Administrator;
            _effect = Effect::CompanyPhoneAdd;
        } else throw std::logic_error("Unknown company contact action");
    } else if (source == "password-screen") {
        if (!_passwordScreen || !_passwordScreen->current() || action!="authenticate" || !_passwordAttempt)
            throw std::logic_error("Password publication requires its current field");
        if (auto authentication=_session->preparePasswordAuthentication(*_passwordAttempt,_passwordScreen->presentation())) {
            const auto kind = publicServiceKind(*_session->state(), _session->state()->route.back());
            if (const auto *node = _session->lanPasswordNode()) {
                _nextAuthentication.emplace(std::move(*authentication));
                _effect = node->kind == LanNodeKind::LogServer ? Effect::Logs : Effect::LanNodeStatus;
            } else if (destination() == "bank-public" || _session->lanMainServerPage() || _session->lanAuthenticationPage()) {
                _nextHighSecurity.emplace(_session->prepareHighSecurityReturn(_passwordScreen->presentation(),std::move(*authentication)));
                _effect=Effect::HighParent;
            } else if (kind && *kind != PublicServiceKind::Andromeda && !PublicServicePage::topics(*kind).empty()) {
                _nextTopicAccess = PublicServicePage::TopicAccess{authentication->principal(),
                    _session->permitsRemote(*authentication, PublicServicePage::topicOperation(*kind)), {}};
                _nextAuthentication.emplace(std::move(*authentication));
                _effect = Effect::PublicService;
            } else {
                _nextServiceAccess=serviceAdministrationAccess(&*authentication);
                _nextAuthentication.emplace(std::move(*authentication));
                _effect=Effect::PublicAdministration;
            }
            _sounds.stage(PlaySound{"sounds/login.wav",.25f});
        }
    } else if (source=="voice-analysis") {
        if(!_voiceAnalysis || !_voiceAnalysis->current() || action!="access")
            throw std::logic_error("Voice return requires its current child");
        if(auto authentication=_voiceAnalysis->authenticate()) {
            _nextHighSecurity.emplace(_session->prepareHighSecurityReturn(_voiceAnalysis->presentation(),std::move(*authentication)));
            _effect=Effect::HighParent;
        }
    } else if (source == "remote-computer") {
        if (!_computer || !_session->state()->connected ||
            (destination() != "internal-services" && destination() != "company-internal" &&
             destination() != "file-server" && destination() != "mainframe" && !_session->lanMainServerPage() &&
             destination() != "test-machine" && destination() != "academic" &&
             destination() != "social-security" && destination() != "criminal" &&
             destination() != "bank-public" && destination() != "stock-market"))
            throw std::runtime_error("Remote page requires its current connection");
        if (action == "userid" && _computer->isWelcome()) {
            if (destination()=="criminal") {
                _nextHighSecurity.emplace(_session->prepareHighSecurityReview(_computer->presentation()));
                _effect=Effect::HighParent;
            } else _effect = Effect::RemoteUserId;
        }
        else if (action == "login" && _computer->isUserId() && _remoteCredentials) {
            auto authentication = _session->prepareAuthentication(_remoteCredentials->name,_remoteCredentials->password,
                destination() == "criminal" || destination() == "mainframe" ? _computer->presentation() : nullptr);
            if (!authentication) _effect = Effect::RemoteDenied;
            else if (destination() == "file-server") {
                if (!_session->permitsRemote(*authentication, RemoteOperation::ListFiles))
                    throw std::runtime_error("File server admission was denied");
                _nextAuthentication.emplace(std::move(*authentication));
                _sounds.stage(PlaySound{"sounds/login.wav", .25f});
                _effect = Effect::Files;
            }
            else if (destination() == "bank-public") {
                _nextRemoteAccess = RemoteMenuAccess{
                    authentication->principal(),
                    {_session->permitsRemote(*authentication, RemoteOperation::ReadBankAccount),
                     _session->permitsRemote(*authentication, RemoteOperation::ManageBankAccount),
                     _session->permitsRemote(*authentication, RemoteOperation::ReadBankStatement)}};
                _nextAuthentication.emplace(std::move(*authentication));
                _sounds.stage(PlaySound{"sounds/login.wav", .25f});
                _effect = Effect::CustomerBank;
            } else if (destination() == "criminal" || destination() == "mainframe") {
                _nextHighSecurity.emplace(_session->prepareHighSecurityReturn(_computer->presentation(),std::move(*authentication)));
                _sounds.stage(PlaySound{"sounds/login.wav",.25f});
                _effect=Effect::HighParent;
            } else {
                RemoteMenuAccess access{authentication->principal(),{}};
                for (const auto operation : remoteComputerOperations(
                         *connectedRemoteComputerKind(*_session, *_session->state()), _session->state()->hasCampaignVersionReport()))
                    access.permitted.push_back(_session->permitsRemote(*authentication,operation));
                _nextRemoteAccess=std::move(access);
                _nextAuthentication.emplace(std::move(*authentication));
                _sounds.stage(PlaySound{"sounds/login.wav",.25f});
                _effect=Effect::Remote;
            }
        } else if (action == "main-menu" &&
                   (_computer->isAdministration() || _computer->isCampaignVersions() || _computer->isSecurity() || _computer->isRankings())) {
            const bool returnToAdmin = _computer->isSecurity() &&
                (destination() == "company-internal" || destination() == "internal-services");
            _nextRemoteAccess = remoteMenuAccess(returnToAdmin ? RemoteComputerPage::Entry::Administration :
                                                                 RemoteComputerPage::Entry::UserId);
            _effect = returnToAdmin ? Effect::Administration : Effect::RemoteMenu;
        } else if (action == "page" && !_computer->isUserId() && !_computer->isSecurity() && _remoteOperation) {
            const auto prefix = (destination()=="mainframe" || _session->lanMainServerPage()) ? "remote.mainframe." : destination()=="criminal" ? "remote.criminal." : destination() == "academic" ? "remote.academic." :
                                destination() == "social-security" ? "remote.social-security." :
                                destination() == "company-internal" ? "remote.company." :
                                destination() == "stock-market" ? "remote.stock-market." :
                                destination() == "test-machine" ? "remote.test." : "remote.internal.";
            const bool marketLogs = *_remoteOperation == RemoteOperation::ReadLogs && destination() == "stock-market";
            _nextRetainedLanChoice = _computer->retainedChoice(*_remoteOperation);
            const bool permitted = (_nextRetainedLanChoice || _session->permitsRemote(*_remoteOperation)) &&
                (!marketLogs || (_computer->isAdministration() && _session->permitsRemote(RemoteOperation::AdministerHost)));
            if (permitted && *_remoteOperation == RemoteOperation::BrowseStocks && destination() == "stock-market")
                _effect = Effect::StockQuotes;
            else if (permitted && *_remoteOperation==RemoteOperation::PurchaseSoftware && destination()=="internal-services")
                _effect=Effect::Market;
            else if (permitted && *_remoteOperation == RemoteOperation::PurchaseHardware && destination() == "internal-services")
                _effect = Effect::HardwareMarket;
            else if (permitted && *_remoteOperation == RemoteOperation::ListMissions && destination() == "internal-services")
                _effect = Effect::Board;
            else if (permitted && *_remoteOperation == RemoteOperation::ReadNews && destination() == "internal-services")
                _effect = Effect::News;
            else if (permitted && *_remoteOperation == RemoteOperation::ReadHelp && destination() == "internal-services")
                _effect = Effect::Help;
            else if (permitted && *_remoteOperation == RemoteOperation::ReadRankings &&
                     _computer->isMainMenu() && destination() == "internal-services") {
                _nextRemoteAccess = remoteMenuAccess(RemoteComputerPage::Entry::Rankings);
                _effect = Effect::Rankings;
            } else if (permitted && *_remoteOperation == RemoteOperation::ReadCampaignVersions &&
                     _computer->isMainMenu() && destination() == "internal-services" &&
                     _session->state()->hasCampaignVersionReport()) {
                _nextRemoteAccess = remoteMenuAccess(RemoteComputerPage::Entry::CampaignVersions);
                _effect = Effect::CampaignVersions;
            } else if (permitted && *_remoteOperation == RemoteOperation::ExchangeGateway &&
                     destination() == "internal-services")
                _effect = Effect::Gateways;
            else if (permitted && *_remoteOperation == RemoteOperation::ListFiles &&
                     (destination() == "test-machine" || destination() == "company-internal" || destination() == "mainframe" ||
                      _session->lanMainServerPage() ||
                      (destination() == "internal-services" && _computer->isAdministration())))
                _effect = Effect::Files;
            else if (permitted && *_remoteOperation == RemoteOperation::AdministerHost &&
                     (destination() == "company-internal" || destination() == "stock-market") && !_computer->isAdministration()) {
                _nextRemoteAccess = remoteMenuAccess(RemoteComputerPage::Entry::Administration);
                _effect = Effect::Administration;
            } else if (permitted && *_remoteOperation == RemoteOperation::AdministerHost &&
                       (destination() == "criminal" ||
                        ((destination() == "company-internal" || destination() == "internal-services") &&
                         _computer->isAdministration()))) {
                _nextRemoteAccess = remoteMenuAccess(RemoteComputerPage::Entry::Security);
                _effect = Effect::RemoteSecurity;
            } else if (permitted && *_remoteOperation == RemoteOperation::AdministerHost &&
                       destination() == "internal-services" && !_computer->isAdministration()) {
                _effect = Effect::AdministrationCypher;
            } else if (permitted && *_remoteOperation == RemoteOperation::ReadLogs &&
                     _session->remoteComputerLogs(nullptr, _nextRetainedLanChoice ? &*_nextRetainedLanChoice : nullptr))
                _effect = Effect::Logs;
            else if (permitted && *_remoteOperation == RemoteOperation::OpenConsole &&
                     (destination()=="test-machine" || destination()=="company-internal" || destination()=="mainframe" || _session->lanMainServerPage()))
                _effect = Effect::Console;
            else if (permitted && *_remoteOperation == RemoteOperation::ListLinks && destination() == "company-internal")
                _effect = Effect::RemoteLinks;
            else if (permitted && *_remoteOperation == RemoteOperation::ReadRecords &&
                     (destination() == "company-internal" || destination() == "academic" ||
                      destination() == "social-security" || destination() == "criminal"))
                _effect = Effect::Records;
            else stageMessage(std::string(prefix) + (permitted?"unavailable":"denied"));
        } else throw std::runtime_error("Invalid remote page request");
    } else if (source=="high-security") {
        if (!_highSecurity || (destination()!="criminal" && destination()!="internal-services" && destination()!="bank-public" && destination()!="mainframe" && !_session->lanMainServerPage() &&
            !_session->lanAuthenticationPage()))
            throw std::logic_error("Cypher navigation requires its current page");
        if (action=="password" && _highSecurity->kind()==HighSecurityPage::Kind::Parent)
            _effect = destination() == "bank-public" || _session->lanMainServerPage() || _session->lanAuthenticationPage()
                ? Effect::PasswordScreen : Effect::RemoteUserId;
        else if(action=="voice" && _highSecurity->kind()==HighSecurityPage::Kind::Parent) _effect=Effect::VoiceAnalysis;
        else if (action=="cypher" && _highSecurity->kind()==HighSecurityPage::Kind::Parent) _effect=Effect::Cypher;
        else if (action=="proceed" && _highSecurity->kind()==HighSecurityPage::Kind::AdministrationCypher) {
            auto authentication = _highSecurity->authenticateCypher();
            if (authentication) {
                RemoteMenuAccess access{authentication->principal(), {}, _session->remoteAccessEpoch() + 1};
                for (const auto operation : remoteAdministrationOperations(RemoteComputerKind::Uplink))
                    access.permitted.push_back(_session->permitsRemote(*authentication, operation));
                _nextRemoteAccess = std::move(access);
                _nextAuthentication.emplace(std::move(*authentication));
                _effect = Effect::Administration;
            }
        } else if (action=="proceed" && _highSecurity->kind()==HighSecurityPage::Kind::Cypher) {
            auto authentication=_highSecurity->authenticateCypher();
            if (authentication) {
                _nextHighSecurity.emplace(_session->prepareHighSecurityReturn(_highSecurity->presentation(),std::move(*authentication)));
                _effect=Effect::HighParent;
            }
        } else if (action=="proceed" && _highSecurity->kind()==HighSecurityPage::Kind::Parent) {
            _nextHighSecurity.emplace(_session->prepareHighSecurityFinish(_highSecurity->presentation()));
            const auto *authentication=_nextHighSecurity->authentication();
            if (!authentication) _effect=Effect::HighDenied;
            else if (_session->lanAuthenticationPage()) _effect = Effect::LanAuthenticationStatus;
            else if(destination()=="bank-public") {
                _nextServiceAccess=serviceAdministrationAccess(authentication);
                _effect=Effect::PublicAdministration;
            }
            else {
                RemoteMenuAccess access{authentication->principal(),{}};
                for (const auto operation : remoteComputerOperations(
                         *connectedRemoteComputerKind(*_session, *_session->state()), _session->state()->hasCampaignVersionReport()))
                    access.permitted.push_back(_session->permitsRemote(*authentication,operation));
                _nextRemoteAccess=std::move(access);_effect=Effect::Remote;
            }
        } else if (action == "target" && _highSecurity->kind() != HighSecurityPage::Kind::Parent) {
            const auto selected = _session->tasks()->selected();
            if (selected) {
                if (_session->decypher(selected)) _session->targetDecypher(selected);
                else _session->tasks()->completeTarget(selected);
            }
        } else throw std::logic_error("Unsupported high-security navigation");
    } else if (source == "account-registration") {
        if (!_registration || !_registration->current())
            throw std::logic_error("Registration requires its current page");
        _registrationService = _registration->service();
        const bool bank = _registrationService == AccountRegistrationPage::Service::Bank;
        if (destination() != (bank ? "bank-public" : "stock-market"))
            throw std::logic_error("Registration requires its connected service");
        if (action == "continue" && _registration->confirmation()) {
            if (bank) _effect = Effect::CustomerBank;
            else {
                _nextRemoteAccess = remoteMenuAccess(RemoteComputerPage::Entry::UserId);
                _effect = Effect::RemoteMenu;
            }
        } else if (action == "cancel" && !_registration->confirmation()) {
            _effect = Effect::PublicService;
        } else if (action == "submit" && !_registration->confirmation()) {
            const auto fields = _registration->fields();
            auto change = bank
                ? _session->prepareBankAccountOpening(fields[0], fields[1], fields[2], *_shared->content)
                : _session->prepareStockRegistration(fields[0], fields[1], fields[2], *_shared->content);
            if (change) {
                _nextRegistration.emplace(std::move(*change));
                _effect = Effect::AccountRegistration;
            } else stageMessage(bank ? "bank.registration.rejected" : "stock-market.registration.rejected");
        } else throw std::logic_error("Unsupported account registration navigation");
    } else if (source == "stock-quotes" && action == "menu") {
        if (!_stockQuotes || !_session->state()->connected || destination() != "stock-market")
            throw std::runtime_error("Stock quotes return requires its current connection");
        _nextRemoteAccess = remoteMenuAccess(RemoteComputerPage::Entry::UserId);
        _effect = Effect::RemoteMenu;
    } else if (source == "host-records" && action == "menu") {
        if (!_hostRecords || !_session->state()->connected)
            throw std::runtime_error("Host records return requires its current connection");
        if (destination() == "bank-public") {
            _nextServiceAccess = serviceAdministrationAccess();
            _effect = Effect::PublicAdministration;
        } else if (destination() == "company-internal") {
            _nextRemoteAccess = remoteMenuAccess(RemoteComputerPage::Entry::UserId);
            _effect = Effect::RemoteMenu;
        } else throw std::runtime_error("Host records return requires a company or bank menu");
    } else if (source == "file-server" && action == "menu" && destination() == "internal-services") {
        if (!_files || !_session->remotePrincipal())
            throw std::logic_error("Internal Services files require their current administrator grant");
        _nextRemoteAccess = remoteMenuAccess(RemoteComputerPage::Entry::Administration);
        _effect = Effect::Administration;
    } else if (source == "file-server" && action == "menu" && destination() == "plot-personal") {
        const auto *principal = _session->remotePrincipal();
        if (!_files || !principal) throw std::logic_error("Personal files return requires its current connection");
        _nextTopicAccess = PublicServicePage::TopicAccess{*principal,
            _session->permitsRemote(RemoteOperation::BrowsePersonalComputer), {}};
        _effect = Effect::PublicService;
    } else if ((source == "hardware-market" || source == "software-market" || source == "file-server" || source == "logs" || source == "console" || source == "mission-board" ||
                source == "help" || source == "news" || source == "gateway-catalogue" || source == "academic" || source == "social-security" || source == "criminal") &&
               action == "menu") {
        if (!_session->state()->connected ||
            (source == "console" ? !_console : source == "logs" ? !_logs
             : source == "criminal" ? (!_criminalRecords || destination() != source)
             : source == "academic" || source == "social-security" ? (!_records || destination() != source)
             : source == "gateway-catalogue" ? (!_gateways || destination() != "internal-services")
             : source == "help"            ? (!_help || destination() != "internal-services")
             : source == "news"            ? (!_news || destination() != "internal-services")
             : source == "mission-board"   ? (!_board || destination() != "internal-services")
             : source == "software-market" ? (!_market || destination() != "internal-services")
             : source == "hardware-market" ? (!_hardwareMarket || destination() != "internal-services")
                                           : (!_files || (destination() != "test-machine" && destination() != "company-internal" && destination() != "mainframe" && !_session->lanMainServerPage()))))
            throw std::runtime_error("Remote menu return requires its current connection");
        if (source=="logs" && (destination()=="internic" || destination()=="bank-public")) {
            _nextServiceAccess=serviceAdministrationAccess();
            _effect=Effect::PublicAdministration;
            return;
        }
        if (source == "logs" && destination() == "stock-market") {
            const bool admin = _session->permitsRemote(RemoteOperation::AdministerHost);
            _nextRemoteAccess = remoteMenuAccess(admin ? RemoteComputerPage::Entry::Administration : RemoteComputerPage::Entry::UserId);
            _effect = admin ? Effect::Administration : Effect::RemoteMenu;
            return;
        }
        if ((source == "logs" || source == "console") && (destination() == "company-internal" || destination() == "internal-services")) {
            _nextRemoteAccess = remoteMenuAccess(RemoteComputerPage::Entry::Administration);
            _effect = Effect::Administration;
            return;
        }
        if (const auto *principal=_session->remotePrincipal()) {
            RemoteMenuAccess access{*principal,{}};
            for (const auto operation:remoteComputerOperations(
                     *connectedRemoteComputerKind(*_session, *_session->state()), _session->state()->hasCampaignVersionReport()))
                access.permitted.push_back(_session->permitsRemote(operation));
            _nextRemoteAccess=std::move(access);
        } else if (const auto *node = _session->lanMainServerPage();
                   node && _session->retainsLanPage(node->id) &&
                   (source == "file-server" || source == "logs" || source == "console")) {
            const auto operations = remoteComputerOperations(RemoteComputerKind::LanMainServer, false);
            _nextRemoteAccess = RemoteMenuAccess{std::nullopt, std::vector<bool>(operations.size(), false)};
        }
        _effect = Effect::RemoteMenu;
    } else if (source == "public-server") {
        if (!_session->state()->connected || destination() != "public-server")
            throw std::runtime_error("Public navigation requires the connected public server");
        if (action == "refuse-registration" && _public && _public->registration)
            stageMessage("desktop.public.registration.registered");
        else if (action == "about" || action == "menu" || action == "membership" || action == "registration") {
            _nextPublic = action;
            _effect = Effect::Public;
        } else
            throw std::runtime_error("Unknown public-server page");
    } else if (source == "map" && action == "disconnect") {
        prepareDisconnect();
    } else if (source == "map" && (action == "expand" || action == "close")) {
        _nextExpanded = action == "expand";
        _effect = Effect::Map;
        _sounds.stage(PlaySound{"sounds/close.wav", 0.25f});
    } else if (action != "none" && action != "close") {
        stageMessage("desktop.unavailable");
    }
}
void Desktop::prepareGateway(std::string_view kind, std::span<const std::string> lostLogins) {
    auto page = std::make_unique<Gateway>();
    page->kind = kind;
    const bool failure = kind == "offline" || kind == "private";
    const bool upgrade = kind == "upgrade";
    page->messageScreen = failure || upgrade;
    const bool disconnected = page->kind == "disconnected" && _nextDisconnect;
    if (page->kind != "started" && page->kind != "setup" && page->kind != "login" && !disconnected && !page->messageScreen)
        throw std::runtime_error("Unknown gateway page kind");
    const bool setup = page->kind == "setup", started = page->kind == "started";
    const std::string_view disconnectedBody = disconnected && _nextDisconnect->reason == Disconnection::Reason::Remote
                                                  ? "disconnected.remote.body"
                                                  : "disconnected.body";
    const std::array bounds{SDL_Rect{80, 60, 350, 25}, SDL_Rect{80, 80, 350, 20},
                            page->messageScreen ? SDL_Rect{50, 120, 400, 245}
                            : disconnected ? SDL_Rect{50, 120, 400, 30}
                            : setup      ? SDL_Rect{50, 120, 400, 280}
                                         : SDL_Rect{started ? 100 : 170, 210, started ? 340 : 270, 15},
                            page->messageScreen ? SDL_Rect{300, 370, 40, 20}
                            : disconnected ? SDL_Rect{270, 380, 100, 20} : SDL_Rect{300, 350, 50, 20},
                            SDL_Rect{200, 350, 50, 20}};
    const std::array styles{RemoteTextStyle::Title, RemoteTextStyle::Subtitle,
                            setup || disconnected || page->messageScreen ? RemoteTextStyle::Body : RemoteTextStyle::Text,
                            RemoteTextStyle::Button, RemoteTextStyle::Button};
    page->second = setup;
    const auto failurePrefix = "connection." + page->kind + ".";
    const std::array<std::string, 5> keys{failure ? failurePrefix + "title" : started || disconnected ? "blank" : "title",
                                               failure ? failurePrefix + "subtitle" :
                                               disconnected || started ? "blank"
                                               : setup                 ? "setup.subtitle"
                                               : upgrade               ? "upgrade.subtitle"
                                                                       : "login.subtitle",
                                               failure ? failurePrefix + "body" : disconnected ? std::string(disconnectedBody)
                                               : started    ? "started"
                                               : setup      ? "setup.body"
                                               : upgrade    ? "upgrade.body"
                                                            : "login.body",
                                               setup ? "yes" : "ok", "no"};
    const auto lookup = [&](std::string_view suffix) {
        return _shared->content->catalogs().lookup(_shared->locale, "org.hackerelite.base:desktop.gateway." +
                                                                        std::string(suffix));
    };
    for (unsigned i = 0; i < (setup ? 5U : 4U); ++i)
        page->text[i] = prepareRemoteText(_shared->data, _shared->assets->fonts, lookup(keys[i]), styles[i],
                                          bounds[i], !_shared->localized && _shared->locale == "en");
    for (unsigned i = 0; i < (setup ? 2U : 1U); ++i) {
        const auto key = i              ? "skip.tooltip"
                         : failure      ? "ok"
                         : disconnected ? "disconnected.tooltip"
                         : setup        ? "tutorial.tooltip"
                                        : "continue.tooltip";
        page->tips[i] = lookup(key).message.text;
        _buttons.validateTooltip(page->tips[i]);
    }
    if (disconnected || page->messageScreen) {
        page->message = lookup(keys[2]);
        if (page->message->message.text.empty())
            throw std::runtime_error("Disconnect message must not be empty");
        page->reveal = std::make_unique<CaptionReveal>(_shared->data);
        page->reveal->start(page->message->message.text, _now, 2000);
        page->text[2].text.clear();
        page->text[2].lines.clear();
        page->text[2].shaped.reset();
    }
    if (disconnected && !lostLogins.empty()) {
        std::string systems;
        for (const auto &address : lostLogins) {
            const auto &state = _nextDisconnect->candidate;
            const auto *computer = state.findComputer(address);
            const auto *host = state.findHost(address);
            if (!host) continue;
            const auto name = computer ? computer->name : formatSessionText(*_shared->content, _shared->locale, host->name);
            systems += _shared->content->catalogs().format(_shared->locale,
                "org.hackerelite.base:desktop.gateway.disconnected.lost-system", {{"system", name}}).message.text;
        }
        auto message = _shared->content->catalogs().format(_shared->locale,
            "org.hackerelite.base:desktop.gateway.disconnected.lost-logins", {{"systems", systems}});
        auto text = prepareRemoteText(_shared->data, _shared->assets->fonts, message, RemoteTextStyle::Body,
                                      {50, 180, 400, 200}, !_shared->localized && _shared->locale == "en");
        auto reveal = std::make_unique<CaptionReveal>(_shared->data);
        reveal->start(message.message.text, _now, 2000);
        text.text.clear(); text.lines.clear(); text.shaped.reset();
        page->lost.emplace(Gateway::LostLogins{std::move(message), std::move(text), std::move(reveal), {}});
    }
    drawGateway(*page);
    _nextGateway = std::move(page);
}
void Desktop::removeGateway() {
    if (_gateway)
        for (const auto &b : _gateway->controls)
            _buttons.remove(b);
    _gateway.reset();
}
void Desktop::installMap(bool expanded) {
    if (_layout) {
        if (expanded)
            throw std::runtime_error("Cannot expand a hidden map");
        return;
    }
    if (expanded == _expandedActive)
        return;
    auto removed = _expandedActive ? _expanded->registrations() : _map->registrations();
    if (expanded) {
        const auto local = localRegistrations();
        removed.insert(removed.end(), local.begin(), local.end());
    }
    const auto animation = _expandedActive ? _expanded->animation() : _map->animation();
    ButtonManager::Replacement replacement(_buttons, removed);
    if (expanded) {
        if (!_expanded) {
            auto next = std::make_unique<ExpandedMap>(*_renderer, _shared->data, *_shared->content, _shared->locale,
                                                      _shared->assets->fonts, _shared->assets->theme, _buttons,
                                                      _messages, *_session, *_session->state(), *_shared->resources,
                                                      1024, _now, _shared->localized);
            next->setAnimation(animation);
            next->draw();
            _expanded = std::move(next);
        } else {
            replacement.attach(_expanded->registrations());
            _expanded->prepareResume(*_session->state());
            _expanded->setAnimation(animation);
            _expanded->draw();
        }
        replacement.commit();
        retireLocal();
        _expanded->clearStatus();
        _expanded->start();
        _toolbar->setSelection(HudAction::None);
        _notifications->setSelection({});
    } else {
        replacement.attach(_map->registrations());
        _map->setAnimation(animation);
        _mapView->draw(*_map);
        replacement.commit();
    }
    _expandedActive = expanded;
    if (_dialler)
        _dialler->raise();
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
BankMenuAccess Desktop::customerMenuAccess(const std::shared_ptr<BankCustomerAccess> &scope) {
    const bool read = _session->permitsRemote(RemoteOperation::ReadBankAccount);
    const bool manage = _session->permitsRemote(RemoteOperation::ManageBankAccount);
    const bool statement = _session->permitsRemote(RemoteOperation::ReadBankStatement);
    return {{read && manage, statement && manage, manage, manage, manage},
            [session = _session, scope] { return scope->current(*session); }};
}
void Desktop::installCustomerBank(std::uint32_t now) {
    if (!live() || destination() != "bank-public")
        throw std::logic_error("Customer menu requires its connected bank");
    const bool opened = _registration && _registration->confirmation() && _registration->current() &&
        _registration->service() == AccountRegistrationPage::Service::Bank;
    if (opened) {
        const auto *principal = _session->remotePrincipal();
        if (!principal) throw std::logic_error("Customer menu requires its opened account");
        _nextRemoteAccess = RemoteMenuAccess{*principal, {
            _session->permitsRemote(RemoteOperation::ReadBankAccount),
            _session->permitsRemote(RemoteOperation::ManageBankAccount),
            _session->permitsRemote(RemoteOperation::ReadBankStatement)}};
    } else if (!_computer || !_computer->isUserId() || !_nextAuthentication || !_nextRemoteAccess ||
               !_nextRemoteAccess->principal || _nextRemoteAccess->permitted.size() != 3) {
        throw std::logic_error("Customer menu requires its accepted bank login");
    }

    auto scope = std::make_shared<BankCustomerAccess>(BankCustomerAccess{
        _session->state()->route.back(), *_nextRemoteAccess->principal, _session->revision()});
    const auto &permitted = _nextRemoteAccess->permitted;
    BankMenuAccess access{
        {permitted[0] && permitted[1], permitted[2] && permitted[1], permitted[1], permitted[1], permitted[1]},
        [session = _session, scope] { return scope->current(*session); }};
    auto removed = remoteRegistrations();
    const auto animation = _expandedActive ? _expanded->animation() : _map->animation();
    if (_expandedActive) {
        const auto map = _expanded->registrations();
        removed.insert(removed.end(), map.begin(), map.end());
    }
    ButtonManager::Replacement replacement(_buttons, removed);
    if (_expandedActive) {
        replacement.attach(_map->registrations());
        _mapView->draw(*_map);
    }
    auto menu = std::make_unique<BankMenu>(
        _shared->data, *_shared->content, _shared->locale, _shared->assets->fonts, _buttons, _messages,
        *_shared->resources, _session->state()->findHost(scope->bank)->owner, now, _shared->localized,
        _menuImages, ScriptCancellation{}, std::move(access));
    auto view =
        std::make_unique<BankMenuView>(*_renderer, _shared->assets->fonts, _shared->assets->theme, *menu);
    view->draw(*menu);
    if (!opened) _session->commitAuthentication(*_nextAuthentication);
    scope->epoch = _session->remoteAccessEpoch();
    if (_expandedActive) {
        _map->setAnimation(animation);
        _expanded->clearStatus();
    }
    _expandedActive = false;
    clearRemote();
    _bankCustomer = std::move(scope);
    _bank = std::move(menu);
    _bankView = std::move(view);
    _menuImages = _bank->images();
    _bank->start();
    _attachTaskViews = true;
    replacement.commit();
}
bool Desktop::bankAvailable() const {
    if (live() && _bankCustomer && (_bank || _account || _transfer || (_logs && _logs->isStatement())))
        return _bankCustomer->current(*_session);
    if (!live() || !_bankAccess || !matchesAccount(*_bankAccess) || (!_bank && !_account))
        return false;
    const auto &model = *_session->state();
    return model.connected && !model.route.empty() && model.route.back() == _bankAccess->bank;
}
void Desktop::installBankPage(std::uint32_t now) {
    if (!bankAvailable())
        throw std::runtime_error("Bank grant changed before page publication");
    auto access = _bankAccess;
    auto customer = _bankCustomer;
    const auto address = customer ? customer->bank : access->bank;
    auto removed = remoteRegistrations();
    const auto animation = _expandedActive ? _expanded->animation() : _map->animation();
    if (_expandedActive) {
        const auto map = _expanded->registrations();
        removed.insert(removed.end(), map.begin(), map.end());
    }
    ButtonManager::Replacement replacement(_buttons, removed);
    if (_expandedActive) {
        replacement.attach(_map->registrations());
        _mapView->draw(*_map);
    }
    std::unique_ptr<BankMenu> menu;
    std::unique_ptr<BankMenuView> menuView;
    std::unique_ptr<BankAccountPage> account;
    std::unique_ptr<BankAccountView> accountView;
    std::unique_ptr<LogScreenPage> statement;
    std::unique_ptr<BankTransferPage> transfer;
    const auto &shared = *_shared;
    if (_nextBank == "transfer" || _nextBank == "repayment" || _nextBank == "borrowing") {
        if (!customer) throw std::logic_error("Transfers require a canonical customer login");
        std::optional<LoanOperation> loan;
        if (_nextBank != "transfer")
            loan = _nextBank == "borrowing" ? LoanOperation::Borrow : LoanOperation::Repay;
        transfer = std::make_unique<BankTransferPage>(*_renderer, shared, _buttons, _messages, *_session, now, loan);
        transfer->draw();
    } else if (_nextBank == "statement") {
        if (!customer) throw std::logic_error("Statements require a canonical customer login");
        statement = std::make_unique<LogScreenPage>(*_renderer, shared, _buttons, _messages, *_session, now,
                                                    LogScreenSource::BankStatement);
        statement->draw();
    } else if (_nextBank == "account") {
        std::optional<FinancialAccountReference> remote;
        if (customer) {
            const auto snapshot = _session->remoteBankAccount();
            if (!snapshot)
                throw std::runtime_error("Customer account view is unavailable");
            remote = snapshot->reference;
        }
        account = std::make_unique<BankAccountPage>(shared.data, *shared.content, shared.locale,
                                                    shared.assets->fonts, _buttons, _messages, *_session, now,
                                                    shared.localized, ScriptCancellation{}, remote);
        accountView = std::make_unique<BankAccountView>(*_renderer, shared.assets->fonts, shared.assets->theme);
        accountView->draw(*account);
    } else {
        menu = std::make_unique<BankMenu>(
            shared.data, *shared.content, shared.locale, shared.assets->fonts, _buttons, _messages,
            *shared.resources, _session->state()->findHost(address)->owner, now, shared.localized,
            _menuImages, ScriptCancellation{}, customer ? customerMenuAccess(customer) : BankMenuAccess{});
        menuView = std::make_unique<BankMenuView>(*_renderer, shared.assets->fonts, shared.assets->theme, *menu);
        menuView->draw(*menu);
    }
    clearRemote();
    _bankAccess = std::move(access);
    _bankCustomer = std::move(customer);
    _account = std::move(account);
    _accountView = std::move(accountView);
    _bank = std::move(menu);
    _bankView = std::move(menuView);
    _logs = std::move(statement);
    _transfer = std::move(transfer);
    if (_transfer) _transfer->start();
    if (_logs) _logs->start();
    if (_bank)
        _menuImages = _bank->images();
    if (_bank && _bankCustomer)
        _bank->start();
    if (_expandedActive) {
        _map->setAnimation(animation);
        _expanded->clearStatus();
    }
    _expandedActive = false;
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
void Desktop::prepareAccountDial() {
    const auto &model = *_session->state();
    const AccountIdentity identity{model.profile.registration.name, model.account.bank, model.account.number};
    auto candidate = model;
    candidate.connected = false;
    candidate.route.resize(1);
    candidate.validate(*_shared->content);
    _nextConnection = std::make_unique<Connection>(Connection{
        candidate, model.route, _header->prepareLocation(sessionHudLocation(candidate)),
        _map->connectionCaption(false), model.connected, _session->prepareConnection(candidate.route, candidate.connected, *_shared->content)});
    _nextDialRoute = model.route;
    _nextDialTarget = identity.bank;
    _nextDialAccount = identity;
    _nextDialMode = DialMode::Account;
}
void Desktop::prepareAccountConnection() {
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
    if (change.outcome() != ConnectionOutcome::Allowed) {
        prepareGateway(change.outcome() == ConnectionOutcome::Offline ? "offline" : "private");
        _nextPublic = "connection-failed";
    }
    _nextConnection = std::make_unique<Connection>(
        Connection{candidate, model.route, _header->prepareLocation(sessionHudLocation(candidate)),
                   _map->connectionCaption(candidate.connected), model.connected, std::move(change)});
}
void Desktop::installBank(std::uint32_t now) {
    if (!live() || !_nextConnection || !_dialAccount || !matchesAccount(*_dialAccount) ||
        _session->state()->route != _nextConnection->before ||
        _session->state()->connected != _nextConnection->connectedBefore)
        throw std::runtime_error("Bank connection changed before publication");
    auto access = *_dialAccount;
    auto &connection = *_nextConnection;
    const auto *host = connection.candidate.findHost(access.bank);
    if (!host)
        throw std::runtime_error("Connected bank is missing");
    auto removed = remoteRegistrations();
    const auto animation = _expandedActive ? _expanded->animation() : _map->animation();
    if (_expandedActive) {
        const auto map = _expanded->registrations();
        removed.insert(removed.end(), map.begin(), map.end());
    }
    ButtonManager::Replacement replacement(_buttons, removed);
    if (_expandedActive) {
        replacement.attach(_map->registrations());
        _mapView->draw(*_map);
    }
    std::shared_ptr<BankCustomerAccess> customer;
    BankMenuAccess permissions;
    if (const auto *identity = connection.change.bankIdentity()) {
        customer = std::make_shared<BankCustomerAccess>(
            BankCustomerAccess{access.bank, identity->principal, _session->revision()});
        permissions = {{identity->readAccount && identity->manageAccount,
                        identity->readStatement && identity->manageAccount, identity->manageAccount,
                        identity->manageAccount, identity->manageAccount},
                       [session = _session, customer] { return customer->current(*session); }};
    }
    auto menu = std::make_unique<BankMenu>(_shared->data, *_shared->content, _shared->locale,
                                           _shared->assets->fonts, _buttons, _messages, *_shared->resources,
                                           host->owner, now, _shared->localized, _menuImages,
                                           ScriptCancellation{}, std::move(permissions));
    auto view =
        std::make_unique<BankMenuView>(*_renderer, _shared->assets->fonts, _shared->assets->theme, *menu);
    view->draw(*menu);
    _session->commitConnection(connection.change);
    if (customer)
        customer->epoch = _session->remoteAccessEpoch();
    _header->publishLocation(std::move(connection.location));
    _map->publishConnectionCaption(std::move(connection.mapCaption));
    if (_expandedActive) {
        _map->setAnimation(animation);
        _expanded->clearStatus();
    }
    _expandedActive = false;
    clearRemote();
    if (customer)
        _bankCustomer = std::move(customer);
    else
        _bankAccess = std::move(access);
    _bank = std::move(menu);
    _bankView = std::move(view);
    if (_bankCustomer)
        _bank->start();
    _menuImages = _bank->images();
    replacement.commit();
    if (_dialler)
        _dialler->raise();
}
std::string Desktop::destination() const {
    if (_session->lanMainServerPage()) return "lan-main-server";
    const auto *model = _session->state();
    return model && !model->route.empty() ? destination(model->route.back()) : "unavailable";
}
std::string Desktop::destination(std::string_view address) const {
    const auto *model = _session->state();
    if (!model || !model->findHost(address))
        return "unavailable";
    if (address == "127.0.0.1")
        return "gateway";
    if (const auto *computer = model->findComputer(address); computer && computer->security.type == 32)
        return "voice-phone";
    if (const auto kind = remoteComputerKind(*model, address)) {
        if (*kind == RemoteComputerKind::Bank)
            return "bank-public";
        if (*kind == RemoteComputerKind::Uplink) return "internal-services";
        if (*kind == RemoteComputerKind::TestMachine) return "test-machine";
        if (*kind == RemoteComputerKind::FileServer) return "file-server";
        if (*kind == RemoteComputerKind::PlotPersonal) return "plot-personal";
        if (*kind == RemoteComputerKind::Academic) return "academic";
        if (*kind == RemoteComputerKind::SocialSecurity) return "social-security";
        if (*kind == RemoteComputerKind::Criminal) return "criminal";
        if (*kind == RemoteComputerKind::Mainframe) return "mainframe";
        if (*kind == RemoteComputerKind::StockMarket) return "stock-market";
        return "company-internal";
    }
    if (const auto kind=publicServiceKind(*model,address))
        return *kind==PublicServiceKind::InterNic?"internic":*kind==PublicServiceKind::Company?"company-public":
               *kind==PublicServiceKind::LanRouter?"lan-router":*kind==PublicServiceKind::AccessTerminal?"access-terminal":
               *kind==PublicServiceKind::FixedNotice?"fixed-notice":
               *kind==PublicServiceKind::Introversion?"introversion":
               *kind==PublicServiceKind::Protovision?"protovision":
               *kind==PublicServiceKind::Andromeda?"andromeda":"bank-public";
    const bool publicServer = model->initializedWorld
        ? model->initializedWorld->role(address) == InitializedComputerRole::UplinkPublic
        : address == "234.773.0.666";
    return publicServer ? "public-server" : "unavailable";
}
std::string Desktop::linkAddress() const {
    if (!_dispatching || _candidate || !live())
        throw std::runtime_error("Link address requires a live released-row/completion call");
    if (_linkRequest) {
        if (_expandedActive || !_links || !_links->accepts(*_linkRequest))
            throw std::runtime_error("Released link changed before publication");
        return _linkRequest->address;
    }
    if (_finishingDial && _dialMode == DialMode::Link && !_dialTarget.empty())
        return _dialTarget;
    throw std::runtime_error("Link address requires a released row or quick-link completion");
}
void Desktop::requestLink(LinkRequest request, std::uint32_t now) {
    _linkRequest = std::move(request);
    struct Release {
        Desktop &owner;
        explicit Release(Desktop &value) : owner(value) {}
        Release(const Release &) = delete;
        ~Release() { owner._linkRequest.reset(); }
    } release(*this);
    this->request("links", "connect", now);
}
void Desktop::prepareConnection(std::string page) {
    const auto &model = *_session->state();
    auto candidate = model;
    if (!_dialTarget.empty()) {
        candidate.route.resize(1);
        if (_dialTarget != candidate.route.front())
            candidate.route.push_back(_dialTarget);
    }
    const auto kind = destination(candidate.route.back());
    if ((kind == "gateway" && page != "links") ||
        (kind == "public-server" && page != "about" && page != "menu" && page != "membership") ||
        (kind == "internal-services" && page != "userid") ||
        (kind == "company-internal" && page != "userid") ||
        (kind == "mainframe" && page != "mainframe-parent") ||
        (kind == "file-server" && page != "userid") ||
        (kind == "academic" && page != "academic-welcome") ||
        (kind == "social-security" && page != "social-welcome") ||
        (kind == "criminal" && page != "criminal-welcome") ||
        (kind == "voice-phone" && page != "voice-phone") ||
        (kind == "internic" && page != "internic-welcome") ||
        (kind == "company-public" && page != "company-welcome") ||
        (kind == "lan-router" && page != "lan-router") ||
        (kind == "access-terminal" && page != "access-terminal") ||
        (kind == "fixed-notice" && page != "fixed-notice") ||
        (kind == "introversion" && page != "introversion") ||
        (kind == "protovision" && page != "protovision") ||
        (kind == "plot-personal" && page != "plot-personal") ||
        (kind == "andromeda" && page != "andromeda") ||
        (kind == "stock-market" && page != "stock-market-welcome") ||
        (kind == "bank-public" && page != "bank-menu") ||
        (kind == "test-machine" && page != "test-welcome") || kind == "unavailable")
        throw std::runtime_error("Connection page does not belong to the supported destination");
    candidate.connected = kind != "gateway";
    candidate.validate(*_shared->content);
    auto change = kind == "mainframe" ? _session->prepareMainframeConnection(candidate.route, *_shared->content)
                                     : _session->prepareConnection(candidate.route, candidate.connected, *_shared->content);
    if (kind == "mainframe" && change.state()) candidate = *change.state();
    candidate.route = change.route();
    candidate.connected = change.connected();
    if (change.outcome() != ConnectionOutcome::Allowed) {
        prepareGateway(change.outcome() == ConnectionOutcome::Offline ? "offline" : "private");
        page = "connection-failed";
    }
    _nextConnection = std::make_unique<Connection>(
        Connection{candidate, model.route, _header->prepareLocation(sessionHudLocation(candidate)),
                   _map->connectionCaption(candidate.connected), model.connected, std::move(change)});
    _nextPublic = std::move(page);
}
std::vector<std::shared_ptr<Button>> Desktop::remoteRegistrations() const {
    if (_links)
        return _links->registrations();
    if (_public)
        return _public->registrations();
    if (_computer)
        return _computer->registrations();
    if (_highSecurity) return _highSecurity->registrations();
    if (_companyContacts) return _companyContacts->registrations();
    if (_phone) return _phone->registrations();
    if (_voiceAnalysis) return _voiceAnalysis->registrations();
    if (_passwordScreen) return _passwordScreen->registrations();
    if (_service)
        return _service->registrations();
    if (_market)
        return _market->registrations();
    if (_records) return _records->registrations();
    if (_hostRecords) return _hostRecords->registrations();
    if (_stockQuotes) return _stockQuotes->registrations();
    if (_registration) return _registration->registrations();
    if (_criminalRecords) return _criminalRecords->registrations();
    if (_files) return _files->registrations();
    if (_logs) return _logs->registrations();
    if (_console) return _console->registrations();
    if (_transfer) return _transfer->registrations();
    if (_board) return _board->registrations();
    if (_contact) return _contact->registrations();
    if (_help) return _help->registrations();
    if (_news) return _news->registrations();
    if (_gateways) return _gateways->registrations();
    if (_hardwareMarket) return _hardwareMarket->registrations();
    if (_bank)
        return _bank->registrations();
    if (_account)
        return _account->registrations();
    return _gateway ? _gateway->controls : std::vector<std::shared_ptr<Button>>{};
}
void Desktop::clearRemote() {
    _companyContacts.reset();
    _phone.reset();
    _voiceAnalysis.reset();
    _service.reset();
    if (_lanNavigation && !_lanNavigation->currentLan()) _lanNavigation.reset();
    _passwordScreen.reset();
    _contact.reset();
    _gateways.reset();
    _records.reset();
    _hostRecords.reset();
    _stockQuotes.reset();
    _registration.reset();
    _criminalRecords.reset();
    _files.reset();
    _logs.reset();
    _console.reset();
    _transfer.reset();
    _help.reset();
    _news.reset();
    _board.reset();
    _market.reset();
    _hardwareMarket.reset();
    _computer.reset();
    _highSecurity.reset();
    _accountView.reset();
    _account.reset();
    _bankView.reset();
    _bank.reset();
    _bankAccess.reset();
    _bankCustomer.reset();
    removeGateway();
    _linksView.reset();
    _links.reset();
    _public.reset();
}
void Desktop::installCompanyContacts(std::uint32_t now, std::optional<CompanyContactRole> role) {
    if (!live() || (role ? !_companyContacts || !_companyContacts->current() :
        !_service || _service->isAdministration() ||
        !((_service->kind()==PublicServiceKind::Bank && !_service->isWelcome()) ||
          (_service->kind()==PublicServiceKind::Company && _service->isWelcome()))))
        throw std::logic_error("Company contact publication requires its current source");
    std::optional<SessionLinkDiscovery> change;
    std::optional<CompanyContactPage::AddButtons> retained;
    if (role) {
        change.emplace(_session->prepareCompanyPhoneLink(_companyContacts->contacts(), *role, *_shared->content));
        retained = _companyContacts->afterAdding(*role);
    }
    ButtonManager::Replacement replacement(_buttons, remoteRegistrations());
    auto next = std::make_unique<CompanyContactPage>(*_renderer, *_shared, _buttons, _messages, *_session,
        change ? change->state() : *_session->state(), now, retained);
    next->draw();
    if (change) _session->commitLinkDiscovery(*change, *_shared->content);
    clearRemote(); _companyContacts = std::move(next); _companyContacts->start(); replacement.commit();
}
void Desktop::installVoicePhone(Connection &connection) {
    if (!live()) throw std::logic_error("Voice phone publication requires a live Desktop");
    auto removed = remoteRegistrations();
    const auto animation = _expandedActive ? _expanded->animation() : _map->animation();
    if (_expandedActive) {
        const auto map = _expanded->registrations();
        removed.insert(removed.end(), map.begin(), map.end());
    }
    ButtonManager::Replacement replacement(_buttons, removed);
    if (_expandedActive) { replacement.attach(_map->registrations()); _mapView->draw(*_map); }
    auto next = std::make_unique<VoicePhonePage>(*_renderer, *_shared, _buttons, _messages, *_session,
        connection.candidate, static_cast<std::uint32_t>(SDL_GetTicksNS()));
    next->draw();
    _session->commitConnection(connection.change);
    _header->publishLocation(std::move(connection.location));
    _map->publishConnectionCaption(std::move(connection.mapCaption));
    if (_expandedActive) { _map->setAnimation(animation); _expanded->clearStatus(); }
    _expandedActive = false;
    clearRemote(); _phone = std::move(next); _phone->start();
    replacement.commit();
}
PublicServicePage::AdministrationAccess Desktop::serviceAdministrationAccess(const SessionAuthentication *pending) {
    const auto *principal=pending?&pending->principal():_session->remotePrincipal();
    if (!principal || (destination()!="internic" && destination()!="bank-public"))
        throw std::logic_error("Public administration requires an authenticated principal");
    return {.principal=*principal,.logsPermitted=pending?_session->permitsRemote(*pending,RemoteOperation::ReadLogs):
                                _session->permitsRemote(RemoteOperation::ReadLogs),
            .recordsPermitted=destination()=="bank-public" && (pending?_session->permitsRemote(*pending,RemoteOperation::ReadRecords):
                                                     _session->permitsRemote(RemoteOperation::ReadRecords))};
}
void Desktop::installPasswordScreen(std::uint32_t now, SessionHighSecurityChange *lanReset, Connection *connection) {
    const bool protectedChild = _highSecurity && _highSecurity->kind() == HighSecurityPage::Kind::Parent &&
        (destination() == "bank-public" || _session->lanMainServerPage() || _session->lanAuthenticationPage());
    const bool logServer = !lanReset && !connection && _service && _service->currentLan() &&
        _session->lanLogServerPage();
    const bool lanPassword = !connection && (lanReset || logServer || _session->lanPasswordNode()) &&
        ((_service && _service->currentLan()) || (_lanNavigation && _lanNavigation->currentLan()));
    const bool standalone = _service &&
        ((_service->kind() == PublicServiceKind::InterNic && !_service->isWelcome() && !_service->isAdministration()) ||
         (_service->kind() == PublicServiceKind::Introversion && _service->isWelcome()));
    if (!live() || (connection && lanReset) || (!connection && !protectedChild && !lanPassword && !standalone))
        throw std::logic_error("Password entry requires its current menu or authentication parent");
    auto removed=lanPassword && _service ? std::vector<std::shared_ptr<Button>>{} : remoteRegistrations();
    const auto animation=_expandedActive?_expanded->animation():_map->animation();
    if (_expandedActive) {
        const auto map=_expanded->registrations();removed.insert(removed.end(),map.begin(),map.end());
    }
    ButtonManager::Replacement replacement(_buttons,removed);
    if (_expandedActive) {replacement.attach(_map->registrations());_mapView->draw(*_map);}
    const auto &snapshot = connection ? connection->candidate : lanReset ? lanReset->state() : *_session->state();
    const auto entry = connection ? PasswordScreenPage::Entry::Direct :
        lanReset ? PasswordScreenPage::Entry::LanReset :
        logServer ? PasswordScreenPage::Entry::LanLogServer : PasswordScreenPage::Entry::Current;
    auto next=std::make_unique<PasswordScreenPage>(*_renderer,*_shared,_buttons,_messages,*_session,snapshot,now,entry);
    next->draw();
    if (connection) {
        _session->commitConnection(connection->change);
        _header->publishLocation(std::move(connection->location));
        _map->publishConnectionCaption(std::move(connection->mapCaption));
    } else if (lanReset) {
        if (!_staged || !_messages.show(_staged->first, _staged->second, now))
            throw std::logic_error("LAN reset requires its confirmation dialog");
        _session->commitHighSecurity(*lanReset);
        _service->resetLanView();
    } else if (logServer && !_session->beginLanLogServerPassword()) {
        throw std::logic_error("LAN log-server challenge became stale");
    }
    if (_expandedActive) {_map->setAnimation(animation);_expanded->clearStatus();}
    _expandedActive=false;
    if (lanPassword) {
        if (_service) _lanNavigation = std::move(_service);
        _lanNavigation->parkLan(true);
    }
    clearRemote();_passwordScreen=std::move(next);_passwordScreen->start();
    _attachTaskViews=true;replacement.commit();
}
void Desktop::installPublicService(std::uint32_t now, Connection *connection, PublicServicePage::Entry entry) {
    const bool stockInformation = entry == PublicServicePage::Entry::Initial && _service &&
        _service->kind() == PublicServiceKind::StockMarket && !_service->isWelcome() && !_service->isAdministration();
    if (!live() ||
        (!connection && !stockInformation && !_companyContacts && !_passwordScreen && !_highSecurity && !_logs && !_hostRecords && !_registration &&
         !(_files && _nextTopicAccess && destination() == "plot-personal") &&
         !(_links && _links->source()==Links::Source::Directory) &&
         (!_service || (!_service->isWelcome() && !_service->isAdministration() && !_nextTopicAccess)) &&
         !(_bankCustomer && bankAvailable())))
        throw std::logic_error("Public service publication requires its current source page");
    auto removed=remoteRegistrations();
    if ((_passwordScreen && _nextAuthentication) || (_highSecurity && _nextHighSecurity)) removed.clear();
    const auto animation=_expandedActive?_expanded->animation():_map->animation();
    if (_expandedActive) {
        const auto map=_expanded->registrations();removed.insert(removed.end(),map.begin(),map.end());
    }
    ButtonManager::Replacement replacement(_buttons,removed);
    if (_expandedActive) {replacement.attach(_map->registrations());_mapView->draw(*_map);}
    const auto &snapshot = connection ? connection->candidate : _nextHighSecurity ? _nextHighSecurity->state() :
        _nextPersonalMailCancel ? _nextPersonalMailCancel->state() : *_session->state();
    auto next=std::make_unique<PublicServicePage>(*_renderer,*_shared,_buttons,_messages,*_session,snapshot,now,
        connection?PublicServicePage::Entry::Initial:entry,_nextServiceAccess,_nextTopicAccess);
    next->draw();
    if (connection) {
        _session->commitConnection(connection->change);
        _header->publishLocation(std::move(connection->location));
        _map->publishConnectionCaption(std::move(connection->mapCaption));
    }
    if (_nextAuthentication) {
        if (!_passwordScreen || !_passwordScreen->current())
            throw std::runtime_error("Password source retired during destination preparation");
        _session->commitAuthentication(*_nextAuthentication);
    } else if(_nextHighSecurity) _session->commitHighSecurity(*_nextHighSecurity);
    if (_nextPersonalMailCancel) _session->commitPersonalMailCancel(*_nextPersonalMailCancel);
    if (_expandedActive) {_map->setAnimation(animation);_expanded->clearStatus();}
    _expandedActive=false;clearRemote();_service=std::move(next);_service->start();replacement.commit();
}
void Desktop::installRemoteLinks() {
    const bool directory = _service && _service->kind() == PublicServiceKind::InterNic &&
        !_service->isWelcome() && !_service->isAdministration();
    const bool company = _computer && !_computer->isWelcome() && !_computer->isUserId() &&
        !_computer->isAdministration() && destination() == "company-internal";
    if (!live() || (!directory && !company))
        throw std::logic_error("Remote Links publication requires the InterNIC or company Internal Services menu");
    auto removed=remoteRegistrations();
    const auto animation=_expandedActive?_expanded->animation():_map->animation();
    if (_expandedActive) {
        const auto map=_expanded->registrations();removed.insert(removed.end(),map.begin(),map.end());
    }
    ButtonManager::Replacement replacement(_buttons,removed);
    if (_expandedActive) {replacement.attach(_map->registrations());_mapView->draw(*_map);}
    auto next=std::make_unique<Links>(*_renderer,_shared->assets->theme,_shared->data,*_shared->content,_shared->locale,
        _shared->assets->fonts,_buttons,_messages,*_session,*_session->state(),*_shared->resources,768,_shared->localized,
        ScriptCancellation{},directory ? Links::Source::Directory : Links::Source::Company);
    auto view=std::make_unique<LinksView>(*_renderer,_shared->assets->fonts,_shared->assets->theme,*next);view->draw(*next);
    if (_expandedActive) {_map->setAnimation(animation);_expanded->clearStatus();}
    _expandedActive=false;clearRemote();_links=std::move(next);_linksView=std::move(view);_links->start();replacement.commit();
}
RemoteMenuAccess Desktop::remoteMenuAccess(RemoteComputerPage::Entry entry, const SessionState *snapshot) {
    const auto *principal = _session->remotePrincipal();
    const auto &state = snapshot ? *snapshot : *_session->state();
    const auto kind = connectedRemoteComputerKind(*_session, state);
    if (!principal || !kind)
        throw std::logic_error("Remote menu requires its current authenticated computer");
    RemoteMenuAccess access{*principal, {}};
    const auto operations = entry == RemoteComputerPage::Entry::Administration
        ? remoteAdministrationOperations(*kind) : remoteComputerOperations(*kind, state.hasCampaignVersionReport());
    for (const auto operation : operations) access.permitted.push_back(_session->permitsRemote(operation));
    return access;
}
void Desktop::installComputer(std::uint32_t now, Connection *connection, RemoteComputerPage::Entry entry) {
    const bool fromWelcome = _computer && _computer->isWelcome() && entry == RemoteComputerPage::Entry::UserId;
    const bool fromPublicLogin = _service && !_service->isWelcome() && entry == RemoteComputerPage::Entry::UserId &&
        (_service->kind() == PublicServiceKind::Bank || _service->kind() == PublicServiceKind::StockMarket);
    const bool fromMenu = _computer && !_computer->isUserId() && !_computer->isWelcome() && _nextRemoteAccess;
    const bool fromRemoteChild = _nextRemoteAccess && (_hostRecords || _stockQuotes || _registration ||
        (_links && _links->source() == Links::Source::Company));
    if (!live() || (!connection && !_highSecurity && !fromWelcome && !fromPublicLogin && !fromMenu && !_market && !_files && !_logs && !_console &&
                    !_records && !_criminalRecords && !_board && !_contact && !_help && !_news && !_gateways && !_hardwareMarket && !fromRemoteChild &&
                    (!_computer || !_computer->isUserId() || !_nextAuthentication || !_nextRemoteAccess)))
        throw std::logic_error("Remote publication requires a connection, welcome page or accepted login");
    auto removed=remoteRegistrations();
    // High-security transactions still validate the original source registrations.
    if (_highSecurity) removed.clear();
    const auto animation=_expandedActive?_expanded->animation():_map->animation();
    if (_expandedActive) {
        const auto map=_expanded->registrations(); removed.insert(removed.end(),map.begin(),map.end());
    }
    ButtonManager::Replacement replacement(_buttons,removed);
    if (_expandedActive) { replacement.attach(_map->registrations()); _mapView->draw(*_map); }
    std::optional<AgentRankings> standings;
    std::optional<SessionRandomState> standingsSeed;
    std::vector<std::string> standingsRoute;
    const auto revision = _session->revision(), grant = _session->remoteAccessEpoch();
    if (entry == RemoteComputerPage::Entry::Rankings) {
        if (!fromMenu || !_computer->isMainMenu() || !_session->permitsRemote(RemoteOperation::ReadRankings))
            throw std::logic_error("Rankings require the current authenticated menu");
        const auto &source = *_session->state();
        standingsSeed = source.randomSeed;
        standingsRoute = source.route;
        standings = prepareAgentRankings(*_shared->content, source);
    }
    auto next=std::make_unique<RemoteComputerPage>(*_renderer,*_shared,_buttons,_messages,*_session,
        connection?connection->candidate:_nextHighSecurity?_nextHighSecurity->state():*_session->state(),now,_nextRemoteAccess,entry,
        standings ? &*standings : nullptr);
    next->draw();
    if (standings) {
        const auto *principal = _session->remotePrincipal();
        if (!live() || !principal || _nextRemoteAccess->principal != *principal ||
            !_session->permitsRemote(RemoteOperation::ReadRankings) || revision != _session->revision() ||
            grant != _session->remoteAccessEpoch() || _session->state()->route != standingsRoute ||
            _session->state()->randomSeed != *standingsSeed)
            throw std::logic_error("Rankings changed before publication");
        _session->state()->randomSeed = standings->random;
    }
    if (connection) {
        _session->commitConnection(connection->change);
        _header->publishLocation(std::move(connection->location));
        _map->publishConnectionCaption(std::move(connection->mapCaption));
    } else if (_nextHighSecurity) _session->commitHighSecurity(*_nextHighSecurity);
    else if (_nextAuthentication) _session->commitAuthentication(*_nextAuthentication);
    if (_expandedActive) { _map->setAnimation(animation); _expanded->clearStatus(); }
    _expandedActive=false;
    clearRemote(); _computer=std::move(next); _computer->start();
    // New connections create their initial page without showing hidden tasks.
    _attachTaskViews = !connection;
    replacement.commit();
}
void Desktop::installHighSecurity(std::uint32_t now, HighSecurityPage::Kind kind, Connection *connection) {
    if (!live() || (!connection && !_highSecurity && !_computer && !_service && !_passwordScreen && !_voiceAnalysis))
        throw std::logic_error("High-security publication requires its source page");
    auto removed = connection ? remoteRegistrations() : std::vector<std::shared_ptr<Button>>{};
    const auto animation = _expandedActive ? _expanded->animation() : _map->animation();
    if (_expandedActive) {
        const auto map = _expanded->registrations(); removed.insert(removed.end(),map.begin(),map.end());
    }
    ButtonManager::Replacement replacement(_buttons,removed);
    if (_expandedActive) { replacement.attach(_map->registrations()); _mapView->draw(*_map); }
    const auto &snapshot=connection?connection->candidate:_nextHighSecurity?_nextHighSecurity->state():*_session->state();
    auto next=std::make_unique<HighSecurityPage>(*_renderer,*_shared,_buttons,_messages,*_session,snapshot,kind,now,
        static_cast<std::uint32_t>(SDL_GetTicksNS()));
    next->draw();
    if (connection) {
        _session->commitConnection(connection->change);
        _header->publishLocation(std::move(connection->location));
        _map->publishConnectionCaption(std::move(connection->mapCaption));
    } else if (_nextHighSecurity) _session->commitHighSecurity(*_nextHighSecurity);
    if (_expandedActive) { _map->setAnimation(animation); _expanded->clearStatus(); }
    _expandedActive = false;
    if (_service && _service->kind() == PublicServiceKind::LanRouter &&
        (_session->lanMainServerPage() || _session->lanAuthenticationPage())) {
        _service->parkLan();
        _lanNavigation = std::move(_service);
    }
    clearRemote();_highSecurity=std::move(next);_highSecurity->start();
    _attachTaskViews=!connection; replacement.commit();
}
void Desktop::installVoiceAnalysis(std::uint32_t now) {
    if(!live() || !_highSecurity || _highSecurity->kind()!=HighSecurityPage::Kind::Parent ||
        (destination()!="bank-public" && destination()!="mainframe" && !_session->lanMainServerPage()))
        throw std::logic_error("Voice entry requires its current parent");
    ButtonManager::Replacement replacement(_buttons,{});
    auto next=std::make_unique<VoiceAnalysisPage>(*_renderer,*_shared,_buttons,_messages,*_session,*_session->state(),now,
        static_cast<std::uint32_t>(SDL_GetTicksNS()));
    next->draw();clearRemote();_voiceAnalysis=std::move(next);_voiceAnalysis->start();
    _attachTaskViews=true;replacement.commit();
}
HighSecurityPage *Desktop::currentCypher() {
    return live() && _highSecurity && _highSecurity->kind()!=HighSecurityPage::Kind::Parent &&
        _highSecurity->presentation()->active()?_highSecurity.get():nullptr;
}
RemoteText Desktop::prepareLanViewToggle() {
    constexpr SDL_Rect bounds{222, 726, 32, 24};
    const auto caption = _shared->content->catalogs().lookup(_shared->locale,
        "org.hackerelite.base:public-service.lan-router.view.toggle");
    auto text = prepareRemoteText(_shared->data, _shared->assets->fonts, caption, RemoteTextStyle::Button,
        bounds, !_shared->localized && _shared->locale == "en");
    auto toggle = _buttons.add("hud_lanview", bounds);
    toggle->caption = text.text;
    toggle->on(PointerAction::Down, [this](Button &control) {
        if (live() && !_messages.visible()) _buttons.press(_buttons.get(control.id()));
    });
    toggle->on(PointerAction::Up, [this](Button &) {
        if (!live() || _messages.visible()) return;
        auto *page = _lanNavigation ? _lanNavigation.get() : _service.get();
        if (!page) return;
        try { page->toggleLanView(); }
        catch (const std::exception &error) { record("desktop.lan-view", error.what()); }
    });
    return text;
}
void Desktop::installMarket(std::uint32_t now) {
    auto removed=remoteRegistrations();
    const auto animation=_expandedActive?_expanded->animation():_map->animation();
    if (_expandedActive) {
        const auto map=_expanded->registrations(); removed.insert(removed.end(),map.begin(),map.end());
    }
    ButtonManager::Replacement replacement(_buttons,removed);
    if (_expandedActive) { replacement.attach(_map->registrations()); _mapView->draw(*_map); }
    auto next=std::make_unique<SoftwareMarketPage>(*_renderer,*_shared,_buttons,_messages,*_session,now,
        [this](SessionSoftwarePurchase &purchase) {
            auto notifications = prepareWorldPresentation(*purchase.state());
            std::optional<ButtonManager::Replacement> toolbar;
            const bool addAnalysis = ownsConnectionAnalysis(*purchase.state()) && !ownsConnectionAnalysis(*_session->state());
            const bool addLanView = ownsLanView(*purchase.state()) && !ownsLanView(*_session->state());
            std::optional<RemoteText> lanView;
            if (addAnalysis || addLanView)
                toolbar.emplace(_buttons, std::span<const std::shared_ptr<Button>>{});
            if (addAnalysis)
                _toolbar->installConnectionAnalysis(*_shared->content, _shared->locale, _now);
            if (addLanView) lanView = prepareLanViewToggle();
            _session->commitSoftwarePurchase(purchase, *_shared->content);
            if (notifications) _notifications->publishChange(*notifications);
            if (lanView) _lanViewToggle = std::move(lanView);
            if (toolbar) toolbar->commit(ButtonManager::Replacement::Interaction::Retain);
        });
    next->draw();
    if (_expandedActive) { _map->setAnimation(animation); _expanded->clearStatus(); }
    _expandedActive=false;
    clearRemote(); _market=std::move(next); _market->start();
    replacement.commit();
}
void Desktop::installHardwareMarket() {
    auto removed = remoteRegistrations();
    const auto animation = _expandedActive ? _expanded->animation() : _map->animation();
    if (_expandedActive) {
        const auto map = _expanded->registrations();
        removed.insert(removed.end(), map.begin(), map.end());
    }
    ButtonManager::Replacement replacement(_buttons, removed);
    if (_expandedActive) {
        replacement.attach(_map->registrations());
        _mapView->draw(*_map);
    }
    auto next = std::make_unique<HardwareMarketPage>(*_renderer, *_shared, _buttons, _messages, *_session,
        [this](SessionHardwarePurchase &purchase) {
            auto notifications = prepareWorldPresentation(purchase.state());
            _session->commitHardwarePurchase(purchase, *_shared->content);
            if (notifications) _notifications->publishChange(*notifications);
        });
    next->draw();
    if (_expandedActive) {
        _map->setAnimation(animation);
        _expanded->clearStatus();
    }
    _expandedActive = false;
    clearRemote();
    _hardwareMarket = std::move(next);
    replacement.commit();
}
void Desktop::installFiles(std::uint32_t now) {
    auto removed = remoteRegistrations();
    const auto animation = _expandedActive ? _expanded->animation() : _map->animation();
    if (_expandedActive) {
        const auto map = _expanded->registrations();
        removed.insert(removed.end(), map.begin(), map.end());
    }
    ButtonManager::Replacement replacement(_buttons, removed);
    if (_expandedActive) {
        replacement.attach(_map->registrations());
        _mapView->draw(*_map);
    }
    const auto *choice = _nextRetainedLanChoice ? &*_nextRetainedLanChoice : nullptr;
    auto next = std::make_unique<FileServerPage>(*_renderer, *_shared, _buttons, _messages, *_session, now,
        _nextAuthentication ? &*_nextAuthentication : nullptr, choice);
    next->draw();
    if (_nextAuthentication) _session->commitAuthentication(*_nextAuthentication);
    else _session->recordFileServerEntry(choice);
    if (_expandedActive) {
        _map->setAnimation(animation);
        _expanded->clearStatus();
    }
    _expandedActive = false;
    clearRemote();
    _files = std::move(next);
    _files->start();
    replacement.commit();
}
void Desktop::installLogs(std::uint32_t now) {
    auto removed = remoteRegistrations();
    // A pending password grant still requires its registered source page.
    if (_nextAuthentication) removed.clear();
    const auto animation = _expandedActive ? _expanded->animation() : _map->animation();
    if (_expandedActive) {
        const auto map = _expanded->registrations();
        removed.insert(removed.end(), map.begin(), map.end());
    }
    ButtonManager::Replacement replacement(_buttons, removed);
    if (_expandedActive) {
        replacement.attach(_map->registrations());
        _mapView->draw(*_map);
    }
    auto next = std::make_unique<LogScreenPage>(*_renderer, *_shared, _buttons, _messages, *_session, now,
        LogScreenSource::Computer, _nextAuthentication ? &*_nextAuthentication : nullptr,
        _nextRetainedLanChoice ? &*_nextRetainedLanChoice : nullptr);
    next->draw();
    if (_nextAuthentication) _session->commitAuthentication(*_nextAuthentication);
    if (_expandedActive) {
        _map->setAnimation(animation);
        _expanded->clearStatus();
    }
    _expandedActive = false;
    clearRemote();
    _logs = std::move(next);
    _logs->start();
    replacement.commit();
}
void Desktop::installConsole(std::uint32_t now) {
    const auto *choice = _nextRetainedLanChoice ? &*_nextRetainedLanChoice : nullptr;
    auto change = _session->prepareConsoleEntry(choice);
    auto removed=remoteRegistrations();
    const auto animation=_expandedActive ? _expanded->animation() : _map->animation();
    if (_expandedActive) {
        const auto map=_expanded->registrations(); removed.insert(removed.end(),map.begin(),map.end());
    }
    ButtonManager::Replacement replacement(_buttons,removed);
    if (_expandedActive) { replacement.attach(_map->registrations()); _mapView->draw(*_map); }
    auto next=std::make_unique<ConsolePage>(*_renderer,*_shared,_buttons,_messages,*_session,now,choice);
    next->draw();
    _session->commitConsole(change);
    if (_expandedActive) { _map->setAnimation(animation); _expanded->clearStatus(); }
    _expandedActive=false; clearRemote(); _console=std::move(next); _console->start(); replacement.commit();
}
void Desktop::installRecords(std::uint32_t now) {
    auto removed=remoteRegistrations();
    const auto animation=_expandedActive ? _expanded->animation() : _map->animation();
    if (_expandedActive) {
        const auto map=_expanded->registrations(); removed.insert(removed.end(),map.begin(),map.end());
    }
    ButtonManager::Replacement replacement(_buttons,removed);
    if (_expandedActive) { replacement.attach(_map->registrations()); _mapView->draw(*_map); }
    std::unique_ptr<CriminalRecordPage> criminal;
    std::unique_ptr<PersonRecordPage> next;
    std::unique_ptr<HostRecordPage> host;
    std::optional<SessionHostRecords> change;
    if (destination()=="bank-public" || destination()=="company-internal") {
        change.emplace(_session->prepareHostRecords(*_shared->content));
        host=std::make_unique<HostRecordPage>(*_renderer,*_shared,_buttons,_messages,*_session,change->view(),now);
        host->draw();
    } else if (destination()=="criminal") {
        criminal=std::make_unique<CriminalRecordPage>(*_renderer,*_shared,_buttons,_messages,*_session,now);
        criminal->draw();
    } else {
        next=std::make_unique<PersonRecordPage>(*_renderer,*_shared,_buttons,_messages,*_session,
            destination()=="social-security"?PersonRecordKind::SocialSecurity:PersonRecordKind::Academic,now,
            destination()=="social-security"?_socialScanTick:_academicScanTick);
        next->draw();
    }
    if (change) _session->commitHostRecords(*change,*_shared->content);
    if (_expandedActive) { _map->setAnimation(animation); _expanded->clearStatus(); }
    _expandedActive=false;
    clearRemote();
    if (host) { _hostRecords=std::move(host); _hostRecords->start(); }
    else if (criminal) { _criminalRecords=std::move(criminal); _criminalRecords->start(); }
    else { _records=std::move(next); _records->start(); }
    _attachTaskViews=true;
    replacement.commit();
}
void Desktop::installStockQuotes() {
    auto removed = remoteRegistrations();
    const auto animation = _expandedActive ? _expanded->animation() : _map->animation();
    if (_expandedActive) {
        const auto registrations = _expanded->registrations();
        removed.insert(removed.end(), registrations.begin(), registrations.end());
    }
    ButtonManager::Replacement replacement(_buttons, removed);
    if (_expandedActive) {
        replacement.attach(_map->registrations());
        _mapView->draw(*_map);
    }
    auto next = std::make_unique<StockMarketPage>(*_renderer, *_shared, _buttons, _messages, *_session,
        [this](SessionStockTrade &trade) {
            auto notifications = prepareWorldPresentation(trade.state());
            _session->commitStockTrade(trade, *_shared->content);
            if (notifications) _notifications->publishChange(*notifications);
        });
    next->draw();
    if (_expandedActive) {
        _map->setAnimation(animation);
        _expanded->clearStatus();
    }
    _expandedActive = false;
    clearRemote();
    _stockQuotes = std::move(next);
    _stockQuotes->start();
    replacement.commit();
}
void Desktop::installAccountRegistration() {
    const bool confirm = _nextRegistration.has_value();
    const bool bank = _registrationService == AccountRegistrationPage::Service::Bank;
    const auto kind = bank ? PublicServiceKind::Bank : PublicServiceKind::StockMarket;
    if (!live() || destination() != (bank ? "bank-public" : "stock-market") ||
        (confirm ? !_registration || !_registration->current() || _registration->confirmation() ||
                       _registration->service() != _registrationService
                 : !_service || _service->kind() != kind || _service->isWelcome() || _service->isAdministration()))
        throw std::logic_error("Account registration publication lost its source");
    auto removed = remoteRegistrations();
    const auto animation = _expandedActive ? _expanded->animation() : _map->animation();
    if (_expandedActive) {
        const auto registrations = _expanded->registrations();
        removed.insert(removed.end(), registrations.begin(), registrations.end());
    }
    ButtonManager::Replacement replacement(_buttons, removed);
    if (_expandedActive) {
        replacement.attach(_map->registrations());
        _mapView->draw(*_map);
    }
    auto next = std::make_unique<AccountRegistrationPage>(*_renderer, *_shared, _buttons, _messages, *_session,
                                                          _registrationService, confirm);
    next->draw();
    if (confirm) {
        if (bank) _session->commitBankAccountOpening(*_nextRegistration, *_shared->content);
        else _session->commitStockRegistration(*_nextRegistration, *_shared->content);
    }
    if (_expandedActive) {
        _map->setAnimation(animation);
        _expanded->clearStatus();
    }
    _expandedActive = false;
    clearRemote();
    _registration = std::move(next);
    _registration->start();
    replacement.commit();
}
void Desktop::installBoard(std::uint32_t now) {
    auto removed = remoteRegistrations();
    const auto animation = _expandedActive ? _expanded->animation() : _map->animation();
    if (_expandedActive) {
        const auto map = _expanded->registrations();
        removed.insert(removed.end(), map.begin(), map.end());
    }
    ButtonManager::Replacement replacement(_buttons, removed);
    if (_expandedActive) {
        replacement.attach(_map->registrations());
        _mapView->draw(*_map);
    }
    auto next = std::make_unique<MissionBoardPage>(*_renderer, *_shared, _buttons, _messages, *_session, now);
    next->draw();
    if (_expandedActive) {
        _map->setAnimation(animation);
        _expanded->clearStatus();
    }
    _expandedActive = false;
    clearRemote();
    _board = std::move(next);
    _board->start();
    replacement.commit();
}
void Desktop::installContact(std::uint32_t id, std::uint32_t now) {
    if (!_board || !live() || _messages.visible())
        return;
    auto start = _session->prepareMissionContact(id, *_shared->content);
    const auto outcome = start.outcome();
    if (outcome != MissionContactOutcome::Eligible && outcome != MissionContactOutcome::CriminalRefusal) {
        _board->showContactOutcome(outcome);
        return;
    }

    ButtonManager::Replacement replacement(_buttons, remoteRegistrations());
    auto next = std::make_unique<MissionContactPage>(*_renderer, *_shared, _buttons, _messages, *_session, id, outcome, now);
    next->draw();

    _session->commitMissionContact(start);
    clearRemote();
    _contact = std::move(next);
    _contact->start();
    replacement.commit();
}
void Desktop::answerContact(MissionContactQuestion question, std::uint32_t now) {
    if (!_contact || !live() || _messages.visible())
        return;
    try {
        auto change = _session->prepareMissionContactQuestion(question);
        const auto outcome = change.outcome();
        const auto commitContact = [&] {
            _session->commitMissionContact(change);
        };
        if (outcome != MissionContactOutcome::Agreed && outcome != MissionContactOutcome::Refused) {
            _contact->answer(question, change, commitContact);
            return;
        }

        auto notifications = prepareWorldPresentation(change.state());
        ButtonManager::Replacement replacement(_buttons, remoteRegistrations());
        auto next = std::make_unique<MissionBoardPage>(*_renderer, *_shared, _buttons, _messages, *_session, now);
        next->publishWorld(change.state(), commitContact);

        clearRemote();
        _board = std::move(next);
        _board->start();
        replacement.commit();
        if (notifications)
            _notifications->publishChange(*notifications);
    } catch (const std::exception &error) {
        record("desktop.contact.question", error.what());
        _boardFailure = true;
        if (!_session->missionContactActive() && live() && _session->state()->connected) {
            try {
                installBoard(now);
            } catch (const std::exception &why) {
                record("desktop.contact.retire", why.what());
            }
        }
    }
}
void Desktop::installHelp(std::uint32_t now) {
    auto removed = remoteRegistrations();
    const auto animation = _expandedActive ? _expanded->animation() : _map->animation();
    if (_expandedActive) {
        const auto map = _expanded->registrations();
        removed.insert(removed.end(), map.begin(), map.end());
    }
    ButtonManager::Replacement replacement(_buttons, removed);
    if (_expandedActive) {
        replacement.attach(_map->registrations());
        _mapView->draw(*_map);
    }
    auto next = std::make_unique<HelpPage>(*_renderer, *_shared, _buttons, _messages, *_session, now);
    next->draw();
    if (_expandedActive) {
        _map->setAnimation(animation);
        _expanded->clearStatus();
    }
    _expandedActive = false;
    clearRemote();
    _help = std::move(next);
    _help->start();
    replacement.commit();
}
void Desktop::installNews() {
    auto removed = remoteRegistrations();
    const auto animation = _expandedActive ? _expanded->animation() : _map->animation();
    if (_expandedActive) {
        const auto map = _expanded->registrations();
        removed.insert(removed.end(), map.begin(), map.end());
    }
    ButtonManager::Replacement replacement(_buttons, removed);
    if (_expandedActive) {
        replacement.attach(_map->registrations());
        _mapView->draw(*_map);
    }
    auto next = std::make_unique<NewsPage>(*_renderer, *_shared, _buttons, _messages, *_session);
    next->draw();
    if (_expandedActive) {
        _map->setAnimation(animation);
        _expanded->clearStatus();
    }
    _expandedActive = false;
    clearRemote();
    _news = std::move(next);
    _news->start();
    replacement.commit();
}
void Desktop::installGateways(std::uint32_t now) {
    if (_gatewayDefinitions.entries().empty()) _gatewayDefinitions.load(*_shared->resources);
    auto removed = remoteRegistrations();
    const auto animation = _expandedActive ? _expanded->animation() : _map->animation();
    if (_expandedActive) {
        const auto map = _expanded->registrations();
        removed.insert(removed.end(), map.begin(), map.end());
    }
    ButtonManager::Replacement replacement(_buttons, removed);
    if (_expandedActive) {
        replacement.attach(_map->registrations());
        _mapView->draw(*_map);
    }
    auto next = std::make_unique<GatewayCataloguePage>(*_renderer, *_shared, _buttons, _messages, *_session,
        _gatewayDefinitions, now, [this](SessionGatewayPurchase &purchase) {
            auto notifications = prepareWorldPresentation(purchase.state());
            _session->commitGatewayPurchase(purchase, *_shared->content);
            if (notifications) _notifications->publishChange(*notifications);
        });
    next->draw();
    if (_expandedActive) {
        _map->setAnimation(animation);
        _expanded->clearStatus();
    }
    _expandedActive = false;
    clearRemote();
    _gateways = std::move(next);
    _gateways->start();
    replacement.commit();
}
std::unique_ptr<Desktop::PublicPage> Desktop::preparePublic(std::string_view page, std::uint32_t now) {
    auto next = std::make_unique<PublicPage>();
    const auto &shared = *_shared;
    const auto &fonts = shared.assets->fonts;
    const auto &theme = shared.assets->theme;
    if (page == "about") {
        next->about = std::make_unique<PublicServerAbout>(shared.data, shared.content->catalogs(), shared.locale, fonts,
                                                          shared.localized, now, _buttons, _messages);
        next->aboutView = std::make_unique<PublicServerAboutView>(*_renderer, fonts, theme);
    } else if (page == "menu") {
        next->menu = std::make_unique<PublicServerMenu>(shared.data, shared.content->catalogs(), shared.locale, fonts,
                                                        shared.localized, now, shared.resources.get(), _buttons,
                                                        _messages, _menuImages);
        next->menuView = std::make_unique<PublicServerMenuView>(*_renderer, fonts, theme, *next->menu);
    } else if (page == "membership") {
        next->membership = std::make_unique<PublicServerMembership>(shared.data, shared.content->catalogs(), shared.locale, fonts,
                                                                    shared.localized, now, _buttons, _messages);
        next->membershipView = std::make_unique<PublicServerMembershipView>(*_renderer, fonts, theme);
    } else if (page == "registration") {
        next->registration = std::make_unique<PublicRegistrationForm>(*_renderer, shared, _buttons, _messages);
    } else
        throw std::runtime_error("Unknown public-server page");
    next->draw();
    return next;
}
void Desktop::installPublic(std::string_view page, std::uint32_t now, Connection *connection) {
    if (!live() || (connection && (_session->state()->connected != connection->connectedBefore ||
                                   _session->state()->route != connection->before)))
        throw std::runtime_error("Connection source changed before publication");
    auto removed = remoteRegistrations();
    const auto animation = _expandedActive ? _expanded->animation() : _map->animation();
    if (_expandedActive) {
        const auto map = _expanded->registrations();
        removed.insert(removed.end(), map.begin(), map.end());
    }
    ButtonManager::Replacement replacement(_buttons, removed);
    if (_expandedActive) {
        replacement.attach(_map->registrations());
        _mapView->draw(*_map);
    }
    std::unique_ptr<PublicPage> nextPublic;
    std::unique_ptr<Links> nextLinks;
    std::unique_ptr<LinksView> nextLinksView;
    if (page == "links") {
        if (!connection || connection->candidate.connected)
            throw std::runtime_error("Gateway connection requires a disconnected candidate");
        nextLinks = std::make_unique<Links>(*_renderer, _shared->assets->theme, _shared->data, *_shared->content,
                                            _shared->locale, _shared->assets->fonts, _buttons, _messages, *_session,
                                            connection->candidate, *_shared->resources, 768, _shared->localized);
        nextLinksView =
            std::make_unique<LinksView>(*_renderer, _shared->assets->fonts, _shared->assets->theme, *nextLinks);
        nextLinksView->draw(*nextLinks);
    } else
        nextPublic = preparePublic(page, now);
    // The old page and model survive all candidate/provider/renderer preparation.
    if (connection) {
        _session->commitConnection(connection->change);
        _header->publishLocation(std::move(connection->location));
        _map->publishConnectionCaption(std::move(connection->mapCaption));
    }
    if (_expandedActive) {
        _map->setAnimation(animation);
        _expanded->clearStatus();
    }
    _expandedActive = false;
    clearRemote();
    _public = std::move(nextPublic);
    _links = std::move(nextLinks);
    _linksView = std::move(nextLinksView);
    if (_links)
        _links->start();
    if (_public && _public->menu)
        _menuImages = _public->menu->images();
    replacement.commit();
    if (_dialler)
        _dialler->raise();
}
void Desktop::installDial() {
    if (!live() || _session->state()->route != _nextDialRoute || _nextDialRoute.empty() ||
        (!_nextConnection && _session->state()->connected))
        throw std::runtime_error("Dial source changed before publication");
    if (_nextConnection) {
        if (_session->state()->connected != _nextConnection->connectedBefore)
            throw std::runtime_error("Dial connection source changed before publication");
        if (_nextDialMode == DialMode::Link &&
            (linkAddress() != _nextDialTarget || destination(_nextDialTarget) == "unavailable"))
            throw std::runtime_error("Quick-link source changed before publication");
        if (_nextDialMode == DialMode::Account &&
            (!_nextDialAccount || !matchesAccount(*_nextDialAccount) || _nextDialAccount->bank != _nextDialTarget))
            throw std::runtime_error("Account source changed before publication");
    }
    std::vector<std::shared_ptr<Button>> removed =
        _dialler ? _dialler->registrations() : std::vector<std::shared_ptr<Button>>{};
    const auto animation = _expandedActive ? _expanded->animation() : _map->animation();
    const bool collapse = _expandedActive && _nextDialMode != DialMode::Account;
    if (collapse) {
        const auto map = _expanded->registrations();
        removed.insert(removed.end(), map.begin(), map.end());
    }
    ButtonManager::Replacement replacement(_buttons, removed);
    if (collapse) {
        replacement.attach(_map->registrations());
        _mapView->draw(*_map);
    }
    auto next = std::make_unique<DesktopDialler>(
        *_renderer, _shared->assets->fonts.get(FontRole::Small), _shared->assets->theme, _buttons,
        *_shared->resources, _nextDialTarget.empty() ? _nextDialRoute.back() : _nextDialTarget);
    if (_expandedActive && !collapse && _nextConnection)
        _expanded->prepareResume(_nextConnection->candidate);
    if (_nextConnection)
        _session->commitConnection(_nextConnection->change);
    _dialler.reset();
    _dialler = std::move(next);
    _dialTarget = std::move(_nextDialTarget);
    _dialMode = _nextDialMode;
    _dialAccount = std::move(_nextDialAccount);
    _bankAccess.reset();
    if (_nextConnection) {
        _header->publishLocation(std::move(_nextConnection->location));
        _map->publishConnectionCaption(std::move(_nextConnection->mapCaption));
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
void Desktop::updateDialler(std::uint32_t now) {
    if (!_dialler || _navigationFailed)
        return;
    const bool running = _session->state()->speed > 0;
    _dialler->update(now, running);
    const bool complete = running && _dialler->takeCompletion();
    if (auto error = _dialler->takeError()) {
        record("desktop.dialler", *error);
        _dialler.reset();
        _dialTarget.clear();
        _dialAccount.reset();
        _dialMode = DialMode::Map;
        _messages.showError(
            _shared->content->catalogs().lookup(_shared->locale, "org.hackerelite.base:ui.action.failed.title"),
            _shared->content->catalogs().lookup(_shared->locale, "org.hackerelite.base:ui.action.failed.body"), now);
        return;
    }
    if (!complete)
        return;
    const auto *finished = _dialler.get();
    _finishingDial = true;
    struct Completion {
        Desktop &owner;
        explicit Completion(Desktop &value) : owner(value) {}
        Completion(const Completion &) = delete;
        ~Completion() { owner._finishingDial = false; }
    } completion(*this);
    // A pending completion still routes beneath an existing Desktop-owned dialog.
    dispatch("connection", _dialMode == DialMode::Map ? "complete" :
                           _dialMode == DialMode::Link ? "quick-complete" : "account-complete", now);
    if (_dialler.get() == finished) {
        _dialler.reset();
        _dialTarget.clear();
        _dialAccount.reset();
        _dialMode = DialMode::Map;
    }
}
void Desktop::retireMemory() {
    if (_memory)
        _memoryState = _memory->viewState();
    _memory.reset();
}
void Desktop::retireStatus() {
    _statusView.reset();
    _status.reset();
}
std::vector<std::shared_ptr<Button>> Desktop::localRegistrations() const {
    if (_analysis) {
        const auto controls = _analysis->registrations();
        return {controls.begin(), controls.end()};
    }
    if (_finance) return _finance->registrations();
    if (_hardware) return _hardware->registrations();
    if (_memory) return _memory->registrations();
    if (_status) return _status->registrations();
    if (_composer) return _composer->registrations();
    if (_mail) return _mail->registrations();
    if (_mission) return _mission->registrations();
    return {};
}
void Desktop::retireLocal() {
    retireComposer();
    retireMemory();
    retireStatus();
    _mail.reset();
    _mission.reset();
    _hardwareView.reset();
    _hardware.reset();
    _financeView.reset();
    _finance.reset();
    _analysis.reset();
}
void Desktop::installLocal(std::string_view page) {
    HudAction selected = HudAction::None;
    if (page == "none") {
        retireLocal();
    } else {
        const auto controls = localRegistrations();
        ButtonManager::Replacement replacement(_buttons, controls);
        if (page == "connection-analysis") {
            if (!ownsConnectionAnalysis(*_session->state()))
                throw std::logic_error("Connection Analysis requires the purchased HUD upgrade");
            auto pane = std::make_unique<ConnectionAnalysisPane>(*_renderer, *_shared, _buttons, _messages, *_session, _now);
            pane->draw();
            retireLocal();
            _analysis = std::move(pane);
            selected = HudAction::ConnectionAnalysis;
        } else if (page == "status") {
            auto pane =
                std::make_unique<StatusPane>(_shared->data, *_shared->content, _shared->locale, _shared->assets->fonts,
                                             _buttons, _messages, *_session, _now, _shared->localized);
            auto view = std::make_unique<StatusPaneView>(*_renderer, _shared->assets->fonts, _shared->assets->theme);
            view->draw(*pane);
            retireLocal();
            _status = std::move(pane);
            _statusView = std::move(view);
            selected = HudAction::Status;
        } else if (page == "memory") {
            auto pane = std::make_unique<MemoryPane>(
                *_renderer, _shared->data, *_shared->content, _shared->locale, _shared->assets->fonts,
                _shared->assets->theme, _buttons, _messages, *_session, *_shared->resources,
                _memory ? _memory->viewState() : _memoryState, _now, _shared->localized);
            pane->draw();
            retireLocal();
            _memory = std::move(pane);
            selected = HudAction::Memory;
        } else if (page == "hardware") {
            if (!_session->state()->gateway.snapshot && _gatewayDefinitions.entries().empty())
                _gatewayDefinitions.load(*_shared->resources);
            const auto *definition = _session->state()->gateway.resolveDefinition(_gatewayDefinitions);
            if (!definition)
                throw std::runtime_error("Selected gateway definition is missing");
            auto pane = std::make_unique<HardwarePane>(_shared->data, *_shared->content, _shared->locale,
                                                       _shared->assets->fonts, _buttons, _messages, *_session,
                                                       *definition, _now, _shared->localized);
            auto view = std::make_unique<HardwarePaneView>(*_renderer, _shared->assets->fonts, _shared->assets->theme);
            view->draw(*pane);
            retireLocal();
            _hardware = std::move(pane);
            _hardwareView = std::move(view);
            selected = HudAction::Hardware;
        } else {
            auto pane =
                std::make_unique<FinancePane>(_shared->data, *_shared->content, _shared->locale, _shared->assets->fonts,
                                              _buttons, _messages, *_session, _shared->localized);
            auto view = std::make_unique<FinancePaneView>(*_renderer, _shared->assets->fonts, _shared->assets->theme);
            view->draw(*pane);
            retireLocal();
            _finance = std::move(pane);
            _financeView = std::move(view);
            selected = HudAction::Finance;
        }
        replacement.commit();
    }
    _toolbar->setSelection(selected);
    _notifications->setSelection({});
    if (_dialler)
        _dialler->raise();
}
void Desktop::installMail(NotificationIdentity entry) {
    if (!_notifications->current(entry) || entry.kind != NotificationKind::Message)
        throw std::runtime_error("Mail notification no longer matches its message");
    const auto old = localRegistrations();
    ButtonManager::Replacement replacement(_buttons, old);
    auto next = std::make_unique<MailReader>(*_renderer, _shared->data, *_shared->content, _shared->locale,
        _shared->assets->fonts, _shared->assets->theme, _buttons, _messages, *_session, *_shared->resources,
        entry, _now, _shared->localized);
    next->draw();
    retireLocal();
    _mail = std::move(next);
    _toolbar->setSelection(HudAction::None);
    _notifications->setSelection(entry);
    replacement.commit();
}
void Desktop::installMission(NotificationIdentity entry) {
    if (!_notifications->current(entry) || entry.kind != NotificationKind::Mission)
        throw std::runtime_error("Mission notification no longer matches its entry");
    const auto old = localRegistrations();
    ButtonManager::Replacement replacement(_buttons, old);
    auto next = std::make_unique<MissionPane>(*_renderer, _shared->data, *_shared->content, _shared->locale,
        _shared->assets->fonts, _shared->assets->theme, _buttons, _messages, *_session, *_shared->resources,
        entry, _now, _shared->localized);
    next->draw();
    retireLocal();
    _mission = std::move(next);
    _toolbar->setSelection(HudAction::None);
    _notifications->setSelection(entry);
    replacement.commit();
}
void Desktop::storeState() { if (live() && _composer) _composer->storeState(); }
SessionState Desktop::quicksaveSnapshot() const {
    if (!live() || _session->state()->obituary)
        throw std::logic_error("Quicksave requires an active agent");
    auto snapshot = *_session->state();
    if (_composer) snapshot.draft = _composer->draft();
    return snapshot;
}
void Desktop::setQuicksaves(const QuicksaveSlots &slots) { _quicksaves.setSlots(slots); }
std::optional<unsigned> Desktop::takeQuicksaveRequest() { return _quicksaves.takeRequest(); }
void Desktop::retireComposer() {
    if (_composer) _composer->storeState();
    _composer.reset();
}
void Desktop::installComposer() {
    if (_replyRequest) {
        const auto &entry = _replyRequest->entry;
        const auto &state = *_session->state();
        const bool current = entry.kind == NotificationKind::Message
            ? _mail && _mail->entry() == entry && entry.index < state.messages.size() &&
                state.messages[entry.index].id == entry.id
            : _mission && _mission->entry() == entry && entry.index < state.missions.size() &&
                state.missions[entry.index].id == entry.id;
        if (!current)
            throw std::runtime_error("Reply no longer matches its captured notification");
    }
    const auto old = localRegistrations();
    ButtonManager::Replacement replacement(_buttons, old);
    auto next = std::make_unique<MailComposer>(*_renderer, _shared->data, *_shared->content, _shared->locale,
        _shared->assets->fonts, _shared->assets->theme, _buttons, _messages, *_session, *_shared->resources,
        _composer ? _composer->draft() : _session->state()->draft, _now, _shared->localized, ScriptCancellation{},
        _replyRequest ? &_replyRequest->fields : nullptr);
    next->draw();
    retireLocal();
    _composer = std::move(next);
    _toolbar->setSelection(HudAction::SendMail); _notifications->setSelection({});
    replacement.commit();
}
void Desktop::installLayout(bool open) {
    if (open == bool(_layout))
        return;
    if (!open) {
        const auto removed = _layout->registrations();
        ButtonManager::Replacement replacement(_buttons, removed);
        replacement.attach(_map->registrations());
        _mapView->draw(*_map);
        _layout.reset();
        replacement.commit();
        return;
    }
    if (!_session->state()->gateway.snapshot && _gatewayDefinitions.entries().empty())
        _gatewayDefinitions.load(*_shared->resources);
    const auto *definition = _session->state()->gateway.resolveDefinition(_gatewayDefinitions);
    if (!definition)
        throw std::runtime_error("Selected gateway definition is missing");
    auto removed = _expandedActive ? _expanded->registrations() : _map->registrations();
    const auto local = localRegistrations();
    removed.insert(removed.end(), local.begin(), local.end());
    const auto animation = _expandedActive ? _expanded->animation() : _map->animation();
    ButtonManager::Replacement replacement(_buttons, removed);
    auto next = std::make_unique<GatewayLayout>(*_renderer, _shared->data, *_shared->content, _shared->locale,
                                                _shared->assets->fonts, _shared->assets->theme, _buttons, _messages,
                                                *_session, *definition, *_shared->resources, _now, _shared->localized);
    next->draw();
    retireLocal();
    _map->setAnimation(animation);
    if (_expandedActive)
        _expanded->clearStatus();
    _expandedActive = false;
    _layout = std::move(next);
    _toolbar->setSelection(HudAction::None);
    _notifications->setSelection({});
    replacement.commit();
}
void Desktop::installEffect(std::uint32_t now) {
    if (_effect == Effect::CurrentAccount) {
        if (!_finance || !_financeView || !_nextAccountSelection)
            throw std::logic_error("Finance selection is missing");
        _financeView->preflight(*_finance, _nextAccountSelection->state());
        _session->commitSecurity(*_nextAccountSelection);
        return;
    }
    if (_effect == Effect::Composer) { installComposer(); return; }
    if (_effect == Effect::Mission) {
        installMission(*_mailRequest);
        return;
    }
    if (_effect == Effect::Mail) {
        installMail(*_mailRequest);
        return;
    }
    if (_effect == Effect::Software) {
        if (!_nextSoftwareOpen) _software.reset();
        else if (!_software || !_software->visible()) {
            ButtonManager::Replacement replacement(_buttons, std::span<const std::shared_ptr<Button>>{});
            auto next = std::make_unique<SoftwareLauncher>(*_renderer, _shared->data, *_shared->content, _shared->locale,
                _shared->assets->fonts, _shared->assets->theme, _buttons, _messages, *_session, now, _shared->localized,
                ScriptCancellation{}, [this](const auto &selection) { return launchSoftware(selection, _now); });
            next->draw();
            _software = std::move(next);
            replacement.commit(ButtonManager::Replacement::Interaction::Retain);
        }
        return;
    }
    if (_effect == Effect::Layout) {
        installLayout(_nextLayoutOpen);
        return;
    }
    if (_effect == Effect::BankPage) {
        installBankPage(now);
        return;
    }
    if (_effect == Effect::CustomerBank) {
        installCustomerBank(now);
        return;
    }
    if (_effect == Effect::Bank) {
        installBank(now);
        return;
    }
    if (_effect == Effect::Local) {
        installLocal(_nextLocal);
        return;
    }
    if (_effect == Effect::Dial) {
        installDial();
        return;
    }
    if (_effect == Effect::Public || _effect == Effect::Connect) {
        if (_nextPublic == "mainframe-parent") {installHighSecurity(now,HighSecurityPage::Kind::Parent,_nextConnection.get());return;}
        if (_nextPublic == "voice-phone") { installVoicePhone(*_nextConnection); return; }
        if (_nextPublic == "connection-failed") { installConnectionFailure(); return; }
        if (_nextPublic == "protovision" || _nextPublic == "plot-personal") {
            installPasswordScreen(now, nullptr, _nextConnection.get());
            return;
        }
        if (_nextPublic=="internic-welcome" || _nextPublic=="bank-menu" || _nextPublic=="company-welcome" ||
            _nextPublic=="lan-router" || _nextPublic=="access-terminal" || _nextPublic=="fixed-notice" ||
            _nextPublic=="stock-market-welcome" || _nextPublic=="introversion" || _nextPublic=="andromeda") {
            installPublicService(now,_nextConnection.get());return;
        }
        if (_nextPublic == "userid" || _nextPublic == "test-welcome" || _nextPublic == "academic-welcome" || _nextPublic == "social-welcome" || _nextPublic=="criminal-welcome") {
            installComputer(now,_nextConnection.get(),_nextPublic != "userid" ?
                RemoteComputerPage::Entry::Welcome : RemoteComputerPage::Entry::UserId); return;
        }
        installPublic(_nextPublic, now, _nextConnection.get());
        return;
    }
    if (_effect == Effect::Remote) { installComputer(now); return; }
    if (_effect == Effect::PublicService) {installPublicService(now);return;}
    if (_effect == Effect::StockInformation) {
        installPublicService(now, nullptr, PublicServicePage::Entry::Initial);
        return;
    }
    if (_effect == Effect::RemoteLinks) {installRemoteLinks();return;}
    if (_effect == Effect::CompanyContacts) {installCompanyContacts(now);return;}
    if (_effect == Effect::CompanyPhoneAdd) {installCompanyContacts(now,_nextCompanyPhone);return;}
    if (_effect == Effect::PasswordScreen) {installPasswordScreen(now);return;}
    if (_effect == Effect::LanNodeStatus) {
        if (!_lanNavigation || !_lanNavigation->currentLan() || !_nextAuthentication || !_session->lanPasswordNode())
            throw std::logic_error("LAN node status requires its accepted password");
        _session->commitAuthentication(*_nextAuthentication);
        clearRemote();
        _service = std::move(_lanNavigation);
        _service->resumeLanAfterAuthentication();
        _buttons.resetInteraction();
        return;
    }
    if (_effect == Effect::LanAuthenticationStatus) {
        if (!_lanNavigation || !_lanNavigation->currentLan() || !_nextHighSecurity || !_session->lanAuthenticationPage())
            throw std::logic_error("LAN authentication status requires its current server");
        _session->commitHighSecurity(*_nextHighSecurity);
        clearRemote();
        _service = std::move(_lanNavigation);
        _service->resumeLanAfterAuthentication();
        _buttons.resetInteraction();
        return;
    }
    if (_effect == Effect::LanLocks) {
        if (!_service || !_nextHighSecurity || !_staged)
            throw std::logic_error("LAN lock controls require their current page");
        try {
            const auto navigation = _nextHighSecurity->lanNavigation();
            const auto *entry = _session->lanEntryNode();
            if (navigation == SessionHighSecurityChange::LanNavigation::ResetToEntry && entry && entry->kind == LanNodeKind::Modem) {
                installPasswordScreen(now, &*_nextHighSecurity);
            } else {
                if (!_messages.show(_staged->first, _staged->second, now))
                    throw std::logic_error("LAN lock command requires its confirmation dialog");
                _session->commitHighSecurity(*_nextHighSecurity);
                if (navigation == SessionHighSecurityChange::LanNavigation::ResetToEntry) _service->resetLanView();
                else if (navigation == SessionHighSecurityChange::LanNavigation::OpenView) _service->openLanView();
            }
            _messages.raise();
        } catch (...) {
            _messages.close();
            throw;
        }
        return;
    }
    if (_effect == Effect::PublicAdministration) {
        installPublicService(now,nullptr,PublicServicePage::Entry::Administration);return;
    }
    if (_effect == Effect::RemoteDenied) { _computer->invalidCredentials(now); return; }
    if (_effect == Effect::RemoteUserId) { installComputer(now); return; }
    if (_effect==Effect::HighParent) {installHighSecurity(now,HighSecurityPage::Kind::Parent);return;}
    if (_effect==Effect::Cypher) {installHighSecurity(now,HighSecurityPage::Kind::Cypher);return;}
    if (_effect==Effect::VoiceAnalysis) {installVoiceAnalysis(now);return;}
    if (_effect==Effect::AdministrationCypher) {installHighSecurity(now,HighSecurityPage::Kind::AdministrationCypher);return;}
    if (_effect==Effect::HighDenied) {
        auto status=_highSecurity->prepareStatus(_nextHighSecurity->state());
        _session->commitHighSecurity(*_nextHighSecurity);_highSecurity->publishStatus(std::move(status));return;
    }
    if (_effect == Effect::Market) { installMarket(now); return; }
    if (_effect == Effect::HardwareMarket) { installHardwareMarket(); return; }
    if (_effect == Effect::Help) { installHelp(now); return; }
    if (_effect == Effect::News) { installNews(); return; }
    if (_effect == Effect::Gateways) {
        installGateways(now);
        return;
    }
    if (_effect == Effect::Records) { installRecords(now); return; }
    if (_effect == Effect::StockQuotes) { installStockQuotes(); return; }
    if (_effect == Effect::AccountRegistration) { installAccountRegistration(); return; }
    if (_effect == Effect::Board) { installBoard(now); return; }
    if (_effect == Effect::Logs) { installLogs(now); return; }
    if (_effect == Effect::Console) { installConsole(now); return; }
    if (_effect == Effect::Files) {
        installFiles(now);
        return;
    }
    if (_effect == Effect::RemoteMenu) {
        installComputer(now);
        return;
    }
    if (_effect == Effect::Rankings) {
        installComputer(now, nullptr, RemoteComputerPage::Entry::Rankings);
        return;
    }
    if (_effect == Effect::CampaignVersions) {
        installComputer(now, nullptr, RemoteComputerPage::Entry::CampaignVersions);
        return;
    }
    if (_effect == Effect::RemoteSecurity) {
        installComputer(now, nullptr, RemoteComputerPage::Entry::Security);
        return;
    }
    if (_effect == Effect::Administration) {
        installComputer(now, nullptr, RemoteComputerPage::Entry::Administration);
        return;
    }
    if (_effect == Effect::Disconnect) {
        installDisconnection();
        return;
    }
    if (_effect == Effect::Map) {
        installMap(_nextExpanded);
        return;
    }
    if (_effect == Effect::Message) {
        if (_messageOwner == MessageOwner::Public && _public)
            _public->message(_staged->first, _staged->second, now);
        else if (_messageOwner == MessageOwner::Bank && _bank)
            _bank->showMessage(_staged->first, _staged->second, now);
        else if (_messageOwner == MessageOwner::Bank && _account)
            _account->showMessage(_staged->first, _staged->second, now);
        else if (_messageOwner == MessageOwner::PublicService && _service)
            _service->showMessage(_staged->first,_staged->second,now);
        else
            _messages.showError(_staged->first, _staged->second, now);
        return;
    }
    if (_effect == Effect::Links || _effect == Effect::LinksWithTutorial) {
        installMap(false);
        if (_effect == Effect::LinksWithTutorial)
            startTutorial(now);
        clearRemote();
        _links = std::move(_nextLinks);
        _linksView = std::move(_nextLinksView);
        if (_started)
            _links->start();
        return;
    }
    if (_effect != Effect::Gateway)
        return;
    ButtonManager::Replacement replacement(_buttons, remoteRegistrations());
    registerGateway(*_nextGateway);
    installMap(false);
    clearRemote();
    _gateway = std::move(_nextGateway);
    replacement.commit();
}
void Desktop::registerGateway(Gateway &page) {
    const auto create = [this, &page](std::string id, SDL_Rect bounds) {
        if (_buttons.get(id))
            throw std::runtime_error("Gateway control is already owned");
        auto b = _buttons.add(std::move(id), bounds);
        page.controls.push_back(b);
        return b;
    };
    const auto passive = [&create](std::string id, SDL_Rect bounds, std::string text) {
        auto b = create(std::move(id), bounds);
        b->caption = std::move(text);
        for (auto action : {PointerAction::Move, PointerAction::Down, PointerAction::Up})
            b->on(action, {});
        return b;
    };
    const bool disconnected = page.kind == "disconnected";
    if (!disconnected && !page.messageScreen)
        passive("dialogscreen", {0, 0, 0, 0}, " ");
    passive(page.messageScreen ? "messagescreen_maintitle" : disconnected ? "disconnectedscreen_maintitle" : "dialogscreen_maintitle", page.text[0].bounds,
            page.text[0].text);
    passive(page.messageScreen ? "messagescreen_subtitle" : disconnected ? "disconnectedscreen_subtitle" : "dialogscreen_subtitle", page.text[1].bounds,
            page.text[1].text);
    passive(page.messageScreen ? "messagescreen_message" : disconnected  ? "disconnectedscreen_message"
            : page.second ? "caption 0 0"
                          : "text2 0 0",
            page.text[2].bounds, page.text[2].text);
    const std::array<std::string, 2> ids =
        page.second ? std::array<std::string, 2>{"runtutorial 43 0 127.0.0.1", "dontruntutorial 0 0 127.0.0.1"}
                    : std::array<std::string, 2>{page.messageScreen ? "messagescreen_click 0 127.0.0.1" : disconnected             ? "disconnectedscreen_click 0 127.0.0.1"
                                                 : page.kind == "started" ? "okbutton 7 0 127.0.0.1"
                                                                          : "okbutton 0 0 127.0.0.1",
                                                 ""};
    for (unsigned i = 0; i < (page.second ? 2U : 1U); ++i) {
        auto b = create(ids[i], page.text[i + 3].bounds);
        b->caption = page.text[i + 3].text;
        b->tooltip = page.tips[i];
        b->on(PointerAction::Down, [this](Button &button) {
            if (live() && !_messages.visible())
                _buttons.press(_buttons.get(button.id()));
        });
        b->on(PointerAction::Move, [this](Button &button) {
            if (live() && !_messages.visible()) {
                _buttons.highlight(_buttons.get(button.id()));
                _buttons.requestTooltip(button.tooltip, _now);
            }
        });
        const std::string action = page.second ? (i ? "skip" : "tutorial") : "continue";
        b->on(PointerAction::Up, [this, action](Button &) { request("gateway", action, _now); });
    }
    if (page.lost)
        page.lost->control = passive("disconnectedscreen_loginslost", page.lost->text.bounds, page.lost->text.text);
}
void Desktop::installConnectionFailure() {
    if (!live() || !_nextConnection || !_nextGateway || !_nextGateway->messageScreen)
        throw std::logic_error("Connection failure requires its prepared result and screen");
    auto removed = remoteRegistrations();
    if (_expandedActive) {
        const auto map = _expanded->registrations();
        removed.insert(removed.end(), map.begin(), map.end());
    }
    ButtonManager::Replacement replacement(_buttons, removed);
    registerGateway(*_nextGateway);
    const auto animation = _expandedActive ? _expanded->animation() : _map->animation();
    if (_expandedActive) {
        replacement.attach(_map->registrations());
        _mapView->draw(*_map);
    }
    _session->commitConnection(_nextConnection->change);
    _header->publishLocation(std::move(_nextConnection->location));
    _map->publishConnectionCaption(std::move(_nextConnection->mapCaption));
    if (_expandedActive) { _map->setAnimation(animation); _expanded->clearStatus(); }
    _expandedActive = false;
    clearRemote();
    _gateway = std::move(_nextGateway);
    replacement.commit();
}
void Desktop::installDisconnection(const std::function<void()> &publishRemote) {
    if (!live() || !_nextDisconnect || !_nextGateway || (!_session->state()->connected && !publishRemote) ||
        _session->state()->route != _nextDisconnect->before)
        throw std::runtime_error("Disconnect source changed before publication");
    auto removed = remoteRegistrations();
    const auto map = _expandedActive ? _expanded->registrations() : std::vector<std::shared_ptr<Button>>{};
    removed.insert(removed.end(), map.begin(), map.end());
    ButtonManager::Replacement replacement(_buttons, removed);
    registerGateway(*_nextGateway);
    const auto animation = _expandedActive ? _expanded->animation() : _map->animation();
    if (_expandedActive) {
        if (publishRemote) {
            replacement.attach(_map->registrations());
            _mapView->draw(*_map);
        } else {
            replacement.attach(map);
            _expanded->prepareResume(_nextDisconnect->candidate);
        }
    }
    // Destination controls and all fallible preparation precede model/header publication.
    const auto publish = [&] {
        if (publishRemote) publishRemote();
        else _session->commitConnection(*_nextDisconnect->change);
    };
    const auto &candidate = _nextDisconnect->candidate;
    if (_memory && _session->state()->gateway.files != candidate.gateway.files)
        _memory->publishWorld(candidate, publish);
    else
        publish();
    _header->publishLocation(std::move(_nextDisconnect->location));
    _map->clearDisconnectCaption();
    if (_expandedActive) {
        _expanded->clearStatus();
        if (publishRemote) {
            _map->setAnimation(animation);
            _expandedActive = false;
        }
    }
    clearRemote();
    _gateway = std::move(_nextGateway);
    replacement.commit();
}
void Desktop::publishConsoleDisconnection(SessionConsoleChange &change) {
    try {
        const auto &after = change.state();
        auto notifications = prepareWorldPresentation(after);
        prepareDisconnect(&after, change.lostLogins());
        installDisconnection([&] { _session->commitConsole(change); });
        if (notifications) _notifications->publishChange(*notifications);
    } catch (const std::exception &error) {
        record("desktop.console", error.what());
        _consoleFailure = true;
    }
    _nextDisconnect.reset();
    _nextGateway.reset();
    _effect = Effect::None;
}
void Desktop::updateGateway(std::uint32_t now) {
    if (!_gateway || !_gateway->reveal || _navigationFailed)
        return;
    try {
        const auto update = [&](CaptionReveal &reveal, const CatalogSelection &message, RemoteText &text,
                                const std::shared_ptr<Button> &control) {
            reveal.update(now);
            if (text.text == reveal.text()) return;
            auto selected = message;
            selected.message.text = reveal.text();
            auto part = prepareRemoteText(_shared->data, _shared->assets->fonts, selected, RemoteTextStyle::Body,
                                          text.bounds, !_shared->localized && _shared->locale == "en");
            auto caption = part.text;
            text = std::move(part);
            control->caption = std::move(caption);
        };
        update(*_gateway->reveal, *_gateway->message, _gateway->text[2], _gateway->controls[2]);
        if (_gateway->lost) {
            auto &lost = *_gateway->lost;
            update(*lost.reveal, lost.message, lost.text, lost.control);
        }
    } catch (const std::exception &why) {
        navigationFailure(why, now);
    }
}
void Desktop::drawGateway(const Gateway &page) {
    const bool clipped = SDL_RenderClipEnabled(_renderer);
    SDL_Rect old{};
    check(SDL_GetRenderClipRect(_renderer, &old));
    SDL_BlendMode blend;
    check(SDL_GetRenderDrawBlendMode(_renderer, &blend));
    struct Restore {
        SDL_Renderer *r;
        bool clipped;
        SDL_Rect clip;
        SDL_BlendMode blend;
        ~Restore() {
            SDL_SetRenderClipRect(r, clipped ? &clip : nullptr);
            SDL_SetRenderDrawBlendMode(r, blend);
        }
    } restore{_renderer, clipped, old, blend};
    check(SDL_SetRenderDrawBlendMode(_renderer, SDL_BLENDMODE_NONE));

    if (page.lost) _gatewayPainter.draw(page.lost->text);
    for (unsigned i = 0; i < (page.second ? 5U : 4U); ++i) {
        const auto &part = page.text[i];
        if (i < 3) {
            _gatewayPainter.draw(part);
            continue;
        }
        const auto b = part.bounds;
        const auto button = page.controls.empty() ? std::shared_ptr<Button>{}
                                                  : page.controls[i + (page.kind == "disconnected" || page.messageScreen ? 0 : 1)];
        const auto appearance = _buttons.state(button);
        check(SDL_SetRenderClipRect(_renderer, &b));
        _gatewayBackgrounds.button(b, appearance);
        if (part.legacy) {
            const auto width = _shared->assets->fonts.get(FontRole::Small).layoutLegacy(part.text).width;
            _gatewayLegacy.drawLegacy(part.text, b.x + b.w / 2 - width / 2, b.y + b.h / 2 + 2,
                                      _shared->assets->theme.color("DefaultText").rgb());
        } else
            _gatewayPainter.draw(part);
    }
}
void Desktop::consume(std::uint32_t now) {
    if(_voiceAnalysis && _voiceAnalysis->takeAccessRequest())request("voice-analysis","access",now);
    if (_companyContacts) if (auto request = _companyContacts->takeRequest())
        this->request("company-contact", *request == CompanyContactPage::Request::Back ? "back" :
            *request == CompanyContactPage::Request::DirectorPhone ? "director" : "administrator", now);
    if (_passwordScreen) {
        if (auto error=_passwordScreen->takeError()) record("desktop.password-screen",*error);
        if (auto attempt=_passwordScreen->takeAttempt()) {
            _passwordAttempt=std::move(*attempt);
            request("password-screen","authenticate",now);
            _passwordAttempt.reset();
        }
    }
    if (_service) {
        if (auto error=_service->takeError()) record("desktop.public-service",*error);
        if (auto request = _service->takeRequest()) {
            if (*request == PublicServiceRequest::Topic)
                this->request("public-topic", std::string(_service->requestedTopic()), now);
            else this->request("public-service",
                          *request == PublicServiceRequest::About    ? "about"
                          : *request == PublicServiceRequest::Menu     ? "menu"
                          : *request == PublicServiceRequest::Browse   ? "browse"
                          : *request == PublicServiceRequest::Manage ? "manage"
                          : *request == PublicServiceRequest::StockLogin ? "stock-login"
                          : *request == PublicServiceRequest::StockRegister ? "stock-register"
                          : *request == PublicServiceRequest::StockInformation ? "stock-information"
                          : *request == PublicServiceRequest::BankOpen ? "bank-open"
                          : *request == PublicServiceRequest::Password ? "password"
                          : *request == PublicServiceRequest::Logs ? "logs"
                          : *request == PublicServiceRequest::Records ? "records"
                          : *request == PublicServiceRequest::Administration ? "administration"
                          : *request == PublicServiceRequest::LanAuthenticate ? "lan-authenticate"
                          : *request == PublicServiceRequest::LanNodePassword ? "lan-node-password"
                          : *request == PublicServiceRequest::LanEnableLocks ? "lan-enable-locks"
                          : *request == PublicServiceRequest::LanDisableLocks ? "lan-disable-locks"
                          : *request == PublicServiceRequest::LanEnableBridge ? "lan-enable-bridge"
                          : *request == PublicServiceRequest::LanDisableBridge ? "lan-disable-bridge"
                          : *request == PublicServiceRequest::OpenSimulation ? "open-simulation"
                          : *request == PublicServiceRequest::ViewPersonalMail ? "personal-mail-view"
                          : *request == PublicServiceRequest::CancelPersonalMail ? "personal-mail-cancel"
                          : *request == PublicServiceRequest::BackToPersonalMail ? "personal-mail-back"
                          : *request == PublicServiceRequest::CloseSimulation ? "close-simulation" : "unavailable",
                          now);
        }
    }
    if (_lanNavigation) {
        if (auto error = _lanNavigation->takeError()) record("desktop.lan-view", *error);
        const auto action = _lanNavigation->takeRequest();
        if (action == PublicServiceRequest::LanNodePassword)
            request("lan-view", "password", now);
        else if (action == PublicServiceRequest::LanResume) {
            clearRemote();
            _service = std::move(_lanNavigation);
            _service->resumeLan();
            _buttons.resetInteraction();
        }
    }
    if (_hardwareMarket) {
        if (auto error = _hardwareMarket->takeError()) {
            record("desktop.hardware-market", *error);
            _marketFailure = true;
        }
        if (_hardwareMarket->takeMenuRequest()) request("hardware-market", "menu", now);
    }
    if (_gateways) {
        if (auto error = _gateways->takeError()) {
            record("desktop.gateway-catalogue", *error);
            _gatewayCatalogueFailure = true;
        }
        if (_gateways->takeMenuRequest()) request("gateway-catalogue", "menu", now);
    }
    if (_help) {
        if (auto error = _help->takeError()) { record("desktop.help", *error); _helpFailure = true; }
        if (auto mail = _help->takeMailRequest()) {
            try {
                publishMail(*mail);
            } catch (const std::exception &error) {
                record("desktop.help.mail", error.what());
                _mailFailure = true;
            }
        }
        if (_help->takeMenuRequest()) request("help", "menu", now);
    }
    if (_news) {
        if (auto error = _news->takeError()) {
            record("desktop.news", *error);
            _newsFailure = true;
        }
        if (_news->takeMenuRequest()) request("news", "menu", now);
    }
    if (_board) {
        if (auto id = _board->takeAcceptRequest()) {
            _board->accept(*id, [this](SessionMissionAdmission &admission) {
                auto notifications = prepareWorldPresentation(admission.state());
                _session->commitMissionAdmission(admission);
                if (notifications) _notifications->publishChange(*notifications);
            });
        }
        if (auto id=_board->takeContactRequest()) {
            try { installContact(*id,now); }
            catch (const std::exception &error) { record("desktop.contact.start",error.what());_boardFailure=true; }
        }
        if (_board) {
            if (auto error = _board->takeError()) { record("desktop.mission-board", *error); _boardFailure = true; }
            if (_board->takeMenuRequest()) request("mission-board", "menu", now);
        }
    }
    if (_contact) {
        if (auto question=_contact->takeQuestionRequest()) answerContact(*question,now);
        if (_contact) if (auto error=_contact->takeError()) {record("desktop.contact",*error);_boardFailure=true;}
    }
    if (_criminalRecords) {
        if (auto error=_criminalRecords->takeError()) { record("desktop.criminal-records",*error); _fileFailure=true; }
        if (_criminalRecords->takeTaskRevealRequest()) _attachTaskViews=true;
        if (_criminalRecords->takeMenuRequest()) request("criminal","menu",now);
    }
    if (_records) {
        if (auto error=_records->takeError()) { record("desktop.records",*error); _fileFailure=true; }
        if (_records->takeMenuRequest()) request(_records->kind()==PersonRecordKind::Academic?"academic":"social-security","menu",now);
    }
    if (_hostRecords) {
        if (auto error=_hostRecords->takeError()) { record("desktop.host-records",*error); _fileFailure=true; }
        if (_hostRecords->takeMenuRequest()) request("host-records","menu",now);
    }
    if (_stockQuotes) {
        if (auto error = _stockQuotes->takeError()) { record("desktop.stock-market", *error); _fileFailure = true; }
        if (_stockQuotes->takeMenuRequest()) request("stock-quotes", "menu", now);
    }
    if (_registration) {
        using Request = AccountRegistrationPage::Request;
        if (const auto action = _registration->takeRequest())
            request("account-registration", *action == Request::Submit ? "submit" :
                *action == Request::Cancel ? "cancel" : "continue", now);
    }
    if (_transfer) {
        if (auto error = _transfer->takeError()) { record("desktop.bank-transfer", *error); _fileFailure = true; }
        if (_transfer->takeMenuRequest()) request("bank", "menu", now);
    }
    if (_console) {
        if (auto error=_console->takeError()) { record("desktop.console",*error); _consoleFailure=true; }
        if (auto change = _console->takeDisconnection()) publishConsoleDisconnection(*change);
        else if (auto action=_console->takeRequest())
            request(*action==ConsoleNavigation::Menu ? "console" : "map",*action==ConsoleNavigation::Menu ? "menu" : "disconnect",now);
    }
    if (_logs) {
        if (auto error = _logs->takeError()) { record("desktop.logs", *error); _logsFailure = true; }
        if (_logs->takeMenuRequest()) request(_logs->isStatement() ? "bank" : "logs", "menu", now);
    }
    if (_files) {
        if (auto error = _files->takeError()) {
            record("desktop.file-server", *error);
            _fileFailure = true;
        }
        if (_files->takeMenuRequest()) request("file-server", "menu", now);
    }
    if (_market) {
        if (auto error=_market->takeError()) {
            record("desktop.software-market",*error);
            _marketFailure=true;
        }
        if (_market->takeMenuRequest()) request("software-market","menu",now);
    }
    if (_computer) {
        if (auto error=_computer->takeError()) record("desktop.remote-computer",*error);
        if (_computer->takeUserIdRequest()) request("remote-computer","userid",now);
        if (_computer && _computer->takeMainMenuRequest()) request("remote-computer","main-menu",now);
        if (_computer) if (auto credentials=_computer->takeCredentials()) {
            _remoteCredentials=std::move(credentials);
            request("remote-computer","login",now);
            _remoteCredentials.reset();
        }
        if (_computer) if (auto operation=_computer->takeRequest()) {
            _remoteOperation=operation;
            request("remote-computer","page",now);
            _remoteOperation.reset();
        }
    }
    if (_highSecurity) if (const auto request=_highSecurity->takeRequest()) {
        constexpr std::array actions{"password","cypher","proceed","target","voice"};
        this->request("high-security",actions[static_cast<unsigned>(*request)],now);
    }
    if (_software)
        if (auto error = _software->takeError()) record("desktop.software", *error);
    if (auto e = _header->takeError())
        record("desktop.header", *e);
    if (auto e = _notifications->takeError())
        record("desktop.notifications", *e);
    if (auto e = _map->takeError())
        record("desktop.compact-map", *e);
    if (_expanded)
        if (auto e = _expanded->takeError())
            record("desktop.expanded-map", *e);
    if (_links)
        if (auto e = _links->takeError())
            record("desktop.links", *e);
    if (_header->takeLogoffRequest())
        _logoff = true;
    if (auto r = _toolbar->takeRequest()) {
        constexpr std::array names{"none", "hardware", "memory", "status", "finance", "send-mail", "software",
                                   "connection-analysis"};
        request("toolbar", names[static_cast<unsigned>(*r)], now);
    }
    if (_analysis && _analysis->takeCloseRequest()) request("connection-analysis", "close", now);
    if (auto r = _notifications->takeRequest(); r && live()) {
        const auto &state = *_session->state();
        const auto [kind, index, id] = r->entry;
        const bool current = kind == NotificationKind::Message
            ? index < state.messages.size() && state.messages[index].id == id
            : index < state.missions.size() && state.missions[index].id == id;
        if (current) {
            _mailRequest = r->entry;
            const auto action = r->close ? "close" : kind == NotificationKind::Message ? "mail" : "mission";
            request("notification", action, now);
            _mailRequest.reset();
        }
    }
    if (!_layout)
        if (auto r = _map->takeRequest())
            request("map", *r == CompactMapAction::Expand ? "expand" : "disconnect", now);
    if (_expandedActive)
        if (auto r = _expanded->takeRequest()) {
            constexpr std::array names{"close", "save", "load", "reset", "edit", "connect", "disconnect"};
            request("map", names[static_cast<unsigned>(r->action)], now);
        }
    if (_bank) {
        if (auto error = _bank->takeError())
            record("desktop.bank-menu", *error);
        if (auto action = _bank->takeRequest())
            request("bank", *action, now);
    }
    if (_account) {
        if (auto error = _account->takeError())
            record("desktop.bank-account", *error);
        if (const auto loan = _account->takeLoanRequest())
            request("bank", *loan == LoanOperation::Borrow ? "borrowing" : "repayment", now);
        else if (_account->takeMenuRequest())
            request("bank", "menu", now);
    }
    if (_finance) {
        if (auto error = _finance->takeError())
            record("desktop.finance", *error);
        if (auto action = _finance->takeRequest()) {
            if (action->action == FinanceAction::Close)
                request("finance", "close", now);
            else if (action->account) {
                const auto &current = _session->state()->account;
                const bool selected =
                    action->account->bank == current.bank && action->account->number == current.number;
                _financeRequest = std::move(action->account);
                request("finance", selected ? "account" : "select-account", now);
            }
        }
    }
    if (_layout) {
        if (auto error = _layout->takeError())
            record("desktop.gateway-layout", *error);
        if (_layout->takeCloseRequest())
            request("gateway-layout", "close", now);
    }
    if (_composer) {
        if (auto error = _composer->takeError()) record("desktop.compose", *error);
        if (!_messages.visible()) {
            if (auto draft = _composer->takeSendRequest())
                sendMail(std::move(*draft));
            else if (_composer->takeCloseRequest())
                request("composer", "close", now);
        }
    }
    if (_mail) {
        if (auto error = _mail->takeError()) record("desktop.mail", *error);
        if (!_messages.visible()) {
            if (auto reply = _mail->takeReplyRequest()) {
                _replyRequest = std::move(reply);
                request("mail", "reply", now);
                _replyRequest.reset();
            } else if (_mail->takeCloseRequest()) request("mail", "close", now);
        }
    }
    if (_mission) {
        if (auto error = _mission->takeError()) record("desktop.mission", *error);
        if (!_messages.visible()) {
            if (auto entry = _mission->takeAbandonRequest()) abandonMission(*entry);
            else if (auto reply = _mission->takeReplyRequest()) {
                _replyRequest = std::move(reply);
                request("mission", "reply", now);
                _replyRequest.reset();
            } else if (_mission->takeCloseRequest()) request("mission", "close", now);
        }
    }
    if (_status) {
        if (auto error = _status->takeError())
            record("desktop.status", *error);
        if (_status->takeCloseRequest())
            request("status", "close", now);
    }
    if (_memory) {
        if (auto error = _memory->takeError())
            record("desktop.memory", *error);
        if (_memory->takeCloseRequest())
            request("memory", "close", now);
    }
    if (_hardware) {
        if (auto error = _hardware->takeError())
            record("desktop.hardware", *error);
        if (auto action = _hardware->takeRequest())
            request("hardware", *action == HardwareAction::Close ? "close" : "layout", now);
    }
    if (_links) {
        if (auto request = _links->takeRequest())
            requestLink(std::move(*request), now);
        if (_links && _links->takeCloseRequest()) request("remote-links","close",now);
    }
    if (_public) {
        if (auto error = _public->takeError())
            record("public-server", *error);
        if (auto action = _public->takeRequest())
            request("public-server", *action, now);
    }
    if (_software) {
        _software->raise();
        if (_dialler) _dialler->raise();
        _messages.raise();
    }
}
void Desktop::event(const SDL_Event &event, std::uint32_t now) {
    if (!live())
        return;
    _now = now;
    if (_service && _service->isSimulation()) {
        _service->event(event, now);
        consume(now);
        serviceErrors(now);
        return;
    }
    if (event.type == SDL_EVENT_MOUSE_BUTTON_UP && event.button.button == SDL_BUTTON_RIGHT &&
        event.button.windowID == SDL_GetWindowID(SDL_GetRenderWindow(_renderer)) &&
        _session->state()->speed && _session->tasks()) _session->tasks()->deselect();
    const auto window = SDL_GetWindowID(SDL_GetRenderWindow(_renderer));
    const bool capturedEvent = (event.type == SDL_EVENT_MOUSE_MOTION && event.motion.windowID == window) ||
        (event.type == SDL_EVENT_MOUSE_BUTTON_UP && event.button.windowID == window && event.button.button == SDL_BUTTON_LEFT);
    if (capturedEvent && std::ranges::any_of(_tutorials, [](const auto &view) { return view->capturingPointer(); })) {
        _buttons.event(*_renderer, event, PointerRouting::TrackOnly);
        for (const auto &view : _tutorials) view->pointerEvent(event, _messages.visible());
        serviceTasks(now);
        return;
    }
    _header->setEventTime(now);
    for (const auto &view : _decyphers) view->setEventTime(now);
    for (const auto &view : _voiceAnalysers) view->setEventTime(now);
    for (const auto &view : _revelationTrackers) view->event(event);
    _notifications->setEventTime(now);
    _map->setEventTime(now);
    if (_service)
        _service->setEventTime(now);
    if (_lanNavigation)
        _lanNavigation->setEventTime(now);
    if (_expandedActive)
        _expanded->setEventTime(now);
    if (_links)
        _links->setEventTime(now);
    if (_finance)
        _finance->setEventTime(now);
    if (_hardware)
        _hardware->setEventTime(now);
    if (_status)
        _status->setEventTime(now);
    if (_mail) { _mail->setEventTime(now); _mail->event(event); }
    if (_mission) { _mission->setEventTime(now); _mission->event(event); }
    if (_software) {
        _software->setEventTime(now);
        _software->event(event, now);
    }
    if (_memory) {
        _memory->setEventTime(now);
        _memory->event(event);
    }
    if (_layout)
        _layout->setEventTime(now);
    if (_bank)
        _bank->setEventTime(now);
    if (_account)
        _account->setEventTime(now);
    if (_contact) _contact->setEventTime(now);
    for (const auto &tool : _fileTools) {
        tool->synchronize(sessionFileToolInteraction(*_session, tool->task()));
        tool->setEventTime(now);
    }
    for (const auto &tool : _fileTools)
        if (tool->event(event)) {
            serviceErrors(now);
            serviceTasks(now);
            return;
        }
    for (const auto &tool : _ipLookups)
        if (tool->event(event, now)) {
            consume(now);
            serviceErrors(now);
            serviceTasks(now);
            return;
        }
    if (_criminalRecords && _criminalRecords->event(event,now)) { consume(now); serviceTasks(now); serviceErrors(now); return; }
    if (_records && _records->event(event,now)) { consume(now); serviceErrors(now); return; }
    if (_companyContacts && _companyContacts->event(event, now)) { consume(now); serviceErrors(now); return; }
    if (_transfer && _transfer->event(event, now)) { consume(now); serviceErrors(now); return; }
    if (_console && _console->event(event,now)) { consume(now); serviceErrors(now); return; }
    if (_logs && _logs->event(event, now)) { consume(now); serviceErrors(now); return; }
    if (_files && _files->event(event, now)) {
        consume(now);
        serviceErrors(now);
        return;
    }
    if (_help && _help->event(event,now)) { consume(now); serviceErrors(now); return; }
    if (_news && _news->event(event, now)) { consume(now); serviceErrors(now); return; }
    if (_hardwareMarket && _hardwareMarket->event(event, now)) {
        consume(now);
        serviceErrors(now);
        return;
    }
    if (_gateways && _gateways->event(event, now)) {
        consume(now);
        serviceErrors(now);
        return;
    }
    if (_board && _board->event(event,now)) { consume(now); serviceErrors(now); return; }
    if (_market && _market->event(event,now)) { consume(now); serviceErrors(now); return; }
    const bool enter = event.type == SDL_EVENT_KEY_DOWN && (event.key.key == SDLK_RETURN || event.key.key == SDLK_KP_ENTER);
    if (_composer) {
        _composer->setEventTime(now);
        if (!enter && _composer->event(event)) { consume(now); serviceErrors(now); return; }
    }
    if (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_ESCAPE && _account && !_messages.visible()) {
        if (_session->state()->speed) {
            _account->escape();
            consume(now);
            serviceErrors(now);
        }
        return;
    }
    if (event.type == SDL_EVENT_KEY_DOWN && _public && (_public->about || _public->membership) && !_messages.visible() &&
        (event.key.key == SDLK_RETURN || event.key.key == SDLK_KP_ENTER)) {
        if (_session->state()->speed) {
            _public->enter(*_renderer, event, now);
            consume(now);
        }
        return;
    }
    if (event.type == SDL_EVENT_KEY_DOWN && _gateway && (_gateway->kind == "disconnected" || _gateway->messageScreen) && !_messages.visible() &&
        (event.key.key == SDLK_RETURN || event.key.key == SDLK_KP_ENTER)) {
        if (_session->state()->speed)
            request("gateway", "continue", now);
        return;
    }
    if (_computer && (_computer->isUserId() || _computer->isWelcome()) && enter && !_messages.visible()) {
        _computer->event(event,now); consume(now); serviceErrors(now); return;
    }
    if (_service && (_service->isWelcome() || _service->isTopic()) && enter && !_messages.visible()) {
        if (_session->state()->speed) {_service->event(event,now);consume(now);serviceErrors(now);}
        return;
    }
    if (_passwordScreen && _passwordScreen->event(event,now)) {
        consume(now);serviceErrors(now);serviceTasks(now);return;
    }
    if (_composer && enter && _composer->event(event)) { consume(now); serviceErrors(now); return; }
    if (_links)
        _links->event(event, now);
    else if (_computer)
        _computer->event(event,now);
    else if (_stockQuotes)
        _stockQuotes->event(event);
    else if (_registration)
        _registration->event(event);
    else if (_public && _public->registration && !_messages.visible()) {
        if (!enter || _session->state()->speed)
            _public->registration->event(event);
    }
    else
        _buttons.event(*_renderer, event);
    for (const auto &view : _tutorials) view->pointerEvent(event, _messages.visible());
    if (_composer) _composer->synchronizeInput();
    consume(now);
    serviceRevelationRelease();
    serviceErrors(now);
    serviceTasks(now);
}
void Desktop::update(std::uint32_t now) {
    if (!live())
        return;
    _now = now;
    if (_service) _service->dispatchLanRadioTimers(now);
    serviceSecurity();
    if (!live()) return;
    _toolbar->update(now, _buttonAnimations);
    const auto &published = *_session->state();
    _header->update(now, sessionHudHeader(published));
    std::optional<HudNotificationState> notifications;
    if (published.speed && !sameHudNotifications(_notifications->published(), published))
        notifications.emplace(sessionHudNotifications(published));
    _notifications->update(now, published.speed != 0, std::move(notifications), _buttonAnimations);
    if (_expandedActive)
        _expanded->update(now);
    else if (!_layout)
        _map->update(now);
    if (_software)
        _software->update(now);
    if (_finance && _session->state()->speed)
        _finance->update(now);
    if (_hardware)
        _hardware->update(now);
    if (_status)
        _status->update(now);
    if (_analysis) {
        try {
            _analysis->update(*_session, now);
        } catch (const std::exception &error) {
            _analysis.reset();
            _toolbar->setSelection(HudAction::None);
            record("desktop.connection-analysis", error.what());
        }
    }
    if (_mail)
        _mail->update(now);
    if (_mission)
        _mission->update(now);
    if (_composer)
        _composer->update(now);
    if (_memory && _session->state()->speed)
        _memory->update(now);
    if (_links && _session->state()->speed)
        _links->update(now);
    if (_public)
        _public->update(now, _buttonAnimations);
    if (_bank)
        _bank->update(now);
    if (_computer)
        _computer->update(now);
    if (_highSecurity) _highSecurity->update(now);
    if (_voiceAnalysis) _voiceAnalysis->update(now);
    if (_companyContacts) _companyContacts->update(now);
    if (_phone) _phone->update();
    if (_passwordScreen) _passwordScreen->update(now);
    if (_service) _service->update(now);
    if (_lanNavigation) _lanNavigation->update(now);
    if (_market)
        _market->update(now);
    if (_hardwareMarket)
        _hardwareMarket->update(now);
    if (_records) _records->update(now);
    if (_hostRecords) _hostRecords->update(now);
    if (_stockQuotes) _stockQuotes->update();
    if (_criminalRecords) _criminalRecords->update(now);
    if (_files) _files->update(now);
    if (_logs) _logs->update(now);
    if (_console) _console->update(now);
    if (_transfer) _transfer->update(now);
    if (_board) _board->update(now);
    if (_contact) _contact->update(now);
    if (_help) _help->update(now);
    if (_news) _news->update(now);
    if (_gateways) _gateways->update(now);
    if (_account && _session->state()->speed)
        _account->update(now);
    consume(now);
    serviceRevelationRelease();
    serviceErrors(now);
    updateDialler(now);
    updateGateway(now);
    serviceTasks(now);
    if (!live()) return;
    serviceDeferredCampaignTasks();
    if (!live()) return;
    try {
        const TaskTickCompletion afterTick = [this](const TaskRecord &task) { if (live()) serviceCampaignTask(task); };
        if (_taskClock) _session->updateTasks(_taskClock, tutorialObservation(), afterTick);
        else _session->updateTasks([this] { return _now; }, tutorialObservation(), afterTick);
    } catch (Debug::DiagnosticError &error) {
        error.report.frames.emplace_back("Desktop task update");
        error.report.log();
        if (!_taskDiagnostic) {
            const bool deletion = error.report.code.starts_with("log-deleter.");
            _taskDiagnostic = DiagnosticNotice{error.report.reference,
                deletion ? "org.hackerelite.base:log-deleter.error.title" : "org.hackerelite.base:ui.action.failed.title",
                deletion ? "log-deleter.error.body" : "ui.action.failed.body"};
        }
        _diagnosticFailure = true;
    } catch (const std::exception &error) {
        record("tasks", error.what());
        _taskFailure = true;
    }
    if (!live()) return;
    serviceTasks(now);
    if (!live()) return;
    _messages.update(now);
    _buttons.updateTooltip(now);
}
void Desktop::serviceRevelationRelease() {
    if (!live()) return;
    const auto releases = _session->takeRevelationReleases();
    if (_session->state()->obituary) return;
    for (std::size_t i = 0; i < releases; ++i) {
        try {
            _sounds.stage(PlaySound{"sounds/revelation.wav", .25f});
            _sounds.preparePublication();
            _session->startRevelationRelease(_taskClock ? _taskClock() : _now);
            _sounds.publish();
        } catch (const std::exception &error) {
            _sounds.discardStaged();
            record("desktop.revelation-release", error.what());
            break;
        }
    }
}
void Desktop::serviceDeferredCampaignTasks() {
    auto *tasks = live() ? _session->tasks() : nullptr;
    if (!tasks || _session->state()->obituary || _worldUpdates.backgroundPending() ||
        (!tasks->first("Revelation") && !tasks->first("Faith")) || !tasks->active()) return;
    for (const auto &task : tasks->snapshot()) serviceCampaignTask(task);
}
void Desktop::serviceCampaignTask(const TaskRecord &task) {
    if ((task.title != "Revelation" && task.title != "Faith") || !live() ||
        _session->state()->obituary || _worldUpdates.backgroundPending()) return;
    auto *tasks = _session->tasks();
    if (!tasks || !tasks->active()) return;
    try {
        if (task.title == "Revelation") {
            if (auto change = _session->prepareRevelationDestruction(task.handle, *_shared->content)) {
                publishGatewayDestruction(*change);
                if (live()) tasks->remove(task.handle, TaskRetirement::Finished);
            }
        } else if (const auto result = _session->applyFaithTick(task.handle)) {
            _taskSounds.emplace_back(PlaySound{"sounds/faith.wav", .25f});
            if (*result != FaithOutcome::Waiting) {
                const auto &catalogs = _shared->content->catalogs();
                const auto body = *result == FaithOutcome::Purged ? "faith.ui.purged" : "faith.ui.no-revelation";
                _messages.show(catalogs.lookup(_shared->locale, "org.hackerelite.base:faith.ui.title"),
                               catalogs.lookup(_shared->locale, std::string("org.hackerelite.base:") + body), _now);
            }
        }
    } catch (const std::exception &error) {
        record(task.title == "Faith" ? "desktop.faith" : "desktop.revelation-release", error.what());
        _taskFailure = true;
        if (tasks->active()) {
            try { tasks->remove(task.handle, TaskRetirement::Failed); }
            catch (const std::exception &cleanup) { record("tasks", cleanup.what()); }
        }
    }
}
std::optional<HudNotifications::Change> Desktop::prepareWorldPresentation(const SessionState &after) {
    const auto &before = *_session->state();
    std::optional<HudNotifications::Change> notifications;
    if (!sameHudNotifications(_notifications->published(), after)) {
        notifications.emplace(_notifications->prepareChange(sessionHudNotifications(after), _now));
        _notificationView->preflight(*notifications);
    }
    if (_finance && (before.account != after.account || before.financial != after.financial))
        _financeView->preflight(*_finance, after);
    if (_status && (before.uplinkRating != after.uplinkRating || before.neuromancerRating != after.neuromancerRating))
        _statusView->preflight(*_status, after);
    return notifications;
}
void Desktop::publishMail(PreparedSessionCommand &change) {
    auto notifications = prepareWorldPresentation(change.state());
    change.commit(*_session);
    if (notifications) _notifications->publishChange(*notifications);
}
void Desktop::abandonMission(NotificationIdentity entry) {
    if (!_mission || _mission->entry() != entry || !live() || _messages.visible()) return;
    if (!_notifications->current(entry)) { request("mission", "close", _now); return; }
    try {
        auto change = prepareSessionCommand(*_session, AbandonSessionMission{entry.id});
        const auto removed = _mission->registrations();
        ButtonManager::Replacement retirement(_buttons, removed);
        _sounds.stage(PlaySound{"sounds/close.wav", .25f});
        _sounds.preparePublication();
        publishMail(change);
        _mission.reset();
        _notifications->setSelection({});
        retirement.commit();
        _sounds.publish();
    } catch (const std::exception &error) {
        _sounds.discardStaged();
        record("desktop.mission.abandon", error.what());
        _mailFailure = true;
    }
}
void Desktop::sendMail(SessionDraft draft) {
    if (!_composer || !live() || _messages.visible()) return;
    try {
        auto change = prepareSessionCommand(*_session, SendSessionMail{std::move(draft), _shared->locale});
        const auto removed = _composer->registrations();
        ButtonManager::Replacement retirement(_buttons, removed);
        publishMail(change);
        // The accepted candidate already cleared the draft. Ordinary pane
        // retirement would store the old visible fields over that result.
        _composer.reset();
        _toolbar->setSelection(HudAction::None);
        _notifications->setSelection({});
        retirement.commit();
    } catch (const std::exception &error) {
        record("desktop.compose.send", error.what());
        _mailFailure = true;
    }
}
void Desktop::acceptWorldUpdate(WorldUpdateId id) {
    if (!_worldUpdates.reply(id, WorldUpdateDecision::Accept))
        throw std::logic_error("World update proposal is no longer current");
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
        if (const auto *after = change.preview()) {
            if (after->obituary) {
                stage = "terminal-publication";
                if (!_terminalPublication || !_shared->sessions)
                    throw std::logic_error("Terminal presenter is unavailable");
                bool accepted = false;
                _terminalPublication(*after, _now, [this, id, &accepted] {
                    auto result = _worldUpdates.acceptTerminal(id, *_shared->sessions, *_shared->content);
                    accepted = true;
                    return result;
                });
                if (!accepted)
                    throw std::logic_error("Terminal presenter did not accept the world update");
                return;
            }
            stage = "world-presentation";
            auto notifications = change.dispatchesWorld() ? prepareWorldPresentation(*after) : std::nullopt;
            for (std::uint32_t i = 0; i < change.completedMissions(); ++i)
                _sounds.stage(PlaySound{"sounds/success.wav", .25f});
            if (change.lanAlarm()) _sounds.stage(PlaySound{"sounds/siren.wav", .25f});
            _sounds.preparePublication();
            if (change.outcome() == SecurityCaughtOutcome::Disconnect) {
                stage = "disconnect-presentation";
                prepareDisconnect(after, change.lostLogins());
                stage = "disconnect-publication";
                installDisconnection([&] { acceptWorldUpdate(id); });
            } else {
                stage = "world-publication";
                const auto publish = [&] { acceptWorldUpdate(id); };
                const auto mailDeliveries = change.personalMailDeliveries();
                const auto remote = [&] {
                    const auto *beforeSite = after->connected ? _session->state()->computerAt(after->route.back()) : nullptr;
                    const auto *afterSite = beforeSite ? after->computerAt(after->route.back()) : nullptr;
                    const auto entryKind = change.revokesAuthentication()
                        ? connectedRemoteComputerKind(*_session, *after) : std::nullopt;
                    const bool reopenSignIn = (entryKind == RemoteComputerKind::CompanyInternal ||
                                               entryKind == RemoteComputerKind::FileServer) &&
                                              _session->remotePrincipal();
                    if (change.dispatchesWorld() && afterSite && afterSite->siteNotice && !beforeSite->siteNotice) {
                        ButtonManager::Replacement replacement(_buttons, remoteRegistrations());
                        auto notice = std::make_unique<PublicServicePage>(*_renderer, *_shared, _buttons, _messages,
                            *_session, *after, _now);
                        notice->draw();
                        publish();
                        clearRemote();
                        _service = std::move(notice);
                        _service->start();
                        replacement.commit();
                    } else if (entryKind == RemoteComputerKind::Mainframe) {
                        ButtonManager::Replacement replacement(_buttons, remoteRegistrations());
                        auto parent = std::make_unique<HighSecurityPage>(*_renderer, *_shared, _buttons, _messages,
                            *_session, *after, HighSecurityPage::Kind::Parent, _now,
                            static_cast<std::uint32_t>(SDL_GetTicksNS()));
                        parent->draw();
                        publish();
                        clearRemote();
                        _highSecurity = std::move(parent);
                        _highSecurity->start();
                        _attachTaskViews = true;
                        replacement.commit();
                    } else if (reopenSignIn || (change.dispatchesWorld() && _computer && _computer->isMainMenu() &&
                               after->campaignVersionReportEntries() != _session->state()->campaignVersionReportEntries() &&
                               destination() == "internal-services" && _session->remotePrincipal())) {
                        ButtonManager::Replacement replacement(_buttons, remoteRegistrations());
                        auto access = reopenSignIn ? std::nullopt
                            : std::optional{remoteMenuAccess(RemoteComputerPage::Entry::UserId, after)};
                        auto menu = std::make_unique<RemoteComputerPage>(*_renderer, *_shared, _buttons, _messages,
                            *_session, *after, _now, std::move(access));
                        menu->draw();
                        publish();
                        clearRemote();
                        _computer = std::move(menu);
                        _computer->start();
                        replacement.commit();
                    } else if (_service && _service->isPersonalMail() && !mailDeliveries.empty())
                        _service->publishPersonalMail(*after, mailDeliveries, publish);
                    else if (change.dispatchesWorld() && _board) _board->publishWorld(*after, publish);
                    else if (change.dispatchesWorld() && _files) _files->publishWorld(*after, publish);
                    else if (change.dispatchesWorld() && _logs) _logs->publishWorld(*after, publish);
                    else publish();
                };
                if (change.dispatchesWorld() && _memory && _session->state()->gateway.files != after->gateway.files)
                    _memory->publishWorld(*after, remote);
                else remote();
            }
            if (notifications) _notifications->publishChange(*notifications);
            _sounds.publish();
        } else {
            stage = "world-publication";
            acceptWorldUpdate(id);
        }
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
    _nextDisconnect.reset();
    _nextGateway.reset();
    _effect = Effect::None;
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
void Desktop::serviceErrors(std::uint32_t now) {
    if (!live() || _messages.visible())
        return;
    const bool diagnostic = !_saveFailure && !_clockFailure && _taskDiagnostic.has_value();
    const char *key = _saveFailure    ? "desktop.logoff.failed"
                      : _clockFailure ? "desktop.clock.failed"
                      : diagnostic ? _taskDiagnostic->body
                      : (_taskFailure || _marketFailure || _fileFailure || _logsFailure || _consoleFailure || _boardFailure || _helpFailure ||
                         _newsFailure || _mailFailure || _gatewayCatalogueFailure)
                          ? "ui.action.failed.body"
                          : nullptr;
    if (!key)
        return;
    const auto &catalogs = _shared->content->catalogs();
    const auto title = catalogs.lookup(_shared->locale, diagnostic ? _taskDiagnostic->title :
                                                                     "org.hackerelite.base:ui.action.failed.title");
    const auto body = catalogs.lookup(_shared->locale, std::string("org.hackerelite.base:") + key);
    const auto reference = _saveFailure ? *_saveFailure : diagnostic ? _taskDiagnostic->reference : 0;
    if (reference) _messages.showDiagnostic(title, body, Debug::errorReferenceText(reference), now);
    else _messages.showError(title, body, now);
    if (_saveFailure)
        _saveFailure.reset();
    else if (_clockFailure)
        _clockFailure = false;
    else if (diagnostic) _taskDiagnostic.reset();
    else if (_marketFailure) _marketFailure = false;
    else if (_fileFailure) _fileFailure = false;
    else if (_logsFailure) _logsFailure = false;
    else if (_consoleFailure) _consoleFailure = false;
    else if (_boardFailure) _boardFailure = false;
    else if (_helpFailure) _helpFailure = false;
    else if (_newsFailure) _newsFailure = false;
    else if (_gatewayCatalogueFailure)
        _gatewayCatalogueFailure = false;
    else if (_mailFailure)
        _mailFailure = false;
    else _taskFailure = false;
}
bool Desktop::takeLogoffRequest() {
    const auto value = std::exchange(_logoff, false);
    return value && live();
}
std::optional<std::string> Desktop::takeError() { return std::exchange(_error, {}); }
bool Desktop::takeDiagnosticFailure() { return std::exchange(_diagnosticFailure, false); }
std::vector<SoundCommand> Desktop::takeSoundCommands() {
    auto result = _sounds.take();
    result.insert(result.end(), std::make_move_iterator(_taskSounds.begin()),
                  std::make_move_iterator(_taskSounds.end()));
    _taskSounds.clear();
    if (_phone) {
        auto commands = _phone->takeSoundCommands();
        result.insert(result.end(), std::make_move_iterator(commands.begin()), std::make_move_iterator(commands.end()));
    }
    if (_market) {
        auto commands=_market->takeSoundCommands();
        result.insert(result.end(),std::make_move_iterator(commands.begin()),std::make_move_iterator(commands.end()));
    }
    if (_notifications && live()) {
        auto commands = _notifications->takeSoundCommands();
        result.insert(result.end(), std::make_move_iterator(commands.begin()), std::make_move_iterator(commands.end()));
    }
    if (_software) {
        auto commands = _software->takeSoundCommands();
        result.insert(result.end(), std::make_move_iterator(commands.begin()), std::make_move_iterator(commands.end()));
    }
    if (_expanded && !_layout) {
        auto map = _expanded->takeSoundCommands();
        result.insert(result.end(), std::make_move_iterator(map.begin()), std::make_move_iterator(map.end()));
    }
    if (_dialler) {
        auto commands = _dialler->takeSoundCommands();
        result.insert(result.end(), std::make_move_iterator(commands.begin()), std::make_move_iterator(commands.end()));
    }
    return live() ? std::move(result) : std::vector<SoundCommand>{};
}
bool Desktop::needsRedrawOnTimeout() const {
    return !live() || _session->state()->connected || _hardware || _status || !_taskViewOrder.empty() || animating();
}
bool Desktop::animating() const {
    return live() &&
           (_session->state()->speed || _worldUpdates.backgroundPending() || _cpu->animating() ||
            std::ranges::any_of(_fileTools, [](const auto &view) { return view->animating(); }) ||
            std::ranges::any_of(_voiceAnalysers, [](const auto &view) { return view->animating(); }) ||
            std::ranges::any_of(_ipLookups, [](const auto &view) { return view->animating(); }) ||
            std::ranges::any_of(_traceTrackers, [](const auto &view) { return view->animating(); }) ||
            std::ranges::any_of(_progressTools, [](const auto &view) { return view->animating(); }) ||
            std::ranges::any_of(_decyphers, [](const auto &view) { return view->animating(); }) ||
            std::ranges::any_of(_tutorials, [](const auto &view) { return view->animating(); }) ||
            (_expandedActive && _expanded->animating()) || (_composer && _composer->animating()) ||
            (_mail && _mail->animating()) || (_mission && _mission->animating()) ||
            (_software && _software->animating()) || (_analysis && _analysis->animating()) || _toolbar->animating() || _notifications->animating() ||
            (_public && _public->animating()) || (_bank && _bank->animating()) ||
            (_computer && _computer->animating()) || (_highSecurity && _highSecurity->animating()) || (_market && _market->animating()) ||
            (_hardwareMarket && _hardwareMarket->animating()) || (_stockQuotes && _stockQuotes->animating()) ||
            (_registration && _registration->animating()) ||
            (_phone && _phone->animating()) || (_voiceAnalysis && _voiceAnalysis->animating()) || (_passwordScreen && _passwordScreen->animating()) || (_service && _service->animating()) || (_criminalRecords && _criminalRecords->animating()) ||
            (_lanNavigation && _lanNavigation->animating()) ||
            (_console && _console->animating()) || (_board && _board->animating()) || (_contact && _contact->animating()) || (_help && _help->animating()) ||
            (_news && _news->animating()) || (_records && _records->animating()) || (_transfer && _transfer->animating()) || (_gateways && _gateways->animating()) ||
            (_gateway && ((_gateway->reveal && _gateway->reveal->active()) ||
                          (_gateway->lost && _gateway->lost->reveal->active()))) || (_links && _links->animating()) ||
            _messages.animating() || _buttons.tooltipAnimating());
}
void Desktop::draw() {
    if (_started && !live())
        return;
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
    std::vector<SDL_Rect> flashBounds;
    for (const auto &tutorial : _tutorials) tutorial->appendHintBounds(flashBounds);
    _buttonFlash.draw(*_renderer, flashBounds, _now);
    if (!_layout)
        _mapView->draw(*_map);
    _toolbarView->draw(*_toolbar);
    _headerView->draw(*_header);
    _cpuView->draw(*_cpu);
    _quicksaves.draw();
    _notificationView->draw(*_notifications);
    if (_links)
        _linksView->draw(*_links);
    else if (_gateway)
        drawGateway(*_gateway);
    else if (_public)
        _public->draw();
    else if (_computer)
        _computer->draw();
    else if (_highSecurity) _highSecurity->draw();
    else if (_voiceAnalysis) _voiceAnalysis->draw();
    else if (_companyContacts) _companyContacts->draw();
    else if (_phone) _phone->draw();
    else if (_passwordScreen) _passwordScreen->draw();
    else if (_service && !_service->isSimulation())
        _service->draw();
    else if (_help)
        _help->draw();
    else if (_news)
        _news->draw();
    else if (_gateways)
        _gateways->draw();
    else if (_hardwareMarket)
        _hardwareMarket->draw();
    else if (_board)
        _board->draw();
    else if (_contact)
        _contact->draw();
    else if (_market)
        _market->draw();
    else if (_criminalRecords) _criminalRecords->draw();
    else if (_records) _records->draw();
    else if (_hostRecords) _hostRecords->draw();
    else if (_stockQuotes) _stockQuotes->draw();
    else if (_registration) _registration->draw();
    else if (_files) _files->draw();
    else if (_logs) _logs->draw();
    else if (_console) _console->draw();
    else if (_transfer) _transfer->draw();
    else if (_bank)
        _bankView->draw(*_bank);
    else if (_account)
        _accountView->draw(*_account);
    if (_lanNavigation) _lanNavigation->draw();
    if (_lanViewToggle) {
        const auto state = _buttons.state(_buttons.get("hud_lanview"));
        _gatewayBackgrounds.button(_lanViewToggle->bounds,
            _session->lanPursuit().hudHighlighted && state == ButtonState::Normal ? ButtonState::Highlighted : state);
        _gatewayPainter.draw(*_lanViewToggle);
    }
    if (_expandedActive)
        _expanded->draw();
    if (_finance)
        _financeView->draw(*_finance);
    if (_hardware)
        _hardwareView->draw(*_hardware);
    if (_analysis)
        _analysis->draw();
    if (_status)
        _statusView->draw(*_status);
    if (_memory)
        _memory->draw();
    if (_mail)
        _mail->draw();
    if (_mission)
        _mission->draw();
    if (_composer)
        _composer->draw();
    if (_layout)
        _layout->draw();
    if (_software)
        _software->draw();
    if (_dialler)
        _dialler->draw();
    for (const auto task : _taskViewOrder) {
        for (const auto &tool : _fileTools)
            if (tool->task() == task) tool->draw();
        for (const auto &tool : _voiceAnalysers)
            if (tool->task() == task) tool->draw();
        for (const auto &tool : _ipLookups)
            if (tool->task() == task) tool->draw();
        for (const auto &tool : _agentDirectories)
            if (tool->task() == task) tool->draw();
        for (const auto &tool : _revelationTrackers)
            if (tool->task() == task) tool->draw();
        for (const auto &tool : _traceTrackers)
            if (tool->task() == task) tool->draw();
        for (const auto &tool : _gatewayDevices)
            if (tool->task() == task) tool->draw();
        for (const auto &tool : _securityBypasses)
            if (tool->task() == task) tool->draw();
        for (const auto &tool : _decyphers)
            if (tool->task() == task) tool->draw();
        for (const auto &tool : _progressTools)
            if (tool->task() == task) tool->draw();
        for (const auto &tool : _passwordBreakers)
            if (tool->task() == task) tool->draw();
        for (const auto &tutorial : _tutorials)
            if (tutorial->task() == task) tutorial->draw();
    }
    if (_service && _service->isSimulation()) _service->draw();
    _tooltips.draw(_buttons);
    _messageView.draw(_messages);
}
TutorialObservation Desktop::tutorialObservation() const {
    const auto pane = _hardware   ? TutorialPane::Hardware
                      : _memory   ? TutorialPane::Memory
                      : _status   ? TutorialPane::Status
                      : _finance  ? TutorialPane::Finance
                      : _mail     ? TutorialPane::Mail
                      : _mission  ? TutorialPane::Mission
                      : _composer ? TutorialPane::Composer
                                  : TutorialPane::None;
    const auto helpPage = !_help                                  ? TutorialRemotePage::None
                          : _help->kind() == HelpPage::Kind::Root ? TutorialRemotePage::HelpRoot
                          : _help->kind() == HelpPage::Kind::Menu ? TutorialRemotePage::HelpMenu
                                                                  : TutorialRemotePage::HelpDocument;
    const auto page = _computer                        ? (_computer->isWelcome()  ? TutorialRemotePage::Welcome
                                                          : _computer->isUserId() ? TutorialRemotePage::UserId
                                                                                  : TutorialRemotePage::MainMenu)
                      : _market                        ? TutorialRemotePage::SoftwareSales
                      : _files                         ? TutorialRemotePage::FileServer
                      : _board                         ? TutorialRemotePage::MissionBoard
                      : _help                          ? helpPage
                      : _gateways                      ? TutorialRemotePage::GatewayCatalogue
                      : (_public || _bank || _account || _logs || _hostRecords || _stockQuotes || _registration || _transfer || _passwordScreen) ? TutorialRemotePage::Other
                                                       : TutorialRemotePage::None;
    const auto attachment = _composer ? _composer->draft().attachment : std::nullopt;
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
    installTask(_session->startTutorial(*_shared->content, _shared->locale), now);
}
bool Desktop::launchSoftware(const SoftwareLauncher::Selection &selection, std::uint32_t now) {
    if (!live())
        throw std::runtime_error("Software launch requires a live Desktop");
    try {
        const bool revelation = selection.title == "Revelation";
        if (revelation) _sounds.stage(PlaySound{"sounds/revelation.wav", .25f});
        _sounds.stage(PlaySound{"sounds/runsoftware.wav", 1});
        _sounds.preparePublication();
        if ((selection.title == "File_Copier" || selection.title == "Voice_Analyser") &&
            !_session->state()->gateway.snapshot && _gatewayDefinitions.entries().empty())
            _gatewayDefinitions.load(*_shared->resources);
        const auto launchTime = revelation ? std::optional(_taskClock ? _taskClock() : now) : std::nullopt;
        const auto handle = _session->runInstalledSoftware(selection.title, selection.version, *_shared->content,
                                                           _shared->locale, &_gatewayDefinitions, launchTime);
        if (!handle) {
            _sounds.discardStaged();
            return false;
        }
        installTask(*handle, now);
        if (_session->securityBypass(*handle)) _session->tasks()->select(*handle);
        _sounds.publish();
        return true;
    } catch (...) {
        _sounds.discardStaged();
        throw;
    }
}
void Desktop::installTask(TaskHandle handle, std::uint32_t now) {
    auto &tasks = *_session->tasks();
    const auto audioSize = _taskSounds.size();
    try {
        if (auto fileTool = sessionFileTool(*_session, handle))
            presentFileTool(std::move(*fileTool), now);
        else if (_session->voiceAnalyser(handle)) presentVoiceAnalyser(handle, now);
        else if (_session->ipLookup(handle)) presentIpLookup(handle, now);
        else if (_session->agentDirectory(handle)) presentAgentDirectory(handle);
        else if (_session->revelationTracker(handle)) presentRevelationTracker(handle, now);
        else if (_session->traceTracker(handle)) presentTraceTracker(handle, now);
        else if (_session->gatewayDevice(handle)) presentGatewayDevice(handle);
        else if (_session->securityBypass(handle)) presentSecurityBypass(handle);
        else if (_session->securityDisable(handle) || _session->lanDiscovery(handle)) presentProgressTool(handle, now);
        else if (_session->decypher(handle)) presentDecypher(handle, now);
        else if (_session->passwordBreaker(handle)) presentPasswordBreaker(handle);
        else if (_session->tutorial(handle)) presentTutorial(handle, now, {});
        _cpu->synchronize(tasks.snapshot(), now);
        if (_session->agentDirectory(handle)) _session->openAgentDirectory(handle, *_shared->content);
    } catch (...) {
        _taskSounds.resize(audioSize);
        std::erase(_taskViewOrder, handle);
        std::erase_if(_fileTools, [&](const auto &view) { return view->task() == handle; });
        std::erase_if(_voiceAnalysers, [&](const auto &view) { return view->task() == handle; });
        std::erase_if(_traceTrackers, [&](const auto &view) { return view->task() == handle; });
        std::erase_if(_gatewayDevices, [&](const auto &view) { return view->task() == handle; });
        std::erase_if(_securityBypasses, [&](const auto &view) { return view->task() == handle; });
        std::erase_if(_ipLookups, [&](const auto &view) { return view->task() == handle; });
        std::erase_if(_agentDirectories, [&](const auto &view) { return view->task() == handle; });
        std::erase_if(_revelationTrackers, [&](const auto &view) { return view->task() == handle; });
        std::erase_if(_progressTools, [&](const auto &view) { return view->task() == handle; });
        std::erase_if(_decyphers, [&](const auto &view) { return view->task() == handle; });
        std::erase_if(_passwordBreakers, [&](const auto &view) { return view->task() == handle; });
        std::erase_if(_tutorials, [&](const auto &view) { return view->task() == handle; });
        if (tasks.active()) {
            try {
                tasks.remove(handle, TaskRetirement::Failed);
                _cpu->synchronize(tasks.snapshot(), now);
            }
            catch (const std::exception &cleanup) { record("tasks", cleanup.what()); }
        }
        throw;
    }
}
void Desktop::presentPasswordBreaker(TaskHandle task) {
    _passwordBreakers.push_back(std::make_unique<PasswordBreakerWindow>(
        *_renderer, _shared->data, *_shared->content, _shared->locale, _shared->assets->fonts, _shared->assets->theme,
        *_shared->resources, _buttons, *_session, task, _taskSounds, _shared->localized));
    _taskViewOrder.push_back(task);
}
void Desktop::presentFileTool(FileToolState state, std::uint32_t now) {
    FileToolWindowOptions options;
    options.execute = [this](FileToolCommand command) {
        if (!live()) throw std::logic_error("File tool command requires a live Desktop");
        prepareSessionCommand(*_session, std::move(command)).commit(*_session);
    };
    options.messages = &_messages;
    options.theme = &_shared->assets->theme;
    if (state.kind == FileToolKind::Decrypter || state.kind == FileToolKind::Defrag) {
        options.publishFileBank = [this](std::optional<std::string_view> address, const FileBank &preview,
                                         const std::function<void()> &publish) {
            if (!live()) throw std::logic_error("File mutation requires a live Desktop");
            if (!address && _memory) _memory->publishFileBank(preview, publish);
            else if (address && _files) _files->publishFileBank(*address, preview, publish);
            else publish();
        };
    } else if (state.kind != FileToolKind::Copier) {
        options.publishWorld = [this](const SessionState &preview, const std::function<void()> &publish) {
            if (!live()) throw std::logic_error("File mutation requires a live Desktop");
            const auto remote = [&] {
                if (_files) _files->publishWorld(preview, publish);
                else if (_logs) _logs->publishWorld(preview, publish);
                else publish();
            };
            if (_memory) _memory->publishWorld(preview, remote);
            else remote();
        };
    }
    auto window = std::make_unique<FileToolWindow>(
        *_renderer, _shared->data, *_shared->content, _shared->locale, _shared->assets->fonts, *_shared->resources,
        _buttons, state, now, _shared->localized, std::move(options));
    attachFileToolPresentation(*_session, state, window->presentation());
    _fileTools.push_back(std::move(window));
    _taskViewOrder.push_back(state.interaction.identity.task);
}
void Desktop::presentDecypher(TaskHandle task, std::uint32_t now) {
    _decyphers.push_back(std::make_unique<DecypherWindow>(
        *_renderer, _shared->data, *_shared->content, _shared->locale, _shared->assets->fonts,
        *_shared->resources, _buttons, *_session, task, now, _shared->localized, [this] {
            const auto *page = currentCypher();
            return page ? page->decypherGrid() : nullptr;
        }));
    _taskViewOrder.push_back(task);
}
void Desktop::presentProgressTool(TaskHandle task, std::uint32_t now) {
    _progressTools.push_back(std::make_unique<ProgressToolWindow>(
        *_renderer, _shared->data, *_shared->content, _shared->locale, _shared->assets->fonts, *_shared->resources,
        _buttons, *_session, task, now, _shared->localized,
        [this](const SessionState &preview, const std::function<void()> &publish) {
            if (!live()) throw std::logic_error("Security publication requires a live Desktop");
            if (_files) _files->publishWorld(preview, publish); else publish();
        }, &_taskSounds));
    _taskViewOrder.push_back(task);
}
void Desktop::presentVoiceAnalyser(TaskHandle task, std::uint32_t now) {
    _voiceAnalysers.push_back(std::make_unique<VoiceAnalyserWindow>(
        *_renderer, _shared->data, *_shared->content, _shared->locale, _shared->assets->fonts, _shared->assets->theme,
        *_shared->resources, _buttons, *_session, task, _taskSounds, now, _shared->localized,
        [this] { return _phone ? _phone->observation() : std::nullopt; }, VoiceAnalyserClock{},
        [this](VoicePlaybackAction action,std::string_view name)->std::unique_ptr<VoiceAnalyserCommit>{
            return _voiceAnalysis && _voiceAnalysis->current() ? _voiceAnalysis->preparePlayback(action,name) : nullptr;
        }));
    _taskViewOrder.push_back(task);
}
void Desktop::presentIpLookup(TaskHandle task, std::uint32_t now) {
    const auto publish = [this](const SessionState &preview, const std::function<void()> &commit) {
        if (!live())
            throw std::logic_error("IP Lookup requires a live Desktop");
        if (preview.messages != _session->state()->messages) {
            auto notifications = prepareWorldPresentation(preview);
            commit();
            if (notifications) _notifications->publishChange(*notifications);
            return;
        }
        if (!_links || _links->source()!=Links::Source::Saved || _session->state()->links == preview.links) {
            commit();
            return;
        }
        ButtonManager::Replacement replacement(_buttons, _links->registrations());
        auto next = std::make_unique<Links>(
            *_renderer, _shared->assets->theme, _shared->data, *_shared->content, _shared->locale,
            _shared->assets->fonts, _buttons, _messages, *_session, preview, *_shared->resources, 768,
            _shared->localized);
        auto view = std::make_unique<LinksView>(*_renderer, _shared->assets->fonts, _shared->assets->theme, *next);
        view->draw(*next);
        commit();
        _links = std::move(next);
        _linksView = std::move(view);
        _links->start();
        replacement.commit(ButtonManager::Replacement::Interaction::Retain);
    };
    _ipLookups.push_back(std::make_unique<IpLookupWindow>(
        *_renderer, _shared->data, *_shared->content, _shared->locale, _shared->assets->fonts,
        _shared->assets->theme, *_shared->resources, _buttons, _messages, *_session, task, now,
        _shared->localized, publish));
    _taskViewOrder.push_back(task);
}
void Desktop::presentAgentDirectory(TaskHandle task) {
    _agentDirectories.push_back(std::make_unique<AgentDirectoryWindow>(
        *_renderer, _shared->data, _shared->content->catalogs(), _shared->locale, _shared->assets->fonts,
        _shared->assets->theme, _buttons, _messages, *_session, task, _shared->localized));
    _taskViewOrder.push_back(task);
}
void Desktop::presentRevelationTracker(TaskHandle task, std::uint32_t now) {
    if (!_shared->resources) throw std::logic_error("Revelation Tracker requires a live task and resources");
    _revelationTrackers.push_back(std::make_unique<RevelationTrackerWindow>(
        *_renderer, _shared->data, _shared->content->catalogs(), _shared->locale, _shared->assets->fonts,
        _shared->assets->theme, *_shared->resources, _buttons, _messages, *_session, task, now, _shared->localized));
    _taskViewOrder.push_back(task);
}
void Desktop::presentTraceTracker(TaskHandle task, std::uint32_t now) {
    _traceTrackers.push_back(std::make_unique<TraceTrackerWindow>(
        *_renderer, _shared->data, *_shared->content, _shared->locale, _shared->assets->fonts, *_shared->resources,
        _buttons, *_session, task, _taskSounds, now, _shared->localized,
        _taskClock ? _taskClock : TaskClock([this] { return _now; })));
    _taskViewOrder.push_back(task);
}
void Desktop::presentSecurityBypass(TaskHandle task) {
    if (!_shared->resources) throw std::logic_error("Security bypass needs mounted graphics");
    _securityBypasses.push_back(std::make_unique<SecurityBypassWindow>(
        *_renderer, *_shared->resources, _shared->content->catalogs(), _shared->locale, _buttons, _messages,
        *_session, task));
    _taskViewOrder.push_back(task);
}
void Desktop::presentGatewayDevice(TaskHandle task) {
    _gatewayDevices.push_back(std::make_unique<GatewayDeviceWindow>(
        *_renderer, _shared->data, _shared->content->catalogs(), _shared->locale, _shared->assets->fonts,
        _shared->assets->theme, _buttons, _messages, *_session, task, _shared->localized));
    _taskViewOrder.push_back(task);
}
void Desktop::presentTutorial(TaskHandle handle, std::uint32_t now, std::optional<TutorialObservation> recreate) {
    _tutorials.push_back(std::make_unique<TutorialDaemon>(*_renderer, _shared->data, *_shared->content, _shared->locale,
        _shared->assets->fonts, _shared->assets->theme, *_shared->resources, _buttons, *_session, handle, now,
        _shared->localized, recreate));
    _taskViewOrder.push_back(handle);
}
void Desktop::raiseTask(TaskHandle task) {
    const auto found = std::ranges::find(_taskViewOrder, task);
    if (found != _taskViewOrder.end()) std::rotate(found, found + 1, _taskViewOrder.end());
}
void Desktop::showTask(TaskHandle handle, std::uint32_t now) {
    if (auto fileTool = sessionFileTool(*_session, handle)) {
        if (std::ranges::none_of(_fileTools, [&](const auto &view) { return view->task() == handle; })) {
            try {
                presentFileTool(std::move(*fileTool), now);
            } catch (const std::exception &error) {
                record("file-tool", error.what());
                _taskFailure = true;
            }
        }
        return;
    }
    if (_session->tasks()->active() && _session->decypher(handle)) {
        if (std::ranges::none_of(_decyphers, [&](const auto &view) { return view->task() == handle; })) {
            try { presentDecypher(handle, now); }
            catch (const std::exception &error) { record("decypher", error.what()); _taskFailure = true; }
        }
        return;
    }
    if (_session->tasks()->active() && (_session->securityDisable(handle) || _session->lanDiscovery(handle))) {
        if (std::ranges::none_of(_progressTools, [&](const auto &view) { return view->task() == handle; })) {
            try { presentProgressTool(handle, now); }
            catch (const std::exception &error) { record("security-disable", error.what()); _taskFailure = true; }
        }
        return;
    }
    if (_session->tasks()->active() && _session->securityBypass(handle)) {
        if (std::ranges::none_of(_securityBypasses, [&](const auto &view) { return view->task() == handle; })) {
            try { presentSecurityBypass(handle); }
            catch (const std::exception &error) { record("security-bypass", error.what()); _taskFailure = true; }
        } else raiseTask(handle);
        return;
    }
    if (_session->tasks()->active() && _session->voiceAnalyser(handle)) {
        if (std::ranges::none_of(_voiceAnalysers, [&](const auto &view) { return view->task() == handle; })) {
            try { presentVoiceAnalyser(handle, now); }
            catch (const std::exception &error) { record("voice-analyser", error.what()); _taskFailure = true; }
        } else raiseTask(handle);
        return;
    }
    if (_session->tasks()->active() && _session->revelationTracker(handle)) {
        if (std::ranges::none_of(_revelationTrackers, [&](const auto &view) { return view->task() == handle; })) {
            try { presentRevelationTracker(handle, now); }
            catch (const std::exception &error) { record("revelation-tracker", error.what()); _taskFailure = true; }
        } else raiseTask(handle);
        return;
    }
    if (_session->tasks()->active() && _session->agentDirectory(handle)) {
        if (std::ranges::none_of(_agentDirectories, [&](const auto &view) { return view->task() == handle; })) {
            try { presentAgentDirectory(handle); }
            catch (const std::exception &error) { record("agent-directory", error.what()); _taskFailure = true; }
        } else raiseTask(handle);
        return;
    }
    if (_session->tasks()->active() && _session->ipLookup(handle)) {
        if (std::ranges::none_of(_ipLookups, [&](const auto &view) { return view->task() == handle; })) {
            try { presentIpLookup(handle, now); }
            catch (const std::exception &error) { record("ip-lookup", error.what()); _taskFailure = true; }
        } else raiseTask(handle);
        return;
    }
    if (_session->tasks()->active() && _session->gatewayDevice(handle)) {
        try {
            if (std::ranges::none_of(_gatewayDevices, [&](const auto &view) { return view->task() == handle; }))
                presentGatewayDevice(handle);
            else
                raiseTask(handle);
        } catch (const std::exception &error) {
            record("gateway.device", error.what());
            _taskFailure = true;
        }
        return;
    }
    if (_session->tasks()->active() && _session->traceTracker(handle)) {
        if (std::ranges::none_of(_traceTrackers, [&](const auto &view) { return view->task() == handle; })) {
            try {
                presentTraceTracker(handle, now);
            } catch (const std::exception &error) {
                record("trace-tracker", error.what());
                _taskFailure = true;
            }
        }
        return;
    }
    if (_session->tasks()->active() && _session->passwordBreaker(handle)) {
        if (std::ranges::none_of(_passwordBreakers, [&](const auto &view) { return view->task() == handle; })) {
            try {
                presentPasswordBreaker(handle);
            } catch (const std::exception &error) {
                record("password-breaker", error.what());
                _taskFailure = true;
            }
        }
        return;
    }
    if (!_session->tasks()->active() || !_session->tutorial(handle) ||
        std::ranges::any_of(_tutorials, [&](const auto &view) { return view->task() == handle; }))
        return;
    try {
        presentTutorial(handle, now, tutorialObservation());
    } catch (const std::exception &error) {
        record("tutorial", error.what());
        _taskFailure = true;
    }
}
void Desktop::publishGatewayDestruction(SessionSecurityChange &change) {
    if (_gatewayLossPublication) {
        if (!_shared->sessions)
            throw std::logic_error("Gateway loss requires session storage");
        bool accepted = false;
        _gatewayLossPublication(change.state(), _now, [&] {
            auto result = _session->completeGatewayLoss(change, *_shared->sessions, *_shared->content);
            accepted = true;
            return result;
        });
        if (!accepted)
            throw std::logic_error("Gateway loss presenter did not accept the replacement");
        return;
    }
    const auto reset = [&] {
        _nextDisconnect.reset();
        _nextGateway.reset();
        _effect = Effect::None;
    };
    try {
        const auto &after = change.state();
        const auto commit = [&] {
            prepareDisconnect(&after, change.lostLogins());
            installDisconnection([&] { _session->commitSecurity(change); });
        };
        if (_memory) _memory->publishWorld(after, commit);
        else commit();
        _layout.reset();
        _software.reset();
        if (_analysis || _hardware) installLocal("none");
        _toolbar->removeConnectionAnalysis();
        _buttons.remove(_buttons.get("hud_lanview"));
        _lanViewToggle.reset();
    } catch (...) {
        reset();
        throw;
    }
    reset();
}
void Desktop::serviceGatewayDevices() {
    for (const auto &view : _gatewayDevices) {
        if (!view->active()) continue;
        try {
            view->update(_now);
            if (_messages.visible()) continue;
            const auto request = view->takeRequest(!_worldUpdates.backgroundPending());
            if (!request) continue;
            if (*request == GatewayDeviceWindow::Request::Confirm && !view->dismissed()) {
                if (!view->armed()) {
                    view->arm(_now);
                    continue;
                }
                auto change = _session->prepareGatewayDestruction(view->task(), *_shared->content);
                if (!change) {
                    view->showMissingDevice(_now);
                    continue;
                }
                publishGatewayDestruction(*change);
                if (!live()) return;
            }
            _session->tasks()->remove(view->task(), TaskRetirement::Closed);
        } catch (const std::exception &error) {
            record("gateway.device", error.what());
            _taskFailure = true;
        }
    }
    std::erase_if(_gatewayDevices, [](const auto &view) { return !view->active(); });
}
void Desktop::serviceSecurityBypasses(std::uint32_t now) {
    if (!_session->tasks()) return;
    if (_analysis) {
        if (const auto target = _analysis->takeTargetRequest(); target && !_messages.visible()) {
            const auto selected = _session->tasks()->selected();
            if (_session->securityBypass(selected)) {
                try {
                    if (_session->targetSecurityBypass(selected, target->endpoint, target->ordinal)) {
                        for (const auto &view : _securityBypasses)
                            if (view->task() == selected) view->anchor(target->bounds, now);
                    }
                } catch (const std::exception &error) {
                    record("security-bypass.target", error.what());
                    _taskFailure = true;
                    _session->tasks()->deselect();
                }
            } else if (selected && _session->tasks()->active()) {
                _session->tasks()->completeTarget(selected);
            }
        }
    }
    for (const auto &view : _securityBypasses) {
        if (!view->active()) continue;
        try {
            const auto request = view->takeRequest();
            if (request && !_messages.visible() && _session->tasks()->active()) {
                using Request = SecurityBypassWindow::Request;
                switch (*request) {
                case Request::Select:
                    _session->tasks()->select(view->task());
                    raiseTask(view->task());
                    break;
                case Request::Pause:
                    _session->toggleSecurityBypass(view->task());
                    break;
                case Request::Close:
                    _session->tasks()->remove(view->task(), TaskRetirement::Closed);
                    break;
                }
            }
            if (view->active() && !_messages.visible()) view->update(now, bool(_analysis));
        } catch (const std::exception &error) {
            record("security-bypass.control", error.what());
            _taskFailure = true;
        }
    }
    std::erase_if(_securityBypasses, [](const auto &view) { return !view->active(); });
}
void Desktop::serviceTasks(std::uint32_t now) {
    serviceGatewayDevices();
    if (!live()) return;
    serviceSecurityBypasses(now);
    for (const auto &view : _fileTools) {
        try {
            view->synchronize(sessionFileToolInteraction(*_session, view->task()));
            view->update(now, _messages.visible());
        } catch (const std::exception &error) {
            record("file-tool", error.what());
            _taskFailure = true;
        }
    }
    std::erase_if(_fileTools, [](const auto &view) { return !view->active(); });
    for (const auto &view : _voiceAnalysers) {
        try { view->update(now, _messages.visible()); }
        catch (const std::exception &error) { record("voice-analyser", error.what()); _taskFailure = true; }
    }
    std::erase_if(_voiceAnalysers, [](const auto &view) { return !view->active(); });
    for (const auto &view : _ipLookups) {
        try { view->update(now, _messages.visible()); }
        catch (const std::exception &error) { record("ip-lookup", error.what()); _taskFailure = true; }
    }
    std::erase_if(_ipLookups, [](const auto &view) { return !view->active(); });
    for (const auto &view : _agentDirectories) {
        try { view->update(); }
        catch (const std::exception &error) { record("agent-directory", error.what()); _taskFailure = true; }
    }
    std::erase_if(_agentDirectories, [](const auto &view) { return !view->active(); });
    for (const auto &view : _revelationTrackers) {
        try { view->update(now); }
        catch (const std::exception &error) { record("revelation-tracker", error.what()); _taskFailure = true; }
    }
    std::erase_if(_revelationTrackers, [](const auto &view) { return !view->active(); });
    for (const auto &view : _traceTrackers) {
        try {
            view->update(now, _messages.visible());
        } catch (const std::exception &error) {
            record("trace-tracker", error.what());
            _taskFailure = true;
        }
    }
    std::erase_if(_traceTrackers, [](const auto &view) { return !view->active(); });
    for (const auto &view : _decyphers) {
        try { view->update(now, _messages.visible()); }
        catch (const std::exception &error) { record("decypher", error.what()); _taskFailure = true; }
    }
    std::erase_if(_decyphers, [](const auto &view) { return !view->active(); });
    for (const auto &view : _progressTools) {
        try { view->update(now, _messages.visible()); }
        catch (const std::exception &error) { record("security-disable", error.what()); _taskFailure = true; }
    }
    std::erase_if(_progressTools, [](const auto &view) { return !view->active(); });
    for (const auto &view : _passwordBreakers) {
        try {
            view->update(_messages.visible());
        } catch (const std::exception &error) {
            record("password-breaker", error.what());
            _taskFailure = true;
        }
    }
    std::erase_if(_passwordBreakers, [](const auto &view) { return !view->active(); });
    for (const auto &view : _tutorials) {
        view->update(now, tutorialObservation());
        if (auto error = view->takeError()) {
            record("tutorial", *error);
            _taskFailure = true;
            if (_session->tasks() && _session->tasks()->active()) {
                try { _session->tasks()->remove(view->task(), TaskRetirement::Failed); }
                catch (const std::exception &cleanup) { record("tasks", cleanup.what()); }
            }
        }
    }
    std::erase_if(_tutorials, [](const auto &view) { return !view->active(); });
    std::erase_if(_taskViewOrder, [&](const auto task) {
        return std::ranges::none_of(_fileTools, [&](const auto &view) { return view->task() == task; }) &&
               std::ranges::none_of(_voiceAnalysers, [&](const auto &view) { return view->task() == task; }) &&
               std::ranges::none_of(_ipLookups, [&](const auto &view) { return view->task() == task; }) &&
               std::ranges::none_of(_agentDirectories, [&](const auto &view) { return view->task() == task; }) &&
               std::ranges::none_of(_revelationTrackers, [&](const auto &view) { return view->task() == task; }) &&
               std::ranges::none_of(_traceTrackers, [&](const auto &view) { return view->task() == task; }) &&
               std::ranges::none_of(_gatewayDevices, [&](const auto &view) { return view->task() == task; }) &&
               std::ranges::none_of(_securityBypasses, [&](const auto &view) { return view->task() == task; }) &&
               std::ranges::none_of(_progressTools, [&](const auto &view) { return view->task() == task; }) &&
               std::ranges::none_of(_decyphers, [&](const auto &view) { return view->task() == task; }) &&
               std::ranges::none_of(_tutorials, [&](const auto &view) { return view->task() == task; }) &&
               std::ranges::none_of(_passwordBreakers, [&](const auto &view) { return view->task() == task; });
    });
    if (auto *tasks = _session->tasks()) {
        try {
            using Action = HudCpu::TaskRequest::Action;
            auto request = _cpu->takeTaskRequest();
            if (_messages.visible() || !tasks->active())
                request.reset();
            if (request && request->action != Action::Show && tasks->record(request->task)) {
                const auto change = request->action == Action::DecreasePriority
                    ? TaskPriorityChange::Decrease : TaskPriorityChange::Increase;
                tasks->changePriority(request->task, change);
            }
            const auto records = tasks->snapshot();
            _cpu->synchronize(records, now);
            const bool attach = std::exchange(_attachTaskViews, false);
            if (attach)
                for (const auto &task : records)
                    showTask(task.handle, now);
            if (request && request->action == Action::Show)
                showTask(request->task, now);
            if (attach || (request && request->action == Action::Show))
                _cpu->synchronize(tasks->snapshot(), now);
        } catch (const std::exception &error) {
            record("desktop.cpu", error.what());
            _taskFailure = true;
        }
        const auto selected = tasks->selected();
        const auto *analyser = _session->voiceAnalyser(selected);
        const bool fileTool = std::ranges::any_of(_fileTools, [selected](const auto &view) {
            return view->task() == selected;
        });
        if ((analyser && analyser->followMouse && _session->state()->speed) || _session->tutorial(selected) || fileTool ||
            _session->revelationTracker(selected))
            raiseTask(selected);
    }
    for (const auto task : _taskViewOrder) {
        for (const auto &view : _fileTools)
            if (view->task() == task) view->raise();
        for (const auto &view : _voiceAnalysers)
            if (view->task() == task) view->raise();
        for (const auto &view : _ipLookups)
            if (view->task() == task) view->raise();
        for (const auto &view : _agentDirectories)
            if (view->task() == task) view->raise();
        for (const auto &view : _revelationTrackers)
            if (view->task() == task) view->raise();
        for (const auto &view : _traceTrackers)
            if (view->task() == task) view->raise();
        for (const auto &view : _gatewayDevices)
            if (view->task() == task) view->raise();
        for (const auto &view : _securityBypasses)
            if (view->task() == task) view->raise();
        for (const auto &view : _progressTools)
            if (view->task() == task) view->raise();
        for (const auto &view : _decyphers)
            if (view->task() == task) view->raise();
        for (const auto &view : _passwordBreakers)
            if (view->task() == task) view->raise();
        for (const auto &view : _tutorials)
            if (view->task() == task) view->raise();
    }
    _messages.raise();
}
} // namespace HackerElite
