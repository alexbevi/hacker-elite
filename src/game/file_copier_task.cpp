// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/file_copier_task.h"
#include "game/game_session.h"
#include "resources/gateway_definitions.h"

namespace HackerElite {
namespace {
void require(bool value, const char *message) {
    if (!value) throw std::runtime_error(message);
}
struct TargetCommit final : FileCopierTargetCommit {
    std::function<void()> operation;
    explicit TargetCommit(std::function<void()> value) : operation(std::move(value)) {}
    void commit() override {
        require(bool(operation), "Consumed File Copier target");
        auto pending = std::move(operation);
        pending();
    }
};
struct Source {
    std::string host;
    std::int32_t memory;
};
} // namespace
class GameSession::FileCopierTask final : public Task {
  public:
    FileCopierTask(GameSession &session, const ContentSet &content, const GatewayDefinitions &gateways)
        : _session(session), _content(content), _gateways(gateways), _registry(session._tasks),
          _sessionRevision(session._revision), _token(std::make_shared<std::atomic_bool>(false)),
          _rule(std::make_unique<FileCopierRule>(content, _token)) {}
    void bind(TaskHandle handle) noexcept { _handle = handle; }
    void cancel() noexcept override { _token->store(true); }
    const FileCopierState &state() const { return _state; }
    bool current() const {
        const auto registry = _registry.lock();
        return !_token->load() && registry && registry == _session._tasks && registry->active() && _session._state &&
               _session._state->bootComplete && _session._revision == _sessionRevision &&
               registry->record(_handle).has_value();
    }
    void attach(std::shared_ptr<FileCopierPresentation> view) {
        require(current() && _serial != UINT64_MAX, "File Copier attachment is stale");
        _view = std::move(view);
        ++_serial;
    }
    const FileBank *sourceBank() const {
        const auto *host = _source && _session._state ? _session._state->findHost(_source->host) : nullptr;
        return host && host->files ? &*host->files : nullptr;
    }
    const FileInstance *sourceFile() const {
        const auto *bank = sourceBank();
        return bank ? bank->atMemory(_source->memory) : nullptr;
    }
    FileCopierSource sourceFacts() const { return {bool(_source), bool(_source), bool(sourceFile())}; }
    bool sameSource(const std::optional<FileInstance> &before) const {
        const auto *now = sourceFile();
        return before ? now && *now == *before : !now;
    }
    void tick(std::int32_t units) override {
        if (!current()) return;
        require(!_busy && _serial != UINT64_MAX, "File Copier work is reentered or exhausted");
        _busy = true;
        struct Leave {
            bool &busy;
            ~Leave() { busy = false; }
        } leave{_busy};
        const auto serial = _serial;
        const auto view = _view.lock();
        const bool visible = view && view->active();
        const auto *file = sourceFile();
        const auto before = file ? std::optional(*file) : std::nullopt;
        auto registry = _registry.lock();
        const auto selected = registry->selected();
        const bool eligible = registry->isLastTarget(_handle);
        const auto result = _rule->advance(_state, sourceFacts(), {units, visible, _session._state->connected});
        const bool retire = result.action == FileCopierAction::Retire;
        const bool pickup =
            visible && !retire && eligible &&
            (result.state.phase == FileCopierPhase::Source || result.state.phase == FileCopierPhase::Destination);
        std::unique_ptr<FileCopierPresentationCommit> presentation;
        if (visible) {
            presentation =
                view->prepare({_state, result.state, FileCopierChangeKind::Work, {}, pickup, retire, result.action});
            require(bool(presentation), "Missing File Copier presentation preparation");
        }
        require(current() && serial == _serial && sameSource(before) && _view.lock() == view &&
                    (!view || view->active() == visible) && registry->selected() == selected &&
                    registry->isLastTarget(_handle) == eligible,
                "File Copier work preparation is stale");
        if (retire) require(registry->remove(_handle), "File Copier disappeared during retirement");
        else if (pickup) registry->select(_handle);
        _state = result.state;
        if (result.action == FileCopierAction::ClearSource) _source.reset();
        ++_serial;
        if (presentation) presentation->publish();
    }
    std::unique_ptr<FileCopierTargetCommit> prepareTarget(std::shared_ptr<TaskRegistry::Entry> entry,
                                                          std::string_view address, std::int32_t memory,
                                                          std::optional<FileCopierPosition> position) {
        require(current() && !_busy && _serial != UINT64_MAX, "File Copier target is stale or reentered");
        _busy = true;
        struct Leave {
            bool &busy;
            ~Leave() { busy = false; }
        } leave{_busy};
        const auto *host = _session._state->findHost(address);
        require(host && host->files, "File Copier target bank is missing");
        const auto &bank = *host->files;
        const auto *gateway = _gateways.find(_session._state->gateway.definition);
        require(gateway && gateway->bandwidth > 0, "Current File Copier gateway definition is missing");
        const auto *file = bank.atMemory(memory);
        const auto *source = sourceFile();
        const auto sourceBefore = source ? std::optional(*source) : std::nullopt;
        const bool free = source && bank.placement(source->data, memory) == FileBank::Placement::Free;
        auto rule =
            std::make_shared<std::unique_ptr<FileCopierRule>>(std::make_unique<FileCopierRule>(_content, _token));
        const auto result = (*rule)->target(
            _state, sourceFacts(), {FileCopierTargetKind::Bank, bool(file), free, file ? file->data.size : 0},
            {static_cast<std::int32_t>(_session._state->gateway.modem), gateway->bandwidth});
        // Placement/attachment needs the separate checked publication in T9c/T10.
        if (result.action == FileCopierAction::Store || result.action == FileCopierAction::Attach) return {};
        auto nextSource = _source;
        if (result.action == FileCopierAction::BindSource) nextSource = Source{std::string(address), memory};
        if (result.action == FileCopierAction::ClearSource) nextSource.reset();
        const auto serial = _serial;
        const auto view = _view.lock();
        const bool visible = view && view->active();
        const auto modem = _session._state->gateway.modem;
        const auto definition = _session._state->gateway.definition;
        auto presentation = std::make_shared<std::unique_ptr<FileCopierPresentationCommit>>();
        if (visible) {
            *presentation = view->prepare({_state, result.state, FileCopierChangeKind::Target,
                                           result.action == FileCopierAction::BindSource ? position : std::nullopt,
                                           false, result.action == FileCopierAction::Retire, result.action});
            require(bool(*presentation), "Missing File Copier target presentation");
        }
        // A deferred command retains its payload even if publication removes it.
        return std::make_unique<TargetCommit>([this, entry = std::move(entry), result, serial, view, visible, modem,
                                               definition, sourceBefore, nextSource = std::move(nextSource), rule,
                                               presentation]() mutable {
            require(current() && serial == _serial && sameSource(sourceBefore) && _view.lock() == view &&
                        (!view || view->active() == visible) && _registry.lock()->selected() == _handle &&
                        _session._state->gateway.modem == modem && _session._state->gateway.definition == definition,
                    "File Copier target preparation is stale");
            auto registry = _registry.lock();
            if (result.action == FileCopierAction::Retire)
                require(registry->remove(_handle), "File Copier disappeared during target retirement");
            else registry->completeTarget(_handle);
            _source.swap(nextSource);
            _state = result.state;
            _rule.swap(*rule);
            ++_serial;
            if (*presentation) (*presentation)->publish();
        });
    }
    void retireAfterError() noexcept {
        if (auto registry = _registry.lock()) {
            try {
                if (registry->record(_handle)) {
                    if (registry->active()) registry->remove(_handle);
                    else registry->cancel();
                }
            } catch (...) {
                registry->cancel();
            }
        }
    }

