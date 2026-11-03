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
        auto next = std::make_unique<LoadingSequence>(_shared->data, *_shared->content, _shared->locale,
            _shared->assets->fonts, _shared->localized, now, ScriptCancellation{}, _shared->resources.get(), _shared->resourceVariant);
        if (next->takeError()) throw std::runtime_error("Selected loading start failed");
        auto view = std::make_unique<LoadingSequenceView>(*_renderer, _shared->assets->fonts, _shared->assets->theme, next.get());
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
        _connectionView.reset(); _connection.reset();
        _explanationView.reset(); _explanation.reset();
        _gatewayView.reset(); _gateway.reset(); _gatewayPending=false;
        _registration.reset(); _registrationDraft.reset(); _onboardingProfile.reset();
        _loadingView.reset(); _loading.reset(); _aboutView.reset(); _about.reset(); _menuView.reset(); _menu.reset();
        _membershipView.reset(); _membership.reset(); _menuImages.reset(); _login = std::move(next); _exitErrorLogged = false;
    } catch (const std::exception &) {
        _failed = true;
        std::fputs("Hacker Elite: Return to login could not initialize its selected providers\n", stderr);
        activeMessages().show(_shared->content->catalogs().lookup(_shared->locale, "org.hackerelite.base:ui.action.failed.title"),
            _shared->content->catalogs().lookup(_shared->locale, "org.hackerelite.base:ui.action.failed.body"), now);
    }
}
void Frontend::enterAbout(std::uint32_t now) {
    std::string provider="org.hackerelite.base:onboarding.public-server-about";
    try {
        provider=_shared->content->behavior(provider).provider;
        auto next=std::make_unique<PublicServerAbout>(_shared->data,*_shared->content,_shared->locale,_shared->assets->fonts,_shared->localized,now);
        if(next->takeError())throw std::runtime_error("Selected About start failed");
        auto view=std::make_unique<PublicServerAboutView>(*_renderer,_shared->assets->fonts,_shared->assets->theme);
        _loadingView.reset();_loading.reset();_menuView.reset();_menu.reset();_about=std::move(next);_aboutView=std::move(view);
    }catch(const std::exception &){
        _failed=true;std::fprintf(stderr,"Hacker Elite: About provider '%s' could not initialize\n",provider.c_str());
        activeMessages().show(_shared->content->catalogs().lookup(_shared->locale,"org.hackerelite.base:ui.action.failed.title"),
            _shared->content->catalogs().lookup(_shared->locale,"org.hackerelite.base:ui.action.failed.body"),now);
    }
}
void Frontend::consumeAbout(std::uint32_t now){
    if(_about->takeError()){_failed=true;std::fprintf(stderr,"Hacker Elite: About provider '%s' failed\n",_about->provider().c_str());}
    if(_about->takeReturnRequest()){enterLogin(now);return;}
    if(_about->takeMenuRequest())enterMenu(now);
}
void Frontend::enterMenu(std::uint32_t now) {
    std::string provider="org.hackerelite.base:onboarding.public-server-menu";
    try {
        provider=_shared->content->behavior(provider).provider;
        auto next=std::make_unique<PublicServerMenu>(_shared->data,*_shared->content,_shared->locale,_shared->assets->fonts,
            _shared->localized,now,_shared->resources.get(),ScriptCancellation{},_menuImages);
        if(next->takeError())throw std::runtime_error("Selected menu start failed");
        auto view=std::make_unique<PublicServerMenuView>(*_renderer,_shared->assets->fonts,_shared->assets->theme,*next);
        _menuImages=next->images();
        _aboutView.reset();_about.reset();_membershipView.reset();_membership.reset();_menu=std::move(next);_menuView=std::move(view);
    } catch(const std::exception &) {
        _failed=true;std::fprintf(stderr,"Hacker Elite: Menu provider '%s' could not initialize\n",provider.c_str());
        activeMessages().show(_shared->content->catalogs().lookup(_shared->locale,"org.hackerelite.base:ui.action.failed.title"),
            _shared->content->catalogs().lookup(_shared->locale,"org.hackerelite.base:ui.action.failed.body"),now);
    }
}
void Frontend::consumeMenu(std::uint32_t now) {
    if(_menu->takeError()){_failed=true;std::fprintf(stderr,"Hacker Elite: Menu provider '%s' failed\n",_menu->provider().c_str());}
    if(_menu->takeReturnRequest()){enterLogin(now);return;}
    if(const auto request=_menu->takeRequest()) {
        if(*request==PublicServerDestination::About)enterAbout(now);
        else enterMembership(now);
    }
}
MessageBox &Frontend::activeMessages() {
    if(_login)return _login->controls.messages;
    if(_loading)return _loading->messages;
    if(_about)return _about->messages;
    if(_menu)return _menu->messages;
    if(_membership)return _membership->messages;
    if(_registration)return _registration->messages;
    if(_gateway)return _gateway->messages;
    if(_explanation)return _explanation->messages;
    if(_connection)return _connection->messages;
    throw std::logic_error("Frontend has no active screen");
}
void Frontend::enterMembership(std::uint32_t now) {
    std::string provider="org.hackerelite.base:onboarding.public-server-membership";
    try {
        provider=_shared->content->behavior(provider).provider;
        auto next=std::make_unique<PublicServerMembership>(_shared->data,*_shared->content,_shared->locale,
            _shared->assets->fonts,_shared->localized,now);
        if(next->takeError())throw std::runtime_error("Selected membership start failed");
        auto view=std::make_unique<PublicServerMembershipView>(*_renderer,_shared->assets->fonts,_shared->assets->theme);
        _menuView.reset();_menu.reset();_membership=std::move(next);_membershipView=std::move(view);
    }catch(const std::exception &){
        _failed=true;std::fprintf(stderr,"Hacker Elite: Membership provider '%s' could not initialize\n",provider.c_str());
        activeMessages().show(_shared->content->catalogs().lookup(_shared->locale,"org.hackerelite.base:ui.action.failed.title"),
            _shared->content->catalogs().lookup(_shared->locale,"org.hackerelite.base:ui.action.failed.body"),now);
    }
}
void Frontend::consumeMembership(std::uint32_t now) {
    if(_membership->takeError()){_failed=true;std::fprintf(stderr,"Hacker Elite: Membership provider '%s' failed\n",_membership->provider().c_str());}
    if(_membership->takeReturnRequest()){enterLogin(now);return;}
    if(const auto request=_membership->takeRequest()) {
        if(*request==MembershipDestination::Menu)enterMenu(now);
        else enterRegistration(now);
    }
}
void Frontend::enterRegistration(std::uint32_t now) {
    std::string provider="org.hackerelite.base:onboarding.registration";
    try {
        provider=_shared->content->behavior(provider).provider;
        auto next=std::make_unique<RegistrationScreen>(*_window,*_renderer,*_shared,bool(_registrationDraft),now);
        if(next->takeError())throw std::runtime_error("Selected registration start failed");
        _membershipView.reset(); _membership.reset(); _registration=std::move(next);
    } catch(const std::exception &) {
        _failed=true;std::fprintf(stderr,"Hacker Elite: Registration provider '%s' could not initialize\n",provider.c_str());
        activeMessages().show(_shared->content->catalogs().lookup(_shared->locale,"org.hackerelite.base:ui.action.failed.title"),
            _shared->content->catalogs().lookup(_shared->locale,"org.hackerelite.base:ui.action.failed.body"),now);
    }
}
void Frontend::consumeRegistration(std::uint32_t now) {
    if(_registration->takeError()){_failed=true;std::fprintf(stderr,"Hacker Elite: Registration provider '%s' failed\n",_registration->provider().c_str());}
    if(_registration->takeReturnRequest()){enterLogin(now);return;}
    if(auto draft=_registration->takeRegistration()) {
        _registrationDraft=std::move(draft); _gatewayPending=true; enterGateway(now); return;
    }
    if (_gatewayPending && !_registration->messages.visible()) enterGateway(now);
}
void Frontend::enterGateway(std::uint32_t now) {
    std::string provider="org.hackerelite.base:onboarding.gateway-selection";
    try {
        if (!_registrationDraft) throw std::logic_error("Gateway selection requires an owned registration");
        provider=_shared->content->behavior(provider).provider;
        auto next=std::make_unique<NearestGateway>(_shared->data,*_shared->content,_shared->locale,_shared->assets->fonts,
            _shared->localized,_shared->defconMap?GatewayMapVariant::Defcon:GatewayMapVariant::Original,_shared->resources.get(),now);
        if(next->takeError())throw std::runtime_error("Selected gateway start failed");
        auto view=std::make_unique<NearestGatewayView>(*_renderer,_shared->assets->fonts,_shared->assets->theme,*next);
        _registration.reset(); _gateway=std::move(next); _gatewayView=std::move(view); _gatewayPending=false;
    } catch(const std::exception &) {
        _failed=true;std::fprintf(stderr,"Hacker Elite: Gateway provider '%s' could not initialize\n",provider.c_str());
        activeMessages().show(_shared->content->catalogs().lookup(_shared->locale,"org.hackerelite.base:ui.action.failed.title"),
            _shared->content->catalogs().lookup(_shared->locale,"org.hackerelite.base:gateway.map.failed"),now);
    }
}
void Frontend::consumeGateway(std::uint32_t now) {
    if(_gateway->takeError()){_failed=true;std::fprintf(stderr,"Hacker Elite: Gateway provider '%s' failed\n",_gateway->provider().c_str());}
    if(_gateway->takeReturnRequest()){enterLogin(now);return;}
    if(_gateway->takeExplanationRetry()){enterExplanation(now);return;}
    const auto choice = _gateway->takeRequest();
    if (!choice || _onboardingProfile) return;
    OnboardingWriteResult result{OnboardingWriteError::Io, {}, {}};
    if (_shared->onboarding && _registrationDraft) {
        try {
            OnboardingIdentity identity{_shared->content->canonical(), _shared->content->sha256(), {}, {}};
            for (const auto &[target, provider] : _shared->content->providers()) {
                const auto selected = _shared->content->behavior(target);
                if (selected.declaration.stateSchema) identity.stateSchemas.emplace(provider, *selected.declaration.stateSchema);
            }
            for (const auto &id : _shared->content->catalogs().order())
                identity.releases.emplace(id, _shared->content->catalogs().identity(id).version);
            std::optional<OnboardingProfile> prepared{OnboardingProfile{*_registrationDraft, *choice,
                OnboardingProfile::Stage::GatewaySelected, std::move(identity)}};
            result = _shared->onboarding->create(*prepared);
            if (result.succeeded()) {
                _onboardingProfile.swap(prepared);
                _gateway->commitSelection();
            }
        } catch (const std::exception &) {
            std::fputs("Hacker Elite: Could not prepare the onboarding checkpoint\n", stderr);
        }
    }
    if (result.cleanup) std::fputs("Hacker Elite: Onboarding staging cleanup failed\n", stderr);
    if (result.succeeded()) { enterExplanation(now); return; }
    const char *id = !_shared->onboarding ? "gateway.save.unavailable"
        : result.cleanup ? "gateway.save.cleanup"
        : result.error == OnboardingWriteError::Duplicate ? "gateway.save.duplicate" : "gateway.save.failed";
    try {
        _gateway->messages.show(_shared->content->catalogs().lookup(_shared->locale,
            "org.hackerelite.base:ui.action.failed.title"),
            _shared->content->catalogs().lookup(_shared->locale, std::string("org.hackerelite.base:") + id), now);
    } catch (const std::exception &) {
        _failed=true;
        std::fputs("Hacker Elite: Could not display gateway storage feedback\n", stderr);
    }
}
void Frontend::enterExplanation(std::uint32_t now) {
    std::string provider="org.hackerelite.base:onboarding.gateway-explanation";
    try {
        if (!_onboardingProfile || _onboardingProfile->stage!=OnboardingProfile::Stage::GatewaySelected || !_onboardingProfile->identity)
            throw std::logic_error("Gateway explanation requires a published checkpoint");
        provider=_shared->content->behavior(provider).provider;
        auto next=std::make_unique<GatewayExplanation>(_shared->data,*_shared->content,_shared->locale,_shared->assets->fonts,
            _shared->localized,_shared->resources.get(),now);
        if(next->takeError())throw std::runtime_error("Selected gateway explanation failed");
        auto view=std::make_unique<GatewayExplanationView>(*_renderer,_shared->assets->fonts,_shared->assets->theme,*next);
        _gatewayView.reset(); _gateway.reset(); _explanation=std::move(next); _explanationView=std::move(view);
    } catch(const std::exception &) {
        _failed=true;std::fprintf(stderr,"Hacker Elite: Gateway explanation provider '%s' could not initialize\n",provider.c_str());
        _gateway->reportExplanationFailure(now);
    }
}
void Frontend::consumeExplanation(std::uint32_t now) {
    if(_explanation->takeError()){_failed=true;std::fprintf(stderr,"Hacker Elite: Gateway explanation provider '%s' failed\n",_explanation->provider().c_str());}
    if(_explanation->takeReturnRequest()){enterLogin(now);return;}
    if(_explanation->takeConnectionRequest())enterConnection(now);
}
void Frontend::enterConnection(std::uint32_t now) {
    std::string provider="org.hackerelite.base:onboarding.gateway-connection";
    try {
        if (!_onboardingProfile || _onboardingProfile->stage!=OnboardingProfile::Stage::GatewaySelected)
            throw std::logic_error("Gateway connection requires a selected checkpoint");
        provider=_shared->content->behavior(provider).provider;
        auto next=std::make_unique<LoadingSequence>(_shared->data,*_shared->content,_shared->locale,_shared->assets->fonts,
            _shared->localized,now,ScriptCancellation{},_shared->resources.get(),_shared->resourceVariant,LoadingSequenceKind::Gateway);
        if(next->takeError())throw std::runtime_error("Selected gateway connection failed");
        auto view=std::make_unique<LoadingSequenceView>(*_renderer,_shared->assets->fonts,_shared->assets->theme,next.get());
        _explanationView.reset();_explanation.reset();_connection=std::move(next);_connectionView=std::move(view);
    }catch(const std::exception &){
        _failed=true;std::fprintf(stderr,"Hacker Elite: Gateway connection provider '%s' could not initialize\n",provider.c_str());
        _explanation->messages.show(_shared->content->catalogs().lookup(_shared->locale,"org.hackerelite.base:ui.action.failed.title"),
            _shared->content->catalogs().lookup(_shared->locale,"org.hackerelite.base:gateway.connection.failed"),now);
        return;
    }
    consumeConnection(now);
}
void Frontend::consumeConnection(std::uint32_t now) {
    if(_connection->takeError()){_failed=true;std::fprintf(stderr,"Hacker Elite: Gateway connection provider '%s' failed\n",_connection->provider().c_str());}
    if(_connection->takeReturnRequest()){enterLogin(now);return;}
    if(_connection->takeGatewayCompletionRequest() || _connection->takeCompletionRetry()) completeConnection(now);
}
void Frontend::completeConnection(std::uint32_t now) {
    if (!_onboardingProfile || _onboardingProfile->stage==OnboardingProfile::Stage::GatewayConnected) return;
    OnboardingWriteResult result{OnboardingWriteError::Io,{},{}};
    try {
        auto prepared=_onboardingProfile; prepared->stage=OnboardingProfile::Stage::GatewayConnected;
        if (_shared->onboarding) result=_shared->onboarding->complete(*_onboardingProfile);
        if (result.succeeded()) _onboardingProfile.swap(prepared);
    } catch (const std::exception &) { std::fputs("Hacker Elite: Could not prepare onboarding completion\n",stderr); }
    if (result.cleanup) std::fputs("Hacker Elite: Onboarding completion staging cleanup failed\n",stderr);
    if (result.succeeded()) { _connection->commitCompletion(now); return; }
    const auto id=result.error==OnboardingWriteError::Mismatch || result.error==OnboardingWriteError::InvalidIdentity
        ? "org.hackerelite.base:gateway.completion.mismatch" : result.cleanup
        ? "org.hackerelite.base:gateway.save.cleanup" : "org.hackerelite.base:gateway.completion.failed";
    _connection->reportCompletionFailure(id,now);
}

