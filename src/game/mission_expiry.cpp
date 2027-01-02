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

ResolvedBehavior expiryProvider(const ContentSet &content, std::string_view target) {
    auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    const auto matches = [&](const char *key, std::vector<ScriptKind> args, ScriptKind result) {
        const auto found = exports.find(key);
        return found != exports.end() && found->second.arguments == args && found->second.result == result;
    };
    require(selected.requirements.contains("mission-expiry-v1") && !selected.declaration.stateSchema && exports.size() == 2 &&
                matches("expire", {ScriptKind::Integer}, ScriptKind::Nil) &&
                matches("next_deadline", {ScriptKind::Integer, ScriptKind::Boolean}, ScriptKind::Integer),
            "Invalid mission-expiry-v1 provider");
    return selected;
}

bool assignmentExpiryAllowed(const ContentSet &content, std::string_view target, const SessionMission &mission,
                             std::uint32_t date, std::uint32_t deadline, const ScriptCancellation &cancellation) {
    require(mission.definition.has_value(), "Mission deadline requires an authored assignment");
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    const auto expire = exports.find("expire");
    using enum ScriptKind;
    require(selected.requirements.contains("mission-deadline-v1") && !selected.declaration.stateSchema &&
            exports.size() == 1 && expire != exports.end() &&
            expire->second.arguments == std::vector{Integer, String, Integer, Integer} &&
            expire->second.result == Boolean, "Invalid mission deadline policy contract");
    const std::array<ScriptValue, 4> args{std::int64_t(mission.id), *mission.definition,
                                         std::int64_t(date), std::int64_t(deadline)};
    auto rule = content.activate(target, {}, cancellation);
    return std::get<bool>(rule->invoke("expire", args, cancellation));
}
}

void AssignmentDeadline::bind(std::vector<ScriptHostFunction> &actions, const ContentSet &content,
                              SessionState &candidate, const WorldEvent &event, const ResolvedBehavior &handler,
                              std::vector<std::uint32_t> &expired, ScriptCancellation cancellation) {
    using enum ScriptKind;
    const auto assignment = parseMissionAssignmentId(event.pack.payload);
    require(assignment.has_value(), "Invalid assignment expiry payload");
    const auto find = [&candidate, id = *assignment] {
        return std::ranges::find(candidate.missions, id, &SessionMission::id);
    };
    const bool present = find() != candidate.missions.end();
    actions.push_back({"assignment_present", {}, Boolean, [present](auto) { return ScriptValue(present); }});

    const auto check = [this, &content, &candidate, find, present, deadline = event.date, cancellation]
                       (std::optional<std::string_view> rule) -> ScriptValue {
        require(!_approved, "Duplicate assignment expiry evaluation");
        _approved = false;
        const auto mission = find();
        if (!present || mission == candidate.missions.end()) return false;

        std::array<std::string, 1> compatibility;
        if (!rule) {
            selectPackPolicyTargets(content, "hacker-elite:missions.deadline-compatibility",
                                    "deadline-compatibility-v1", compatibility, cancellation);
            rule = compatibility.front();
        }
        _approved = assignmentExpiryAllowed(content, *rule, *mission, candidate.date, deadline, cancellation);
        return *_approved;
    };
    const ScriptHostFunction remove{"expire_assignment", {}, Nil, [this, &candidate, &expired, find](auto) -> ScriptValue {
        require(_approved.value_or(false), "Assignment expiry requires approval");
        const auto mission = find();
        require(mission != candidate.missions.end() && mission->definition, "Approved assignment is no longer active");
        expired.push_back(mission->id);
        candidate.missions.erase(mission);
        _approved = false;
        return {};
    }};
    if (handler.requirements.contains("pack-mission-deadline-rule-v1")) {
        actions.push_back(packRuleOperation("select_assignment_expiry", Boolean, event.pack.owner, handler,
                                            "Unavailable assignment expiry rule", check));
    } else {
        const ScriptHostFunction approve{"expiry_allowed", {}, Boolean, [check](auto) { return check(std::nullopt); }};
        actions.push_back(approve);
        actions.push_back({"apply", {}, Nil, [this, &content, cancellation, approve, remove](auto) -> ScriptValue {
            require(!_approved, "Duplicate assignment expiry evaluation");
            invokeCheckedPackEffect(content, "hacker-elite:missions.deadline-legacy-effects", "legacy-assignment-expiry-v1",
                                    {approve, remove}, cancellation);
            require(_approved && !*_approved, "Incomplete legacy assignment expiry");
            return {};
        }});
    }
    actions.push_back(remove);
}

