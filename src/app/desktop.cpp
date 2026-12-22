// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/desktop.h"
#include "debug/log.h"
#include "game/plot.h"
#include "ui/caption_reveal.h"
#include "ui/login_input.h"
#include "ui/public_server_controls.h"
#include <ctime>
#include <utility>
#include <type_traits>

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
    explicit Gateway(Desktop &owner) : desktop(owner) { controls.reserve(6); }
    ~Gateway() {
        for (const auto &control : controls)
            desktop._buttons.remove(control);
    }
    const std::vector<std::shared_ptr<Button>> &registrations() const { return controls; }
    bool animating() const { return (reveal && reveal->active()) || (lost && lost->reveal->active()); }
    void draw() const;

    struct LostLogins {
        CatalogSelection message;
        RemoteText text;
        std::unique_ptr<CaptionReveal> reveal;
        std::shared_ptr<Button> control;
    };
    Desktop &desktop;
    GatewayKind kind;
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
    Destination destination = Destination::Unavailable;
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
    std::optional<PublicNavigation> takeRequest() {
        if (registration && registration->takeSubmit())
            return PublicNavigation::SubmitRegistration;
        if (about && about->takeMenuRequest())
            return PublicNavigation::Menu;
        if (menu)
            if (auto request = menu->takeRequest())
                return *request == PublicServerDestination::About ? PublicNavigation::About : PublicNavigation::Membership;
        if (membership)
            if (auto request = membership->takeRequest())
                return *request == MembershipDestination::Menu ? PublicNavigation::Menu : PublicNavigation::Registration;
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
        dispatch(entry, now);
        _candidate = nullptr;
    } catch (...) {
        _candidate = nullptr;
        throw;
    }
    if (!_remotePage)
        throw std::runtime_error("Desktop start did not prepare a remote page");
}
Desktop::~Desktop() {
    _taskWindows.clear();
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
    _remotePage.reset();
    _lanNavigation.reset();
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
    if (auto *links = linksPage())
        links->start();
    _notifications->start();
    _toolbar->rebaseClock(now);
    _notifications->rebaseClock(now);
    if (_reconnectRecoveredGateway) {
        try {
            constexpr std::string_view publicServer = "234.773.0.666";
            const auto &state = *_session->state();
            if (!state.findHost(publicServer) || destination(publicServer) != Destination::PublicServer) return;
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
void Desktop::request(const NavigationRequest &navigation, std::uint32_t now) {
    if (!live() || _navigationFailed || _messages.visible())
        return;
    dispatch(navigation, now);
}
void Desktop::dispatch(const NavigationRequest &navigation, std::uint32_t now) {
    auto failure = FailureRoute::Navigation;
    const auto *companyContact = std::get_if<CompanyContactPage::Request>(&navigation);
    const auto *local = std::get_if<LocalNavigation>(&navigation);
    _now = now;
    _dispatching = true;
    _messageOwner = MessageOwner::Desktop;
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
            owner._nextAccountSelection.reset();
            owner._nextDialAccount.reset();
            owner._nextDialMode = DialMode::Map;
            owner._nextLinks.reset();
            owner._nextAuthentication.reset();
            owner._nextRegistration.reset();
            owner._nextHighSecurity.reset();
            owner._nextRemoteAccess.reset();
            owner._nextServiceAccess.reset();
            owner._nextTopicAccess.reset();
            owner._nextPersonalMailCancel.reset();
        }
    } call(*this);
    try {
        std::visit([&](const auto &action) { prepareAction(action, failure); }, navigation);
        if (_candidate && _effect != Effect::Gateway && _effect != Effect::Links)
            throw std::runtime_error("Desktop start must supply a remote page");
        if (local) {
            publishLocalNavigation(*local, now);
        } else {
            _sounds.preparePublication();
            if (companyContact) {
                switch (*companyContact) {
                case CompanyContactPage::Request::Back:
                    installPublicService(now);
                    break;
                case CompanyContactPage::Request::DirectorPhone:
                    installCompanyContacts(now, CompanyContactRole::ManagingDirector);
                    break;
                case CompanyContactPage::Request::AdministratorPhone:
                    installCompanyContacts(now, CompanyContactRole::Administrator);
                    break;
                }
            } else if (_effect == Effect::Public) {
                const auto page = std::holds_alternative<GatewayAction>(navigation)
                    ? PublicNavigation::Menu : std::get<PublicNavigation>(navigation);
                installPublic(page, now);
            } else if (_effect == Effect::BankPage) {
                installBankPage(std::get<BankAction>(navigation), now);
            } else if (_effect == Effect::Dial) {
                installDial(std::get_if<LinkRequest>(&navigation));
            } else {
                installEffect(now);
            }
        }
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
        if (failure != FailureRoute::Navigation && (failure != FailureRoute::Bank || _bankCustomer)) {
            // Failed view preparation keeps the current page and connection.
            record(owner, failure == FailureRoute::Password ? "Password destination preparation failed" : why.what());
            const auto title=_shared->content->catalogs().lookup(_shared->locale,"org.hackerelite.base:ui.action.failed.title");
            const auto body=_shared->content->catalogs().lookup(_shared->locale,"org.hackerelite.base:ui.action.failed.body");
            if (auto *contacts = _remotePage.get<CompanyContactPage>(); failure == FailureRoute::CompanyContact && contacts)
                contacts->showError(now);
            else if (auto *service = publicService(); failure == FailureRoute::PublicService && service)
                service->showMessage(title, body, now);
            else if (auto *bank = bankMenu(); failure == FailureRoute::Bank && bank)
                bank->showMessage(title, body, now);
            else if (auto *account = bankAccount(); failure == FailureRoute::Bank && account)
                account->showMessage(title, body, now);
            else _messages.showError(title,body,now);
            return;
        }
        navigationFailure(why, now);
    }
}
void Desktop::prepareAction(Entry entry, FailureRoute &) {
    if (!_candidate)
        throw std::logic_error("Desktop entry requires a candidate");
    const auto screen = entry == Entry::GatewayExchanged || entry == Entry::GatewayRecovered ? GatewayKind::Upgrade :
                        entry == Entry::Restored ? GatewayKind::Login : GatewayKind::Started;
    prepareGateway(screen);
    _effect = Effect::Gateway;
}
void Desktop::prepareAction(GatewayAction action, FailureRoute &) {
    const auto *gateway = gatewayPage();
    if (!gateway)
        throw std::runtime_error("Gateway action requires its current page");
    if (action == GatewayAction::Continue) {
        if (gateway->kind == GatewayKind::Started) {
            prepareGateway(GatewayKind::Setup);
            _effect = Effect::Gateway;
        } else if (_reconnectRecoveredGateway && gateway->kind == GatewayKind::Upgrade &&
                   _session->state()->connected) {
            _effect = Effect::Public;
        } else if (gateway->kind == GatewayKind::Login || gateway->kind == GatewayKind::Disconnected ||
                   gateway->messageScreen) {
            prepareLinks();
        }
    } else if (gateway->kind == GatewayKind::Setup) {
        prepareLinks();
        if (action == GatewayAction::RunTutorial)
            _effect = Effect::LinksWithTutorial;
    }
}
void Desktop::prepareAction(PublicNavigation action, FailureRoute &) {
    _messageOwner = MessageOwner::Public;
    if (!_session->state()->connected || destination() != Destination::PublicServer)
        throw std::runtime_error("Public navigation requires the connected public server");
    switch (action) {
    case PublicNavigation::About:
    case PublicNavigation::Menu:
    case PublicNavigation::Membership:
    case PublicNavigation::Registration:
        _effect = Effect::Public;
        return;
    case PublicNavigation::SubmitRegistration:
        if (const auto *page = publicPage(); page && page->registration) {
            stageMessage("desktop.public.registration.registered");
            return;
        }
        break;
    case PublicNavigation::Links:
        break;
    }
    throw std::runtime_error("Unknown public-server page");
}
void Desktop::prepareAction(CompanyContactPage::Request, FailureRoute &failure) {
    auto *companyContacts = _remotePage.get<CompanyContactPage>();
    failure = FailureRoute::CompanyContact;
    if (!companyContacts || !companyContacts->current())
        throw std::runtime_error("Company contact source retired");
}
void Desktop::prepareAction(PublicServiceNavigation action, FailureRoute &failure) {
    _messageOwner = MessageOwner::PublicService;
    if (action.action != PublicServiceRequest::Topic)
        failure = FailureRoute::PublicService;
    preparePublicService(action);
}
void Desktop::prepareAction(const PasswordSubmission &action, FailureRoute &failure) {
    failure = FailureRoute::Password;
    preparePasswordSubmission(action.attempt);
}
void Desktop::prepareAction(VoiceAccess, FailureRoute &) {
    prepareVoiceAccess();
}
void Desktop::prepareAction(HighSecurityPage::Request action, FailureRoute &failure) {
    failure = FailureRoute::Desktop;
    prepareHighSecurity(action);
}
void Desktop::prepareAction(AccountRegistrationPage::Request action, FailureRoute &) {
    prepareAccountRegistration(action);
}
void Desktop::navigationFailure(const std::exception &why, std::uint32_t now) {
    if (_navigationFailed)
        return;
    _navigationFailed = true;
    _dialler.reset();
    _dialTarget.clear();
    _dialAccount.reset();
    _dialMode = DialMode::Map;
    if (auto *gateway = gatewayPage()) {
        if (gateway->reveal)
            gateway->reveal->cancel();
        if (gateway->lost)
            gateway->lost->reveal->cancel();
    }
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
    if (linksPage())
        throw std::runtime_error("Links is already active");
    auto controller = std::make_unique<Links>(*_renderer, _shared->assets->theme, _shared->data, *_shared->content,
                                         _shared->locale, _shared->assets->fonts, _buttons, _messages,
                                         *_session, _candidate ? *_candidate : *_session->state(),
                                         *_shared->resources, 768, _shared->localized);
    auto view =
        std::make_unique<LinksView>(*_renderer, _shared->assets->fonts, _shared->assets->theme, *controller);
    view->draw(*controller);
    _nextLinks.emplace(LinksPage{std::move(controller), std::move(view)});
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
    prepareGateway(GatewayKind::Disconnected, lost);
    _effect = Effect::Disconnect;
}
void Desktop::preparePublicService(PublicServiceNavigation request) {
    auto *service = publicService();
    using enum PublicServiceRequest;
    if (request.action == Topic) {
        preparePublicServiceTopic(request.topic);
        return;
    }

    const auto *state = _session->state();
    if (!service || !state->connected || !publicServiceKind(*state, state->route.back()))
        throw std::logic_error("Public service requires its current connection");
    const auto kind = service->kind();
    switch (request.action) {
    case OpenSimulation: {
        if (!service->canLaunchSimulation())
            break;
        const auto *principal = _session->remotePrincipal();
        if (!principal || !_session->permitsRemote(RemoteOperation::BrowseGames))
            throw std::logic_error("Simulation requires its authorized briefing");
        _nextTopicAccess = PublicServicePage::TopicAccess{*principal, true, "simulation"};
        _effect = Effect::PublicService;
        return;
    }
    case CloseSimulation:
        if (!service->isSimulation())
            break;
        prepareDisconnect(nullptr, {}, _session->prepareProtovisionClose(*_shared->content));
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
        if (request.action == CancelPersonalMail)
            _nextPersonalMailCancel.emplace(_session->preparePersonalMailCancel(*message));
        const auto rows = service->personalMailRows();
        _nextTopicAccess = PublicServicePage::TopicAccess{*principal, true, "mail",
            request.action == ViewPersonalMail ? message : std::nullopt, std::vector(rows.begin(), rows.end())};
        if (_nextPersonalMailCancel) std::erase(*_nextTopicAccess->personalMailRows, *message);
        _effect = Effect::PublicService;
        return;
    }
    case Menu:
        if (kind == PublicServiceKind::Andromeda && (service->isWelcome() || service->isTopic())) {
            _nextTopicAccess = PublicServicePage::TopicAccess{std::nullopt, true, {}};
        } else if (service->isTopic()) {
            const auto *principal = _session->remotePrincipal();
            if (!principal) throw std::logic_error("Topic return requires its authenticated connection");
            _nextTopicAccess = PublicServicePage::TopicAccess{*principal,
                _session->permitsRemote(PublicServicePage::topicOperation(kind)), {}};
        } else if (kind == PublicServiceKind::LanRouter || kind == PublicServiceKind::AccessTerminal ||
                   kind == PublicServiceKind::FixedNotice || !PublicServicePage::topics(kind).empty() ||
                   (!service->isWelcome() && !service->isAdministration())) {
            break;
        }
        _effect = Effect::PublicService;
        return;
    case Browse:
        if (kind != PublicServiceKind::InterNic || service->isWelcome() || service->isAdministration())
            break;
        _effect = Effect::RemoteLinks;
        return;
    case Password:
        if ((kind == PublicServiceKind::InterNic && !service->isWelcome() && !service->isAdministration()) ||
            (kind == PublicServiceKind::Introversion && service->isWelcome())) {
            _effect = Effect::PasswordScreen;
            return;
        }
        break;
    case LanNodePassword:
        if (!service->currentLan() || !(_session->lanPasswordNode() || _session->lanLogServerPage()))
            break;
        _effect = Effect::PasswordScreen;
        return;
    case LanEnableLocks:
    case LanDisableLocks:
    case LanEnableBridge:
    case LanDisableBridge: {
        if (!service->currentLan())
            break;
        const bool bridge = request.action == LanEnableBridge || request.action == LanDisableBridge;
        const auto *node = _session->currentLanNode();
        if (!node || (node->kind == LanNodeKind::IsolationBridge) != bridge)
            throw std::logic_error("LAN lock command requires its current node");
        const bool enable = request.action == LanEnableLocks || request.action == LanEnableBridge;
        _nextHighSecurity.emplace(_session->prepareLanLocks(service->presentation(), enable));
        if (bridge) stageMessage(enable ? "desktop.lan-bridge.enabled" : "desktop.lan-bridge.disabled");
        else stageMessage(enable ? "desktop.lan-locks.enabled" : "desktop.lan-locks.disabled");
        _effect = Effect::LanLocks;
        return;
    }
    case LanAuthenticate:
        if (kind != PublicServiceKind::LanRouter || !service->currentLan() ||
            !(_session->lanMainServerPage() || _session->lanAuthenticationPage()))
            break;
        _nextHighSecurity.emplace(_session->prepareHighSecurityReview(service->presentation()));
        _effect = Effect::HighParent;
        return;
    case Administration:
        if (kind != PublicServiceKind::Bank || service->isAdministration())
            break;
        _nextHighSecurity.emplace(_session->prepareHighSecurityReview(service->presentation()));
        _effect = Effect::HighParent;
        return;
    case Logs:
        if (!service->isAdministration())
            break;
        if (!_session->permitsRemote(RemoteOperation::ReadLogs))
            throw std::runtime_error("Administration log permission changed");
        installLogs(_now);
        return;
    case Records:
        if (!service->isAdministration() || kind != PublicServiceKind::Bank)
            break;
        if (!_session->permitsRemote(RemoteOperation::ReadRecords))
            throw std::runtime_error("Bank record permission changed");
        _effect = Effect::Records;
        return;
    case About:
        if (!service->isAdministration() &&
            ((kind == PublicServiceKind::Bank && !service->isWelcome()) ||
             (kind == PublicServiceKind::Company && service->isWelcome()))) {
            _effect = Effect::CompanyContacts;
            return;
        }
        break;
    case Manage:
        if (kind != PublicServiceKind::Bank || remoteComputerKind(*state, state->route.back()) != RemoteComputerKind::Bank)
            break;
        _effect = Effect::RemoteUserId;
        return;
    case StockLogin:
        if (kind != PublicServiceKind::StockMarket || service->isWelcome())
            break;
        _effect = Effect::RemoteUserId;
        return;
    case StockInformation:
        if (kind != PublicServiceKind::StockMarket || service->isWelcome() || service->isAdministration())
            break;
        _effect = Effect::StockInformation;
        return;
    case StockRegister:
        if (kind != PublicServiceKind::StockMarket || service->isWelcome())
            break;
        _registrationService = AccountRegistrationPage::Service::StockMarket;
        _effect = Effect::AccountRegistration;
        return;
    case BankOpen:
        if (kind != PublicServiceKind::Bank || service->isAdministration() || !_session->canOpenBankAccount())
            break;
        _registrationService = AccountRegistrationPage::Service::Bank;
        _effect = Effect::AccountRegistration;
        return;
    case LanResume:
    case Unavailable:
        stageMessage(kind == PublicServiceKind::Bank ? "desktop.bank.unavailable" : "desktop.destination.unavailable");
        return;
    case Topic:
        break;
    }
    throw std::logic_error("Unsupported public service navigation");
}
void Desktop::preparePublicServiceTopic(std::string_view topicId) {
    auto *service = publicService();
    if (!service || service->isWelcome() || service->isTopic())
        throw std::logic_error("Topic requires its current menu");
    const auto topics = PublicServicePage::topics(service->kind());
    const auto topic = std::ranges::find(topics, topicId);
    if (topic == topics.end()) throw std::logic_error("Unknown public service topic");
    std::optional<RemotePrincipal> authority;
    if (service->kind() != PublicServiceKind::Andromeda) {
        const auto *principal = _session->remotePrincipal();
        if (!principal || !_session->permitsRemote(PublicServicePage::topicOperation(service->kind())))
            throw std::logic_error("Topic requires its authorized menu");
        authority = *principal;
    }
    if (service->kind() == PublicServiceKind::PlotPersonal && *topic == "files") {
        if (!_session->permitsRemote(RemoteOperation::ListFiles))
            throw std::logic_error("Personal files require their current grant");
        installFiles(_now);
    } else {
        _nextTopicAccess = PublicServicePage::TopicAccess{std::move(authority), true, std::string(*topic)};
        _effect = Effect::PublicService;
    }
}
void Desktop::preparePasswordSubmission(std::string_view attempt) {
    auto *passwordScreen = _remotePage.get<PasswordScreenPage>();
    if (!passwordScreen || !passwordScreen->current())
        throw std::logic_error("Password publication requires its current field");
    auto authentication = _session->preparePasswordAuthentication(attempt, passwordScreen->presentation());
    if (!authentication)
        return;

    const auto kind = publicServiceKind(*_session->state(), _session->state()->route.back());
    if (const auto *node = _session->lanPasswordNode()) {
        if (node->kind == LanNodeKind::LogServer) {
            _sounds.stage(PlaySound{"sounds/login.wav", .25f});
            installLogs(_now, &*authentication);
            return;
        }
        _nextAuthentication.emplace(std::move(*authentication));
        _effect = Effect::LanNodeStatus;
    } else if (destination() == Destination::BankPublic || _session->lanMainServerPage() || _session->lanAuthenticationPage()) {
        _nextHighSecurity.emplace(
            _session->prepareHighSecurityReturn(passwordScreen->presentation(), std::move(*authentication)));
        _effect = Effect::HighParent;
    } else if (kind && *kind != PublicServiceKind::Andromeda && !PublicServicePage::topics(*kind).empty()) {
        _nextTopicAccess = PublicServicePage::TopicAccess{authentication->principal(),
            _session->permitsRemote(*authentication, PublicServicePage::topicOperation(*kind)), {}};
        _nextAuthentication.emplace(std::move(*authentication));
        _effect = Effect::PublicService;
    } else {
        _nextServiceAccess = serviceAdministrationAccess(&*authentication);
        _nextAuthentication.emplace(std::move(*authentication));
        _effect = Effect::PublicAdministration;
    }
    _sounds.stage(PlaySound{"sounds/login.wav", .25f});
}
void Desktop::prepareVoiceAccess() {
    auto *voiceAnalysis = _remotePage.get<VoiceAnalysisPage>();
    if (!voiceAnalysis || !voiceAnalysis->current())
        throw std::logic_error("Voice return requires its current child");
    if (auto authentication = voiceAnalysis->authenticate()) {
        _nextHighSecurity.emplace(
            _session->prepareHighSecurityReturn(voiceAnalysis->presentation(), std::move(*authentication)));
        _effect = Effect::HighParent;
    }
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
        if (kind != Kind::Parent)
            break;
        _effect = destination() == Destination::BankPublic || _session->lanMainServerPage() || _session->lanAuthenticationPage()
            ? Effect::PasswordScreen : Effect::RemoteUserId;
        return;
    case Voice:
        if (kind != Kind::Parent)
            break;
        _effect = Effect::VoiceAnalysis;
        return;
    case Cypher:
        if (kind != Kind::Parent)
            break;
        _effect = Effect::Cypher;
        return;
    case Proceed:
        if (kind == Kind::AdministrationCypher) {
            if (auto authentication = highSecurity->authenticateCypher()) {
                RemoteMenuAccess access{authentication->principal(), {}, _session->remoteAccessEpoch() + 1};
                for (const auto operation : remoteAdministrationOperations(RemoteComputerKind::Uplink))
                    access.permitted.push_back(_session->permitsRemote(*authentication, operation));
                _nextRemoteAccess = std::move(access);
                _nextAuthentication.emplace(std::move(*authentication));
                _effect = Effect::Administration;
            }
            return;
        }
        if (kind == Kind::Cypher) {
            if (auto authentication = highSecurity->authenticateCypher()) {
                _nextHighSecurity.emplace(
                    _session->prepareHighSecurityReturn(highSecurity->presentation(), std::move(*authentication)));
                _effect = Effect::HighParent;
            }
            return;
        }
        if (kind != Kind::Parent)
            break;
        _nextHighSecurity.emplace(_session->prepareHighSecurityFinish(highSecurity->presentation()));
        if (const auto *authentication = _nextHighSecurity->authentication()) {
            if (_session->lanAuthenticationPage()) {
                _effect = Effect::LanAuthenticationStatus;
            } else if (destination() == Destination::BankPublic) {
                _nextServiceAccess = serviceAdministrationAccess(authentication);
                _effect = Effect::PublicAdministration;
            } else {
                RemoteMenuAccess access{authentication->principal(), {}};
                for (const auto operation : remoteComputerOperations(
                         *connectedRemoteComputerKind(*_session, *_session->state()),
                         _session->state()->hasCampaignVersionReport()))
                    access.permitted.push_back(_session->permitsRemote(*authentication, operation));
                _nextRemoteAccess = std::move(access);
                _effect = Effect::Remote;
            }
        } else {
            _effect = Effect::HighDenied;
        }
        return;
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
void Desktop::prepareAccountRegistration(AccountRegistrationPage::Request action) {
    const auto *registration = _remotePage.get<AccountRegistrationPage>();
    if (!registration || !registration->current())
        throw std::logic_error("Registration requires its current page");
    _registrationService = registration->service();
    const bool bank = _registrationService == AccountRegistrationPage::Service::Bank;
    if (destination() != (bank ? Destination::BankPublic : Destination::StockMarket))
        throw std::logic_error("Registration requires its connected service");

    using enum AccountRegistrationPage::Request;
    const bool confirmed = registration->confirmation();
    if (action == Continue && confirmed) {
        if (bank) {
            _effect = Effect::CustomerBank;
        } else {
            _nextRemoteAccess = remoteMenuAccess(RemoteComputerPage::Entry::UserId);
            _effect = Effect::RemoteMenu;
        }
    } else if (action == Cancel && !confirmed) {
        _effect = Effect::PublicService;
    } else if (action == Submit && !confirmed) {
        const auto fields = registration->fields();
        auto change = bank
            ? _session->prepareBankAccountOpening(fields[0], fields[1], fields[2], *_shared->content)
            : _session->prepareStockRegistration(fields[0], fields[1], fields[2], *_shared->content);
        if (change) {
            _nextRegistration.emplace(std::move(*change));
            _effect = Effect::AccountRegistration;
        } else {
            stageMessage(bank ? "bank.registration.rejected" : "stock-market.registration.rejected");
        }
    } else {
        throw std::logic_error("Unsupported account registration navigation");
    }
}
void Desktop::requireRemoteComputer(FailureRoute &failure) {
    failure = FailureRoute::Desktop;
    if (!computer() || !_session->state()->connected ||
        (destination() != Destination::InternalServices && destination() != Destination::CompanyInternal &&
         destination() != Destination::FileServer && destination() != Destination::Mainframe && !_session->lanMainServerPage() &&
         destination() != Destination::TestMachine && destination() != Destination::Academic && destination() != Destination::SocialSecurity &&
         destination() != Destination::Criminal && destination() != Destination::BankPublic && destination() != Destination::StockMarket))
        throw std::runtime_error("Remote page requires its current connection");
}
void Desktop::prepareAction(RemotePageRequest action, FailureRoute &failure) {
    auto *menu = computer();
    requireRemoteComputer(failure);
    if (action == RemotePageRequest::UserId && menu->isWelcome()) {
        if (destination() == Destination::Criminal) {
            _nextHighSecurity.emplace(_session->prepareHighSecurityReview(menu->presentation()));
            _effect = Effect::HighParent;
        } else {
            _effect = Effect::RemoteUserId;
        }
    } else if (action == RemotePageRequest::MainMenu &&
               (menu->isAdministration() || menu->isCampaignVersions() ||
                menu->isSecurity() || menu->isRankings())) {
        const bool returnToAdmin = menu->isSecurity() &&
            (destination() == Destination::CompanyInternal || destination() == Destination::InternalServices);
        _nextRemoteAccess = remoteMenuAccess(returnToAdmin ? RemoteComputerPage::Entry::Administration :
                                                             RemoteComputerPage::Entry::UserId);
        _effect = returnToAdmin ? Effect::Administration : Effect::RemoteMenu;
    } else {
        throw std::runtime_error("Invalid remote page request");
    }
}
void Desktop::prepareAction(const AgentRegistration &credentials, FailureRoute &failure) {
    requireRemoteComputer(failure);
    if (!computer()->isUserId())
        throw std::runtime_error("Invalid remote page request");
    prepareRemoteLogin(credentials);
}
void Desktop::prepareAction(RemoteOperation operation, FailureRoute &failure) {
    requireRemoteComputer(failure);
    if (computer()->isUserId() || computer()->isSecurity())
        throw std::runtime_error("Invalid remote page request");
    prepareRemoteOperation(operation);
}
void Desktop::prepareRemoteLogin(const AgentRegistration &credentials) {
    auto *menu = computer();
    auto authentication = _session->prepareAuthentication(credentials.name, credentials.password,
        destination() == Destination::Criminal || destination() == Destination::Mainframe ? menu->presentation() : nullptr);
    if (!authentication) {
        _effect = Effect::RemoteDenied;
        return;
    }

    if (destination() == Destination::FileServer) {
        if (!_session->permitsRemote(*authentication, RemoteOperation::ListFiles))
            throw std::runtime_error("File server admission was denied");
        _sounds.stage(PlaySound{"sounds/login.wav", .25f});
        installFiles(_now, &*authentication);
        return;
    }
    auto effect = Effect::Remote;
    if (destination() == Destination::BankPublic) {
        _nextRemoteAccess = RemoteMenuAccess{
            authentication->principal(),
            {_session->permitsRemote(*authentication, RemoteOperation::ReadBankAccount),
             _session->permitsRemote(*authentication, RemoteOperation::ManageBankAccount),
             _session->permitsRemote(*authentication, RemoteOperation::ReadBankStatement)}};
        _nextAuthentication.emplace(std::move(*authentication));
        effect = Effect::CustomerBank;
    } else if (destination() == Destination::Criminal || destination() == Destination::Mainframe) {
        _nextHighSecurity.emplace(
            _session->prepareHighSecurityReturn(menu->presentation(), std::move(*authentication)));
        effect = Effect::HighParent;
    } else {
        RemoteMenuAccess access{authentication->principal(), {}};
        for (const auto operation : remoteComputerOperations(
                 *connectedRemoteComputerKind(*_session, *_session->state()), _session->state()->hasCampaignVersionReport()))
            access.permitted.push_back(_session->permitsRemote(*authentication, operation));
        _nextRemoteAccess = std::move(access);
        _nextAuthentication.emplace(std::move(*authentication));
    }
    _sounds.stage(PlaySound{"sounds/login.wav", .25f});
    _effect = effect;
}
void Desktop::prepareRemoteOperation(RemoteOperation operation) {
    auto *menu = computer();
    const auto prefix = (destination() == Destination::Mainframe || _session->lanMainServerPage()) ? "remote.mainframe." :
                        destination() == Destination::Criminal ? "remote.criminal." :
                        destination() == Destination::Academic ? "remote.academic." :
                        destination() == Destination::SocialSecurity ? "remote.social-security." :
                        destination() == Destination::CompanyInternal ? "remote.company." :
                        destination() == Destination::StockMarket ? "remote.stock-market." :
                        destination() == Destination::TestMachine ? "remote.test." : "remote.internal.";
    const bool marketLogs = operation == RemoteOperation::ReadLogs && destination() == Destination::StockMarket;
    const auto retainedChoice = menu->retainedChoice(operation);
    const auto *choice = retainedChoice ? &*retainedChoice : nullptr;
    const bool permitted = (choice || _session->permitsRemote(operation)) &&
        (!marketLogs || (menu->isAdministration() && _session->permitsRemote(RemoteOperation::AdministerHost)));
    if (!permitted) {
        stageMessage(std::string(prefix) + "denied");
        return;
    }
    if (operation == RemoteOperation::BrowseStocks && destination() == Destination::StockMarket)
        _effect = Effect::StockQuotes;
    else if (operation == RemoteOperation::PurchaseSoftware && destination() == Destination::InternalServices)
        _effect = Effect::Market;
    else if (operation == RemoteOperation::PurchaseHardware && destination() == Destination::InternalServices)
        _effect = Effect::HardwareMarket;
    else if (operation == RemoteOperation::ListMissions && destination() == Destination::InternalServices)
        _effect = Effect::Board;
    else if (operation == RemoteOperation::ReadNews && destination() == Destination::InternalServices)
        _effect = Effect::News;
    else if (operation == RemoteOperation::ReadHelp && destination() == Destination::InternalServices)
        _effect = Effect::Help;
    else if (operation == RemoteOperation::ReadRankings &&
             menu->isMainMenu() && destination() == Destination::InternalServices) {
        _nextRemoteAccess = remoteMenuAccess(RemoteComputerPage::Entry::Rankings);
        _nextRemoteAccess->grantEpoch = _session->remoteAccessEpoch();
        _effect = Effect::Rankings;
    } else if (operation == RemoteOperation::ReadCampaignVersions &&
             menu->isMainMenu() && destination() == Destination::InternalServices &&
             _session->state()->hasCampaignVersionReport()) {
        _nextRemoteAccess = remoteMenuAccess(RemoteComputerPage::Entry::CampaignVersions);
        _effect = Effect::CampaignVersions;
    } else if (operation == RemoteOperation::ExchangeGateway &&
             destination() == Destination::InternalServices)
        _effect = Effect::Gateways;
    else if (operation == RemoteOperation::ListFiles &&
             (destination() == Destination::TestMachine || destination() == Destination::CompanyInternal || destination() == Destination::Mainframe ||
              _session->lanMainServerPage() ||
              (destination() == Destination::InternalServices && menu->isAdministration())))
        installFiles(_now, nullptr, choice);
    else if (operation == RemoteOperation::AdministerHost &&
             (destination() == Destination::CompanyInternal || destination() == Destination::StockMarket) && !menu->isAdministration()) {
        _nextRemoteAccess = remoteMenuAccess(RemoteComputerPage::Entry::Administration);
        _effect = Effect::Administration;
    } else if (operation == RemoteOperation::AdministerHost &&
               (destination() == Destination::Criminal ||
                ((destination() == Destination::CompanyInternal || destination() == Destination::InternalServices) &&
                 menu->isAdministration()))) {
        _nextRemoteAccess = remoteMenuAccess(RemoteComputerPage::Entry::Security);
        _effect = Effect::RemoteSecurity;
    } else if (operation == RemoteOperation::AdministerHost &&
               destination() == Destination::InternalServices && !menu->isAdministration()) {
        _effect = Effect::AdministrationCypher;
    } else if (operation == RemoteOperation::ReadLogs &&
             _session->remoteComputerLogs(nullptr, choice))
        installLogs(_now, nullptr, choice);
    else if (operation == RemoteOperation::OpenConsole &&
             (destination() == Destination::TestMachine || destination() == Destination::CompanyInternal || destination() == Destination::Mainframe || _session->lanMainServerPage()))
        installConsole(_now, choice);
    else if (operation == RemoteOperation::ListLinks && destination() == Destination::CompanyInternal)
        _effect = Effect::RemoteLinks;
    else if (operation == RemoteOperation::ReadRecords &&
             (destination() == Destination::CompanyInternal || destination() == Destination::Academic ||
              destination() == Destination::SocialSecurity || destination() == Destination::Criminal))
        _effect = Effect::Records;
    else
        stageMessage(std::string(prefix) + "unavailable");
}
void Desktop::prepareAction(RemoteMenuReturn action, FailureRoute &failure) {
    using enum RemoteMenuReturn;
    if (action == SoftwareMarket)
        failure = FailureRoute::Desktop;

    const auto connected = [&] { return _session->state()->connected; };
    const auto internalPage = [&](const auto &page) {
        return connected() && page && destination() == Destination::InternalServices;
    };
    bool current = false;
    switch (action) {
    case LinkList: {
        const auto *links = linksPage();
        if (!links || links->source() == Links::Source::Saved)
            throw std::runtime_error("Remote Links close requires its current source");
        if (links->source() == Links::Source::Directory) {
            _effect = Effect::PublicService;
        } else {
            _nextRemoteAccess = remoteMenuAccess(RemoteComputerPage::Entry::UserId);
            _effect = Effect::RemoteMenu;
        }
        return;
    }
    case StockQuotes:
        if (!_remotePage.get<StockMarketPage>() || !connected() || destination() != Destination::StockMarket)
            throw std::runtime_error("Stock quotes return requires its current connection");
        _nextRemoteAccess = remoteMenuAccess(RemoteComputerPage::Entry::UserId);
        _effect = Effect::RemoteMenu;
        return;
    case HostRecords:
        if (!_remotePage.get<HostRecordPage>() || !connected())
            throw std::runtime_error("Host records return requires its current connection");
        if (destination() == Destination::BankPublic) {
            _nextServiceAccess = serviceAdministrationAccess();
            _effect = Effect::PublicAdministration;
        } else if (destination() == Destination::CompanyInternal) {
            _nextRemoteAccess = remoteMenuAccess(RemoteComputerPage::Entry::UserId);
            _effect = Effect::RemoteMenu;
        } else {
            throw std::runtime_error("Host records return requires a company or bank menu");
        }
        return;
    case Files: {
        const auto *files = _remotePage.get<FileServerPage>();
        if (destination() == Destination::InternalServices) {
            if (!files || !_session->remotePrincipal())
                throw std::logic_error("Internal Services files require their current administrator grant");
            _nextRemoteAccess = remoteMenuAccess(RemoteComputerPage::Entry::Administration);
            _effect = Effect::Administration;
            return;
        }
        if (destination() == Destination::PlotPersonal) {
            const auto *principal = _session->remotePrincipal();
            if (!files || !principal)
                throw std::logic_error("Personal files return requires its current connection");
            _nextTopicAccess = PublicServicePage::TopicAccess{*principal,
                _session->permitsRemote(RemoteOperation::BrowsePersonalComputer), {}};
            _effect = Effect::PublicService;
            return;
        }
        current = connected() && files && (destination() == Destination::TestMachine || destination() == Destination::CompanyInternal ||
                                            destination() == Destination::Mainframe || _session->lanMainServerPage());
        break;
    }
    case Logs:
        current = connected() && _remotePage.get<LogScreenPage>();
        break;
    case Console:
        current = connected() && _remotePage.get<ConsolePage>();
        break;
    case Criminal:
        current = connected() && _remotePage.get<CriminalRecordPage>() && destination() == Destination::Criminal;
        break;
    case Academic:
    case SocialSecurity:
        current = connected() && _remotePage.get<PersonRecordPage>() && destination() == (action == Academic ? Destination::Academic : Destination::SocialSecurity);
        break;
    case GatewayCatalogue:
        current = internalPage(_remotePage.get<GatewayCataloguePage>());
        break;
    case Help:
        current = internalPage(_remotePage.get<HelpPage>());
        break;
    case News:
        current = internalPage(_remotePage.get<NewsPage>());
        break;
    case MissionBoard:
        current = internalPage(_remotePage.get<MissionBoardPage>());
        break;
    case SoftwareMarket:
        current = internalPage(_remotePage.get<SoftwareMarketPage>());
        break;
    case HardwareMarket:
        current = internalPage(_remotePage.get<HardwareMarketPage>());
        break;
    }
    if (!current)
        throw std::runtime_error("Remote menu return requires its current connection");

    if (action == Logs && (destination() == Destination::InterNic || destination() == Destination::BankPublic)) {
        _nextServiceAccess = serviceAdministrationAccess();
        _effect = Effect::PublicAdministration;
        return;
    }
    if (action == Logs && destination() == Destination::StockMarket) {
        const bool admin = _session->permitsRemote(RemoteOperation::AdministerHost);
        _nextRemoteAccess = remoteMenuAccess(admin ? RemoteComputerPage::Entry::Administration :
                                                     RemoteComputerPage::Entry::UserId);
        _effect = admin ? Effect::Administration : Effect::RemoteMenu;
        return;
    }
    if ((action == Logs || action == Console) &&
        (destination() == Destination::CompanyInternal || destination() == Destination::InternalServices)) {
        _nextRemoteAccess = remoteMenuAccess(RemoteComputerPage::Entry::Administration);
        _effect = Effect::Administration;
        return;
    }
    if (const auto *principal = _session->remotePrincipal()) {
        RemoteMenuAccess access{*principal, {}};
        for (const auto operation : remoteComputerOperations(
                 *connectedRemoteComputerKind(*_session, *_session->state()), _session->state()->hasCampaignVersionReport()))
            access.permitted.push_back(_session->permitsRemote(operation));
        _nextRemoteAccess = std::move(access);
    } else if (const auto *node = _session->lanMainServerPage();
               node && _session->retainsLanPage(node->id) && (action == Files || action == Logs || action == Console)) {
        const auto operations = remoteComputerOperations(RemoteComputerKind::LanMainServer, false);
        _nextRemoteAccess = RemoteMenuAccess{std::nullopt, std::vector<bool>(operations.size(), false)};
    }
    _effect = Effect::RemoteMenu;
}
void Desktop::prepareAction(const FinancialAccountReference &account, FailureRoute &) {
    const auto &current = _session->state()->account;
    if (account.bank != current.bank || account.number != current.number) {
        if (!_finance || !_financeView)
            throw std::logic_error("Finance selection is missing");
        _nextAccountSelection =
            std::make_unique<SessionSecurityChange>(_session->prepareCurrentAccount(account));
        _effect = Effect::CurrentAccount;
    } else if (accountAvailable()) {
        prepareAccountDial();
        _effect = Effect::Dial;
    } else {
        stageMessage("desktop.destination.unavailable");
    }
}
void Desktop::prepareAction(BankAction action, FailureRoute &failure) {
    using enum BankAction;
    failure = FailureRoute::Bank;
    _messageOwner = MessageOwner::Bank;
    if (!bankAvailable()) {
        stageMessage("desktop.destination.unavailable");
        return;
    }
    switch (action) {
    case Leave:
        if (_bankCustomer) {
            _effect = Effect::PublicService;
            return;
        }
        break;
    case Account:
    case ReturnToMenu:
        _effect = Effect::BankPage;
        return;
    case Statement:
    case Transfer:
    case Borrow:
    case Repay:
        if (_bankCustomer) {
            _effect = Effect::BankPage;
            return;
        }
        break;
    case LoansUnavailable:
        break;
    }
    stageMessage("desktop.bank.unavailable");
}
void Desktop::changeMapVisibility(bool expanded) {
    _sounds.stage(PlaySound{"sounds/close.wav", 0.25f});
    prepareNavigationPublication();
    installMap(expanded);
}
void Desktop::prepareAction(CompactMapAction action, FailureRoute &) {
    if (action == CompactMapAction::Expand)
        changeMapVisibility(true);
    else
        prepareDisconnect();
}
void Desktop::prepareAction(ExpandedMapAction action, FailureRoute &) {
    switch (action) {
    case ExpandedMapAction::Close:
        changeMapVisibility(false);
        break;
    case ExpandedMapAction::Connect:
        if (_session->state()->connected)
            throw std::runtime_error("Map dial requires a disconnected route");
        if (destination() == Destination::Unavailable) {
            stageMessage("desktop.destination.unavailable");
        } else {
            _nextDialMode = DialMode::Map;
            _nextDialRoute = _session->state()->route;
            _effect = Effect::Dial;
        }
        break;
    case ExpandedMapAction::Disconnect:
        prepareDisconnect();
        break;
    case ExpandedMapAction::Save:
    case ExpandedMapAction::Load:
    case ExpandedMapAction::Reset:
    case ExpandedMapAction::Edit:
        stageMessage("desktop.unavailable");
        break;
    }
}
void Desktop::prepareAction(LanNodePassword, FailureRoute &) {
    if (!_lanNavigation || !_lanNavigation->currentLan() || !_session->lanPasswordNode())
        throw std::logic_error("LAN node password requires its current node");
    _effect = Effect::PasswordScreen;
}
void Desktop::prepareAction(const LinkRequest &link, FailureRoute &) {
    requireReleasedLink(link);
    if (destination(link.address) == Destination::Unavailable) {
        stageMessage("desktop.destination.unavailable");
        return;
    }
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
    _nextDialTarget = link.address;
    _nextDialMode = DialMode::Link;
    _effect = Effect::Dial;
}
void Desktop::prepareAction(DialCompletion, FailureRoute &) {
    if (!_finishingDial || _session->state()->connected)
        throw std::runtime_error("Connection publication requires dialler completion");
    if (_dialMode == DialMode::Account) {
        if (!accountAvailable()) {
            stageMessage("desktop.destination.unavailable");
        } else {
            prepareAccountConnection();
            _effect = _nextConnection->change.outcome() == ConnectionOutcome::Allowed ? Effect::Bank : Effect::Connect;
        }
        return;
    }
    if (_dialMode == DialMode::Link) {
        if (_candidate || !live())
            throw std::runtime_error("Link address requires a live released-row/completion call");
        if (_dialTarget.empty())
            throw std::runtime_error("Link address requires a released row or quick-link completion");
    }
    const auto kind = _dialMode == DialMode::Link ? destination(_dialTarget) : destination();
    if (kind == Destination::Unavailable) {
        stageMessage("desktop.destination.unavailable");
        return;
    }
    prepareConnection(kind);
    if (_nextConnection->candidate.connected && (kind == Destination::Mainframe || computerLanding(kind)))
        _sounds.stage(CacheSound{"sounds/login.wav"});
    _effect = Effect::Connect;
}
void Desktop::prepareGateway(GatewayKind kind, std::span<const std::string> lostLogins) {
    auto page = std::make_unique<Gateway>(*this);
    page->kind = kind;
    const bool failure = kind == GatewayKind::Offline || kind == GatewayKind::Private;
    const bool upgrade = kind == GatewayKind::Upgrade;
    page->messageScreen = failure || upgrade;
    const bool disconnected = page->kind == GatewayKind::Disconnected && _nextDisconnect;
    if (page->kind != GatewayKind::Started && page->kind != GatewayKind::Setup && page->kind != GatewayKind::Login && !disconnected && !page->messageScreen)
        throw std::runtime_error("Unknown gateway page kind");
    const bool setup = page->kind == GatewayKind::Setup, started = page->kind == GatewayKind::Started;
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
    const std::string failurePrefix = kind == GatewayKind::Offline ? "connection.offline." : "connection.private.";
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
    page->draw();
    _nextGateway = std::move(page);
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
    const auto *login = computer();
    if (!live() || destination() != Destination::BankPublic)
        throw std::logic_error("Customer menu requires its connected bank");
    const auto *registration = _remotePage.get<AccountRegistrationPage>();
    const bool opened = registration && registration->confirmation() && registration->current() &&
        registration->service() == AccountRegistrationPage::Service::Bank;
    if (opened) {
        const auto *principal = _session->remotePrincipal();
        if (!principal) throw std::logic_error("Customer menu requires its opened account");
        _nextRemoteAccess = RemoteMenuAccess{*principal, {
            _session->permitsRemote(RemoteOperation::ReadBankAccount),
            _session->permitsRemote(RemoteOperation::ManageBankAccount),
            _session->permitsRemote(RemoteOperation::ReadBankStatement)}};
    } else if (!login || !login->isUserId() || !_nextAuthentication || !_nextRemoteAccess ||
               !_nextRemoteAccess->principal || _nextRemoteAccess->permitted.size() != 3) {
        throw std::logic_error("Customer menu requires its accepted bank login");
    }

    auto scope = std::make_shared<BankCustomerAccess>(BankCustomerAccess{
        _session->state()->route.back(), *_nextRemoteAccess->principal, _session->revision()});
    const auto &permitted = _nextRemoteAccess->permitted;
    BankMenuAccess access{
        {permitted[0] && permitted[1], permitted[2] && permitted[1], permitted[1], permitted[1], permitted[1]},
        [session = _session, scope] { return scope->current(*session); }};
    auto removed = _remotePage.registrations();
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
    auto &published = _remotePage.install(BankPage{std::move(menu), std::move(view)});
    _menuImages = published.images();
    published.start();
    _attachTaskViews = true;
    replacement.commit();
}
bool Desktop::bankAvailable() const {
    const auto *logs = _remotePage.get<LogScreenPage>();
    const bool atBank = bankMenu() || bankAccount();
    if (live() && _bankCustomer && (atBank || _remotePage.get<BankTransferPage>() || (logs && logs->isStatement())))
        return _bankCustomer->current(*_session);
    if (!live() || !_bankAccess || !matchesAccount(*_bankAccess) || !atBank)
        return false;
    const auto &model = *_session->state();
    return model.connected && !model.route.empty() && model.route.back() == _bankAccess->bank;
}
void Desktop::installBankPage(BankAction action, std::uint32_t now) {
    if (!bankAvailable())
        throw std::runtime_error("Bank grant changed before page publication");
    auto access = _bankAccess;
    auto customer = _bankCustomer;
    const auto address = customer ? customer->bank : access->bank;
    auto removed = _remotePage.registrations();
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
    if (action == BankAction::Transfer || action == BankAction::Repay || action == BankAction::Borrow) {
        if (!customer) throw std::logic_error("Transfers require a canonical customer login");
        std::optional<LoanOperation> loan;
        if (action != BankAction::Transfer)
            loan = action == BankAction::Borrow ? LoanOperation::Borrow : LoanOperation::Repay;
        transfer = std::make_unique<BankTransferPage>(*_renderer, shared, _buttons, _messages, *_session, now, loan);
        transfer->draw();
    } else if (action == BankAction::Statement) {
        if (!customer) throw std::logic_error("Statements require a canonical customer login");
        statement = std::make_unique<LogScreenPage>(*_renderer, shared, _buttons, _messages, *_session, now,
                                                    LogScreenSource::BankStatement);
        statement->draw();
    } else if (action == BankAction::Account) {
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
    if (account) {
        _remotePage.install(AccountPage{std::move(account), std::move(accountView)});
    } else if (transfer) {
        _remotePage.install(std::move(transfer)).start();
    } else if (statement) {
        _remotePage.install(std::move(statement)).start();
    } else {
        auto &bank = _remotePage.install(BankPage{std::move(menu), std::move(menuView)});
        _menuImages = bank.images();
        if (_bankCustomer)
            bank.start();
    }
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
        prepareGateway(change.outcome() == ConnectionOutcome::Offline ? GatewayKind::Offline : GatewayKind::Private);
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
    auto removed = _remotePage.registrations();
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
    auto &published = _remotePage.install(BankPage{std::move(menu), std::move(view)});
    if (_bankCustomer)
        published.start();
    _menuImages = published.images();
    replacement.commit();
    if (_dialler)
        _dialler->raise();
}
Desktop::Destination Desktop::destination() const {
    if (_session->lanMainServerPage())
        return Destination::LanMainServer;
    const auto *model = _session->state();
    return model && !model->route.empty() ? destination(model->route.back()) : Destination::Unavailable;
}
Desktop::Destination Desktop::destination(std::string_view address) const {
    const auto *model = _session->state();
    if (!model || !model->findHost(address))
        return Destination::Unavailable;
    if (address == "127.0.0.1")
        return Destination::Gateway;
    if (const auto *computer = model->findComputer(address); computer && computer->security.type == 32)
        return Destination::VoicePhone;
    if (const auto kind = remoteComputerKind(*model, address)) {
        switch (*kind) {
        case RemoteComputerKind::Bank: return Destination::BankPublic;
        case RemoteComputerKind::Uplink: return Destination::InternalServices;
        case RemoteComputerKind::TestMachine: return Destination::TestMachine;
        case RemoteComputerKind::FileServer: return Destination::FileServer;
        case RemoteComputerKind::PlotPersonal: return Destination::PlotPersonal;
        case RemoteComputerKind::Academic: return Destination::Academic;
        case RemoteComputerKind::SocialSecurity: return Destination::SocialSecurity;
        case RemoteComputerKind::Criminal: return Destination::Criminal;
        case RemoteComputerKind::Mainframe: return Destination::Mainframe;
        case RemoteComputerKind::StockMarket: return Destination::StockMarket;
        case RemoteComputerKind::CompanyInternal:
        case RemoteComputerKind::LanMainServer: return Destination::CompanyInternal;
        }
    }
    if (const auto kind = publicServiceKind(*model, address)) {
        switch (*kind) {
        case PublicServiceKind::InterNic: return Destination::InterNic;
        case PublicServiceKind::Company: return Destination::CompanyPublic;
        case PublicServiceKind::LanRouter: return Destination::LanRouter;
        case PublicServiceKind::AccessTerminal: return Destination::AccessTerminal;
        case PublicServiceKind::FixedNotice: return Destination::FixedNotice;
        case PublicServiceKind::Introversion: return Destination::Introversion;
        case PublicServiceKind::Protovision: return Destination::Protovision;
        case PublicServiceKind::Andromeda: return Destination::Andromeda;
        case PublicServiceKind::Bank:
        case PublicServiceKind::StockMarket:
        case PublicServiceKind::PlotPersonal: return Destination::BankPublic;
        }
    }
    const bool publicServer = model->initializedWorld
        ? model->initializedWorld->role(address) == InitializedComputerRole::UplinkPublic
        : address == "234.773.0.666";
    return publicServer ? Destination::PublicServer : Destination::Unavailable;
}
void Desktop::requireReleasedLink(const LinkRequest &request) const {
    if (!_dispatching || _candidate || !live())
        throw std::runtime_error("Link address requires a live released-row/completion call");
    const auto *links = linksPage();
    if (_expandedActive || !links || !links->accepts(request))
        throw std::runtime_error("Released link changed before publication");
}
void Desktop::prepareConnection(Destination expected) {
    const auto &model = *_session->state();
    auto candidate = model;
    if (!_dialTarget.empty()) {
        candidate.route.resize(1);
        if (_dialTarget != candidate.route.front())
            candidate.route.push_back(_dialTarget);
    }
    const auto kind = destination(candidate.route.back());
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
    if (change.outcome() != ConnectionOutcome::Allowed)
        prepareGateway(change.outcome() == ConnectionOutcome::Offline ? GatewayKind::Offline : GatewayKind::Private);
    _nextConnection = std::make_unique<Connection>(
        Connection{candidate, model.route, _header->prepareLocation(sessionHudLocation(candidate)),
                   _map->connectionCaption(candidate.connected), model.connected, std::move(change), kind});
}
std::optional<RemoteComputerPage::Entry> Desktop::computerLanding(Destination kind) {
    switch (kind) {
    case Destination::InternalServices:
    case Destination::CompanyInternal:
    case Destination::FileServer:
        return RemoteComputerPage::Entry::UserId;
    case Destination::TestMachine:
    case Destination::Academic:
    case Destination::SocialSecurity:
    case Destination::Criminal:
        return RemoteComputerPage::Entry::Welcome;
    default:
        return {};
    }
}
void Desktop::installConnection(std::uint32_t now) {
    auto &connection = *_nextConnection;
    if (connection.change.outcome() != ConnectionOutcome::Allowed) {
        installConnectionFailure();
        return;
    }
    if (const auto entry = computerLanding(connection.destination)) {
        installComputer(now, &connection, *entry);
        return;
    }
    switch (connection.destination) {
    case Destination::Mainframe:
        installHighSecurity(now, HighSecurityPage::Kind::Parent, &connection);
        return;
    case Destination::VoicePhone:
        installVoicePhone(connection);
        return;
    case Destination::Protovision:
    case Destination::PlotPersonal:
        installPasswordScreen(now, nullptr, &connection);
        return;
    case Destination::InterNic:
    case Destination::BankPublic:
    case Destination::CompanyPublic:
    case Destination::LanRouter:
    case Destination::AccessTerminal:
    case Destination::FixedNotice:
    case Destination::StockMarket:
    case Destination::Introversion:
    case Destination::Andromeda:
        installPublicService(now, &connection);
        return;
    case Destination::Gateway:
        installPublic(PublicNavigation::Links, now, &connection);
        return;
    case Destination::PublicServer:
        installPublic(PublicNavigation::About, now, &connection);
        return;
    default:
        throw std::runtime_error("Unknown public-server page");
    }
}
Desktop::ActiveRemotePage::ActiveRemotePage() = default;
Desktop::ActiveRemotePage::~ActiveRemotePage() = default;
void Desktop::ActiveRemotePage::reset() { _page.emplace<std::monostate>(); }
bool Desktop::ActiveRemotePage::isInternalServicesChild() const {
    return get<HelpPage>() || get<NewsPage>() || get<SoftwareMarketPage>() || get<HardwareMarketPage>() ||
           get<GatewayCataloguePage>() || get<MissionBoardPage>() || get<MissionContactPage>();
}
bool Desktop::ActiveRemotePage::updatesBeforeRetainedLan() const {
    return get<HighSecurityPage>() || get<VoiceAnalysisPage>() || get<CompanyContactPage>() ||
           get<VoicePhonePage>() || get<PasswordScreenPage>() || get<RemoteComputerPage>() ||
           get<PublicServicePage>();
}
std::vector<std::shared_ptr<Button>> Desktop::ActiveRemotePage::registrations() const {
    return std::visit([](const auto &page) -> std::vector<std::shared_ptr<Button>> {
        if constexpr (std::is_same_v<std::decay_t<decltype(page)>, std::monostate>)
            return {};
        else
            return pageTarget(page)->registrations();
    }, _page);
}
bool Desktop::ActiveRemotePage::animating() const {
    return std::visit([](const auto &page) {
        if constexpr (requires { pageTarget(page)->animating(); })
            return pageTarget(page)->animating();
        else
            return false;
    }, _page);
}
void Desktop::ActiveRemotePage::update(std::uint32_t now) {
    std::visit([now](const auto &page) {
        if constexpr (requires { pageTarget(page)->update(now); })
            pageTarget(page)->update(now);
        else if constexpr (requires { pageTarget(page)->update(); })
            pageTarget(page)->update();
    }, _page);
}
bool Desktop::ActiveRemotePage::event(const SDL_Event &event, std::uint32_t now) {
    return std::visit([&](const auto &page) {
        using Page = std::decay_t<decltype(page)>;
        if constexpr (std::is_same_v<Page, std::unique_ptr<CriminalRecordPage>> ||
                      std::is_same_v<Page, std::unique_ptr<CompanyContactPage>> ||
                      std::is_same_v<Page, std::unique_ptr<PasswordScreenPage>> ||
                      std::is_same_v<Page, std::unique_ptr<RemoteComputerPage>> ||
                      std::is_same_v<Page, std::unique_ptr<PublicServicePage>>)
            return false;
        else if constexpr (requires { pageTarget(page)->event(event, now); })
            return pageTarget(page)->event(event, now);
        else
            return false;
    }, _page);
}
void Desktop::ActiveRemotePage::draw() {
    std::visit([](const auto &page) {
        if constexpr (!std::is_same_v<std::decay_t<decltype(page)>, std::monostate>)
            pageTarget(page)->draw();
    }, _page);
}
void Desktop::clearRemote() {
    if (publicService())
        _remotePage.reset();
    if (_lanNavigation && !_lanNavigation->currentLan()) _lanNavigation.reset();
    if (_remotePage)
        _remotePage.reset();
    _bankAccess.reset();
    _bankCustomer.reset();
}
void Desktop::installCompanyContacts(std::uint32_t now, std::optional<CompanyContactRole> role) {
    auto *service = publicService();
    auto *companyContacts = _remotePage.get<CompanyContactPage>();
    if (!live() || (role ? !companyContacts || !companyContacts->current() :
        !service || service->isAdministration() ||
        !((service->kind()==PublicServiceKind::Bank && !service->isWelcome()) ||
          (service->kind()==PublicServiceKind::Company && service->isWelcome()))))
        throw std::logic_error("Company contact publication requires its current source");
    std::optional<SessionLinkDiscovery> change;
    std::optional<CompanyContactPage::AddButtons> retained;
    if (role) {
        change.emplace(_session->prepareCompanyPhoneLink(companyContacts->contacts(), *role, *_shared->content));
        retained = companyContacts->afterAdding(*role);
    }
    ButtonManager::Replacement replacement(_buttons, _remotePage.registrations());
    auto next = std::make_unique<CompanyContactPage>(*_renderer, *_shared, _buttons, _messages, *_session,
        change ? change->state() : *_session->state(), now, retained);
    next->draw();
    if (change) _session->commitLinkDiscovery(*change, *_shared->content);
    clearRemote();
    _remotePage.install(std::move(next)).start();
    replacement.commit();
}
void Desktop::installVoicePhone(Connection &connection) {
    if (!live()) throw std::logic_error("Voice phone publication requires a live Desktop");
    auto removed = _remotePage.registrations();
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
    clearRemote();
    _remotePage.install(std::move(next)).start();
    replacement.commit();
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
void Desktop::installPasswordScreen(std::uint32_t now, SessionHighSecurityChange *lanReset, Connection *connection) {
    auto *service = publicService();
    auto *highSecurity = _remotePage.get<HighSecurityPage>();
    const bool protectedChild = highSecurity && highSecurity->kind() == HighSecurityPage::Kind::Parent &&
        (destination() == Destination::BankPublic || _session->lanMainServerPage() || _session->lanAuthenticationPage());
    const bool logServer = !lanReset && !connection && service && service->currentLan() &&
        _session->lanLogServerPage();
    const bool lanPassword = !connection && (lanReset || logServer || _session->lanPasswordNode()) &&
        ((service && service->currentLan()) || (_lanNavigation && _lanNavigation->currentLan()));
    const bool standalone = service &&
        ((service->kind() == PublicServiceKind::InterNic && !service->isWelcome() && !service->isAdministration()) ||
         (service->kind() == PublicServiceKind::Introversion && service->isWelcome()));
    if (!live() || (connection && lanReset) || (!connection && !protectedChild && !lanPassword && !standalone))
        throw std::logic_error("Password entry requires its current menu or authentication parent");
    auto removed=lanPassword && service ? std::vector<std::shared_ptr<Button>>{} : _remotePage.registrations();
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
        service->resetLanView();
    } else if (logServer && !_session->beginLanLogServerPassword()) {
        throw std::logic_error("LAN log-server challenge became stale");
    }
    if (_expandedActive) {_map->setAnimation(animation);_expanded->clearStatus();}
    _expandedActive=false;
    if (lanPassword) {
        if (service) _lanNavigation = _remotePage.take<PublicServicePage>();
        _lanNavigation->parkLan(true);
    }
    clearRemote();
    _remotePage.install(std::move(next)).start();
    _attachTaskViews=true;replacement.commit();
}
void Desktop::installPublicService(std::uint32_t now, Connection *connection, PublicServicePage::Entry entry) {
    const auto *links = linksPage();
    auto *service = publicService();
    const bool stockInformation = entry == PublicServicePage::Entry::Initial && service &&
        service->kind() == PublicServiceKind::StockMarket && !service->isWelcome() && !service->isAdministration();
    const auto *passwordScreen = _remotePage.get<PasswordScreenPage>();
    const auto *highSecurity = _remotePage.get<HighSecurityPage>();
    const bool fromAuthentication = passwordScreen || highSecurity;
    if (!live() ||
        (!connection && !stockInformation && !_remotePage.get<CompanyContactPage>() && !fromAuthentication &&
         !_remotePage.get<LogScreenPage>() && !_remotePage.get<HostRecordPage>() && !_remotePage.get<AccountRegistrationPage>() &&
         !(_remotePage.get<FileServerPage>() && _nextTopicAccess && destination() == Destination::PlotPersonal) &&
         !(links && links->source()==Links::Source::Directory) &&
         (!service || (!service->isWelcome() && !service->isAdministration() && !_nextTopicAccess)) &&
         !(_bankCustomer && bankAvailable())))
        throw std::logic_error("Public service publication requires its current source page");
    auto removed=_remotePage.registrations();
    if ((passwordScreen && _nextAuthentication) || (highSecurity && _nextHighSecurity))
        removed.clear();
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
        const auto *password = _remotePage.get<PasswordScreenPage>();
        if (!password || !password->current())
            throw std::runtime_error("Password source retired during destination preparation");
        _session->commitAuthentication(*_nextAuthentication);
    } else if(_nextHighSecurity) _session->commitHighSecurity(*_nextHighSecurity);
    if (_nextPersonalMailCancel) _session->commitPersonalMailCancel(*_nextPersonalMailCancel);
    if (_expandedActive) {_map->setAnimation(animation);_expanded->clearStatus();}
    _expandedActive = false;
    clearRemote();
    _remotePage.install(std::move(next)).start();
    replacement.commit();
}
void Desktop::installRemoteLinks() {
    auto *menu = computer();
    auto *service = publicService();
    const bool directory = service && service->kind() == PublicServiceKind::InterNic &&
        !service->isWelcome() && !service->isAdministration();
    const bool company = menu && !menu->isWelcome() && !menu->isUserId() &&
        !menu->isAdministration() && destination() == Destination::CompanyInternal;
    if (!live() || (!directory && !company))
        throw std::logic_error("Remote Links publication requires the InterNIC or company Internal Services menu");
    auto removed=_remotePage.registrations();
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
    _expandedActive = false;
    clearRemote();
    _remotePage.install(LinksPage{std::move(next), std::move(view)}).start();
    replacement.commit();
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
    const auto *links = linksPage();
    auto *menu = computer();
    auto *service = publicService();
    auto *highSecurity = _remotePage.get<HighSecurityPage>();
    const bool fromWelcome = menu && menu->isWelcome() && entry == RemoteComputerPage::Entry::UserId;
    const bool fromPublicLogin = service && !service->isWelcome() && entry == RemoteComputerPage::Entry::UserId &&
        (service->kind() == PublicServiceKind::Bank || service->kind() == PublicServiceKind::StockMarket);
    const bool fromMenu = menu && !menu->isUserId() && !menu->isWelcome() && _nextRemoteAccess;
    const bool fromChildWithAccess = _nextRemoteAccess &&
        (_remotePage.get<HostRecordPage>() || _remotePage.get<StockMarketPage>() ||
         _remotePage.get<AccountRegistrationPage>() || (links && links->source() == Links::Source::Company));
    const bool fromRemoteChild = fromChildWithAccess || _remotePage.isInternalServicesChild() ||
        _remotePage.get<FileServerPage>() || _remotePage.get<LogScreenPage>() || _remotePage.get<ConsolePage>() ||
        _remotePage.get<PersonRecordPage>() || _remotePage.get<CriminalRecordPage>();
    const bool fromLogin = menu && menu->isUserId() && _nextAuthentication && _nextRemoteAccess;
    if (!live() || (!connection && !highSecurity && !fromWelcome && !fromPublicLogin && !fromMenu &&
                    !fromRemoteChild && !fromLogin))
        throw std::logic_error("Remote publication requires a connection, welcome page or accepted login");
    auto removed=_remotePage.registrations();
    // High-security transactions still validate the original source registrations.
    if (highSecurity) removed.clear();
    const auto animation=_expandedActive?_expanded->animation():_map->animation();
    if (_expandedActive) {
        const auto map=_expanded->registrations(); removed.insert(removed.end(),map.begin(),map.end());
    }
    ButtonManager::Replacement replacement(_buttons,removed);
    if (_expandedActive) { replacement.attach(_map->registrations()); _mapView->draw(*_map); }
    std::optional<SessionRankings> rankings;
    if (entry == RemoteComputerPage::Entry::Rankings) {
        if (!fromMenu || !menu->isMainMenu())
            throw std::logic_error("Rankings require the current authenticated menu");
        rankings.emplace(_session->prepareRankings());
    }
    auto next=std::make_unique<RemoteComputerPage>(*_renderer,*_shared,_buttons,_messages,*_session,
        connection?connection->candidate:_nextHighSecurity?_nextHighSecurity->state():*_session->state(),now,_nextRemoteAccess,entry,
        rankings ? &rankings->standings() : nullptr);
    next->draw();
    if (rankings) {
        const auto *principal = _session->remotePrincipal();
        if (!live() || !principal || _nextRemoteAccess->principal != *principal ||
            _nextRemoteAccess->grantEpoch != _session->remoteAccessEpoch())
            throw std::logic_error("Rankings changed before publication");
        _session->commitRankings(*rankings);
    }
    if (connection) {
        _session->commitConnection(connection->change);
        _header->publishLocation(std::move(connection->location));
        _map->publishConnectionCaption(std::move(connection->mapCaption));
    } else if (_nextHighSecurity) _session->commitHighSecurity(*_nextHighSecurity);
    else if (_nextAuthentication) _session->commitAuthentication(*_nextAuthentication);
    if (_expandedActive) { _map->setAnimation(animation); _expanded->clearStatus(); }
    _expandedActive=false;
    clearRemote();
    _remotePage.install(std::move(next)).start();
    // New connections create their initial page without showing hidden tasks.
    _attachTaskViews = !connection;
    replacement.commit();
}
void Desktop::installHighSecurity(std::uint32_t now, HighSecurityPage::Kind kind, Connection *connection) {
    const bool fromAuthentication = _remotePage.get<HighSecurityPage>() ||
        _remotePage.get<PasswordScreenPage>() || _remotePage.get<VoiceAnalysisPage>();
    if (!live() || (!connection && !fromAuthentication && !computer() && !publicService()))
        throw std::logic_error("High-security publication requires its source page");
    auto removed = connection ? _remotePage.registrations() : std::vector<std::shared_ptr<Button>>{};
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
    if (auto *service = publicService(); service && service->kind() == PublicServiceKind::LanRouter &&
        (_session->lanMainServerPage() || _session->lanAuthenticationPage())) {
        service->parkLan();
        _lanNavigation = _remotePage.take<PublicServicePage>();
    }
    clearRemote();
    _remotePage.install(std::move(next)).start();
    _attachTaskViews=!connection; replacement.commit();
}
void Desktop::installVoiceAnalysis(std::uint32_t now) {
    auto *highSecurity = _remotePage.get<HighSecurityPage>();
    if(!live() || !highSecurity || highSecurity->kind()!=HighSecurityPage::Kind::Parent ||
        (destination()!=Destination::BankPublic && destination()!=Destination::Mainframe && !_session->lanMainServerPage()))
        throw std::logic_error("Voice entry requires its current parent");
    ButtonManager::Replacement replacement(_buttons,{});
    auto next=std::make_unique<VoiceAnalysisPage>(*_renderer,*_shared,_buttons,_messages,*_session,*_session->state(),now,
        static_cast<std::uint32_t>(SDL_GetTicksNS()));
    next->draw();
    clearRemote();
    _remotePage.install(std::move(next)).start();
    _attachTaskViews=true;replacement.commit();
}
HighSecurityPage *Desktop::currentCypher() {
    auto *highSecurity = _remotePage.get<HighSecurityPage>();
    return live() && highSecurity && highSecurity->kind()!=HighSecurityPage::Kind::Parent &&
        highSecurity->presentation()->active()?highSecurity:nullptr;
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
        auto *page = _lanNavigation ? _lanNavigation.get() : publicService();
        if (!page) return;
        try { page->toggleLanView(); }
        catch (const std::exception &error) { record("desktop.lan-view", error.what()); }
    });
    return text;
}
void Desktop::installMarket(std::uint32_t now) {
    auto removed=_remotePage.registrations();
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
    clearRemote();
    _remotePage.install(std::move(next)).start();
    replacement.commit();
}
void Desktop::installHardwareMarket() {
    auto removed = _remotePage.registrations();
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
    _remotePage.install(std::move(next));
    replacement.commit();
}
void Desktop::prepareNavigationPublication() {
    if (_candidate)
        throw std::runtime_error("Desktop start must supply a remote page");
    _sounds.preparePublication();
}
void Desktop::installFiles(std::uint32_t now, SessionAuthentication *authentication,
                           const RetainedLanMenuChoice *choice) {
    prepareNavigationPublication();
    auto removed = _remotePage.registrations();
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
    auto next = std::make_unique<FileServerPage>(*_renderer, *_shared, _buttons, _messages, *_session, now,
                                                 authentication, choice);
    next->draw();
    if (authentication)
        _session->commitAuthentication(*authentication);
    else
        _session->recordFileServerEntry(choice);
    if (_expandedActive) {
        _map->setAnimation(animation);
        _expanded->clearStatus();
    }
    _expandedActive = false;
    clearRemote();
    _remotePage.install(std::move(next)).start();
    replacement.commit();
}
void Desktop::installLogs(std::uint32_t now, SessionAuthentication *authentication,
                          const RetainedLanMenuChoice *choice) {
    prepareNavigationPublication();
    // A pending password grant still requires its registered source page.
    auto removed = authentication ? std::vector<std::shared_ptr<Button>>{} : _remotePage.registrations();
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
                                                LogScreenSource::Computer, authentication, choice);
    next->draw();
    if (authentication)
        _session->commitAuthentication(*authentication);
    if (_expandedActive) {
        _map->setAnimation(animation);
        _expanded->clearStatus();
    }
    _expandedActive = false;
    clearRemote();
    _remotePage.install(std::move(next)).start();
    replacement.commit();
}
void Desktop::installConsole(std::uint32_t now, const RetainedLanMenuChoice *choice) {
    prepareNavigationPublication();
    auto change = _session->prepareConsoleEntry(choice);
    auto removed = _remotePage.registrations();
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
    auto next = std::make_unique<ConsolePage>(*_renderer, *_shared, _buttons, _messages, *_session, now, choice);
    next->draw();
    _session->commitConsole(change);
    if (_expandedActive) {
        _map->setAnimation(animation);
        _expanded->clearStatus();
    }
    _expandedActive = false;
    clearRemote();
    _remotePage.install(std::move(next)).start();
    replacement.commit();
}
void Desktop::installRecords(std::uint32_t now) {
    auto removed=_remotePage.registrations();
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
    if (destination()==Destination::BankPublic || destination()==Destination::CompanyInternal) {
        change.emplace(_session->prepareHostRecords(*_shared->content));
        host=std::make_unique<HostRecordPage>(*_renderer,*_shared,_buttons,_messages,*_session,change->view(),now);
        host->draw();
    } else if (destination()==Destination::Criminal) {
        criminal=std::make_unique<CriminalRecordPage>(*_renderer,*_shared,_buttons,_messages,*_session,now);
        criminal->draw();
    } else {
        next=std::make_unique<PersonRecordPage>(*_renderer,*_shared,_buttons,_messages,*_session,
            destination()==Destination::SocialSecurity?PersonRecordKind::SocialSecurity:PersonRecordKind::Academic,now,
            destination()==Destination::SocialSecurity?_socialScanTick:_academicScanTick);
        next->draw();
    }
    if (change) _session->commitHostRecords(*change,*_shared->content);
    if (_expandedActive) { _map->setAnimation(animation); _expanded->clearStatus(); }
    _expandedActive=false;
    clearRemote();
    if (host) _remotePage.install(std::move(host)).start();
    else if (criminal) _remotePage.install(std::move(criminal)).start();
    else _remotePage.install(std::move(next)).start();
    _attachTaskViews=true;
    replacement.commit();
}
void Desktop::installStockQuotes() {
    auto removed = _remotePage.registrations();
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
    _remotePage.install(std::move(next)).start();
    replacement.commit();
}
void Desktop::installAccountRegistration() {
    auto *service = publicService();
    const bool confirm = _nextRegistration.has_value();
    const bool bank = _registrationService == AccountRegistrationPage::Service::Bank;
    const auto kind = bank ? PublicServiceKind::Bank : PublicServiceKind::StockMarket;
    const auto *registration = _remotePage.get<AccountRegistrationPage>();
    if (!live() || destination() != (bank ? Destination::BankPublic : Destination::StockMarket) ||
        (confirm ? !registration || !registration->current() || registration->confirmation() ||
                       registration->service() != _registrationService
                 : !service || service->kind() != kind || service->isWelcome() || service->isAdministration()))
        throw std::logic_error("Account registration publication lost its source");
    auto removed = _remotePage.registrations();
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
    _remotePage.install(std::move(next)).start();
    replacement.commit();
}
void Desktop::installBoard(std::uint32_t now) {
    auto removed = _remotePage.registrations();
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
    _remotePage.install(std::move(next)).start();
    replacement.commit();
}
void Desktop::installContact(std::uint32_t id, std::uint32_t now) {
    auto *board = _remotePage.get<MissionBoardPage>();
    if (!board || !live() || _messages.visible())
        return;
    auto start = _session->prepareMissionContact(id, *_shared->content);
    const auto outcome = start.outcome();
    if (outcome != MissionContactOutcome::Eligible && outcome != MissionContactOutcome::CriminalRefusal) {
        board->showContactOutcome(outcome);
        return;
    }

    ButtonManager::Replacement replacement(_buttons, _remotePage.registrations());
    auto next = std::make_unique<MissionContactPage>(*_renderer, *_shared, _buttons, _messages, *_session, id, outcome, now);
    next->draw();

    _session->commitMissionContact(start);
    clearRemote();
    _remotePage.install(std::move(next)).start();
    replacement.commit();
}
void Desktop::answerContact(MissionContactQuestion question, std::uint32_t now) {
    auto *contact = _remotePage.get<MissionContactPage>();
    if (!contact || !live() || _messages.visible())
        return;
    try {
        auto change = _session->prepareMissionContactQuestion(question);
        const auto outcome = change.outcome();
        const auto commitContact = [&] {
            _session->commitMissionContact(change);
        };
        if (outcome != MissionContactOutcome::Agreed && outcome != MissionContactOutcome::Refused) {
            contact->answer(question, change, commitContact);
            return;
        }

        auto notifications = prepareWorldPresentation(change.state());
        ButtonManager::Replacement replacement(_buttons, _remotePage.registrations());
        auto next = std::make_unique<MissionBoardPage>(*_renderer, *_shared, _buttons, _messages, *_session, now);
        next->publishWorld(change.state(), commitContact);

        clearRemote();
        _remotePage.install(std::move(next)).start();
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
    auto removed = _remotePage.registrations();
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
    _remotePage.install(std::move(next)).start();
    replacement.commit();
}
void Desktop::installNews() {
    auto removed = _remotePage.registrations();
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
    _remotePage.install(std::move(next)).start();
    replacement.commit();
}
void Desktop::installGateways(std::uint32_t now) {
    if (_gatewayDefinitions.entries().empty()) _gatewayDefinitions.load(*_shared->resources);
    auto removed = _remotePage.registrations();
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
    _remotePage.install(std::move(next)).start();
    replacement.commit();
}
std::unique_ptr<Desktop::PublicPage> Desktop::preparePublic(PublicNavigation page, std::uint32_t now) {
    auto next = std::make_unique<PublicPage>();
    const auto &shared = *_shared;
    const auto &fonts = shared.assets->fonts;
    const auto &theme = shared.assets->theme;
    if (page == PublicNavigation::About) {
        next->about = std::make_unique<PublicServerAbout>(shared.data, shared.content->catalogs(), shared.locale, fonts,
                                                          shared.localized, now, _buttons, _messages);
        next->aboutView = std::make_unique<PublicServerAboutView>(*_renderer, fonts, theme);
    } else if (page == PublicNavigation::Menu) {
        next->menu = std::make_unique<PublicServerMenu>(shared.data, shared.content->catalogs(), shared.locale, fonts,
                                                        shared.localized, now, shared.resources.get(), _buttons,
                                                        _messages, _menuImages);
        next->menuView = std::make_unique<PublicServerMenuView>(*_renderer, fonts, theme, *next->menu);
    } else if (page == PublicNavigation::Membership) {
        next->membership = std::make_unique<PublicServerMembership>(shared.data, shared.content->catalogs(), shared.locale, fonts,
                                                                    shared.localized, now, _buttons, _messages);
        next->membershipView = std::make_unique<PublicServerMembershipView>(*_renderer, fonts, theme);
    } else if (page == PublicNavigation::Registration) {
        next->registration = std::make_unique<PublicRegistrationForm>(*_renderer, shared, _buttons, _messages);
    } else
        throw std::runtime_error("Unknown public-server page");
    next->draw();
    return next;
}
void Desktop::installPublic(PublicNavigation page, std::uint32_t now, Connection *connection) {
    if (!live() || (connection && (_session->state()->connected != connection->connectedBefore ||
                                   _session->state()->route != connection->before)))
        throw std::runtime_error("Connection source changed before publication");
    auto removed = _remotePage.registrations();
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
    if (page == PublicNavigation::Links) {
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
    if (nextLinks) {
        _remotePage.install(LinksPage{std::move(nextLinks), std::move(nextLinksView)}).start();
    } else {
        auto &page = _remotePage.install(std::move(nextPublic));
        if (page.menu)
            _menuImages = page.menu->images();
    }
    replacement.commit();
    if (_dialler)
        _dialler->raise();
}
void Desktop::installDial(const LinkRequest *link) {
    if (!live() || _session->state()->route != _nextDialRoute || _nextDialRoute.empty() ||
        (!_nextConnection && _session->state()->connected))
        throw std::runtime_error("Dial source changed before publication");
    if (_nextConnection) {
        if (_session->state()->connected != _nextConnection->connectedBefore)
            throw std::runtime_error("Dial connection source changed before publication");
        if (link) {
            requireReleasedLink(*link);
            if (link->address != _nextDialTarget || destination(_nextDialTarget) == Destination::Unavailable)
                throw std::runtime_error("Quick-link source changed before publication");
        }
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
    dispatch(DialCompletion{}, now);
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
void Desktop::publishLocalNavigation(const LocalNavigation &navigation, std::uint32_t now) {
    const auto *toolbar = std::get_if<HudAction>(&navigation);
    const auto *layout = std::get_if<LayoutAction>(&navigation);
    const auto *notification = std::get_if<NotificationRequest>(&navigation);
    const bool closePane = (toolbar && (*toolbar == HudAction::None || (*toolbar == HudAction::SendMail && _composer))) ||
                           (notification && notification->close);
    const bool changeLayout = layout && (*layout == LayoutAction::Close || !_layout);
    if (notification && !notification->close && !_notifications->current(notification->entry)) {
        throw std::runtime_error(notification->entry.kind == NotificationKind::Message
            ? "Mail selection requires its current notification" : "Mission selection requires its current notification");
    }
    if (closePane || changeLayout)
        _sounds.stage(PlaySound{"sounds/close.wav", 0.25f});
    _sounds.preparePublication();

    if (closePane) {
        installLocal(HudAction::None);
    } else if (toolbar) {
        if (*toolbar == HudAction::Software)
            toggleSoftware(now);
        else if (*toolbar == HudAction::SendMail)
            installComposer();
        else
            installLocal(*toolbar);
    } else if (layout) {
        if (changeLayout)
            installLayout(*layout == LayoutAction::Open);
    } else if (notification) {
        if (notification->entry.kind == NotificationKind::Message)
            installMail(notification->entry);
        else
            installMission(notification->entry);
    } else {
        installComposer(&std::get<MailReplyRequest>(navigation));
    }
}
void Desktop::toggleSoftware(std::uint32_t now) {
    if (_software && _software->visible()) {
        _software.reset();
        return;
    }
    ButtonManager::Replacement replacement(_buttons, std::span<const std::shared_ptr<Button>>{});
    auto next = std::make_unique<SoftwareLauncher>(*_renderer, _shared->data, *_shared->content, _shared->locale,
        _shared->assets->fonts, _shared->assets->theme, _buttons, _messages, *_session, now, _shared->localized,
        ScriptCancellation{}, [this](const auto &selection) { return launchSoftware(selection, _now); });
    next->draw();
    _software = std::move(next);
    replacement.commit(ButtonManager::Replacement::Interaction::Retain);
}
void Desktop::installLocal(HudAction pane) {
    if (pane == HudAction::None) {
        retireLocal();
    } else {
        const auto controls = localRegistrations();
        ButtonManager::Replacement replacement(_buttons, controls);
        if (pane == HudAction::ConnectionAnalysis) {
            if (!ownsConnectionAnalysis(*_session->state()))
                throw std::logic_error("Connection Analysis requires the purchased HUD upgrade");
            auto next = std::make_unique<ConnectionAnalysisPane>(*_renderer, *_shared, _buttons, _messages, *_session, _now);
            next->draw();
            retireLocal();
            _analysis = std::move(next);
        } else if (pane == HudAction::Status) {
            auto next =
                std::make_unique<StatusPane>(_shared->data, *_shared->content, _shared->locale, _shared->assets->fonts,
                                             _buttons, _messages, *_session, _now, _shared->localized);
            auto view = std::make_unique<StatusPaneView>(*_renderer, _shared->assets->fonts, _shared->assets->theme);
            view->draw(*next);
            retireLocal();
            _status = std::move(next);
            _statusView = std::move(view);
        } else if (pane == HudAction::Memory) {
            auto next = std::make_unique<MemoryPane>(
                *_renderer, _shared->data, *_shared->content, _shared->locale, _shared->assets->fonts,
                _shared->assets->theme, _buttons, _messages, *_session, *_shared->resources,
                _memory ? _memory->viewState() : _memoryState, _now, _shared->localized);
            next->draw();
            retireLocal();
            _memory = std::move(next);
        } else if (pane == HudAction::Hardware) {
            if (!_session->state()->gateway.snapshot && _gatewayDefinitions.entries().empty())
                _gatewayDefinitions.load(*_shared->resources);
            const auto *definition = _session->state()->gateway.resolveDefinition(_gatewayDefinitions);
            if (!definition)
                throw std::runtime_error("Selected gateway definition is missing");
            auto next = std::make_unique<HardwarePane>(_shared->data, *_shared->content, _shared->locale,
                                                       _shared->assets->fonts, _buttons, _messages, *_session,
                                                       *definition, _now, _shared->localized);
            auto view = std::make_unique<HardwarePaneView>(*_renderer, _shared->assets->fonts, _shared->assets->theme);
            view->draw(*next);
            retireLocal();
            _hardware = std::move(next);
            _hardwareView = std::move(view);
        } else if (pane == HudAction::Finance) {
            auto next =
                std::make_unique<FinancePane>(_shared->data, *_shared->content, _shared->locale, _shared->assets->fonts,
                                              _buttons, _messages, *_session, _shared->localized);
            auto view = std::make_unique<FinancePaneView>(*_renderer, _shared->assets->fonts, _shared->assets->theme);
            view->draw(*next);
            retireLocal();
            _finance = std::move(next);
            _financeView = std::move(view);
        } else {
            throw std::logic_error("Unsupported local pane");
        }
        replacement.commit();
    }
    _toolbar->setSelection(pane);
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
void Desktop::installComposer(const MailReplyRequest *reply) {
    if (reply) {
        const auto &entry = reply->entry;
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
        reply ? &reply->fields : nullptr);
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
    if (_effect == Effect::CustomerBank) {
        installCustomerBank(now);
        return;
    }
    if (_effect == Effect::Bank) {
        installBank(now);
        return;
    }
    if (_effect == Effect::Connect) {
        installConnection(now);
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
    if (_effect == Effect::PasswordScreen) {installPasswordScreen(now);return;}
    if (_effect == Effect::LanNodeStatus) {
        if (!_lanNavigation || !_lanNavigation->currentLan() || !_nextAuthentication || !_session->lanPasswordNode())
            throw std::logic_error("LAN node status requires its accepted password");
        _session->commitAuthentication(*_nextAuthentication);
        clearRemote();
        _remotePage.install(std::move(_lanNavigation)).resumeLanAfterAuthentication();
        _buttons.resetInteraction();
        return;
    }
    if (_effect == Effect::LanAuthenticationStatus) {
        if (!_lanNavigation || !_lanNavigation->currentLan() || !_nextHighSecurity || !_session->lanAuthenticationPage())
            throw std::logic_error("LAN authentication status requires its current server");
        _session->commitHighSecurity(*_nextHighSecurity);
        clearRemote();
        _remotePage.install(std::move(_lanNavigation)).resumeLanAfterAuthentication();
        _buttons.resetInteraction();
        return;
    }
    if (_effect == Effect::LanLocks) {
        auto *service = publicService();
        if (!service || !_nextHighSecurity || !_staged)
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
                if (navigation == SessionHighSecurityChange::LanNavigation::ResetToEntry) service->resetLanView();
                else if (navigation == SessionHighSecurityChange::LanNavigation::OpenView) service->openLanView();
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
    if (_effect == Effect::RemoteDenied) { computer()->invalidCredentials(now); return; }
    if (_effect == Effect::RemoteUserId) { installComputer(now); return; }
    if (_effect==Effect::HighParent) {installHighSecurity(now,HighSecurityPage::Kind::Parent);return;}
    if (_effect==Effect::Cypher) {installHighSecurity(now,HighSecurityPage::Kind::Cypher);return;}
    if (_effect==Effect::VoiceAnalysis) {installVoiceAnalysis(now);return;}
    if (_effect==Effect::AdministrationCypher) {installHighSecurity(now,HighSecurityPage::Kind::AdministrationCypher);return;}
    if (_effect==Effect::HighDenied) {
        auto *security = _remotePage.get<HighSecurityPage>();
        auto status = security->prepareStatus(_nextHighSecurity->state());
        _session->commitHighSecurity(*_nextHighSecurity);
        security->publishStatus(std::move(status));
        return;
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
    if (_effect == Effect::Message) {
        if (auto *page = publicPage(); _messageOwner == MessageOwner::Public && page)
            page->message(_staged->first, _staged->second, now);
        else if (auto *bank = bankMenu(); _messageOwner == MessageOwner::Bank && bank)
            bank->showMessage(_staged->first, _staged->second, now);
        else if (auto *account = bankAccount(); _messageOwner == MessageOwner::Bank && account)
            account->showMessage(_staged->first, _staged->second, now);
        else if (auto *service = publicService(); _messageOwner == MessageOwner::PublicService && service)
            service->showMessage(_staged->first,_staged->second,now);
        else
            _messages.showError(_staged->first, _staged->second, now);
        return;
    }
    if (_effect == Effect::Links || _effect == Effect::LinksWithTutorial) {
        installMap(false);
        if (_effect == Effect::LinksWithTutorial)
            startTutorial(now);
        clearRemote();
        auto &links = _remotePage.install(std::move(*_nextLinks));
        if (_started)
            links.start();
        return;
    }
    if (_effect != Effect::Gateway)
        return;
    ButtonManager::Replacement replacement(_buttons, _remotePage.registrations());
    registerGateway(*_nextGateway);
    installMap(false);
    clearRemote();
    _remotePage.install(std::move(_nextGateway));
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
    const bool disconnected = page.kind == GatewayKind::Disconnected;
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
                                                 : page.kind == GatewayKind::Started ? "okbutton 7 0 127.0.0.1"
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
        const auto action = page.second ? (i ? GatewayAction::SkipTutorial : GatewayAction::RunTutorial) :
                                          GatewayAction::Continue;
        b->on(PointerAction::Up, [this, action](Button &) { request(action, _now); });
    }
    if (page.lost)
        page.lost->control = passive("disconnectedscreen_loginslost", page.lost->text.bounds, page.lost->text.text);
}
void Desktop::installConnectionFailure() {
    if (!live() || !_nextConnection || !_nextGateway || !_nextGateway->messageScreen)
        throw std::logic_error("Connection failure requires its prepared result and screen");
    auto removed = _remotePage.registrations();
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
    _remotePage.install(std::move(_nextGateway));
    replacement.commit();
}
void Desktop::installDisconnection(const std::function<void()> &publishRemote) {
    if (!live() || !_nextDisconnect || !_nextGateway || (!_session->state()->connected && !publishRemote) ||
        _session->state()->route != _nextDisconnect->before)
        throw std::runtime_error("Disconnect source changed before publication");
    auto removed = _remotePage.registrations();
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
    _remotePage.install(std::move(_nextGateway));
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
    auto *gateway = gatewayPage();
    if (!gateway || !gateway->reveal || _navigationFailed)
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
        update(*gateway->reveal, *gateway->message, gateway->text[2], gateway->controls[2]);
        if (gateway->lost) {
            auto &lost = *gateway->lost;
            update(*lost.reveal, lost.message, lost.text, lost.control);
        }
    } catch (const std::exception &why) {
        navigationFailure(why, now);
    }
}
void Desktop::Gateway::draw() const {
    auto *renderer = desktop._renderer;
    const bool clipped = SDL_RenderClipEnabled(renderer);
    SDL_Rect old{};
    check(SDL_GetRenderClipRect(renderer, &old));
    SDL_BlendMode blend;
    check(SDL_GetRenderDrawBlendMode(renderer, &blend));
    struct Restore {
        SDL_Renderer *r;
        bool clipped;
        SDL_Rect clip;
        SDL_BlendMode blend;
        ~Restore() {
            SDL_SetRenderClipRect(r, clipped ? &clip : nullptr);
            SDL_SetRenderDrawBlendMode(r, blend);
        }
    } restore{renderer, clipped, old, blend};
    check(SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE));

    if (lost) desktop._gatewayPainter.draw(lost->text);
    for (unsigned i = 0; i < (second ? 5U : 4U); ++i) {
        const auto &part = text[i];
        if (i < 3) {
            desktop._gatewayPainter.draw(part);
            continue;
        }
        const auto b = part.bounds;
        const auto offset = kind == GatewayKind::Disconnected || messageScreen ? 0U : 1U;
        const auto button = controls.empty() ? std::shared_ptr<Button>{} : controls[i + offset];
        const auto appearance = desktop._buttons.state(button);
        check(SDL_SetRenderClipRect(renderer, &b));
        desktop._gatewayBackgrounds.button(b, appearance);
        if (part.legacy) {
            const auto width = desktop._shared->assets->fonts.get(FontRole::Small).layoutLegacy(part.text).width;
            desktop._gatewayLegacy.drawLegacy(part.text, b.x + b.w / 2 - width / 2, b.y + b.h / 2 + 2,
                                              desktop._shared->assets->theme.color("DefaultText").rgb());
        } else
            desktop._gatewayPainter.draw(part);
    }
}
void Desktop::consume(std::uint32_t now) {
    if (auto *voice = _remotePage.get<VoiceAnalysisPage>(); voice && voice->takeAccessRequest())
        request(VoiceAccess{}, now);
    if (auto *contacts = _remotePage.get<CompanyContactPage>())
        if (auto request = contacts->takeRequest())
            this->request(*request, now);
    if (auto *password = _remotePage.get<PasswordScreenPage>()) {
        if (auto error = password->takeError()) record("desktop.password-screen", *error);
        if (auto attempt = password->takeAttempt())
            request(PasswordSubmission{std::move(*attempt)}, now);
    }
    if (auto *service = publicService()) {
        if (auto error = service->takeError()) record("desktop.public-service", *error);
        if (auto request = service->takeRequest()) {
            const auto topic = *request == PublicServiceRequest::Topic ? service->requestedTopic() : std::string_view{};
            this->request(PublicServiceNavigation{*request, topic}, now);
        }
    }
    if (_lanNavigation) {
        if (auto error = _lanNavigation->takeError()) record("desktop.lan-view", *error);
        const auto action = _lanNavigation->takeRequest();
        if (action == PublicServiceRequest::LanNodePassword)
            request(LanNodePassword{}, now);
        else if (action == PublicServiceRequest::LanResume) {
            clearRemote();
            _remotePage.install(std::move(_lanNavigation)).resumeLan();
            _buttons.resetInteraction();
        }
    }
    if (auto *hardwareMarket = _remotePage.get<HardwareMarketPage>()) {
        if (auto error = hardwareMarket->takeError()) {
            record("desktop.hardware-market", *error);
            _marketFailure = true;
        }
        if (hardwareMarket->takeMenuRequest()) request(RemoteMenuReturn::HardwareMarket, now);
    }
    if (auto *gateways = _remotePage.get<GatewayCataloguePage>()) {
        if (auto error = gateways->takeError()) {
            record("desktop.gateway-catalogue", *error);
            _gatewayCatalogueFailure = true;
        }
        if (gateways->takeMenuRequest()) request(RemoteMenuReturn::GatewayCatalogue, now);
    }
    if (auto *help = _remotePage.get<HelpPage>()) {
        if (auto error = help->takeError()) { record("desktop.help", *error); _helpFailure = true; }
        if (auto mail = help->takeMailRequest()) {
            try {
                publishMail(*mail);
            } catch (const std::exception &error) {
                record("desktop.help.mail", error.what());
                _mailFailure = true;
            }
        }
        if (help->takeMenuRequest()) request(RemoteMenuReturn::Help, now);
    }
    if (auto *news = _remotePage.get<NewsPage>()) {
        if (auto error = news->takeError()) {
            record("desktop.news", *error);
            _newsFailure = true;
        }
        if (news->takeMenuRequest()) request(RemoteMenuReturn::News, now);
    }
    if (auto *board = _remotePage.get<MissionBoardPage>()) {
        if (auto id = board->takeAcceptRequest()) {
            board->accept(*id, [this](SessionMissionAdmission &admission) {
                auto notifications = prepareWorldPresentation(admission.state());
                _session->commitMissionAdmission(admission);
                if (notifications) _notifications->publishChange(*notifications);
            });
        }
        if (auto *currentBoard = _remotePage.get<MissionBoardPage>()) {
            if (auto id = currentBoard->takeContactRequest()) {
                try { installContact(*id, now); }
                catch (const std::exception &error) { record("desktop.contact.start", error.what()); _boardFailure = true; }
            }
        }
        if (auto *currentBoard = _remotePage.get<MissionBoardPage>()) {
            if (auto error = currentBoard->takeError()) { record("desktop.mission-board", *error); _boardFailure = true; }
            if (currentBoard->takeMenuRequest()) request(RemoteMenuReturn::MissionBoard, now);
        }
    }
    if (auto *contact = _remotePage.get<MissionContactPage>()) {
        if (auto question = contact->takeQuestionRequest())
            answerContact(*question, now);
        if (auto *currentContact = _remotePage.get<MissionContactPage>()) {
            if (auto error = currentContact->takeError()) { record("desktop.contact", *error); _boardFailure = true; }
        }
    }
    if (auto *criminalRecords = _remotePage.get<CriminalRecordPage>()) {
        if (auto error=criminalRecords->takeError()) { record("desktop.criminal-records",*error); _fileFailure=true; }
        if (criminalRecords->takeTaskRevealRequest()) _attachTaskViews=true;
        if (criminalRecords->takeMenuRequest()) request(RemoteMenuReturn::Criminal, now);
    }
    if (auto *records = _remotePage.get<PersonRecordPage>()) {
        if (auto error=records->takeError()) { record("desktop.records",*error); _fileFailure=true; }
        if (records->takeMenuRequest())
            request(records->kind() == PersonRecordKind::Academic ? RemoteMenuReturn::Academic :
                                                                    RemoteMenuReturn::SocialSecurity, now);
    }
    if (auto *hostRecords = _remotePage.get<HostRecordPage>()) {
        if (auto error=hostRecords->takeError()) { record("desktop.host-records",*error); _fileFailure=true; }
        if (hostRecords->takeMenuRequest()) request(RemoteMenuReturn::HostRecords, now);
    }
    if (auto *stockQuotes = _remotePage.get<StockMarketPage>()) {
        if (auto error = stockQuotes->takeError()) { record("desktop.stock-market", *error); _fileFailure = true; }
        if (stockQuotes->takeMenuRequest()) request(RemoteMenuReturn::StockQuotes, now);
    }
    if (auto *registration = _remotePage.get<AccountRegistrationPage>())
        if (const auto action = registration->takeRequest())
            request(*action, now);
    if (auto *transfer = _remotePage.get<BankTransferPage>()) {
        if (auto error = transfer->takeError()) { record("desktop.bank-transfer", *error); _fileFailure = true; }
        if (transfer->takeMenuRequest()) request(BankAction::ReturnToMenu, now);
    }
    if (auto *console = _remotePage.get<ConsolePage>()) {
        if (auto error=console->takeError()) { record("desktop.console",*error); _consoleFailure=true; }
        if (auto change = console->takeDisconnection()) publishConsoleDisconnection(*change);
        else if (auto action = console->takeRequest()) {
            if (*action == ConsoleNavigation::Menu)
                request(RemoteMenuReturn::Console, now);
            else
                request(CompactMapAction::Disconnect, now);
        }
    }
    if (auto *logs = _remotePage.get<LogScreenPage>()) {
        if (auto error = logs->takeError()) { record("desktop.logs", *error); _logsFailure = true; }
        if (logs->takeMenuRequest()) {
            if (logs->isStatement())
                request(BankAction::ReturnToMenu, now);
            else
                request(RemoteMenuReturn::Logs, now);
        }
    }
    if (auto *files = _remotePage.get<FileServerPage>()) {
        if (auto error = files->takeError()) {
            record("desktop.file-server", *error);
            _fileFailure = true;
        }
        if (files->takeMenuRequest()) request(RemoteMenuReturn::Files, now);
    }
    if (auto *market = _remotePage.get<SoftwareMarketPage>()) {
        if (auto error=market->takeError()) {
            record("desktop.software-market",*error);
            _marketFailure=true;
        }
        if (market->takeMenuRequest()) request(RemoteMenuReturn::SoftwareMarket, now);
    }
    if (auto *menu = computer()) {
        if (auto error = menu->takeError())
            record("desktop.remote-computer", *error);
        if (menu->takeUserIdRequest())
            request(RemotePageRequest::UserId, now);
        if (auto *current = computer(); current && current->takeMainMenuRequest())
            request(RemotePageRequest::MainMenu, now);
        if (auto *current = computer())
            if (auto credentials = current->takeCredentials())
                request(std::move(*credentials), now);
        if (auto *current = computer())
            if (auto operation = current->takeRequest())
                request(*operation, now);
    }
    if (auto *security = _remotePage.get<HighSecurityPage>())
        if (const auto action = security->takeRequest())
            request(*action, now);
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
    if (auto *links = linksPage())
        if (auto e = links->takeError())
            record("desktop.links", *e);
    if (_header->takeLogoffRequest())
        _logoff = true;
    if (auto action = _toolbar->takeRequest())
        request(LocalNavigation{*action}, now);
    if (_analysis && _analysis->takeCloseRequest())
        request(LocalNavigation{HudAction::None}, now);
    if (auto notification = _notifications->takeRequest(); notification && live()) {
        const auto &state = *_session->state();
        const auto [kind, index, id] = notification->entry;
        const bool current = kind == NotificationKind::Message
            ? index < state.messages.size() && state.messages[index].id == id
            : index < state.missions.size() && state.missions[index].id == id;
        if (current)
            request(LocalNavigation{*notification}, now);
    }
    if (!_layout)
        if (auto r = _map->takeRequest())
            request(*r, now);
    if (_expandedActive)
        if (auto r = _expanded->takeRequest())
            request(r->action, now);
    if (auto *bank = bankMenu()) {
        if (auto error = bank->takeError())
            record("desktop.bank-menu", *error);
        if (auto action = bank->takeRequest())
            request(*action, now);
    }
    if (auto *account = bankAccount()) {
        if (auto error = account->takeError())
            record("desktop.bank-account", *error);
        if (const auto loan = account->takeLoanRequest())
            request(*loan == LoanOperation::Borrow ? BankAction::Borrow : BankAction::Repay, now);
        else if (account->takeMenuRequest())
            request(BankAction::ReturnToMenu, now);
    }
    if (_finance) {
        if (auto error = _finance->takeError())
            record("desktop.finance", *error);
        if (auto action = _finance->takeRequest()) {
            if (action->action == FinanceAction::Close)
                request(LocalNavigation{HudAction::None}, now);
            else if (action->account)
                request(std::move(*action->account), now);
        }
    }
    if (_layout) {
        if (auto error = _layout->takeError())
            record("desktop.gateway-layout", *error);
        if (_layout->takeCloseRequest())
            request(LocalNavigation{LayoutAction::Close}, now);
    }
    if (_composer) {
        if (auto error = _composer->takeError()) record("desktop.compose", *error);
        if (!_messages.visible()) {
            if (auto draft = _composer->takeSendRequest())
                sendMail(std::move(*draft));
            else if (_composer->takeCloseRequest())
                request(LocalNavigation{HudAction::None}, now);
        }
    }
    if (_mail) {
        if (auto error = _mail->takeError()) record("desktop.mail", *error);
        if (!_messages.visible()) {
            if (auto reply = _mail->takeReplyRequest())
                request(LocalNavigation{std::move(*reply)}, now);
            else if (_mail->takeCloseRequest())
                request(LocalNavigation{HudAction::None}, now);
        }
    }
    if (_mission) {
        if (auto error = _mission->takeError()) record("desktop.mission", *error);
        if (!_messages.visible()) {
            if (auto entry = _mission->takeAbandonRequest()) abandonMission(*entry);
            else if (auto reply = _mission->takeReplyRequest())
                request(LocalNavigation{std::move(*reply)}, now);
            else if (_mission->takeCloseRequest())
                request(LocalNavigation{HudAction::None}, now);
        }
    }
    if (_status) {
        if (auto error = _status->takeError())
            record("desktop.status", *error);
        if (_status->takeCloseRequest())
            request(LocalNavigation{HudAction::None}, now);
    }
    if (_memory) {
        if (auto error = _memory->takeError())
            record("desktop.memory", *error);
        if (_memory->takeCloseRequest())
            request(LocalNavigation{HudAction::None}, now);
    }
    if (_hardware) {
        if (auto error = _hardware->takeError())
            record("desktop.hardware", *error);
        if (auto action = _hardware->takeRequest()) {
            if (*action == HardwareAction::Close)
                request(LocalNavigation{HudAction::None}, now);
            else
                request(LocalNavigation{LayoutAction::Open}, now);
        }
    }
    if (auto *links = linksPage()) {
        if (auto link = links->takeRequest())
            request(std::move(*link), now);
        if (auto *current = linksPage(); current && current->takeCloseRequest())
            request(RemoteMenuReturn::LinkList, now);
    }
    if (auto *page = publicPage()) {
        if (auto error = page->takeError())
            record("public-server", *error);
        if (auto action = page->takeRequest())
            request(*action, now);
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
    if (auto *service = publicService(); service && service->isSimulation()) {
        service->event(event, now);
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
    if (capturedEvent && std::ranges::any_of(_taskWindows.ofType<TutorialDaemon>(), [](const auto *view) {
            return view->capturingPointer();
        })) {
        _buttons.event(*_renderer, event, PointerRouting::TrackOnly);
        for (auto *view : _taskWindows.ofType<TutorialDaemon>()) view->pointerEvent(event, _messages.visible());
        serviceTasks(now);
        return;
    }
    _header->setEventTime(now);
    for (auto *view : _taskWindows.ofType<DecypherWindow>()) view->setEventTime(now);
    for (auto *view : _taskWindows.ofType<VoiceAnalyserWindow>()) view->setEventTime(now);
    for (auto *view : _taskWindows.ofType<RevelationTrackerWindow>()) view->event(event);
    _notifications->setEventTime(now);
    _map->setEventTime(now);
    if (auto *service = publicService())
        service->setEventTime(now);
    if (_lanNavigation)
        _lanNavigation->setEventTime(now);
    if (_expandedActive)
        _expanded->setEventTime(now);
    if (auto *links = linksPage())
        links->setEventTime(now);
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
    if (auto *bank = bankMenu())
        bank->setEventTime(now);
    if (auto *account = bankAccount())
        account->setEventTime(now);
    if (auto *contact = _remotePage.get<MissionContactPage>()) contact->setEventTime(now);
    for (auto *tool : _taskWindows.ofType<FileToolWindow>()) {
        tool->synchronize(sessionFileToolInteraction(*_session, tool->task()));
        tool->setEventTime(now);
    }
    for (auto *tool : _taskWindows.ofType<FileToolWindow>())
        if (tool->event(event)) {
            serviceErrors(now);
            serviceTasks(now);
            return;
        }
    for (auto *tool : _taskWindows.ofType<IpLookupWindow>())
        if (tool->event(event, now)) {
            consume(now);
            serviceErrors(now);
            serviceTasks(now);
            return;
        }
    if (auto *criminal = _remotePage.get<CriminalRecordPage>(); criminal && criminal->event(event, now)) {
        consume(now);
        serviceTasks(now);
        serviceErrors(now);
        return;
    }
    if (auto *contacts = _remotePage.get<CompanyContactPage>(); contacts && contacts->event(event, now)) {
        consume(now);
        serviceErrors(now);
        return;
    }
    if (_remotePage.event(event, now)) {
        consume(now);
        serviceErrors(now);
        return;
    }
    const bool enter = event.type == SDL_EVENT_KEY_DOWN && (event.key.key == SDLK_RETURN || event.key.key == SDLK_KP_ENTER);
    if (_composer) {
        _composer->setEventTime(now);
        if (!enter && _composer->event(event)) { consume(now); serviceErrors(now); return; }
    }
    if (auto *account = bankAccount(); event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_ESCAPE &&
        account && !_messages.visible()) {
        if (_session->state()->speed) {
            account->escape();
            consume(now);
            serviceErrors(now);
        }
        return;
    }
    if (auto *page = publicPage(); enter && page && (page->about || page->membership) && !_messages.visible()) {
        if (_session->state()->speed) {
            page->enter(*_renderer, event, now);
            consume(now);
        }
        return;
    }
    if (const auto *gateway = gatewayPage(); enter && gateway && !_messages.visible() &&
        (gateway->kind == GatewayKind::Disconnected || gateway->messageScreen)) {
        if (_session->state()->speed)
            request(GatewayAction::Continue, now);
        return;
    }
    if (auto *menu = computer(); menu && (menu->isUserId() || menu->isWelcome()) && enter && !_messages.visible()) {
        menu->event(event,now); consume(now); serviceErrors(now); return;
    }
    if (auto *service = publicService(); service && (service->isWelcome() || service->isTopic()) && enter && !_messages.visible()) {
        if (_session->state()->speed) {service->event(event,now);consume(now);serviceErrors(now);}
        return;
    }
    if (auto *password = _remotePage.get<PasswordScreenPage>(); password && password->event(event, now)) {
        consume(now);serviceErrors(now);serviceTasks(now);return;
    }
    if (_composer && enter && _composer->event(event)) { consume(now); serviceErrors(now); return; }
    if (auto *links = linksPage())
        links->event(event, now);
    else if (auto *menu = computer())
        menu->event(event, now);
    else if (auto *stockQuotes = _remotePage.get<StockMarketPage>())
        stockQuotes->event(event);
    else if (auto *registration = _remotePage.get<AccountRegistrationPage>())
        registration->event(event);
    else if (auto *page = publicPage(); page && page->registration && !_messages.visible()) {
        if (!enter || _session->state()->speed)
            page->registration->event(event);
    }
    else
        _buttons.event(*_renderer, event);
    for (auto *view : _taskWindows.ofType<TutorialDaemon>()) view->pointerEvent(event, _messages.visible());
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
    if (auto *service = publicService()) service->dispatchLanRadioTimers(now);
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
    if (auto *links = linksPage(); links && _session->state()->speed)
        links->update(now);
    if (auto *page = publicPage())
        page->update(now, _buttonAnimations);
    if (auto *bank = bankMenu())
        bank->update(now);
    if (_remotePage.updatesBeforeRetainedLan())
        _remotePage.update(now);
    if (_lanNavigation) _lanNavigation->update(now);
    if (!_remotePage.updatesBeforeRetainedLan())
        _remotePage.update(now);
    if (auto *account = bankAccount(); account && _session->state()->speed)
        account->update(now);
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
    if (!_notifications->current(entry)) { request(LocalNavigation{HudAction::None}, _now); return; }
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
                        ButtonManager::Replacement replacement(_buttons, _remotePage.registrations());
                        auto notice = std::make_unique<PublicServicePage>(*_renderer, *_shared, _buttons, _messages,
                            *_session, *after, _now);
                        notice->draw();
                        publish();
                        clearRemote();
                        _remotePage.install(std::move(notice)).start();
                        replacement.commit();
                    } else if (entryKind == RemoteComputerKind::Mainframe) {
                        ButtonManager::Replacement replacement(_buttons, _remotePage.registrations());
                        auto parent = std::make_unique<HighSecurityPage>(*_renderer, *_shared, _buttons, _messages,
                            *_session, *after, HighSecurityPage::Kind::Parent, _now,
                            static_cast<std::uint32_t>(SDL_GetTicksNS()));
                        parent->draw();
                        publish();
                        clearRemote();
                        _remotePage.install(std::move(parent)).start();
                        _attachTaskViews = true;
                        replacement.commit();
                    } else if (const auto *currentMenu = computer(); reopenSignIn ||
                               (change.dispatchesWorld() && currentMenu && currentMenu->isMainMenu() &&
                               after->campaignVersionReportEntries() != _session->state()->campaignVersionReportEntries() &&
                               destination() == Destination::InternalServices && _session->remotePrincipal())) {
                        ButtonManager::Replacement replacement(_buttons, _remotePage.registrations());
                        auto access = reopenSignIn ? std::nullopt
                            : std::optional{remoteMenuAccess(RemoteComputerPage::Entry::UserId, after)};
                        auto menu = std::make_unique<RemoteComputerPage>(*_renderer, *_shared, _buttons, _messages,
                            *_session, *after, _now, std::move(access));
                        menu->draw();
                        publish();
                        clearRemote();
                        _remotePage.install(std::move(menu)).start();
                        replacement.commit();
                    } else if (auto *service = publicService(); service && service->isPersonalMail() && !mailDeliveries.empty())
                        service->publishPersonalMail(*after, mailDeliveries, publish);
                    else if (auto *board = _remotePage.get<MissionBoardPage>(); change.dispatchesWorld() && board)
                        board->publishWorld(*after, publish);
                    else if (auto *files = _remotePage.get<FileServerPage>(); change.dispatchesWorld() && files)
                        files->publishWorld(*after, publish);
                    else if (auto *logs = _remotePage.get<LogScreenPage>(); change.dispatchesWorld() && logs)
                        logs->publishWorld(*after, publish);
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
    if (auto *phone = _remotePage.get<VoicePhonePage>()) {
        auto commands = phone->takeSoundCommands();
        result.insert(result.end(), std::make_move_iterator(commands.begin()), std::make_move_iterator(commands.end()));
    }
    if (auto *market = _remotePage.get<SoftwareMarketPage>()) {
        auto commands=market->takeSoundCommands();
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
    return !live() || _session->state()->connected || _hardware || _status || !_taskWindows.empty() || animating();
}
bool Desktop::animating() const {
    return live() &&
           (_session->state()->speed || _worldUpdates.backgroundPending() || _cpu->animating() ||
            std::ranges::any_of(_taskWindows.ofType<FileToolWindow>(), [](const auto *view) { return view->animating(); }) ||
            std::ranges::any_of(_taskWindows.ofType<VoiceAnalyserWindow>(), [](const auto *view) { return view->animating(); }) ||
            std::ranges::any_of(_taskWindows.ofType<IpLookupWindow>(), [](const auto *view) { return view->animating(); }) ||
            std::ranges::any_of(_taskWindows.ofType<TraceTrackerWindow>(), [](const auto *view) { return view->animating(); }) ||
            std::ranges::any_of(_taskWindows.ofType<ProgressToolWindow>(), [](const auto *view) { return view->animating(); }) ||
            std::ranges::any_of(_taskWindows.ofType<DecypherWindow>(), [](const auto *view) { return view->animating(); }) ||
            std::ranges::any_of(_taskWindows.ofType<TutorialDaemon>(), [](const auto *view) { return view->animating(); }) ||
            (_expandedActive && _expanded->animating()) || (_composer && _composer->animating()) ||
            (_mail && _mail->animating()) || (_mission && _mission->animating()) ||
            (_software && _software->animating()) || (_analysis && _analysis->animating()) || _toolbar->animating() || _notifications->animating() ||
            _remotePage.animating() ||
            (_lanNavigation && _lanNavigation->animating()) ||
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
    for (auto *tutorial : _taskWindows.ofType<TutorialDaemon>()) tutorial->appendHintBounds(flashBounds);
    _buttonFlash.draw(*_renderer, flashBounds, _now);
    if (!_layout)
        _mapView->draw(*_map);
    _toolbarView->draw(*_toolbar);
    _headerView->draw(*_header);
    _cpuView->draw(*_cpu);
    _quicksaves.draw();
    _notificationView->draw(*_notifications);
    const auto *service = publicService();
    if (_remotePage && (!service || !service->isSimulation()))
        _remotePage.draw();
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
    _taskWindows.draw();
    if (auto *service = publicService(); service && service->isSimulation()) service->draw();
    _tooltips.draw(_buttons);
    _messageView.draw(_messages);
}
TutorialObservation Desktop::tutorialObservation() const {
    auto *menu = computer();
    const auto pane = _hardware   ? TutorialPane::Hardware
                      : _memory   ? TutorialPane::Memory
                      : _status   ? TutorialPane::Status
                      : _finance  ? TutorialPane::Finance
                      : _mail     ? TutorialPane::Mail
                      : _mission  ? TutorialPane::Mission
                      : _composer ? TutorialPane::Composer
                                  : TutorialPane::None;
    auto page = TutorialRemotePage::None;
    if (menu) {
        if (menu->isWelcome())
            page = TutorialRemotePage::Welcome;
        else if (menu->isUserId())
            page = TutorialRemotePage::UserId;
        else
            page = TutorialRemotePage::MainMenu;
    } else if (_remotePage.get<SoftwareMarketPage>()) {
        page = TutorialRemotePage::SoftwareSales;
    } else if (_remotePage.get<FileServerPage>()) {
        page = TutorialRemotePage::FileServer;
    } else if (_remotePage.get<MissionBoardPage>()) {
        page = TutorialRemotePage::MissionBoard;
    } else if (const auto *help = _remotePage.get<HelpPage>()) {
        switch (help->kind()) {
        case HelpPage::Kind::Root: page = TutorialRemotePage::HelpRoot; break;
        case HelpPage::Kind::Menu: page = TutorialRemotePage::HelpMenu; break;
        default: page = TutorialRemotePage::HelpDocument; break;
        }
    } else if (_remotePage.get<GatewayCataloguePage>()) {
        page = TutorialRemotePage::GatewayCatalogue;
    } else if (publicPage() || bankMenu() || bankAccount() || _remotePage.get<LogScreenPage>() ||
               _remotePage.get<HostRecordPage>() || _remotePage.get<StockMarketPage>() ||
               _remotePage.get<AccountRegistrationPage>() || _remotePage.get<BankTransferPage>() ||
               _remotePage.get<PasswordScreenPage>()) {
        page = TutorialRemotePage::Other;
    }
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
                                                           _shared->locale, &_gatewayDefinitions, launchTime,
                                                           _shared->resources->reader());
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
        _taskWindows.remove(handle);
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
    _taskWindows.add(std::make_unique<PasswordBreakerWindow>(
        *_renderer, _shared->data, *_shared->content, _shared->locale, _shared->assets->fonts, _shared->assets->theme,
        *_shared->resources, _buttons, *_session, task, _taskSounds, _shared->localized));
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
            else if (auto *files = _remotePage.get<FileServerPage>(); address && files)
                files->publishFileBank(*address, preview, publish);
            else publish();
        };
    } else if (state.kind != FileToolKind::Copier) {
        options.publishWorld = [this](const SessionState &preview, const std::function<void()> &publish) {
            if (!live()) throw std::logic_error("File mutation requires a live Desktop");
            const auto remote = [&] {
                if (auto *files = _remotePage.get<FileServerPage>()) files->publishWorld(preview, publish);
                else if (auto *logs = _remotePage.get<LogScreenPage>()) logs->publishWorld(preview, publish);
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
    _taskWindows.add(std::move(window));
}
void Desktop::presentDecypher(TaskHandle task, std::uint32_t now) {
    _taskWindows.add(std::make_unique<DecypherWindow>(
        *_renderer, _shared->data, *_shared->content, _shared->locale, _shared->assets->fonts,
        *_shared->resources, _buttons, *_session, task, now, _shared->localized, [this] {
            const auto *page = currentCypher();
            return page ? page->decypherGrid() : nullptr;
        }));
}
void Desktop::presentProgressTool(TaskHandle task, std::uint32_t now) {
    _taskWindows.add(std::make_unique<ProgressToolWindow>(
        *_renderer, _shared->data, *_shared->content, _shared->locale, _shared->assets->fonts, *_shared->resources,
        _buttons, *_session, task, now, _shared->localized,
        [this](const SessionState &preview, const std::function<void()> &publish) {
            if (!live()) throw std::logic_error("Security publication requires a live Desktop");
            if (auto *files = _remotePage.get<FileServerPage>()) files->publishWorld(preview, publish);
            else publish();
        }, &_taskSounds));
}
void Desktop::presentVoiceAnalyser(TaskHandle task, std::uint32_t now) {
    _taskWindows.add(std::make_unique<VoiceAnalyserWindow>(
        *_renderer, _shared->data, *_shared->content, _shared->locale, _shared->assets->fonts, _shared->assets->theme,
        *_shared->resources, _buttons, *_session, task, _taskSounds, now, _shared->localized,
        [this] {
            const auto *phone = _remotePage.get<VoicePhonePage>();
            return phone ? phone->observation() : std::nullopt;
        }, VoiceAnalyserClock{},
        [this](VoicePlaybackAction action,std::string_view name)->std::unique_ptr<VoiceAnalyserCommit>{
            auto *voice = _remotePage.get<VoiceAnalysisPage>();
            return voice && voice->current() ? voice->preparePlayback(action, name) : nullptr;
        }));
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
        const auto *links = linksPage();
        if (!links || links->source() != Links::Source::Saved || _session->state()->links == preview.links) {
            commit();
            return;
        }
        ButtonManager::Replacement replacement(_buttons, links->registrations());
        auto next = std::make_unique<Links>(
            *_renderer, _shared->assets->theme, _shared->data, *_shared->content, _shared->locale,
            _shared->assets->fonts, _buttons, _messages, *_session, preview, *_shared->resources, 768,
            _shared->localized);
        auto view = std::make_unique<LinksView>(*_renderer, _shared->assets->fonts, _shared->assets->theme, *next);
        view->draw(*next);
        commit();
        _remotePage.install(LinksPage{std::move(next), std::move(view)}).start();
        replacement.commit(ButtonManager::Replacement::Interaction::Retain);
    };
    _taskWindows.add(std::make_unique<IpLookupWindow>(
        *_renderer, _shared->data, *_shared->content, _shared->locale, _shared->assets->fonts,
        _shared->assets->theme, *_shared->resources, _buttons, _messages, *_session, task, now,
        _shared->localized, publish));
}
void Desktop::presentAgentDirectory(TaskHandle task) {
    _taskWindows.add(std::make_unique<AgentDirectoryWindow>(
        *_renderer, _shared->data, _shared->content->catalogs(), _shared->locale, _shared->assets->fonts,
        _shared->assets->theme, _buttons, _messages, *_session, task, _shared->localized));
}
void Desktop::presentRevelationTracker(TaskHandle task, std::uint32_t now) {
    if (!_shared->resources) throw std::logic_error("Revelation Tracker requires a live task and resources");
    _taskWindows.add(std::make_unique<RevelationTrackerWindow>(
        *_renderer, _shared->data, _shared->content->catalogs(), _shared->locale, _shared->assets->fonts,
        _shared->assets->theme, *_shared->resources, _buttons, _messages, *_session, task, now, _shared->localized));
}
void Desktop::presentTraceTracker(TaskHandle task, std::uint32_t now) {
    _taskWindows.add(std::make_unique<TraceTrackerWindow>(
        *_renderer, _shared->data, *_shared->content, _shared->locale, _shared->assets->fonts, *_shared->resources,
        _buttons, *_session, task, _taskSounds, now, _shared->localized,
        _taskClock ? _taskClock : TaskClock([this] { return _now; })));
}
void Desktop::presentSecurityBypass(TaskHandle task) {
    if (!_shared->resources) throw std::logic_error("Security bypass needs mounted graphics");
    _taskWindows.add(std::make_unique<SecurityBypassWindow>(
        *_renderer, *_shared->resources, _shared->content->catalogs(), _shared->locale, _buttons, _messages,
        *_session, task));
}
void Desktop::presentGatewayDevice(TaskHandle task) {
    _taskWindows.add(std::make_unique<GatewayDeviceWindow>(
        *_renderer, _shared->data, _shared->content->catalogs(), _shared->locale, _shared->assets->fonts,
        _shared->assets->theme, _buttons, _messages, *_session, task, _shared->localized));
}
void Desktop::presentTutorial(TaskHandle handle, std::uint32_t now, std::optional<TutorialObservation> recreate) {
    _taskWindows.add(std::make_unique<TutorialDaemon>(*_renderer, _shared->data, *_shared->content, _shared->locale,
        _shared->assets->fonts, _shared->assets->theme, *_shared->resources, _buttons, *_session, handle, now,
        _shared->localized, recreate));
}
void Desktop::showTask(TaskHandle handle, std::uint32_t now) {
    if (auto fileTool = sessionFileTool(*_session, handle)) {
        if (!_taskWindows.find(handle)) {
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
        if (!_taskWindows.find(handle)) {
            try { presentDecypher(handle, now); }
            catch (const std::exception &error) { record("decypher", error.what()); _taskFailure = true; }
        }
        return;
    }
    if (_session->tasks()->active() && (_session->securityDisable(handle) || _session->lanDiscovery(handle))) {
        if (!_taskWindows.find(handle)) {
            try { presentProgressTool(handle, now); }
            catch (const std::exception &error) { record("security-disable", error.what()); _taskFailure = true; }
        }
        return;
    }
    if (_session->tasks()->active() && _session->securityBypass(handle)) {
        if (!_taskWindows.find(handle)) {
            try { presentSecurityBypass(handle); }
            catch (const std::exception &error) { record("security-bypass", error.what()); _taskFailure = true; }
        } else _taskWindows.raiseToFront(handle);
        return;
    }
    if (_session->tasks()->active() && _session->voiceAnalyser(handle)) {
        if (!_taskWindows.find(handle)) {
            try { presentVoiceAnalyser(handle, now); }
            catch (const std::exception &error) { record("voice-analyser", error.what()); _taskFailure = true; }
        } else _taskWindows.raiseToFront(handle);
        return;
    }
    if (_session->tasks()->active() && _session->revelationTracker(handle)) {
        if (!_taskWindows.find(handle)) {
            try { presentRevelationTracker(handle, now); }
            catch (const std::exception &error) { record("revelation-tracker", error.what()); _taskFailure = true; }
        } else _taskWindows.raiseToFront(handle);
        return;
    }
    if (_session->tasks()->active() && _session->agentDirectory(handle)) {
        if (!_taskWindows.find(handle)) {
            try { presentAgentDirectory(handle); }
            catch (const std::exception &error) { record("agent-directory", error.what()); _taskFailure = true; }
        } else _taskWindows.raiseToFront(handle);
        return;
    }
    if (_session->tasks()->active() && _session->ipLookup(handle)) {
        if (!_taskWindows.find(handle)) {
            try { presentIpLookup(handle, now); }
            catch (const std::exception &error) { record("ip-lookup", error.what()); _taskFailure = true; }
        } else _taskWindows.raiseToFront(handle);
        return;
    }
    if (_session->tasks()->active() && _session->gatewayDevice(handle)) {
        try {
            if (!_taskWindows.find(handle))
                presentGatewayDevice(handle);
            else
                _taskWindows.raiseToFront(handle);
        } catch (const std::exception &error) {
            record("gateway.device", error.what());
            _taskFailure = true;
        }
        return;
    }
    if (_session->tasks()->active() && _session->traceTracker(handle)) {
        if (!_taskWindows.find(handle)) {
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
        if (!_taskWindows.find(handle)) {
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
        _taskWindows.find(handle))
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
        if (_analysis || _hardware) installLocal(HudAction::None);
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
    for (auto *view : _taskWindows.ofType<GatewayDeviceWindow>()) {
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
    _taskWindows.removeInactive<GatewayDeviceWindow>();
}
void Desktop::serviceSecurityBypasses(std::uint32_t now) {
    if (!_session->tasks()) return;
    if (_analysis) {
        if (const auto target = _analysis->takeTargetRequest(); target && !_messages.visible()) {
            const auto selected = _session->tasks()->selected();
            if (_session->securityBypass(selected)) {
                try {
                    if (_session->targetSecurityBypass(selected, target->endpoint, target->ordinal)) {
                        for (auto *view : _taskWindows.ofType<SecurityBypassWindow>())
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
    for (auto *view : _taskWindows.ofType<SecurityBypassWindow>()) {
        if (!view->active()) continue;
        try {
            const auto request = view->takeRequest();
            if (request && !_messages.visible() && _session->tasks()->active()) {
                using Request = SecurityBypassWindow::Request;
                switch (*request) {
                case Request::Select:
                    _session->tasks()->select(view->task());
                    _taskWindows.raiseToFront(view->task());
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
    _taskWindows.removeInactive<SecurityBypassWindow>();
}
void Desktop::serviceTasks(std::uint32_t now) {
    serviceGatewayDevices();
    if (!live()) return;
    serviceSecurityBypasses(now);
    for (auto *view : _taskWindows.ofType<FileToolWindow>()) {
        try {
            view->synchronize(sessionFileToolInteraction(*_session, view->task()));
            view->update(now, _messages.visible());
        } catch (const std::exception &error) {
            record("file-tool", error.what());
            _taskFailure = true;
        }
    }
    _taskWindows.removeInactive<FileToolWindow>();
    for (auto *view : _taskWindows.ofType<VoiceAnalyserWindow>()) {
        try { view->update(now, _messages.visible()); }
        catch (const std::exception &error) { record("voice-analyser", error.what()); _taskFailure = true; }
    }
    _taskWindows.removeInactive<VoiceAnalyserWindow>();
    for (auto *view : _taskWindows.ofType<IpLookupWindow>()) {
        try { view->update(now, _messages.visible()); }
        catch (const std::exception &error) { record("ip-lookup", error.what()); _taskFailure = true; }
    }
    _taskWindows.removeInactive<IpLookupWindow>();
    for (auto *view : _taskWindows.ofType<AgentDirectoryWindow>()) {
        try { view->update(); }
        catch (const std::exception &error) { record("agent-directory", error.what()); _taskFailure = true; }
    }
    _taskWindows.removeInactive<AgentDirectoryWindow>();
    for (auto *view : _taskWindows.ofType<RevelationTrackerWindow>()) {
        try { view->update(now); }
        catch (const std::exception &error) { record("revelation-tracker", error.what()); _taskFailure = true; }
    }
    _taskWindows.removeInactive<RevelationTrackerWindow>();
    for (auto *view : _taskWindows.ofType<TraceTrackerWindow>()) {
        try {
            view->update(now, _messages.visible());
        } catch (const std::exception &error) {
            record("trace-tracker", error.what());
            _taskFailure = true;
        }
    }
    _taskWindows.removeInactive<TraceTrackerWindow>();
    for (auto *view : _taskWindows.ofType<DecypherWindow>()) {
        try { view->update(now, _messages.visible()); }
        catch (const std::exception &error) { record("decypher", error.what()); _taskFailure = true; }
    }
    _taskWindows.removeInactive<DecypherWindow>();
    for (auto *view : _taskWindows.ofType<ProgressToolWindow>()) {
        try { view->update(now, _messages.visible()); }
        catch (const std::exception &error) { record("security-disable", error.what()); _taskFailure = true; }
    }
    _taskWindows.removeInactive<ProgressToolWindow>();
    for (auto *view : _taskWindows.ofType<PasswordBreakerWindow>()) {
        try {
            view->update(_messages.visible());
        } catch (const std::exception &error) {
            record("password-breaker", error.what());
            _taskFailure = true;
        }
    }
    _taskWindows.removeInactive<PasswordBreakerWindow>();
    for (auto *view : _taskWindows.ofType<TutorialDaemon>()) {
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
    _taskWindows.removeInactive<TutorialDaemon>();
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
        const bool fileTool = dynamic_cast<FileToolWindow *>(_taskWindows.find(selected));
        if ((analyser && analyser->followMouse && _session->state()->speed) || _session->tutorial(selected) || fileTool ||
            _session->revelationTracker(selected))
            _taskWindows.raiseToFront(selected);
    }
    _taskWindows.raise();
    _messages.raise();
}
} // namespace HackerElite
