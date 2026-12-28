// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/mission_expiry.h"
#include "game/pack_simulation.h"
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
std::uint32_t MissionExpiry::nextDeadline(std::uint32_t date, bool initial) {
    require(checkActive(), "Mission expiry is inactive");
    try {
        auto instance = _content->activate(missionExpiryTarget, {}, _cancellation);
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
    require(_step == Step::Logs, "Offer expiry log housekeeping is out of order");
    bool changed = false;
    if (_logCutoff && state.companyWorld) {
        for (auto &computer : state.companyWorld->computers)
            if (computer.logs) changed |= computer.logs->compactBefore(*_logCutoff);
    }
    _step = Step::News;
    return changed;
}

void MissionExpiryPlan::pruneNews(SessionState &state) {
    require(_step == Step::News, "Offer expiry news housekeeping is out of order");
    if (_newsRetention && state.news && !state.news->empty()) {
        auto &news = *state.news;
        const auto first = news.begin() + _newsRetention->keepFirst;
        news.erase(std::remove_if(first, news.end(), [&](const SessionNews &story) {
            return story.date < _newsRetention->cutoff;
        }), news.end());
    }
    _step = Step::Offers;
}

void MissionExpiryPlan::removeOffers(SessionState &state) {
    require(_step == Step::Offers && state.missionBoard, "Offer expiry removal is out of order or missing its board");
    const auto removed = std::erase_if(state.missionBoard->offers, [&](const auto &value) {
        return _removals.contains(value.mission.id);
    });
    require(removed == _removals.size(), "Prepared offer expiry no longer matches its board");
    _step = Step::Done;
}

bool MissionExpiry::apply(MissionExpiryPlan &plan, SessionState &candidate) {
    try {
        const bool logsChanged = plan.pruneLogs(candidate);
        plan.pruneNews(candidate);
        plan.removeOffers(candidate);
        candidate.validate(*_content);
        require(checkActive(), "Mission expiry is inactive");
        return logsChanged;
    } catch (...) { cancel(); throw; }
}

MissionExpiryResult MissionExpiry::expire(const SessionState &state) {
    auto plan = prepare(state);
    MissionExpiryResult result{state};
    result.logsChanged = apply(plan, result.state);
    return result;
}

void MissionExpiry::bindEvent(std::vector<ScriptHostFunction> &actions, std::optional<MissionExpiryPlan> &plan,
                              SessionState &candidate, const WorldEvent &event, const ResolvedBehavior &handler,
                              bool &logsChanged) {
    using enum ScriptKind;
    const auto preparePlan = [this, &plan, &candidate](std::string_view target) {
        require(!plan, "Duplicate board housekeeping preparation");
        plan.emplace(prepare(candidate, target));
    };
    const auto settle = [this, &plan, &candidate, &logsChanged, preparePlan](std::string_view target) -> ScriptValue {
        preparePlan(target);
        logsChanged |= apply(*plan, candidate);
        return {};
    };
    if (handler.requirements.contains("pack-board-housekeeping-v1")) {
        actions.push_back({"apply_board_housekeeping", {String}, Nil,
            [owner = event.pack->owner, provider = handler.provider, settle](auto args) -> ScriptValue {
                const auto target = resolvePackBehavior(std::get<std::string>(args[0]), owner, provider);
                require(target.has_value(), "Unavailable board housekeeping provider");
                return settle(target->qualified());
            }});
        return;
    }

    const bool legacy = isStatelessPackEvent(event, "hacker-elite", "offer-expiry");
    if (!legacy && !handler.requirements.contains("mission-expiry-v1")) return;
    const auto expireOffers = [settle](auto) { return settle(missionExpiryTarget); };
    const auto next = [this](std::int64_t date) -> ScriptValue {
        require(date > 0 && date <= UINT32_MAX, "Invalid recurring event date");
        return std::int64_t(nextDeadline(static_cast<std::uint32_t>(date)));
    };
    actions.push_back({"expire_offers", {}, Nil, expireOffers});
    actions.push_back({"offer_expiry_deadline", {Integer}, Integer,
        [next](auto args) { return next(std::get<std::int64_t>(args[0])); }});
    if (legacy) {
        actions.push_back({"apply", {}, Nil, expireOffers});
        actions.push_back({"next_deadline", {}, Integer, [&plan, next, date = event.date](auto) {
            require(plan.has_value(), "Recurring deadline requires the event effect");
            return next(date);
        }});
    }
    if (handler.requirements.contains("offer-expiry-effects-v1")) {
        const auto prepared = [&plan]() -> MissionExpiryPlan & {
            require(plan.has_value(), "Offer expiry effects require preparation");
            return *plan;
        };
        actions.push_back({"prepare_offer_expiry", {}, Nil, [preparePlan](auto) -> ScriptValue {
            preparePlan(missionExpiryTarget);
            return {};
        }});
        actions.push_back({"prune_offer_expiry_logs", {}, Nil, [&logsChanged, &candidate, prepared](auto) -> ScriptValue {
            logsChanged |= prepared().pruneLogs(candidate);
            return {};
        }});
        actions.push_back({"prune_offer_expiry_news", {}, Nil, [&candidate, prepared](auto) -> ScriptValue {
            prepared().pruneNews(candidate);
            return {};
        }});
        actions.push_back({"remove_expired_offers", {}, Nil, [this, &candidate, prepared](auto) -> ScriptValue {
            prepared().removeOffers(candidate);
            candidate.validate(*_content);
            return {};
        }});
    }
}
} // namespace HackerElite
