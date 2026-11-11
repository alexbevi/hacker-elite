// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/session_file_target.h"
#include "game/game_session.h"

namespace HackerElite {
struct SessionFileTarget::Data {
    GameSession *session;
    std::shared_ptr<SessionSecurity> security;
    std::shared_ptr<TaskRegistry> tasks;
    std::uint64_t revision, epoch, access;
    AgentRegistration registration;
    std::vector<std::string> route;
    RemotePrincipal principal;
    FileBank bank;
    TaskHandle selected;
    FileTargetOutcome outcome = FileTargetOutcome::NoTarget;
    std::unique_ptr<FileCopierTargetCommit> copier = {};
};
SessionFileTarget::SessionFileTarget(std::unique_ptr<Data> data) : _data(std::move(data)) {}
SessionFileTarget::SessionFileTarget(SessionFileTarget &&) noexcept = default;
SessionFileTarget &SessionFileTarget::operator=(SessionFileTarget &&) noexcept = default;
SessionFileTarget::~SessionFileTarget() = default;
FileTargetOutcome SessionFileTarget::outcome() const {
    if (!_data) throw std::logic_error("Consumed file target preparation");
    return _data->outcome;
}
SessionFileTarget GameSession::prepareRemoteFileTarget(std::optional<RemoteFileSelection> selection) {
    if (!_state || !_state->bootComplete || !security() || !_tasks || !_tasks->active() ||
        !permitsRemote(RemoteOperation::ListFiles))
        throw std::logic_error("File targeting requires current authorized remote access");
    const auto *host = _state->findHost(_state->route.back());
    const auto *principal = remotePrincipal();
    if (!host || !host->files || !principal) throw std::logic_error("Remote file bank is unavailable");
    host->files->validate();
    auto data = std::make_unique<SessionFileTarget::Data>(SessionFileTarget::Data{
        this, _security, _tasks, _revision, _security->_epoch, _accessEpoch, _state->profile.registration,
        _state->route, *principal, *host->files, _tasks->selected()});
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
    if (data->selected) {
        if (fileCopier(data->selected)) {
            data->copier = prepareFileCopierTarget(data->selected, host->address, start, selection->position);
            data->outcome = data->copier ? FileTargetOutcome::Copier : FileTargetOutcome::CopyUnavailable;
            return SessionFileTarget(std::move(data));
        }
        if (!tutorial(data->selected) && !passwordBreaker(data->selected) && !traceTracker(data->selected))
            throw std::runtime_error("Selected task does not support file targeting");
        // These native tasks ignore a DataBank target. Keep typed identities
        // instead of retaining native untyped pointers.
        data->outcome = FileTargetOutcome::Ignored;
    }
    return SessionFileTarget(std::move(data));
}
void GameSession::commitRemoteFileTarget(SessionFileTarget &target) {
    if (!target._data) throw std::logic_error("Consumed file target preparation");
    const auto &d = *target._data;
    const auto *principal = remotePrincipal();
    const auto *host =
        _state && _state->connected && !_state->route.empty() ? _state->findHost(_state->route.back()) : nullptr;
    if (d.session != this || !_state || !_state->bootComplete || _revision != d.revision || _accessEpoch != d.access ||
        _security != d.security || _tasks != d.tasks || !security() || _security->_epoch != d.epoch ||
        !_tasks->active() || _tasks->selected() != d.selected || (d.selected && !_tasks->record(d.selected)) ||
        _state->route != d.route || _state->profile.registration != d.registration || !principal ||
        *principal != d.principal || !host || !host->files || *host->files != d.bank) {
        target._data.reset();
        throw std::logic_error("File target preparation is stale or inactive");
    }
    if (d.outcome == FileTargetOutcome::Ignored) _tasks->completeTarget(d.selected);
    try {
        if (d.copier) d.copier->commit();
    } catch (...) {
        target._data.reset();
        throw;
    }
    target._data.reset();
}
} // namespace HackerElite
