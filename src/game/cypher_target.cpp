// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/cypher_target.h"
#include "game/game_session.h"
#include <algorithm>
#include <limits>

namespace HackerElite {
struct CypherTargetState {
    const GameSession *owner;
    std::weak_ptr<TaskRegistry> registry;
    std::weak_ptr<CypherTargetPresentation> view;
    std::vector<std::string> route;
    AgentRegistration registration;
    std::uint64_t revision, epoch;
    bool standalone;
    std::optional<std::uint32_t> lanPage;
    bool live = true;
};
CypherTarget::~CypherTarget() { close(); }
CypherTarget &CypherTarget::operator=(CypherTarget &&other) noexcept {
    if (this != &other) {
        close();
        _state = std::move(other._state);
    }
    return *this;
}
void CypherTarget::close() noexcept {
    if (_state) _state->live = false;
    _state.reset();
}
bool GameSession::highSecurityRequired() const {
    if (!_state || _state->route.empty()) return false;
    const auto *computer = _state->computerAt(_state->route.back());
    if (computer && computer->layout == ComputerLayout::LanRouter) return lanMainServerPage() || lanAuthenticationPage();
    return computer && (computer->highSecurity || computer->security.type == 4 ||
        (_state->criminal && _state->criminal->host == computer->address));
}
bool GameSession::currentCypherTarget(const std::shared_ptr<CypherTargetState> &target) const {
    if (!target || !target->live || target->owner != this || target->registry.lock() != _tasks || !_state || !_state->bootComplete ||
        !_state->connected || _state->route.size() < 2 || target->revision != _revision ||
        target->route != _state->route || target->registration != _state->profile.registration ||
        !_authentication || !_authentication->checkActive() ||
        !_authentication->matchesWorld(_state->companyWorld, _state->initializedWorld, _state->criminal))
        return false;
    if (target->epoch != _accessEpoch && (!target->lanPage || !retainsLanPage(*target->lanPage)))
        return false;
    const auto *computer = _state->computerAt(_state->route.back());
    if (!computer || !cypherDifficulty()) return false;
    if (target->standalone) {
        if (computer->highSecurity || !_state->initializedWorld ||
            _state->initializedWorld->role(computer->address) != InitializedComputerRole::UplinkInternal ||
            !_remoteAccess || _remoteAccess->_access != SessionAuthentication::Access::Full ||
            !currentAuthentication(*_remoteAccess)) return false;
    } else {
        const auto *requirements = highSecurityRequirements(*_state);
        if (!requirements || std::ranges::none_of(*requirements, [](const auto &value) {
                return value.kind == SecurityChallengeKind::Cypher;
            })) return false;
    }
    const auto view = target->view.lock();
    return view && view->active() && view->unlocked() <= 420;
}
bool GameSession::currentCypherAuthentication(const SessionAuthentication &authentication) const {
    if (!authentication._cypherTarget) return true;
    if (!currentCypherTarget(authentication._cypherTarget)) return false;
    const auto view = authentication._cypherTarget->view.lock();
    return view && view->unlocked() == authentication._unlocked;
}
CypherTarget GameSession::openCypherTarget(std::shared_ptr<CypherTargetPresentation> view) {
    auto state = std::make_shared<CypherTargetState>(CypherTargetState{
        this, _tasks, std::move(view), _state ? _state->route : std::vector<std::string>{},
        _state ? _state->profile.registration : AgentRegistration{}, _revision, _accessEpoch, !highSecurityRequired(), {}});
    if (const auto *node = lanAuthenticationPage()) state->lanPage = node->id;
    if (!currentCypherTarget(state) || _accessEpoch == std::numeric_limits<std::uint64_t>::max())
        throw std::logic_error("Cypher target requires a current configured page");
    if (state->standalone && !permitsRemote(RemoteOperation::AdministerHost))
        throw std::logic_error("Administration cypher requires current admission");
    return CypherTarget(std::move(state));
}
std::optional<SessionAuthentication> GameSession::prepareCypherAuthentication(const CypherTarget &target) {
    if (!currentCypherTarget(target._state) || _accessEpoch == std::numeric_limits<std::uint64_t>::max())
        throw std::logic_error("Cypher authentication requires a current page");
    const auto view = target._state->view.lock();
    const auto unlocked = view->unlocked();
    std::optional<RemotePrincipal> principal;
    try {
        principal = _authentication->cypher(_state->computerAddressAt(_state->route.back()), unlocked, cypherDifficulty());
    } catch (...) {
        if (!_authentication->checkActive()) revokeAuthentication();
        throw;
    }
    if (!principal) return {};
    SessionAuthentication result(this, _revision, _accessEpoch, _state->profile.registration, _state->route, std::move(*principal));
    result._access = target._state->standalone ? SessionAuthentication::Access::Full : SessionAuthentication::Access::CypherChild;
    result._cypherTarget = target._state;
    result._unlocked = unlocked;
    if (!currentAuthentication(result)) throw std::runtime_error("Cypher authentication became stale");
    return result;
}
} // namespace HackerElite
