// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/voice_analyser.h"
#include "game/game_session.h"
#include "game/voice_transfer.h"
#include "game/voice_waveform.h"
#include "i18n/utf8.h"
#include "resources/gateway_definitions.h"
#include "debug/log.h"
#include <algorithm>
#include <cmath>
#include <type_traits>

namespace HackerElite {
namespace {
constexpr std::array phases{"awaiting", "recording", "analysing", "ready", "playing", "download-start", "downloading", "stored"};

void require(bool value, const char *message) {
    if (!value) throw std::runtime_error(message);
}
std::unique_ptr<BehaviorInstance> activateAnalyserChoice(const ContentSet &content, const ScriptCancellation &token,
                                                        std::string_view target, const std::string &feature,
                                                        const std::vector<ScriptKind> &arguments) {
    using enum ScriptKind;
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    const auto choose = exports.find("choose");
    require(selected.requirements.contains(feature) && !selected.declaration.stateSchema &&
                exports.size() == 1 && choose != exports.end() &&
                choose->second.arguments == arguments && choose->second.result == String,
            "Invalid Voice Analyser choice contract");
    return content.activate(target, {}, token);
}

std::string_view phoneStageName(VoicePhoneObservation::Stage stage) {
    using enum VoicePhoneObservation::Stage;
    switch (stage) {
    case Other: return "other";
    case Speaking: return "speaking";
    case HungUp: return "hung-up";
    }
    throw std::logic_error("Unknown Voice Analyser phone stage");
}

FileBank *bank(SessionState &state, const std::optional<std::string> &address) {
    if (!address) return &state.gateway.files;
    const auto host = std::ranges::find(state.hosts, *address, &SessionHost::address);
    return host != state.hosts.end() && host->files ? &*host->files : nullptr;
}
std::optional<VoiceSample> sample(const SessionState &state, std::string_view address) {
    const auto *computer = state.findComputer(address);
    if (!computer || computer->security.type != 32) return {};
    return VoiceSample{computer->company, std::string(address)};
}
std::optional<std::int32_t> voice(const SessionState &state, std::string_view name) {
    if (!state.population) return {};
    const auto person = std::ranges::find(state.population->people, name, &SessionPerson::name);
    return person == state.population->people.end() ? std::nullopt : std::optional(person->voice);
}
std::string firstToken(std::string_view title) {
    constexpr std::string_view space = " \t\n\r\f\v";
    const auto first = title.find_first_not_of(space);
    if (first == title.npos) return {};
    const auto end = title.find_first_of(space, first);
    return std::string(title.substr(first, end == title.npos ? end : end - first));
}
FileData prepareRecording(const ContentSet &content, const ScriptCancellation &token, const VoiceSample &sample) {
    using enum ScriptKind;
    constexpr auto target = "hacker-elite:voice.analyser-file";
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    const auto compose = exports.find("compose");
    require(selected.requirements.contains("voice-analyser-file-v1") && !selected.declaration.stateSchema &&
                exports.size() == 1 && compose != exports.end() &&
                compose->second.arguments == std::vector{String, String} && compose->second.result == Nil,
            "Invalid Voice Analyser file contract");

    bool running = false;
    std::optional<FileData> file;
    const auto integer = [](const ScriptValue &value) {
        const auto number = std::get<std::int64_t>(value);
        require(number >= 0 && number <= INT32_MAX, "Voice Analyser file field is out of range");
        return static_cast<std::int32_t>(number);
    };
    try {
        auto rule = content.activate(target, {{
            "recording", {String, Integer, Integer, Integer, Integer, Number, Integer}, Nil,
            [&](auto args) -> ScriptValue {
                require(running && !file, "Expected one Voice Analyser file proposal");
                auto title = std::get<std::string>(args[0]);
                require(validUtf8(title) && title.find('\0') == title.npos, "Invalid Voice Analyser file title");
                if (title.size() > 63) {
                    std::size_t end = 63;
                    while ((static_cast<unsigned char>(title[end]) & 0xc0) == 0x80) --end;
                    title.resize(end);
                }
                const auto version = std::get<double>(args[5]);
                require(version >= 0 && version <= 1000, "Voice Analyser file version is out of range");
                file = FileData{std::move(title), integer(args[1]), integer(args[2]), integer(args[3]),
                                integer(args[4]), static_cast<float>(version), integer(args[6])};
                require(file->size > 0, "Voice Analyser file requires positive size");
                file->validate();
                return {};
            },
        }}, token);
        running = true;
        const std::array<ScriptValue, 2> args{sample.phone, sample.name};
        (void)rule->invoke("compose", args, token);
        require(file.has_value(), "Missing Voice Analyser file proposal");
        return std::move(*file);
    } catch (...) {
        throw std::runtime_error("Voice Analyser file composition failed: " + selected.provider);
    }
}
struct TargetCommit final : FileTaskTargetCommit {
    std::function<void()> operation;
    std::shared_ptr<FileBank> destination;
    TargetCommit(std::function<void()> f, std::shared_ptr<FileBank> bank)
        : operation(std::move(f)), destination(std::move(bank)) {}
    const FileBank *bankAfter() const noexcept override { return destination.get(); }
    void commit() override {
        require(bool(operation), "Consumed Voice Analyser target");
        auto f = std::move(operation);
        f();
    }
};
} // namespace
std::string_view voiceAnalyserPhaseName(VoiceAnalyserPhase phase) noexcept {
    return phases[static_cast<unsigned>(phase)];
}
class GameSession::VoiceAnalyserTask final : public Task {
  public:
    TaskWindowKind windowKind() const noexcept override { return TaskWindowKind::VoiceAnalyser; }
    std::string_view targetKind() const noexcept override { return "voice-analyser"; }
    FileTargetBinding fileTargetBinding() const noexcept override { return {FileTargetOutcome::VoiceAnalyser, &GameSession::prepareVoiceAnalyserTarget}; }
    VoiceAnalyserTask(GameSession &s, const ContentSet &c, float version, const GatewayDefinitions &g)
        : _session(s), _content(c), _gateways(g), _registry(s._tasks), _revision(s._revision), _version(version),
          _token(std::make_shared<std::atomic_bool>(false)),
          _recording(activateAnalyserChoice(c, _token, "hacker-elite:voice.analyser-recording",
                                            "voice-analyser-recording-v1", {ScriptKind::String, ScriptKind::String})),
          _completion(activateAnalyserChoice(c, _token, "hacker-elite:voice.analyser-completion",
                                              "voice-analyser-completion-v1",
                                              {ScriptKind::String, ScriptKind::Number, ScriptKind::Number})),
          _downloadSource(activateAnalyserChoice(c, _token, "hacker-elite:voice.analyser-download-source",
                                                 "voice-download-source-v1",
                                                 {ScriptKind::String, ScriptKind::String, ScriptKind::Boolean, ScriptKind::Boolean})),
          _tickRoute(activateAnalyserChoice(c, _token, "hacker-elite:voice.analyser-tick",
                                            "voice-analyser-tick-v1", {ScriptKind::String})),
          _waveform(c) {}
    void bind(TaskHandle h) noexcept { _handle = h; _random = SessionRandom(static_cast<std::uint32_t>(h.instance)); }
    void cancel() noexcept override { _token->store(true); }
    const VoiceAnalyserState &state() const { return _state; }
    bool current() const {
        const auto registry = _registry.lock();
        return !_token->load() && registry && registry == _session._tasks && registry->active() && _session._state &&
               _session._state->bootComplete && _session._revision == _revision && registry->record(_handle).has_value();
    }
    void committed(VoiceAnalyserPhase before) const noexcept {
        if (before == _state.phase) return;
        HE_DEBUG(2, Debug::Component::Tasks,
            "Voice Analyser phase committed owner=%llu instance=%llu from=%s to=%s required=%d completed=%d",
            static_cast<unsigned long long>(_handle.owner), static_cast<unsigned long long>(_handle.instance),
            voiceAnalyserPhaseName(before).data(), voiceAnalyserPhaseName(_state.phase).data(), _state.required, _state.completed);
    }
    void attach(std::shared_ptr<VoiceAnalyserPresentation> view) {
        require(current() && !_busy && _serial != UINT64_MAX, "Voice Analyser attachment is stale");
        const auto before = _state.phase;
        _view = std::move(view);
        _state.phase = VoiceAnalyserPhase::Awaiting;
        ++_serial;
        committed(before);
    }
    const FileInstance *sourceFile() const {
        const auto *source = _source ? bank(*_session._state, _source->address) : nullptr;
        return source ? source->atMemory(_source->memory) : nullptr;
    }
    std::optional<VoiceSample> phoneSample(const std::optional<VoicePhoneObservation> &phone) const {
        const auto &world = *_session._state;
        if (!phone || !world.connected || world.route.empty() || world.route.back() != phone->address) return {};
        return sample(world, phone->address);
    }
    double time(const VoiceAnalyserPresentation &view) const {
        const auto now = view.time();
        require(std::isfinite(now) && now >= _state.observedTime && now <= 9007199254730000.0,
                "Voice Analyser presentation clock is invalid");
        return now;
    }
    double phaseDeadline(VoiceAnalyserPhase phase, double now) const {
        using enum ScriptKind;
        constexpr auto target = "hacker-elite:voice.analyser-timing";
        const auto selected = _content.behavior(target);
        const auto &exports = selected.declaration.exports;
        const auto entry = exports.find("deadline");
        require(selected.requirements.contains("voice-analyser-timing-v1") && !selected.declaration.stateSchema &&
                    exports.size() == 1 && entry != exports.end() &&
                    entry->second.arguments == std::vector{String, Number} && entry->second.result == Integer,
                "Invalid Voice Analyser timing contract");
        try {
            const std::array<ScriptValue, 2> args{std::string(voiceAnalyserPhaseName(phase)), now};
            auto rule = _content.activate(target, {}, _token);
            const auto result = std::get<std::int64_t>(rule->invoke("deadline", args, _token));
            constexpr auto maxExactDeadline = (std::int64_t{1} << 53) - 1;
            require(result > 0 && result <= maxExactDeadline && double(result) >= std::trunc(now),
                    "Invalid Voice Analyser phase deadline");
            return static_cast<double>(result);
        } catch (...) {
            throw std::runtime_error("Voice Analyser timing evaluation failed: " + selected.provider);
        }
    }
    void observeRecording(VoiceAnalyserState &next, std::string_view observation,
                          const std::optional<VoiceSample> &heard) {
        using enum VoiceAnalyserPhase;
        const std::array<ScriptValue, 2> args{std::string(voiceAnalyserPhaseName(_state.phase)),
                                             std::string(observation)};
        std::string choice;
        try {
            choice = std::get<std::string>(_recording->invoke("choose", args, _token));
        } catch (...) {
            throw std::runtime_error("Voice Analyser recording evaluation failed: " + _recording->provider());
        }
        if (choice == "hold") return;
        if (choice == "record" && _state.phase == Awaiting && heard) {
            next.sample = *heard;
            next.phase = Recording;
        } else if (choice == "cancel" && _state.phase == Recording) {
            next.phase = Awaiting;
        } else if (choice == "analyse" && _state.phase == Recording && heard) {
            next.phase = Analysing;
            next.deadline = phaseDeadline(next.phase, next.observedTime);
        } else {
            throw std::runtime_error("Invalid Voice Analyser recording transition");
        }
    }

