// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/file_deleter_task.h"
#include "game/game_session.h"
#include <algorithm>
#include <type_traits>

namespace HackerElite {
namespace {
void require(bool value, const char *why) { if (!value) throw std::runtime_error(why); }
struct TargetCommit final : FileTaskTargetCommit {
    std::function<void()> operation;
    explicit TargetCommit(std::function<void()> value) : operation(std::move(value)) {}
    const FileBank *bankAfter() const noexcept override { return nullptr; }
    void commit() override {
        require(bool(operation), "Consumed File Deleter target");
        auto pending = std::move(operation); pending();
    }
};
struct Source {
    std::optional<std::string> host;
    std::int32_t memory;
    // A memory slot can acquire another file while the tool is running.
    FileId file;
};
FileBank *bank(SessionState &state, std::optional<std::string_view> address) {
    if (!address) return &state.gateway.files;
    const auto host = std::ranges::find(state.hosts, *address, &SessionHost::address);
    return host != state.hosts.end() && host->files ? &*host->files : nullptr;
}
}
class GameSession::FileDeleterTask final : public Task {
  public:
    FileDeleterTask(GameSession &session, const ContentSet &content)
        : _session(session), _content(content), _registry(session._tasks), _revision(session._revision),
          _token(std::make_shared<std::atomic_bool>(false)), _rule(std::make_unique<FileDeleterRule>(content, _token)) {}
    void bind(TaskHandle handle) noexcept { _handle = handle; }
    void cancel() noexcept override { _token->store(true); }
    const FileDeleterState &state() const { return _state; }
    bool current() const {
        const auto registry = _registry.lock();
        return !_token->load() && registry && registry == _session._tasks && registry->active() &&
            _session._state && _session._state->bootComplete && _session._revision == _revision && registry->record(_handle);
    }
    void attach(std::shared_ptr<FileDeleterPresentation> view) {
        require(current() && _serial != UINT64_MAX, "File Deleter attachment is stale");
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
        require(!_busy && _serial != UINT64_MAX, "File Deleter work is reentered or exhausted");
        const auto view = _view.lock();
        if (!view || !view->active()) return;
        _busy = true; struct Leave { bool &busy; ~Leave() { busy = false; } } leave{_busy};
        const auto serial = _serial, access = _session._accessEpoch;
        auto registry = _registry.lock();
        const auto selected = registry->selected(); const bool eligible = registry->isLastTarget(_handle);
        const bool connected = _session._state->connected;
        const auto *file = sourceFile(); const auto before = file ? std::optional(*file) : std::nullopt;
        auto next = _state;
        bool retire = false, clear = false;
        std::optional<SessionState> after;
        std::vector<std::uint8_t> original;
        if (_state.phase == FileDeleterPhase::Target) {
            if (_source) next.phase = FileDeleterPhase::Deleting;
        } else if (_state.phase == FileDeleterPhase::Finished) {
            next = {}; clear = true;
        } else if (!file || (_source->host && !connected)) retire = true;
        else {
            const auto progress = _rule->advance(_state.required, _state.completed, units);
            next.completed = progress.completed;
            if (progress.erase) {
                original = encodeSessionRecord(*_session._state, _content);
                after = *_session._state;
                auto *destination = bank(*after, _source->host ? std::optional<std::string_view>(*_source->host) : std::nullopt);
                require(destination && destination->erase(_source->file), "File Deleter source disappeared");
                after->validate(_content);
                next.phase = FileDeleterPhase::Finished;
            }
        }
        const bool pickup = !retire && eligible &&
            (next.phase == FileDeleterPhase::Finished || clear || (_state.phase == FileDeleterPhase::Target && !_source));
        auto presentation = view->prepare({_state, next, {}, pickup, retire});
        require(bool(presentation), "Missing File Deleter presentation preparation");
        bool committed = false;
        const auto publish = [&] {
            const auto *now = sourceFile();
            require(!committed && current() && serial == _serial && _session._accessEpoch == access &&
                _session._state->connected == connected && _view.lock() == view && view->active() &&
                registry->selected() == selected && registry->isLastTarget(_handle) == eligible &&
                (before ? now && *now == *before : !now), "File Deleter work preparation is stale");
            if (after) {
                auto observed = *_session._state;
                observed.generation = after->generation;
                require(encodeSessionRecord(observed, _content) == original, "File Deleter world preparation is stale");
            }
            if (retire)
                require(registry->remove(_handle, file ? TaskRetirement::Disconnected : TaskRetirement::SourceLost),
                        "File Deleter disappeared during retirement");
            else if (pickup) registry->select(_handle);
            if (after) {
                static_assert(std::is_nothrow_swappable_v<FileBank>);
                using std::swap;
                swap(*sourceBank(), *bank(*after, _source->host ? std::optional<std::string_view>(*_source->host) : std::nullopt));
            }
            _state = next; if (clear) _source.reset(); ++_serial;
            presentation->publish(); committed = true;
        };
        if (after) view->publishWorld(*after, publish);
        else publish();
        require(committed, "File Deleter publication was not performed");
    }
    std::unique_ptr<FileTaskTargetCommit> prepareTarget(std::shared_ptr<TaskRegistry::Entry> entry,
        std::optional<std::string_view> address, std::int32_t memory, std::optional<FileTargetPosition> position) {
        require(current() && !_busy && _serial != UINT64_MAX, "File Deleter target is stale or reentered");
        _busy = true; struct Leave { bool &busy; ~Leave() { busy = false; } } leave{_busy};
        const auto *target = bank(*_session._state, address);
        require(target, "File Deleter target bank is missing");
        const auto original = *target;
        const auto *file = target->atMemory(memory);
        auto next = _state; auto source = _source;
        auto rule = std::make_shared<std::unique_ptr<FileDeleterRule>>();
        auto host = address ? std::optional(std::string(*address)) : std::nullopt;
        if (_state.phase == FileDeleterPhase::Target && file) {
            *rule = std::make_unique<FileDeleterRule>(_content, _token);
            next.required = (*rule)->required(file->data.size); next.completed = 0;
            source = Source{host, memory, file->id};
            if (position) {
                const auto y = std::int64_t(position->y) + position->rowHeight + 1;
                require(position->rowHeight >= 0 && y >= INT32_MIN && y <= INT32_MAX,
                        "File Deleter target position is outside the native range");
                position->y = static_cast<int>(y);
            }
        } else position.reset();
        const auto serial = _serial;
        const auto view = _view.lock(); const bool visible = view && view->active();
        auto presentation = std::make_shared<std::unique_ptr<FileDeleterPresentationCommit>>();
        if (visible) {
            *presentation = view->prepare({_state, next, position});
            require(bool(*presentation), "Missing File Deleter target presentation");
        }
        return std::make_unique<TargetCommit>([this, entry = std::move(entry), original, host, serial, view, visible,
            next, source = std::move(source), rule, presentation]() mutable {
            require(current(), "File Deleter target owner is inactive");
            const auto *target = bank(*_session._state, host ? std::optional<std::string_view>(*host) : std::nullopt);
            require(current() && serial == _serial && target && *target == original && _view.lock() == view &&
                (!view || view->active() == visible) && _registry.lock()->selected() == _handle,
                "File Deleter target preparation is stale");
            _registry.lock()->completeTarget(_handle);
            _source.swap(source); _state = next; if (*rule) _rule.swap(*rule); ++_serial;
            if (*presentation) (*presentation)->publish();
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
    std::uint64_t _revision, _serial = 0;
    std::shared_ptr<std::atomic_bool> _token;
    std::unique_ptr<FileDeleterRule> _rule;
    std::weak_ptr<FileDeleterPresentation> _view;
    std::optional<Source> _source;
    FileDeleterState _state;
    TaskHandle _handle;
    bool _busy = false;
};
TaskHandle GameSession::addFileDeleterTask(const ContentSet &content, float version) {
    require(usesGameplay(content), "File Deleter launch requires active gameplay content");
    auto task = std::make_unique<FileDeleterTask>(*this, content); auto *payload = task.get();
    const auto handle = _tasks->add("File_Deleter", version, std::move(task)); payload->bind(handle); return handle;
}
const FileDeleterState *GameSession::fileDeleter(TaskHandle handle) const {
    const auto entry = _tasks ? _tasks->find(handle) : nullptr;
    const auto *task = entry ? dynamic_cast<const FileDeleterTask *>(entry->task.get()) : nullptr;
    return task ? &task->state() : nullptr;
}
void GameSession::attachFileDeleter(TaskHandle handle, std::shared_ptr<FileDeleterPresentation> view) {
    const auto entry = _tasks ? _tasks->find(handle) : nullptr;
    auto *task = entry ? dynamic_cast<FileDeleterTask *>(entry->task.get()) : nullptr;
    require(task, "File Deleter handle is stale or foreign"); task->attach(std::move(view));
}
std::unique_ptr<FileTaskTargetCommit> GameSession::prepareFileDeleterTarget(TaskHandle handle,
    std::optional<std::string_view> address, std::int32_t memory, std::optional<FileTargetPosition> position) {
    auto entry = _tasks ? _tasks->find(handle) : nullptr;
    auto *task = entry ? dynamic_cast<FileDeleterTask *>(entry->task.get()) : nullptr;
    require(task, "File Deleter handle is stale or foreign");
    try { return task->prepareTarget(entry, address, memory, position); }
    catch (...) { task->retireAfterError(); throw; }
}
} // namespace HackerElite
