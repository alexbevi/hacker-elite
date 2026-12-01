// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/session_file_target.h"
#include "game/game_session.h"
#include <algorithm>

namespace HackerElite {
struct SessionFileTarget::Data {
    struct Remote {
        struct LogUpdate {
            std::uint32_t date;
            std::optional<AccessLogBank> before, after;
        };
        std::shared_ptr<SessionSecurity> security;
        std::uint64_t epoch, access;
        std::vector<std::string> route;
        std::optional<RemotePrincipal> principal;
        std::optional<std::uint32_t> retainedLanOwner;
        std::optional<LogUpdate> logs = {};
    };
    GameSession *session;
    std::shared_ptr<TaskRegistry> tasks;
    std::uint64_t revision;
    AgentRegistration registration;
    FileBank bank;
    TaskHandle selected;
    std::optional<Remote> remote;
    FileTargetOutcome outcome = FileTargetOutcome::NoTarget;
    std::unique_ptr<FileTaskTargetCommit> task = {};
};
SessionFileTarget::SessionFileTarget(std::unique_ptr<Data> data) : _data(std::move(data)) {}
SessionFileTarget::SessionFileTarget(SessionFileTarget &&) noexcept = default;
SessionFileTarget &SessionFileTarget::operator=(SessionFileTarget &&) noexcept = default;
SessionFileTarget::~SessionFileTarget() = default;
FileTargetOutcome SessionFileTarget::outcome() const {
    if (!_data) throw std::logic_error("Consumed file target preparation");
    return _data->outcome;
}
const FileBank *SessionFileTarget::bankAfter() const {
    if (!_data) throw std::logic_error("Consumed file target preparation");
    return _data->task ? _data->task->bankAfter() : nullptr;
}
void GameSession::recordFileServerEntry(const RetainedLanMenuChoice *choice) {
    if (!_security || !(choice ? permitsRetainedLanEntry(*choice, RemoteOperation::ListFiles) :
                                 permitsRemote(RemoteOperation::ListFiles)))
        throw std::logic_error("File-server entry requires current remote access");
    if (!_state->companyWorld) return;
    const auto address = _state->computerAddressAt(_state->route.back());
    auto &computers = _state->companyWorld->computers;
    const auto computer = std::ranges::find(computers, address, &SessionComputer::address);
    if (computer == computers.end() || !computer->logs) return;

    auto candidate = *_state;
    _security->_logs.evaluate(candidate, AccessLogEvent::FileServer);
    computer->logs.swap(candidate.companyWorld->computers[computer - computers.begin()].logs);
}
void GameSession::prepareFileTaskTarget(SessionFileTarget &target, FileSelection selection,
                                        std::optional<std::string_view> address) {
    auto &data = *target._data;
    if (!data.selected) return;
    if (voiceAnalyser(data.selected)) {
        data.task = prepareVoiceAnalyserTarget(data.selected, address, selection.memoryStart, selection.position);
        data.outcome = FileTargetOutcome::VoiceAnalyser;
        return;
    }
    if (fileCopier(data.selected)) {
        data.task = prepareFileCopierTarget(data.selected, address, selection.memoryStart, selection.position);
        data.outcome = FileTargetOutcome::Copier;
        return;
    }
    if (decrypter(data.selected)) {
        data.task = prepareDecrypterTarget(data.selected, address, selection.memoryStart, selection.position);
        data.outcome = FileTargetOutcome::Decrypter;
        return;
    }
    if (fileDeleter(data.selected)) {
        data.task = prepareFileDeleterTarget(data.selected, address, selection.memoryStart, selection.position);
        data.outcome = FileTargetOutcome::Deleter;
        return;
    }
    if (!tutorial(data.selected) && !passwordBreaker(data.selected) && !traceTracker(data.selected) && !decypher(data.selected) && !logDeleter(data.selected) && !securityDisable(data.selected))
        throw std::runtime_error("Selected task does not support file targeting");
    // These native tasks ignore a DataBank target. Keep typed identities
    // instead of retaining native untyped pointers.
    data.outcome = FileTargetOutcome::Ignored;
}
bool GameSession::canTargetRetainedLanFileRow(std::uint32_t owner) {
    return retainsLanPage(owner) && lanMainServerPage() && !remotePrincipal();
}
SessionFileTarget GameSession::prepareRemoteFileTarget(std::optional<FileSelection> selection,
                                                      std::optional<std::uint32_t> retainedLanOwner) {
    if (!_state || !_state->bootComplete || !security() || !_tasks || !_tasks->active() ||
        !(retainedLanOwner ? canTargetRetainedLanFileRow(*retainedLanOwner) : permitsRemote(RemoteOperation::ListFiles)))
        throw std::logic_error("File targeting requires current authorized remote access");
    const auto *host = _state->findHost(_state->computerAddressAt(_state->route.back()));
    const auto *principal = remotePrincipal();
    if (!host || !host->files || (!retainedLanOwner && !principal))
        throw std::logic_error("Remote file bank is unavailable");
    host->files->validate();
    auto data = std::make_unique<SessionFileTarget::Data>(SessionFileTarget::Data{
        this, _tasks, _revision, _state->profile.registration, *host->files, _tasks->selected(),
        SessionFileTarget::Data::Remote{_security, _security->_epoch, _accessEpoch, _state->route,
            principal ? std::optional(*principal) : std::nullopt, retainedLanOwner}});
    const auto computer = _security->_computers.find(host->address);
    if (computer == _security->_computers.end() || !computer->second)
        throw std::logic_error("Selected security rule does not describe the file target");
    if (!_security->_rule.fileTargetAllowed(*computer->second)) {
        data->outcome = FileTargetOutcome::FirewallDenied;
        return SessionFileTarget(std::move(data));
    }
    if (!selection) return SessionFileTarget(std::move(data));
    const auto &bank = data->bank;
    const auto start = selection->memoryStart;
    if (start < 0 || std::size_t(start) >= bank.memory().size())
        throw std::invalid_argument("File target memory is stale or outside the bank");
    const auto *file = bank.atMemory(start);
    if ((selection->file && (!file || file->id != *selection->file)) || (!selection->file && file) ||
        (start && bank.memory()[start] == bank.memory()[start - 1]))
        throw std::invalid_argument("File target does not identify the current memory interval");
    auto &logs = _security->_logs;
    if (const auto *server = _state->findComputer(host->address);
        server && selection->serverRow && logs.supportsFileRows()) {
        auto candidate = *_state;
        logs.evaluate(candidate, AccessLogEvent::FileRow, {.fileRow = *selection->serverRow,
            .fileTitle = file ? std::optional(file->data.title) : std::nullopt});
        const auto &before = server->logs;
        const auto &after = candidate.findComputer(host->address)->logs;
        if (before != after) data->remote->logs.emplace(_state->date, before, after);
    }
    SessionFileTarget result(std::move(data));
    prepareFileTaskTarget(result, *selection, host->address);
    return result;
}
SessionFileTarget GameSession::prepareGatewayFileTarget(FileSelection selection) {
    if (!_state || !_state->bootComplete || !_tasks || !_tasks->active())
        throw std::logic_error("File targeting requires an active booted session");
    const auto &bank = _state->gateway.files;
    bank.validate();
    const auto *file = bank.atMemory(selection.memoryStart);
    if (selection.memoryStart < -1 || (selection.file && (!file || file->id != *selection.file)) ||
        (!selection.file && file))
        throw std::invalid_argument("Gateway file target does not identify the displayed memory slot");
    SessionFileTarget result(std::make_unique<SessionFileTarget::Data>(
        SessionFileTarget::Data{this, _tasks, _revision, _state->profile.registration, bank, _tasks->selected(), {}}));
    prepareFileTaskTarget(result, selection, {});
    return result;
}
void GameSession::commitFileTarget(SessionFileTarget &target) {
    if (!target._data) throw std::logic_error("Consumed file target preparation");
    auto &d = *target._data;
    bool current = d.session == this && _state && _state->bootComplete && _revision == d.revision &&
                   _tasks == d.tasks && _tasks->active() && _tasks->selected() == d.selected &&
                   (!d.selected || _tasks->record(d.selected)) && _state->profile.registration == d.registration;
    SessionComputer *logComputer = nullptr;
    if (current && d.remote) {
        const auto &remote = *d.remote;
        const auto *principal = remotePrincipal();
        const bool authorized = remote.retainedLanOwner ? canTargetRetainedLanFileRow(*remote.retainedLanOwner) :
            principal && remote.principal && *principal == *remote.principal;
        const auto *host =
            _state->connected && !_state->route.empty() ? _state->findHost(_state->computerAddressAt(_state->route.back())) : nullptr;
        current = _accessEpoch == remote.access && _security == remote.security && security() &&
                  _security->_epoch == remote.epoch && _state->route == remote.route && authorized &&
                  host && host->files && *host->files == d.bank;
        if (current && remote.logs) {
            if (_state->companyWorld) {
                auto &computers = _state->companyWorld->computers;
                const auto found = std::ranges::find(computers, host->address, &SessionComputer::address);
                if (found != computers.end()) logComputer = &*found;
            }
            current = logComputer && _security->_logs.checkActive() && _state->date == remote.logs->date &&
                      logComputer->logs == remote.logs->before;
        }
    } else if (current) current = _state->gateway.files == d.bank;
    if (!current) {
        target._data.reset();
        throw std::logic_error("File target preparation is stale or inactive");
    }
    if (d.outcome == FileTargetOutcome::Ignored) _tasks->completeTarget(d.selected);
    try {
        if (d.task) d.task->commit();
        static_assert(noexcept(logComputer->logs.swap(d.remote->logs->after)));
        if (logComputer) logComputer->logs.swap(d.remote->logs->after);
    } catch (...) {
        target._data.reset();
        throw;
    }
    target._data.reset();
}
} // namespace HackerElite