    std::optional<TaskRetirement> observeDownload(VoiceAnalyserState &next, bool remote, bool connected,
                                                   bool present, std::int32_t units) {
        using enum VoiceAnalyserPhase;
        const bool downloading = next.phase == Downloading;
        std::string kind = "unbound";
        if (_source) kind = remote ? "remote" : "gateway";
        const std::array<ScriptValue, 4> args{std::string(voiceAnalyserPhaseName(next.phase)), kind, connected, present};
        const auto choice = std::get<std::string>(_downloadSource->invoke("choose", args, _token));
        if (choice == "hold") return {};
        if (choice == "begin") {
            require(!downloading && _source, "Voice Analyser cannot begin without a pending source");
            next.phase = Downloading;
            next.percentage = 0;
            return {};
        }
        const bool available = present && (!remote || connected);
        if (choice == "retire") {
            require(downloading && !available, "Voice Analyser cannot retire an available download");
            return remote && !connected ? TaskRetirement::Disconnected : TaskRetirement::SourceLost;
        }
        require(choice == "transfer" && downloading && available && _transfer,
                "Invalid Voice Analyser download source choice");
        if (next.completed < std::max(1, next.required))
            next.completed = _transfer->advance(next.required, next.completed, units);
        const auto progress = _transfer->progress(next.required, next.completed, units);
        if (progress.complete) {
            next.phase = Ready;
            next.deadline = 0;
        }
        if (progress.percentage) next.percentage = *progress.percentage;
        return {};
    }

