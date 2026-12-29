// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/decrypter_task.h"
#include "game/game_session.h"
#include "debug/log.h"
#include <algorithm>
#include <array>
#include <type_traits>

namespace HackerElite {
namespace {
void require(bool value, const char *why) { if (!value) throw std::runtime_error(why); }
struct TargetCommit final : FileTaskTargetCommit {
    std::function<void()> operation;
    explicit TargetCommit(std::function<void()> value) : operation(std::move(value)) {}
    const FileBank *bankAfter() const noexcept override { return nullptr; }
    void commit() override {
        require(bool(operation), "Consumed Decrypter target");
        auto pending = std::move(operation); pending();
    }
};
struct Source {
    std::optional<std::string> host;
    std::int32_t memory;
    FileId file;
};
FileBank *bank(SessionState &state, std::optional<std::string_view> address) {
    if (!address) return &state.gateway.files;
    const auto host = std::ranges::find(state.hosts, *address, &SessionHost::address);
    return host != state.hosts.end() && host->files ? &*host->files : nullptr;
}
class DecrypterFlow {
  public:
    explicit DecrypterFlow(const ContentSet &content) : _content(content) {
        const auto selected = content.behavior(target);
        const auto &exports = selected.declaration.exports;
        const auto tick = exports.find("tick");
        using enum ScriptKind;
        require(selected.requirements.contains("decrypter-flow-v1") && !selected.declaration.stateSchema &&
                    exports.size() == 1 && tick != exports.end() &&
                    tick->second.arguments == std::vector{String, Boolean, Boolean, Boolean, Boolean, Boolean} &&
                    tick->second.result == String,
                "Invalid Decrypter flow contract");
    }

    struct SourceFacts {
        bool bound, available, remote, connected;
    };

    struct Step {
        DecrypterState state;
        bool pickup = false, retire = false, clear = false, missing = false, advanced = false;
    };

    Step tick(const DecrypterState &current, const SourceFacts &source, bool eligible,
              const std::function<DecryptionProgress()> &advance, const ScriptCancellation &token) const {
        using enum ScriptKind;
        constexpr std::array phases{"target", "decrypting", "finished"};
        const bool working = current.phase == DecrypterPhase::Decrypting;
        const bool disconnected = source.remote && !source.connected;
        std::optional<DecryptionProgress> progress;
        Step step{current};
        bool running = false;
        auto rule = _content.activate(target, {
            {"advance", {}, Boolean, [&](std::span<const ScriptValue>) -> ScriptValue {
                require(running && working && source.available && !disconnected && !progress,
                        "Decrypter work requires an available source");
                progress = advance();
                return progress->outcome != DecryptionOutcome::Progress;
            }},
            {"pickup", {}, Nil, [&](std::span<const ScriptValue>) -> ScriptValue {
                require(running && eligible && !step.pickup, "Invalid Decrypter pickup request");
                step.pickup = true;
                return {};
            }},
        }, token);
        const std::array<ScriptValue, 6> arguments{
            std::string(phases.at(static_cast<std::size_t>(current.phase))), source.bound,
            source.available, source.remote, source.connected, eligible,
        };
        running = true;
        const auto action = std::get<std::string>(rule->invoke("tick", arguments, token));
        if (progress) {
            const bool finished = progress->outcome != DecryptionOutcome::Progress;
            require(action == (finished ? "finish" : "work"), "Decrypter action disagrees with work outcome");
            step.state.completed = progress->completed;
            step.state.outcome = progress->outcome;
            step.advanced = true;
            if (finished) step.state.phase = DecrypterPhase::Finished;
        } else if (action == "start") {
            require(current.phase == DecrypterPhase::Target && source.bound, "Decrypter source is not bound");
            step.state.phase = DecrypterPhase::Decrypting;
        } else if (action == "reset") {
            require(current.phase == DecrypterPhase::Finished, "Decrypter reset requires a finished task");
            step.state = {};
            step.clear = true;
        } else if (action == "retire") {
            require(working && disconnected && !step.pickup, "Invalid Decrypter retirement");
            step.retire = true;
        } else if (action == "missing") {
            require(working && !disconnected && !source.available, "Decrypter source is still available");
            step.state.phase = DecrypterPhase::Finished;
            step.state.outcome = DecryptionOutcome::Failed;
            step.missing = true;
        } else {
            require(action == "hold", "Invalid Decrypter flow action");
        }
        return step;
    }

