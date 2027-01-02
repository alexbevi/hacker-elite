// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "app/login_screen.h"
#include "audio/menu_music.h"
#include "audio/click_sound.h"
#include "audio/effect_playback.h"
#include "app/desktop.h"
#include "app/terminal_screen.h"
#include "ui/loading_sequence.h"
#include "game/game_session.h"
#include "app/public_server_form.h"
#include <array>
#include <functional>
#include <future>
#include <map>
#include <string_view>
#include <variant>
#include <vector>

namespace HackerElite {
class Frontend {
public:
    using AutosaveWriter = std::function<SessionPublication(const SessionStorage &, SessionState &, const ContentSet &)>;
    using OpeningRandom = std::function<SessionRandom()>;
    // Main thread, with the app's 1024x768 logical canvas. Window/renderer and
    // shared startup services outlive the screens and autosave job.
    Frontend(SDL_Window &window, SDL_Renderer &renderer, CatalogLoginData &shared, std::uint32_t now,
             AutosaveWriter autosaveWriter = &SessionStorage::save, OpeningRandom openingRandom = acquireSessionRandom);
    bool event(const SDL_Event &event, std::uint32_t now);
    void update(std::uint32_t now);
    void draw(std::int64_t unixSeconds);
    bool animating() const;
    // Take the earliest UI deadline, service poll or idle autosave check.
    std::optional<int> waitTimeout(std::uint32_t now);
    bool redrawOnInput();
    bool redrawOnTimeout();
    bool takeRedrawRequest();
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
    LoginScreen *login() const { return _login.get(); }
    FormScreen *menu() const { return _menu.get(); }
    FormScreen *options() const { return _menu && _menu->form.operation() == settingsOperation ? menu() : nullptr; }
    LoadingSequence *loading() const { return _loading.get(); }
    PublicServerForm *about() const;
    PublicServerForm *publicMenu() const;
    PublicServerForm *membership() const;
    PublicServerForm *gateway() const { return publicForm(PublicServerForm::Role::GatewaySelection); }
    PublicServerForm *explanation() const { return publicForm(PublicServerForm::Role::GatewayExplanation); }
    LoadingSequence *connection() const { return _connection.get(); }
    LoadingSequence *boot() const { return _boot.get(); }
    Desktop *desktop() const { return _desktop.get(); }
    TerminalScreen *obituary() const { return terminal(TerminalScreen::Kind::SavedReport); }
    TerminalScreen *disavowed() const { return terminal(TerminalScreen::Kind::FatalEnding); }
    TerminalScreen *connectionLost() const { return terminal(TerminalScreen::Kind::GatewayLoss); }
    const SessionState *session() const { return _session.state(); }
    PublicServerForm *registration() const { return publicForm(PublicServerForm::Role::Registration); }
    const std::optional<AgentRegistration> &registrationDraft() const { return _registrationDraft; }
    const std::optional<OnboardingProfile> &onboardingProfile() const { return _onboardingProfile; }
private:
    enum class Screen { Terminal, Desktop, Boot, Menu, Login, Connection, Public, Loading };
    using ScreenOrder = std::array<Screen, 8>;
    static constexpr ScreenOrder recoveryScreenOrder{
        Screen::Menu, Screen::Terminal, Screen::Desktop, Screen::Boot,
        Screen::Connection, Screen::Login, Screen::Loading, Screen::Public,
    };
    struct ScreenIdentity {
        Screen category;
        std::string operation;