    void tick(std::int32_t units) override {
        using enum VoiceAnalyserPhase;
        const auto view = _view.lock();
        if (!current() || !view || !view->active()) return;
        require(!_busy && _serial != UINT64_MAX, "Voice Analyser work is reentered or exhausted");
        _busy = true;
        struct Leave { bool &busy; ~Leave() { busy = false; } } leave{_busy};
        const auto serial = _serial;
        const auto phase = _state.phase;
        const std::string phaseName(voiceAnalyserPhaseName(phase));
        const std::array<ScriptValue, 1> routeArgs{phaseName};
        const auto route = std::get<std::string>(_tickRoute->invoke("choose", routeArgs, _token));
        const bool observesPhone = route == "phone";
        const bool observesSource = route == "download";
        const bool downloading = observesSource && phase == Downloading;
        require(route == "idle" || (route == "ready" && phase == Stored) ||
                    (observesPhone && (phase == Awaiting || phase == Recording)) ||
                    (observesSource && (phase == DownloadStart || phase == Downloading)) ||
                    (route == "timed" && (phase == Analysing || phase == Playing)),
                "Invalid Voice Analyser tick route");
        const bool remote = observesSource && _source && _source->address.has_value();
        const auto epoch = _session._accessEpoch;
        const auto phone = observesPhone ? view->phone() : std::nullopt;
        const auto heard = phoneSample(phone);
        const auto *source = downloading ? sourceFile() : nullptr;
        const auto beforeSource = source ? std::optional(*source) : std::nullopt;
        const bool connected = _session._state->connected;
        auto next = _state;
        const auto now = time(*view);
        next.observedTime = now;
        auto playback = VoicePlaybackAction::None;
        if (observesPhone) {
            observeRecording(next, heard ? phoneStageName(phone->stage) : "unavailable", heard);
        } else if (route == "timed") {
            const std::array<ScriptValue, 3> args{phaseName, now, next.deadline};
            const auto choice = std::get<std::string>(_completion->invoke("choose", args, _token));
            require(choice == "hold" || choice == "complete", "Invalid Voice Analyser completion choice");
            if (choice == "complete") {
                next.phase = Ready;
                next.deadline = 0;
                if (phase == Playing) playback = VoicePlaybackAction::Finish;
            }
        } else if (observesSource) {
            const auto retirement = observeDownload(next, remote, connected, beforeSource.has_value(), units);
            if (retirement) {
                require(_registry.lock()->remove(_handle, *retirement), "Voice Analyser disappeared during retirement");
                return;
            }
        } else if (route == "ready") {
            next.phase = Ready;
        }
        const auto wave = _waveform.sample(phaseName, now, _state.waveformTime, _state.waveform, _random);
        if (wave) {
            next.waveform = wave->heights;
            next.waveformTime = wave->sampledAt;
        }
        auto publication = view->prepare({next, {}, {}, playback, units});
        const auto *afterSource = downloading ? sourceFile() : nullptr;
        require(publication && publication->current() && current() && _serial == serial && _view.lock() == view && view->active() &&
                    (!observesPhone || (view->phone() == phone && phoneSample(phone) == heard && _session._accessEpoch == epoch)) &&
                    (!remote || _session._state->connected == connected) &&
                    (beforeSource ? afterSource && *afterSource == *beforeSource : !afterSource),
                "Voice Analyser observation changed during preparation");
        using std::swap;
        static_assert(std::is_nothrow_swappable_v<VoiceAnalyserState>);
        swap(_state, next);
        if (wave) _random = wave->random;
        ++_serial;
        publication->publish();
        committed(next.phase);
    }
    void select() {
        require(current() && !_busy && _serial != UINT64_MAX, "Voice Analyser selection is stale");
        _registry.lock()->select(_handle);
        _state.followMouse = true;
        ++_serial;
    }
    void play() {
        const auto view = _view.lock();
        require(current() && !_busy && _serial != UINT64_MAX && view && view->active(), "Voice Analyser playback is stale");
        if (_state.phase != VoiceAnalyserPhase::Ready) return;
        _busy = true;
        struct Leave { bool &busy; ~Leave() { busy = false; } } leave{_busy};
        const auto serial = _serial;
        const auto selectedVoice = voice(*_session._state, _state.sample.name);
        require(selectedVoice.has_value(), "Voice Analyser sample person is unavailable");
        auto next = _state;
        next.observedTime = time(*view);
        next.phase = VoiceAnalyserPhase::Playing;
        next.deadline = phaseDeadline(next.phase, next.observedTime);
        auto publication = view->prepare({next, {}, selectedVoice, VoicePlaybackAction::Start});
        require(publication && publication->current() && current() && _serial == serial && _view.lock() == view && view->active() &&
                    voice(*_session._state, _state.sample.name) == selectedVoice,
                "Voice Analyser playback changed during preparation");
        using std::swap;
        swap(_state, next);
        ++_serial;
        publication->publish();
        committed(next.phase);
    }
    std::string selectFileTarget(bool loadable, bool storable) const {
        using enum ScriptKind;
        auto rule = activateAnalyserChoice(_content, _token, "hacker-elite:voice.analyser-file-target",
                                           "voice-analyser-file-target-v1", {Number, String, Boolean, Boolean});
        const std::array<ScriptValue, 4> args{double(_version), std::string(voiceAnalyserPhaseName(_state.phase)),
                                             loadable, storable};
        try {
            return std::get<std::string>(rule->invoke("choose", args, _token));
        } catch (...) {
            throw std::runtime_error("Voice Analyser file-target evaluation failed: " + rule->provider());
        }
    }

