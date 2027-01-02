// SPDX-License-Identifier: GPL-3.0-or-later

#include "app/frontend.h"
#include "app/game_entry.h"
#include "app/view_arguments.h"
#include "app/view_audio.h"
#include "debug/error_report.h"
#include "debug/log.h"
#include "engine/event_pump.h"
#include "profiles/onboarding_identity.h"
#include "game/session_creation.h"
#include "game/terminal_session.h"
#include "game/plot.h"
#include "game/company_world.h"
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdio>
#include <limits>
#include <span>
#include <sstream>
#include <stdexcept>
#include <type_traits>
#include <utility>

namespace HackerElite {
namespace {
constexpr std::string_view connectionFlowView = "hacker-elite:gateway-connection-flow";
constexpr std::string_view bootFlowView = "hacker-elite:gateway-boot-flow";
constexpr std::array functionKeyRanges{
    std::pair{SDLK_F1, SDLK_F12}, std::pair{SDLK_F13, SDLK_F24},
};

bool interactiveEvent(const SDL_Event &event) {
    switch (event.type) {
    case SDL_EVENT_KEY_DOWN:
    case SDL_EVENT_KEY_UP:
    case SDL_EVENT_TEXT_EDITING:
    case SDL_EVENT_TEXT_INPUT:
    case SDL_EVENT_MOUSE_MOTION:
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
    case SDL_EVENT_MOUSE_BUTTON_UP:
    case SDL_EVENT_MOUSE_WHEEL:
    case SDL_EVENT_WINDOW_MOUSE_ENTER:
    case SDL_EVENT_WINDOW_MOUSE_LEAVE:
    case SDL_EVENT_WINDOW_FOCUS_GAINED:
    case SDL_EVENT_WINDOW_FOCUS_LOST:
        return true;
    default:
        return false;
    }
}

struct FrontendPolicy {
    std::string_view target;
    std::string_view entry;
};
constexpr FrontendPolicy inputPolicy{"hacker-elite:frontend-input", "handle"};
constexpr FrontendPolicy updatePolicy{"hacker-elite:frontend-update", "update"};
constexpr FrontendPolicy screenUpdatePolicy{"hacker-elite:frontend-screen-update", "update"};
constexpr FrontendPolicy wakePolicy{"hacker-elite:frontend-wake", "wake"};
constexpr FrontendPolicy caretPolicy{"hacker-elite:frontend-caret", "interval"};
constexpr FrontendPolicy caretPhasePolicy{"hacker-elite:frontend-caret-phase", "sample"};
constexpr FrontendPolicy workerWakePolicy{"hacker-elite:frontend-worker-wake", "wake"};
constexpr FrontendPolicy saveWakePolicy{"hacker-elite:frontend-save-wake", "wake"};
constexpr FrontendPolicy redrawPolicy{"hacker-elite:frontend-redraw", "redraw"};
constexpr FrontendPolicy inputRedrawPolicy{"hacker-elite:frontend-input-redraw", "redraw"};
constexpr FrontendPolicy musicRequestPolicy{"hacker-elite:frontend-music-request", "request"};
constexpr int serviceDelay = 16;

std::unique_ptr<ScriptProgram> activatePolicy(const ContentSet &content, FrontendPolicy policy) {
    auto view = content.activateView(policy.target);
    const std::array<std::string, 1> exports{std::string(policy.entry)};
    view->requireExports(exports);
    return view;
}

int evaluatePollWake(ScriptProgram &view) {
    return ViewArguments::number(view.invoke("wake"), 1, std::numeric_limits<int>::max());
}

std::pair<int, int> selectCaretIntervals(const ContentSet &content) {
    auto view = activatePolicy(content, caretPolicy);
    const auto interval = [&](bool visible) {
        const std::array<ScriptValue, 1> args{visible};
        return ViewArguments::number(view->invoke(caretPolicy.entry, args), 1, 60000);
    };
    return {interval(true), interval(false)};
}

int sampleCaret(ScriptProgram &view, std::int64_t elapsed, std::pair<int, int> intervals) {
    const std::array<ScriptValue, 3> args{elapsed, std::int64_t(intervals.first), std::int64_t(intervals.second)};
    const auto sample = ViewArguments::number(view.invoke(caretPhasePolicy.entry, args), -60000, 60000);
    if (!sample) throw std::runtime_error("Caret phase must request a positive wait");
    return sample;
}

std::optional<PlaySound> selectPressCue(const ContentSet &content) {
    std::optional<PlaySound> cue;
    const auto view = content.activateView("hacker-elite:frontend-press-feedback", {ViewAudio::cue("cue", cue)});
    if (!std::holds_alternative<std::monostate>(view->invoke("configure", {})))
        throw std::runtime_error("Press feedback configuration must return nil");
    return cue;
}

std::string sequenceDecision(const ContentSet &content, std::unique_ptr<ScriptProgram> &program,
                             std::string_view target, std::string_view entry, std::span<const ScriptValue> args) {
    try {
        if (!program) program = content.activateView(target);
        return std::get<std::string>(program->invoke(entry, args));
    } catch (...) {
        program.reset();
        throw;
    }
}

struct SessionDestination {
    enum Kind { Boot, Desktop, Stay } kind;
    std::string operation{};
};

std::optional<std::string> selectedOperation(std::string_view choice, std::string_view action,
                                             std::string_view legacy) {
    if (choice == action) return std::string(legacy);
    if (!choice.starts_with(action) || choice.size() <= action.size() + 1 || choice[action.size()] != ':')
        return {};
    return std::string(choice.substr(action.size() + 1));
}

SessionDestination selectSessionDestination(const ContentSet &content, bool bootComplete, bool resuming, bool retrying) {
    const auto rule = content.activateView("hacker-elite:session-destination");
    const std::array<ScriptValue, 3> args{bootComplete, resuming, retrying};
    const auto choice = std::get<std::string>(rule->invoke("handle", args));
    if (choice == "stay") return {SessionDestination::Stay};
    if (choice == "desktop" && bootComplete) return {SessionDestination::Desktop};
    if (!bootComplete) {
        if (auto operation = selectedOperation(choice, "boot", "gateway.startup"))
            return {SessionDestination::Boot, std::move(*operation)};
    }
    throw std::runtime_error("Invalid destination for prepared session");
}

enum class SessionExit { Save, CaptureDraftAndSave };

SessionExit selectSessionExit(const ContentSet &content, bool hasDesktop) {
    const auto view = content.activateView("hacker-elite:session-exit");
    const std::array<ScriptValue, 1> facts{hasDesktop};
    const auto plan = std::get<std::string>(view->invoke("handle", facts));
    if (plan == "save") return SessionExit::Save;
    if (plan == "capture-draft-and-save" && hasDesktop) return SessionExit::CaptureDraftAndSave;
    throw std::runtime_error("Invalid session exit plan");
}

enum class TerminalDestination { Report, RecoverableReport, Stay };

TerminalDestination selectTerminalDestination(const ContentSet &content, bool mayRecover, bool retrying) {
    const auto rule = content.activateView("hacker-elite:terminal-session-destination");
    const std::array<ScriptValue, 2> args{mayRecover, retrying};
    const auto choice = std::get<std::string>(rule->invoke("handle", args));
    if (choice == "stay") return TerminalDestination::Stay;
    if (choice == "report") return TerminalDestination::Report;
    if (choice == "recoverable-report" && mayRecover) return TerminalDestination::RecoverableReport;
    throw std::runtime_error("Invalid destination for saved terminal session");
}

FontSet::PointSizes selectLoginFontSizes(const ContentSet &content, unsigned preset) {
    using enum ScriptKind;
    std::optional<FontSet::PointSizes> sizes;
    bool selecting = false;
    auto view = content.activateView("hacker-elite:login-font-preset", {
        {"points", {Integer, Integer, Integer}, Nil, [&](auto args) -> ScriptValue {
            if (!selecting || sizes) throw std::runtime_error("Expected one Login font size declaration");
            const auto points = [](const ScriptValue &value) {
                return static_cast<unsigned>(ViewArguments::number(value, 1, 256));
            };
            sizes.emplace(FontSet::PointSizes{points(args[0]), points(args[1]), points(args[2])});
            return {};
        }},
    });
    const std::array<ScriptValue, 1> args{std::int64_t(preset)};
    selecting = true;
    if (!std::holds_alternative<std::monostate>(view->invoke("select", args)) || !sizes)
        throw std::runtime_error("Invalid Login font preset");
    return *sizes;
}

std::vector<SDL_Point> resolutionPresets(const ContentSet &content, WindowResolution current) {
    using enum ScriptKind;
    std::vector<SDL_Point> presets;
    auto policy = content.activateView("hacker-elite:options-resolutions", {
        {"preset", {Integer, Integer}, Nil, [&](auto args) -> ScriptValue {
            const int width = ViewArguments::number(args[0], 1, WindowResolution::maximum);
            const int height = ViewArguments::number(args[1], 1, WindowResolution::maximum);
            if (presets.size() == 32 || std::ranges::any_of(presets, [&](SDL_Point size) {
                    return size.x == width && size.y == height;
                }))
                throw std::runtime_error("Duplicate or excessive window presets");
            presets.push_back({width, height});
            return {};
        }},
    });
    if (!std::holds_alternative<std::monostate>(policy->invoke("compose")) || presets.empty())
        throw std::runtime_error("Expected a window preset list");
    if (std::ranges::none_of(presets, [&](SDL_Point size) { return size.x == current.width && size.y == current.height; }))
        presets.push_back({current.width, current.height});
    return presets;
}

std::vector<ScriptValue> preferenceSnapshot(const PreferenceValues &values, std::span<const SDL_Point> presets) {
    const auto &options = values.options;
    const auto resolution = std::ranges::find_if(presets, [&](SDL_Point size) {
        return size.x == options.resolution.width && size.y == options.resolution.height;
    });
    if (resolution == presets.end()) throw std::logic_error("Current resolution is missing from Options");
    return {std::int64_t(resolution - presets.begin()), std::int64_t(options.fontSize), options.buttonAnimation,
            values.audio.musicEnabled, options.soundEnabled, std::int64_t(presets.size())};
}

unsigned preset(const std::string &value, unsigned count) {
    for (unsigned i = 0; i < count; ++i)
        if (value == std::to_string(i)) return i;
    throw std::runtime_error("Unsupported preference preset");
}

bool flag(const std::string &value) {
    if (value == "true") return true;
    if (value == "false") return false;
    throw std::runtime_error("Invalid preference flag");
}

void stagePreference(PreferenceValues &draft, const ViewCommand &command, std::span<const SDL_Point> presets) {
    const auto &[name, value] = command;
    if (name == "resolution") {
        const auto size = presets[preset(value, presets.size())];
        draft.options.resolution = {size.x, size.y};
    } else if (name == "font-size") draft.options.fontSize = preset(value, fontPresetCount);
    else if (name == "button-animation") draft.options.buttonAnimation = flag(value);
    else if (name == "music-enabled") draft.audio.musicEnabled = flag(value);
    else if (name == "sound-enabled") draft.options.soundEnabled = flag(value);
    else throw std::runtime_error("Unknown preference command");
}

const Resources &frontendResources(const CatalogLoginData &shared) {
    if (!shared.resources)
        throw std::invalid_argument("Live frontend requires resources");
    return *shared.resources;
}
bool sameCheckpoint(const OnboardingProfile &left, const OnboardingProfile &right) {
    return left.registration == right.registration && left.gateway == right.gateway && left.stage == right.stage
        && left.identity && right.identity && left.identity->sameSavedGameplay(*right.identity);
}
std::string_view scriptFailureCode(ScriptFailure failure) {
    switch (failure) {
    case ScriptFailure::Runtime: return "runtime";
    case ScriptFailure::Instructions: return "instruction-limit";
    case ScriptFailure::Heap: return "heap-limit";
    case ScriptFailure::HostCalls: return "host-call-limit";
    case ScriptFailure::Cancelled: return "cancelled";
    }
    return "runtime";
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
        report.code = "session.script-" + std::string(scriptFailureCode(error.reason));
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

std::string selectOpeningFeedback(const ContentSet &content, std::string_view source, std::string_view phase,
                                  const std::exception_ptr &cause) {
    constexpr std::string_view target = "hacker-elite:session-opening-feedback";
    if (!content.views().contains(target)) return "session_failed";
    std::string_view storage, record, script;
    bool cleanup = false;
    try {
        if (cause) std::rethrow_exception(cause);
    } catch (const SessionStorageError &error) {
        storage = sessionStorageCode(error.code());
        if (error.record) record = sessionRecordCode(*error.record);
        cleanup = bool(error.cleanup);
    } catch (const ScriptError &error) {
        script = scriptFailureCode(error.reason);
    } catch (...) {
    }
    try {
        const std::array<ScriptValue, 6> facts{std::string(source), std::string(phase), std::string(storage),
                                              std::string(record), std::string(script), cleanup};
        const auto view = content.activateView(target);
        auto reason = std::get<std::string>(view->invoke("handle", facts));
        constexpr std::array<std::string_view, 11> reasons{"session_failed", "no_storage", "read_resources",
            "prepare_content", "prepare_desktop", "prepare_boot", "destination_failed", "cleanup_failed",
            "session_state", "session_changed", "content_limit"};
        if (std::ranges::find(reasons, reason) == reasons.end())
            throw std::runtime_error("Invalid session opening feedback");
        return reason;
    } catch (...) {
        reportSessionFailure("Session opening feedback", "select failure reason", std::current_exception());
        return "session_failed";
    }
}

struct SaveNotice {
    std::string source;
    Debug::ErrorReference reference;
    CatalogSelection title, body;
};

SaveNotice selectSaveNotice(const ContentSet &content, std::string_view locale, std::string_view target,
                            std::span<const ScriptValue> facts, const auto &referenceFor) {
    using enum ScriptKind;
    std::optional<SaveNotice> selected;
    auto view = content.activateView(target, {
        {"notice", {String, String, String}, Nil, [&](auto args) -> ScriptValue {
            if (selected) throw std::runtime_error("Save feedback already selected a notice");
            const auto &source = ViewArguments::string(args[0]);
            const auto reference = referenceFor(source);
            if (!reference) throw std::runtime_error("Save feedback must select a pending notice");
            selected.emplace(SaveNotice{source, *reference,
                content.viewText(target, locale, ViewArguments::string(args[1])),
                content.viewText(target, locale, ViewArguments::string(args[2]))});
            return {};
        }},
    });
    if (!std::holds_alternative<std::monostate>(view->invoke("handle", facts)) || !selected)
        throw std::runtime_error("Save feedback must declare a notice and return nil");
    return std::move(*selected);
}
}
Frontend::Frontend(SDL_Window &window, SDL_Renderer &renderer, CatalogLoginData &shared, std::uint32_t now,
                   AutosaveWriter autosaveWriter, OpeningRandom openingRandom)
    : _window(&window), _renderer(&renderer), _shared(&shared),
      _music(*shared.content, frontendResources(shared), _audio),
      _sounds(frontendResources(shared), _audio),
      _writeAutosave(std::move(autosaveWriter)),
      _openingRandom(std::move(openingRandom)),
      _login(std::make_unique<LoginScreen>(window, renderer, shared, now)) {
    try {
        _foregroundOrder = selectForegroundOrder(*shared.content);
    } catch (const std::exception &) {
        _failed = true;
        std::fputs("Hacker Elite: Frontend foreground policy failed; using native recovery order\n", stderr);
    }
    chooseStartup(now);
    try {
        _inputView = activatePolicy(*shared.content, inputPolicy);
    } catch (const std::exception &) {
        reportInputFailure();
    }
    try {
        _updateView = activatePolicy(*shared.content, updatePolicy);
    } catch (const std::exception &) {
        reportUpdateFailure(now);
    }
    try {
        _screenUpdateView = activatePolicy(*shared.content, screenUpdatePolicy);
    } catch (const std::exception &) {
        reportScreenUpdateFailure(now);
    }
    try {
        _wakeView = activatePolicy(*shared.content, wakePolicy);
    } catch (const std::exception &) {
        reportWakeFailure();
    }
    try {
        _workerWakeView = activatePolicy(*shared.content, workerWakePolicy);
    } catch (const std::exception &) {
        reportPollWakeFailure(_workerWakeView, "worker");
    }
    try {
        _saveWakeView = activatePolicy(*shared.content, saveWakePolicy);
    } catch (const std::exception &) {
        reportPollWakeFailure(_saveWakeView, "save");
    }
    try {
        _redrawView = activatePolicy(*shared.content, redrawPolicy);
    } catch (const std::exception &) {
        reportRedrawFailure(RedrawRequest::Timeout);
    }
    try {
        _inputRedrawView = activatePolicy(*shared.content, inputRedrawPolicy);
    } catch (const std::exception &) {
        reportRedrawFailure(RedrawRequest::Input);
    }
    try {
        _musicRequestView = activatePolicy(*shared.content, musicRequestPolicy);
    } catch (const std::exception &) {
        reportMusicRequestFailure();
    }
    try {
        if (auto cue = selectPressCue(*shared.content))
            _click = std::make_unique<ClickSound>(frontendResources(shared), _audio, std::move(*cue));
    } catch (const std::exception &) {
        _failed = true;
        std::fputs("Hacker Elite: Press feedback policy failed; feedback disabled\n", stderr);
    }
    if (_click && _click->availability() == ClickAvailability::Unavailable)
        std::fputs("Hacker Elite: Click sound unavailable; feedback disabled\n", stderr);
    try {
        _caretTiming = selectCaretTiming(*shared.content);
        updateCaret(now);
    } catch (const std::exception &) {
        reportCaretFailure();
    }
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
void Frontend::reportMusicRequestFailure() {
    _musicRequestView.reset();
    _failed = true;
    std::fputs("Hacker Elite: Frontend music request policy failed\n", stderr);
}

std::optional<Frontend::Screen> Frontend::pendingMusicScreen() const {
    if (!_musicRequestView) return {};
    const auto screen = activeScreen();
    if (screen == Screen::Login && !_loginPublished) return {};
    if (_musicScreen && _musicScreen->matches(screen, screenOperation(screen))) return {};
    return screen;
}

void Frontend::serviceMusic() {
    if (!_audioPreferencesReady) return;
    if (const auto screen = pendingMusicScreen()) {
        bool request = false;
        try {
            ScreenIdentity current{*screen, std::string(screenOperation(*screen))};
            const std::array<ScriptValue, 4> args{
                std::string(_musicScreen ? screenName(_musicScreen->category) : "startup"),
                std::string(screenName(current.category)),
                _musicScreen ? _musicScreen->operation : std::string{},
                current.operation,
            };
            request = std::get<bool>(_musicRequestView->invoke(musicRequestPolicy.entry, args));
            _musicScreen = std::move(current);
        } catch (const std::exception &) {
            reportMusicRequestFailure();
        }
        if (request) _music.request();
    }
    _audio.update();
    _music.update();
}
void Frontend::chooseStartup(std::uint32_t now) {
    PreferenceValues settings;
    try {
        if (_shared->preferences)
            settings = _shared->preferences->values();
        auto fonts = prepareLoginFonts(*_shared->content, settings.options.fontSize, now);
        if (settings.options.resolution != _optionsPreferences.resolution) {
            const auto [width, height] = settings.options.resolution;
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
    if (!_shared->preferences) {
        _loginPublished = true;
        return;
    }
    try {
        Engine::Input startup;
        if (settings.firstTime.has_value()) {
            startup = {"saved", *settings.firstTime ? "first-time" : "returning"};
        } else {
            if (!_shared->profiles)
                throw std::runtime_error("Startup requires an active profile directory");
            const auto listing = _shared->profiles->list();
            if (listing.error)
                throw std::runtime_error("Startup roster scan failed");
            startup = {"roster", listing.entries.empty() ? "empty" : "populated"};
        }
        const auto &content = *_shared->content;
        const auto destination = GameEntry::handle(content, "startup", startup, false);
        if (destination.empty() || destination.size() > 128 || destination.find('\0') != std::string::npos)
            throw std::runtime_error("Invalid startup operation");

        const auto policy = content.activateView("hacker-elite:startup-screen-adapter");
        const std::array<ScriptValue, 1> facts{destination};
        const auto adapter = std::get<std::string>(policy->invoke("handle", facts));
        if (adapter == "loading") {
            enterLoading(content, now, destination);
        } else if (adapter == "login") {
            _loginPublished = true;
            persistPreference(StartupTransition::ReturnToLogin);
        } else if (adapter == "form") {
            Engine::Input publication{"published-form", destination};
            publishStandaloneForm(prepareStandaloneForm(destination, content, now));
            persistPreference(std::move(publication));
            servicePreferences(now);
        } else {
            throw std::runtime_error("Unknown startup screen adapter");
        }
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
const ContentSet &Frontend::menuViews(std::string_view operation) const {
    const auto accepted = _menuViews.find(operation);
    return accepted == _menuViews.end() || !accepted->second ? *_shared->content : *accepted->second;
}

std::unique_ptr<const ContentSet> Frontend::prepareDevelopmentViews() const {
    auto candidate = std::make_unique<const ContentSet>(ContentSet::load(_shared->developmentPacks, &_shared->data));
    if (candidate->sha256() != _shared->content->sha256())
        throw std::runtime_error("Gameplay changed. Relaunch and restore a checkpoint.");
    return candidate;
}

void Frontend::showReloadFailure(MessageBox &messages, std::uint32_t now) const {
    const auto &catalogs = _shared->content->catalogs();
    messages.showError(catalogs.lookup(_shared->locale, "hacker-elite:ui.action.failed.title"),
                       catalogs.lookup(_shared->locale, "hacker-elite:desktop.reload.failed"), now);
}

const ContentSet &Frontend::loginViews() const {
    return _loginViews ? *_loginViews : *_shared->content;
}

void Frontend::reloadLogin(std::uint32_t now) {
    if (_login->controls.messages.visible() || _login->input.composing() || _login->roster.animating())
        return;
    try {
        auto candidate = prepareDevelopmentViews();
        {
            auto probe = activatePolicy(*candidate, inputPolicy);
            for (const bool interactive : {false, true})
                evaluateInputRoute(*probe, InputKind::Event, Screen::Login, {}, false, interactive);
            for (const auto &[first, last] : functionKeyRanges) {
                for (auto code = first; code <= last; ++code) {
                    for (const bool repeated : {false, true}) {
                        const auto route = evaluateInputRoute(*probe, InputKind::FunctionKey, Screen::Login,
                                                              SDL_GetKeyName(code), repeated);
                        if (route == InputRoute::Close)
                            probe = activatePolicy(*candidate, inputPolicy);
                    }
                }
            }
            evaluateInputRoute(*probe, InputKind::CloseRequest, Screen::Login);
        }
        const auto foreground = selectForegroundOrder(*candidate);
        validateLoginTiming(*candidate, now);
        auto input = activatePolicy(*candidate, inputPolicy);
        auto update = activatePolicy(*candidate, updatePolicy);
        auto screenPlan = activatePolicy(*candidate, screenUpdatePolicy);
        auto wake = activatePolicy(*candidate, wakePolicy);
        auto workerWake = activatePolicy(*candidate, workerWakePolicy);
        auto saveWake = activatePolicy(*candidate, saveWakePolicy);
        auto redraw = activatePolicy(*candidate, redrawPolicy);
        auto inputRedraw = activatePolicy(*candidate, inputRedrawPolicy);
        auto caretTiming = selectCaretTiming(*candidate);
        auto musicRequest = activatePolicy(*candidate, musicRequestPolicy);
        auto cue = selectPressCue(*candidate);
        const bool keepSample = cue && _click && cue->resource == _click->resource();
        auto next = std::make_unique<LoginScreen>(*_window, *_renderer, *_shared, *_shared->assets, *candidate, now);
        next->prepareReplacement(*_login);
        std::unique_ptr<ClickSound> click;
        try {
            if (cue && !keepSample) {
                click = std::make_unique<ClickSound>(frontendResources(*_shared), _audio, std::move(*cue));
                if (click->availability() != ClickAvailability::Ready)
                    throw std::runtime_error("Replacement click sound unavailable");
            }
        } catch (...) {
            _login->input.handoffFocus(next->input);
            throw;
        }
        if (keepSample) _click->setGain(cue->gain);
        else _click = std::move(click);
        _login = std::move(next);
        _inputView = std::move(input);
        _updateView = std::move(update);
        _screenUpdateView = std::move(screenPlan);
        _wakeView = std::move(wake);
        _workerWakeView = std::move(workerWake);
        _saveWakeView = std::move(saveWake);
        _redrawView = std::move(redraw);
        _inputRedrawView = std::move(inputRedraw);
        _caretTiming = std::move(caretTiming);
        _caretElapsed.reset();
        updateCaret(now);
        _musicRequestView = std::move(musicRequest);
        _foregroundOrder = foreground;
        _plannedScreen.reset();
        _plannedScreenUpdate.reset();
        _loginViews = std::move(candidate);
    } catch (const std::exception &) {
        showReloadFailure(_login->controls.messages, now);
    }
}

bool Frontend::developmentInput(FormScreen &screen, const SDL_Event &event, std::uint32_t now) {
    if (_shared->developmentPacks.empty()) return false;
    const auto action = screen.reloadInput.input(event, SDL_GetWindowID(_window));
    if (action == ViewReload::Action::Discard) return true;
    if (action != ViewReload::Action::Reload || screen.messages.visible()) return false;
    try {
        auto &accepted = _menuViews[std::string(screen.form.operation())];
        auto candidate = prepareDevelopmentViews();
        if (&screen == options()) {
            auto next = prepareOptions(*candidate, screen.form.model().start);
            next->form.update(now);
            next->reloadInput = screen.reloadInput;
            next->reloadInput.published();
            _menu = std::move(next);
        } else {
            screen.reload(*candidate, now);
            screen.reloadInput.published();
        }
        accepted = std::move(candidate);
    } catch (const std::exception &) {
        showReloadFailure(screen.messages, now);
    }
    return true;
}

std::unique_ptr<FormScreen> Frontend::prepareMenu(ViewForm::Model model, const ContentSet &views) {
    model.requireControls = true;
    return std::make_unique<FormScreen>(*_renderer, *_shared, views, std::move(model), Rgb{0, 0, 0});
}

void Frontend::enterOptions(std::uint32_t now) {
    try {
        _preferenceDraft = {{}, _audioPreferences, _optionsPreferences};
        _menu = prepareOptions(menuViews(settingsOperation), now);
    } catch (const std::exception &error) {
        HE_DEBUG(1, Debug::Component::Ui, "Options could not open: %s", error.what());
        _login->controls.messages.showError(
            _shared->content->catalogs().lookup(_shared->locale, "hacker-elite:ui.action.failed.title"),
            _shared->content->catalogs().lookup(_shared->locale, "hacker-elite:options.open-failed"), now);
    }
}
std::unique_ptr<FormScreen> Frontend::prepareOptions(const ContentSet &views, std::uint32_t now) {
    (void)selectLoginFontSizes(views, _preferenceDraft.options.fontSize);
    auto presets = resolutionPresets(views, _preferenceDraft.options.resolution);
    ViewForm::Model model{settingsOperation, "", preferenceSnapshot(_preferenceDraft, presets), {}, now};
    model.points = std::move(presets);
    return prepareMenu(std::move(model), views);
}
Frontend::LoginFontChange Frontend::prepareLoginFonts(const ContentSet &views, unsigned preset, std::uint32_t now) {
    const auto sizes = selectLoginFontSizes(views, preset);
    if (sizes == _shared->assets->fonts.pointSizes())
        return {};
    auto assets = std::make_unique<LoginAssets>(*_shared->assets, sizes);
    auto login = std::make_unique<LoginScreen>(*_window, *_renderer, *_shared, *assets, loginViews(), now);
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
void Frontend::consumeOptions(const SDL_Event &event, std::uint32_t now) {
    int previousWidth = 0, previousHeight = 0;
    bool resized = false, saved = false;
    try {
        _menu->event(event);
        const auto command = _menu->takeCommand();
        if (!command) return;
        if (command->name == "cancel" && command->argument.empty()) {
            _menu.reset();
            return;
        }
        auto settings = _preferenceDraft;
        if (command->name != "apply" || !command->argument.empty()) {
            const auto &presets = _menu->form.model().points;
            stagePreference(settings, *command, presets);
            _menu->form.recompose(preferenceSnapshot(settings, presets), now);
            _preferenceDraft = settings;
            return;
        }
        if (!_shared->preferences)
            throw std::runtime_error("Application preferences directory is unavailable");
        auto fonts = prepareLoginFonts(_menu->form.content(), settings.options.fontSize, now);
        if (!SDL_GetWindowSize(_window, &previousWidth, &previousHeight))
            throw std::runtime_error(SDL_GetError());
        const auto [width, height] = settings.options.resolution;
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
        _menu.reset();
        publishLoginFonts(std::move(fonts));
        applyAudioPreferences(settings.audio);
        serviceMusic();
    } catch (const std::exception &error) {
        if (resized && !saved && !SDL_SetWindowSize(_window, previousWidth, previousHeight))
            HE_DEBUG(1, Debug::Component::Graphics, "Could not restore the previous window size: %s", SDL_GetError());
        HE_DEBUG(1, Debug::Component::Ui, "Options could not apply: %s", error.what());
        auto &messages = saved ? _login->controls.messages : _menu->messages;
        messages.showError(
            _shared->content->catalogs().lookup(_shared->locale, "hacker-elite:ui.action.failed.title"),
            _shared->content->catalogs().lookup(_shared->locale, saved ? "hacker-elite:options.audio-failed" :
                "hacker-elite:options.apply-failed"), now);
    }
}
void Frontend::persistPreference(StartupTransition transition) {
    static constexpr std::array events{
        "new-user", "login", "resume", "gateway-connected", "gateway-booted", "logoff"
    };
    persistPreference({"published", events.at(static_cast<std::size_t>(transition))});
}

void Frontend::persistPreference(Engine::Input publication) {
    if (!_shared->preferences)
        return;
    _startupNotice = false;
    _retryStartup = false;
    _pendingPreference = PreferenceUpdate{std::move(publication), {}};
    _retryPreference = false;
    retryPreference();
}
void Frontend::retryPreference() {
    if (!_pendingPreference) return;
    try {
        auto &update = *_pendingPreference;
        if (!update.value.has_value()) {
            const auto flag = GameEntry::handle(*_shared->content, "startup", update.publication, false);
            if (flag == "first-time" || flag == "returning")
                update.value = flag == "first-time";
            else if (flag != "keep" || update.publication.kind != "published-form")
                throw std::runtime_error("Invalid first-time preference");
        }
        if (update.value.has_value()) {
            const auto result = _shared->preferences->setFirstTime(*update.value);
            if (result.cleanup)
                std::fputs("Hacker Elite: Preferences saved; staging cleanup needs attention\n", stderr);
        }
        _pendingPreference.reset();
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
                _shared->content->catalogs().lookup(_shared->locale, "hacker-elite:ui.action.failed.title"),
                _shared->content->catalogs().lookup(_shared->locale, "hacker-elite:preferences.startup.failed"),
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
            _shared->content->catalogs().lookup(_shared->locale, "hacker-elite:ui.action.failed.title"),
            _shared->content->catalogs().lookup(_shared->locale, "hacker-elite:preferences.update.failed"), now,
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

void Frontend::enterLoading(const ContentSet &content, std::uint32_t now, std::string_view operation) {
    auto next = std::make_unique<LoadingSequence>(
        _shared->data, content, _shared->locale, _shared->assets->fonts, _shared->localized, now, operation,
        ScriptCancellation{}, _shared->resources.get(), _shared->resourceVariant);
    if (next->takeError())
        throw std::runtime_error("Initial loading start failed");
    auto view = std::make_unique<LoadingSequenceView>(*_renderer, _shared->assets->fonts, _shared->assets->theme,
                                                      next.get());
    finishAutosave();
    retireOnboarding();
    _login.reset();
    _loading = std::move(next);
    _loadingView = std::move(view);
    HE_DEBUG(1, Debug::Component::Ui, "Frontend entered view=loading");
    persistPreference(StartupTransition::NewUser);
    servicePreferences(now);
}
void Frontend::retireOnboarding() {
    _pendingDesktop.reset();
    _completion.reset();
    _retryDesktop = false;
    _bootView.reset();
    _boot.reset();
    _bootFlow.reset();
    _opening.reset();
    _restoreProfile.reset();
    _session.reset();
    _autosaveNotice.reset();
    _exitSaveFailed.reset();
    _connectionView.reset();
    _connection.reset();
    _connectionFlow.reset();
    _explanationResponse.reset();
    _publicTransition.reset();
    _gatewayPending = false;
    _registrationDraft.reset();
    _onboardingProfile.reset();
    _loadingView.reset();
    _loading.reset();
}

void Frontend::leaveSequence(const LoadingSequence &sequence, SequenceExit exit, std::uint32_t now) {
    try {
        const auto action = exit == SequenceExit::Return ? "return" : "complete";
        const auto &content = sequence.content();
        const auto target = GameEntry::handle(content, sequence.operation(), {"sequence", action}, false);
        if (target == "login") {
            enterLogin(now);
            return;
        }
        if (PublicServerForm::acceptsPage(sequence.operation(), target)) {
            const auto &views = &content == _shared->content.get() ? menuViews(target) : content;
            enterPublicForm(target, views, now);
            return;
        }
        if (&sequence != _loading.get() || target.starts_with(PublicServerForm::pagePrefix))
            throw std::runtime_error("Invalid loading destination");

        auto next = prepareStandaloneForm(target, content, now);
        finishAutosave();
        retireOnboarding();
        publishStandaloneForm(std::move(next));
    } catch (const std::exception &) {
        _failed = true;
        std::fputs("Hacker Elite: Loading destination rejected\n", stderr);
        const auto &catalogs = _shared->content->catalogs();
        activeMessages().showError(catalogs.lookup(_shared->locale, "hacker-elite:ui.action.failed.title"),
                                   catalogs.lookup(_shared->locale, "hacker-elite:ui.action.failed.body"), now);
    }
}

void Frontend::enterLogin(std::uint32_t now) {
    try {
        finishAutosave();
        auto next = std::make_unique<LoginScreen>(*_window, *_renderer, *_shared, *_shared->assets, loginViews(), now);
        _menu.reset();
        _terminal.reset();
        _terminalRecovery.reset();
        _pendingTerminal.reset();
        retireOnboarding();
        _publicScreen.reset();
        _menuViews.clear();
        _menuImages = {};
        _login = std::move(next);
        _loginPublished = true;
        HE_DEBUG(1, Debug::Component::Ui, "Frontend entered view=login");
        persistPreference(StartupTransition::ReturnToLogin);
        servicePreferences(now);
    } catch (const std::exception &) {
        _failed = true;
        std::fputs("Hacker Elite: Return to login could not initialize its selected providers\n", stderr);
        activeMessages().showError(_shared->content->catalogs().lookup(_shared->locale, "hacker-elite:ui.action.failed.title"),
            _shared->content->catalogs().lookup(_shared->locale, "hacker-elite:ui.action.failed.body"), now);
    }
}
void Frontend::prepareOpeningMenus(std::uint32_t now) {
    if (_opening || !_shared->sessions || !_shared->onboarding || !_shared->resources) return;
    try {
        if (!supportsOpeningBeforeGatewaySelection(*_shared->content)) return;
        _opening.emplace(prepareUnregisteredOpening(*_shared->sessions, *_shared->content,
            _shared->defconMap, _openingRandom(), frontendResources(*_shared).reader(), now));
    } catch (...) {
        // The connected checkpoint owns startup error reporting and retry.
        HE_DEBUG(2, Debug::Component::World, "Opening world preparation deferred to connection");
    }
}
PublicServerForm *Frontend::publicForm(std::string_view operation) const {
    return _publicScreen && _publicScreen->form.operation() == operation ? _publicScreen.get() : nullptr;
}

PublicServerForm *Frontend::publicForm(PublicServerForm::Role role) const {
    return _publicScreen && _publicScreen->role() == role ? _publicScreen.get() : nullptr;
}

PublicServerForm *Frontend::about() const { return publicForm(PublicServerForm::about); }
PublicServerForm *Frontend::publicMenu() const { return publicForm(PublicServerForm::menu); }
PublicServerForm *Frontend::membership() const { return publicForm(PublicServerForm::membership); }

std::unique_ptr<PublicServerForm> Frontend::preparePublicForm(const std::string &operation, const ContentSet &views,
                                                            std::uint32_t now, PublicServerForm::Role role) {
    return std::make_unique<PublicServerForm>(*_renderer, *_shared, views, now, PublicServerPageHost{},
        operation, role == PublicServerForm::Role::Page && operation == PublicServerForm::menu ? &_menuImages : nullptr,
        nullptr, role);
}

void Frontend::enterPublicForm(const std::string &operation, const ContentSet &views, std::uint32_t now,
                               PublicServerForm::Role role) {
    try {
        if (_menu && !PublicServerForm::acceptsPage({}, operation))
            throw std::runtime_error("Invalid public server entry destination");
        auto next = preparePublicForm(operation, views, now, role);
        if (_loading || _connection || _boot || _menu) {
            next->draw();
            finishAutosave();
            retireOnboarding();
            prepareOpeningMenus(now);
            _menu.reset();
        }
        _publicScreen = std::move(next);
        HE_DEBUG(1, Debug::Component::Ui, "Frontend entered view=%s", operation.c_str());
    } catch (const std::exception &) {
        _failed = true;
        std::fprintf(stderr, "Hacker Elite: Could not prepare %s\n", operation.c_str());
        const auto &catalogs = _shared->content->catalogs();
        activeMessages().showError(catalogs.lookup(_shared->locale, "hacker-elite:ui.action.failed.title"),
                                   catalogs.lookup(_shared->locale, "hacker-elite:ui.action.failed.body"), now);
    }
}
ButtonManager &Frontend::activeButtons() {
    using enum Screen;
    switch (activeScreen()) {
    case Menu: return _menu->buttons;
    case Terminal: return _terminal->buttons;
    case Desktop: return _desktop->buttons();
    case Boot: return _boot->buttons;
    case Connection: return _connection->buttons;
    case Login: return _login->controls.buttons;
    case Loading: return _loading->buttons;
    case Public: return _publicScreen->buttons;
    }
    throw std::logic_error("Unknown frontend screen");
}

MessageBox &Frontend::activeMessages() {
    using enum Screen;
    switch (activeScreen()) {
    case Menu: return _menu->messages;
    case Terminal: return _terminal->messages;
    case Desktop: return _desktop->messages();
    case Boot: return _boot->messages;
    case Connection: return _connection->messages;
    case Login: return _login->controls.messages;
    case Loading: return _loading->messages;
    case Public: return _publicScreen->messages;
    }
    throw std::logic_error("Unknown frontend screen");
}

std::string Frontend::publicTransition(std::string_view event) {
    try {
        if (!_publicTransition)
            _publicTransition = _shared->content->activateView("hacker-elite:public-onboarding");
        const std::array<ScriptValue, 4> args{
            std::string(event), _gatewayPending, _publicScreen->messages.visible(), _onboardingProfile.has_value(),
        };
        return std::get<std::string>(_publicTransition->invoke("handle", args));
    } catch (...) {
        _publicTransition.reset();
        throw;
    }
}

bool Frontend::selectPublicTransition(std::string_view event, std::string_view operation) {
    const auto decision = publicTransition(event);
    if (decision == "stay") return false;
    if (decision == operation) return true;
    throw std::runtime_error("Invalid public onboarding operation");
}

void Frontend::applyPublicRequest(PublicServerForm::Destination &request, std::uint32_t now) {
    std::visit([&](auto &value) {
        using Request = std::remove_cvref_t<decltype(value)>;
        if constexpr (std::is_same_v<Request, PublicServerForm::Route>) {
            if (selectPublicTransition("page", "open-page"))
                enterPublicForm(value.operation, menuViews(value.operation), now, value.role);
        } else if constexpr (std::is_same_v<Request, PublicServerForm::Login>) {
            if (selectPublicTransition("login", "login")) enterLogin(now);
        } else if constexpr (std::is_same_v<Request, GatewaySelection>) {
            if (!selectPublicTransition("gateway-choice", "publish-gateway")) return;
            if (_onboardingProfile) throw std::logic_error("Gateway choice is already published");
            publishGateway(value, now);
        } else if constexpr (std::is_same_v<Request, PublicServerForm::Connect>) {
            if (selectPublicTransition("connect", "connect")) enterConnection(value.operation, now);
        } else {
            static_assert(std::is_same_v<Request, AgentRegistration>);
            if (selectPublicTransition("register", "stage-registration")) {
                _registrationDraft = std::move(value);
                _gatewayPending = true;
            }
        }
    }, request);
}

void Frontend::consumePublicScreen(std::uint32_t now) {
    try {
        if (const auto response = std::exchange(_explanationResponse, {})) {
            if (*response == ExplanationResponse::Retry) {
                if (selectPublicTransition("retry-explanation", "explain")) enterSelectedGateway(CheckpointEntry::Retry, now);
            } else if (selectPublicTransition("cancel-explanation", "login")) {
                enterLogin(now);
            }
            return;
        }

        auto request = _publicScreen->takeRequest(true, now, _registrationDraft.has_value());
        if (_publicScreen->takeError()) {
            _failed = true;
            std::fputs("Hacker Elite: Public server action failed\n", stderr);
        }
        if (!request && _publicScreen->messages.visible()) return;
        if (request) {
            const bool registration = std::holds_alternative<AgentRegistration>(*request);
            applyPublicRequest(*request, now);
            if (!registration) return;
        }
        if (_gatewayPending) {
            const auto decision = publicTransition("draft-ready");
            if (decision == "stay") return;
            const auto operation = selectedOperation(decision, "select-gateway", PublicServerForm::gateway);
            if (!operation) throw std::runtime_error("Invalid public onboarding operation");
            if (_publicScreen->messages.visible()) throw std::logic_error("Gateway transition requires a clear form");
            enterGateway(*operation, now);
        }
    } catch (const std::exception &) {
        _failed = true;
        std::fputs("Hacker Elite: Public onboarding transition failed\n", stderr);
        if (!_publicScreen || _publicScreen->messages.visible()) return;
        const auto &catalogs = _shared->content->catalogs();
        _publicScreen->messages.showError(catalogs.lookup(_shared->locale, "hacker-elite:ui.action.failed.title"),
                                         catalogs.lookup(_shared->locale, "hacker-elite:ui.action.failed.body"), now);
    }
}

void Frontend::enterGateway(const std::string &operation, std::uint32_t now) {
    try {
        if (!_registrationDraft) throw std::logic_error("Gateway selection requires an owned registration");
        auto next = preparePublicForm(operation, menuViews(operation), now, PublicServerForm::Role::GatewaySelection);
        prepareOpeningMenus(now);
        if (_opening)
            _opening->registerOpeningPlayer(*_registrationDraft, *_shared->content);
        _publicScreen = std::move(next);
        _gatewayPending = false;
        HE_DEBUG(1, Debug::Component::Ui, "Frontend entered view=gateway");
    } catch(const std::exception &) {
        _failed=true;std::fputs("Hacker Elite: Gateway map could not initialize\n",stderr);
        activeMessages().showError(_shared->content->catalogs().lookup(_shared->locale,"hacker-elite:ui.action.failed.title"),
            _shared->content->catalogs().lookup(_shared->locale,"hacker-elite:gateway.map.failed"),now);
    }
}
void Frontend::publishGateway(GatewaySelection choice, std::uint32_t now) {
    OnboardingWriteResult result{OnboardingWriteError::Io, {}, {}};
    if (_shared->onboarding && _registrationDraft) {
        try {
            auto identity = captureOnboardingIdentity(*_shared->content);
            std::optional<OnboardingProfile> prepared{OnboardingProfile{*_registrationDraft, choice,
                OnboardingProfile::Stage::GatewaySelected, std::move(identity)}};
            const auto point = _publicScreen->form.point(choice.index);
            result = _shared->onboarding->create(*prepared);
            if (result.succeeded()) {
                _onboardingProfile.swap(prepared);
                if (_opening && _opening->runningInMenus())
                    _opening->selectOpeningGateway(choice, {point.x, point.y});
            }
        } catch (const std::exception &) {
            std::fputs("Hacker Elite: Could not prepare the onboarding checkpoint\n", stderr);
        }
    }
    if (result.cleanup) std::fputs("Hacker Elite: Onboarding staging cleanup failed\n", stderr);
    if (result.succeeded()) {
        enterSelectedGateway(CheckpointEntry::Published, now);
        return;
    }
    const char *id = !_shared->onboarding ? "gateway.save.unavailable"
        : result.cleanup ? "gateway.save.cleanup"
        : result.error == OnboardingWriteError::Duplicate ? "gateway.save.duplicate" : "gateway.save.failed";
    try {
        _publicScreen->messages.showError(_shared->content->catalogs().lookup(_shared->locale,
            "hacker-elite:ui.action.failed.title"),
            _shared->content->catalogs().lookup(_shared->locale, std::string("hacker-elite:") + id), now);
    } catch (const std::exception &) {
        _failed=true;
        std::fputs("Hacker Elite: Could not display gateway storage feedback\n", stderr);
    }
}
Frontend::CheckpointDestination Frontend::selectCheckpointDestination(CheckpointEntry entry, OnboardingProfile::Stage stage,
                                                                      std::optional<ConnectionHandoff> handoff) const {
    constexpr std::array entries{"published", "retry", "resume"};
    const bool connected = stage == OnboardingProfile::Stage::GatewayConnected;
    std::vector<ScriptValue> args{
        std::string(entries.at(static_cast<std::size_t>(entry))), std::string(connected ? "connected" : "selected"),
    };
    if (handoff) args.emplace_back(std::string(*handoff == ConnectionHandoff::Complete ? "complete" : "retry"));
    const auto rule = _shared->content->activateView("hacker-elite:onboarding-destination");
    const auto choice = std::get<std::string>(rule->invoke("handle", args));
    if (!connected) {
        if (auto operation = selectedOperation(choice, "explanation", PublicServerForm::selected))
            return {CheckpointDestination::Explanation, std::move(*operation)};
        if (auto operation = selectedOperation(choice, "connection", "gateway.connect"))
            return {CheckpointDestination::Connection, std::move(*operation)};
    }
    if (entry == CheckpointEntry::Resume && connected) {
        if (choice == "session") return {CheckpointDestination::Session};
        if (handoff && choice == "stay") return {CheckpointDestination::Stay};
    }
    throw std::runtime_error("Invalid onboarding checkpoint destination");
}

Frontend::PreparedGatewayConnection Frontend::prepareGatewayConnection(const ContentSet &content,
    std::string_view operation, std::uint32_t now) {
    auto sequence = std::make_unique<LoadingSequence>(_shared->data, content, _shared->locale,
        _shared->assets->fonts, _shared->localized, now, operation, ScriptCancellation{},
        _shared->resources.get(), _shared->resourceVariant, LoadingSequenceKind::Gateway);
    if (sequence->takeError()) throw std::runtime_error("Gateway connection preparation failed");
    auto view = std::make_unique<LoadingSequenceView>(*_renderer, _shared->assets->fonts, _shared->assets->theme, sequence.get());
    return {std::move(sequence), std::move(view)};
}

void Frontend::publishGatewayConnection(PreparedGatewayConnection next) {
    _publicScreen.reset();
    _publicTransition.reset();
    _connection = std::move(next.sequence);
    _connectionView = std::move(next.view);
    HE_DEBUG(1, Debug::Component::Ui, "Frontend entered view=connection");
}

Frontend::SelectedGatewayScene Frontend::prepareSelectedGatewayScene(const CheckpointDestination &destination,
                                                                     std::uint32_t now) {
    if (destination.kind == CheckpointDestination::Explanation) {
        const auto &operation = destination.operation;
        return preparePublicForm(operation, menuViews(operation), now, PublicServerForm::Role::GatewayExplanation);
    }
    if (destination.kind == CheckpointDestination::Connection)
        return prepareGatewayConnection(*_shared->content, destination.operation, now);
    throw std::logic_error("Gateway selection requires a public onboarding scene");
}

bool Frontend::publishSelectedGatewayScene(SelectedGatewayScene next) {
    if (auto *form = std::get_if<std::unique_ptr<PublicServerForm>>(&next)) {
        _publicScreen = std::move(*form);
        HE_DEBUG(1, Debug::Component::Ui, "Frontend entered view=explanation");
        return false;
    }
    publishGatewayConnection(std::get<PreparedGatewayConnection>(std::move(next)));
    return true;
}

void Frontend::enterSelectedGateway(CheckpointEntry entry, std::uint32_t now) {
    const auto started = static_cast<std::uint32_t>(SDL_GetTicks());
    std::optional<SelectedGatewayScene> next;
    try {
        if (!_onboardingProfile || _onboardingProfile->stage != OnboardingProfile::Stage::GatewaySelected ||
            !_onboardingProfile->identity)
            throw std::logic_error("Gateway destination requires a published checkpoint");
        next = prepareSelectedGatewayScene(selectCheckpointDestination(entry, _onboardingProfile->stage), now);
    } catch (const std::exception &) {
        _failed = true;
        std::fputs("Hacker Elite: Gateway destination could not initialize\n", stderr);
        const auto &catalogs = _shared->content->catalogs();
        _publicScreen->messages.showYesNo(
            catalogs.lookup(_shared->locale, "hacker-elite:ui.action.failed.title"),
            catalogs.lookup(_shared->locale, "hacker-elite:gateway.explanation.failed"), now,
            [this] {
                _publicScreen->messages.close();
                _explanationResponse = ExplanationResponse::Retry;
            },
            [this] {
                _publicScreen->messages.close();
                _explanationResponse = ExplanationResponse::Login;
            });
        return;
    }
    if (publishSelectedGatewayScene(std::move(*next)))
        consumeConnection(now + static_cast<std::uint32_t>(SDL_GetTicks() - started));
}

void Frontend::enterConnection(std::string_view operation, std::uint32_t now) {
    const auto started = static_cast<std::uint32_t>(SDL_GetTicks());
    PreparedGatewayConnection next;
    try {
        if (!_onboardingProfile || _onboardingProfile->stage != OnboardingProfile::Stage::GatewaySelected)
            throw std::logic_error("Gateway connection requires a selected checkpoint");
        next = prepareGatewayConnection(_publicScreen->form.content(), operation, now);
    } catch (const std::exception &) {
        _failed = true;
        std::fputs("Hacker Elite: Gateway connection could not initialize\n", stderr);
        _publicScreen->messages.showError(_shared->content->catalogs().lookup(_shared->locale, "hacker-elite:ui.action.failed.title"),
            _shared->content->catalogs().lookup(_shared->locale, "hacker-elite:gateway.connection.failed"), now);
        return;
    }
    publishGatewayConnection(std::move(next));
    consumeConnection(now + static_cast<std::uint32_t>(SDL_GetTicks() - started));
}
void Frontend::consumeConnection(std::uint32_t now) {
    if (_connection->takeError()) {
        _failed = true;
        std::fputs("Hacker Elite: Gateway connection failed\n", stderr);
    }

    const bool returning = _connection->takeReturnRequest();
    if (!returning) serviceSounds(_connection->takeSoundCommands());

    std::string_view event = "return";
    if (!returning) {
        if (_connection->takeCompletionRequest()) event = "complete";
        else if (_connection->takeCompletionRetry()) event = "retry";
        else return;
    }

    const auto stage = _onboardingProfile ? std::optional{_onboardingProfile->stage} : std::nullopt;
    const bool selected = stage == OnboardingProfile::Stage::GatewaySelected;
    const bool connected = stage == OnboardingProfile::Stage::GatewayConnected;
    std::string action;
    try {
        std::string checkpoint = "missing";
        if (selected) checkpoint = "selected";
        if (connected) checkpoint = "connected";
        const std::array<ScriptValue, 2> args{std::string(event), std::move(checkpoint)};
        action = sequenceDecision(*_shared->content, _connectionFlow, connectionFlowView, "handle", args);
        const bool known = action == "stay" ||
            (returning && action == "return") ||
            (!returning && action == "publish" && selected) ||
            (!returning && action == "enter-session" && connected && event == "retry");
        if (!known) throw std::runtime_error("Invalid gateway connection operation");
    } catch (const std::exception &) {
        action.clear();
        _failed = true;
        std::fputs("Hacker Elite: Gateway connection operation rejected\n", stderr);
    }

    if (action == "return") {
        leaveSequence(*_connection, SequenceExit::Return, now);
    } else if (action == "publish") {
        publishConnection(now);
    } else if (action == "enter-session") {
        routeConnectedCheckpoint(ConnectionHandoff::Retry, now);
    } else if (returning && action.empty()) {
        const auto &catalogs = _shared->content->catalogs();
        _connection->messages.showError(catalogs.lookup(_shared->locale, "hacker-elite:ui.action.failed.title"),
                                        catalogs.lookup(_shared->locale, "hacker-elite:ui.action.failed.body"), now);
    } else if (!returning) {
        if (connected) _connection->reportStartupFailure("session_failed", now);
        else _connection->reportCompletionFailure("gateway_failed", now);
    }
}

void Frontend::publishConnection(std::uint32_t now) {
    const auto started = static_cast<std::uint32_t>(SDL_GetTicks());
    OnboardingWriteResult result{OnboardingWriteError::Io,{},{}};
    try {
        auto prepared=_onboardingProfile; prepared->stage=OnboardingProfile::Stage::GatewayConnected;
        if (_shared->onboarding) result=_shared->onboarding->complete(*_onboardingProfile);
        if (result.succeeded()) _onboardingProfile.swap(prepared);
    } catch (const std::exception &) { std::fputs("Hacker Elite: Could not prepare onboarding completion\n",stderr); }
    if (result.cleanup) std::fputs("Hacker Elite: Onboarding completion staging cleanup failed\n", stderr);
    if (result.succeeded()) {
        _connection->commitCompletion();
        routeConnectedCheckpoint(ConnectionHandoff::Complete, now + static_cast<std::uint32_t>(SDL_GetTicks() - started));
        return;
    }

    const bool mismatch = result.error == OnboardingWriteError::Mismatch || result.error == OnboardingWriteError::InvalidIdentity;
    std::string reason = "gateway_failed";
    try {
        const std::array<ScriptValue, 2> args{mismatch, static_cast<bool>(result.cleanup)};
        auto feedback = sequenceDecision(*_shared->content, _connectionFlow, connectionFlowView, "failure", args);
        if (feedback != "gateway_mismatch" && feedback != "cleanup_failed" && feedback != "gateway_failed")
            throw std::runtime_error("Invalid gateway connection failure reason");
        reason = std::move(feedback);
    } catch (const std::exception &) {
        _failed = true;
        std::fputs("Hacker Elite: Gateway connection failure feedback rejected\n", stderr);
    }
    _connection->reportCompletionFailure(reason, now);
}

void Frontend::routeConnectedCheckpoint(ConnectionHandoff handoff, std::uint32_t now) {
    CheckpointDestination destination{CheckpointDestination::Stay};
    try {
        if (!_onboardingProfile || _onboardingProfile->stage != OnboardingProfile::Stage::GatewayConnected)
            throw std::logic_error("Session handoff requires a connected checkpoint");
        destination = selectCheckpointDestination(CheckpointEntry::Resume, _onboardingProfile->stage, handoff);
    } catch (const std::exception &) {
        _failed = true;
        const auto reference = reportSessionFailure("Route connected checkpoint", "select destination", std::current_exception());
        _connection->reportStartupFailure("session_failed", now, Debug::errorReferenceText(reference));
        return;
    }
    if (destination.kind == CheckpointDestination::Session)
        enterSession(*_onboardingProfile, handoff == ConnectionHandoff::Retry, now);
    else
        _connection->reportStartupFailure("session_failed", now);
}

void Frontend::enterSession(const OnboardingProfile &profile, bool retrying, std::uint32_t now) {
    const auto started = static_cast<std::uint32_t>(SDL_GetTicks());
    std::string_view phase = "session";
    const char *stage = "collect pending save";
    std::exception_ptr cause;
    const auto showFailure = [&](std::uint32_t at, std::string_view reference = {}) {
        const auto reason = selectOpeningFeedback(*_shared->content, _login ? "login" : "gateway", phase, cause);
        if (_login) _login->loading.reportRestoreFailure(reason, at, reference);
        else _connection->reportStartupFailure(reason, at, reference);
    };
    try {
        finishAutosave();
        stage = "select session storage";
        if (!_shared->sessions) {
            phase = "storage";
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
                const auto &obituary = terminal->obituary();
                phase = "destination";
                stage = "select terminal destination";
                const auto destination = selectTerminalDestination(*_shared->content, !obituary.demo && !obituary.warez, retrying);
                if (destination == TerminalDestination::Stay) {
                    showFailure(now);
                    return;
                }
                phase = "session";
                stage = "prepare saved obituary view";
                std::optional<OnboardingProfile> preparedProfile{profile};
                auto report = std::make_unique<TerminalScreen>(*_renderer, *_shared,
                    TerminalScreen::Kind::SavedReport, TerminalScreen::report(*_shared, obituary, now));
                std::optional<TerminalRecovery> recovery;
                if (destination == TerminalDestination::RecoverableReport) {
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
                _bootView.reset(); _boot.reset(); _bootFlow.reset(); _opening.reset();
                _autosaveNotice.reset(); _exitSaveFailed.reset();
                _onboardingProfile.swap(preparedProfile); _restoreProfile.reset();
                _terminal = std::move(report);
                _terminalRecovery.swap(recovery);
                _login.reset(); _connectionView.reset(); _connection.reset(); _connectionFlow.reset();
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
                    phase = "resources";
                    if (!mask) mask = loadSessionMask(*_shared->content, frontendResources(*_shared), profile.gateway.defcon);
                    phase = "content";
                    return *mask;
                },
                [&](std::string_view key) {
                    phase = "resources";
                    auto bytes = frontendResources(*_shared).read(key);
                    phase = "content";
                    return bytes;
                }};
            const auto makeNew = [&](ScriptCancellation cancellation) {
                const auto map = worldSource.mask();
                return createOpeningSession(*_shared->content, profile, map, _openingRandom(),
                                            std::move(cancellation));
            };
            _opening.emplace(prepareLoadedSession(*_shared->sessions, *_shared->content, profile, std::move(stored), makeNew, {}, &worldSource,
                                            frontendResources(*_shared).reader()));
        }
        stage = "finish the opening menus";
        _opening->finishOpeningMenus(profile, *_shared->content);
        const auto destinationStarted = SDL_GetTicks();
        const bool resuming = _restoreProfile.has_value();
        phase = "destination";
        stage = "select session destination";
        const auto destination = selectSessionDestination(*_shared->content, _opening->state()->bootComplete, resuming, retrying);
        if (destination.kind == SessionDestination::Stay) {
            showFailure(now);
            return;
        }
        std::unique_ptr<Desktop> desktop;
        std::unique_ptr<LoadingSequence> boot;
        std::unique_ptr<LoadingSequenceView> view;
        stage = "prepare restored view";
        if (destination.kind == SessionDestination::Desktop) {
            phase = "desktop";
            desktop = prepareRestoredDesktop(*_opening, now);
        } else {
            phase = "boot";
            boot = std::make_unique<LoadingSequence>(_shared->data, *_shared->content, _shared->locale,
                _shared->assets->fonts, _shared->localized, now, destination.operation, ScriptCancellation{},
                _shared->resources.get(), _shared->resourceVariant, LoadingSequenceKind::Boot);
            if (boot->takeError())
                throw std::runtime_error("Boot could not initialize");
            view = std::make_unique<LoadingSequenceView>(*_renderer, _shared->assets->fonts, _shared->assets->theme, boot.get());
            view->draw(*boot);
        }
        HE_DEBUG(2, Debug::Component::Ui, "Login destination prepared elapsed-ms=%llu",
                 static_cast<unsigned long long>(SDL_GetTicks() - destinationStarted));
        // Preflight the destination before publication; the active screen still
        // owns presentation if preparation or the freshness recheck fails.
        phase = "session";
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
        _opening.reset();
        if (_restoreProfile) { _onboardingProfile.swap(_restoreProfile); _restoreProfile.reset(); }
        _login.reset();
        _connectionView.reset();
        _connection.reset();
        _connectionFlow.reset();
        persistPreference(resuming ? StartupTransition::Resume : StartupTransition::GatewayConnected);
        servicePreferences(entered);
        if (result.cleanup)
            std::fputs("Hacker Elite: Session published; staging cleanup needs attention\n", stderr);
        if (result.recovered)
            std::fputs("Hacker Elite: Recovered the valid session record\n", stderr);
        return;
    } catch (...) {
        cause = std::current_exception();
    }
    _failed = true;
    const auto reference = Debug::errorReferenceText(reportSessionFailure("Open session", stage, cause));
    const auto failedAt=now+static_cast<std::uint32_t>(SDL_GetTicks()-started);
    showFailure(failedAt, reference);
}
void Frontend::restoreProfile(OnboardingProfile profile, std::uint32_t now) {
    const auto started = static_cast<std::uint32_t>(SDL_GetTicks());
    std::optional<SelectedGatewayScene> next;
    try {
        const bool retrying = _restoreProfile && sameCheckpoint(*_restoreProfile, profile);
        if (!retrying) _opening.reset();
        _restoreProfile = std::move(profile);
        const auto destination = selectCheckpointDestination(CheckpointEntry::Resume, _restoreProfile->stage);
        if (destination.kind == CheckpointDestination::Session) {
            enterSession(*_restoreProfile, retrying, now);
            return;
        }
        next = prepareSelectedGatewayScene(destination, now);
        if (auto *form = std::get_if<std::unique_ptr<PublicServerForm>>(&*next))
            (*form)->draw();
        OnboardingProfile current;
        if (!_shared->onboarding || !_shared->onboarding->load(_restoreProfile->registration.name,current).succeeded()
            || !sameCheckpoint(*_restoreProfile, current)) throw std::runtime_error("Restored checkpoint changed during preparation");
    } catch (const std::exception &) {
        _failed = true;
        const auto reference = reportSessionFailure("Restore profile", "prepare restored view", std::current_exception());
        _login->loading.reportRestoreFailure("destination_failed",
            now + static_cast<std::uint32_t>(SDL_GetTicks() - started), Debug::errorReferenceText(reference));
        return;
    }
    _onboardingProfile.swap(_restoreProfile);
    _restoreProfile.reset();
    _login.reset();
    const auto openedConnection = publishSelectedGatewayScene(std::move(*next));
    persistPreference(StartupTransition::Resume);
    servicePreferences(now);
    if (openedConnection)
        consumeConnection(now + static_cast<std::uint32_t>(SDL_GetTicks() - started));
}

void Frontend::consumeBoot(std::uint32_t now) {
    if (_boot->takeError()) {
        _failed = true;
        std::fprintf(stderr, "Hacker Elite: Boot failed\n");
    }
    const bool returning = _boot->takeReturnRequest();
    std::string_view event = "return";
    if (!returning) {
        serviceSounds(_boot->takeSoundCommands());
        const bool retry = std::exchange(_retryDesktop, false);
        if (_boot->takeCompletionRequest()) event = "complete";
        else if (retry) event = "retry";
        else return;
    }

    std::string action;
    try {
        const std::array<ScriptValue, 1> args{std::string(event)};
        action = sequenceDecision(*_shared->content, _bootFlow, bootFlowView, "handle", args);
        if (action != "stay" && action != (returning ? "return" : "publish-desktop"))
            throw std::runtime_error("Invalid gateway boot operation");
    } catch (const std::exception &) {
        action.clear();
        _failed = true;
        std::fputs("Hacker Elite: Gateway boot operation rejected\n", stderr);
    }

    if (action == "return") {
        leaveSequence(*_boot, SequenceExit::Return, now);
        return;
    }
    if (returning) {
        if (action.empty()) {
            const auto &catalogs = _shared->content->catalogs();
            _boot->messages.showError(catalogs.lookup(_shared->locale, "hacker-elite:ui.action.failed.title"),
                                      catalogs.lookup(_shared->locale, "hacker-elite:ui.action.failed.body"), now);
        }
        return;
    }
    if (action == "publish-desktop") enterDesktop(now);
    else promptBootRetry(now);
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
        if (_autosaveNotice && _autosaveNotice->kind == AutosaveNoticeKind::Failed)
            _autosaveNotice.reset();
        const auto entered = now + static_cast<std::uint32_t>(SDL_GetTicks() - started);
        _pendingDesktop->start(entered);
        _desktop = std::move(_pendingDesktop);
        HE_DEBUG(1, Debug::Component::Ui, "Frontend entered view=desktop");
        _completion.reset();
        _retryDesktop = false;
        _bootView.reset();
        _boot.reset();
        _bootFlow.reset();
        persistPreference(StartupTransition::GatewayBooted);
        servicePreferences(now);
        if (result.cleanup)
            std::fputs("Hacker Elite: Boot completed; staging cleanup needs attention\n", stderr);
    } catch (const std::exception &why) {
        _failed = true;
        std::fprintf(stderr, "Hacker Elite: Desktop preparation/publication failed: %s\n", why.what());
        const auto failedAt = now + static_cast<std::uint32_t>(SDL_GetTicks() - started);
        promptBootRetry(failedAt);
    }
}

void Frontend::promptBootRetry(std::uint32_t now) {
    const auto &content = *_shared->content;
    const auto &catalogs = content.catalogs();
    const auto title = catalogs.lookup(_shared->locale, "hacker-elite:ui.action.failed.title");
    const auto show = [&](const CatalogSelection &body) {
        _boot->messages.showYesNo(title, body, now,
            [this] {
                _boot->messages.close();
                _retryDesktop = true;
            },
            [this] { _boot->messages.close(); });
    };
    try {
        const auto key = sequenceDecision(content, _bootFlow, bootFlowView, "retry_prompt", {});
        show(content.viewText(bootFlowView, _shared->locale, key));
        return;
    } catch (const std::exception &) {
        _failed = true;
        std::fputs("Hacker Elite: Gateway boot retry prompt rejected\n", stderr);
    }
    show(catalogs.lookup(_shared->locale, "hacker-elite:session.boot.desktop-failed"));
}

void Frontend::bindTerminalPublication(Desktop &desktop) {
    desktop.setTerminalPublication([this](Desktop::LiveEnding kind, const SessionState &after, std::uint32_t now,
                                          const Desktop::TerminalAcceptance &accept) {
        const auto started = static_cast<std::uint32_t>(SDL_GetTicks());
        const bool fatal = kind == Desktop::LiveEnding::Fatal;
        if (fatal && (!after.obituary || after.obituary->demo || after.obituary->warez))
            throw std::runtime_error("Ordinary terminal publication is unavailable");
        const auto *reason = fatal ? &after.obituary->reason : nullptr;
        const std::array<ScriptValue, 2> args{std::string(fatal ? "fatal" : "gateway-loss"),
                                              reason ? reason->key : std::string{}};
        const auto route = _shared->content->activateView("hacker-elite:live-ending-destination");
        auto operation = std::get<std::string>(route->invoke("handle", args));
        if (operation.empty() || operation.size() > 256)
            throw std::runtime_error("Invalid live ending destination");
        const bool showRecovery = TerminalScreen::showLiveRecovery(*_shared->content, operation, fatal);
        const bool released = fatal && revelationReleased(*_shared->content, after);
        auto model = TerminalScreen::liveEnding(*_shared, std::move(operation), reason, released, now);
        const auto screen = fatal ? TerminalScreen::Kind::FatalEnding : TerminalScreen::Kind::GatewayLoss;
        auto next = std::make_unique<TerminalScreen>(*_renderer, *_shared, screen, std::move(model));
        std::optional<TerminalRecovery> recovery;
        if (fatal) {
            recovery.emplace(TerminalRecovery{after.profile, 0});
            try {
                next->setLiveRecoverySlots(readQuicksaves(after.profile), showRecovery);
            } catch (...) {
                reportSessionFailure("Quicksaves", "prepare ending controls", std::current_exception());
            }
        }
        next->draw();
        finishAutosave();
        const auto result = accept();
        if (recovery) recovery->generation = _session.state()->generation;
        _terminalRecovery.swap(recovery);
        next->form.startTimers(now + static_cast<std::uint32_t>(SDL_GetTicks() - started));
        _pendingTerminal = std::move(next);
        if (result.cleanup) std::fputs("Hacker Elite: Ending saved; staging cleanup needs attention\n", stderr);
    });
}
std::unique_ptr<Desktop> Frontend::prepareRestoredDesktop(const SessionOpening &opening, std::uint32_t now) {
    const auto &state = *opening.state();
    auto desktop = std::make_unique<Desktop>(*_renderer, *_shared, _session, state, now, Desktop::restoredEntry(opening),
        [] { return static_cast<std::uint32_t>(SDL_GetTicks()); }, WorldUpdateExecution::Background);
    desktop->setButtonAnimations(_optionsPreferences.buttonAnimation);
    refreshQuicksaves(*desktop, state.profile);
    desktop->prepareRestoredHud(state.speed);
    bindTerminalPublication(*desktop);
    desktop->draw();
    return desktop;
}

void Frontend::refreshQuicksaves(Desktop &desktop, const OnboardingProfile &profile) {
    if (_shared->sessions) desktop.quicksaves().setSlots(readQuicksaves(profile));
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
            if (!mask) mask = loadSessionMask(*_shared->content, frontendResources(*_shared), profile.gateway.defcon);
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
        _terminal.reset();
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

bool Frontend::navigateForm(FormScreen &source, const SDL_Event &event, std::uint32_t now) {
    const auto destination = source.navigate(event, now);
    if (destination.empty()) return false;
    if (destination == "login") enterLogin(now);
    else if (&source == _menu.get() && destination.starts_with(PublicServerForm::pagePrefix))
        enterPublicForm(destination, source.form.content(), now);
    else openStandaloneForm(destination, source.form.content(), now);
    return true;
}

std::unique_ptr<FormScreen> Frontend::prepareStandaloneForm(const std::string &operation, const ContentSet &views,
                                                           std::uint32_t now) {
    if (operation.empty() || operation.size() > 128 || operation.find('\0') != std::string::npos)
        throw std::runtime_error("Invalid form operation");
    if (operation == "login" || operation == settingsOperation)
        throw std::runtime_error("The operation requires the native Login flow");
    ViewForm::Model model{operation, "", {}, {}, now};
    model.localNavigation = true;
    auto next = prepareMenu(std::move(model), views);
    next->draw();
    return next;
}

void Frontend::publishStandaloneForm(std::unique_ptr<FormScreen> next) {
    _menu = std::move(next);
    _login.reset();
    _terminal.reset();
    _terminalRecovery.reset();
    HE_DEBUG(1, Debug::Component::Ui, "Frontend entered view=%s", _menu->form.operation().data());
}

void Frontend::openStandaloneForm(const std::string &operation, const ContentSet &views, std::uint32_t now) {
    try {
        publishStandaloneForm(prepareStandaloneForm(operation, views, now));
    } catch (...) {
        reportSessionFailure("Standalone form", "prepare destination", std::current_exception());
        const auto &catalogs = _shared->content->catalogs();
        activeMessages().showError(catalogs.lookup(_shared->locale, "hacker-elite:ui.action.failed.title"),
                                   catalogs.lookup(_shared->locale, "hacker-elite:ui.action.failed.body"), now);
    }
}

void Frontend::consumeTerminal(std::uint32_t now) {
    const auto request = _terminal->takeQuicksaveRequest();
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
        const auto &views = _terminal ? _terminal->form.content() : *_shared->content;
        showQuicksaveFailure(activeMessages(), views, "recover", request->slot, reference, now);
    }
}

void Frontend::consumeQuicksaves(std::uint32_t now) {
    auto &bar = _desktop->quicksaves();
    const auto pressed = bar.takeRequest();
    auto request = bar.takeOperation();
    if ((!pressed && !request) || !_shared->sessions || !_session.state() || _session.state()->obituary)
        return;
    const unsigned slot = request ? request->slot : *pressed;
    const auto &profile = _session.state()->profile;
    const auto &storage = *_shared->sessions;
    const auto &content = *_shared->content;
    const char *stage = "inspect slot";
    std::string_view action = "inspect";
    try {
        if (!request) {
            const auto info = storage.quicksaves(profile).at(slot);
            stage = "prepare slot actions";
            bar.select(slot, info, now);
            request = bar.takeOperation();
            if (!request) return;
        }
        switch (request->operation) {
        case QuicksaveBar::Operation::Save: {
            action = "save";
            stage = "capture current agent state";
            const auto snapshot = _desktop->quicksaveSnapshot();
            stage = "prepare save confirmation";
            auto confirmation = bar.confirmation(slot, snapshot.date);
            stage = "write quicksave";
            const auto result = storage.saveQuicksave(slot, request->expected, snapshot, content);
            if (result.cleanup)
                std::fputs("Hacker Elite: Quicksave published; staging cleanup needs attention\n", stderr);
            stage = "show saved quicksave";
            refreshQuicksaves(*_desktop, profile);
            if (confirmation) confirmation->show(_desktop->messages(), now);
            return;
        }
        case QuicksaveBar::Operation::Delete:
            action = "delete";
            stage = "delete quicksave";
            storage.deleteQuicksave(slot, request->expected.value(), profile, content);
            stage = "refresh quicksave slots";
            refreshQuicksaves(*_desktop, profile);
            return;
        case QuicksaveBar::Operation::Load:
            action = "load";
            loadQuicksave({slot, request->expected.value()}, profile, now, stage);
            return;
        }
    } catch (...) {
        const auto reference = reportSessionFailure("Quicksave slot " + std::to_string(slot + 1), stage,
            std::current_exception(), 0, _session.state()->generation);
        showQuicksaveFailure(_desktop->messages(), bar.content(), action, slot, reference, now);
    }
}

void Frontend::showQuicksaveFailure(MessageBox &messages, const ContentSet &views, std::string_view action,
                                    unsigned slot, Debug::ErrorReference reference, std::uint32_t now) {
    constexpr std::string_view target = "hacker-elite:quicksave-feedback";
    const auto code = Debug::errorReferenceText(reference);
    const auto showCatalogNotice = [&](std::string_view title, std::string_view body) {
        const auto &catalogs = views.catalogs();
        messages.showDiagnostic(catalogs.lookup(_shared->locale, title), catalogs.lookup(_shared->locale, body), code, now);
    };
    try {
        if (!views.views().contains(target)) {
            showCatalogNotice("hacker-elite:quicksave.failed-title", "hacker-elite:quicksave.failed");
            return;
        }
        const std::array<ScriptValue, 2> facts{std::string(action), std::int64_t(slot) + 1};
        const auto notice = selectSaveNotice(views, _shared->locale, target, facts,
            [&](std::string_view source) -> std::optional<Debug::ErrorReference> {
                if (source == "quicksave") return reference;
                return {};
            });
        messages.showDiagnostic(notice.title, notice.body, code, now);
    } catch (...) {
        reportSessionFailure("Quicksave feedback", "prepare diagnostic", std::current_exception());
        showCatalogNotice("hacker-elite:ui.action.failed.title", "hacker-elite:ui.action.failed.body");
    }
}

void Frontend::consumeDesktop(std::uint32_t now) {
    if (_pendingTerminal) {
        _desktop.reset();
        _session.reset();
        _audio.stopEffects();
        _terminal = std::move(_pendingTerminal);
        _autosaveNotice.reset(); _exitSaveFailed.reset();
        _onboardingProfile.reset(); _registrationDraft.reset();
        HE_DEBUG(1, Debug::Component::Ui, "Frontend entered live ending");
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
        stage = "prepare logoff destination";
        const auto &views = loginViews();
        constexpr std::string_view policy = "hacker-elite:frontend-logoff-destination";
        const auto destination = views.views().contains(policy)
            ? std::get<std::string>(views.activateView(policy)->invoke("handle")) : "login";
        std::unique_ptr<LoginScreen> login;
        std::unique_ptr<FormScreen> form;
        if (destination == "login") {
            login = std::make_unique<LoginScreen>(*_window, *_renderer, *_shared, *_shared->assets, views, now);
            login->draw(0);
        } else {
            form = prepareStandaloneForm(destination, views, now);
        }
        stage = "capture desktop state";
        _desktop->storeState();
        stage = "save session";
        const auto result = _session.logoff(*_shared->sessions, *_shared->content);
        stage = "publish logoff destination";
        _desktop.reset();
        _autosaveNotice.reset();
        _exitSaveFailed.reset();
        _onboardingProfile.reset();
        _registrationDraft.reset();
        if (form) publishStandaloneForm(std::move(form));
        else _login = std::move(login);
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
        if (_autosave.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
            finishAutosave();
            _autosaveCompleted = true;
        }
        serviceSaveNotices(now);
        return;
    }
    bool due = false;
    try {
        due = _session.autosaveDue(now);
    } catch (const std::exception &) {
        _failed = true;
        const auto reference = reportSessionFailure("Autosave", "schedule next write", std::current_exception());
        _autosaveNotice = AutosaveNotice{AutosaveNoticeKind::Stopped, reference};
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
    _autosaveNotice = AutosaveNotice{AutosaveNoticeKind::Failed, reference};
}
void Frontend::serviceSaveNotices(std::uint32_t now) {
    if (_close || _saveFeedbackFailed || (!_exitSaveFailed && !_autosaveNotice) || (!_desktop && !_boot))
        return;
    auto &messages = activeMessages();
    if (messages.visible())
        return;

    constexpr std::string_view target = "hacker-elite:session-save-feedback";
    const auto &content = *_shared->content;
    try {
        std::string autosave;
        if (_autosaveNotice)
            autosave = _autosaveNotice->kind == AutosaveNoticeKind::Stopped ? "stopped" : "failed";
        const std::array<ScriptValue, 2> facts{bool(_exitSaveFailed), std::move(autosave)};
        const auto selected = selectSaveNotice(content, _shared->locale, target, facts,
            [&](std::string_view source) -> std::optional<Debug::ErrorReference> {
                if (source == "exit") return _exitSaveFailed;
                if (source == "autosave" && _autosaveNotice) return _autosaveNotice->reference;
                return {};
            });
        if (!messages.showDiagnostic(selected.title, selected.body, Debug::errorReferenceText(selected.reference), now))
            return;
        if (selected.source == "exit")
            _exitSaveFailed.reset();
        else
            _autosaveNotice.reset();
    } catch (const std::exception &) {
        _saveFeedbackFailed = true;
        reportSessionFailure("Save feedback", "prepare diagnostic", std::current_exception());
    }
}
void Frontend::requestClose(std::uint32_t now) {
    if (_close)
        return;
    const char *stage = "select session exit";
    try {
        std::optional<SessionExit> plan;
        if (_session.state()) plan = selectSessionExit(*_shared->content, bool(_desktop));

        stage = "collect pending save";
        finishAutosave();
        if (plan) {
            stage = "select session storage";
            if (!_shared->sessions)
                throw std::runtime_error("Exit requires session storage");
            if (*plan == SessionExit::CaptureDraftAndSave) {
                stage = "capture desktop state";
                _desktop->storeState();
            }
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
void Frontend::reportWakeFailure() {
    _wakeView.reset();
    _failed = true;
    std::fputs("Hacker Elite: Frontend wake policy failed; using native recovery timing\n", stderr);
}

void Frontend::reportPollWakeFailure(std::unique_ptr<ScriptProgram> &view, const char *source) {
    view.reset();
    _failed = true;
    std::fprintf(stderr, "Hacker Elite: Frontend %s wake policy failed; using native recovery timing\n", source);
}

int Frontend::pollWakeDelay(std::unique_ptr<ScriptProgram> &view, const char *source) {
    if (view) {
        try {
            return evaluatePollWake(*view);
        } catch (const std::exception &) {
            reportPollWakeFailure(view, source);
        }
    }
    return serviceDelay;
}

Frontend::WakeState Frontend::wakeState(std::uint32_t now, bool animation) {
    const bool openingClock = _opening && _opening->runningInMenus() && _opening->state()->speed;
    const bool music = _audioPreferencesReady && _music.needsService();
    const bool audio = _audioPreferencesReady && (music || pendingMusicScreen() || _audio.needsService());
    return {animation, openingClock, music, audio, autosavePending(),
            _session.autosaveRunning(), _desktop && _desktop->worldClockHeld(),
            _desktop && _desktop->worldWorkerPending(),
            _desktop ? _desktop->nextWakeDelay(now) : std::nullopt, caretWakeDelay(now)};
}

std::optional<int> Frontend::evaluateWake(ScriptProgram &view, Screen screen, std::uint32_t now,
                                           const WakeState &state) const {
    const std::array<ScriptValue, 12> args{
        std::int64_t(now), state.animation, state.openingClock, state.music, state.saving, state.autosave,
        state.worldHeld, std::int64_t(state.audio ? serviceDelay : 0),
        std::string(screenName(screen)), std::string(screenOperation(screen)),
        std::int64_t(state.remoteDelay.value_or(0)), std::int64_t(state.caretDelay.value_or(0)),
    };
    const auto request = view.invoke(wakePolicy.entry, args);
    if (!std::holds_alternative<std::monostate>(request))
        return ViewArguments::number(request, 1, std::numeric_limits<int>::max());
    if (!state.audio && !state.saving && !state.workerPending &&
        (state.animation || state.openingClock || state.autosave))
        throw std::runtime_error("Frontend wake policy omitted an active deadline");
    return {};
}

std::optional<int> Frontend::waitTimeout(std::uint32_t now) {
    const auto state = wakeState(now, animating() || (_desktop && _desktop->simulationRunning()));
    std::optional<int> timeout;
    if (_wakeView) {
        try {
            timeout = evaluateWake(*_wakeView, activeScreen(), now, state);
        } catch (const std::exception &) {
            reportWakeFailure();
        }
    }
    if (!_wakeView) {
        if (state.audio || state.animation || state.openingClock)
            timeout = serviceDelay;
        else if (state.autosave)
            timeout = static_cast<int>(1000 - now % 1000);
    }

    const auto offer = [&](int delay) {
        timeout = std::min(delay, timeout.value_or(delay));
    };
    if (state.audio) offer(serviceDelay);
    if (state.remoteDelay) offer(*state.remoteDelay);
    if (state.caretDelay) offer(*state.caretDelay);
    if (state.workerPending) offer(pollWakeDelay(_workerWakeView, "worker"));
    if (state.saving) offer(pollWakeDelay(_saveWakeView, "save"));
    return timeout;
}

Frontend::CaretTiming Frontend::selectCaretTiming(const ContentSet &content) {
    const auto intervals = selectCaretIntervals(content);
    auto view = activatePolicy(content, caretPhasePolicy);
    const auto firstSample = sampleCaret(*view, 0, intervals);
    return {std::move(view), intervals, firstSample};
}

void Frontend::reportCaretFailure() {
    _caretTiming.reset();
    _caretElapsed.reset();
    _failed = true;
    std::fputs("Hacker Elite: Caret policy failed; using native recovery timing\n", stderr);
}

std::optional<int> Frontend::caretWakeDelay(std::uint32_t now) {
    if (!_caretTiming || !TextInputOwner::caretActive(*_window, activeButtons())) return {};
    if (!_caretElapsed) return 1;
    const auto elapsed = now - _caretSample;
    return elapsed < _caretDelay ? static_cast<int>(_caretDelay - elapsed) : 1;
}

void Frontend::updateCaret(std::uint32_t now) {
    auto &buttons = activeButtons();
    if (!_caretTiming) {
        if (buttons.caretPhase().has_value()) {
            buttons.setCaretPhase(std::nullopt);
            _caretRedraw = true;
        }
        return;
    }
    if (!TextInputOwner::caretActive(*_window, buttons)) {
        _caretElapsed.reset();
        buttons.setCaretPhase(true);
        return;
    }

    const auto sinceSample = now - _caretSample;
    if (!_caretElapsed || sinceSample >= _caretDelay) {
        auto sample = _caretTiming->firstSample;
        if (_caretElapsed) {
            *_caretElapsed += sinceSample;
            try {
                sample = sampleCaret(*_caretTiming->view, *_caretElapsed, _caretTiming->intervals);
            } catch (const std::exception &) {
                reportCaretFailure();
                buttons.setCaretPhase(std::nullopt);
                _caretRedraw = true;
                return;
            }
        } else {
            _caretElapsed = 0;
        }
        _caretVisible = sample > 0;
        _caretSample = now;
        _caretDelay = static_cast<std::uint32_t>(_caretVisible ? sample : -sample);
    }
    if (buttons.caretPhase() != _caretVisible) _caretRedraw = true;
    buttons.setCaretPhase(_caretVisible);
}

void Frontend::reportRedrawFailure(RedrawRequest request) {
    const bool input = request == RedrawRequest::Input;
    (input ? _inputRedrawView : _redrawView).reset();
    _failed = true;
    std::fprintf(stderr, "Hacker Elite: Frontend %sredraw policy failed; using native recovery redraws\n",
                 input ? "input " : "");
}

bool Frontend::evaluateRedraw(ScriptProgram &view, Screen screen, bool animation, const Desktop::FrameActivity &activity,
                              bool savePending, bool saveCompleted) const {
    const std::array<ScriptValue, 10> args{
        std::string(screenName(screen)), animation, activity.live, activity.connected,
        activity.remoteOnDemand, activity.inspection, activity.taskWindows,
        std::string(screenOperation(screen)), savePending, saveCompleted,
    };
    return std::get<bool>(view.invoke(redrawPolicy.entry, args));
}

void Frontend::validateLoginTiming(const ContentSet &content, std::uint32_t now) {
    const auto update = activatePolicy(content, updatePolicy);
    evaluateUpdateOrder(*update, Screen::Login);
    evaluateScreenUpdate(*activatePolicy(content, screenUpdatePolicy), Screen::Login, false);
    const auto wake = activatePolicy(content, wakePolicy);
    for (const auto policy : {workerWakePolicy, saveWakePolicy})
        evaluatePollWake(*activatePolicy(content, policy));
    const auto redraw = activatePolicy(content, redrawPolicy);
    const auto inputRedraw = activatePolicy(content, inputRedrawPolicy);
    for (const bool animation : {false, true}) {
        evaluateWake(*wake, Screen::Login, now, wakeState(now, animation));
        evaluateRedraw(*redraw, Screen::Login, animation, {}, false, false);
        evaluateRedraw(*inputRedraw, Screen::Login, animation, {}, false, false);
    }
}

bool Frontend::redrawOnInput() {
    return selectRedraw(RedrawRequest::Input);
}

bool Frontend::redrawOnTimeout() {
    return selectRedraw(RedrawRequest::Timeout);
}

bool Frontend::selectRedraw(RedrawRequest request) {
    const bool input = request == RedrawRequest::Input;
    const bool savePending = autosavePending();
    const bool saveCompleted = request == RedrawRequest::SaveCompleted;
    const auto screen = activeScreen();
    const bool animation = animating();
    const auto activity = screen == Screen::Desktop ? _desktop->frameActivity() : Desktop::FrameActivity{};
    auto &view = input ? _inputRedrawView : _redrawView;
    if (view) {
        try {
            return evaluateRedraw(*view, screen, animation, activity, savePending, saveCompleted);
        } catch (const std::exception &) {
            reportRedrawFailure(request);
        }
    }

    if (input) return animation;
    if (savePending || saveCompleted) return true;
    if (screen != Screen::Desktop) return screen != Screen::Login || animation;
    return !activity.live || (activity.connected && !activity.remoteOnDemand) ||
           activity.inspection || activity.taskWindows || animation;
}

bool Frontend::takeRedrawRequest() {
    const bool pane = _desktop && _desktop->takeRedrawRequest();
    const bool saveCompleted = std::exchange(_autosaveCompleted, false);
    const bool save = saveCompleted && selectRedraw(RedrawRequest::SaveCompleted);
    const bool caret = std::exchange(_caretRedraw, false);
    return pane || save || caret;
}

std::string_view Frontend::screenName(Screen screen) {
    static constexpr std::array<std::string_view, 8> names{
        "terminal", "desktop", "boot", "menu", "login", "connection", "public", "loading",
    };
    return names[static_cast<std::size_t>(screen)];
}

Frontend::ScreenOrder Frontend::selectForegroundOrder(const ContentSet &content) {
    const auto view = content.activateView("hacker-elite:frontend-foreground");
    std::istringstream order(std::get<std::string>(view->invoke("order", {})));
    ScreenOrder candidate{};
    auto next = candidate.begin();
    for (std::string name; order >> name;) {
        const auto screen = std::ranges::find(recoveryScreenOrder, name, screenName);
        if (screen == recoveryScreenOrder.end() || next == candidate.end() ||
            std::ranges::find(candidate.begin(), next, *screen) != next)
            throw std::runtime_error("Invalid frontend foreground order");
        *next++ = *screen;
    }
    if (next != candidate.end()) throw std::runtime_error("Incomplete frontend foreground order");
    return candidate;
}

const void *Frontend::screenOwner(Screen screen) const {
    using enum Screen;
    switch (screen) {
    case Terminal: return _terminal.get();
    case Desktop: return _desktop.get();
    case Boot: return _boot.get();
    case Menu: return _menu.get();
    case Login: return _login.get();
    case Connection: return _connection.get();
    case Public: return _publicScreen.get();
    case Loading: return _loading.get();
    }
    return nullptr;
}

Frontend::Screen Frontend::activeScreen() const {
    const auto screen = std::ranges::find_if(_foregroundOrder, [this](Screen screen) { return screenOwner(screen); });
    if (screen != _foregroundOrder.end()) return *screen;
    throw std::logic_error("Frontend has no active screen");
}

std::string_view Frontend::screenOperation(Screen screen) const {
    using enum Screen;
    switch (screen) {
    case Terminal: return _terminal->form.operation();
    case Desktop: return {};
    case Boot: return _boot->operation();
    case Menu: return _menu->form.operation();
    case Login: return "login";
    case Connection: return _connection->operation();
    case Public: return _publicScreen->form.operation();
    case Loading: return _loading->operation();
    }
    throw std::logic_error("Unknown frontend screen");
}

void Frontend::reportInputFailure() {
    _inputView.reset();
    _failed = true;
    std::fputs("Hacker Elite: Frontend input policy failed; using native recovery routing\n", stderr);
}

Frontend::InputRoute Frontend::evaluateInputRoute(ScriptProgram &view, InputKind kind, Screen screen,
                                                  std::string_view key, bool repeated, bool interactive) const {
    using enum InputKind;
    using enum InputRoute;
    static constexpr std::array<std::string_view, 3> kinds{"event", "close-request", "function-key"};
    const auto owner = screenName(screen);
    const std::array<ScriptValue, 6> args{
        std::string(kinds[static_cast<std::size_t>(kind)]), std::string(owner),
        std::string(screenOperation(screen)), std::string(key), repeated, interactive,
    };
    const auto route = std::get<std::string>(view.invoke(inputPolicy.entry, args));
    if (route == "close" && (kind == CloseRequest || (kind == FunctionKey && !repeated))) return Close;
    if (kind != CloseRequest && route == "ignore") return Ignore;
    if (kind != CloseRequest && route == "deliver-quietly") return DeliverQuietly;
    if (kind != CloseRequest && route == owner) return Deliver;
    throw std::runtime_error("Invalid frontend input destination");
}

Frontend::InputRoute Frontend::selectInputRoute(InputKind kind, Screen screen, std::string_view key,
                                                bool repeated, bool interactive) {
    if (_inputView) {
        try {
            return evaluateInputRoute(*_inputView, kind, screen, key, repeated, interactive);
        } catch (const std::exception &) {
            reportInputFailure();
        }
    }
    return kind == InputKind::CloseRequest ? InputRoute::Close : InputRoute::Deliver;
}

bool Frontend::event(const SDL_Event &event, std::uint32_t now) {
    if (_close) return false;
    const auto window = SDL_GetWindowID(_window);
    const auto close = Engine::classifyCloseEvent(event, window);
    if (close == Engine::CloseEvent::OtherWindow) return false;
    const auto screen = activeScreen();
    if (screen == Screen::Login && !_shared->developmentPacks.empty() && ViewReload::isShortcut(event, window)) {
        reloadLogin(now);
        return true;
    }

    auto kind = InputKind::Event;
    std::string_view key;
    bool repeated = false;
    if (close == Engine::CloseEvent::Requested) {
        kind = InputKind::CloseRequest;
    } else if (event.type == SDL_EVENT_KEY_DOWN && event.key.windowID == window) {
        const auto code = event.key.key;
        if (std::ranges::any_of(functionKeyRanges, [code](const auto &range) {
                return code >= range.first && code <= range.second;
            })) {
            kind = InputKind::FunctionKey;
            key = SDL_GetKeyName(code);
            repeated = event.key.repeat;
        }
    }

    const auto route = selectInputRoute(kind, screen, key, repeated, interactiveEvent(event));
    if (route == InputRoute::Close) {
        requestClose(now);
        return !_close;
    }
    if (route == InputRoute::Ignore) return false;

    deliverInput(screen, event, now);
    return route == InputRoute::Deliver;
}

void Frontend::deliverInput(Screen screen, const SDL_Event &event, std::uint32_t now) {
    activeButtons().setPressFeedback([this] {
        if (!_close && _audioPreferencesReady && _click) _click->play();
    });
    switch (screen) {
    case Screen::Menu:
        if (developmentInput(*_menu, event, now)) return;
        if (options()) consumeOptions(event, now);
        else navigateForm(*_menu, event, now);
        break;
    case Screen::Terminal:
        if (developmentInput(*_terminal, event, now)) return;
        if (!navigateForm(*_terminal, event, now)) consumeTerminal(now);
        break;
    case Screen::Desktop:
        _desktop->event(event, now);
        consumeDesktop(now);
        break;
    case Screen::Boot:
        _boot->event(*_renderer, event);
        consumeBoot(now);
        break;
    case Screen::Connection:
        _connection->event(*_renderer, event);
        consumeConnection(now);
        break;
    case Screen::Public:
        if (developmentInput(*_publicScreen, event, now)) return;
        _publicScreen->event(event);
        consumePublicScreen(now);
        break;
    case Screen::Loading:
        _loading->event(*_renderer, event);
        if (_loading->takeReturnRequest()) leaveSequence(*_loading, SequenceExit::Return, now);
        break;
    case Screen::Login:
        if (!_shared->developmentPacks.empty() &&
            _login->reloadInput.discardRetiredRelease(event, SDL_GetWindowID(_window))) return;
        deliverLoginInput(event, now);
        break;
    }
}

void Frontend::deliverLoginInput(const SDL_Event &event, std::uint32_t now) {
    _login->event(event);
    if (_login->roster.takeError()) {
        _failed = true; std::fputs("Hacker Elite: Roster unavailable\n", stderr);
    }
    if (const auto result = _login->actions.takeRetirement(); result && !result->succeeded()) {
        _failed = true; std::fprintf(stderr, "Hacker Elite: Retirement storage failed (stage %u, error %d)\n", static_cast<unsigned>(result->stage), result->error.value());
    }
    if (_login->actions.takeError()) {
        _failed = true; std::fputs("Hacker Elite: Login action failed\n", stderr);
    }
    if (auto request = _login->actions.takeRequest()) {
        switch (request->destination) {
        case LoginDestination::Exit:
            requestClose(now);
            return;
        case LoginDestination::NewUser:
            try {
                const auto &content = loginViews();
                const auto policy = content.activateView("hacker-elite:login-new-user-loading");
                const auto operation = std::get<std::string>(policy->invoke("select"));
                enterLoading(content, now, operation);
            } catch (const std::exception &) {
                _failed = true;
                std::fputs("Hacker Elite: Initial loading could not initialize\n", stderr);
                showActionFailure(now);
            }
            return;
        case LoginDestination::Options:
            enterOptions(now);
            break;
        case LoginDestination::OpenForm:
            openStandaloneForm(request->operation, loginViews(), now);
            return;
        case LoginDestination::Load:
            try {
                _login->drawLoading();
                // The synchronous restore can replace Login before the outer frame loop presents.
                if (!SDL_RenderPresent(_renderer)) throw std::runtime_error(SDL_GetError());
                HE_DEBUG(1, Debug::Component::Ui, "Frontend presented view=profile-loading");
            } catch (const std::exception &why) {
                HE_DEBUG(1, Debug::Component::Ui, "Profile loading frame could not present: %s", why.what());
            }
            _login->loading.load(request->username, now);
            break;
        }
    }
    if (_login->loading.takeError()) {
        _failed = true; std::fputs("Hacker Elite: Load feedback failed\n", stderr);
    }
    if (!_close) {
        if (auto profile=_login->loading.takeRestoreRequest()) restoreProfile(std::move(*profile),now);
    }
    if (_desktop) serviceSounds(_desktop->takeSoundCommands());
}
void Frontend::reportUpdateFailure(std::uint32_t now) {
    _updateView.reset();
    _updateOrder.assign(recoveryUpdateOrder.begin(), recoveryUpdateOrder.end());
    _failed = true;
    std::fputs("Hacker Elite: Frontend update policy failed; using native recovery order\n", stderr);
    showActionFailure(now);
}

void Frontend::showActionFailure(std::uint32_t now) {
    try {
        auto &messages = activeMessages();
        if (!messages.visible()) {
            const auto &catalogs = _shared->content->catalogs();
            messages.showError(catalogs.lookup(_shared->locale, "hacker-elite:ui.action.failed.title"),
                               catalogs.lookup(_shared->locale, "hacker-elite:ui.action.failed.body"), now);
        }
    } catch (...) {
    }
}

std::vector<Frontend::UpdatePhase> Frontend::evaluateUpdateOrder(ScriptProgram &view, Screen screen) const {
    using enum UpdatePhase;
    static constexpr std::array<std::string_view, recoveryUpdateOrder.size()> names{
        "startup", "opening-clock", "session-clock", "screen", "music", "autosave", "preferences", "caret",
    };
    static constexpr std::array required{Startup, Screen, Music, Autosave, Preferences};
    const std::array<ScriptValue, 2> args{std::string(screenName(screen)), std::string(screenOperation(screen))};
    const auto result = std::get<std::string>(view.invoke(updatePolicy.entry, args));
    std::string_view remaining(result);
    std::array<bool, names.size()> used{};
    std::vector<UpdatePhase> candidate;
    candidate.reserve(names.size());
    const auto append = [&](UpdatePhase phase) {
        if (std::exchange(used[static_cast<std::size_t>(phase)], true))
            throw std::runtime_error("Duplicate frontend update phase");
        candidate.push_back(phase);
    };
    while (!remaining.empty()) {
        const auto separator = remaining.find(' ');
        const auto name = remaining.substr(0, separator);
        if (name == "clock") {
            append(OpeningClock);
            append(SessionClock);
        } else {
            const auto match = std::ranges::find(names, name);
            if (match == names.end()) throw std::runtime_error("Unknown frontend update phase");
            append(recoveryUpdateOrder[match - names.begin()]);
        }
        remaining = separator == remaining.npos ? std::string_view{} : remaining.substr(separator + 1);
    }
    if (!std::ranges::all_of(required, [&](UpdatePhase phase) { return used[static_cast<std::size_t>(phase)]; }))
        throw std::runtime_error("Missing frontend update phase");
    if (!used[static_cast<std::size_t>(Caret)]) candidate.push_back(Caret);
    return candidate;
}

void Frontend::selectUpdateOrder(Screen screen, std::uint32_t now) {
    if (!_updateView) return;
    const auto operation = screenOperation(screen);
    if (_plannedScreen && _plannedScreen->matches(screen, operation)) return;
    try {
        ScreenIdentity current{screen, std::string(operation)};
        _updateOrder = evaluateUpdateOrder(*_updateView, screen);
        _plannedScreen = std::move(current);
    } catch (const std::exception &) {
        reportUpdateFailure(now);
    }
}

bool Frontend::updateClock(UpdatePhase phase, std::uint32_t now) {
    try {
        if (phase == UpdatePhase::OpeningClock) {
            if (_opening) _opening->updateOpeningMenus(now);
        } else if (!_desktop || _desktop->canAdvanceSessionClock()) {
            _session.updateClock(now);
        }
        return true;
    } catch (const std::exception &why) {
        _failed = true;
        std::fprintf(stderr, "Hacker Elite: Session clock failed; time is stopped: %s\n", why.what());
        if (_desktop) _desktop->reportClockFailure(now);
        return false;
    }
}

Frontend::ScreenUpdate Frontend::screenUpdate(Screen screen) {
    using enum Screen;
    switch (screen) {
    case Terminal:
        return {[](Frontend &self, auto now) { self._terminal->update(now); }, &Frontend::consumeTerminal};
    case Desktop:
        return {[](Frontend &self, auto now) { self._desktop->update(now); }, &Frontend::consumeDesktop};
    case Boot:
        return {[](Frontend &self, auto now) { self._boot->update(now); }, &Frontend::consumeBoot};
    case Menu:
        return {[](Frontend &self, auto now) { self._menu->update(now); }};
    case Login:
        return {[](Frontend &self, auto now) { self._login->update(now); }};
    case Connection:
        return {[](Frontend &self, auto now) { self._connection->update(now); }, &Frontend::consumeConnection};
    case Public:
        return {[](Frontend &self, auto now) { self._publicScreen->update(now, self._optionsPreferences.buttonAnimation); },
                &Frontend::consumePublicScreen};
    case Loading:
        return {[](Frontend &self, auto now) { self._loading->update(now); }, &Frontend::consumeLoading};
    }
    throw std::logic_error("Unknown frontend screen");
}

void Frontend::consumeLoading(std::uint32_t now) {
    serviceSounds(_loading->takeSoundCommands());
    if (_loading->takeError()) {
        _failed = true;
        std::fputs("Hacker Elite: Initial loading failed\n", stderr);
    }
    if (_loading->takeCompletionRequest()) leaveSequence(*_loading, SequenceExit::Complete, now);
}

Frontend::ScreenUpdateOrder Frontend::evaluateScreenUpdate(ScriptProgram &view, Screen screen, bool hasTransition) const {
    using enum ScreenUpdateOrder;
    const std::array<ScriptValue, 3> args{
        std::string(screenName(screen)), std::string(screenOperation(screen)), hasTransition,
    };
    const auto plan = std::get<std::string>(view.invoke(screenUpdatePolicy.entry, args));
    if (!hasTransition && plan == "advance") return Advance;
    if (hasTransition && plan == "advance transition") return AdvanceThenTransition;
    if (hasTransition && plan == "transition advance") return TransitionThenAdvance;
    throw std::runtime_error("Invalid frontend screen update plan");
}

void Frontend::reportScreenUpdateFailure(std::uint32_t now) {
    _screenUpdateView.reset();
    _failed = true;
    std::fputs("Hacker Elite: Frontend screen update policy failed; using native recovery on the next update\n", stderr);
    showActionFailure(now);
}

void Frontend::updateScreen(std::uint32_t now) {
    using enum ScreenUpdateOrder;
    const auto screen = activeScreen();
    const auto *owner = screenOwner(screen);
    const auto update = screenUpdate(screen);
    auto order = update.transition ? AdvanceThenTransition : Advance;
    if (_screenUpdateView) {
        const auto operation = screenOperation(screen);
        if (!_plannedScreenUpdate || !_plannedScreenUpdate->matches(screen, operation)) {
            try {
                ScreenIdentity current{screen, std::string(operation)};
                _screenUpdateOrder = evaluateScreenUpdate(*_screenUpdateView, screen, bool(update.transition));
                _plannedScreenUpdate = std::move(current);
            } catch (const std::exception &) {
                reportScreenUpdateFailure(now);
                return;
            }
        }
        order = _screenUpdateOrder;
    }

    const auto stillActive = [&] {
        return !_close && activeScreen() == screen && screenOwner(screen) == owner;
    };
    if (order == TransitionThenAdvance) {
        (this->*update.transition)(now);
        if (stillActive()) update.advance(*this, now);
    } else {
        update.advance(*this, now);
        if (order == AdvanceThenTransition && stillActive()) (this->*update.transition)(now);
    }
}

void Frontend::update(std::uint32_t now) {
    if (_close) return;
    selectUpdateOrder(activeScreen(), now);
    bool clocksReady = true;
    for (const auto phase : _updateOrder) {
        if (_close) return;
        switch (phase) {
        case UpdatePhase::Startup:
            if (std::exchange(_retryStartup, false) && _login) chooseStartup(now);
            break;
        case UpdatePhase::OpeningClock:
        case UpdatePhase::SessionClock:
            if (clocksReady) clocksReady = updateClock(phase, now);
            break;
        case UpdatePhase::Screen:
            updateScreen(now);
            break;
        case UpdatePhase::Music:
            serviceMusic();
            break;
        case UpdatePhase::Autosave:
            serviceAutosave(now);
            break;
        case UpdatePhase::Preferences:
            servicePreferences(now);
            break;
        case UpdatePhase::Caret:
            updateCaret(now);
            break;
        }
    }
}
void Frontend::draw(std::int64_t unixSeconds) {
    using enum Screen;
    switch (activeScreen()) {
    case Menu: _menu->draw(); break;
    case Terminal: _terminal->draw(); break;
    case Desktop: _desktop->draw(); break;
    case Boot: _bootView->draw(*_boot); break;
    case Connection: _connectionView->draw(*_connection); break;
    case Login: _login->draw(unixSeconds); break;
    case Loading: _loadingView->draw(*_loading); break;
    case Public: _publicScreen->draw(); break;
    }
}

bool Frontend::animating() const {
    using enum Screen;
    switch (activeScreen()) {
    case Menu: return _menu->animating();
    case Terminal: return _terminal->animating();
    case Desktop: return _desktop->animating();
    case Boot: return _boot->animating();
    case Connection: return _connection->animating();
    case Login: return _login->animating();
    case Loading: return _loading->animating();
    case Public: return _publicScreen->animating();
    }
    throw std::logic_error("Unknown frontend screen");
}
} // namespace HackerElite
