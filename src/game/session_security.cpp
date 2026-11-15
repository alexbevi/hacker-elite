// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/session_security.h"
#include "debug/log.h"
#include "game/game_session.h"
#include "game/access_codes.h"
#include "game/session_creation.h"
#include <algorithm>
#include <limits>
#include <type_traits>

namespace HackerElite {
SessionState prepareWorldSchedule(const ContentSet &content, const SessionState &state, bool newWorld,
                                 ScriptCancellation cancellation) {
    if (cancellation && cancellation->load()) throw std::runtime_error("World schedule preparation cancelled");
    state.validate(content);
    if (!state.loanInterestNext || !state.missionBoard)
        throw std::runtime_error("World schedule requires prepared interest and board facts");
    auto result = state;
    if (!result.worldSchedule) result.worldSchedule.emplace();
    const auto has = [&](WorldEventKind kind) {
        return std::ranges::any_of(result.worldSchedule->events, [&](const auto &event) { return event.kind == kind; });
    };
    if (state.companyWorld && !has(WorldEventKind::MissionGeneration)) {
        MissionGeneration generation(content, cancellation);
        result.worldSchedule->insert(WorldEventKind::MissionGeneration, generation.nextDeadline(state.date, newWorld));
    }
    if (!has(WorldEventKind::OfferExpiry)) {
        MissionExpiry expiry(content, cancellation);
        result.worldSchedule->insert(WorldEventKind::OfferExpiry, expiry.nextDeadline(state.date, newWorld));
    }
    if (!has(WorldEventKind::LoanInterest))
        result.worldSchedule->insert(WorldEventKind::LoanInterest, *state.loanInterestNext);
    result.validate(content);
    return result;
}
struct SessionSecurity::Connection {
    std::vector<std::string> route;
    AgentRegistration registration;
    SessionSecuritySnapshot snapshot;
};
struct SessionSecurityChange::Data {
    GameSession *session;
    SecurityEvent event;
    std::shared_ptr<SessionSecurity> owner;
    std::uint64_t revision, epoch, access;
    std::unique_ptr<SessionState> before, after;
    std::unique_ptr<SessionSecurity::Connection> connection;
    std::vector<std::int32_t> accounts;
    bool world = false, dispatchAllowed = false, caught = false;
    std::uint32_t completed = 0;
    std::vector<std::uint8_t> original;
    SecurityCaughtOutcome outcome = SecurityCaughtOutcome::None;
    std::optional<std::size_t> target;
};
SessionSecurity::SessionSecurity(const ContentSet &content, const SessionState &state, ScriptCancellation cancellation)
    : _cancellation(std::move(cancellation)), _rule(content, _cancellation), _content(&content),
      _mail(content, _cancellation), _loanTerms(content, _cancellation), _interest(content, _loanTerms, _cancellation),
      _generation(content, _cancellation), _expiry(content, _cancellation), _bank(state.account.bank) {
    for (const auto &host : state.hosts) {
        const auto *facts = state.findComputer(host.address);
        _computers.emplace(host.address, _rule.describe(host.address, _bank, facts ? &facts->security : nullptr));
    }
}
SessionSecurity::~SessionSecurity() = default;
void SessionSecurity::cancel() noexcept {
    _rule.cancel();
    _mail.cancel();
    _interest.cancel();
    _generation.cancel();
    _expiry.cancel();
    _loanTerms.cancel();
    _connection.reset();
}
void SessionSecurity::prepareInterest(SessionState &after) {
    if (!after.loanInterestNext || !after.mail || !_interest.checkActive())
        throw std::runtime_error("Interest dispatch requires initialized active rules");
    try {
        const auto *bank = after.findHost(after.account.bank);
        if (!bank) throw std::runtime_error("Interest account bank is missing");
        auto result = _interest.evaluate({after.account.loan, *after.loanInterestNext, after.account.bank,
                                         after.account.number, bank->name});
        if (result.charge) {
            if (after.messages.size() >= 256 || after.mail->nextMessageId == UINT32_MAX)
                throw std::runtime_error("Interest notice exceeds inbox capacity or identity range");
            auto sender = queryComputerName(*_content, bank->name, _cancellation);
            if (sender.empty()) throw std::runtime_error("Interest bank has no canonical computer name");
            after.account.loan = result.charge->loan;
            after.messages.push_back({after.mail->nextMessageId++, after.date, "PLAYER", bank->name,
                                      std::move(result.charge->subject), std::move(result.charge->body), {}, {},
                                      std::move(sender)});
        }
        after.loanInterestNext = result.nextDeadline;
        after.validate(*_content);
        if (!_interest.checkActive()) throw std::runtime_error("Interest dispatch is inactive");
    } catch (...) {
        _interest.cancel();
        throw;
    }
}
void SessionSecurity::prepareEvents(SessionState &after) {
    if (!after.worldSchedule) throw std::runtime_error("World dispatch requires a prepared schedule");
    // Pending callbacks see a valid candidate without a half-detached queue.
    // The complete queue is validated and published with all of their effects.
    auto schedule = std::move(*after.worldSchedule);
    after.worldSchedule.reset();
    for (unsigned pass = 0; pass < 2; ++pass) {
        const auto oldCount = schedule.events.size();
        const auto due = schedule.detachDue(after.date);
        for (const auto &event : due) {
            if (event.kind == WorldEventKind::LoanInterest) {
                after.loanInterestNext = event.date;
                prepareInterest(after);
                schedule.insert(event.kind, *after.loanInterestNext);
            } else if (event.kind == WorldEventKind::MissionGeneration) {
                after = _generation.generate(after);
                schedule.insert(event.kind, _generation.nextDeadline(event.date));
            } else {
                after = _expiry.expire(after);
                schedule.insert(event.kind, _expiry.nextDeadline(event.date));
            }
        }
        if (oldCount - due.size() == schedule.events.size()) break;
    }
    after.worldSchedule = std::move(schedule);
    after.validate(*_content);
}
SessionSecurityChange::SessionSecurityChange(std::unique_ptr<Data> data) : _data(std::move(data)) {}
void SessionSecurity::connectionChanged() noexcept {
    _connection.reset();
    if (_epoch != UINT64_MAX) ++_epoch;
}
SessionSecurityChange::SessionSecurityChange(SessionSecurityChange &&) noexcept = default;
SessionSecurityChange &SessionSecurityChange::operator=(SessionSecurityChange &&) noexcept = default;
SessionSecurityChange::~SessionSecurityChange() = default;
const SessionState &SessionSecurityChange::state() const {
    if (!_data) throw std::logic_error("Consumed security preparation");
    return *_data->after;
}
bool SessionSecurityChange::caught() const { return _data && _data->caught; }
bool SessionSecurityChange::dispatchesWorld() const {
    if (!_data) throw std::logic_error("Consumed world preparation");
    return _data->world;
}
std::uint32_t SessionSecurityChange::completedMissions() const {
    if (!_data) throw std::logic_error("Consumed world preparation");
    return _data->completed;
}
SecurityCaughtOutcome SessionSecurityChange::outcome() const {
    if (!_data) throw std::logic_error("Consumed security preparation");
    return _data->outcome;
}
const std::vector<std::int32_t> &SessionSecurityChange::accounts() const {
    if (!_data) throw std::logic_error("Consumed security preparation");
    return _data->accounts;
}
bool GameSession::currentSecurity(const SessionSecurityChange &change) const {
    if (!change._data) return false;
    const auto &d = *change._data;
    if (!_state || !_authentication || !_authentication->matchesWorld(_state->companyWorld) ||
        !_state->bootComplete || d.session != this || d.owner != _security || d.revision != _revision ||
        d.epoch != _security->_epoch || d.access != _accessEpoch || _state->connected != d.before->connected ||
        _state->route != d.before->route || _state->profile.registration != d.before->profile.registration ||
        _state->codes != d.before->codes || _state->date != d.before->date ||
        _state->worldNextUpdate != d.before->worldNextUpdate ||
        _state->randomSeed != d.before->randomSeed || _state->account.bank != d.before->account.bank)
        return false;
    if (d.world) {
        auto current = *_state;
        current.generation = d.before->generation;
        if (encodeSessionRecord(current, *d.owner->_content) != d.original) return false;
    }
    if (!d.dispatchAllowed && d.event == SecurityEvent::Update &&
        ((_state->mail && !_state->mail->pending.empty()) ||
         (_state->worldSchedule && !_state->worldSchedule->events.empty() &&
          _state->date > _state->worldSchedule->events.front().date))) return false;
    for (const auto &address : d.before->route)
        if (!_state->findHost(address)) return false;
    return !d.target || (*d.target < _state->hosts.size() &&
                         _state->hosts[*d.target].address == d.before->hosts[*d.target].address &&
                         _state->hosts[*d.target].recentHacks == d.before->hosts[*d.target].recentHacks);
}
const SessionSecuritySnapshot *GameSession::security() {
    if (!_state || !_security || !_authentication || !_authentication->matchesWorld(_state->companyWorld) ||
        !_state->connected || !_security->_connection || !_security->_rule.checkActive())
        return nullptr;
    const auto &binding = *_security->_connection;
    if (binding.route != _state->route || binding.registration != _state->profile.registration ||
        _security->_bank != _state->account.bank)
        return nullptr;
    return &binding.snapshot;
}
SessionSecurityChange GameSession::prepareSecurity(SecurityEvent event) {
    if (!_state) throw std::logic_error("Security preparation requires a live session");
    if (event == SecurityEvent::Connect && security())
        throw std::logic_error("Security connection is already initialized");
    std::string login;
    if (event == SecurityEvent::Login) {
        const auto *principal = remotePrincipal();
        if (!principal) throw std::logic_error("Security login event requires accepted authentication");
        login = principal->name;
    }
    return prepareSecurity(event, *_state, std::move(login));
}
SessionSecurityChange GameSession::prepareWorldUpdate() {
    if (!_state) throw std::logic_error("World update requires a live session");
    return prepareSecurity(SecurityEvent::Update, *_state, {}, true);
}
SessionSecurityChange GameSession::prepareSecurity(SecurityEvent event, const SessionState &source, std::string login, bool world) {
    if (!_state || !_state->bootComplete || !_security || !_authentication || !_authentication->checkActive() ||
        !_security->_rule.checkActive() || _security->_epoch == UINT64_MAX || _accessEpoch == UINT64_MAX ||
        source.account.bank != _security->_bank || !_authentication->matchesWorld(source.companyWorld))
        throw std::logic_error("Security preparation requires a live supported session");
    if (event == SecurityEvent::Disconnect)
        throw std::invalid_argument("Disconnect security teardown follows connection publication");
    if (!world && event == SecurityEvent::Update &&
        ((source.mail && !source.mail->pending.empty()) ||
         (source.worldSchedule && !source.worldSchedule->events.empty() &&
          source.date > source.worldSchedule->events.front().date)))
        throw std::logic_error("Queued mail or due events require a prepared world update");
    const auto owner = _security;
    if (event != SecurityEvent::Connect && source.connected && !security())
        throw std::logic_error("Security event does not match the connection lifetime");
    auto data = std::make_unique<SessionSecurityChange::Data>();
    data->session = this;
    data->event = event;
    data->owner = owner;
    data->revision = _revision;
    data->epoch = owner->_epoch;
    data->access = _accessEpoch;
    data->before = std::make_unique<SessionState>(*_state);
    data->after = std::make_unique<SessionState>(source);
    data->dispatchAllowed = world;
    const auto recipients = [&] {
        if (!world || data->after->worldNextUpdate == source.worldNextUpdate) return;
        // Idle frames observe only security. Encode the complete-world guard when
        // the selected rule advances its dispatch cursor, before recipients run.
        data->world = true;
        data->original = encodeSessionRecord(*data->before, *owner->_content);
        if (!owner->_generation.checkActive() || !owner->_interest.checkActive() || !owner->_expiry.checkActive())
            throw std::runtime_error("World event rules are inactive");
        auto delivered = owner->_mail.prepare(*data->after);
        data->completed = delivered.completed;
        *data->after = std::move(delivered.state);
        owner->prepareEvents(*data->after);
    };
    const auto &before = source;
    if (!source.connected) {
        if (event != SecurityEvent::Update) throw std::logic_error("Security event requires a connected target");
        data->after->worldNextUpdate = owner->_rule.idle(source.date, source.worldNextUpdate);
        recipients();
        return SessionSecurityChange(std::move(data));
    }
    if (source.route.size() < 2) throw std::logic_error("Security route requires a remote target");
    const auto computer = owner->_computers.find(before.route.back());
    if (computer == owner->_computers.end() || !computer->second)
        throw std::runtime_error("Selected security rule does not describe this target");
    const auto target =
        std::ranges::find_if(before.hosts, [&](const auto &host) { return host.address == before.route.back(); });
    if (target == before.hosts.end()) throw std::logic_error("Security target is missing");
    data->target = static_cast<std::size_t>(target - before.hosts.begin());
    for (const auto &address : before.route) {
        std::int32_t best = -1;
        for (const auto &stored : before.codes) {
            if (stored.address != address) continue;
            const auto parsed = parseAccessCode(stored.value);
            if (!parsed) continue;
            std::optional<RemotePrincipal> account;
            try {
                account =
                    _authentication->authenticate(address, parsed->key, parsed->code, before.profile.registration.name,
                                                  before.profile.registration.password);
            } catch (...) {
                if (!_authentication->checkActive()) revokeAuthentication();
                throw;
            }
            if (account && (best == -1 || account->security < best)) best = account->security;
        }
        data->accounts.push_back(best);
    }
    SecurityContext context{*computer->second, data->accounts, before.date, std::move(login)};
    SecurityState progress;
    if (event != SecurityEvent::Connect && owner->_connection) progress = owner->_connection->snapshot.progress;
    progress.nextUpdate = source.worldNextUpdate;
    auto result = owner->_rule.evaluate(event, context, progress, SessionRandom(before.randomSeed));
    data->caught = result.caught;
    if (result.caught && event != SecurityEvent::Update)
        throw std::runtime_error("Caught security consequences require a world update");
    if (result.caught) {
        const auto caught = owner->_rule.caught(context.computer.action, target->recentHacks);
        if (caught.outcome == SecurityCaughtOutcome::Unsupported)
            throw std::runtime_error("Selected security rule requires unsupported caught-hack consequences");
        data->outcome = caught.outcome;
        data->after->hosts[*data->target].recentHacks = caught.counters;
    }
    if (data->outcome == SecurityCaughtOutcome::Disconnect) {
        result = owner->_rule.evaluate(SecurityEvent::Disconnect, context, result.state, result.random);
        data->after->route = {"127.0.0.1"};
        data->after->connected = false;
    } else {
        data->connection = std::make_unique<SessionSecurity::Connection>(
            SessionSecurity::Connection{before.route, before.profile.registration, {result.state, result.remaining}});
    }
    data->after->worldNextUpdate = result.state.nextUpdate;
    data->after->randomSeed = result.random.state();
    recipients();
    SessionSecurityChange change(std::move(data));
    if (!currentSecurity(change)) throw std::runtime_error("Security context changed during preparation");
    return change;
}
void GameSession::commitSecurity(SessionSecurityChange &change) {
    if (!currentSecurity(change) || !_authentication || !_authentication->checkActive() ||
        !_security->_rule.checkActive() ||
        (change._data->dispatchAllowed && (!_security->_mail.active() || !_security->_interest.checkActive() ||
                                !_security->_generation.checkActive() || !_security->_expiry.checkActive())))
        throw std::logic_error("Security preparation is stale, consumed or inactive");
    auto &d = *change._data;
    if (d.world) {
        using std::swap;
        static_assert(std::is_nothrow_swappable_v<SessionAccount> && std::is_nothrow_swappable_v<SessionMailState>);
        static_assert(std::is_nothrow_swappable_v<SessionMissionBoard> &&
                      std::is_nothrow_swappable_v<WorldSchedule> && std::is_nothrow_swappable_v<FileBank>);
        swap(_state->account, d.after->account);
        _state->messages.swap(d.after->messages);
        _state->missions.swap(d.after->missions);
        _state->mail.swap(d.after->mail);
        _state->missionBoard.swap(d.after->missionBoard);
        _state->worldSchedule.swap(d.after->worldSchedule);
        _state->loanInterestNext = d.after->loanInterestNext;
        _state->uplinkRating = d.after->uplinkRating;
        _state->neuromancerRating = d.after->neuromancerRating;
        _state->creditRating = d.after->creditRating;
        for (std::size_t i = 0; i < _state->hosts.size(); ++i) {
            _state->hosts[i].display = d.after->hosts[i].display;
            // Preserve the host and optional FileBank addresses borrowed by UI
            // pages and running copiers. FileIds survive generation/repacking.
            if (_state->hosts[i].files && d.after->hosts[i].files &&
                *_state->hosts[i].files != *d.after->hosts[i].files)
                std::swap(*_state->hosts[i].files, *d.after->hosts[i].files);
        }
    }
    if (d.world && _state->loanInterestNext != d.before->loanInterestNext)
        HE_DEBUG(2, Debug::Component::World, "Loan interest published previous-loan=%d loan=%d next-deadline=%u",
                 d.before->account.loan, _state->account.loan, _state->loanInterestNext.value_or(0));
    if (d.world && _state->mail && d.before->mail && (_state->messages.size() != d.before->messages.size() ||
                    _state->mail->pending.size() != d.before->mail->pending.size()))
        HE_DEBUG(2, Debug::Component::World, "Mail dispatch published inbox=%zu pending=%zu balance=%d",
                 _state->messages.size(), _state->mail->pending.size(), _state->account.balance);
    _state->randomSeed = d.after->randomSeed;
    if (d.target) _state->hosts[*d.target].recentHacks = d.after->hosts[*d.target].recentHacks;
    _security->_connection = std::move(d.connection);
    _state->worldNextUpdate = d.after->worldNextUpdate;
    ++_security->_epoch;
    if (d.outcome == SecurityCaughtOutcome::Disconnect) {
        _state->route.swap(d.after->route);
        _state->connected = false;
        revokeAuthentication();
    }
    if (d.event != SecurityEvent::Update || d.caught)
        HE_DEBUG(2, Debug::Component::Connections, "Security event committed event=%u caught=%u outcome=%u",
                 static_cast<unsigned>(d.event), static_cast<unsigned>(d.caught), static_cast<unsigned>(d.outcome));
    if (d.completed) {
        for (const auto &mission : d.before->missions)
            if (std::ranges::find(_state->missions, mission.id, &SessionMission::id) == _state->missions.end())
                HE_DEBUG(1, Debug::Component::Mission, "Mission completed id=%u", mission.id);
        HE_DEBUG(1, Debug::Component::Mission, "Mission outcomes committed completed=%u remaining=%zu uplink-score=%d neuromancer-score=%d rank=%u credit=%u",
                 d.completed, _state->missions.size(), _state->mail ? _state->mail->uplinkScore : 0,
                 _state->mail ? _state->mail->neuromancerScore : 0, _state->uplinkRating, _state->creditRating);
    }
    change._data.reset();
}
} // namespace HackerElite