MissionExpiry::MissionExpiry(const ContentSet &content, ScriptCancellation cancellation)
    : _content(&content), _cancellation(std::move(cancellation)) {
    (void)expiryProvider(content, missionExpiryTarget);
}
bool MissionExpiry::checkActive() {
    if (_cancellation && _cancellation->load()) cancel();
    return !_failed;
}
std::uint32_t MissionExpiry::nextDeadline(std::uint32_t date, bool initial, std::string_view target) {
    require(checkActive(), "Mission expiry is inactive");
    try {
        if (target != missionExpiryTarget) (void)expiryProvider(*_content, target);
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
        plan._newsCount = state.news ? state.news->size() : 0;
        std::vector<std::string_view> logBanks;
        bool bulkLogsRequested = false;
        bool bulkNewsRequested = false;
        bool invoking = false;
        const auto active = [&] {
            require(checkActive() && invoking, "Mission expiry hosts require an active command");
        };
        const auto logAddress = [&logBanks](const ScriptValue &value) {
            const auto ordinal = std::get<std::int64_t>(value);
            require(ordinal > 0 && std::uint64_t(ordinal) <= logBanks.size(), "Invalid captured log bank index");
            return logBanks[ordinal - 1];
        };
        const auto logBindings = [&](auto &cutoffs, bool direct) {
            using enum ScriptKind;
            return std::vector<ScriptHostFunction>{
                {"log_bank_count", {}, Integer, [&](auto) -> ScriptValue {
                    active();
                    return std::int64_t(logBanks.size());
                }},
                {"log_bank_address", {Integer}, String, [&](auto args) -> ScriptValue {
                    active();
                    return std::string(logAddress(args[0]));
                }},
                {"expire_log_bank", {Integer, Integer}, Nil, [&, direct](auto args) -> ScriptValue {
                    active();
                    require((!direct || !bulkLogsRequested) &&
                                cutoffs.emplace(logAddress(args[0]), std::get<std::int64_t>(args[1])).second,
                            "Conflicting or duplicate log bank request");
                    return {};
                }},
            };
        };
        const auto newsSlot = [&plan](const ScriptValue &value) {
            const auto ordinal = std::get<std::int64_t>(value);
            require(ordinal > 0 && std::uint64_t(ordinal) <= plan._newsCount, "Invalid captured news index");
            return static_cast<std::size_t>(ordinal - 1);
        };
        const auto newsBindings = [&](std::set<std::size_t> &removals, bool direct) {
            using enum ScriptKind;
            return std::vector<ScriptHostFunction>{
                {"news_count", {}, Integer, [&](auto) -> ScriptValue {
                    active();
                    return std::int64_t(plan._newsCount);
                }},
                {"news_date", {Integer}, Integer, [&](auto args) -> ScriptValue {
                    active();
                    return std::int64_t((*state.news)[newsSlot(args[0])].date);
                }},
                {"remove_news", {Integer}, Nil, [&, direct](auto args) -> ScriptValue {
                    active();
                    require((!direct || !bulkNewsRequested) && removals.insert(newsSlot(args[0])).second,
                            "Conflicting or duplicate news removal");
                    return {};
                }},
            };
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
        std::array<std::string, 2> retentionRules;
        const auto selectRetention = [&] {
            if (retentionRules.front().empty())
                selectPackPolicyTargets(*_content, "hacker-elite:missions.retention-policy",
                                        "board-retention-selection-v1", retentionRules, _cancellation);
        };
        const auto provider = expiryProvider(*_content, target);
        if (provider.requirements.contains("world-housekeeping-v1")) {
            if (state.companyWorld) {
                for (const auto &computer : state.companyWorld->computers)
                    if (computer.logs) logBanks.push_back(computer.address);
            }
            hosts.push_back({"expire_logs", {ScriptKind::Integer}, ScriptKind::Nil,
                [&](auto args) -> ScriptValue {
                    active();
                    require(!bulkLogsRequested && plan._logCutoffs.empty(), "Conflicting log housekeeping request");
                    bulkLogsRequested = true;
                    decltype(plan._logCutoffs) cutoffs;
                    selectRetention();
                    invokeCheckedPackEffect(*_content, retentionRules[0],
                                            "world-log-bank-retention-v1", logBindings(cutoffs, false),
                                            _cancellation, args);
                    plan._logCutoffs = std::move(cutoffs);
                    return {};
                }});
            hosts.push_back({"expire_news", {ScriptKind::Integer, ScriptKind::Boolean}, ScriptKind::Nil,
                [&](auto args) -> ScriptValue {
                    active();
                    require(!bulkNewsRequested && plan._newsRemovals.empty(), "Conflicting news housekeeping request");
                    bulkNewsRequested = true;
                    using enum ScriptKind;
                    selectRetention();
                    const auto &retentionTarget = retentionRules[1];
                    const auto selected = _content->behavior(retentionTarget);
                    const auto &exports = selected.declaration.exports;
                    const auto expire = exports.find("expire");
                    require(selected.requirements.contains("world-news-retention-v1") &&
                                !selected.declaration.stateSchema && exports.size() == 1 && expire != exports.end() &&
                                !expire->second.optional && expire->second.arguments == std::vector{Integer, Boolean} &&
                                expire->second.result == Nil,
                            "Invalid news retention rule");
                    std::set<std::size_t> removals;
                    invokeCheckedPackFlow(*_content, retentionTarget, "expire", newsBindings(removals, false),
                                          _cancellation, args);
                    plan._newsRemovals = std::move(removals);
                    return {};
                }});
        }
        if (provider.requirements.contains("world-log-selection-v1")) {
            for (auto &binding : logBindings(plan._logCutoffs, true))
                hosts.push_back(std::move(binding));
        }
        if (provider.requirements.contains("world-news-selection-v1")) {
            for (auto &binding : newsBindings(plan._newsRemovals, true))
                hosts.push_back(std::move(binding));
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
    if (!_logCutoffs.empty()) {
        require(state.companyWorld.has_value(), "Prepared log pruning requires a company world");
        std::size_t matched = 0;
        for (auto &computer : state.companyWorld->computers) {
            const auto cutoff = _logCutoffs.find(computer.address);
            if (cutoff == _logCutoffs.end()) continue;
            require(computer.logs.has_value(), "Prepared log pruning no longer matches its bank");
            changed |= computer.logs->compactBefore(cutoff->second);
            ++matched;
        }
        require(matched == _logCutoffs.size(), "Prepared log bank is missing");
    }
    _logsPruned = true;
    return changed;
}

void MissionExpiryPlan::pruneNews(SessionState &state) {
    require(!_newsPruned, "Duplicate news pruning");
    if (!_newsRemovals.empty()) {
        require(state.news && state.news->size() == _newsCount, "Prepared news removal no longer matches its archive");
        auto &news = *state.news;
        std::size_t kept = 0;
        for (std::size_t slot = 0; slot < news.size(); ++slot) {
            if (_newsRemovals.contains(slot)) continue;
            if (kept != slot) news[kept] = std::move(news[slot]);
            ++kept;
        }
        news.resize(kept);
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
        actions.push_back(packRuleOperation("prepare_board_housekeeping", Nil, event.pack.owner, handler,
            "Unavailable board housekeeping provider", [this, &plan, &candidate](std::string_view target) -> ScriptValue {
                prepareEvent(plan, candidate, target);
                return {};
            }));
        bindEffects(actions, plan, candidate, logsChanged, true);
        return true;
    }
    if (!handler.requirements.contains("pack-board-housekeeping-v1")) return false;

    actions.push_back(packRuleOperation("apply_board_housekeeping", Nil, event.pack.owner, handler,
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
