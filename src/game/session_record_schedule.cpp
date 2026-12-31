// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/session_record_codec.h"
#include "game/pack_compatibility.h"
#include "i18n/utf8.h"

#include <algorithm>
#include <utility>

namespace HackerElite {
std::string_view worldEventKindName(WorldEventKind kind) {
    switch (kind) {
    case WorldEventKind::Pack: return "pack";
    case WorldEventKind::LoanInterest: return loanInterestEventName;
    case WorldEventKind::MissionGeneration: return "mission-generation";
    case WorldEventKind::MissionDeadline: return missionDeadlineEventName;
    case WorldEventKind::MissionDueCheck: return "mission-due-check";
    case WorldEventKind::RecentHackCheck: return "recent-hack-check";
    case WorldEventKind::MembershipFee: return "membership-fee";
    case WorldEventKind::CompanyGrowth: return "company-growth";
    case WorldEventKind::PlotScene: return plotSceneEventName;
    case WorldEventKind::GatewayExchange: return gatewayExchangeEventName;
    case WorldEventKind::OfferExpiry: return "offer-expiry";
    case WorldEventKind::SecurityReset: return "security-reset";
    case WorldEventKind::NpcMissionDispatch: return "npc-dispatch";
    case WorldEventKind::NpcMissionAttempt: return npcAttemptEventName;
    case WorldEventKind::GatewaySeizure: return gatewaySeizureEventName;
    case WorldEventKind::GatewaySeizureWarning: return gatewaySeizureWarningEventName;
    case WorldEventKind::Arrest: return arrestEventName;
    case WorldEventKind::ArrestWarning: return arrestWarningEventName;
    case WorldEventKind::ShotByFeds: return shootingEventName;
    case WorldEventKind::ShotByFedsWarning: return shootingWarningEventName;
    case WorldEventKind::BankRobbery: return bankRobberyEventName;
    case WorldEventKind::HardwareWarning: return hardwareWarningEventName;
    case WorldEventKind::HardwareInstall: return hardwareInstallEventName;
    }
    return {};
}

void upgradeLegacyWorldSchedule(WorldSchedule &schedule) {
    if (std::ranges::all_of(schedule.events, [](const auto &event) { return event.kind == WorldEventKind::Pack; }))
        return;

    using namespace SessionRecordCodec;
    auto upgraded = schedule.events;
    for (auto &event : upgraded) {
        if (event.kind == WorldEventKind::Pack) continue;
        validateLegacyWorldEvent(event);
        auto payload = event.agent.value_or(std::string{});
        if (event.exchange)
            payload = exchangeJson(*event.exchange).dump();
        else if (event.hardware)
            payload = hardwareJson(*event.hardware).dump();
        else if (event.mission)
            payload = std::to_string(*event.mission);
        else if (event.robbery)
            payload = robberyJson(*event.robbery).dump();
        else if (event.legacyPlot)
            payload = plotSceneJson(*event.legacyPlot).dump();
        else if (event.seizure || event.legal)
            payload = attachedEventPayload;
        event = WorldEvent{.kind = WorldEventKind::Pack, .date = event.date, .sequence = event.sequence,
            .seizure = std::move(event.seizure), .legal = std::move(event.legal),
            .pack = PackEvent{std::string(basePackId), std::string(worldEventKindName(event.kind)),
                              std::move(payload), true}};
    }
    schedule.events.swap(upgraded);
}
} // namespace HackerElite

