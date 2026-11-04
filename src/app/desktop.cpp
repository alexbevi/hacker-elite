// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/desktop.h"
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
    _navigation = content.activate(
        behavior,
        {{"show_message",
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
              _nextLinks =
                  std::make_unique<Links>(_shared->data, *_shared->content, _shared->locale, _shared->assets->fonts,
                                          _buttons, _messages, *_session, _candidate ? *_candidate : *_session->state(),
                                          *_shared->resources, 768, _shared->localized);
              _nextLinksView =
                  std::make_unique<LinksView>(*_renderer, _shared->assets->fonts, _shared->assets->theme, *_nextLinks);
              _nextLinksView->draw(*_nextLinks);
              _effect = Effect::Links;
              return {};
          }}});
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
    _invoking = true;
    struct Call {
        Desktop &owner;
        explicit Call(Desktop &d) : owner(d) {}
        Call(const Call &) = delete;
        Call &operator=(const Call &) = delete;
        ~Call() {
            owner._invoking = false;
            owner._effect = Effect::None;
            owner._staged.reset();
            owner._nextGateway.reset();
            owner._nextLinksView.reset();
            owner._nextLinks.reset();
        }
    } call(*this);
    try {
        _navigation->invoke(operation, args);
        if (_candidate && _effect != Effect::Gateway && _effect != Effect::Links)
            throw std::runtime_error("Desktop start must supply a remote page");
        installEffect(now);
    } catch (const std::exception &why) {
        if (_candidate)
            throw;
        _navigationFailed = true;
        _navigation->cancel();
        record(behavior, why.what());
        _messages.show(
            _shared->content->catalogs().lookup(_shared->locale, "org.hackerelite.base:ui.action.failed.title"),
            _shared->content->catalogs().lookup(_shared->locale, "org.hackerelite.base:ui.action.failed.body"), now);
    }
}
void Desktop::prepareGateway(std::span<const ScriptValue> args) {
    auto page = std::make_unique<Gateway>();
    page->kind = std::get<std::string>(args[0]);
    if (page->kind != "started" && page->kind != "setup" && page->kind != "login")
        throw std::runtime_error("Unknown gateway page kind");
    const bool setup = page->kind == "setup", started = page->kind == "started";
    const std::array bounds{SDL_Rect{80, 60, 350, 25}, SDL_Rect{80, 80, 350, 20},
                            setup ? SDL_Rect{50, 120, 400, 280}
                                  : SDL_Rect{started ? 100 : 170, 210, started ? 340 : 270, 15},
                            SDL_Rect{300, 350, 50, 20}, SDL_Rect{200, 350, 50, 20}};
    const std::array styles{RemoteTextStyle::Title, RemoteTextStyle::Subtitle,
                            setup ? RemoteTextStyle::Body : RemoteTextStyle::Text, RemoteTextStyle::Button,
                            RemoteTextStyle::Button};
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
void Desktop::installEffect(std::uint32_t now) {
    if (_effect == Effect::Message) {
        _messages.show(_staged->first, _staged->second, now);
        return;
    }
    if (_effect == Effect::Links) {
        removeGateway();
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
    removeGateway();
    _linksView.reset();
    _links.reset();
    _gateway = std::move(_nextGateway);
    const auto passive = [this](std::string id, SDL_Rect bounds, std::string text) {
        auto b = _buttons.add(std::move(id), bounds);
        _gateway->controls.push_back(b);
        b->caption = std::move(text);
        for (auto action : {PointerAction::Move, PointerAction::Down, PointerAction::Up})
            b->on(action, {});
        return b;
    };
    passive("dialogscreen", {0, 0, 0, 0}, " ");
    passive("dialogscreen_maintitle", _gateway->text[0].bounds, _gateway->text[0].text);
    passive("dialogscreen_subtitle", _gateway->text[1].bounds, _gateway->text[1].text);
    passive(_gateway->second ? "caption 0 0" : "text2 0 0", _gateway->text[2].bounds, _gateway->text[2].text);
    const std::array<std::string, 2> ids =
        _gateway->second ? std::array<std::string, 2>{"runtutorial 43 0 127.0.0.1", "dontruntutorial 0 0 127.0.0.1"}
                         : std::array<std::string, 2>{
                               _gateway->kind == "started" ? "okbutton 7 0 127.0.0.1" : "okbutton 0 0 127.0.0.1", ""};
    for (unsigned i = 0; i < (_gateway->second ? 2U : 1U); ++i) {
        auto b = _buttons.add(ids[i], _gateway->text[i + 3].bounds);
        _gateway->controls.push_back(b);
        b->caption = _gateway->text[i + 3].text;
        b->tooltip = _gateway->tips[i];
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
        const std::string action = _gateway->second ? (i ? "skip" : "tutorial") : "continue";
        b->on(PointerAction::Up, [this, action](Button &) { request("gateway", action, _now); });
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
        const auto button = page.controls.empty() ? std::shared_ptr<Button>{} : page.controls[i + 1];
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
    if (auto e = _header->takeError())
        record("desktop.header", *e);
    if (auto e = _toolbar->takeError())
        record("desktop.toolbar", *e);
    if (auto e = _notifications->takeError())
        record("desktop.notifications", *e);
    if (auto e = _map->takeError())
        record("desktop.compact-map", *e);
    if (_links)
        if (auto e = _links->takeError())
            record("desktop.links", *e);
    if (_header->takeLogoffRequest())
        _logoff = true;
    if (auto r = _toolbar->takeRequest()) {
        constexpr std::array names{"none", "hardware", "memory", "status", "finance", "send-mail", "software"};
        request("toolbar", names[static_cast<unsigned>(*r)], now);
    }
    if (auto r = _notifications->takeRequest())
        request("notification",
                r->close                                     ? "close"
                : r->entry.kind == NotificationKind::Message ? "mail"
                                                             : "mission",
                now);
    if (auto r = _map->takeRequest())
        request("map", *r == CompactMapAction::Expand ? "expand" : "disconnect", now);
    if (_links && _links->takeRequest())
        request("links", "connect", now);
}
void Desktop::event(const SDL_Event &event, std::uint32_t now) {
    if (!live())
        return;
    _now = now;
    _header->setEventTime(now);
    _toolbar->setEventTime(now);
    _notifications->setEventTime(now);
    _map->setEventTime(now);
    if (_links)
        _links->setEventTime(now);
    _buttons.event(*_renderer, event);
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
    _map->update(now);
    if (_links && _session->state()->speed)
        _links->update(now);
    consume(now);
    serviceErrors(now);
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
bool Desktop::animating() const {
    return live() && (_session->state()->speed || _toolbar->animating() || _notifications->animating() ||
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
    check(SDL_RenderClear(_renderer));
    _mapView->draw(*_map);
    _toolbarView->draw(*_toolbar);
    _headerView->draw(*_header);
    _cpuView->draw(*_cpu);
    _notificationView->draw(*_notifications);
    if (_links)
        _linksView->draw(*_links);
    else if (_gateway)
        drawGateway(*_gateway);
    _tooltips.draw(_buttons);
    _messageView.draw(_messages);
}
} // namespace HackerElite
