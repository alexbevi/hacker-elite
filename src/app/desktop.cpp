// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/desktop.h"
#include "audio/resource_key.h"
#include "ui/caption_reveal.h"
#include <cmath>
#include <utility>

namespace HackerElite {
namespace {
constexpr auto behavior = "org.hackerelite.base:desktop.navigation";
void check(bool ok) {
    if (!ok)
        throw std::runtime_error(SDL_GetError());
}
} // namespace
struct Desktop::Gateway {
    std::string kind;
    std::array<RemoteText, 5> text;
    std::array<std::string, 2> tips;
    std::vector<std::shared_ptr<Button>> controls;
    bool second = false;
    std::unique_ptr<CaptionReveal> reveal;
    std::optional<CatalogSelection> message;
};
struct Desktop::Disconnection {
    SessionState candidate;
    std::vector<std::string> before;
    HudHeader::LocationPresentation location;
};
struct Desktop::Connection {
    SessionState candidate;
    std::vector<std::string> before;
    HudHeader::LocationPresentation location;
    std::string mapCaption;
    bool connectedBefore = false;
};
struct Desktop::PublicPage {
    std::unique_ptr<PublicServerAbout> about;
    std::unique_ptr<PublicServerMenu> menu;
    std::unique_ptr<PublicServerMembership> membership;
    std::unique_ptr<PublicServerAboutView> aboutView;
    std::unique_ptr<PublicServerMenuView> menuView;
    std::unique_ptr<PublicServerMembershipView> membershipView;
    const std::vector<std::shared_ptr<Button>> &registrations() const {
        return about ? about->registrations() : menu ? menu->registrations() : membership->registrations();
    }
    void setEventTime(std::uint32_t now) {
        if (about)
            about->setEventTime(now);
        else if (menu)
            menu->setEventTime(now);
        else
            membership->setEventTime(now);
    }
    void update(std::uint32_t now) {
        if (about)
            about->update(now);
        else if (menu)
            menu->update(now);
        else
            membership->update(now);
    }
    void draw() {
        if (about)
            aboutView->draw(*about);
        else if (menu)
            menuView->draw(*menu);
        else
            membershipView->draw(*membership);
    }
    void message(const CatalogSelection &title, const CatalogSelection &body, std::uint32_t now) {
        auto *controls = about ? about->_controls.get() : menu ? menu->_controls.get() : membership->_controls.get();
        controls->show(title, body, now);
    }
    bool animating() const { return about ? about->animating() : menu ? menu->animating() : membership->animating(); }
    std::optional<std::string> takeError() {
        return about ? about->takeError() : menu ? menu->takeError() : membership->takeError();
    }
    std::optional<std::string> takeRequest() {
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
                 const SessionState &initial, std::uint32_t now, Entry entry)
    : _renderer(&renderer), _shared(&shared), _session(&session),
      _messages(shared.data, _buttons, shared.assets->fonts, shared.content->catalogs(), shared.locale, 1024, 768,
                shared.localized),
      _gatewayPainter(renderer, shared.assets->fonts, shared.assets->theme),
      _gatewayLegacy(renderer, shared.assets->fonts.get(FontRole::Small)),
      _gatewayBackgrounds(renderer, shared.assets->theme),
      _tooltips(renderer, shared.assets->fonts, shared.assets->theme),
      _messageView(renderer, shared.assets->fonts, shared.assets->theme) {
    if (!initial.bootComplete || !shared.resources)
        throw std::runtime_error("Desktop requires a completed candidate and selected resources");
    const auto &content = *shared.content;
    const auto selected = content.behavior(behavior);
    if (selected.declaration.stateSchema || !selected.requirements.contains("desktop-navigation-v1") ||
        selected.declaration.exports.size() != 2)
        throw std::runtime_error("Desktop requires desktop-navigation-v1 and transient start/request exports");
    for (const auto name : {"start", "request"}) {
        const auto op = selected.declaration.exports.find(name);
        const auto args = name == std::string_view("start") ? std::vector{ScriptKind::String}
                                                            : std::vector{ScriptKind::String, ScriptKind::String};
        if (op == selected.declaration.exports.end() || op->second.arguments != args ||
            op->second.result != ScriptKind::Nil)
            throw std::runtime_error("Desktop requires start(string)/request(string,string) -> nil");
    }
    const auto guard = [this] {
        if (!_invoking || (!live() && !_candidate))
            throw std::runtime_error("Desktop hosts require an exported call");
        if (_effect != Effect::None)
            throw std::runtime_error("Desktop accepts one effect per call");
    };
    std::vector<ScriptHostFunction> hosts{
        {"show_message",
         {ScriptKind::String, ScriptKind::String},
         ScriptKind::Nil,
         [this, guard](std::span<const ScriptValue> args) -> ScriptValue {
             guard();
             if (_candidate)
                 throw std::runtime_error("Desktop start requires a remote page");
             _staged = std::pair{_shared->content->lookup(behavior, _shared->locale, std::get<std::string>(args[0])),
                                 _shared->content->lookup(behavior, _shared->locale, std::get<std::string>(args[1]))};
             _effect = Effect::Message;
             return {};
         }},
        {"show_gateway", std::vector<ScriptKind>(8, ScriptKind::String), ScriptKind::Nil,
         [this, guard](std::span<const ScriptValue> args) -> ScriptValue {
             guard();
             prepareGateway(args);
             _effect = Effect::Gateway;
             return {};
         }},
        {"show_links",
         {ScriptKind::String, ScriptKind::String},
         ScriptKind::Nil,
         [this, guard](std::span<const ScriptValue> args) -> ScriptValue {
             guard();
             if (_links)
                 throw std::runtime_error("Links is already active");
             const auto title = std::get<std::string>(args[0]), body = std::get<std::string>(args[1]);
             if (title.empty() != body.empty())
                 throw std::runtime_error("Links notice requires both catalog IDs");
             if (!title.empty())
                 _staged = std::pair{_shared->content->lookup(behavior, _shared->locale, title),
                                     _shared->content->lookup(behavior, _shared->locale, body)};
             _nextLinks = std::make_unique<Links>(*_renderer, _shared->assets->theme, _shared->data, *_shared->content,
                                                  _shared->locale, _shared->assets->fonts, _buttons, _messages,
                                                  *_session, _candidate ? *_candidate : *_session->state(),
                                                  *_shared->resources, 768, _shared->localized);
             _nextLinksView =
                 std::make_unique<LinksView>(*_renderer, _shared->assets->fonts, _shared->assets->theme, *_nextLinks);
             _nextLinksView->draw(*_nextLinks);
             _effect = Effect::Links;
             return {};
         }}};
    if (selected.requirements.contains("desktop-map-v1")) {
        hosts.push_back({"set_map",
                         {ScriptKind::String},
                         ScriptKind::Nil,
                         [this, guard](std::span<const ScriptValue> args) -> ScriptValue {
                             guard();
                             if (_candidate)
                                 throw std::runtime_error("Desktop start cannot change map mode");
                             const auto &mode = std::get<std::string>(args[0]);
                             if (mode != "compact" && mode != "expanded")
                                 throw std::runtime_error("Unknown map mode");
                             _nextExpanded = mode == "expanded";
                             _effect = Effect::Map;
                             return {};
                         }});
    }
    if (selected.requirements.contains("desktop-map-v1") || selected.requirements.contains("desktop-local-v1") ||
        selected.requirements.contains("desktop-layout-v1")) {
        hosts.push_back({"play_sound",
                         {ScriptKind::String, ScriptKind::Number},
                         ScriptKind::Nil,
                         [this](std::span<const ScriptValue> args) -> ScriptValue {
                             if (!_invoking || !live() || _candidate ||
                                 (_effect != Effect::Map && _effect != Effect::Local && _effect != Effect::Layout))
                                 throw std::runtime_error("Desktop sound requires a staged map/local/layout change");
                             const auto gain = std::get<double>(args[1]);
                             if (!std::isfinite(gain) || gain < 0 || gain > 1)
                                 throw std::runtime_error("Desktop sound gain must be finite within 0..1");
                             _sounds.stage(PlaySound{Detail::audioResourceKey(std::get<std::string>(args[0])),
                                                     static_cast<float>(gain)});
                             return {};
                         }});
    }
    if (selected.requirements.contains("desktop-disconnect-v1")) {
        hosts.push_back({"disconnect",
                         {ScriptKind::String, ScriptKind::String, ScriptKind::String, ScriptKind::String,
                          ScriptKind::String, ScriptKind::Integer},
                         ScriptKind::Nil,
                         [this, guard](std::span<const ScriptValue> args) -> ScriptValue {
                             guard();
                             const auto *model = _session->state();
                             if (_candidate || !live() || !model->connected)
                                 throw std::runtime_error("Disconnect requires a live connected session");
                             const auto duration = std::get<std::int64_t>(args[5]);
                             if (duration < 1 || duration >= 0x80000000LL)
                                 throw std::runtime_error("Disconnect caption duration must be within 1..2^31-1 ms");
                             auto candidate = *model;
                             candidate.connected = false;
                             candidate.route.resize(1);
                             candidate.validate(*_shared->content);
                             auto location = _header->prepareLocation(candidate);
                             _nextDisconnect = std::make_unique<Disconnection>(
                                 Disconnection{std::move(candidate), model->route, std::move(location)});
                             const std::array<ScriptValue, 8> page{std::string("disconnected"),
                                                                   args[0],
                                                                   args[1],
                                                                   args[2],
                                                                   args[3],
                                                                   args[4],
                                                                   std::string{},
                                                                   std::string{}};
                             prepareGateway(page);
                             _nextGateway->message =
                                 _shared->content->lookup(behavior, _shared->locale, std::get<std::string>(args[2]));
                             if (_nextGateway->message->message.text.empty())
                                 throw std::runtime_error("Disconnect message must not be empty");
                             _nextGateway->reveal = std::make_unique<CaptionReveal>(_shared->data);
                             _nextGateway->reveal->start(_nextGateway->message->message.text, _now,
                                                         static_cast<std::uint32_t>(duration));
                             _nextGateway->text[2].text.clear();
                             _nextGateway->text[2].lines.clear();
                             _nextGateway->text[2].shaped.reset();
                             _effect = Effect::Disconnect;
                             return {};
                         }});
    }
    if (selected.requirements.contains("desktop-connection-v1")) {
        hosts.push_back({"destination", {}, ScriptKind::String, [this](std::span<const ScriptValue>) -> ScriptValue {
                             if (!_invoking || _candidate || !live())
                                 throw std::runtime_error("Destination lookup requires a live navigation call");
                             return destination();
                         }});
        hosts.push_back({"dial_map", {}, ScriptKind::Nil, [this, guard](std::span<const ScriptValue>) -> ScriptValue {
                             guard();
                             if (_candidate || !live() || _session->state()->connected ||
                                 destination() == "unavailable")
                                 throw std::runtime_error("Map dial requires a supported disconnected route");
                             _nextDialMode = DialMode::Map;
                             _nextDialRoute = _session->state()->route;
                             _effect = Effect::Dial;
                             return {};
                         }});
        hosts.push_back({"connect_route",
                         {ScriptKind::String},
                         ScriptKind::Nil,
                         [this, guard](std::span<const ScriptValue> args) -> ScriptValue {
                             guard();
                             if (_candidate || !live() || !_finishingDial || _session->state()->connected)
                                 throw std::runtime_error("Connection publication requires dialler completion");
                             if (_dialMode != DialMode::Map)
                                 throw std::runtime_error("Map completion cannot consume another dial mode");
                             prepareConnection(std::get<std::string>(args[0]));
                             _effect = Effect::Connect;
                             return {};
                         }});
        hosts.push_back({"show_public",
                         {ScriptKind::String},
                         ScriptKind::Nil,
                         [this, guard](std::span<const ScriptValue> args) -> ScriptValue {
                             guard();
                             if (_candidate || !live() || !_session->state()->connected ||
                                 destination() != "public-server")
                                 throw std::runtime_error("Public navigation requires the connected public server");
                             _nextPublic = std::get<std::string>(args[0]);
                             if (_nextPublic != "about" && _nextPublic != "menu" && _nextPublic != "membership")
                                 throw std::runtime_error("Unknown public-server page");
                             _effect = Effect::Public;
                             return {};
                         }});
    }
    if (selected.requirements.contains("desktop-quick-link-v1")) {
        hosts.push_back({"link_address", {}, ScriptKind::String, [this](std::span<const ScriptValue>) -> ScriptValue {
                             return linkAddress();
                         }});
        hosts.push_back({"link_destination",
                         {ScriptKind::String},
                         ScriptKind::String,
                         [this](std::span<const ScriptValue> args) -> ScriptValue {
                             if (!_invoking || _candidate || !live())
                                 throw std::runtime_error("Link destination lookup requires a live navigation call");
                             return destination(std::get<std::string>(args[0]));
                         }});
        hosts.push_back({"dial_link",
                         {ScriptKind::String},
                         ScriptKind::Nil,
                         [this, guard](std::span<const ScriptValue> args) -> ScriptValue {
                             guard();
                             const auto address = std::get<std::string>(args[0]);
                             if (address != linkAddress() || destination(address) == "unavailable")
                                 throw std::runtime_error(
                                     "Link dial requires the supported released/completed address");
                             const auto &model = *_session->state();
                             auto candidate = model;
                             candidate.connected = false;
                             candidate.route.resize(1);
                             candidate.validate(*_shared->content);
                             _nextConnection = std::make_unique<Connection>(
                                 Connection{candidate, model.route, _header->prepareLocation(candidate),
                                            _map->connectionCaption(false), model.connected});
                             _nextDialRoute = model.route;
                             _nextDialTarget = address;
                             _nextDialMode = DialMode::Link;
                             _effect = Effect::Dial;
                             return {};
                         }});
        hosts.push_back({"connect_link",
                         {ScriptKind::String},
                         ScriptKind::Nil,
                         [this, guard](std::span<const ScriptValue> args) -> ScriptValue {
                             guard();
                             if (!_finishingDial || _dialMode != DialMode::Link || _dialTarget.empty() || _candidate ||
                                 !live() || _session->state()->connected)
                                 throw std::runtime_error("Link publication requires quick-link completion");
                             prepareConnection(std::get<std::string>(args[0]));
                             _effect = Effect::Connect;
                             return {};
                         }});
    }
    if (selected.requirements.contains("desktop-account-v1")) {
        hosts.push_back(
            {"account_available", {}, ScriptKind::Boolean, [this](std::span<const ScriptValue>) -> ScriptValue {
                 return accountAvailable();
             }});
        hosts.push_back(
            {"bank_available", {}, ScriptKind::Boolean, [this](std::span<const ScriptValue>) -> ScriptValue {
                 if (!_invoking || _candidate || !live())
                     throw std::runtime_error("Bank lookup requires a live navigation call");
                 return bankAvailable();
             }});
        hosts.push_back(
            {"dial_account", {}, ScriptKind::Nil, [this, guard](std::span<const ScriptValue>) -> ScriptValue {
                 guard();
                 if (!accountAvailable())
                     throw std::runtime_error("Current account destination is unavailable");
                 prepareAccountDial();
                 _effect = Effect::Dial;
                 return {};
             }});
        hosts.push_back(
            {"connect_account",
             {ScriptKind::String},
             ScriptKind::Nil,
             [this, guard](std::span<const ScriptValue> args) -> ScriptValue {
                 guard();
                 if (_candidate || !live() || !_finishingDial || _dialMode != DialMode::Account || !_dialAccount ||
                     _session->state()->connected || std::get<std::string>(args[0]) != "menu")
                     throw std::runtime_error("Bank publication requires account completion and the menu page");
                 prepareAccountConnection();
                 _effect = Effect::Bank;
                 return {};
             }});
    }
    if (selected.requirements.contains("desktop-bank-pages-v1")) {
        hosts.push_back({"show_bank",
                         {ScriptKind::String},
                         ScriptKind::Nil,
                         [this, guard](std::span<const ScriptValue> args) -> ScriptValue {
                             guard();
                             if (_candidate || !live() || _finishingDial || !bankAvailable())
                                 throw std::runtime_error("Bank navigation requires the current account grant");
                             _nextBank = std::get<std::string>(args[0]);
                             if (_nextBank != "menu" && _nextBank != "account")
                                 throw std::runtime_error("Unsupported bank page");
                             _effect = Effect::BankPage;
                             return {};
                         }});
    }
    if (selected.requirements.contains("desktop-layout-v1")) {
        hosts.push_back(
            {"layout_open", {}, ScriptKind::Boolean, [this, guard](std::span<const ScriptValue>) -> ScriptValue {
                 guard();
                 if (_candidate || !live())
                     throw std::runtime_error("Layout lookup requires a live Desktop");
                 return bool(_layout);
             }});
        hosts.push_back({"set_layout",
                         {ScriptKind::String},
                         ScriptKind::Nil,
                         [this, guard](std::span<const ScriptValue> args) -> ScriptValue {
                             guard();
                             if (_candidate || !live())
                                 throw std::runtime_error("Gateway layout selection requires a live Desktop");
                             const auto &mode = std::get<std::string>(args[0]);
                             if (mode != "open" && mode != "closed")
                                 throw std::runtime_error("Unknown gateway layout mode");
                             _nextLayoutOpen = mode == "open";
                             _effect = Effect::Layout;
                             return {};
                         }});
    }
    if (selected.requirements.contains("desktop-local-v1")) {
        hosts.push_back({"set_local",
                         {ScriptKind::String},
                         ScriptKind::Nil,
                         [this, guard](std::span<const ScriptValue> args) -> ScriptValue {
                             guard();
                             if (_candidate || !live())
                                 throw std::runtime_error("Local pane selection requires a live Desktop");
                             _nextLocal = std::get<std::string>(args[0]);
                             if (_nextLocal != "finance" && _nextLocal != "hardware" && _nextLocal != "memory" &&
                                 _nextLocal != "status" && _nextLocal != "none")
                                 throw std::runtime_error("Unsupported local pane");
                             _effect = Effect::Local;
                             return {};
                         }});
    }
    if (selected.requirements.contains("desktop-compose-v1")) {
        hosts.push_back({"composer_open", {}, ScriptKind::Boolean, [this](std::span<const ScriptValue>) -> ScriptValue {
            if (!_invoking || _candidate || !live()) throw std::runtime_error("Composer visibility requires a live Desktop call");
            return bool(_composer);
        }});
        hosts.push_back({"open_reply", {}, ScriptKind::Nil, [this, guard](std::span<const ScriptValue>) -> ScriptValue {
            guard();
            if (_candidate || !live() || !_replyRequest || !_mail || _mail->entry() != _replyRequest->entry)
                throw std::runtime_error("Reply requires its captured mail request");
            _effect = Effect::Composer; return {};
        }});
        hosts.push_back({"open_composer", {}, ScriptKind::Nil, [this, guard](std::span<const ScriptValue>) -> ScriptValue {
            guard(); if (_candidate || !live()) throw std::runtime_error("Composer requires a live Desktop request");
            _effect = Effect::Composer; return {};
        }});
    }
    if (selected.requirements.contains("desktop-mail-v1")) {
        hosts.push_back({"open_mail", {}, ScriptKind::Nil, [this, guard](std::span<const ScriptValue>) -> ScriptValue {
            guard();
            if (_candidate || !live() || !_mailRequest || _mailRequest->kind != NotificationKind::Message || !_notifications->current(*_mailRequest))
                throw std::runtime_error("Mail selection requires a live message notification request");
            _effect = Effect::Mail;
            return {};
        }});
    }
    if (selected.requirements.contains("desktop-software-v1")) {
        hosts.push_back({"software_open", {}, ScriptKind::Boolean, [this](std::span<const ScriptValue>) -> ScriptValue {
            if (!_invoking || !live() || _candidate) throw std::runtime_error("Software visibility requires a live Desktop call");
            return _software && _software->visible();
        }});
        hosts.push_back({"set_software", {ScriptKind::Boolean}, ScriptKind::Nil, [this, guard](std::span<const ScriptValue> args) -> ScriptValue {
            guard();
            if (_candidate || !live()) throw std::runtime_error("Software selection requires a live Desktop");
            _nextSoftwareOpen = std::get<bool>(args[0]); _effect = Effect::Software; return {};
        }});
    }
    _navigation = content.activate(behavior, std::move(hosts));
    const auto &fonts = shared.assets->fonts;
    _buttons.enableTooltips(shared.data, fonts, shared.locale, 768, !shared.localized && shared.locale == "en");
    _map = std::make_unique<CompactMap>(shared.data, content, shared.locale, fonts, _buttons, _messages, session,
                                        initial, *shared.resources, 1024, shared.localized);
    _toolbar = std::make_unique<HudToolbar>(content, shared.locale, _buttons, _messages, *shared.resources, 768, now);
    _header = std::make_unique<HudHeader>(shared.data, content, shared.locale, fonts, _buttons, _messages, session,
                                          initial, *shared.resources, shared.localized);
    _cpu = std::make_unique<HudCpu>(shared.data, content.catalogs(), shared.locale, fonts, _buttons, shared.localized);
    _notifications = std::make_unique<HudNotifications>(content, shared.locale, _buttons, _messages, session, initial,
                                                        *shared.resources, 1024, 768, now);
    _mapView = std::make_unique<CompactMapView>(renderer, fonts, shared.assets->theme, *_map);
    _toolbarView = std::make_unique<HudToolbarView>(renderer, *_toolbar);
    _headerView = std::make_unique<HudHeaderView>(renderer, fonts, shared.assets->theme, *_header);
    _cpuView = std::make_unique<HudCpuView>(renderer, fonts);
    _notificationView = std::make_unique<HudNotificationsView>(renderer, *_notifications);
    _candidate = &initial;
    try {
        const std::array<ScriptValue, 1> args{std::string(entry == Entry::Restored ? "login" : "started")};
        invoke("start", args, now);
        _candidate = nullptr;
    } catch (...) {
        _candidate = nullptr;
        throw;
    }
    if (!_gateway && !_links)
        throw std::runtime_error("Desktop start did not prepare a remote page");
}
Desktop::~Desktop() {
    _software.reset();
    _dialler.reset();
    _layout.reset();
    retireMemory();
    retireStatus();
    _composer.reset();
    _mail.reset();
    _hardwareView.reset();
    _hardware.reset();
    _financeView.reset();
    _finance.reset();
    _accountView.reset();
    _account.reset();
    _bankView.reset();
    _bank.reset();
    _public.reset();
    if (_navigation)
        _navigation->cancel();
    removeGateway();
}
bool Desktop::live() const {
    return _started && _session->revision() == _revision && _session->state() && _session->state()->bootComplete;
}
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
    const std::array<ScriptValue, 2> args{std::move(source), std::move(action)};
    invoke("request", args, now);
}
void Desktop::invoke(std::string_view operation, std::span<const ScriptValue> args, std::uint32_t now) {
    _now = now;
    _invoking = true;
    _messageOwner = MessageOwner::Desktop;
    if (operation == "request") {
        const auto &source = std::get<std::string>(args[0]);
        if (source == "public-server")
            _messageOwner = MessageOwner::Public;
        else if (source == "bank")
            _messageOwner = MessageOwner::Bank;
    }
    struct Call {
        Desktop &owner;
        explicit Call(Desktop &d) : owner(d) {}
        Call(const Call &) = delete;
        Call &operator=(const Call &) = delete;
        ~Call() {
            owner._invoking = false;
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
            owner._nextDialAccount.reset();
            owner._nextDialMode = DialMode::Map;
            owner._nextLinksView.reset();
            owner._nextLinks.reset();
        }
    } call(*this);
    try {
        _navigation->invoke(operation, args);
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
    _navigation->cancel();
    if (_gateway && _gateway->reveal)
        _gateway->reveal->cancel();
    record(behavior, why.what());
    _messages.show(_shared->content->catalogs().lookup(_shared->locale, "org.hackerelite.base:ui.action.failed.title"),
                   _shared->content->catalogs().lookup(_shared->locale, "org.hackerelite.base:ui.action.failed.body"),
                   now);
}
void Desktop::prepareGateway(std::span<const ScriptValue> args) {
    auto page = std::make_unique<Gateway>();
    page->kind = std::get<std::string>(args[0]);
    const bool disconnected = page->kind == "disconnected" && _nextDisconnect;
    if (page->kind != "started" && page->kind != "setup" && page->kind != "login" && !disconnected)
        throw std::runtime_error("Unknown gateway page kind");
    const bool setup = page->kind == "setup", started = page->kind == "started";
    const std::array bounds{SDL_Rect{80, 60, 350, 25}, SDL_Rect{80, 80, 350, 20},
                            disconnected ? SDL_Rect{50, 120, 400, 30}
                            : setup      ? SDL_Rect{50, 120, 400, 280}
                                         : SDL_Rect{started ? 100 : 170, 210, started ? 340 : 270, 15},
                            disconnected ? SDL_Rect{270, 380, 100, 20} : SDL_Rect{300, 350, 50, 20},
                            SDL_Rect{200, 350, 50, 20}};
    const std::array styles{RemoteTextStyle::Title, RemoteTextStyle::Subtitle,
                            setup || disconnected ? RemoteTextStyle::Body : RemoteTextStyle::Text,
                            RemoteTextStyle::Button, RemoteTextStyle::Button};
    const std::array<unsigned, 5> indices{1, 2, 3, 4, 6};
    page->second = !std::get<std::string>(args[6]).empty();
    if (page->second != setup)
        throw std::runtime_error("Gateway setup requires two choices; other pages require one");
    for (unsigned i = 0; i < (page->second ? 5U : 4U); ++i)
        page->text[i] = prepareRemoteText(
            _shared->data, _shared->assets->fonts,
            _shared->content->lookup(behavior, _shared->locale, std::get<std::string>(args[indices[i]])), styles[i],
            bounds[i], !_shared->localized && _shared->locale == "en");
    for (unsigned i = 0; i < (page->second ? 2U : 1U); ++i) {
        page->tips[i] =
            _shared->content->lookup(behavior, _shared->locale, std::get<std::string>(args[i ? 7 : 5])).message.text;
        _buttons.validateTooltip(page->tips[i]);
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
    if (expanded && _finance) {
        const auto local = _finance->registrations();
        removed.insert(removed.end(), local.begin(), local.end());
    }
    if (expanded && _hardware) {
        const auto local = _hardware->registrations();
        removed.insert(removed.end(), local.begin(), local.end());
    }
    if (expanded && _memory) {
        const auto local = _memory->registrations();
        removed.insert(removed.end(), local.begin(), local.end());
    }
    if (expanded && _composer) {
        const auto local = _composer->registrations();
        removed.insert(removed.end(), local.begin(), local.end());
    }
    if (expanded && _mail) {
        const auto local = _mail->registrations();
        removed.insert(removed.end(), local.begin(), local.end());
    }
    if (expanded && _status) {
        const auto local = _status->registrations();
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
        _financeView.reset();
        _finance.reset();
        retireMemory();
        retireStatus();
        retireComposer();
        _mail.reset();
        _hardwareView.reset();
        _hardware.reset();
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
    return model && model->profile.registration.name == identity.agent && model->account.bank == identity.bank &&
           model->account.number == identity.number && model->findHost(identity.bank);
}
bool Desktop::bankAvailable() const {
    if (!live() || !_bankAccess || !matchesAccount(*_bankAccess) || (!_bank && !_account))
        return false;
    const auto &model = *_session->state();
    return model.connected && !model.route.empty() && model.route.back() == _bankAccess->bank;
}
void Desktop::installBankPage(std::uint32_t now) {
    if (!bankAvailable())
        throw std::runtime_error("Bank grant changed before page publication");
    auto access = *_bankAccess;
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
    const auto &shared = *_shared;
    if (_nextBank == "account") {
        account = std::make_unique<BankAccountPage>(shared.data, *shared.content, shared.locale, shared.assets->fonts,
                                                    _buttons, _messages, *_session, now, shared.localized);
        accountView = std::make_unique<BankAccountView>(*_renderer, shared.assets->fonts, shared.assets->theme);
        accountView->draw(*account);
    } else {
        menu = std::make_unique<BankMenu>(shared.data, *shared.content, shared.locale, shared.assets->fonts, _buttons,
                                          _messages, *shared.resources, _session->state()->findHost(access.bank)->owner,
                                          now, shared.localized, _menuImages);
        menuView = std::make_unique<BankMenuView>(*_renderer, shared.assets->fonts, shared.assets->theme, *menu);
        menuView->draw(*menu);
    }
    clearRemote();
    _bankAccess = std::move(access);
    _account = std::move(account);
    _accountView = std::move(accountView);
    _bank = std::move(menu);
    _bankView = std::move(menuView);
    if (_bank)
        _menuImages = _bank->images();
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
    if (!_invoking || _candidate || !live())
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
        candidate, model.route, _header->prepareLocation(candidate), _map->connectionCaption(false), model.connected});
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
    _nextConnection = std::make_unique<Connection>(Connection{
        candidate, model.route, _header->prepareLocation(candidate), _map->connectionCaption(true), model.connected});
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
    auto menu =
        std::make_unique<BankMenu>(_shared->data, *_shared->content, _shared->locale, _shared->assets->fonts, _buttons,
                                   _messages, *_shared->resources, host->owner, now, _shared->localized, _menuImages);
    auto view = std::make_unique<BankMenuView>(*_renderer, _shared->assets->fonts, _shared->assets->theme, *menu);
    view->draw(*menu);
    _header->publishLocation(std::move(connection.location));
    _session->state()->route.swap(connection.candidate.route);
    _session->state()->connected = true;
    _map->publishConnectionCaption(std::move(connection.mapCaption));
    if (_expandedActive) {
        _map->setAnimation(animation);
        _expanded->clearStatus();
    }
    _expandedActive = false;
    clearRemote();
    _bankAccess = std::move(access);
    _bank = std::move(menu);
    _bankView = std::move(view);
    _menuImages = _bank->images();
    replacement.commit();
    if (_dialler)
        _dialler->raise();
}
std::string Desktop::destination() const {
    const auto *model = _session->state();
    return model && !model->route.empty() ? destination(model->route.back()) : "unavailable";
}
std::string Desktop::destination(std::string_view address) const {
    const auto *model = _session->state();
    if (!model || !model->findHost(address))
        return "unavailable";
    if (address == "127.0.0.1")
        return "gateway";
    return address == "234.773.0.666" ? "public-server" : "unavailable";
}
std::string Desktop::linkAddress() const {
    if (!_invoking || _candidate || !live())
        throw std::runtime_error("Link address requires a live released-row/completion call");
    if (_linkRequest) {
        const auto &links = _session->state()->links;
        if (_expandedActive || _linkRequest->index >= links.size() ||
            links[_linkRequest->index] != _linkRequest->address)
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
        (kind == "public-server" && page != "about" && page != "menu" && page != "membership") || kind == "unavailable")
        throw std::runtime_error("Connection page does not belong to the supported destination");
    candidate.connected = kind == "public-server";
    candidate.validate(*_shared->content);
    _nextConnection =
        std::make_unique<Connection>(Connection{candidate, model.route, _header->prepareLocation(candidate),
                                                _map->connectionCaption(candidate.connected), model.connected});
    _nextPublic = std::move(page);
}
std::vector<std::shared_ptr<Button>> Desktop::remoteRegistrations() const {
    if (_links)
        return _links->registrations();
    if (_public)
        return _public->registrations();
    if (_bank)
        return _bank->registrations();
    if (_account)
        return _account->registrations();
    return _gateway ? _gateway->controls : std::vector<std::shared_ptr<Button>>{};
}
void Desktop::clearRemote() {
    _accountView.reset();
    _account.reset();
    _bankView.reset();
    _bank.reset();
    _bankAccess.reset();
    removeGateway();
    _linksView.reset();
    _links.reset();
    _public.reset();
}
std::unique_ptr<Desktop::PublicPage> Desktop::preparePublic(std::string_view page, std::uint32_t now) {
    auto next = std::make_unique<PublicPage>();
    const auto &shared = *_shared;
    const auto &fonts = shared.assets->fonts;
    const auto &theme = shared.assets->theme;
    if (page == "about") {
        next->about = std::make_unique<PublicServerAbout>(shared.data, *shared.content, shared.locale, fonts,
                                                          shared.localized, now, _buttons, _messages);
        next->aboutView = std::make_unique<PublicServerAboutView>(*_renderer, fonts, theme);
    } else if (page == "menu") {
        next->menu = std::make_unique<PublicServerMenu>(shared.data, *shared.content, shared.locale, fonts,
                                                        shared.localized, now, shared.resources.get(), _buttons,
                                                        _messages, ScriptCancellation{}, _menuImages);
        next->menuView = std::make_unique<PublicServerMenuView>(*_renderer, fonts, theme, *next->menu);
    } else if (page == "membership") {
        next->membership = std::make_unique<PublicServerMembership>(shared.data, *shared.content, shared.locale, fonts,
                                                                    shared.localized, now, _buttons, _messages);
        next->membershipView = std::make_unique<PublicServerMembershipView>(*_renderer, fonts, theme);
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
        _header->publishLocation(std::move(connection->location));
        _session->state()->route.swap(connection->candidate.route);
        _session->state()->connected = connection->candidate.connected;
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
        *_renderer, *_shared->content, _shared->assets->fonts.get(FontRole::Small), _shared->assets->theme, _buttons,
        *_shared->resources, _nextDialTarget.empty() ? _nextDialRoute.back() : _nextDialTarget);
    if (_expandedActive && !collapse && _nextConnection)
        _expanded->prepareResume(_nextConnection->candidate);
    _dialler.reset();
    _dialler = std::move(next);
    _dialTarget = std::move(_nextDialTarget);
    _dialMode = _nextDialMode;
    _dialAccount = std::move(_nextDialAccount);
    _bankAccess.reset();
    if (_nextConnection) {
        _header->publishLocation(std::move(_nextConnection->location));
        _session->state()->route.swap(_nextConnection->candidate.route);
        _session->state()->connected = false;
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
        _messages.show(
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
    const std::array<ScriptValue, 2> args{std::string("connection"),
                                          std::string(_dialMode == DialMode::Map    ? "complete"
                                                      : _dialMode == DialMode::Link ? "quick-complete"
                                                                                    : "account-complete")};
    // A pending completion still routes beneath an existing Desktop-owned dialog.
    invoke("request", args, now);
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
void Desktop::installLocal(std::string_view page) {
    if (page == "none") {
        retireMemory();
        retireStatus();
        retireComposer();
        _mail.reset();
        _hardwareView.reset();
        _hardware.reset();
        _financeView.reset();
        _finance.reset();
    } else {
        const GatewayDefinition *definition = nullptr;
        if (page == "hardware") {
            if (_gatewayDefinitions.entries().empty())
                _gatewayDefinitions.load(*_shared->resources);
            definition = _gatewayDefinitions.find(_session->state()->gateway.definition);
            if (!definition)
                throw std::runtime_error("Selected gateway definition is missing");
        }
        const auto old = _finance    ? _finance->registrations()
                         : _hardware ? _hardware->registrations()
                         : _memory   ? _memory->registrations()
                         : _composer ? _composer->registrations()
                         : _mail     ? _mail->registrations()
                         : _status   ? _status->registrations()
                                     : std::vector<std::shared_ptr<Button>>{};
        ButtonManager::Replacement replacement(_buttons, old);
        if (page == "status") {
            auto pane =
                std::make_unique<StatusPane>(_shared->data, *_shared->content, _shared->locale, _shared->assets->fonts,
                                             _buttons, _messages, *_session, _now, _shared->localized);
            auto view = std::make_unique<StatusPaneView>(*_renderer, _shared->assets->fonts, _shared->assets->theme);
            view->draw(*pane);
            retireMemory();
            retireStatus();
            retireComposer();
            _mail.reset();
            _hardwareView.reset();
            _hardware.reset();
            _financeView.reset();
            _finance.reset();
            _status = std::move(pane);
            _statusView = std::move(view);
        } else if (page == "memory") {
            auto pane = std::make_unique<MemoryPane>(
                *_renderer, _shared->data, *_shared->content, _shared->locale, _shared->assets->fonts,
                _shared->assets->theme, _buttons, _messages, *_session, *_shared->resources,
                _memory ? _memory->viewState() : _memoryState, _now, _shared->localized);
            pane->draw();
            retireMemory();
            retireStatus();
            retireComposer();
            _mail.reset();
            _hardwareView.reset();
            _hardware.reset();
            _financeView.reset();
            _finance.reset();
            _memory = std::move(pane);
        } else if (page == "hardware") {
            auto pane = std::make_unique<HardwarePane>(_shared->data, *_shared->content, _shared->locale,
                                                       _shared->assets->fonts, _buttons, _messages, *_session,
                                                       *definition, _now, _shared->localized);
            auto view = std::make_unique<HardwarePaneView>(*_renderer, _shared->assets->fonts, _shared->assets->theme);
            view->draw(*pane);
            retireMemory();
            retireStatus();
            retireComposer();
            _mail.reset();
            _hardwareView.reset();
            _hardware.reset();
            _financeView.reset();
            _finance.reset();
            _hardware = std::move(pane);
            _hardwareView = std::move(view);
        } else {
            auto pane =
                std::make_unique<FinancePane>(_shared->data, *_shared->content, _shared->locale, _shared->assets->fonts,
                                              _buttons, _messages, *_session, _shared->localized);
            auto view = std::make_unique<FinancePaneView>(*_renderer, _shared->assets->fonts, _shared->assets->theme);
            view->draw(*pane);
            retireMemory();
            retireStatus();
            retireComposer();
            _mail.reset();
            _hardwareView.reset();
            _hardware.reset();
            _financeView.reset();
            _finance.reset();
            _finance = std::move(pane);
            _financeView = std::move(view);
        }
        replacement.commit();
    }
    _toolbar->setSelection(page == "finance"    ? HudAction::Finance
                           : page == "hardware" ? HudAction::Hardware
                           : page == "memory"   ? HudAction::Memory
                           : page == "status"   ? HudAction::Status
                                                : HudAction::None);
    _notifications->setSelection({});
    if (_dialler)
        _dialler->raise();
}
void Desktop::installMail(NotificationIdentity entry) {
    if (!_notifications->current(entry) || entry.kind != NotificationKind::Message)
        throw std::runtime_error("Mail notification no longer matches its message");
    const auto old = _finance ? _finance->registrations() : _hardware ? _hardware->registrations()
        : _memory ? _memory->registrations() : _status ? _status->registrations()
        : _composer ? _composer->registrations() : _mail ? _mail->registrations() : std::vector<std::shared_ptr<Button>>{};
    ButtonManager::Replacement replacement(_buttons, old);
    auto next = std::make_unique<MailReader>(*_renderer, _shared->data, *_shared->content, _shared->locale,
        _shared->assets->fonts, _shared->assets->theme, _buttons, _messages, *_session, *_shared->resources,
        entry, _now, _shared->localized);
    next->draw();
    _financeView.reset(); _finance.reset(); _hardwareView.reset(); _hardware.reset();
    retireComposer(); retireMemory(); retireStatus(); _mail = std::move(next);
    _toolbar->setSelection(HudAction::None);
    _notifications->setSelection(entry);
    replacement.commit();
}
void Desktop::storeState() { if (live() && _composer) _composer->storeState(); }
void Desktop::retireComposer() {
    if (_composer) _composer->storeState();
    _composer.reset();
}
void Desktop::installComposer() {
    if (_replyRequest) {
        const auto &entry = _replyRequest->entry;
        const auto &mail = _session->state()->messages;
        if (!_mail || _mail->entry() != entry || entry.index >= mail.size() || mail[entry.index].id != entry.id)
            throw std::runtime_error("Reply no longer matches its captured message");
    }
    const auto old = _finance ? _finance->registrations() : _hardware ? _hardware->registrations()
        : _memory ? _memory->registrations() : _status ? _status->registrations()
        : _composer ? _composer->registrations() : _mail ? _mail->registrations() : std::vector<std::shared_ptr<Button>>{};
    ButtonManager::Replacement replacement(_buttons, old);
    auto next = std::make_unique<MailComposer>(*_renderer, _shared->data, *_shared->content, _shared->locale,
        _shared->assets->fonts, _shared->assets->theme, _buttons, _messages, *_session, *_shared->resources,
        _composer ? _composer->draft() : _session->state()->draft, _now, _shared->localized, ScriptCancellation{},
        _replyRequest ? &_replyRequest->fields : nullptr);
    next->draw();
    retireComposer(); retireMemory(); retireStatus(); _mail.reset();
    _hardwareView.reset(); _hardware.reset(); _financeView.reset(); _finance.reset();
    _composer = std::move(next); _toolbar->setSelection(HudAction::SendMail); _notifications->setSelection({});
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
    if (_gatewayDefinitions.entries().empty())
        _gatewayDefinitions.load(*_shared->resources);
    const auto *definition = _gatewayDefinitions.find(_session->state()->gateway.definition);
    if (!definition)
        throw std::runtime_error("Selected gateway definition is missing");
    auto removed = _expandedActive ? _expanded->registrations() : _map->registrations();
    const auto local = _finance    ? _finance->registrations()
                       : _hardware ? _hardware->registrations()
                       : _memory   ? _memory->registrations()
                       : _composer ? _composer->registrations()
                       : _mail     ? _mail->registrations()
                       : _status   ? _status->registrations()
                                   : std::vector<std::shared_ptr<Button>>{};
    removed.insert(removed.end(), local.begin(), local.end());
    const auto animation = _expandedActive ? _expanded->animation() : _map->animation();
    ButtonManager::Replacement replacement(_buttons, removed);
    auto next = std::make_unique<GatewayLayout>(*_renderer, _shared->data, *_shared->content, _shared->locale,
                                                _shared->assets->fonts, _shared->assets->theme, _buttons, _messages,
                                                *_session, *definition, *_shared->resources, _now, _shared->localized);
    next->draw();
    _financeView.reset();
    _finance.reset();
    retireMemory();
    retireStatus();
    retireComposer();
    _mail.reset();
    _hardwareView.reset();
    _hardware.reset();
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
    if (_effect == Effect::Composer) { installComposer(); return; }
    if (_effect == Effect::Mail) {
        installMail(*_mailRequest);
        return;
    }
    if (_effect == Effect::Software) {
        if (!_nextSoftwareOpen) _software.reset();
        else if (!_software || !_software->visible()) {
            ButtonManager::Replacement replacement(_buttons, std::span<const std::shared_ptr<Button>>{});
            auto next = std::make_unique<SoftwareLauncher>(*_renderer, _shared->data, *_shared->content, _shared->locale,
                _shared->assets->fonts, _shared->assets->theme, _buttons, _messages, *_session, now, _shared->localized);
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
        installPublic(_nextPublic, now, _nextConnection.get());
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
        else
            _messages.show(_staged->first, _staged->second, now);
        return;
    }
    if (_effect == Effect::Links) {
        installMap(false);
        clearRemote();
        _links = std::move(_nextLinks);
        _linksView = std::move(_nextLinksView);
        if (_started)
            _links->start();
        if (_staged)
            _messages.show(_staged->first, _staged->second, now);
        return;
    }
    if (_effect != Effect::Gateway)
        return;
    installMap(false);
    clearRemote();
    _gateway = std::move(_nextGateway);
    registerGateway(*_gateway);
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
    if (!disconnected)
        passive("dialogscreen", {0, 0, 0, 0}, " ");
    passive(disconnected ? "disconnectedscreen_maintitle" : "dialogscreen_maintitle", page.text[0].bounds,
            page.text[0].text);
    passive(disconnected ? "disconnectedscreen_subtitle" : "dialogscreen_subtitle", page.text[1].bounds,
            page.text[1].text);
    passive(disconnected  ? "disconnectedscreen_message"
            : page.second ? "caption 0 0"
                          : "text2 0 0",
            page.text[2].bounds, page.text[2].text);
    const std::array<std::string, 2> ids =
        page.second ? std::array<std::string, 2>{"runtutorial 43 0 127.0.0.1", "dontruntutorial 0 0 127.0.0.1"}
                    : std::array<std::string, 2>{disconnected             ? "disconnectedscreen_click 0 127.0.0.1"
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
}
void Desktop::installDisconnection() {
    if (!live() || !_nextDisconnect || !_nextGateway || !_session->state()->connected ||
        _session->state()->route != _nextDisconnect->before)
        throw std::runtime_error("Disconnect source changed before publication");
    auto removed = remoteRegistrations();
    const auto map = _expandedActive ? _expanded->registrations() : std::vector<std::shared_ptr<Button>>{};
    removed.insert(removed.end(), map.begin(), map.end());
    ButtonManager::Replacement replacement(_buttons, removed);
    registerGateway(*_nextGateway);
    if (_expandedActive) {
        replacement.attach(map);
        _expanded->prepareResume(_nextDisconnect->candidate);
    }
    // Destination controls and all fallible preparation precede model/header publication.
    _header->publishLocation(std::move(_nextDisconnect->location));
    _session->state()->route.swap(_nextDisconnect->candidate.route);
    _session->state()->connected = false;
    _map->clearDisconnectCaption();
    if (_expandedActive)
        _expanded->clearStatus();
    clearRemote();
    _gateway = std::move(_nextGateway);
    replacement.commit();
}
void Desktop::updateGateway(std::uint32_t now) {
    if (!_gateway || !_gateway->reveal || _navigationFailed)
        return;
    try {
        _gateway->reveal->update(now);
        if (_gateway->text[2].text == _gateway->reveal->text())
            return;
        auto selected = *_gateway->message;
        selected.message.text = _gateway->reveal->text();
        auto part = prepareRemoteText(_shared->data, _shared->assets->fonts, selected, RemoteTextStyle::Body,
                                      _gateway->text[2].bounds, !_shared->localized && _shared->locale == "en");
        auto caption = part.text;
        _gateway->text[2] = std::move(part);
        _gateway->controls[2]->caption = std::move(caption);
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

    for (unsigned i = 0; i < (page.second ? 5U : 4U); ++i) {
        const auto &part = page.text[i];
        if (i < 3) {
            _gatewayPainter.draw(part);
            continue;
        }
        const auto b = part.bounds;
        const auto button = page.controls.empty() ? std::shared_ptr<Button>{}
                                                  : page.controls[i + (page.kind == "disconnected" ? 0 : 1)];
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
    if (_software)
        if (auto error = _software->takeError()) record("desktop.software", *error);
    if (auto e = _header->takeError())
        record("desktop.header", *e);
    if (auto e = _toolbar->takeError())
        record("desktop.toolbar", *e);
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
        constexpr std::array names{"none", "hardware", "memory", "status", "finance", "send-mail", "software"};
        request("toolbar", names[static_cast<unsigned>(*r)], now);
    }
    if (auto r = _notifications->takeRequest()) {
        _mailRequest = r->entry;
        request("notification", r->close ? "close" : r->entry.kind == NotificationKind::Message ? "mail" : "mission", now);
        _mailRequest.reset();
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
        if (_account->takeMenuRequest())
            request("bank", "menu", now);
    }
    if (_finance) {
        if (auto error = _finance->takeError())
            record("desktop.finance", *error);
        if (auto action = _finance->takeRequest())
            request("finance", *action == FinanceAction::Close ? "close" : "account", now);
    }
    if (_layout) {
        if (auto error = _layout->takeError())
            record("desktop.gateway-layout", *error);
        if (_layout->takeCloseRequest())
            request("gateway-layout", "close", now);
    }
    if (_composer) {
        if (auto error = _composer->takeError()) record("desktop.compose", *error);
        if (!_messages.visible() && _composer->takeCloseRequest()) request("composer", "close", now);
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
    if (_links)
        if (auto request = _links->takeRequest())
            requestLink(std::move(*request), now);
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
    _header->setEventTime(now);
    _toolbar->setEventTime(now);
    _notifications->setEventTime(now);
    _map->setEventTime(now);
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
    if (_public)
        _public->setEventTime(now);
    if (_bank)
        _bank->setEventTime(now);
    if (_account)
        _account->setEventTime(now);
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
    if (event.type == SDL_EVENT_KEY_DOWN && _gateway && _gateway->kind == "disconnected" && !_messages.visible() &&
        (event.key.key == SDLK_RETURN || event.key.key == SDLK_KP_ENTER)) {
        if (_session->state()->speed)
            request("gateway", "continue", now);
        return;
    }
    if (_composer && enter && _composer->event(event)) { consume(now); serviceErrors(now); return; }
    if (_links)
        _links->event(event, now);
    else
        _buttons.event(*_renderer, event);
    if (_composer) _composer->synchronizeInput();
    consume(now);
    serviceErrors(now);
}
void Desktop::update(std::uint32_t now) {
    if (!live())
        return;
    _now = now;
    _toolbar->update(now);
    _header->update(now);
    _notifications->update(now);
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
    if (_mail)
        _mail->update(now);
    if (_composer)
        _composer->update(now);
    if (_memory && _session->state()->speed)
        _memory->update(now);
    if (_links && _session->state()->speed)
        _links->update(now);
    if (_public)
        _public->update(now);
    if (_bank)
        _bank->update(now);
    if (_account && _session->state()->speed)
        _account->update(now);
    consume(now);
    serviceErrors(now);
    updateDialler(now);
    updateGateway(now);
    _messages.update(now);
    _buttons.updateTooltip(now);
}
void Desktop::reportSaveFailure(std::uint32_t now) {
    _saveFailure = true;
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
    const char *key = _saveFailure ? "desktop.logoff.failed" : _clockFailure ? "desktop.clock.failed" : nullptr;
    if (!key)
        return;
    _messages.show(_shared->content->catalogs().lookup(_shared->locale, "org.hackerelite.base:ui.action.failed.title"),
                   _shared->content->catalogs().lookup(_shared->locale, std::string("org.hackerelite.base:") + key),
                   now);
    if (_saveFailure)
        _saveFailure = false;
    else
        _clockFailure = false;
}
bool Desktop::takeLogoffRequest() {
    const auto value = std::exchange(_logoff, false);
    return value && live();
}
std::optional<std::string> Desktop::takeError() { return std::exchange(_error, {}); }
std::vector<SoundCommand> Desktop::takeSoundCommands() {
    auto result = _sounds.take();
    if (_notifications) {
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
bool Desktop::animating() const {
    return live() && (_session->state()->speed || (_expandedActive && _expanded->animating()) ||
                      (_composer && _composer->animating()) || (_mail && _mail->animating()) || (_software && _software->animating()) || _toolbar->animating() || _notifications->animating() || (_public && _public->animating()) ||
                      (_bank && _bank->animating()) || (_gateway && _gateway->reveal && _gateway->reveal->active()) ||
                      (_links && _links->animating()) || _messages.animating() || _buttons.tooltipAnimating());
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
    if (!_layout)
        _mapView->draw(*_map);
    _toolbarView->draw(*_toolbar);
    _headerView->draw(*_header);
    _cpuView->draw(*_cpu);
    _notificationView->draw(*_notifications);
    if (_links)
        _linksView->draw(*_links);
    else if (_gateway)
        drawGateway(*_gateway);
    else if (_public)
        _public->draw();
    else if (_bank)
        _bankView->draw(*_bank);
    else if (_account)
        _accountView->draw(*_account);
    if (_expandedActive)
        _expanded->draw();
    if (_finance)
        _financeView->draw(*_finance);
    if (_hardware)
        _hardwareView->draw(*_hardware);
    if (_status)
        _statusView->draw(*_status);
    if (_memory)
        _memory->draw();
    if (_mail)
        _mail->draw();
    if (_composer)
        _composer->draw();
    if (_layout)
        _layout->draw();
    if (_software)
        _software->draw();
    if (_dialler)
        _dialler->draw();
    _tooltips.draw(_buttons);
    _messageView.draw(_messages);
}
} // namespace HackerElite