        bool matches(Screen screen, std::string_view route) const {
            return category == screen && operation == route;
        }
    };
    enum class InputKind { Event, CloseRequest, FunctionKey };
    enum class InputRoute { Close, Deliver, DeliverQuietly, Ignore };
    enum class UpdatePhase { Startup, OpeningClock, SessionClock, Screen, Music, Autosave, Preferences, Caret };
    static constexpr std::array recoveryUpdateOrder{
        UpdatePhase::Startup, UpdatePhase::OpeningClock, UpdatePhase::SessionClock,
        UpdatePhase::Screen, UpdatePhase::Music, UpdatePhase::Autosave, UpdatePhase::Preferences, UpdatePhase::Caret,
    };
    static std::string_view screenName(Screen screen);
    static ScreenOrder selectForegroundOrder(const ContentSet &content);
    Screen activeScreen() const;
    const void *screenOwner(Screen screen) const;
    std::string_view screenOperation(Screen screen) const;
    InputRoute evaluateInputRoute(ScriptProgram &view, InputKind kind, Screen screen,
                                  std::string_view key = {}, bool repeated = false, bool interactive = true) const;
    InputRoute selectInputRoute(InputKind kind, Screen screen, std::string_view key, bool repeated, bool interactive);
    void reportInputFailure();
    void deliverInput(Screen screen, const SDL_Event &event, std::uint32_t now);
    void deliverLoginInput(const SDL_Event &event, std::uint32_t now);
    void selectUpdateOrder(Screen screen, std::uint32_t now);
    std::vector<UpdatePhase> evaluateUpdateOrder(ScriptProgram &view, Screen screen) const;
    struct WakeState {
        bool animation, openingClock, music, audio, saving, autosave, worldHeld, workerPending;
        std::optional<int> remoteDelay, caretDelay;
    };
    WakeState wakeState(std::uint32_t now, bool animation);
    std::optional<int> evaluateWake(ScriptProgram &view, Screen screen, std::uint32_t now, const WakeState &state) const;
    bool evaluateRedraw(ScriptProgram &view, Screen screen, bool animation, const Desktop::FrameActivity &activity,
                        bool savePending, bool saveCompleted) const;
    enum class RedrawRequest { Input, Timeout, SaveCompleted };
    bool selectRedraw(RedrawRequest request);
    void validateLoginTiming(const ContentSet &content, std::uint32_t now);
    void reportUpdateFailure(std::uint32_t now);
    void showActionFailure(std::uint32_t now);
    void reportWakeFailure();
    int pollWakeDelay(std::unique_ptr<ScriptProgram> &view, const char *source);
    void reportPollWakeFailure(std::unique_ptr<ScriptProgram> &view, const char *source);
    void reportRedrawFailure(RedrawRequest request);
    struct CaretTiming {
        std::unique_ptr<ScriptProgram> view;
        std::pair<int, int> intervals;
        int firstSample;
    };
    static CaretTiming selectCaretTiming(const ContentSet &content);
    void reportCaretFailure();
    void updateCaret(std::uint32_t now);
    std::optional<int> caretWakeDelay(std::uint32_t now);
    bool updateClock(UpdatePhase phase, std::uint32_t now);
    struct ScreenUpdate {
        void (*advance)(Frontend &, std::uint32_t);
        void (Frontend::*transition)(std::uint32_t) = nullptr;
    };
    enum class ScreenUpdateOrder { Advance, AdvanceThenTransition, TransitionThenAdvance };
    static ScreenUpdate screenUpdate(Screen screen);
    ScreenUpdateOrder evaluateScreenUpdate(ScriptProgram &view, Screen screen, bool hasTransition) const;
    void reportScreenUpdateFailure(std::uint32_t now);
    void updateScreen(std::uint32_t now);
    void consumeLoading(std::uint32_t now);
    std::optional<Screen> pendingMusicScreen() const;
    void serviceMusic();
    void reportMusicRequestFailure();
    void serviceSounds(std::vector<SoundCommand> commands);
    void chooseStartup(std::uint32_t now);
    void applyAudioPreferences(const AudioPreferences &settings);
    const ContentSet &menuViews(std::string_view operation) const;
    bool developmentInput(FormScreen &screen, const SDL_Event &event, std::uint32_t now);
    void reloadLogin(std::uint32_t now);
    std::unique_ptr<const ContentSet> prepareDevelopmentViews() const;
    void showReloadFailure(MessageBox &messages, std::uint32_t now) const;
    const ContentSet &loginViews() const;
    static constexpr auto settingsOperation = "login.options";
    std::unique_ptr<FormScreen> prepareMenu(ViewForm::Model model, const ContentSet &views);
    std::unique_ptr<FormScreen> prepareOptions(const ContentSet &views, std::uint32_t now);
    void enterOptions(std::uint32_t now);
    void consumeOptions(const SDL_Event &event, std::uint32_t now);
    struct LoginFontChange {
        std::unique_ptr<LoginAssets> assets;
        std::unique_ptr<LoginScreen> login;
    };
    LoginFontChange prepareLoginFonts(const ContentSet &views, unsigned preset, std::uint32_t now);
    void publishLoginFonts(LoginFontChange change);
    enum class StartupTransition { NewUser, ReturnToLogin, Resume, GatewayConnected, GatewayBooted, Logoff };
    struct PreferenceUpdate {
        Engine::Input publication;
        std::optional<bool> value;
    };
    void persistPreference(StartupTransition transition);
    void persistPreference(Engine::Input publication);
    void retryPreference();
    void servicePreferences(std::uint32_t now);
    void enterGateway(const std::string &operation, std::uint32_t now);
    void publishGateway(GatewaySelection choice, std::uint32_t now);
    enum class CheckpointEntry { Published, Retry, Resume };
    struct CheckpointDestination {
        enum Kind { Explanation, Connection, Session, Stay } kind;
        std::string operation{};
    };
    enum class ConnectionHandoff { Complete, Retry };
    struct PreparedGatewayConnection {
        std::unique_ptr<LoadingSequence> sequence;
        std::unique_ptr<LoadingSequenceView> view;
    };
    using SelectedGatewayScene = std::variant<std::unique_ptr<PublicServerForm>, PreparedGatewayConnection>;
    CheckpointDestination selectCheckpointDestination(CheckpointEntry entry, OnboardingProfile::Stage stage,
        std::optional<ConnectionHandoff> handoff = {}) const;
    SelectedGatewayScene prepareSelectedGatewayScene(const CheckpointDestination &destination, std::uint32_t now);
    bool publishSelectedGatewayScene(SelectedGatewayScene next);
    PreparedGatewayConnection prepareGatewayConnection(const ContentSet &content, std::string_view operation, std::uint32_t now);
    void publishGatewayConnection(PreparedGatewayConnection next);
    void enterSelectedGateway(CheckpointEntry entry, std::uint32_t now);
    void enterConnection(std::string_view operation, std::uint32_t now);
    void consumeConnection(std::uint32_t now);
    void publishConnection(std::uint32_t now);
    void routeConnectedCheckpoint(ConnectionHandoff handoff, std::uint32_t now);
    void enterSession(const OnboardingProfile &profile, bool retrying, std::uint32_t now);
    void restoreProfile(OnboardingProfile profile, std::uint32_t now);
    void consumeBoot(std::uint32_t now);
    void promptBootRetry(std::uint32_t now);
    void enterDesktop(std::uint32_t now);
    void consumeDesktop(std::uint32_t now);
    std::unique_ptr<Desktop> prepareRestoredDesktop(const SessionOpening &opening, std::uint32_t now);
    void refreshQuicksaves(Desktop &desktop, const OnboardingProfile &profile);
    QuicksaveSlots readQuicksaves(const OnboardingProfile &profile) const;
    void loadQuicksave(const QuicksaveBar::RecoverySlot &slot, const OnboardingProfile &profile, std::uint32_t now,
                       const char *&stage, const TerminalSessionOpening *terminal = nullptr);
    bool navigateForm(FormScreen &source, const SDL_Event &event, std::uint32_t now);
    std::unique_ptr<FormScreen> prepareStandaloneForm(const std::string &operation, const ContentSet &views,
                                                      std::uint32_t now);
    void publishStandaloneForm(std::unique_ptr<FormScreen> next);
    void openStandaloneForm(const std::string &operation, const ContentSet &views, std::uint32_t now);
    void consumeTerminal(std::uint32_t now);
    void consumeQuicksaves(std::uint32_t now);
    void showQuicksaveFailure(MessageBox &messages, const ContentSet &views, std::string_view action,
                              unsigned slot, Debug::ErrorReference reference, std::uint32_t now);
    void bindTerminalPublication(Desktop &desktop);
    void serviceAutosave(std::uint32_t now);
    void finishAutosave();
    void reportAutosaveFailure(std::uint32_t completed, Debug::ErrorReference reference);
    void serviceSaveNotices(std::uint32_t now);
    enum class SequenceExit { Return, Complete };
    void enterLoading(const ContentSet &content, std::uint32_t now, std::string_view operation);
    void leaveSequence(const LoadingSequence &sequence, SequenceExit exit, std::uint32_t now);
    void retireOnboarding();
    void enterLogin(std::uint32_t now);
    void prepareOpeningMenus(std::uint32_t now);
    PublicServerForm *publicForm(std::string_view operation) const;
    PublicServerForm *publicForm(PublicServerForm::Role role) const;
    std::unique_ptr<PublicServerForm> preparePublicForm(const std::string &operation, const ContentSet &views,
        std::uint32_t now, PublicServerForm::Role role = PublicServerForm::Role::Page);
    void enterPublicForm(const std::string &operation, const ContentSet &views, std::uint32_t now,
                         PublicServerForm::Role role = PublicServerForm::Role::Page);
    void consumePublicScreen(std::uint32_t now);
    bool selectPublicTransition(std::string_view event, std::string_view operation);
    std::string publicTransition(std::string_view event);
    void applyPublicRequest(PublicServerForm::Destination &request, std::uint32_t now);
    MessageBox &activeMessages();
    ButtonManager &activeButtons();
    SDL_Window *_window;
    SDL_Renderer *_renderer;
    CatalogLoginData *_shared;
    AudioOutput _audio;
    MenuMusic _music;
    std::unique_ptr<ClickSound> _click;
    EffectPlayback _sounds;
    AudioPreferences _audioPreferences;
    OptionsPreferences _optionsPreferences;
    bool _audioPreferencesReady = false;
    bool _loginPublished = false;
    std::optional<ScreenIdentity> _musicScreen;
    std::unique_ptr<ScriptProgram> _musicRequestView;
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
    bool _autosaveCompleted = false;
    std::optional<PreferenceUpdate> _pendingPreference;
    bool _preferenceNotice = false, _startupNotice = false, _retryPreference = false, _retryStartup = false;
    enum class AutosaveNoticeKind { Failed, Stopped };
    struct AutosaveNotice {
        AutosaveNoticeKind kind;
        Debug::ErrorReference reference;
    };
    std::optional<AutosaveNotice> _autosaveNotice;
    std::optional<Debug::ErrorReference> _exitSaveFailed;
    bool _saveFeedbackFailed = false;
    std::optional<SessionOpening> _opening;
    std::optional<SessionCompletion> _completion;
    std::unique_ptr<Desktop> _pendingDesktop, _desktop;
    TerminalScreen *terminal(TerminalScreen::Kind kind) const {
        return _terminal && _terminal->kind() == kind ? _terminal.get() : nullptr;
    }
    std::unique_ptr<TerminalScreen> _terminal, _pendingTerminal;
    struct TerminalRecovery {
        OnboardingProfile profile;
        std::uint32_t generation;
    };
    std::optional<TerminalRecovery> _terminalRecovery;
    bool _retryDesktop = false;
    std::optional<OnboardingProfile> _restoreProfile;
    std::unique_ptr<LoadingSequence> _boot;
    std::unique_ptr<LoadingSequenceView> _bootView;
    std::unique_ptr<ScriptProgram> _bootFlow;
    std::unique_ptr<const ContentSet> _loginViews;
    std::unique_ptr<LoginScreen> _login;
    std::map<std::string, std::unique_ptr<const ContentSet>, std::less<>> _menuViews;
    std::unique_ptr<FormScreen> _menu;
    PreferenceValues _preferenceDraft;
    enum class ExplanationResponse { Retry, Login };
    std::optional<ExplanationResponse> _explanationResponse;
    bool _gatewayPending = false;
    std::optional<AgentRegistration> _registrationDraft;
    std::optional<OnboardingProfile> _onboardingProfile;
    std::unique_ptr<LoadingSequence> _connection;
    std::unique_ptr<LoadingSequenceView> _connectionView;
    std::unique_ptr<ScriptProgram> _connectionFlow;
    std::unique_ptr<LoadingSequence> _loading;
    std::unique_ptr<LoadingSequenceView> _loadingView;
    ViewCanvas::Images _menuImages;
    std::unique_ptr<PublicServerForm> _publicScreen;
    std::unique_ptr<ScriptProgram> _publicTransition;
    std::unique_ptr<ScriptProgram> _inputView;
    std::unique_ptr<ScriptProgram> _updateView, _screenUpdateView;
    std::unique_ptr<ScriptProgram> _wakeView;
    std::unique_ptr<ScriptProgram> _workerWakeView;
    std::unique_ptr<ScriptProgram> _saveWakeView;
    std::unique_ptr<ScriptProgram> _redrawView, _inputRedrawView;
    std::optional<CaretTiming> _caretTiming;
    std::optional<std::int64_t> _caretElapsed;
    std::uint32_t _caretSample = 0, _caretDelay = 0;
    bool _caretVisible = true, _caretRedraw = false;
    std::optional<ScreenIdentity> _plannedScreen, _plannedScreenUpdate;
    ScreenUpdateOrder _screenUpdateOrder = ScreenUpdateOrder::Advance;
    std::vector<UpdatePhase> _updateOrder{recoveryUpdateOrder.begin(), recoveryUpdateOrder.end()};
    ScreenOrder _foregroundOrder = recoveryScreenOrder;
    bool _close = false, _failed = false;
};
} // namespace HackerElite
