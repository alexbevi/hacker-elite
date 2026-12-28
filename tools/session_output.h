// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/session_random_json.h"
#include "game/session_state.h"
#include "i18n/utf8.h"
#include <nlohmann/json.hpp>

namespace HackerElite::Probe {
// Read-only inspection, not a save schema. Password and access-code values stay private.
inline nlohmann::json sessionOutput(const SessionState &state, const ContentSet &content, std::string_view locale) {
    using Json = nlohmann::json;
    const auto text = [&](const SessionText &value) {
        auto arguments = Json::object();
        for (const auto &[key, argument] : value.arguments)
            std::visit([&](const auto &item) { arguments[key] = item; }, argument);
        return Json{{"behavior",value.behavior},{"key",value.key},{"arguments",std::move(arguments)},{"rendered",formatSessionText(content,locale,value)}};
    };
    const auto codes = [](const auto &values) {
        auto addresses = Json::array();
        for (const auto &value : values) addresses.push_back(value.address);
        return addresses;
    };
    const auto fileData=[](const FileData &file) {
        return Json{{"title",file.title},{"type",file.type},{"size",file.size},{"encrypted",file.encrypted},
                    {"compressed",file.compressed},{"version",file.version},{"software_type",file.softwareType}};
    };
    const auto bankJson=[&](const FileBank &bank) {
        auto entries=Json::array();
        for(const auto &entry:bank.entries())
            entries.push_back(entry ? Json{{"id",entry->id},{"data",fileData(entry->data)}} : Json(nullptr));
        return Json{{"entries",std::move(entries)},{"memory",bank.memory()},{"formatted",bank.formatted()},{"next_id",bank.nextId()}};
    };
    auto hosts=Json::array(),entries=Json::array(),messages=Json::array(),missions=Json::array(),logs=Json::array();
    const auto accountLog = [&](const SessionAccountLogValue &value) -> Json {
        if (const auto *log = std::get_if<SessionAccountLog>(&value))
            return {{"date",log->date},{"source",log->source},{"owner",log->owner},{"type",log->type},
                {"suspicious",log->suspicious},{"description",text(log->description)}};
        const auto &raw = std::get<AccessLog>(value); auto data = Json::array();
        for (const auto &field : raw.data) data.push_back(field ? Json(*field) : Json(nullptr));
        return {{"date",raw.date},{"source",raw.source},{"owner",raw.owner},{"type",raw.type},
            {"suspicious",raw.suspicious},{"data",std::move(data)}};
    };
    for (const auto &pair : state.account.logs.entries()) {
        if (pair.visible && pair.visible == pair.original && std::holds_alternative<SessionAccountLog>(*pair.visible))
            logs.push_back(accountLog(*pair.visible));
        else logs.push_back({{"visible",pair.visible ? accountLog(*pair.visible) : Json(nullptr)},
                             {"original",pair.original ? accountLog(*pair.original) : Json(nullptr)}});
    }
    for(const auto &host:state.hosts)hosts.push_back({{"address",host.address},{"name",text(host.name)},{"owner",text(host.owner)},
        {"x",host.location.x},{"y",host.location.y},{"listed",host.listed},{"display",host.display},
        {"files",host.files ? bankJson(*host.files) : Json(nullptr)},
        {"recent_hacks",{{"recent",host.recentHacks.recent},{"current_period",host.recentHacks.currentPeriod},
                         {"previous_period",host.recentHacks.previousPeriod}}}});
    for(const auto &entry:state.gateway.files.entries())
        entries.push_back(entry ? Json{{"id",entry->id},{"data",fileData(entry->data)}} : Json(nullptr));
    for(const auto &message:state.messages)messages.push_back({{"id",message.id},{"date",message.date},{"to",message.to},
        {"from",text(message.from)},{"subject",text(message.subject)},{"body",text(message.body)},
        {"links",message.links},{"credential_addresses",codes(message.codes)}});
    const auto contact = [&](const auto &value) -> Json {
        if (!value) return nullptr;
        const auto answer = [&](const auto &item) { return item ? text(*item) : Json(nullptr); };
        return {{"maximum_payment",value->maximumPayment},{"money_reason",answer(value->moneyReason)},
                {"target_information",answer(value->targetInformation)},{"security_information",answer(value->securityInformation)}};
    };
    for(const auto &mission:state.missions) {
        Json value{{"id",mission.id},{"type",mission.type},{"difficulty",mission.difficulty},
        {"payment",mission.payment},{"employer",text(mission.employer)},{"contact",mission.contact},{"description",text(mission.description)},
        {"details",text(mission.details)},{"target",mission.target},{"data",mission.data},{"display_file",mission.displayFile},{"links",mission.links},{"contact_terms",contact(mission.contactTerms)}};
        if (mission.recordChange) {
            const auto &change=*mission.recordChange;
            value["record_change"]={{"record",change.record},{"field",change.field},
                {"first_fragment",change.firstFragment},{"second_fragment",change.secondFragment}};
        }
        if (mission.financialQuery) {
            const auto &query = *mission.financialQuery;
            value["financial_query"] = {{"account", query.account},
                {"mode", financialQueryModeName(query.mode)},
                {"receiver", query.receiver ? Json(*query.receiver) : Json(nullptr)}};
        }
        if (mission.accountChange) {
            const auto &change = *mission.accountChange;
            value["account_change"] = {{"source", {{"bank", change.source.bank}, {"number", change.source.number}}},
                {"destination", {{"bank", change.destination.bank}, {"number", change.destination.number}}},
                {"amount", change.amount}, {"source_balance", change.sourceBalance},
                {"destination_balance", change.destinationBalance}};
        }
        if (mission.fine) {
            const auto &fine = *mission.fine;
            value["fine"] = {{"destination", {{"bank", fine.destination.bank}, {"number", fine.destination.number}}},
                {"payer", fine.payer}, {"amount", fine.amount}, {"due_date", fine.dueDate}, {"offence", text(fine.offence)}};
        }
        if (mission.allDeletionCategory) value["all_deletion_category"] = *mission.allDeletionCategory;
        if (mission.frameUserCrime) value["frame_user_crime"] = frameUserCrimeName(*mission.frameUserCrime);
        if (mission.allFileTheft) {
            const auto &objective = *mission.allFileTheft;
            value["all_file_theft"] = {{"delivery", objective.delivery}, {"file_count", objective.fileCount},
                {"total_size", objective.totalSize}, {"category", objective.category}};
        }
        missions.push_back(std::move(value));
    }
    Json initialized = nullptr;
    if (state.initializedWorld) {
        auto roles = Json::object();
        for (const auto &[role, address] : state.initializedWorld->roles) roles[initializedComputerRoleName(role)] = address;
        initialized = {{"roles", std::move(roles)}};
    }
    Json result{{"agent",state.profile.registration.name},{"gateway_index",state.profile.gateway.index},{"defcon",state.profile.gateway.defcon},
        {"gameplay_sha256",state.profile.identity->sha256},{"generation",state.generation},
        {"random_state",sessionRandomStateJson(state.randomSeed)},{"date",state.date},
        {"loan_interest_next",state.loanInterestNext ? Json(*state.loanInterestNext) : Json(nullptr)},
        {"player_convictions",state.playerConvictions ? Json(*state.playerConvictions) : Json(nullptr)},
        {"social_security",state.socialSecurity ? Json{{"host",state.socialSecurity->host ? Json(*state.socialSecurity->host) : Json(nullptr)}} : Json(nullptr)},
        {"initialized_world", std::move(initialized)},
        {"criminal",state.criminal ? Json{{"host",state.criminal->host ? Json(*state.criminal->host) : Json(nullptr)}} : Json(nullptr)},
        {"remote_files_initialized",state.remoteFilesInitialized},{"boot_complete",state.bootComplete},{"connected",state.connected},{"speed",state.speed},{"age",state.age},
        {"ratings",{{"uplink",state.uplinkRating},{"neuromancer",state.neuromancerRating},{"credit",state.creditRating}}},
        {"gateway",{{"definition",legacyResourceText(state.gateway.definition)},{"cpus",state.gateway.cpus},{"modem",state.gateway.modem},{"memory",state.gateway.memory},
            {"security",state.gateway.security},{"upgrades",state.gateway.upgrades},{"files",{{"entries",std::move(entries)},{"memory",state.gateway.files.memory()},{"formatted",state.gateway.files.formatted()},{"next_id",state.gateway.files.nextId()}}}}},
        {"account",{{"bank",state.account.bank},{"number",state.account.number},{"balance",state.account.balance},{"loan",state.account.loan},{"logs",std::move(logs)}}},
        {"hosts",std::move(hosts)},{"links",state.links},{"route",state.route},{"saved_route",state.savedRoute},
        {"credential_addresses",codes(state.codes)},{"messages",std::move(messages)},{"missions",std::move(missions)},
        {"draft",{{"to",state.draft.to},{"subject",state.draft.subject},{"body",state.draft.body},{"attachment",state.draft.attachment ? fileData(*state.draft.attachment) : Json(nullptr)}}}};
    if (!validUtf8(state.gateway.definition)) {
        auto bytes = Json::array();
        for (const unsigned char byte : state.gateway.definition)
            bytes.push_back(byte);
        result["gateway"]["definition_bytes"] = std::move(bytes);
    }
    if (state.gateway.instanceId) result["gateway"]["instance_id"] = *state.gateway.instanceId;
    if (state.gateway.proximity) result["gateway"]["proximity"] = *state.gateway.proximity;
    if (state.gateway.definitionValue) result["gateway"]["definition_value"] = *state.gateway.definitionValue;
    if (state.financial && state.financial->playerAccounts) {
        auto accounts = Json::array();
        for (const auto &reference : *state.financial->playerAccounts) {
            const auto value = state.financialAccount(reference);
            if (!value) throw std::logic_error("Unresolved player financial inspection reference");
            accounts.push_back({{"bank", reference.bank}, {"number", reference.number},
                {"balance", value->balance}, {"loan", value->loan}});
        }
        result["player_accounts"] = std::move(accounts);
    }
    if (state.progress) {
        auto &progress = result["progress"];
        progress = {{"lives_ruined", state.progress->livesRuined}, {"systems_destroyed", state.progress->systemsDestroyed},
            {"special_missions", state.progress->legacySpecialMask()}};
        const auto &objectives = state.progress->completedObjectives;
        if (!objectives.empty() && *objectives.rbegin() >= 32)
            progress["completed_objectives"] = objectives;
    }
    if (state.obituary) {
        const auto &value = *state.obituary;
        result["obituary"] = {{"handle", value.handle}, {"date", value.date}, {"reason", text(value.reason)},
            {"money", value.money}, {"uplink", value.uplink}, {"neuromancer", value.neuromancer},
            {"special_missions", value.specialMissions}, {"lives_ruined", value.livesRuined},
            {"systems_destroyed", value.systemsDestroyed}, {"high_security_hacks", value.highSecurityHacks},
            {"score", value.score}, {"demo", value.demo}, {"warez", value.warez}};
    }
    if (state.news) {
        const auto newsText = [&](const SessionNewsText &value) -> Json {
            if (const auto *literal = std::get_if<std::string>(&value)) return *literal;
            return text(std::get<SessionText>(value));
        };
        auto news = Json::array();
        for (const auto &item : *state.news)
            news.push_back({{"date", item.date}, {"type", item.type}, {"data1", item.data1}, {"data2", item.data2},
                {"headline", newsText(item.headline)}, {"details", item.details ? newsText(*item.details) : Json(nullptr)}});
        result["news"] = std::move(news);
    }
    if (state.worldSchedule) {
        if (state.worldSchedule->missionDueEnabled) {
            Json phase{{"enabled", *state.worldSchedule->missionDueEnabled}, {"event", nullptr}};
            auto checks = Json::array();
            for (const auto &event : state.worldSchedule->events)
                if (event.kind == WorldEventKind::MissionDueCheck ||
                    isStatelessPackEvent(event, "hacker-elite", "mission-due-check"))
                    checks.push_back({{"date", event.date}, {"sequence", event.sequence}});
            if (!checks.empty()) phase["event"] = checks.front();
            if (checks.size() > 1) phase["events"] = std::move(checks);
            result["mission_due"] = std::move(phase);
        }
        auto events = Json::array();
        for (const auto &event : state.worldSchedule->events) if (event.legal) {
            const auto &value = *event.legal;
            Json payload{{"name", value.name}, {"reason", text(value.reason)}};
            const auto name = event.pack ? std::string_view(event.pack->name) : worldEventKindName(event.kind);
            if (isArrestEvent(event) || isArrestWarningEvent(event))
                payload["address"] = value.address ? Json(*value.address) : Json(nullptr);
            if (value.wrappedDate) payload["wrapped_date"] = *value.wrappedDate;
            events.push_back({{"kind", name}, {"date", event.date},
                {"sequence", event.sequence}, {"legal", std::move(payload)}});
        }
        if (!events.empty()) result["legal_events"] = std::move(events);
        auto robberies = Json::array();
        for (const auto &event : state.worldSchedule->events) if (const auto payload = bankRobberyEventData(event)) {
            const auto &request = payload->transfer;
            robberies.push_back({{"kind", bankRobberyEventName}, {"date", event.date}, {"sequence", event.sequence},
                {"robbery", {{"source_bank", request.source.bank}, {"source_account", request.source.account},
                    {"destination_bank", request.destination.bank}, {"destination_account", request.destination.account},
                    {"amount", request.amount}, {"attempt_date", payload->attemptDate}}}});
        }
        if (!robberies.empty()) result["robbery_events"] = std::move(robberies);
    }
    return result;
}
}