namespace HackerElite::SessionRecordCodec {
void validateLegacyWorldEvent(const WorldEvent &event) {
    const auto kind = event.kind;
    require(kind != WorldEventKind::Pack && !event.pack && !worldEventKindName(kind).empty() &&
            event.date && event.sequence);
    require((kind == WorldEventKind::BankRobbery) == event.robbery.has_value());
    require((kind == WorldEventKind::MissionDeadline) == event.mission.has_value());
    require((kind == WorldEventKind::PlotScene) == event.legacyPlot.has_value());
    require((kind == WorldEventKind::GatewayExchange) == event.exchange.has_value());
    require((kind == WorldEventKind::NpcMissionAttempt) == event.agent.has_value());
    require(isHardwareEvent(kind) == event.hardware.has_value());
    validateWorldEventAttachments(event);
    if (event.robbery) event.robbery->validate();
    if (event.mission) require(*event.mission != 0);
    if (event.legacyPlot) require(event.legacyPlot->act && event.legacyPlot->scene);
    if (event.exchange) event.exchange->validate();
    if (event.hardware) event.hardware->validate();
    if (event.agent)
        require(!event.agent->empty() && event.agent->size() <= 127 &&
                event.agent->find('\0') == std::string::npos && validUtf8(*event.agent));
}

namespace {
Json seizureJson(const GatewaySeizureEventData &value) {
    Json result{{"name", value.name}, {"gateway_id", value.gatewayId}, {"reason", textJson(value.reason)}};
    if (value.wrappedDate) result["wrapped_date"] = *value.wrappedDate;
    return result;
}
GatewaySeizureEventData seizureValue(const Json &value, unsigned version, bool warning) {
    fields(value, {"name", "gateway_id", "reason"}, warning && value.contains("wrapped_date") ? "wrapped_date" : nullptr);
    GatewaySeizureEventData result{string(value.at("name")), signed32(value.at("gateway_id")), text(value.at("reason"), version)};
    if (value.contains("wrapped_date") && !value.at("wrapped_date").is_null()) result.wrappedDate = unsigned32(value.at("wrapped_date"));
    return result;
}
Json legalJson(const PersonLegalEventData &value, bool arrest) {
    Json result{{"name", value.name}, {"reason", textJson(value.reason)}};
    if (arrest) result["address"] = value.address ? Json(*value.address) : Json(nullptr);
    if (value.wrappedDate) result["wrapped_date"] = *value.wrappedDate;
    return result;
}
PersonLegalEventData legalValue(const Json &value, unsigned version, bool arrest, bool warning) {
    fields(value, {"name", "reason"}, arrest ? "address" : nullptr,
        warning && value.contains("wrapped_date") ? "wrapped_date" : nullptr);
    PersonLegalEventData result{string(value.at("name")), text(value.at("reason"), version)};
    if (arrest && !value.at("address").is_null()) result.address = boundedString(value.at("address"), 23);
    if (value.contains("wrapped_date") && !value.at("wrapped_date").is_null())
        result.wrappedDate = unsigned32(value.at("wrapped_date"));
    return result;
}
} // namespace

Json robberyJson(const BankRobberyEventData &value) {
    const auto &request = value.transfer;
    return {{"source_bank", request.source.bank}, {"source_account", request.source.account},
        {"destination_bank", request.destination.bank}, {"destination_account", request.destination.account},
        {"amount", request.amount}, {"attempt_date", value.attemptDate}};
}
BankRobberyEventData robberyValue(const Json &value) {
    fields(value, {"source_bank", "source_account", "destination_bank", "destination_account", "amount", "attempt_date"});
    return {{{boundedString(value.at("source_bank"), 127), boundedString(value.at("source_account"), 127)},
             {boundedString(value.at("destination_bank"), 127), boundedString(value.at("destination_account"), 127)},
             signed32(value.at("amount"))}, unsigned32(value.at("attempt_date"))};
}

Json hardwareJson(const HardwareOrder &order) {
    return {{"category", hardwareKindName(order.kind)}, {"amount", order.amount}, {"price", order.price}};
}
HardwareOrder hardwareValue(const Json &value, unsigned version) {
    fields(value, {"category", "amount", "price"});
    const auto kind = parseHardwareKind(string(value.at("category")));
    require(kind != HardwareKind::Security || version >= 117);
    return {kind, unsigned32(value.at("amount")), signed32(value.at("price"))};
}

Json plotSceneJson(PlotScene scene) {
    return {{"act", scene.act}, {"scene", scene.scene}};
}

PlotScene plotSceneValue(const Json &value) {
    fields(value, {"act", "scene"});
    return {unsigned32(value.at("act")), unsigned32(value.at("scene"))};
}

Json scheduleJson(const WorldSchedule &schedule) {
    auto events = Json::array();
    for (const auto &event : schedule.events) {
        Json item{{"kind", worldEventKindName(event.kind)}, {"date", event.date}, {"sequence", event.sequence}};
        if (event.pack) {
            if (event.pack->stateless) item["kind"] = "pack-stateless";
            item["pack"] = {{"owner", event.pack->owner}, {"name", event.pack->name}, {"payload", event.pack->payload}};
        }
        if (event.agent) item["agent"] = *event.agent;
        if (event.mission) item["mission"] = *event.mission;
        if (event.seizure) item["seizure"] = seizureJson(*event.seizure);
        if (event.legal) item["legal"] = legalJson(*event.legal, isArrestEvent(event) || isArrestWarningEvent(event));
        if (event.robbery) item["robbery"] = robberyJson(*event.robbery);
        if (event.hardware) item["hardware"] = hardwareJson(*event.hardware);
        if (event.exchange) item["exchange"] = exchangeJson(*event.exchange);
        if (event.legacyPlot) item["plot"] = plotSceneJson(*event.legacyPlot);
        events.push_back(std::move(item));
    }
    Json result{{"next_sequence", schedule.nextSequence}, {"events", std::move(events)}};
    for (const auto &[owner, record] : schedule.records) {
        auto values = Json::object();
        for (const auto &[key, value] : record.fields)
            values[key] = std::visit([](const auto &field) { return Json(field); }, value);
        result["records"][owner] = {{"schema", record.schema}, {"fields", std::move(values)}};
    }
    if (schedule.missionDueEnabled) result["mission_due_enabled"] = *schedule.missionDueEnabled;
    const auto pendingJson = [](const PlotSceneEvent &pending) {
        return Json{{"date", pending.date}, {"sequence", pending.sequence}, {"act", pending.act}, {"scene", pending.scene}};
    };
    if (schedule.pendingPlots.size() == 1) {
        result["pending_plot"] = pendingJson(schedule.pendingPlots.front());
    } else if (!schedule.pendingPlots.empty()) {
        auto pending = Json::array();
        for (const auto &scene : schedule.pendingPlots) pending.push_back(pendingJson(scene));
        result["pending_plots"] = std::move(pending);
    }
    return result;
}
WorldSchedule scheduleValue(const Json &value, unsigned version) {
    fields(value, {"next_sequence", "events"}, version >= 48 && value.contains("mission_due_enabled") ? "mission_due_enabled" : nullptr,
           version >= 95 && value.contains("pending_plot") ? "pending_plot" : nullptr,
           version >= 114 && value.contains("pending_plots") ? "pending_plots" : nullptr,
           version >= packRecordVersion && (version < statelessEventRecordVersion || value.contains("records")) ?
               "records" : nullptr);
    require(value.at("next_sequence").is_number_unsigned());
    WorldSchedule result;
    result.nextSequence = value.at("next_sequence").get<std::uint64_t>();
    result.events = array(value.at("events"), [version](const Json &item) {
            require(item.is_object() && item.contains("kind"));
            const auto kind = string(item.at("kind"));
            if (kind == "pack" || kind == "pack-stateless") {
                const bool stateless = kind == "pack-stateless";
                require(version >= (stateless ? statelessEventRecordVersion : packRecordVersion));
                const auto &pack = item.at("pack");
                fields(pack, {"owner", "name", "payload"});
                require(item.at("sequence").is_number_unsigned());
                WorldEvent event{WorldEventKind::Pack, unsigned32(item.at("date")), item.at("sequence").get<std::uint64_t>()};
                event.pack = PackEvent{string(pack.at("owner")), string(pack.at("name")), {}, stateless};
                const bool seizure = isGatewaySeizureEvent(event);
                const bool legal = isPersonLegalEvent(event);
                fields(item, {"kind", "date", "sequence", "pack"}, seizure ? "seizure" : nullptr,
                    legal ? "legal" : nullptr);
                event.pack->payload = boundedString(pack.at("payload"), packPayloadLimit(event));
                if (seizure) {
                    require(version >= attachedEventRecordVersion);
                    event.seizure = seizureValue(item.at("seizure"), version, isGatewaySeizureWarningEvent(event));
                } else if (legal) {
                    require(version >= personLegalEventRecordVersion);
                    const bool warning = isPersonLegalWarningEvent(event);
                    event.legal = legalValue(item.at("legal"), version, isArrestEvent(event) || isArrestWarningEvent(event), warning);
                }
                return event;
            }
            const bool seizure = kind == gatewaySeizureEventName || kind == gatewaySeizureWarningEventName;
            const bool arrest = kind == arrestEventName || kind == arrestWarningEventName;
            const bool shooting = kind == shootingEventName || kind == shootingWarningEventName;
            const bool legal = arrest || shooting;
            const bool robbery = kind == bankRobberyEventName;
            const bool hardware = kind == hardwareWarningEventName || kind == hardwareInstallEventName;
            const bool plot = kind == plotSceneEventName;
            const bool exchange = kind == gatewayExchangeEventName;
            const bool missionDeadline = kind == missionDeadlineEventName;
            fields(item, {"kind", "date", "sequence"}, version >= 28 && kind == npcAttemptEventName ? "agent" : nullptr,
                version >= 36 && seizure ? "seizure" : nullptr, version >= 46 && legal ? "legal" : nullptr,
                version >= 51 && robbery ? "robbery" : nullptr, version >= 64 && hardware ? "hardware" : nullptr,
                version >= 98 && plot ? "plot" : nullptr, version >= 119 && exchange ? "exchange" : nullptr,
                version >= 143 && missionDeadline ? "mission" : nullptr);
            std::optional<WorldEventKind> parsed;
            for (const auto candidate : {WorldEventKind::LoanInterest, WorldEventKind::MissionGeneration,
                    WorldEventKind::OfferExpiry, WorldEventKind::SecurityReset, WorldEventKind::MissionDueCheck,
                    WorldEventKind::NpcMissionDispatch, WorldEventKind::NpcMissionAttempt,
                    WorldEventKind::GatewaySeizure, WorldEventKind::GatewaySeizureWarning,
                    WorldEventKind::Arrest, WorldEventKind::ArrestWarning,
                    WorldEventKind::ShotByFeds, WorldEventKind::ShotByFedsWarning, WorldEventKind::BankRobbery,
                    WorldEventKind::HardwareWarning, WorldEventKind::HardwareInstall, WorldEventKind::RecentHackCheck,
                    WorldEventKind::MembershipFee, WorldEventKind::CompanyGrowth, WorldEventKind::PlotScene,
                    WorldEventKind::GatewayExchange, WorldEventKind::MissionDeadline})
                if (kind == worldEventKindName(candidate)) parsed = candidate;
            require(parsed && (*parsed != WorldEventKind::OfferExpiry || version >= 12) &&
                    (*parsed != WorldEventKind::SecurityReset || version >= 19) &&
                    (*parsed != WorldEventKind::MissionDueCheck || version >= 48) &&
                    (*parsed != WorldEventKind::RecentHackCheck || version >= 81) &&
                    (*parsed != WorldEventKind::MembershipFee || version >= 82) &&
                    (*parsed != WorldEventKind::CompanyGrowth || version >= 84) &&
                    ((*parsed != WorldEventKind::NpcMissionDispatch && *parsed != WorldEventKind::NpcMissionAttempt) ||
                     version >= 28) && (!seizure || version >= 36) && (!legal || version >= 46) && (!robbery || version >= 51) &&
                    (!hardware || version >= 64) && (!plot || version >= 98) && (!exchange || version >= 119) &&
                    (!missionDeadline || version >= 143) && item.at("sequence").is_number_unsigned());
            const auto scene = plot ? std::optional(plotSceneValue(item.at("plot"))) : std::nullopt;
            return WorldEvent{*parsed, unsigned32(item.at("date")), item.at("sequence").get<std::uint64_t>(),
                *parsed == WorldEventKind::NpcMissionAttempt ? std::optional(string(item.at("agent"))) : std::nullopt,
                seizure ? std::optional(seizureValue(item.at("seizure"), version,
                    *parsed == WorldEventKind::GatewaySeizureWarning)) : std::nullopt,
                legal ? std::optional(legalValue(item.at("legal"), version, arrest,
                    *parsed == WorldEventKind::ArrestWarning || *parsed == WorldEventKind::ShotByFedsWarning)) : std::nullopt,
                robbery ? std::optional(robberyValue(item.at("robbery"))) : std::nullopt,
                hardware ? std::optional(hardwareValue(item.at("hardware"), version)) : std::nullopt, scene,
                exchange ? std::optional(exchangeValue(item.at("exchange"), version)) : std::nullopt,
                missionDeadline ? std::optional(unsigned32(item.at("mission"))) : std::nullopt};
        }, version >= 98 ? 260 : version >= 84 ? 259 : version >= 82 ? 258 : version >= 81 ? 257 : 256);
    if (version >= packRecordVersion && value.contains("records")) {
        const auto &records = value.at("records");
        require(records.is_object() && !records.empty() && records.size() <= PackRecord::maxOwners);
        for (const auto &[owner, entry] : records.items()) {
            fields(entry, {"schema", "fields"});
            auto &record = result.records[owner];
            record.schema = unsigned32(entry.at("schema"));
            const auto &values = entry.at("fields");
            require(values.is_object() && values.size() <= PackRecord::maxFields);
            for (const auto &[key, field] : values.items()) {
                if (field.is_string()) record.fields.emplace(key, boundedString(field, PackRecord::maxTextBytes));
                else record.fields.emplace(key, signed64(field));
            }
        }
    }
    if (value.contains("mission_due_enabled")) result.missionDueEnabled = boolean(value.at("mission_due_enabled"));
    const auto pendingValue = [](const Json &pending) {
        fields(pending, {"date", "sequence", "act", "scene"});
        require(pending.at("sequence").is_number_unsigned());
        return PlotSceneEvent{unsigned32(pending.at("date")), pending.at("sequence").get<std::uint64_t>(),
                              unsigned32(pending.at("act")), unsigned32(pending.at("scene"))};
    };
    if (value.contains("pending_plot")) {
        require(!value.contains("pending_plots"));
        const auto scene = pendingValue(value.at("pending_plot"));
        require(version >= 98 || (scene.act == 1 && scene.scene == 2));
        result.pendingPlots.push_back(scene);
    } else if (value.contains("pending_plots")) {
        result.pendingPlots = array(value.at("pending_plots"), pendingValue, 260);
        require(result.pendingPlots.size() > 1);
    }
    const auto runnableScenes = std::ranges::count_if(result.events, isPlotSceneEvent);
    require(version >= 114 || runnableScenes <= 1);
    require(version >= 120 || result.pendingPlots.empty() || runnableScenes == 0);
    require(version >= 138 || result.hasLegacyEventOrder());
    require(version >= retainedSceneOrderRecordVersion || result.hasLegacyRetainedOrder());
    result.validate();
    return result;
}
unsigned scheduleRecordVersion(const std::optional<WorldSchedule> &value) {
    if (!value)
        return baseRecordVersion;
    const auto &schedule = *value;
    if (!schedule.hasLegacyRetainedOrder()) return retainedSceneOrderRecordVersion;
    if (std::ranges::any_of(schedule.events, [](const auto &event) { return event.pack && event.legal; }))
        return personLegalEventRecordVersion;
    if (std::ranges::any_of(schedule.events, [](const auto &event) { return event.pack && event.seizure; }))
        return attachedEventRecordVersion;
    if (std::ranges::any_of(schedule.events, [](const auto &event) { return event.pack && event.pack->stateless; }))
        return statelessEventRecordVersion;
    if (!schedule.records.empty()) return packRecordVersion;
    unsigned version = baseRecordVersion;
    if (std::ranges::find(schedule.events, WorldEventKind::RecentHackCheck, &WorldEvent::kind) != schedule.events.end())
        version = 81;
    if (std::ranges::find(schedule.events, WorldEventKind::MembershipFee, &WorldEvent::kind) != schedule.events.end())
        version = 82;
    const auto runnableScenes = std::ranges::count(schedule.events, WorldEventKind::PlotScene, &WorldEvent::kind);
    if (runnableScenes || std::ranges::any_of(schedule.pendingPlots,
            [](const auto &scene) { return scene.act != 1 || scene.scene != 2; }))
        version = 98;
    if (schedule.pendingPlots.size() > 1 || runnableScenes > 1) version = 114;
    if (!schedule.pendingPlots.empty() && runnableScenes > 0) version = 120;
    if (!schedule.hasLegacyEventOrder()) version = 138;
    if (std::ranges::find(schedule.events, WorldEventKind::MissionDeadline, &WorldEvent::kind) != schedule.events.end())
        version = 143;
    return version;
}

} // namespace HackerElite::SessionRecordCodec
