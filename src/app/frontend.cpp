// SPDX-License-Identifier: GPL-3.0-or-later

#include "app/frontend.h"
#include "debug/error_report.h"
#include "debug/log.h"
#include "profiles/onboarding_identity.h"
#include "game/session_creation.h"
#include "game/game_date_text.h"
#include "game/terminal_session.h"
#include "game/plot.h"
#include "game/company_world.h"
#include "game/gateway_locations.h"
#include <chrono>
#include <cstdio>
#include <utility>

namespace HackerElite {
namespace {
const Resources &frontendResources(const CatalogLoginData &shared) {
    if (!shared.resources)
        throw std::invalid_argument("Live frontend requires resources");
    return *shared.resources;
}
bool sameCheckpoint(const OnboardingProfile &left, const OnboardingProfile &right) {
    return left.registration == right.registration && left.gateway == right.gateway && left.stage == right.stage
        && left.identity && right.identity && left.identity->sameSavedGameplay(*right.identity);
}
Debug::ErrorReference reportSessionFailure(std::string_view operation, std::string_view stage,
    std::exception_ptr failure, Debug::ErrorReference reference = 0, std::optional<std::uint32_t> generation = {},
    std::source_location origin = std::source_location::current()) {
    Debug::ErrorReport report(Debug::Component::SaveLoad, "session.operation-failed", {}, reference, origin);
    try {
        if (failure) std::rethrow_exception(failure);
    } catch (const SessionStorageError &error) {
        report.code = std::string("session-storage.") + sessionStorageCode(error.code());
        report.origin = error.origin;
        if (error.stage) report.frames.emplace_back(error.stage);
        if (error.record) report.detail += std::string("record=") + sessionRecordCode(*error.record) + ' ';
        if (error.system) {
            report.detail += "system=" + std::to_string(error.system.value()) + ' ';
            if (error.system.category() == std::generic_category() || error.system.category() == std::system_category())
                report.detail += "system-message=" + error.system.message() + ' ';
        }
        if (error.cleanup) report.detail += "cleanup=" + std::to_string(error.cleanup.value()) + ' ';
        if (error.expectedGeneration)
            report.detail += "expected-generation=" + std::to_string(*error.expectedGeneration) + ' ';
        if (error.observedGeneration)
            report.detail += "observed-generation=" + std::to_string(*error.observedGeneration) + ' ';
    } catch (const ScriptError &error) {
        switch (error.reason) {
        case ScriptFailure::Runtime: report.code = "session.script-runtime"; break;
        case ScriptFailure::Instructions: report.code = "session.script-instruction-limit"; break;
        case ScriptFailure::Heap: report.code = "session.script-heap-limit"; break;
        case ScriptFailure::HostCalls: report.code = "session.script-host-call-limit"; break;
        case ScriptFailure::Cancelled: report.code = "session.script-cancelled"; break;
        }
        report.detail = "Enable --debug scripts for provider and export details. ";
    } catch (...) {
        // Unclassified errors may carry paths, credentials or other private text.
    }
    if (generation) report.detail += "live-generation=" + std::to_string(*generation);
    if (!report.detail.empty() && report.detail.back() == ' ') report.detail.pop_back();
    report.frames.emplace_back(stage);
    report.frames.emplace_back(operation);
    report.log();
    return report.reference;
}
}
Frontend::Frontend(SDL_Window &window, SDL_Renderer &renderer, CatalogLoginData &shared, std::uint32_t now,
                   AutosaveWriter autosaveWriter, OpeningRandom openingRandom)
    : _window(&window), _renderer(&renderer), _shared(&shared),
      _music(frontendResources(shared), _audio),
      _click(frontendResources(shared), _audio),
      _sounds(frontendResources(shared), _audio),
      _writeAutosave(std::move(autosaveWriter)),
      _openingRandom(std::move(openingRandom)),
      _login(std::make_unique<LoginScreen>(window, renderer, shared, now)) {
    chooseStartup(now);
    if (_click.availability() == ClickAvailability::Unavailable)
        std::fputs("Hacker Elite: Click sound unavailable; feedback disabled\n", stderr);
    if (_loading) serviceSounds(_loading->takeSoundCommands());
    serviceMusic();
    _audio.start();
}
void Frontend::serviceSounds(std::vector<SoundCommand> commands) {
    if (!_audioPreferencesReady) return;
    bool unavailable = false;
    for (const auto &command : commands)
        unavailable |= _sounds.execute(command).firstUnavailable;
    if (unavailable)
        std::fputs("Hacker Elite: Scene sounds unavailable; skipping affected cues\n", stderr);
}
void Frontend::serviceMusic() {
    if (!_audioPreferencesReady) return;
    if (std::exchange(_musicRequest, false))
        _music.request();
    _audio.update();
    _music.update();
}
void Frontend::chooseStartup(std::uint32_t now) {
    PreferenceValues settings;
    try {
        if (_shared->preferences)
            settings = _shared->preferences->values();
        auto fonts = prepareLoginFonts(settings.options.fontSize, now);
        if (settings.options.resolution != _optionsPreferences.resolution) {
            const auto [width, height] = windowResolutions[settings.options.resolution];
            if (!SDL_SetWindowSize(_window, width, height))
                throw std::runtime_error(SDL_GetError());
        }
        publishLoginFonts(std::move(fonts));
        _optionsPreferences = settings.options;
    } catch (const std::exception &) {
        _failed = true;
        _startupNotice = true;
        std::fputs("Hacker Elite: Application settings read failed; explicit retry required\n", stderr);
        servicePreferences(now);
        return;
    }
    applyAudioPreferences(settings.audio);
    _startupNotice = false;
    if (!_shared->preferences)
        return;
    try {
        const auto saved = settings.firstTime;
        std::optional<std::size_t> count;
        if (!saved.has_value()) {
            if (!_shared->profiles)
                throw std::runtime_error("Startup requires an active profile directory");
            const auto listing = _shared->profiles->list();
            if (listing.error)
                throw std::runtime_error("Startup roster scan failed");
            count = listing.entries.size();
        }
        const bool first = chooseFirstTime(saved, count);
        _startupNotice = false;
        if (first)
            enterLoading(now);
        else
            persistPreference(StartupTransition::ReturnToLogin);
    } catch (const std::exception &) {
        _failed = true;
        std::fputs("Hacker Elite: Startup selection failed; explicit retry required\n", stderr);
        _startupNotice = true;
        servicePreferences(now);
    }
}
void Frontend::applyAudioPreferences(const AudioPreferences &settings) {
    settings.validate();
    _audio.setEffectGain(settings.muted || !_optionsPreferences.soundEnabled ? 0.f :
                         settings.effectsVolume / float(maxAudioVolume));
    _audio.setMusicGain(settings.muted || !settings.musicEnabled ? 0.f : settings.musicVolume / float(maxAudioVolume));
    if (settings.musicEnabled != _audioPreferences.musicEnabled)
        _music.setEnabled(settings.musicEnabled);
    _audioPreferences = settings;
    _audioPreferencesReady = true;
}
PreferenceWrite Frontend::setAudioPreferences(const AudioPreferences &settings) {
    if (!_shared->preferences)
        throw std::logic_error("Audio settings require an application preferences directory");
    if (_close)
        throw std::logic_error("Audio settings cannot change after close");
    const auto result = _shared->preferences->setAudio(settings);
    applyAudioPreferences(settings);
    serviceMusic();
    return result;
}
void Frontend::enterOptions(std::uint32_t now) {
    try {
        _options = std::make_unique<OptionsScreen>(*_renderer, *_shared,
            PreferenceValues{{}, _audioPreferences, _optionsPreferences});
    } catch (const std::exception &error) {
        HE_DEBUG(1, Debug::Component::Ui, "Options could not open: %s", error.what());
        _login->controls.messages.showError(
            _shared->content->catalogs().lookup(_shared->locale, "org.hackerelite.base:ui.action.failed.title"),
            _shared->content->catalogs().lookup(_shared->locale, "org.hackerelite.base:options.open-failed"), now);
    }
}
Frontend::LoginFontChange Frontend::prepareLoginFonts(unsigned preset, std::uint32_t now) {
    const int adjustment = fontPointAdjustments[preset];
    if (adjustment == _shared->assets->fonts.pointAdjustment())
        return {};
    auto assets = std::make_unique<LoginAssets>(*_shared->assets, adjustment);
    auto login = std::make_unique<LoginScreen>(*_window, *_renderer, *_shared, *assets, now);
    const std::array fields{
        InputFieldReplacement{"userid_name", _login->controls.buttons.get("userid_name")->caption},
        InputFieldReplacement{"userid_code", _login->controls.buttons.get("userid_code")->caption}};
    login->input.prepareReplacements(fields)->publish();
    return {std::move(assets), std::move(login)};
}
void Frontend::publishLoginFonts(LoginFontChange change) {
    if (change.login) {
        _login = std::move(change.login);
        _shared->assets = std::move(change.assets);
    }
}
void Frontend::consumeOptions(std::uint32_t now) {
    const auto request = _options->takeRequest();
    if (!request) return;
    if (*request == OptionsScreen::Request::Cancel) {
        _options.reset();
        return;
    }
    const auto settings = _options->values();
    int previousWidth = 0, previousHeight = 0;
    bool resized = false, saved = false;
    try {
        if (!_shared->preferences)
            throw std::runtime_error("Application preferences directory is unavailable");
        auto fonts = prepareLoginFonts(settings.options.fontSize, now);
        if (!SDL_GetWindowSize(_window, &previousWidth, &previousHeight))
            throw std::runtime_error(SDL_GetError());
        const auto [width, height] = windowResolutions[settings.options.resolution];
        if (width != previousWidth || height != previousHeight) {
            if (!SDL_SetWindowSize(_window, width, height))
                throw std::runtime_error(SDL_GetError());
            resized = true;
        }
        const auto result = _shared->preferences->setOptions(settings.options, settings.audio);
        saved = true;
        if (result.cleanup)
            std::fputs("Hacker Elite: Options saved; staging cleanup needs attention\n", stderr);
        _optionsPreferences = settings.options;
        _options.reset();
        publishLoginFonts(std::move(fonts));
        applyAudioPreferences(settings.audio);
        serviceMusic();
    } catch (const std::exception &error) {
        if (resized && !saved && !SDL_SetWindowSize(_window, previousWidth, previousHeight))
            HE_DEBUG(1, Debug::Component::Graphics, "Could not restore the previous window size: %s", SDL_GetError());
        HE_DEBUG(1, Debug::Component::Ui, "Options could not apply: %s", error.what());
        auto &messages = saved ? _login->controls.messages : _options->messages;
        messages.showError(
            _shared->content->catalogs().lookup(_shared->locale, "org.hackerelite.base:ui.action.failed.title"),
            _shared->content->catalogs().lookup(_shared->locale, saved ? "org.hackerelite.base:options.audio-failed" :
                "org.hackerelite.base:options.apply-failed"), now);
    }
}
void Frontend::persistPreference(StartupTransition transition) {
    if (!_shared->preferences)
        return;
    _startupNotice = false;
    _retryStartup = false;
    _pendingPreferenceValue = firstTimeAfter(transition);
    _retryPreference = false;
    retryPreference();
}
void Frontend::retryPreference() {
    try {
        if (_pendingPreferenceValue.has_value()) {
            const auto result = _shared->preferences->setFirstTime(*_pendingPreferenceValue);
            if (result.cleanup)
                std::fputs("Hacker Elite: Preferences saved; staging cleanup needs attention\n", stderr);
            _pendingPreferenceValue.reset();
        }
        _preferenceNotice = false;
    } catch (const std::exception &) {
        _failed = true;
        _preferenceNotice = true;
        std::fputs("Hacker Elite: First-time settings update failed; current destination retained\n", stderr);
    }
}
void Frontend::servicePreferences(std::uint32_t now) {
    try {
        if (_close)
            return;
        if (std::exchange(_retryPreference, false))
            retryPreference();
        if (activeMessages().visible())
            return;
        if (_startupNotice) {
            activeMessages().showYesNo(
                _shared->content->catalogs().lookup(_shared->locale, "org.hackerelite.base:ui.action.failed.title"),
                _shared->content->catalogs().lookup(_shared->locale, "org.hackerelite.base:preferences.startup.failed"),
                now,
                [this] {
                    activeMessages().close();
                    _retryStartup = true;
                },
                [this] { activeMessages().close(); });
            _startupNotice = false;
            return;
        }
        if (!_preferenceNotice)
            return;
        activeMessages().showYesNo(
            _shared->content->catalogs().lookup(_shared->locale, "org.hackerelite.base:ui.action.failed.title"),
            _shared->content->catalogs().lookup(_shared->locale, "org.hackerelite.base:preferences.update.failed"), now,
            [this] {
                activeMessages().close();
                _retryPreference = true;
            },
            [this] { activeMessages().close(); });
        _preferenceNotice = false;
    } catch (const std::exception &) {
        _failed = true;
        _preferenceNotice = false;
        _startupNotice = false;
        std::fputs("Hacker Elite: Preference feedback could not be prepared; current destination retained\n", stderr);
    }
}

void Frontend::enterLoading(std::uint32_t now) {
    _musicRequest = true;
    try {
        auto next = std::make_unique<LoadingSequence>(
            _shared->data, *_shared->content, _shared->locale, _shared->assets->fonts, _shared->localized, now,
            ScriptCancellation{}, _shared->resources.get(), _shared->resourceVariant);
        if (next->takeError())
            throw std::runtime_error("Initial loading start failed");
        auto view = std::make_unique<LoadingSequenceView>(*_renderer, _shared->assets->fonts, _shared->assets->theme,
                                                          next.get());
        finishAutosave();
        _opening.reset();
        _restoreProfile.reset();
        _session.reset();
        _autosaveNotice.reset();
        _exitSaveFailed.reset();
        _onboardingProfile.reset();
        _registrationDraft.reset();
        _login.reset();
        _loading = std::move(next);
        _loadingView = std::move(view);
        HE_DEBUG(1, Debug::Component::Ui, "Frontend entered view=loading");
        persistPreference(StartupTransition::NewUser);
        servicePreferences(now);
    } catch (const std::exception &) {
        _failed = true;
        std::fprintf(stderr, "Hacker Elite: Initial loading could not initialize\n");
        _login->controls.messages.showError(_shared->content->catalogs().lookup(_shared->locale, "org.hackerelite.base:ui.action.failed.title"),
            _shared->content->catalogs().lookup(_shared->locale, "org.hackerelite.base:ui.action.failed.body"), now);
    }
}
void Frontend::enterLogin(std::uint32_t now) {
    _musicRequest = true;
    try {
        finishAutosave();
        auto next = std::make_unique<LoginScreen>(*_window, *_renderer, *_shared, now);
        _makers.reset();
        _obituary.reset();
        _disavowed.reset();
        _terminalRecovery.reset();
        _pendingDisavowed.reset();
        _pendingDesktop.reset();
        _completion.reset();
        _retryDesktop = false;
        _bootView.reset(); _boot.reset(); _opening.reset(); _restoreProfile.reset(); _session.reset(); _autosaveNotice.reset(); _exitSaveFailed.reset();
        _connectionView.reset(); _connection.reset();
        _explanationView.reset(); _explanation.reset();
        _gatewayView.reset(); _gateway.reset(); _gatewayPending=false;
        _registration.reset(); _registrationDraft.reset(); _onboardingProfile.reset();
        _loadingView.reset();
        _loading.reset();
        _publicScreen.emplace<std::monostate>();
        _menuImages.reset();
        _login = std::move(next);
        HE_DEBUG(1, Debug::Component::Ui, "Frontend entered view=login");
        persistPreference(StartupTransition::ReturnToLogin);
        servicePreferences(now);
    } catch (const std::exception &) {
        _failed = true;
        std::fputs("Hacker Elite: Return to login could not initialize its selected providers\n", stderr);
        activeMessages().showError(_shared->content->catalogs().lookup(_shared->locale, "org.hackerelite.base:ui.action.failed.title"),
            _shared->content->catalogs().lookup(_shared->locale, "org.hackerelite.base:ui.action.failed.body"), now);
    }
}
void Frontend::prepareOpeningMenus(std::uint32_t now) {
    if (_opening || !_shared->sessions || !_shared->onboarding || !_shared->resources ||
        !supportsOpeningBeforeGatewaySelection(*_shared->content)) return;
    try {
        _opening.emplace(prepareUnregisteredOpening(*_shared->sessions, *_shared->content,
            _shared->defconMap, _openingRandom(), frontendResources(*_shared).reader(), now));
    } catch (...) {
        // The connected checkpoint owns startup error reporting and retry.
        HE_DEBUG(2, Debug::Component::World, "Opening world preparation deferred to connection");
    }
}
PublicServerAbout *Frontend::about() const {
    const auto *screen = std::get_if<AboutScreen>(&_publicScreen);
    return screen ? screen->controller.get() : nullptr;
}

PublicServerMenu *Frontend::publicMenu() const {
    const auto *screen = std::get_if<MenuScreen>(&_publicScreen);
    return screen ? screen->controller.get() : nullptr;
}

PublicServerMembership *Frontend::membership() const {
    const auto *screen = std::get_if<MembershipScreen>(&_publicScreen);
    return screen ? screen->controller.get() : nullptr;
}

void Frontend::enterAbout(std::uint32_t now) {
    try {
        auto next=std::make_unique<PublicServerAbout>(_shared->data,_shared->content->catalogs(),_shared->locale,_shared->assets->fonts,_shared->localized,now);
        if(next->takeError())throw std::runtime_error("About preparation failed");
        auto view=std::make_unique<PublicServerAboutView>(*_renderer,_shared->assets->fonts,_shared->assets->theme);
        if (_loading) prepareOpeningMenus(now);
        _loadingView.reset();
        _loading.reset();
        _publicScreen.emplace<AboutScreen>(AboutScreen{std::move(next), std::move(view)});
        HE_DEBUG(1, Debug::Component::Ui, "Frontend entered view=about");
    }catch(const std::exception &){
        _failed=true;std::fputs("Hacker Elite: About page could not initialize\n",stderr);
        activeMessages().showError(_shared->content->catalogs().lookup(_shared->locale,"org.hackerelite.base:ui.action.failed.title"),
            _shared->content->catalogs().lookup(_shared->locale,"org.hackerelite.base:ui.action.failed.body"),now);
    }
}
void Frontend::consumeAbout(std::uint32_t now){
    auto *page = about();
    if(page->takeError()){_failed=true;std::fputs("Hacker Elite: About page failed\n",stderr);}
    if(page->takeReturnRequest()){enterLogin(now);return;}
    if(page->takeMenuRequest())enterMenu(now);
}
void Frontend::enterMenu(std::uint32_t now) {
    try {
        auto next=std::make_unique<PublicServerMenu>(_shared->data,_shared->content->catalogs(),_shared->locale,_shared->assets->fonts,
            _shared->localized,now,_shared->resources.get(),_menuImages);
        if(next->takeError())throw std::runtime_error("Menu preparation failed");
        auto view=std::make_unique<PublicServerMenuView>(*_renderer,_shared->assets->fonts,_shared->assets->theme,*next);
        _menuImages=next->images();
        _publicScreen.emplace<MenuScreen>(MenuScreen{std::move(next), std::move(view)});
        HE_DEBUG(1, Debug::Component::Ui, "Frontend entered view=menu");
    } catch(const std::exception &) {
        _failed=true;std::fputs("Hacker Elite: Menu page could not initialize\n",stderr);
        activeMessages().showError(_shared->content->catalogs().lookup(_shared->locale,"org.hackerelite.base:ui.action.failed.title"),
            _shared->content->catalogs().lookup(_shared->locale,"org.hackerelite.base:ui.action.failed.body"),now);
    }
}
void Frontend::consumeMenu(std::uint32_t now) {
    auto *page = publicMenu();
    if(page->takeError()){_failed=true;std::fputs("Hacker Elite: Menu page failed\n",stderr);}
    if(page->takeReturnRequest()){enterLogin(now);return;}
    if(const auto request=page->takeRequest()) {
        if(*request==PublicServerDestination::About)enterAbout(now);
        else enterMembership(now);
    }
}
ButtonManager &Frontend::activeButtons() {
    if (_options) return _options->buttons;
    if (_disavowed) return _disavowed->buttons;
    if (_makers) return _makers->buttons;
    if (_obituary) return _obituary->buttons;
    if (_desktop) return _desktop->buttons();
    if (_boot) return _boot->buttons;
    if (_login) return _login->controls.buttons;
    if (_loading) return _loading->buttons;
    if (hasPublicScreen())
        return visitPublicScreen<ButtonManager &>([](const auto &screen) -> ButtonManager & { return screen.controller->buttons; });
    if (_registration) return _registration->buttons;
    if (_gateway) return _gateway->buttons;
    if (_explanation) return _explanation->buttons;
    if (_connection) return _connection->buttons;
    throw std::logic_error("Frontend has no active screen");
}
MessageBox &Frontend::activeMessages() {
    if (_options) return _options->messages;
    if (_disavowed) return _disavowed->messages;
    if (_makers) return _makers->messages;
    if (_obituary) return _obituary->messages;
    if (_desktop) return _desktop->messages();
    if(_boot)return _boot->messages;
    if(_login)return _login->controls.messages;
    if(_loading)return _loading->messages;
    if (hasPublicScreen())
        return visitPublicScreen<MessageBox &>([](const auto &screen) -> MessageBox & { return screen.controller->messages; });
    if(_registration)return _registration->messages;
    if(_gateway)return _gateway->messages;
    if(_explanation)return _explanation->messages;
    if(_connection)return _connection->messages;
    throw std::logic_error("Frontend has no active screen");
}
void Frontend::enterMembership(std::uint32_t now) {
    try {
        auto next=std::make_unique<PublicServerMembership>(_shared->data,_shared->content->catalogs(),_shared->locale,
            _shared->assets->fonts,_shared->localized,now);
        if(next->takeError())throw std::runtime_error("Membership preparation failed");
        auto view=std::make_unique<PublicServerMembershipView>(*_renderer,_shared->assets->fonts,_shared->assets->theme);
        _publicScreen.emplace<MembershipScreen>(MembershipScreen{std::move(next), std::move(view)});
        HE_DEBUG(1, Debug::Component::Ui, "Frontend entered view=membership");
    }catch(const std::exception &){
        _failed=true;std::fputs("Hacker Elite: Membership page could not initialize\n",stderr);
        activeMessages().showError(_shared->content->catalogs().lookup(_shared->locale,"org.hackerelite.base:ui.action.failed.title"),
            _shared->content->catalogs().lookup(_shared->locale,"org.hackerelite.base:ui.action.failed.body"),now);
    }
}
void Frontend::consumeMembership(std::uint32_t now) {
    auto *page = membership();
    if(page->takeError()){_failed=true;std::fputs("Hacker Elite: Membership page failed\n",stderr);}
    if(page->takeReturnRequest()){enterLogin(now);return;}
    if(const auto request=page->takeRequest()) {
        if(*request==MembershipDestination::Menu)enterMenu(now);
        else enterRegistration(now);
    }
}
void Frontend::consumePublicScreen(std::uint32_t now) {
    if (membership())
        consumeMembership(now);
    else if (publicMenu())
        consumeMenu(now);
    else
        consumeAbout(now);
}

void Frontend::enterRegistration(std::uint32_t now) {
    try {
        auto next=std::make_unique<RegistrationScreen>(*_window,*_renderer,*_shared,bool(_registrationDraft),now);
        if(next->takeError())throw std::runtime_error("Registration preparation failed");
        _publicScreen.emplace<std::monostate>();
        _registration = std::move(next);
        HE_DEBUG(1, Debug::Component::Ui, "Frontend entered view=registration");
    } catch(const std::exception &) {
        _failed=true;std::fputs("Hacker Elite: Registration form could not initialize\n",stderr);
        activeMessages().showError(_shared->content->catalogs().lookup(_shared->locale,"org.hackerelite.base:ui.action.failed.title"),
            _shared->content->catalogs().lookup(_shared->locale,"org.hackerelite.base:ui.action.failed.body"),now);
    }
}
void Frontend::consumeRegistration(std::uint32_t now) {
    if(_registration->takeError()){_failed=true;std::fputs("Hacker Elite: Registration form failed\n",stderr);}
    if(_registration->takeReturnRequest()){enterLogin(now);return;}
    if(auto draft=_registration->takeRegistration()) {
        _registrationDraft=std::move(draft); _gatewayPending=true; enterGateway(now); return;
    }
    if (_gatewayPending && !_registration->messages.visible()) enterGateway(now);
}
void Frontend::enterGateway(std::uint32_t now) {
    try {
        if (!_registrationDraft) throw std::logic_error("Gateway selection requires an owned registration");
        auto next=std::make_unique<NearestGateway>(_shared->data,*_shared->content,_shared->locale,_shared->assets->fonts,
            _shared->localized,_shared->defconMap?GatewayMapVariant::Defcon:GatewayMapVariant::Original,_shared->resources.get(),now);
        if(next->takeError())throw std::runtime_error("Gateway preparation failed");
        auto view=std::make_unique<NearestGatewayView>(*_renderer,_shared->assets->fonts,_shared->assets->theme,*next);
        prepareOpeningMenus(now);
        if (_opening)
            _opening->registerOpeningPlayer(*_registrationDraft, *_shared->content);
        _registration.reset(); _gateway=std::move(next); _gatewayView=std::move(view); _gatewayPending=false;
        HE_DEBUG(1, Debug::Component::Ui, "Frontend entered view=gateway");
    } catch(const std::exception &) {
        _failed=true;std::fputs("Hacker Elite: Gateway map could not initialize\n",stderr);
        activeMessages().showError(_shared->content->catalogs().lookup(_shared->locale,"org.hackerelite.base:ui.action.failed.title"),
            _shared->content->catalogs().lookup(_shared->locale,"org.hackerelite.base:gateway.map.failed"),now);
    }
}
void Frontend::consumeGateway(std::uint32_t now) {
    if(_gateway->takeError()){_failed=true;std::fputs("Hacker Elite: Gateway map failed\n",stderr);}
    if(_gateway->takeReturnRequest()){enterLogin(now);return;}
    if(_gateway->takeExplanationRetry()){enterExplanation(now);return;}
    const auto choice = _gateway->takeRequest();
    if (!choice || _onboardingProfile) return;
    OnboardingWriteResult result{OnboardingWriteError::Io, {}, {}};
    if (_shared->onboarding && _registrationDraft) {
        try {
            auto identity = captureOnboardingIdentity(*_shared->content);
            std::optional<OnboardingProfile> prepared{OnboardingProfile{*_registrationDraft, *choice,
                OnboardingProfile::Stage::GatewaySelected, std::move(identity)}};
            std::optional<WorldPoint> location;
            if (_opening && _opening->runningInMenus())
                location = resolveGatewayLocations(*_shared->content, choice->defcon).at(choice->index);
            result = _shared->onboarding->create(*prepared);
            if (result.succeeded()) {
                _onboardingProfile.swap(prepared);
                if (location) _opening->selectOpeningGateway(*choice, *location);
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
        _gateway->messages.showError(_shared->content->catalogs().lookup(_shared->locale,
            "org.hackerelite.base:ui.action.failed.title"),
            _shared->content->catalogs().lookup(_shared->locale, std::string("org.hackerelite.base:") + id), now);
    } catch (const std::exception &) {
        _failed=true;
        std::fputs("Hacker Elite: Could not display gateway storage feedback\n", stderr);
    }
}
void Frontend::enterExplanation(std::uint32_t now) {
    try {
        if (!_onboardingProfile || _onboardingProfile->stage!=OnboardingProfile::Stage::GatewaySelected || !_onboardingProfile->identity)
            throw std::logic_error("Gateway explanation requires a published checkpoint");
        auto next=std::make_unique<GatewayExplanation>(_shared->data,*_shared->content,_shared->locale,_shared->assets->fonts,
            _shared->localized,_shared->resources.get(),now);
        if(next->takeError())throw std::runtime_error("Gateway explanation preparation failed");
        auto view=std::make_unique<GatewayExplanationView>(*_renderer,_shared->assets->fonts,_shared->assets->theme,*next);
        _gatewayView.reset(); _gateway.reset(); _explanation=std::move(next); _explanationView=std::move(view);
        HE_DEBUG(1, Debug::Component::Ui, "Frontend entered view=explanation");
    } catch(const std::exception &) {
        _failed=true;std::fputs("Hacker Elite: Gateway explanation could not initialize\n",stderr);
        _gateway->reportExplanationFailure(now);
    }
}
void Frontend::consumeExplanation(std::uint32_t now) {
    if(_explanation->takeError()){_failed=true;std::fputs("Hacker Elite: Gateway explanation failed\n",stderr);}
    if(_explanation->takeReturnRequest()){enterLogin(now);return;}
    if(_explanation->takeConnectionRequest())enterConnection(now);
}
void Frontend::enterConnection(std::uint32_t now) {
    const auto started=static_cast<std::uint32_t>(SDL_GetTicks());
    try {
        if (!_onboardingProfile || _onboardingProfile->stage!=OnboardingProfile::Stage::GatewaySelected)
            throw std::logic_error("Gateway connection requires a selected checkpoint");
        auto next=std::make_unique<LoadingSequence>(_shared->data,*_shared->content,_shared->locale,_shared->assets->fonts,
            _shared->localized,now,ScriptCancellation{},_shared->resources.get(),_shared->resourceVariant,LoadingSequenceKind::Gateway);
        if(next->takeError())throw std::runtime_error("Gateway connection preparation failed");
        auto view=std::make_unique<LoadingSequenceView>(*_renderer,_shared->assets->fonts,_shared->assets->theme,next.get());
        _explanationView.reset();_explanation.reset();_connection=std::move(next);_connectionView=std::move(view);
        HE_DEBUG(1, Debug::Component::Ui, "Frontend entered view=connection");
    }catch(const std::exception &){
        _failed=true;std::fputs("Hacker Elite: Gateway connection could not initialize\n",stderr);
        _explanation->messages.showError(_shared->content->catalogs().lookup(_shared->locale,"org.hackerelite.base:ui.action.failed.title"),
            _shared->content->catalogs().lookup(_shared->locale,"org.hackerelite.base:gateway.connection.failed"),now);
        return;
    }
    consumeConnection(now+static_cast<std::uint32_t>(SDL_GetTicks()-started));
}
void Frontend::consumeConnection(std::uint32_t now) {
    if(_connection->takeError()){_failed=true;std::fputs("Hacker Elite: Gateway connection failed\n",stderr);}
    if(_connection->takeReturnRequest()){enterLogin(now);return;}
    serviceSounds(_connection->takeSoundCommands());
    if(_connection->takeGatewayCompletionRequest() || _connection->takeCompletionRetry()) completeConnection(now);
}
void Frontend::completeConnection(std::uint32_t now) {
    const auto started=static_cast<std::uint32_t>(SDL_GetTicks());
    if (!_onboardingProfile) return;
    if (_onboardingProfile->stage==OnboardingProfile::Stage::GatewayConnected) { enterSession(*_onboardingProfile,now); return; }
    OnboardingWriteResult result{OnboardingWriteError::Io,{},{}};
    try {
        auto prepared=_onboardingProfile; prepared->stage=OnboardingProfile::Stage::GatewayConnected;
        if (_shared->onboarding) result=_shared->onboarding->complete(*_onboardingProfile);
        if (result.succeeded()) _onboardingProfile.swap(prepared);
    } catch (const std::exception &) { std::fputs("Hacker Elite: Could not prepare onboarding completion\n",stderr); }
    if (result.cleanup) std::fputs("Hacker Elite: Onboarding completion staging cleanup failed\n",stderr);
    if (result.succeeded()) { _connection->commitCompletion(); enterSession(*_onboardingProfile,now+static_cast<std::uint32_t>(SDL_GetTicks()-started)); return; }
    const auto id=result.error==OnboardingWriteError::Mismatch || result.error==OnboardingWriteError::InvalidIdentity
        ? "org.hackerelite.base:gateway.completion.mismatch" : result.cleanup
        ? "org.hackerelite.base:gateway.save.cleanup" : "org.hackerelite.base:gateway.completion.failed";
    _connection->reportCompletionFailure(id,now);
}

void Frontend::enterSession(const OnboardingProfile &profile, std::uint32_t now) {
    const auto started = static_cast<std::uint32_t>(SDL_GetTicks());
    const char *failure = "org.hackerelite.base:session.open.failed";
    const char *stage = "collect pending save";
    std::exception_ptr cause;
    try {
        finishAutosave();
        stage = "select session storage";
        if (!_shared->sessions) {
            failure = "org.hackerelite.base:session.open.unavailable";
            throw std::runtime_error("Session storage is not selected");
        }
        std::optional<StoredSession> stored;
        if (!_opening || _opening->runningInMenus()) {
            stage = "read saved session";
            const auto storageStarted = SDL_GetTicks();
            stored = _shared->sessions->load(profile, *_shared->content);
            HE_DEBUG(2, Debug::Component::SaveLoad, "Login storage prepared elapsed-ms=%llu",
                     static_cast<unsigned long long>(SDL_GetTicks() - storageStarted));
            if (stored) _opening.reset();
            if (stored && stored->state.obituary) {
                stage = "prepare saved obituary";
                auto terminal = prepareTerminalSession(*_shared->sessions, *_shared->content, profile, std::move(*stored));
                std::optional<OnboardingProfile> preparedProfile{profile};
                auto report = std::make_unique<ObituaryScreen>(*_renderer, *_shared, terminal->obituary(), now);
                std::optional<TerminalRecovery> recovery;
                if (!terminal->obituary().demo && !terminal->obituary().warez) {
                    recovery.emplace(TerminalRecovery{profile, terminal->generation()});
                    try {
                        report->setQuicksaves(readQuicksaves(profile));
                    } catch (...) {
                        reportSessionFailure("Quicksaves", "prepare obituary controls", std::current_exception());
                    }
                }
                report->draw();
                terminal->verifyCurrent(*_shared->content);
                _session.reset();
                _desktop.reset(); _pendingDesktop.reset(); _completion.reset();
                _bootView.reset(); _boot.reset(); _opening.reset();
                _autosaveNotice.reset(); _exitSaveFailed.reset();
                _onboardingProfile.swap(preparedProfile); _restoreProfile.reset();
                _obituary = std::move(report);
                _terminalRecovery.swap(recovery);
                _login.reset(); _connectionView.reset(); _connection.reset();
                _musicRequest = true;
                persistPreference(StartupTransition::Resume);
                servicePreferences(now);
                HE_DEBUG(1, Debug::Component::Ui, "Frontend entered view=obituary");
                if (terminal->recovered()) std::fputs("Hacker Elite: Recovered terminal session record\n", stderr);
                return;
            }
        }
        if (!_opening) {
            std::optional<Image> mask;
            stage = "prepare session state";
            const CompanyWorldSource worldSource{
                [&] {
                    failure = "org.hackerelite.base:session.open.resources";
                    if (!mask) mask = loadSessionMask(frontendResources(*_shared), profile.gateway.defcon);
                    failure = "org.hackerelite.base:session.open.content";
                    return *mask;
                },
                [&](std::string_view key) {
                    failure = "org.hackerelite.base:session.open.resources";
                    auto bytes = frontendResources(*_shared).read(key);
                    failure = "org.hackerelite.base:session.open.content";
                    return bytes;
                }};
            const auto makeNew = [&](ScriptCancellation cancellation) {
                failure = "org.hackerelite.base:session.open.resources";
                const auto map = worldSource.mask();
                failure = "org.hackerelite.base:session.open.content";
                return createOpeningSession(*_shared->content, profile, map, _openingRandom(),
                                            std::move(cancellation));
            };
            _opening.emplace(prepareLoadedSession(*_shared->sessions, *_shared->content, profile, std::move(stored), makeNew, {}, &worldSource,
                                            frontendResources(*_shared).reader()));
        }
        stage = "finish the opening menus";
        _opening->finishOpeningMenus(profile, *_shared->content);
        std::unique_ptr<Desktop> desktop;
        std::unique_ptr<GatewayBoot> boot;
        std::unique_ptr<GatewayBootView> view;
        const auto destinationStarted = SDL_GetTicks();
        stage = "prepare restored view";
        if (_opening->state()->bootComplete) {
            failure = "org.hackerelite.base:session.open.desktop-failed";
            desktop = prepareRestoredDesktop(*_opening, now);
        } else {
            failure = "org.hackerelite.base:session.open.boot-failed";
            boot = std::make_unique<GatewayBoot>(_shared->data, *_shared->content, _shared->locale,
                                                _shared->assets->fonts, _shared->localized, now);
            if (boot->takeError())
                throw std::runtime_error("Boot could not initialize");
            view = std::make_unique<GatewayBootView>(*_renderer, _shared->assets->fonts, _shared->assets->theme);
            view->draw(*boot);
        }
        HE_DEBUG(2, Debug::Component::Ui, "Login destination prepared elapsed-ms=%llu",
                 static_cast<unsigned long long>(SDL_GetTicks() - destinationStarted));
        // Preflight the destination before publication; the active screen still
        // owns presentation if preparation or the freshness recheck fails.
        failure = "org.hackerelite.base:session.open.failed";
        stage = "publish session";
        const auto publicationStarted = SDL_GetTicks();
        const auto result = _session.publishLogin(*_opening, *_shared->content);
        HE_DEBUG(2, Debug::Component::SaveLoad, "Login session published elapsed-ms=%llu",
                 static_cast<unsigned long long>(SDL_GetTicks() - publicationStarted));
        const auto entered = now + static_cast<std::uint32_t>(SDL_GetTicks() - started);
        _session.startAutosave(entered);
        _autosaveNotice.reset();
        _exitSaveFailed.reset();
        if (desktop) {
            desktop->start(entered);
            _desktop = std::move(desktop);
            HE_DEBUG(1, Debug::Component::Ui, "Frontend entered view=desktop-restored elapsed-ms=%u", entered - now);
        } else {
            boot->rebaseClock(entered);
            _boot = std::move(boot);
            HE_DEBUG(1, Debug::Component::Ui, "Frontend entered view=gateway-boot");
            _bootView = std::move(view);
        }
        const bool restored = _restoreProfile.has_value();
        _opening.reset();
        if (_restoreProfile) { _onboardingProfile.swap(_restoreProfile); _restoreProfile.reset(); }
        _login.reset();
        _connectionView.reset();
        _connection.reset();
        persistPreference(restored ? StartupTransition::Resume : StartupTransition::GatewayConnected);
        servicePreferences(entered);
        if (result.cleanup)
            std::fputs("Hacker Elite: Session published; staging cleanup needs attention\n", stderr);
        if (result.recovered)
            std::fputs("Hacker Elite: Recovered the valid session record\n", stderr);
        return;
    } catch (const SessionStorageError &error) {
        cause = std::current_exception();
        if (error.cleanup) {
            failure = "org.hackerelite.base:gateway.save.cleanup";
        } else if (error.record == SessionRecordCode::UnsupportedState)
            failure = "org.hackerelite.base:session.open.state-unavailable";
        else if (error.code() == SessionStorageCode::Record || error.code() == SessionStorageCode::Checkpoint ||
                 error.code() == SessionStorageCode::Conflict || error.code() == SessionStorageCode::Stale ||
                 error.code() == SessionStorageCode::Aliased || error.code() == SessionStorageCode::NotRegular)
            failure = "org.hackerelite.base:session.open.changed";
    } catch (const ScriptError &error) {
        cause = std::current_exception();
        if (error.reason == ScriptFailure::Instructions || error.reason == ScriptFailure::Heap || error.reason == ScriptFailure::HostCalls)
            failure = "org.hackerelite.base:session.open.content-limit";
    } catch (...) {
        cause = std::current_exception();
    }
    _failed = true;
    const auto reference = Debug::errorReferenceText(reportSessionFailure("Open session", stage, cause));
    const auto failedAt=now+static_cast<std::uint32_t>(SDL_GetTicks()-started);
    if (_login) _login->loading.reportRestoreFailure(failure, failedAt, reference);
    else _connection->reportStartupFailure(failure, failedAt, reference);
}
void Frontend::restoreProfile(OnboardingProfile profile, std::uint32_t now) {
    const auto started=static_cast<std::uint32_t>(SDL_GetTicks());
    try {
        if (!_restoreProfile || !sameCheckpoint(*_restoreProfile, profile)) _opening.reset();
        _restoreProfile=std::move(profile);
        if (_restoreProfile->stage==OnboardingProfile::Stage::GatewayConnected) {
            enterSession(*_restoreProfile,now); return;
        }
        auto next=std::make_unique<GatewayExplanation>(_shared->data,*_shared->content,_shared->locale,
            _shared->assets->fonts,_shared->localized,_shared->resources.get(),now);
        if (next->takeError()) throw std::runtime_error("Restored explanation could not initialize");
        auto view=std::make_unique<GatewayExplanationView>(*_renderer,_shared->assets->fonts,_shared->assets->theme,*next);
        view->draw(*next);
        OnboardingProfile current;
        if (!_shared->onboarding || !_shared->onboarding->load(_restoreProfile->registration.name,current).succeeded()
            || !sameCheckpoint(*_restoreProfile, current)) throw std::runtime_error("Restored checkpoint changed during preparation");
        _onboardingProfile.swap(_restoreProfile); _restoreProfile.reset();
        _login.reset(); _explanation=std::move(next); _explanationView=std::move(view);
        HE_DEBUG(1, Debug::Component::Ui, "Frontend entered view=explanation");
        persistPreference(StartupTransition::Resume);
        servicePreferences(now);
        return;
    } catch (const std::exception &) {
        _failed = true;
        const auto reference = reportSessionFailure("Restore profile", "prepare restored view", std::current_exception());
        _login->loading.reportRestoreFailure("org.hackerelite.base:ui.load.destination-failed.body",
            now + static_cast<std::uint32_t>(SDL_GetTicks() - started), Debug::errorReferenceText(reference));
    }
}

void Frontend::consumeBoot(std::uint32_t now) {
    if (_boot->takeError()) {
        _failed = true;
        std::fprintf(stderr, "Hacker Elite: Boot failed\n");
    }
    if (_boot->takeReturnRequest()) {
        enterLogin(now);
        return;
    }
    serviceSounds(_boot->takeSoundCommands());
    const bool retry = std::exchange(_retryDesktop, false);
    if (_boot->takeCompletionRequest() || retry)
        enterDesktop(now);
    if (_desktop)
        serviceSounds(_desktop->takeSoundCommands());
}

void Frontend::enterDesktop(std::uint32_t now) {
    const auto started = static_cast<std::uint32_t>(SDL_GetTicks());
    try {
        if (!_shared->sessions)
            throw std::runtime_error("Desktop completion requires session storage");
        if (!_completion)
            _completion.emplace(_session.prepareCompletion(*_shared->content));
        if (!_pendingDesktop) {
            _pendingDesktop = std::make_unique<Desktop>(*_renderer, *_shared, _session, *_completion->state(), now,
                Desktop::Entry::Booted, [] { return static_cast<std::uint32_t>(SDL_GetTicks()); },
                WorldUpdateExecution::Background);
            refreshQuicksaves(*_pendingDesktop, _completion->state()->profile);
        }
        _pendingDesktop->setButtonAnimations(_optionsPreferences.buttonAnimation);
        bindTerminalPublication(*_pendingDesktop);
        _pendingDesktop->draw();
        finishAutosave();
        const auto result = _session.complete(*_completion, *_shared->sessions, *_shared->content);
        if (_autosaveNotice && _autosaveNotice->key == "org.hackerelite.base:session.autosave.failed")
            _autosaveNotice.reset();
        const auto entered = now + static_cast<std::uint32_t>(SDL_GetTicks() - started);
        _pendingDesktop->start(entered);
        _desktop = std::move(_pendingDesktop);
        HE_DEBUG(1, Debug::Component::Ui, "Frontend entered view=desktop");
        _completion.reset();
        _retryDesktop = false;
        _bootView.reset();
        _boot.reset();
        persistPreference(StartupTransition::GatewayBooted);
        servicePreferences(now);
        if (result.cleanup)
            std::fputs("Hacker Elite: Boot completed; staging cleanup needs attention\n", stderr);
    } catch (const std::exception &why) {
        _failed = true;
        std::fprintf(stderr, "Hacker Elite: Desktop preparation/publication failed: %s\n", why.what());
        const auto failedAt = now + static_cast<std::uint32_t>(SDL_GetTicks() - started);
        _boot->messages.showYesNo(
            _shared->content->catalogs().lookup(_shared->locale, "org.hackerelite.base:ui.action.failed.title"),
            _shared->content->catalogs().lookup(_shared->locale, "org.hackerelite.base:session.boot.desktop-failed"),
            failedAt,
            [this] {
                _boot->messages.close();
                _retryDesktop = true;
            },
            [this] { _boot->messages.close(); });
    }
}
void Frontend::bindTerminalPublication(Desktop &desktop) {
    desktop.setGatewayLossPublication([this](const SessionState &, std::uint32_t now,
                                             const Desktop::TerminalAcceptance &accept) {
        const auto started = static_cast<std::uint32_t>(SDL_GetTicks());
        auto next = std::make_unique<DisavowedScreen>(*_renderer, *_shared, now, std::nullopt,
                                                      DisavowedScreen::Kind::ConnectionLost);
        next->draw();
        finishAutosave();
        const auto result = accept();
        next->start(now + static_cast<std::uint32_t>(SDL_GetTicks() - started));
        _pendingDisavowed = std::move(next);
        if (result.cleanup) std::fputs("Hacker Elite: Gateway loss saved; staging cleanup needs attention\n", stderr);
    });
    desktop.setTerminalPublication([this](const SessionState &after, std::uint32_t now,
                                          const Desktop::TerminalAcceptance &accept) {
        if (!after.obituary || after.obituary->demo || after.obituary->warez)
            throw std::runtime_error("Ordinary terminal publication is unavailable");
        const auto started=static_cast<std::uint32_t>(SDL_GetTicks());
        using Kind = DisavowedScreen::Kind;
        auto kind = Kind::Disavowed;
        std::optional<CatalogSelection> campaignNarrative;
        const auto &reason = after.obituary->reason;
        if (reason.behavior == plotSceneTarget) {
            constexpr auto victoryKey = "org.hackerelite.base:plot.revelation-victory.ending";
            constexpr auto defeatKey = "org.hackerelite.base:plot.revelation-deadline.arc-defeat";
            const auto &content = *_shared->content;
            kind = Kind::AuthoredCampaign;
            if (reason.key == victoryKey) {
                kind = Kind::GrandTourVictory;
            } else if (reason.key == defeatKey) {
                // The release flag can be set before GrandTour settles its objective.
                kind = revelationReleased(content, after) ? Kind::GrandTourVictory : Kind::ArcDefeat;
            }

            campaignNarrative = kind == Kind::GrandTourVictory && reason.key == defeatKey
                ? content.format(plotSceneTarget, _shared->locale, victoryKey, {})
                : formatSessionTextSelection(content, _shared->locale, reason);
        }
        auto next = std::make_unique<DisavowedScreen>(*_renderer, *_shared, now, std::move(campaignNarrative), kind);
        std::optional<TerminalRecovery> recovery{TerminalRecovery{after.profile, 0}};
        try {
            next->setQuicksaves(readQuicksaves(recovery->profile));
        } catch (...) {
            reportSessionFailure("Quicksaves", "prepare disavowed controls", std::current_exception());
        }
        next->draw();
        finishAutosave();
        const auto result = accept();
        recovery->generation = _session.state()->generation;
        _terminalRecovery.swap(recovery);
        next->start(now+static_cast<std::uint32_t>(SDL_GetTicks()-started));
        _pendingDisavowed=std::move(next);
        if (result.cleanup) std::fputs("Hacker Elite: Terminal session saved; staging cleanup needs attention\n",stderr);
    });
}
std::unique_ptr<Desktop> Frontend::prepareRestoredDesktop(const SessionOpening &opening, std::uint32_t now) {
    const auto &state = *opening.state();
    const auto entry = opening.gatewayExchanged() ? Desktop::Entry::GatewayExchanged
                      : opening.gatewayRecovered() ? Desktop::Entry::GatewayRecovered : Desktop::Entry::Restored;
    auto desktop = std::make_unique<Desktop>(*_renderer, *_shared, _session, state, now, entry,
        [] { return static_cast<std::uint32_t>(SDL_GetTicks()); }, WorldUpdateExecution::Background);
    desktop->setButtonAnimations(_optionsPreferences.buttonAnimation);
    refreshQuicksaves(*desktop, state.profile);
    if (!state.speed) desktop->prepareRestoredPause();
    bindTerminalPublication(*desktop);
    desktop->draw();
    return desktop;
}

void Frontend::refreshQuicksaves(Desktop &desktop, const OnboardingProfile &profile) {
    if (_shared->sessions) desktop.setQuicksaves(readQuicksaves(profile));
}
QuicksaveSlots Frontend::readQuicksaves(const OnboardingProfile &profile) const {
    try {
        if (_shared->sessions) return _shared->sessions->quicksaves(profile);
    } catch (...) {
        reportSessionFailure("Quicksaves", "read slot headers", std::current_exception());
    }
    return {};
}

void Frontend::loadQuicksave(const QuicksaveBar::RecoverySlot &slot, const OnboardingProfile &profile, std::uint32_t now,
                             const char *&stage, const TerminalSessionOpening *terminal) {
    const auto started = SDL_GetTicks();
    stage = "collect pending autosave";
    finishAutosave();
    auto &storage = *_shared->sessions;
    const auto &content = *_shared->content;
    stage = "read quicksave";
    auto saved = storage.loadQuicksave(slot.slot, slot.info, profile, content);
    std::optional<Image> mask;
    const CompanyWorldSource worldSource{
        [&] {
            if (!mask) mask = loadSessionMask(frontendResources(*_shared), profile.gateway.defcon);
            return *mask;
        },
        [&](std::string_view key) { return frontendResources(*_shared).read(key); }};
    stage = "prepare quicksaved session";
    auto opening = prepareLoadedSession(storage, content, profile, std::move(saved), {}, {}, &worldSource,
                                        frontendResources(*_shared).reader());
    stage = "prepare quickloaded desktop";
    std::optional<OnboardingProfile> recoveredProfile;
    if (terminal) recoveredProfile.emplace(profile);
    auto desktop = prepareRestoredDesktop(opening, now);
    stage = "publish quickloaded session";
    if (terminal) {
        _session.recoverQuicksave(opening, *terminal, content);
        _onboardingProfile.swap(recoveredProfile);
        _obituary.reset();
        _disavowed.reset();
        _terminalRecovery.reset();
    } else {
        _session.publish(opening, content);
    }
    const auto entered = now + static_cast<std::uint32_t>(SDL_GetTicks() - started);
    _session.startAutosave(entered);
    _autosaveNotice.reset();
    _exitSaveFailed.reset();
    _audio.stopEffects();
    desktop->start(entered);
    _desktop = std::move(desktop);
    HE_DEBUG(1, Debug::Component::SaveLoad, "Quickload published slot=%u game-date=%u generation=%u from-report=%d",
             slot.slot + 1, _session.state()->date, _session.state()->generation, terminal != nullptr);
}

void Frontend::consumeTerminal(std::uint32_t now) {
    if (_obituary && _obituary->takeMakersRequest()) {
        try {
            auto next = std::make_unique<MakersScreen>(*_renderer, *_shared);
            next->draw();
            _makers = std::move(next);
            _obituary.reset();
            _terminalRecovery.reset();
            HE_DEBUG(1, Debug::Component::Ui, "Frontend entered view=makers");
        } catch (...) {
            reportSessionFailure("Makers", "prepare credits screen", std::current_exception());
            const auto &catalogs = _shared->content->catalogs();
            _obituary->messages.showError(
                catalogs.lookup(_shared->locale, "org.hackerelite.base:ui.action.failed.title"),
                catalogs.lookup(_shared->locale, "org.hackerelite.base:ui.action.failed.body"), now);
        }
        return;
    }
    if (_disavowed ? _disavowed->takeReturnRequest() : _obituary->takeReturnRequest()) {
        enterLogin(now);
        return;
    }
    const auto request = _disavowed ? _disavowed->takeQuicksaveRequest() : _obituary->takeQuicksaveRequest();
    if (!request || !_terminalRecovery || !_shared->sessions) return;
    const char *stage = "verify retired agent record";
    try {
        const auto &recovery = *_terminalRecovery;
        const auto terminal = prepareTerminalSession(*_shared->sessions, *_shared->content, recovery.profile);
        if (!terminal || terminal->generation() != recovery.generation)
            throw SessionStorageError(SessionStorageCode::Stale);
        loadQuicksave(*request, recovery.profile, now, stage, &*terminal);
    } catch (...) {
        const auto reference = reportSessionFailure("Recover quicksave slot " + std::to_string(request->slot + 1), stage,
                                                     std::current_exception());
        const auto &catalogs = _shared->content->catalogs();
        activeMessages().showDiagnostic(catalogs.lookup(_shared->locale, "org.hackerelite.base:quicksave.failed-title"),
            catalogs.lookup(_shared->locale, "org.hackerelite.base:quicksave.failed"), Debug::errorReferenceText(reference), now);
    }
}

void Frontend::consumeQuicksaves(std::uint32_t now) {
    auto request = std::exchange(_pendingQuicksave, {});
    const auto pressed = _desktop->takeQuicksaveRequest();
    if ((!pressed && !request) || !_shared->sessions || !_session.state() || _session.state()->obituary)
        return;
    const unsigned slot = request ? request->slot : *pressed;
    const auto &profile = _session.state()->profile;
    const auto &storage = *_shared->sessions;
    const auto &content = *_shared->content;
    const auto &catalogs = content.catalogs();
    const auto &locale = _shared->locale;
    const auto label = [&](std::string_view key) {
        return catalogs.lookup(locale, "org.hackerelite.base:quicksave." + std::string(key));
    };
    const auto title = [&](std::uint32_t date) {
        if (!date) return label("damaged-title");
        const auto timestamp = formatGameDate(catalogs, locale, GameDate(date)).longText.message.text;
        return catalogs.format(locale, "org.hackerelite.base:quicksave.title", {{"timestamp", timestamp}});
    };
    const char *stage = "inspect slot";
    try {
        if (!request) {
            const auto info = storage.quicksaves(profile).at(slot);
            if (info) {
                std::vector<MessageBox::Choice> choices;
                constexpr std::array operations{QuicksaveOperation::Load, QuicksaveOperation::Save, QuicksaveOperation::Delete};
                constexpr std::array keys{"load", "save", "delete"};
                for (std::size_t i = 0; i < operations.size(); ++i) {
                    choices.push_back({label(keys[i]), [this, pending = QuicksaveRequest{operations[i], slot, info}] {
                        _desktop->messages().close();
                        _pendingQuicksave = pending;
                    }});
                }
                choices.push_back({label("cancel"), {}});
                stage = "prepare slot actions";
                _desktop->messages().showChoices(title(info->date), label("actions"), now, std::move(choices));
                return;
            }
            request = QuicksaveRequest{QuicksaveOperation::Save, slot, {}};
        }
        switch (request->operation) {
        case QuicksaveOperation::Save: {
            stage = "capture current agent state";
            const auto snapshot = _desktop->quicksaveSnapshot();
            const auto confirmation = title(snapshot.date);
            const auto body = catalogs.format(locale, "org.hackerelite.base:quicksave.saved",
                                              {{"slot", std::int64_t(slot + 1)}});
            stage = "write quicksave";
            const auto result = storage.saveQuicksave(slot, request->expected, snapshot, content);
            if (result.cleanup)
                std::fputs("Hacker Elite: Quicksave published; staging cleanup needs attention\n", stderr);
            stage = "show saved quicksave";
            refreshQuicksaves(*_desktop, profile);
            _desktop->messages().showChoices(confirmation, body, now, {{label("close"), {}}});
            return;
        }
        case QuicksaveOperation::Delete:
            stage = "delete quicksave";
            storage.deleteQuicksave(slot, request->expected.value(), profile, content);
            stage = "refresh quicksave slots";
            refreshQuicksaves(*_desktop, profile);
            return;
        case QuicksaveOperation::Load:
            loadQuicksave({slot, request->expected.value()}, profile, now, stage);
            return;
        }
    } catch (...) {
        const auto reference = reportSessionFailure("Quicksave slot " + std::to_string(slot + 1), stage,
            std::current_exception(), 0, _session.state()->generation);
        _desktop->messages().showDiagnostic(label("failed-title"), label("failed"), Debug::errorReferenceText(reference), now);
    }
}
void Frontend::consumeDesktop(std::uint32_t now) {
    if (_pendingDisavowed) {
        _desktop.reset();
        _session.reset();
        _audio.stopEffects();
        _disavowed=std::move(_pendingDisavowed);
        _autosaveNotice.reset(); _exitSaveFailed.reset();
        _onboardingProfile.reset(); _registrationDraft.reset();
        HE_DEBUG(1, Debug::Component::Ui, "Frontend entered view=%s", connectionLost() ? "connection-lost" : "disavowed");
        return;
    }
    serviceSounds(_desktop->takeSoundCommands());
    if (_desktop->takeDiagnosticFailure()) _failed = true;
    if (auto error = _desktop->takeError()) {
        _failed = true;
        std::fprintf(stderr, "Hacker Elite: Desktop provider failed: %s\n", error->c_str());
    }
    if (!_desktop->takeLogoffRequest()) {
        consumeQuicksaves(now);
        return;
    }
    const char *stage = "select session storage";
    try {
        if (!_shared->sessions)
            throw std::runtime_error("Logoff requires session storage");
        stage = "collect pending save";
        finishAutosave();
        stage = "prepare login view";
        auto next = std::make_unique<LoginScreen>(*_window, *_renderer, *_shared, now);
        next->draw(0);
        stage = "capture desktop state";
        _desktop->storeState();
        stage = "save session";
        const auto result = _session.logoff(*_shared->sessions, *_shared->content);
        stage = "publish login view";
        _desktop.reset();
        _autosaveNotice.reset();
        _exitSaveFailed.reset();
        _onboardingProfile.reset();
        _registrationDraft.reset();
        _login = std::move(next);
        persistPreference(StartupTransition::Logoff);
        servicePreferences(now);
        if (result.cleanup)
            std::fputs("Hacker Elite: Logged off; staging cleanup needs attention\n", stderr);
    } catch (const std::exception &) {
        _failed = true;
        const auto generation = _session.state() ? std::optional{_session.state()->generation} : std::nullopt;
        const auto reference = reportSessionFailure("Logoff", stage, std::current_exception(), 0, generation);
        if (_desktop) _desktop->reportSaveFailure(now, reference);
    }
}

void Frontend::serviceAutosave(std::uint32_t now) {
    if (autosavePending()) {
        if (_autosave.wait_for(std::chrono::seconds(0)) == std::future_status::ready)
            finishAutosave();
        serviceSaveNotices(now);
        return;
    }
    bool due = false;
    try {
        due = _session.autosaveDue(now);
    } catch (const std::exception &) {
        _failed = true;
        const auto reference = reportSessionFailure("Autosave", "schedule next write", std::current_exception());
        _autosaveNotice = SaveNotice{"org.hackerelite.base:session.autosave.stopped", reference};
    }
    if (due) {
        const auto reference = Debug::nextErrorReference();
        HE_DEBUG(2, Debug::Component::SaveLoad, "Autosave attempt started ref=%s", Debug::errorReferenceText(reference).c_str());
        const auto started = static_cast<std::uint32_t>(SDL_GetTicks());
        const char *stage = "select session storage";
        try {
            if (!_shared->sessions)
                throw std::runtime_error("Autosave requires session storage");
            stage = "capture desktop state";
            if (_desktop) _desktop->storeState();
            stage = "dispatch background write";
            _autosave = std::async(std::launch::async,
                [snapshot = *_session.state(), storage = &*_shared->sessions, content = _shared->content.get(),
                 write = _writeAutosave, now, started, reference]() mutable {
                    std::optional<SessionPublication> publication;
                    std::exception_ptr failure;
                    const auto generation = snapshot.generation;
                    try { publication = write(*storage, snapshot, *content); }
                    catch (...) { failure = std::current_exception(); }
                    return AutosaveResult{publication, std::move(failure), reference,
                        publication ? snapshot.generation : generation,
                        now + static_cast<std::uint32_t>(SDL_GetTicks() - started)};
                });
        } catch (const std::exception &) {
            reportSessionFailure("Autosave", stage, std::current_exception(), reference, _session.state()->generation);
            reportAutosaveFailure(now + static_cast<std::uint32_t>(SDL_GetTicks() - started), reference);
        }
    }
    serviceSaveNotices(now);
}
void Frontend::finishAutosave() {
    if (!autosavePending()) return;
    // The frame loop only collects ready jobs. Explicit saves drain before checking generation.
    const auto result = _autosave.get();
    if (!result.publication) {
        reportSessionFailure("Autosave", "background save", result.failure, result.reference, result.generation);
        reportAutosaveFailure(result.completed, result.reference);
        return;
    }
    _session.acknowledgeAutosave(result.generation);
    _session.autosaveAttempted(result.completed);
    _autosaveNotice.reset();
    HE_DEBUG(1, Debug::Component::SaveLoad, "Autosave published cleanup-error=%d", result.publication->cleanup.value());
    if (result.publication->cleanup)
        std::fputs("Hacker Elite: Autosave published; staging cleanup needs attention\n", stderr);
}
void Frontend::reportAutosaveFailure(std::uint32_t completed, Debug::ErrorReference reference) {
    _session.autosaveAttempted(completed);
    _failed = true;
    _autosaveNotice = SaveNotice{"org.hackerelite.base:session.autosave.failed", reference};
}
void Frontend::serviceSaveNotices(std::uint32_t now) {
    if (_close || (!_desktop && !_boot) || activeMessages().visible())
        return;
    const auto notice = _exitSaveFailed ? std::optional{SaveNotice{"org.hackerelite.base:session.exit.failed", *_exitSaveFailed}}
                                       : _autosaveNotice;
    if (!notice)
        return;
    activeMessages().showDiagnostic(
        _shared->content->catalogs().lookup(_shared->locale, "org.hackerelite.base:ui.action.failed.title"),
        _shared->content->catalogs().lookup(_shared->locale, notice->key), Debug::errorReferenceText(notice->reference), now);
    if (_exitSaveFailed)
        _exitSaveFailed.reset();
    else
        _autosaveNotice.reset();
}
void Frontend::requestClose(std::uint32_t now) {
    if (_close)
        return;
    const char *stage = "collect pending save";
    try {
        finishAutosave();
        if (_session.state()) {
            stage = "select session storage";
            if (!_shared->sessions)
                throw std::runtime_error("Exit requires session storage");
            stage = "capture desktop state";
            if (_desktop) _desktop->storeState();
            stage = "save session";
            const auto result = _session.save(*_shared->sessions, *_shared->content);
            if (result.cleanup)
                std::fputs("Hacker Elite: Session saved before exit; staging cleanup needs attention\n", stderr);
        }
        _autosaveNotice.reset();
        _exitSaveFailed.reset();
        _close = true;
        _music.cancel();
        _audio.stopEffects();
    } catch (const std::exception &) {
        _failed = true;
        const auto generation = _session.state() ? std::optional{_session.state()->generation} : std::nullopt;
        _exitSaveFailed = reportSessionFailure("Quit", stage, std::current_exception(), 0, generation);
        serviceSaveNotices(now);
    }
}
std::optional<int> Frontend::waitTimeout(std::uint32_t now) const {
    if (autosavePending() || animating() || _music.active() ||
        (_opening && _opening->runningInMenus() && _opening->state()->speed))
        return 16;
    if (_session.autosaveRunning())
        return static_cast<int>(1000 - now % 1000);
    return {};
}

void Frontend::event(const SDL_Event &event, std::uint32_t now) {
    if (_close)
        return;
    if (event.type == SDL_EVENT_QUIT ||
        (event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED && event.window.windowID == SDL_GetWindowID(_window))) {
        requestClose(now);
        return;
    }
    if (event.type == SDL_EVENT_KEY_DOWN && event.key.windowID == SDL_GetWindowID(_window) &&
        event.key.key == SDLK_F12) {
        if (!event.key.repeat) requestClose(now);
        return;
    }
    activeButtons().setPressFeedback([this] {
        if (!_close && _audioPreferencesReady) _click.play();
    });
    if (_options) {
        _options->event(event);
        consumeOptions(now);
        return;
    }
    if (_disavowed) {
        _disavowed->event(event,now);
        consumeTerminal(now);
        return;
    }
    if (_makers) {
        _makers->event(event, now);
        if (_makers->takeExitRequest()) enterLogin(now);
        return;
    }
    if (_obituary) {
        _obituary->event(event,now);
        consumeTerminal(now);
        return;
    }
    if (_desktop) {
        _desktop->event(event, now);
        consumeDesktop(now);
        return;
    }
    if (_boot) {_boot->event(*_renderer,event);consumeBoot(now);return;}
    if (_connection) {_connection->event(*_renderer,event);consumeConnection(now);return;}
    if (_explanation) {_explanation->event(*_renderer,event,now);consumeExplanation(now);return;}
    if (_gateway) {_gateway->event(*_renderer,event,now);consumeGateway(now);return;}
    if (_registration) {_registration->event(event,now);consumeRegistration(now);return;}
    if (hasPublicScreen()) {
        visitPublicScreen([this, &event, now](const auto &screen) { screen.controller->event(*_renderer, event, now); });
        consumePublicScreen(now);
        return;
    }
    if (_loading) {
        _loading->buttons.event(*_renderer, event);
        if (_loading->takeReturnRequest()) enterLogin(now);
        return;
    }
    _login->input.event(event);
    if (_login->roster.takeError()) {
        _failed = true; std::fputs("Hacker Elite: Roster unavailable\n", stderr);
    }
    if (_login->retirement.takeError()) {
        _failed = true; std::fputs("Hacker Elite: Retirement failed\n", stderr);
    }
    if (const auto result = _login->retirement.takeResult(); result && !result->succeeded()) {
        _failed = true; std::fprintf(stderr, "Hacker Elite: Retirement storage failed (stage %u, error %d)\n", static_cast<unsigned>(result->stage), result->error.value());
    }
    if (_login->actions.takeError()) {
        _failed = true; std::fputs("Hacker Elite: Login navigation failed\n", stderr);
    }
    if (auto request = _login->actions.takeRequest()) {
        if (request->destination == LoginDestination::NewUser) { enterLoading(now); return; }
        if (request->destination == LoginDestination::Load) {
            _musicRequest = true;
            try {
                _login->drawLoading();
                // The synchronous restore can replace Login before the outer frame loop presents.
                if (!SDL_RenderPresent(_renderer)) throw std::runtime_error(SDL_GetError());
                HE_DEBUG(1, Debug::Component::Ui, "Frontend presented view=profile-loading");
            } catch (const std::exception &why) {
                HE_DEBUG(1, Debug::Component::Ui, "Profile loading frame could not present: %s", why.what());
            }
            _login->loading.load(request->username, now);
        }
        else enterOptions(now);
    }
    if (_login->loading.takeError()) {
        _failed = true; std::fputs("Hacker Elite: Load feedback failed\n", stderr);
    }
    if (_login->exit.closeRequested()) requestClose(now);
    if (!_close) {
        if (auto profile=_login->loading.takeRestoreRequest()) restoreProfile(std::move(*profile),now);
    }
    if (_desktop) serviceSounds(_desktop->takeSoundCommands());
}
void Frontend::update(std::uint32_t now) {
    if (_close) return;
    if (std::exchange(_retryStartup, false) && _login) chooseStartup(now);
    try {
        if (_opening) _opening->updateOpeningMenus(now);
        if (!_desktop || !_desktop->worldClockHeld())
            _session.updateClock(now);
    }
    catch (const std::exception &why) {
        _failed = true;
        std::fprintf(stderr, "Hacker Elite: Session clock failed; time is stopped: %s\n", why.what());
        if (_desktop) _desktop->reportClockFailure(now);
    }
    if (_disavowed) {
        _disavowed->update(now);
        consumeTerminal(now);
    }
    else if (_makers) {
        _makers->update(now);
        if (_makers->takeExitRequest()) enterLogin(now);
    }
    else if (_obituary) {
        _obituary->update(now);
        consumeTerminal(now);
    }
    else if (_desktop) {
        _desktop->update(now);
        consumeDesktop(now);
    }
    else if (_boot) {_boot->update(now);consumeBoot(now);}
    else if (_options) _options->update(now);
    else if (_login) _login->update(now);
    else if(_connection){_connection->update(now);consumeConnection(now);}
    else if(_gateway){_gateway->update(now);consumeGateway(now);}
    else if(_explanation){_explanation->update(now);consumeExplanation(now);}
    else if(_registration){_registration->update(now);consumeRegistration(now);}
    else if (hasPublicScreen()) {
        visitPublicScreen([this, now](const auto &screen) {
            if constexpr (std::is_same_v<std::decay_t<decltype(screen)>, MenuScreen>)
                screen.controller->update(now, _optionsPreferences.buttonAnimation);
            else
                screen.controller->update(now);
        });
        consumePublicScreen(now);
    }
    else {
        _loading->update(now);
        serviceSounds(_loading->takeSoundCommands());
        if (_loading->takeError()) {
            _failed = true; std::fprintf(stderr, "Hacker Elite: Initial loading failed\n");
        }
        if(_loading->takePublicServerRequest())enterAbout(now);
    }
    serviceMusic();
    serviceAutosave(now);
    servicePreferences(now);
}
void Frontend::draw(std::int64_t unixSeconds) {
    if (_disavowed) _disavowed->draw();
    else if (_makers) _makers->draw();
    else if (_obituary) _obituary->draw();
    else if (_desktop) _desktop->draw();
    else if (_boot) _bootView->draw(*_boot);
    else if (_connection) _connectionView->draw(*_connection);
    else if (_explanation) _explanationView->draw(*_explanation);
    else if (_gateway) _gatewayView->draw(*_gateway);
    else if (_registration) _registration->draw(unixSeconds);
    else if (_options) _options->draw();
    else if (_login) _login->draw(unixSeconds);
    else if (_loading) _loadingView->draw(*_loading);
    else visitPublicScreen([](const auto &screen) { screen.view->draw(*screen.controller); });
}
bool Frontend::animating() const {
    if (_disavowed) return _disavowed->animating();
    if (_makers) return _makers->animating();
    if (_obituary) return _obituary->animating();
    if (_desktop) return _desktop->animating();
    if (_boot) return _boot->animating();
    if (_connection) return _connection->animating();
    if (_explanation) return _explanation->animating();
    if (_gateway) return _gateway->animating();
    if (_registration) return _registration->animating();
    if (_options) return _options->messages.animating();
    if (_login) return _login->animating();
    if (_loading) return _loading->animating();
    return visitPublicScreen<bool>([](const auto &screen) { return screen.controller->animating(); });
}
} // namespace HackerElite
