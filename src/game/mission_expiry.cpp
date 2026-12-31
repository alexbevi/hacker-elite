// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/mission_expiry.h"
#include "engine/legacy_recurring_event.h"
#include "engine/pack_rule.h"
#include <algorithm>
#include <array>

namespace HackerElite {
namespace {
void require(bool value, const char *reason) {
    if (!value) throw std::runtime_error(reason);
}

bool housekeepingEnabled(const ContentSet &content, std::string_view target) {
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    const auto matches = [&](const char *key, std::vector<ScriptKind> args, ScriptKind result) {
        const auto found = exports.find(key);
        return found != exports.end() && found->second.arguments == args && found->second.result == result;
    };
    require(selected.requirements.contains("mission-expiry-v1") && !selected.declaration.stateSchema && exports.size() == 2 &&
                matches("expire", {ScriptKind::Integer}, ScriptKind::Nil) &&
                matches("next_deadline", {ScriptKind::Integer, ScriptKind::Boolean}, ScriptKind::Integer),
            "Invalid mission-expiry-v1 provider");
    return selected.requirements.contains("world-housekeeping-v1");
}
}

MissionExpiry::MissionExpiry(const ContentSet &content, ScriptCancellation cancellation)
    : _content(&content), _cancellation(std::move(cancellation)),
      _housekeeping(housekeepingEnabled(content, missionExpiryTarget)) {}
bool MissionExpiry::checkActive() {
    if (_cancellation && _cancellation->load()) cancel();
    return !_failed;
}
std::uint32_t MissionExpiry::nextDeadline(std::uint32_t date, bool initial, std::string_view target) {
    require(checkActive(), "Mission expiry is inactive");
    try {
        if (target != missionExpiryTarget) (void)housekeepingEnabled(*_content, target);
        auto instance = _content->activate(target, {}, _cancellation);
        const std::array<ScriptValue, 2> args{std::int64_t(date), initial};
        const auto next = std::get<std::int64_t>(instance->invoke("next_deadline", args, _cancellation));
        require(checkActive() && next > 0 && next <= UINT32_MAX && (initial ? next >= date : next > date),
                "Invalid mission expiry deadline");
        return static_cast<std::uint32_t>(next);
    } catch (...) { cancel(); throw; }
}
MissionExpiryPlan MissionExpiry::prepare(const SessionState &state, std::string_view target) {
    require(checkActive(), "Mission expiry is inactive");
    try {
        state.validate(*_content);
        require(state.missionBoard.has_value(), "Mission expiry requires a prepared board");
        const auto &offers = state.missionBoard->offers;
        MissionExpiryPlan plan;
        bool invoking = false;
        const auto active = [&] {
            require(checkActive() && invoking, "Mission expiry hosts require an active command");
        };
        const auto offer = [&](const ScriptValue &value) -> const SessionMissionOffer & {
            active();
            const auto index = std::get<std::int64_t>(value);
            require(index >= 1 && static_cast<std::uint64_t>(index) <= offers.size(), "Invalid captured offer index");
            return offers[index - 1];
        };
        std::vector<ScriptHostFunction> hosts{
            {"offer_count", {}, ScriptKind::Integer, [&](std::span<const ScriptValue>) -> ScriptValue {
                active(); return std::int64_t(offers.size());
            }},
            {"offer_id", {ScriptKind::Integer}, ScriptKind::Integer,
                [&](std::span<const ScriptValue> a) -> ScriptValue { return std::int64_t(offer(a[0]).mission.id); }},
            {"offer_date", {ScriptKind::Integer}, ScriptKind::Integer,
                [&](std::span<const ScriptValue> a) -> ScriptValue { return std::int64_t(offer(a[0]).date); }},
            {"remove", {ScriptKind::Integer}, ScriptKind::Nil, [&](std::span<const ScriptValue> a) -> ScriptValue {
                active();
                const auto id = std::get<std::int64_t>(a[0]);
                require(id >= 1 && id <= UINT32_MAX && std::ranges::any_of(offers,
                            [&](const auto &value) { return value.mission.id == id; }) &&
                            plan._removals.insert(static_cast<std::uint32_t>(id)).second,
                        "Unknown or duplicate captured offer removal");
                return {};
            }}
        };
        const bool housekeeping = target == missionExpiryTarget ? _housekeeping : housekeepingEnabled(*_content, target);
        if (housekeeping) {
            hosts.push_back({"expire_logs", {ScriptKind::Integer}, ScriptKind::Nil,
                [&](std::span<const ScriptValue> args) -> ScriptValue {
                    active();
                    require(!plan._logCutoff, "Duplicate log housekeeping request");
                    plan._logCutoff = std::get<std::int64_t>(args[0]);
                    return {};
                }});
            hosts.push_back({"expire_news", {ScriptKind::Integer, ScriptKind::Boolean}, ScriptKind::Nil,
                [&](std::span<const ScriptValue> args) -> ScriptValue {
                    active();
                    require(!plan._newsRetention, "Duplicate news housekeeping request");
                    plan._newsRetention = MissionExpiryPlan::NewsRetention{std::get<std::int64_t>(args[0]), std::get<bool>(args[1])};
                    return {};
                }});
        }
        auto instance = _content->activate(target, std::move(hosts), _cancellation);
        invoking = true;
        const std::array<ScriptValue, 1> args{std::int64_t(state.date)};
        instance->invoke("expire", args, _cancellation);
        invoking = false;
        require(checkActive(), "Mission expiry is inactive");
        return plan;
    } catch (...) { cancel(); throw; }
}

bool MissionExpiryPlan::pruneLogs(SessionState &state) {
    require(!_logsPruned, "Duplicate log pruning");
    bool changed = false;
    if (_logCutoff && state.companyWorld) {
        for (auto &computer : state.companyWorld->computers)
            if (computer.logs) changed |= computer.logs->compactBefore(*_logCutoff);
    }
    _logsPruned = true;
    return changed;
}

void MissionExpiryPlan::pruneNews(SessionState &state) {
    require(!_newsPruned, "Duplicate news pruning");
    if (_newsRetention && state.news && !state.news->empty()) {
        auto &news = *state.news;
        const auto first = news.begin() + _newsRetention->keepFirst;
        news.erase(std::remove_if(first, news.end(), [&](const SessionNews &story) {
            return story.date < _newsRetention->cutoff;
        }), news.end());
    }
    _newsPruned = true;
}

void MissionExpiryPlan::removeOffers(SessionState &state) {
    require(!_offersRemoved && state.missionBoard, "Duplicate offer removal or missing board");
    const auto removed = std::erase_if(state.missionBoard->offers, [&](const auto &value) {
        return _removals.contains(value.mission.id);
    });
    require(removed == _removals.size(), "Prepared offer expiry no longer matches its board");
    _offersRemoved = true;
}

MissionExpiryResult MissionExpiry::expire(const SessionState &state) {
    MissionExpiryResult result{state};
    std::optional<MissionExpiryPlan> plan;
    settleEvent(plan, result.state, result.logsChanged, missionExpiryTarget);
    return result;
}

void MissionExpiry::prepareEvent(std::optional<MissionExpiryPlan> &plan, SessionState &candidate,
                                 std::string_view target) {
    require(!plan, "Duplicate board housekeeping preparation");
    plan.emplace(prepare(candidate, target));
}

void MissionExpiry::settleEvent(std::optional<MissionExpiryPlan> &plan, SessionState &candidate,
                                bool &logsChanged, std::string_view target) {
    require(!plan, "Duplicate board housekeeping preparation");
    try {
        std::vector<ScriptHostFunction> hosts{
            {"prepare_board_housekeeping", {}, ScriptKind::Nil, [this, &plan, &candidate, target](auto) -> ScriptValue {
                prepareEvent(plan, candidate, target);
                return {};
            }},
        };
        bindEffects(hosts, plan, candidate, logsChanged, false);
        invokeCheckedPackEffect(*_content, "hacker-elite:missions.board-housekeeping-legacy-flow",
                                "legacy-board-housekeeping-v1", std::move(hosts), _cancellation);
        require(plan && plan->finished() && checkActive(), "Incomplete board housekeeping");
    } catch (...) {
        cancel();
        throw;
    }
}

bool MissionExpiry::bindEvent(std::vector<ScriptHostFunction> &actions, std::optional<MissionExpiryPlan> &plan,
                              SessionState &candidate, const WorldEvent &event, const ResolvedBehavior &handler,
                              bool effectRegistered, bool &logsChanged) {
    using enum ScriptKind;
    if (handler.requirements.contains("pack-board-housekeeping-v3") && !effectRegistered) return false;
    if (handler.requirements.contains("pack-board-housekeeping-v2")) {
        actions.push_back(packRuleOperation("prepare_board_housekeeping", Nil, event.pack->owner, handler,
            "Unavailable board housekeeping provider", [this, &plan, &candidate](std::string_view target) -> ScriptValue {
                prepareEvent(plan, candidate, target);
                return {};
            }));
        bindEffects(actions, plan, candidate, logsChanged, true);
        return true;
    }
    if (!handler.requirements.contains("pack-board-housekeeping-v1")) return false;

    actions.push_back(packRuleOperation("apply_board_housekeeping", Nil, event.pack->owner, handler,
        "Unavailable board housekeeping provider", [this, &plan, &candidate, &logsChanged](std::string_view target) -> ScriptValue {
            settleEvent(plan, candidate, logsChanged, target);
            return {};
        }));
    return true;
}

std::string_view MissionExpiry::legacyProvider(std::optional<std::string> &provider) {
    require(checkActive(), "Mission expiry is inactive");
    if (!provider) {
        std::array<std::string, 1> selected;
        try {
            selectPackPolicyTargets(*_content, "hacker-elite:missions.expiry-compatibility-rule",
                                    "offer-expiry-rule-selector-v1", selected, _cancellation);
        } catch (...) {
            cancel();
            throw;
        }
        provider.emplace(std::move(selected.front()));
    }
    return *provider;
}

void MissionExpiry::bindLegacyEvent(std::vector<ScriptHostFunction> &actions, std::optional<MissionExpiryPlan> &plan,
                                    SessionState &candidate, bool &logsChanged, std::optional<std::string> &provider,
                                    std::optional<std::uint32_t> originalDate) {
    bindLegacyRecurringEvent(actions,
        {"expire_offers", "offer_expiry_deadline",
         [this, &plan, &candidate, &logsChanged, &provider] {
             settleEvent(plan, candidate, logsChanged, legacyProvider(provider));
         },
         [&plan] { return plan.has_value(); },
         [this, &provider](auto date) { return nextDeadline(date, false, legacyProvider(provider)); }},
        originalDate);
}

void MissionExpiry::bindLegacyEffects(std::vector<ScriptHostFunction> &actions, std::optional<MissionExpiryPlan> &plan,
                                      SessionState &candidate, bool &logsChanged, std::optional<std::string> &provider) {
    actions.push_back({"prepare_offer_expiry", {}, ScriptKind::Nil, [this, &plan, &candidate, &provider](auto) -> ScriptValue {
        prepareEvent(plan, candidate, legacyProvider(provider));
        return {};
    }});
    bindEffects(actions, plan, candidate, logsChanged, false);
}

void MissionExpiry::bindEffects(std::vector<ScriptHostFunction> &actions, std::optional<MissionExpiryPlan> &plan,
                                SessionState &candidate, bool &logsChanged, bool scriptedOrder) {
    using enum ScriptKind;
    const auto prepared = [&plan]() -> MissionExpiryPlan & {
        require(plan.has_value(), "Offer expiry effects require preparation");
        return *plan;
    };
    actions.push_back({"prune_offer_expiry_logs", {}, Nil, [&logsChanged, &candidate, prepared](auto) -> ScriptValue {
        logsChanged |= prepared().pruneLogs(candidate);
        return {};
    }});
    actions.push_back({"prune_offer_expiry_news", {}, Nil, [&candidate, prepared, scriptedOrder](auto) -> ScriptValue {
        auto &effects = prepared();
        require(scriptedOrder || effects._logsPruned, "Offer expiry news housekeeping requires pruned logs");
        effects.pruneNews(candidate);
        return {};
    }});
    actions.push_back({"remove_expired_offers", {}, Nil, [this, &candidate, prepared, scriptedOrder](auto) -> ScriptValue {
        auto &effects = prepared();
        require(scriptedOrder || effects._newsPruned, "Offer expiry removal requires pruned news");
        effects.removeOffers(candidate);
        candidate.validate(*_content);
        return {};
    }});
}
} // namespace HackerElite
