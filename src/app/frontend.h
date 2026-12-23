// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "app/login_screen.h"
#include "app/options_screen.h"
#include "audio/menu_music.h"
#include "audio/click_sound.h"
#include "audio/effect_playback.h"
#include "app/startup_policy.h"
#include "app/registration_screen.h"
#include "app/desktop.h"
#include "app/obituary_screen.h"
#include "app/makers_screen.h"
#include "app/disavowed_screen.h"
#include "ui/loading_sequence.h"
#include "ui/nearest_gateway.h"
#include "ui/gateway_explanation.h"
#include "ui/gateway_boot.h"
#include "game/game_session.h"
#include "app/public_server_form.h"
#include "ui/public_server_menu.h"
#include "ui/public_server_membership.h"
#include <functional>
#include <future>
#include <stdexcept>
#include <type_traits>
#include <variant>

namespace HackerElite {
class Frontend {
public:
    using AutosaveWriter = std::function<SessionPublication(const SessionStorage &, SessionState &, const ContentSet &)>;
    using OpeningRandom = std::function<SessionRandom()>;
    // Main thread, with the app's 1024x768 logical canvas. Window/renderer and
    // shared startup services outlive the screens and autosave job.
    Frontend(SDL_Window &window, SDL_Renderer &renderer, CatalogLoginData &shared, std::uint32_t now,
             AutosaveWriter autosaveWriter = &SessionStorage::save, OpeningRandom openingRandom = acquireSessionRandom);
    void event(const SDL_Event &event, std::uint32_t now);
    void update(std::uint32_t now);
    void draw(std::int64_t unixSeconds);
    bool animating() const;
    // UI, audio and pending saves wake at 16ms. Idle autosave wakes on whole seconds.
    std::optional<int> waitTimeout(std::uint32_t now) const;
    bool autosavePending() const { return _autosave.valid(); }
    // Platform and selected Exit requests share checked save-before-close.
    void requestClose(std::uint32_t now);
    bool closeRequested() const { return _close; }
    bool failed() const { return _failed; }
    AudioOutput &audioOutput() { return _audio; }
    // Persist first. Preference failures leave current playback unchanged; an
    // audio/provider failure after publication remains a checked runtime error.
    PreferenceWrite setAudioPreferences(const AudioPreferences &settings);
    const MenuMusic &menuMusic() const { return _music; }
    const ClickSound &clickSound() const { return _click; }
    LoginScreen *login() const { return _login.get(); }
    OptionsScreen *options() const { return _options.get(); }
    LoadingSequence *loading() const { return _loading.get(); }
    PublicServerForm *about() const;
    PublicServerMenu *publicMenu() const;
    PublicServerMembership *membership() const;
    NearestGateway *gateway() const { return _gateway.get(); }
    GatewayExplanation *explanation() const { return _explanation.get(); }
    LoadingSequence *connection() const { return _connection.get(); }
    GatewayBoot *boot() const { return _boot.get(); }
    Desktop *desktop() const { return _desktop.get(); }
    MakersScreen *makers() const { return _makers.get(); }
    ObituaryScreen *obituary() const { return _obituary.get(); }
    DisavowedScreen *disavowed() const {
        return connectionLost() ? nullptr : _disavowed.get();
    }
    DisavowedScreen *connectionLost() const {
        return _disavowed && _disavowed->kind() == DisavowedScreen::Kind::ConnectionLost ? _disavowed.get() : nullptr;
    }
    const SessionState *session() const { return _session.state(); }
    RegistrationScreen *registration() const { return _registration.get(); }
    const std::optional<AgentRegistration> &registrationDraft() const { return _registrationDraft; }
    const std::optional<OnboardingProfile> &onboardingProfile() const { return _onboardingProfile; }
private:
    void serviceMusic();
    void serviceSounds(std::vector<SoundCommand> commands);
    void chooseStartup(std::uint32_t now);
    void applyAudioPreferences(const AudioPreferences &settings);
    void enterOptions(std::uint32_t now);
    void consumeOptions(std::uint32_t now);
    struct LoginFontChange {
        std::unique_ptr<LoginAssets> assets;
        std::unique_ptr<LoginScreen> login;
    };
    LoginFontChange prepareLoginFonts(unsigned preset, std::uint32_t now);
    void publishLoginFonts(LoginFontChange change);
    void persistPreference(StartupTransition transition);
    void retryPreference();
    void servicePreferences(std::uint32_t now);
    void enterGateway(std::uint32_t now);
    void consumeGateway(std::uint32_t now);
    void enterExplanation(std::uint32_t now);
    void consumeExplanation(std::uint32_t now);
    void enterConnection(std::uint32_t now);
    void consumeConnection(std::uint32_t now);
    void completeConnection(std::uint32_t now);
    void enterSession(const OnboardingProfile &profile, std::uint32_t now);
    void restoreProfile(OnboardingProfile profile, std::uint32_t now);
    void consumeBoot(std::uint32_t now);
    void enterDesktop(std::uint32_t now);
    void consumeDesktop(std::uint32_t now);
    std::unique_ptr<Desktop> prepareRestoredDesktop(const SessionOpening &opening, std::uint32_t now);
    void refreshQuicksaves(Desktop &desktop, const OnboardingProfile &profile);
    QuicksaveSlots readQuicksaves(const OnboardingProfile &profile) const;
    void loadQuicksave(const QuicksaveBar::RecoverySlot &slot, const OnboardingProfile &profile, std::uint32_t now,
                       const char *&stage, const TerminalSessionOpening *terminal = nullptr);
    void consumeTerminal(std::uint32_t now);
    enum class QuicksaveOperation { Load, Save, Delete };
    struct QuicksaveRequest {
        QuicksaveOperation operation;
        unsigned slot;
        std::optional<QuicksaveInfo> expected;
    };
    void consumeQuicksaves(std::uint32_t now);
    void bindTerminalPublication(Desktop &desktop);
    void serviceAutosave(std::uint32_t now);
    void finishAutosave();
    void reportAutosaveFailure(std::uint32_t completed, Debug::ErrorReference reference);
    void serviceSaveNotices(std::uint32_t now);
    void enterRegistration(std::uint32_t now);
    void consumeRegistration(std::uint32_t now);
    void enterLoading(std::uint32_t now);
    void enterLogin(std::uint32_t now);
    void prepareOpeningMenus(std::uint32_t now);
    void enterAbout(std::uint32_t now);
    void consumeAbout(std::uint32_t now);
    void enterMenu(std::uint32_t now);
    void consumeMenu(std::uint32_t now);
    void enterMembership(std::uint32_t now);
    void consumeMembership(std::uint32_t now);
    void consumePublicScreen(std::uint32_t now);
    MessageBox &activeMessages();
    ButtonManager &activeButtons();
    SDL_Window *_window;
    SDL_Renderer *_renderer;
    CatalogLoginData *_shared;
    AudioOutput _audio;
    MenuMusic _music;
    ClickSound _click;
    EffectPlayback _sounds;
    AudioPreferences _audioPreferences;
    OptionsPreferences _optionsPreferences;
    bool _audioPreferencesReady = false;
    bool _musicRequest = true;
    GameSession _session;
    struct AutosaveResult {
        std::optional<SessionPublication> publication;
        std::exception_ptr failure;
        Debug::ErrorReference reference;
        std::uint32_t generation, completed;
    };
    AutosaveWriter _writeAutosave;
    OpeningRandom _openingRandom;
    // The async future joins on destruction, before the caller releases shared storage and content.
    std::future<AutosaveResult> _autosave;
    std::optional<bool> _pendingPreferenceValue;
    bool _preferenceNotice = false, _startupNotice = false, _retryPreference = false, _retryStartup = false;
    struct SaveNotice {
        std::string_view key;
        Debug::ErrorReference reference;
    };
    std::optional<SaveNotice> _autosaveNotice;
    std::optional<Debug::ErrorReference> _exitSaveFailed;
    std::optional<SessionOpening> _opening;
    std::optional<SessionCompletion> _completion;
    std::unique_ptr<Desktop> _pendingDesktop, _desktop;
    std::optional<QuicksaveRequest> _pendingQuicksave;
    std::unique_ptr<MakersScreen> _makers;
    std::unique_ptr<ObituaryScreen> _obituary;
    std::unique_ptr<DisavowedScreen> _disavowed, _pendingDisavowed;
    struct TerminalRecovery {
        OnboardingProfile profile;
        std::uint32_t generation;
    };
    std::optional<TerminalRecovery> _terminalRecovery;
    bool _retryDesktop = false;
    std::optional<OnboardingProfile> _restoreProfile;
    std::unique_ptr<GatewayBoot> _boot;
    std::unique_ptr<GatewayBootView> _bootView;
    std::unique_ptr<LoginScreen> _login;
    std::unique_ptr<OptionsScreen> _options;
    std::unique_ptr<RegistrationScreen> _registration;
    std::unique_ptr<NearestGateway> _gateway;
    std::unique_ptr<NearestGatewayView> _gatewayView;
    bool _gatewayPending = false;
    std::optional<AgentRegistration> _registrationDraft;
    std::optional<OnboardingProfile> _onboardingProfile;
    std::unique_ptr<GatewayExplanation> _explanation;
    std::unique_ptr<GatewayExplanationView> _explanationView;
    std::unique_ptr<LoadingSequence> _connection;
    std::unique_ptr<LoadingSequenceView> _connectionView;
    std::unique_ptr<LoadingSequence> _loading;
    std::unique_ptr<LoadingSequenceView> _loadingView;
    template <typename Controller, typename View>
    struct PublicScreen {
        std::unique_ptr<Controller> controller;
        std::unique_ptr<View> view;
    };
    std::unique_ptr<const ContentSet> _aboutViews;
    struct AboutScreen {
        std::unique_ptr<PublicServerForm> controller;
    };
    using MenuScreen = PublicScreen<PublicServerMenu, PublicServerMenuView>;
    using MembershipScreen = PublicScreen<PublicServerMembership, PublicServerMembershipView>;
    std::variant<std::monostate, AboutScreen, MenuScreen, MembershipScreen> _publicScreen;

    bool hasPublicScreen() const { return !std::holds_alternative<std::monostate>(_publicScreen); }

    template <typename Result = void, typename Action>
    Result visitPublicScreen(Action action) const {
        return std::visit([&action](const auto &screen) -> Result {
            using Screen = std::decay_t<decltype(screen)>;
            if constexpr (std::is_same_v<Screen, std::monostate>)
                throw std::logic_error("Frontend has no public server screen");
            else
                return action(screen);
        }, _publicScreen);
    }

    std::shared_ptr<const PublicServerMenuImages> _menuImages;
    bool _close = false, _failed = false;
};
} // namespace HackerElite
