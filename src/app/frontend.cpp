// SPDX-License-Identifier: GPL-3.0-or-later

#include "app/frontend.h"
#include <cstdio>

namespace HackerElite {
Frontend::Frontend(SDL_Window &window, SDL_Renderer &renderer, const CatalogLoginData &shared, std::uint32_t now)
    : _window(&window), _renderer(&renderer), _shared(&shared), _login(std::make_unique<LoginScreen>(window, renderer, shared, now)) {}
void Frontend::enterLoading(std::uint32_t now) {
    std::string provider = "org.hackerelite.base:onboarding.initial-loading";
    try {
        provider = _shared->content->behavior(provider).provider;
        auto next = std::make_unique<FirstLoading>(_shared->data, *_shared->content, _shared->locale,
            _shared->assets->fonts, _shared->localized, now, ScriptCancellation{}, _shared->resources.get(), _shared->resourceVariant);
        if (next->takeError()) throw std::runtime_error("Selected loading start failed");
        auto view = std::make_unique<FirstLoadingView>(*_renderer, _shared->assets->fonts, _shared->assets->theme);
        _login.reset(); _loading = std::move(next); _loadingView = std::move(view);
    } catch (const std::exception &) {
        _failed = true;
        std::fprintf(stderr, "Hacker Elite: Loading provider '%s' could not initialize\n", provider.c_str());
        _login->controls.messages.show(_shared->content->catalogs().lookup(_shared->locale, "org.hackerelite.base:ui.action.failed.title"),
            _shared->content->catalogs().lookup(_shared->locale, "org.hackerelite.base:ui.action.failed.body"), now);
    }
}
void Frontend::enterLogin(std::uint32_t now) {
    try {
        auto next = std::make_unique<LoginScreen>(*_window, *_renderer, *_shared, now);
        _loadingView.reset(); _loading.reset(); _login = std::move(next); _exitErrorLogged = false;
    } catch (const std::exception &) {
        _failed = true;
        std::fputs("Hacker Elite: Return to login could not initialize its selected providers\n", stderr);
        _loading->messages.show(_shared->content->catalogs().lookup(_shared->locale, "org.hackerelite.base:ui.action.failed.title"),
            _shared->content->catalogs().lookup(_shared->locale, "org.hackerelite.base:ui.action.failed.body"), now);
    }
}
void Frontend::event(const SDL_Event &event, std::uint32_t now) {
    if (_close) return;
    if (_loading) {
        _loading->buttons.event(*_renderer, event);
        if (_loading->takeReturnRequest()) enterLogin(now);
        return;
    }
    _login->input.event(event);
    if (_login->roster.takeError()) {
        _failed = true; std::fprintf(stderr, "Hacker Elite: Roster unavailable for provider '%s'\n", _login->roster.provider().c_str());
    }
    if (_login->retirement.takeError()) {
        _failed = true; std::fprintf(stderr, "Hacker Elite: Retirement provider '%s' failed\n", _login->retirement.provider().c_str());
    }
    if (const auto result = _login->retirement.takeResult(); result && !result->succeeded()) {
        _failed = true; std::fprintf(stderr, "Hacker Elite: Retirement storage failed for provider '%s' (stage %u, error %d)\n",
            _login->retirement.provider().c_str(), static_cast<unsigned>(result->stage), result->error.value());
    }
    if (auto error = _login->actions.takeError()) {
        _failed = true; std::fprintf(stderr, "Hacker Elite: Login navigation provider '%s' failed\n", error->provider.c_str());
    }
    if (auto request = _login->actions.takeRequest()) {
        if (request->destination == LoginDestination::NewUser) { enterLoading(now); return; }
        if (request->destination == LoginDestination::Load) _login->loading.load(request->username, now);
        else _login->actions.reportUnavailable(*request, now);
    }
    if (_login->loading.takeError()) {
        _failed = true; std::fprintf(stderr, "Hacker Elite: Load feedback provider '%s' failed\n", _login->loading.provider().c_str());
    }
    if (_login->exit.failed() && !_exitErrorLogged) {
        _failed = true; std::fprintf(stderr, "Hacker Elite: %s\n", _login->exit.lastError().c_str()); _exitErrorLogged = true;
    }
    if (_login->exit.closeRequested()) _close = true;
}
void Frontend::update(std::uint32_t now) {
    if (_close) return;
    if (_login) _login->update(now);
    else {
        _loading->update(now);
        if (_loading->takeError()) {
            _failed = true; std::fprintf(stderr, "Hacker Elite: Loading provider '%s' failed\n", _loading->provider().c_str());
        }
    }
}
void Frontend::draw(std::int64_t unixSeconds) {
    if (_login) _login->draw(unixSeconds); else _loadingView->draw(*_loading);
}
bool Frontend::animating() const { return _login ? _login->animating() : _loading->animating(); }
} // namespace HackerElite