void Frontend::event(const SDL_Event &event, std::uint32_t now) {
    if (_close) return;
    if (_connection) {_connection->event(*_renderer,event);consumeConnection(now);return;}
    if (_explanation) {_explanation->event(*_renderer,event,now);consumeExplanation(now);return;}
    if (_gateway) {_gateway->event(*_renderer,event,now);consumeGateway(now);return;}
    if (_registration) {_registration->event(event,now);consumeRegistration(now);return;}
    if (_membership) {_membership->event(*_renderer,event,now);consumeMembership(now);return;}
    if (_menu) {_menu->event(*_renderer,event,now);consumeMenu(now);return;}
    if (_about) {_about->event(*_renderer,event,now);consumeAbout(now);return;}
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
    else if(_connection){_connection->update(now);consumeConnection(now);}
    else if(_gateway){_gateway->update(now);consumeGateway(now);}
    else if(_explanation){_explanation->update(now);consumeExplanation(now);}
    else if(_registration){_registration->update(now);consumeRegistration(now);}
    else if(_membership){_membership->update(now);consumeMembership(now);}
    else if(_menu){_menu->update(now);consumeMenu(now);}
    else if(_about){_about->update(now);consumeAbout(now);}
    else {
        _loading->update(now);
        if (_loading->takeError()) {
            _failed = true; std::fprintf(stderr, "Hacker Elite: Loading provider '%s' failed\n", _loading->provider().c_str());
        }
        if(_loading->takePublicServerRequest())enterAbout(now);
    }
}
void Frontend::draw(std::int64_t unixSeconds) {
    if (_connection) _connectionView->draw(*_connection); else if (_explanation) _explanationView->draw(*_explanation); else if (_gateway) _gatewayView->draw(*_gateway); else if (_registration) _registration->draw(unixSeconds); else if (_login) _login->draw(unixSeconds); else if(_loading)_loadingView->draw(*_loading);else if(_about)_aboutView->draw(*_about);
    else if(_menu)_menuView->draw(*_menu);else _membershipView->draw(*_membership);
}
bool Frontend::animating() const { return _connection?_connection->animating():_explanation?_explanation->animating():_gateway?_gateway->animating():_registration?_registration->animating():_login?_login->animating():_loading?_loading->animating():_about?_about->animating():_menu?_menu->animating():_membership->animating(); }
} // namespace HackerElite
