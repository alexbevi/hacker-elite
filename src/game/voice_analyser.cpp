// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/voice_analyser.h"
#include "game/game_session.h"
#include "game/voice_transfer.h"
#include "math/extended_float.h"
#include "resources/gateway_definitions.h"
#include "debug/log.h"
#include <algorithm>
#include <cmath>
#include <type_traits>

namespace HackerElite {
namespace {
void require(bool value, const char *message) {
    if (!value) throw std::runtime_error(message);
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
FileData recording(const VoiceSample &sample) {
    auto title = sample.phone + " " + sample.name;
    if (title.size() > 63) {
        std::size_t end = 63;
        while ((static_cast<unsigned char>(title[end]) & 0xc0) == 0x80) --end;
        title.resize(end);
    }
    return {std::move(title), 1, 1, 0, 0, 1, 0};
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
class GameSession::VoiceAnalyserTask final : public Task {
  public:
    VoiceAnalyserTask(GameSession &s, const ContentSet &c, float version, const GatewayDefinitions &g)
        : _session(s), _content(c), _gateways(g), _registry(s._tasks), _revision(s._revision), _version(version),
          _token(std::make_shared<std::atomic_bool>(false)) {
        _state.caption = version >= 2 ? VoiceAnalyserCaption::AwaitingData : VoiceAnalyserCaption::AwaitingVoice;
    }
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
        constexpr std::array names{"awaiting", "recording", "analysing", "ready", "playing", "download-start", "downloading", "stored"};
        HE_DEBUG(2, Debug::Component::Tasks,
            "Voice Analyser phase committed owner=%llu instance=%llu from=%s to=%s required=%d completed=%d",
            static_cast<unsigned long long>(_handle.owner), static_cast<unsigned long long>(_handle.instance),
            names[static_cast<unsigned>(before)], names[static_cast<unsigned>(_state.phase)], _state.required, _state.completed);
    }
    void attach(std::shared_ptr<VoiceAnalyserPresentation> view) {
        require(current() && !_busy && _serial != UINT64_MAX, "Voice Analyser attachment is stale");
        const auto before = _state.phase;
        _view = std::move(view);
        _state.phase = VoiceAnalyserPhase::Awaiting;
        _state.caption = _version >= 2 ? VoiceAnalyserCaption::AwaitingData : VoiceAnalyserCaption::AwaitingVoice;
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
    void tick(std::int32_t units) override {
        const auto view = _view.lock();
        if (!current() || !view || !view->active()) return;
        require(!_busy && _serial != UINT64_MAX, "Voice Analyser work is reentered or exhausted");
        _busy = true;
        struct Leave { bool &busy; ~Leave() { busy = false; } } leave{_busy};
        const auto serial = _serial;
        const bool observesPhone = _state.phase == VoiceAnalyserPhase::Awaiting || _state.phase == VoiceAnalyserPhase::Recording;
        const bool downloading = _state.phase == VoiceAnalyserPhase::Downloading;
        const bool remote = downloading && _source && _source->address.has_value();
        const auto epoch = _session._accessEpoch;
        const auto phone = observesPhone ? view->phone() : std::nullopt;
        const auto heard = phoneSample(phone);
        const auto *source = downloading ? sourceFile() : nullptr;
        const auto beforeSource = source ? std::optional(*source) : std::nullopt;
        const bool connected = _session._state->connected;
        auto next = _state;
        auto random = _random;
        const auto now = time(*view);
        next.observedTime = now;
        int density = 0;
        auto playback = VoicePlaybackAction::None;
        bool retire = false, refreshCaption = false;
        switch (_state.phase) {
        case VoiceAnalyserPhase::Awaiting:
            if (heard && phone->stage == VoicePhoneObservation::Stage::Speaking) {
                next.sample = *heard;
                next.phase = VoiceAnalyserPhase::Recording;
                next.caption = VoiceAnalyserCaption::Recording;
            }
            density = 10;
            break;
        case VoiceAnalyserPhase::Recording:
            if (!heard) {
                next.phase = VoiceAnalyserPhase::Awaiting;
                next.caption = VoiceAnalyserCaption::AwaitingVoice;
            } else if (phone->stage == VoicePhoneObservation::Stage::HungUp) {
                next.phase = VoiceAnalyserPhase::Analysing;
                next.caption = VoiceAnalyserCaption::Analysing;
                next.deadline = std::trunc(now + 5000);
            }
            density = 40;
            break;
        case VoiceAnalyserPhase::Analysing:
            if (next.deadline > 0 && next.deadline < now) {
                next.phase = VoiceAnalyserPhase::Ready;
                next.caption = VoiceAnalyserCaption::Analysed;
                next.deadline = 0;
            }
            density = 10;
            break;
        case VoiceAnalyserPhase::Ready: density = 10; break;
        case VoiceAnalyserPhase::Playing:
            if (next.deadline > 0 && next.deadline < now) {
                next.phase = VoiceAnalyserPhase::Ready;
                next.caption = VoiceAnalyserCaption::Played;
                next.deadline = 0;
                playback = VoicePlaybackAction::Finish;
            }
            density = 40;
            break;
        case VoiceAnalyserPhase::DownloadStart:
            if (_source) {
                next.phase = VoiceAnalyserPhase::Downloading;
                next.caption = VoiceAnalyserCaption::Downloading;
                next.percentage = 0;
            }
            break;
        case VoiceAnalyserPhase::Downloading:
            retire = !_source || (_source->address && !connected) || !source;
            if (!retire) {
                refreshCaption = units > 0;
                require(bool(_transfer), "Voice Analyser transfer rule is missing");
                next.completed = _transfer->advance(next.required, next.completed, units);
                if (next.completed >= std::max(1, next.required)) {
                    next.phase = VoiceAnalyserPhase::Ready;
                    next.caption = VoiceAnalyserCaption::Downloaded;
                    next.deadline = 0;
                } else if (units) {
                    next.percentage = next.required
                        ? ((ExtendedFloat::fromInteger(next.completed) / ExtendedFloat::fromInteger(next.required)) *
                           ExtendedFloat::fromInteger(100)).truncate() : INT32_MIN;
                }
            }
            break;
        case VoiceAnalyserPhase::Stored: next.phase = VoiceAnalyserPhase::Ready; break;
        }
        if (retire) {
            require(_registry.lock()->remove(_handle), "Voice Analyser disappeared during retirement");
            HE_DEBUG(1, Debug::Component::Tasks, "Voice Analyser download stopped instance=%llu reason=%s",
                static_cast<unsigned long long>(_handle.instance),
                _source && _source->address && !connected ? "disconnected" : "missing-source");
            return;
        }
        if (now > next.waveformTime + 75) {
            for (auto &height : next.waveform)
                height = std::clamp(height - (density >> 2) + random.draw(0, std::max(0, (density >> 1) - 1)), 0, density);
            next.waveformTime = std::trunc(now);
        }
        auto publication = view->prepare({next, {}, {}, playback, refreshCaption});
        const auto *afterSource = downloading ? sourceFile() : nullptr;
        require(publication && publication->current() && current() && _serial == serial && _view.lock() == view && view->active() &&
                    (!observesPhone || (view->phone() == phone && phoneSample(phone) == heard && _session._accessEpoch == epoch)) &&
                    (!remote || _session._state->connected == connected) &&
                    (beforeSource ? afterSource && *afterSource == *beforeSource : !afterSource),
                "Voice Analyser observation changed during preparation");
        using std::swap;
        static_assert(std::is_nothrow_swappable_v<VoiceAnalyserState>);
        swap(_state, next);
        _random = random;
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
        next.deadline = std::trunc(next.observedTime + 8000);
        next.phase = VoiceAnalyserPhase::Playing;
        next.caption = VoiceAnalyserCaption::Playing;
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
        bool loading = false;
        if (_version >= 2 && next.phase == VoiceAnalyserPhase::Awaiting) {
            const auto *file = destination->atMemory(memory);
            const auto loaded = file ? sample(before, firstToken(file->data.title)) : std::nullopt;
            if (loaded) {
                const auto *gateway = _gateways.find(before.gateway.definition);
                require(gateway && gateway->bandwidth > 0, "Voice Analyser gateway definition is unavailable");
                *transfer = std::make_unique<VoiceTransferRule>(_content, _token);
                next.required = (*transfer)->required(file->data.size, before.gateway.modem, gateway->bandwidth);
                next.completed = 0;
                next.sample = *loaded;
                next.phase = VoiceAnalyserPhase::DownloadStart;
                nextSource = Source{target, memory};
                loading = true;
            }
        } else if (_version >= 2 && next.phase == VoiceAnalyserPhase::Ready) {
            auto data = recording(next.sample);
            const auto start = memory == -1 ? destination->findPlacement(data).value_or(-1) : memory;
            if (destination->placement(data, start) == FileBank::Placement::Free) {
                after = std::make_shared<FileBank>(*destination);
                require(after->insert(std::move(data), start).has_value(), "Voice Analyser destination is full");
                auto candidate = before;
                *bank(candidate, target) = *after;
                candidate.validate(_content);
                next.phase = VoiceAnalyserPhase::Stored;
            }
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
    VoiceAnalyserState _state;
    SessionRandom _random{1};
    std::optional<Source> _source;
    std::unique_ptr<VoiceTransferRule> _transfer;
    TaskHandle _handle;
    bool _busy = false;
};
TaskHandle GameSession::addVoiceAnalyserTask(const ContentSet &content, float version, const GatewayDefinitions &gateways) {
    require(usesGameplay(content), "Voice Analyser requires active gameplay content");
    auto task = std::make_unique<VoiceAnalyserTask>(*this, content, version, gateways);
    const auto payload = task.get();
    const auto handle = _tasks->add("Voice_Analyser", version, std::move(task));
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