    std::unique_ptr<FileTaskTargetCommit> prepareTarget(std::shared_ptr<TaskRegistry::Entry> entry,
        std::optional<std::string_view> address, std::int32_t memory, std::optional<FileTargetPosition> position) {
        require(current() && !_busy && _serial != UINT64_MAX, "Voice Analyser target is stale or reentered");
        _busy = true;
        struct Leave { bool &busy; ~Leave() { busy = false; } } leave{_busy};
        auto target = address ? std::optional(std::string(*address)) : std::nullopt;
        const auto *destination = bank(*_session._state, target);
        require(destination, "Voice Analyser target bank is unavailable");
        const auto before = *_session._state;
        auto next = _state;
        auto nextSource = _source;
        auto transfer = std::make_shared<std::unique_ptr<VoiceTransferRule>>();
        std::shared_ptr<FileBank> after;
        const bool ready = next.phase == VoiceAnalyserPhase::Ready;
        const bool available = ready || next.phase == VoiceAnalyserPhase::Awaiting;
        const auto *file = available ? destination->atMemory(memory) : nullptr;
        const auto loaded = file ? sample(before, firstToken(file->data.title)) : std::nullopt;
        auto stored = ready ? std::optional(prepareRecording(_content, _token, next.sample)) : std::nullopt;
        const auto start = stored && memory == -1 ? destination->findPlacement(*stored).value_or(-1) : memory;
        const auto storable = stored && destination->placement(*stored, start) == FileBank::Placement::Free;
        const auto intent = selectFileTarget(loaded.has_value(), storable);
        const bool loading = intent == "load";
        if (loading && loaded) {
            const auto *gateway = before.gateway.resolveDefinition(_gateways);
            require(gateway && gateway->bandwidth > 0, "Voice Analyser gateway definition is unavailable");
            *transfer = std::make_unique<VoiceTransferRule>(_content, _token);
            next.required = (*transfer)->required(file->data.size, before.gateway.modem, gateway->bandwidth);
            next.completed = 0;
            next.sample = *loaded;
            next.phase = VoiceAnalyserPhase::DownloadStart;
            nextSource = Source{target, memory};
        } else if (intent == "store" && storable) {
            after = std::make_shared<FileBank>(*destination);
            require(after->insert(std::move(*stored), start).has_value(), "Voice Analyser destination is full");
            auto candidate = before;
            *bank(candidate, target) = *after;
            candidate.validate(_content);
            next.phase = VoiceAnalyserPhase::Stored;
        } else {
            require(intent == "ignore", "Invalid Voice Analyser file-target action");
        }
        const auto serial = _serial;
        const auto view = _view.lock();
        const bool visible = view && view->active();
        auto publication = std::make_shared<std::unique_ptr<VoiceAnalyserCommit>>();
        if (visible) {
            *publication = view->prepare({next, loading ? position : std::nullopt, {}, VoicePlaybackAction::None});
            require(bool(*publication), "Voice Analyser target presentation is missing");
        }
        return std::make_unique<TargetCommit>(
            [this, entry = std::move(entry), serial, before, next = std::move(next), nextSource = std::move(nextSource),
             transfer, target, after, loading, view, visible, publication]() mutable {
                require(current() && _serial == serial && _session._state->sameWorld(before) && _view.lock() == view &&
                            (!view || view->active() == visible) && _registry.lock()->selected() == _handle &&
                            (!*publication || (*publication)->current()),
                        "Voice Analyser target changed during preparation");
                _registry.lock()->completeTarget(_handle);
                using std::swap;
                static_assert(std::is_nothrow_swappable_v<FileBank>);
                if (after) swap(*bank(*_session._state, target), *after);
                swap(_state, next);
                _source.swap(nextSource);
                if (loading) _transfer.swap(*transfer);
                ++_serial;
                if (*publication) (*publication)->publish();
                committed(next.phase);
            }, after);
    }
  private:
    struct Source { std::optional<std::string> address; std::int32_t memory; };
    GameSession &_session;
    const ContentSet &_content;
    const GatewayDefinitions _gateways;
    std::weak_ptr<TaskRegistry> _registry;
    std::uint64_t _revision, _serial = 0;
    float _version;
    std::shared_ptr<std::atomic_bool> _token;
    std::weak_ptr<VoiceAnalyserPresentation> _view;
    std::unique_ptr<BehaviorInstance> _recording;
    std::unique_ptr<BehaviorInstance> _completion;
    std::unique_ptr<BehaviorInstance> _downloadSource;
    std::unique_ptr<BehaviorInstance> _tickRoute;
    VoiceWaveformRule _waveform;
    VoiceAnalyserState _state;
    SessionRandom _random{1};
    std::optional<Source> _source;
    std::unique_ptr<VoiceTransferRule> _transfer;
    TaskHandle _handle;
    bool _busy = false;
};
TaskHandle GameSession::addVoiceAnalyserTask(const ContentSet &content, const FileData &program,
                                             const GatewayDefinitions &gateways) {
    require(usesGameplay(content), "Voice Analyser requires active gameplay content");
    auto task = std::make_unique<VoiceAnalyserTask>(*this, content, program.version, gateways);
    const auto payload = task.get();
    const auto handle = _tasks->add(program.title, program.version, std::move(task));
    payload->bind(handle);
    return handle;
}
const VoiceAnalyserState *GameSession::voiceAnalyser(TaskHandle handle) const {
    const auto entry = _tasks ? _tasks->find(handle) : nullptr;
    const auto *task = entry ? dynamic_cast<const VoiceAnalyserTask *>(entry->task.get()) : nullptr;
    return task ? &task->state() : nullptr;
}
void GameSession::attachVoiceAnalyser(TaskHandle handle, std::shared_ptr<VoiceAnalyserPresentation> view) {
    const auto entry = _tasks ? _tasks->find(handle) : nullptr;
    auto *task = entry ? dynamic_cast<VoiceAnalyserTask *>(entry->task.get()) : nullptr;
    require(task, "Voice Analyser handle is stale or foreign");
    task->attach(std::move(view));
}
void GameSession::selectVoiceAnalyser(TaskHandle handle) {
    const auto entry = _tasks ? _tasks->find(handle) : nullptr;
    auto *task = entry ? dynamic_cast<VoiceAnalyserTask *>(entry->task.get()) : nullptr;
    require(task, "Voice Analyser handle is stale or foreign");
    task->select();
}
void GameSession::playVoiceAnalyser(TaskHandle handle) {
    const auto entry = _tasks ? _tasks->find(handle) : nullptr;
    auto *task = entry ? dynamic_cast<VoiceAnalyserTask *>(entry->task.get()) : nullptr;
    require(task, "Voice Analyser handle is stale or foreign");
    task->play();
}
std::unique_ptr<FileTaskTargetCommit> GameSession::prepareVoiceAnalyserTarget(TaskHandle handle,
    std::optional<std::string_view> address, std::int32_t memory, std::optional<FileTargetPosition> position) {
    const auto entry = _tasks ? _tasks->find(handle) : nullptr;
    auto *task = entry ? dynamic_cast<VoiceAnalyserTask *>(entry->task.get()) : nullptr;
    require(task, "Voice Analyser handle is stale or foreign");
    return task->prepareTarget(entry, address, memory, position);
}
} // namespace HackerElite