  private:
    GameSession &_session;
    const ContentSet &_content;
    const GatewayDefinitions _gateways;
    std::weak_ptr<TaskRegistry> _registry;
    std::uint64_t _sessionRevision, _serial = 0;
    std::shared_ptr<std::atomic_bool> _token;
    std::unique_ptr<FileCopierRule> _rule;
    std::weak_ptr<FileCopierPresentation> _view;
    std::optional<Source> _source;
    FileCopierState _state;
    TaskHandle _handle;
    bool _busy = false;
};
TaskHandle GameSession::addFileCopierTask(const ContentSet &content, float version,
                                          const GatewayDefinitions &gateways) {
    require(usesGameplay(content), "File Copier launch requires active gameplay content");
    auto task = std::make_unique<FileCopierTask>(*this, content, gateways);
    auto *payload = task.get();
    const auto handle = _tasks->add("File_Copier", version, std::move(task));
    payload->bind(handle);
    return handle;
}
const FileCopierState *GameSession::fileCopier(TaskHandle handle) const {
    const auto entry = _tasks ? _tasks->find(handle) : nullptr;
    const auto *task = entry ? dynamic_cast<const FileCopierTask *>(entry->task.get()) : nullptr;
    return task ? &task->state() : nullptr;
}
void GameSession::attachFileCopier(TaskHandle handle, std::shared_ptr<FileCopierPresentation> view) {
    const auto entry = _tasks ? _tasks->find(handle) : nullptr;
    auto *task = entry ? dynamic_cast<FileCopierTask *>(entry->task.get()) : nullptr;
    require(task, "File Copier handle is stale or foreign");
    task->attach(std::move(view));
}
std::unique_ptr<FileCopierTargetCommit>
GameSession::prepareFileCopierTarget(TaskHandle handle, std::string_view address, std::int32_t memory,
                                     std::optional<FileCopierPosition> position) {
    auto entry = _tasks ? _tasks->find(handle) : nullptr;
    auto *task = entry ? dynamic_cast<FileCopierTask *>(entry->task.get()) : nullptr;
    require(task, "File Copier handle is stale or foreign");
    try {
        return task->prepareTarget(entry, address, memory, position);
    } catch (...) {
        task->retireAfterError();
        throw;
    }
}
} // namespace HackerElite