  private:
    static constexpr std::string_view target = "hacker-elite:tasks.decrypter-flow";
    const ContentSet &_content;
};
}
class GameSession::DecrypterTask final : public Task {
  public:
    TaskWindowKind windowKind() const noexcept override { return TaskWindowKind::Decrypter; }
    std::string_view targetKind() const noexcept override { return "decrypter"; }
    FileTargetBinding fileTargetBinding() const noexcept override { return {FileTargetOutcome::Decrypter, &GameSession::prepareDecrypterTarget}; }
    DecrypterTask(GameSession &session, const ContentSet &content, float version)
        : _session(session), _content(content), _registry(session._tasks),
          _token(std::make_shared<std::atomic_bool>(false)),
          _lifetime(session.publicationScope(PublicationAccess::Session, _token)),
          _rule(std::make_unique<DecrypterRule>(content, _token)),
          _flow(content), _version(version) {}
    void bind(TaskHandle handle) noexcept { _handle = handle; }
    void cancel() noexcept override { _token->store(true); }
    const DecrypterState &state() const { return _state; }
    bool current() const {
        const auto registry = _registry.lock();
        return _lifetime.matches(_session) && registry && registry == _session._tasks && registry->active() &&
            registry->record(_handle);
    }
    void attach(std::shared_ptr<DecrypterPresentation> view) {
        require(current() && _serial != UINT64_MAX, "Decrypter attachment is stale");
        _view = std::move(view); ++_serial;
    }
    FileBank *sourceBank() const {
        return _source && _session._state ? bank(*_session._state,
            _source->host ? std::optional<std::string_view>(*_source->host) : std::nullopt) : nullptr;
    }
    const FileInstance *sourceFile() const {
        const auto *b = sourceBank(); const auto *file = b ? b->atMemory(_source->memory) : nullptr;
        return file && file->id == _source->file ? file : nullptr;
    }
    void tick(std::int32_t units) override {
        if (!current()) return;
        require(!_busy && _serial != UINT64_MAX, "Decrypter work is reentered or exhausted");
        const auto view = _view.lock();
        if (!view || !view->active()) return;
        _busy = true; struct Leave { bool &busy; ~Leave() { busy = false; } } leave{_busy};
        const auto serial = _serial;
        const auto scope = _session.publicationScope(PublicationAccess::Connection, _token);
        auto registry = _registry.lock();
        const auto selected = registry->selected();
        const bool eligible = registry->isLastTarget(_handle);
        const bool connected = _session._state->connected;
        const auto *file = sourceFile();
        const auto before = file ? std::optional(*file) : std::nullopt;
        const DecrypterFlow::SourceFacts source{bool(_source), bool(file), _source && bool(_source->host), connected};
        const auto step = _flow.tick(_state, source, eligible, [&] {
            require(file, "Decrypter work source disappeared");
            return _rule->advance(_state.required, _state.completed, units, _version, file->data.encrypted);
        }, _token);
        const auto &next = step.state;
        std::optional<FileBank> original, after;
        if (step.advanced && next.outcome == DecryptionOutcome::Decrypted) {
            original = *sourceBank();
            after = original;
            require(after->setEncryption(_source->file, 0), "Decrypter source disappeared");
            after->validate();
        }
        const bool worked = step.advanced &&
            (units > 0 || next.completed != _state.completed || next.phase == DecrypterPhase::Finished);
        auto presentation = view->prepare({.before = _state, .after = next, .target = {}, .pickup = step.pickup,
            .retired = step.retire, .sourceMissing = step.missing, .work = worked});
        require(bool(presentation), "Missing Decrypter presentation preparation");
        bool committed = false;
        const auto publish = [&] {
            const auto *now = sourceFile();
            auto *destination = sourceBank();
            require(!committed && current() && scope.matches(_session) && serial == _serial &&
                _session._state->connected == connected && _view.lock() == view && view->active() &&
                registry->selected() == selected && registry->isLastTarget(_handle) == eligible &&
                (before ? now && *now == *before : !now), "Decrypter work preparation is stale");
            require(!original || (destination && *destination == *original),
                    "Decrypter bank changed during publication");
            if (step.retire) require(registry->remove(_handle, TaskRetirement::Disconnected), "Decrypter disappeared during retirement");
            else if (step.pickup) registry->select(_handle);
            if (after) {
                static_assert(std::is_nothrow_swappable_v<FileBank>);
                using std::swap;
                swap(*destination, *after);
            }
            _state = next;
            if (step.clear) _source.reset();
            ++_serial;
            presentation->publish(); committed = true;
            if ((step.advanced || step.missing) && next.phase == DecrypterPhase::Finished) {
                const auto reason = step.missing ? "source-missing" : next.outcome == DecryptionOutcome::Failed ? "rule-failed"
                                             : before->data.encrypted ? "encryption-cleared" : "already-plain";
                HE_DEBUG(1, Debug::Component::Tasks,
                         "Decrypter finished owner=%llu instance=%llu bank=%s file-id=%llu memory-start=%d "
                         "outcome=%s reason=%s work=%d/%d provider=%s",
                         static_cast<unsigned long long>(_handle.owner), static_cast<unsigned long long>(_handle.instance),
                         _source->host ? _source->host->c_str() : "gateway", static_cast<unsigned long long>(_source->file),
                         _source->memory, next.outcome == DecryptionOutcome::Decrypted ? "decrypted" : "failed", reason,
                         next.completed, next.required, _rule->provider().c_str());
            }
        };
        if (after) {
            // A callback may retire the task. Keep the published address alive for the call.
            const auto host = _source->host;
            view->publishFileBank(host ? std::optional<std::string_view>(*host) : std::nullopt, *after, publish);
        }
        else publish();
        require(committed, "Decrypter publication was not performed");
    }
    std::unique_ptr<FileTaskTargetCommit> prepareTarget(std::shared_ptr<TaskRegistry::Entry> entry,
        std::optional<std::string_view> address, std::int32_t memory, std::optional<FileTargetPosition> position) {
        require(current() && !_busy && _serial != UINT64_MAX, "Decrypter target is stale or reentered");
        _busy = true; struct Leave { bool &busy; ~Leave() { busy = false; } } leave{_busy};
        const auto *target = bank(*_session._state, address);
        require(target, "Decrypter target bank is missing");
        const auto original = *target;
        const auto *file = target->atMemory(memory);
        auto next = _state; auto source = _source;
        auto rule = std::make_shared<std::unique_ptr<DecrypterRule>>();
        auto host = address ? std::optional(std::string(*address)) : std::nullopt;
        const auto ignored = _state.phase == DecrypterPhase::Decrypting ? "work-in-progress"
                             : _state.phase == DecrypterPhase::Finished ? "awaiting-reset"
                             : !file ? "empty-memory" : nullptr;
        if (_state.phase == DecrypterPhase::Target && file) {
            *rule = std::make_unique<DecrypterRule>(_content, _token);
            next.required = (*rule)->required(file->data.size); next.completed = 0;
            source = Source{host, memory, file->id};
            if (position) {
                const auto y = std::int64_t(position->y) + position->rowHeight + 1;
                require(position->rowHeight >= 0 && y >= INT32_MIN && y <= INT32_MAX,
                        "Decrypter target position is outside the native range");
                position->y = static_cast<int>(y);
            }
        } else position.reset();
        const auto serial = _serial;
        const auto view = _view.lock(); const bool visible = view && view->active();
        auto presentation = std::make_shared<std::unique_ptr<FileToolPresentationCommit>>();
        if (visible) {
            *presentation = view->prepare({_state, next, position});
            require(bool(*presentation), "Missing Decrypter target presentation");
        }
        return std::make_unique<TargetCommit>([this, entry = std::move(entry), original, host, memory, ignored, serial, view, visible,
            next, source = std::move(source), rule, presentation]() mutable {
            require(current(), "Decrypter target owner is inactive");
            const auto *target = bank(*_session._state, host ? std::optional<std::string_view>(*host) : std::nullopt);
            require(current() && serial == _serial && target && *target == original && _view.lock() == view &&
                (!view || view->active() == visible) && _registry.lock()->selected() == _handle,
                "Decrypter target preparation is stale");
            _registry.lock()->completeTarget(_handle);
            _source.swap(source); _state = next; if (*rule) _rule.swap(*rule); ++_serial;
            if (*presentation) (*presentation)->publish();
            const auto bankName = host ? host->c_str() : "gateway";
            if (ignored) {
                HE_DEBUG(2, Debug::Component::Tasks,
                         "Decrypter target ignored owner=%llu instance=%llu bank=%s memory-start=%d reason=%s",
                         static_cast<unsigned long long>(_handle.owner), static_cast<unsigned long long>(_handle.instance),
                         bankName, memory, ignored);
            } else {
                HE_DEBUG(1, Debug::Component::Tasks,
                         "Decrypter target bound owner=%llu instance=%llu bank=%s file-id=%llu memory-start=%d "
                         "work-required=%d provider=%s",
                         static_cast<unsigned long long>(_handle.owner), static_cast<unsigned long long>(_handle.instance),
                         bankName, static_cast<unsigned long long>(_source->file), memory, next.required, _rule->provider().c_str());
            }
        });
    }
    void retireAfterError() noexcept {
        if (auto registry = _registry.lock()) try {
            if (registry->record(_handle)) {
                if (registry->active()) registry->remove(_handle, TaskRetirement::Failed); else registry->cancel();
            }
        } catch (...) { registry->cancel(); }
    }
  private:
    GameSession &_session;
    const ContentSet &_content;
    std::weak_ptr<TaskRegistry> _registry;
    std::uint64_t _serial = 0;
    std::shared_ptr<std::atomic_bool> _token;
    PublicationScope _lifetime;
    std::unique_ptr<DecrypterRule> _rule;
    const DecrypterFlow _flow;
    std::weak_ptr<DecrypterPresentation> _view;
    std::optional<Source> _source;
    DecrypterState _state;
    TaskHandle _handle;
    bool _busy = false;
    const float _version;
};
TaskHandle GameSession::addDecrypterTask(const ContentSet &content, const FileData &program) {
    require(usesGameplay(content), "Decrypter launch requires active gameplay content");
    auto task = std::make_unique<DecrypterTask>(*this, content, program.version);
    auto *payload = task.get();
    const auto handle = _tasks->add(program.title, program.version, std::move(task));
    payload->bind(handle);
    return handle;
}
const DecrypterState *GameSession::decrypter(TaskHandle handle) const {
    const auto entry = _tasks ? _tasks->find(handle) : nullptr;
    const auto *task = entry ? dynamic_cast<const DecrypterTask *>(entry->task.get()) : nullptr;
    return task ? &task->state() : nullptr;
}
void GameSession::attachDecrypter(TaskHandle handle, std::shared_ptr<DecrypterPresentation> view) {
    const auto entry = _tasks ? _tasks->find(handle) : nullptr;
    auto *task = entry ? dynamic_cast<DecrypterTask *>(entry->task.get()) : nullptr;
    require(task, "Decrypter handle is stale or foreign"); task->attach(std::move(view));
}
std::unique_ptr<FileTaskTargetCommit> GameSession::prepareDecrypterTarget(TaskHandle handle,
    std::optional<std::string_view> address, std::int32_t memory, std::optional<FileTargetPosition> position) {
    auto entry = _tasks ? _tasks->find(handle) : nullptr;
    auto *task = entry ? dynamic_cast<DecrypterTask *>(entry->task.get()) : nullptr;
    require(task, "Decrypter handle is stale or foreign");
    try { return task->prepareTarget(entry, address, memory, position); }
    catch (...) { task->retireAfterError(); throw; }
}
} // namespace HackerElite
