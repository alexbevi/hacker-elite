// SPDX-License-Identifier: GPL-3.0-or-later

// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/world_limits.h"
#include "game/session_record.h"
#include "game/session_random_json.h"
#include "content/content_set.h"
#include "debug/session_encoding.h"
#include "i18n/utf8.h"
#include "profiles/onboarding_detail.h"
#include "profiles/onboarding_identity.h"
#include <miniz.h>
#include <nlohmann/json.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>
#include <set>
#include <type_traits>

namespace HackerElite {
namespace {
using Json = nlohmann::json;
thread_local std::uint64_t recordEncodes = 0;
constexpr std::array<std::uint8_t, 8> magic{'H','E','S','E','S','S','0','1'};
[[noreturn]] void fail(SessionRecordCode code = SessionRecordCode::InvalidFields) { throw SessionRecordError(code); }
void require(bool condition) { if (!condition) fail(); }
Json parseWireJson(std::span<const std::uint8_t> bytes) {
    constexpr int maxDepth = 32;
    std::array<std::size_t, maxDepth + 1> memberCounts{};
    using Event = Json::parse_event_t;
    return Json::parse(bytes.begin(), bytes.end(), [&](int depth, Event event, Json &parsed) {
        require(depth <= maxDepth);
        switch (event) {
        case Event::object_start:
            memberCounts[depth] = 0;
            break;
        case Event::key:
            ++memberCounts[depth - 1];
            [[fallthrough]];
        case Event::value:
            if (parsed.is_string())
                require(parsed.get_ref<const std::string &>().find('\0') == std::string::npos);
            break;
        case Event::object_end:
            // The JSON object retains one member per decoded key.
            require(parsed.size() == memberCounts[depth]);
            break;
        default:
            break;
        }
        return true;
    });
}
template<class... OptionalKeys>
void fields(const Json &value, std::initializer_list<const char *> keys, OptionalKeys... optionalKeys) {
    const std::array<const char *, sizeof...(OptionalKeys)> extras{optionalKeys...};
    require(value.is_object());
    auto expected = keys.size();
    for (const auto key : extras) if (key) { ++expected; require(value.contains(key)); }
    require(value.size() == expected);
    for (const auto key : keys) require(value.contains(key));
}
std::uint32_t unsigned32(const Json &value) {
    require(value.is_number_unsigned() && value <= UINT32_MAX);
    return value.get<std::uint32_t>();
}
std::int64_t signed64(const Json &value) {
    require(value.is_number_integer() && (!value.is_number_unsigned() || value.get<std::uint64_t>() <= INT64_MAX));
    return value.get<std::int64_t>();
}
std::int32_t signed32(const Json &value) {
    const auto number = signed64(value);
    require(number >= INT32_MIN && number <= INT32_MAX);
    return static_cast<std::int32_t>(number);
}
bool boolean(const Json &value) { require(value.is_boolean()); return value.get<bool>(); }
std::string boundedString(const Json &value, std::size_t maximum) {
    require(value.is_string());
    const auto &text = value.get_ref<const std::string &>();
    require(text.size() <= maximum && text.find('\0') == text.npos);
    return text;
}
std::string string(const Json &value) { return boundedString(value, 32768); }
float binary32(const Json &value, float minimum = std::numeric_limits<float>::denorm_min(), float maximum = 1000) {
    require(value.is_number());
    const auto number = value.get<double>();
    require(std::isfinite(number) && number >= minimum && number <= maximum);
    const auto result = static_cast<float>(number);
    require(static_cast<double>(result) == number);
    return result;
}
template<class F> auto array(const Json &value, F decode, std::size_t maximum = 256) {
    require(value.is_array() && value.size() <= maximum);
    std::vector<decltype(decode(value))> result;
    result.reserve(value.size());
    for (const auto &item : value) result.push_back(decode(item));
    return result;
}
std::vector<std::string> strings(const Json &value) { return array(value, string); }
SessionRandomState randomState(const Json &value, unsigned version) {
    if (version < 140 || (version >= 141 && value.is_number_unsigned()))
        return unsigned32(value);
    fields(value, {"algorithm", "oldest", "words"});
    require(value.at("algorithm") == "linux-glibc");
    SessionRandomState::Linux state;
    const auto oldest = unsigned32(value.at("oldest"));
    const auto &words = value.at("words");
    require(oldest < state.words.size() && words.is_array() && words.size() == state.words.size());
    state.oldest = static_cast<std::uint8_t>(oldest);
    std::ranges::transform(words, state.words.begin(), unsigned32);
    return SessionRandomState(state);
}
Json textJson(const SessionText &text) {
    auto arguments = Json::object();
    for (const auto &[key, value] : text.arguments) {
        std::visit([&](const auto &item) {
            using T = std::decay_t<decltype(item)>;
            constexpr auto type = std::is_same_v<T, std::string> ? "string" : std::is_same_v<T, std::int64_t> ? "integer" : "number";
            if constexpr (std::is_same_v<T, double>) require(std::isfinite(item));
            auto &argument = arguments[key];
            argument["type"] = type;
            argument["value"] = item;
        }, value);
    }
    auto references = Json::object();
    for (const auto &[name, leaf] : text.references) references[name] = textJson(leaf);

    Json result = Json::object();
    result["behavior"] = text.behavior;
    result["key"] = text.key;
    result["arguments"] = std::move(arguments);
    result["references"] = std::move(references);
    return result;
}
SessionText text(const Json &value, unsigned version, bool leaf = false) {
    fields(value, {"behavior", "key", "arguments"}, version >= 7 ? "references" : nullptr);
    SessionText result{string(value.at("behavior")), string(value.at("key")), {}};
    const auto &arguments = value.at("arguments");
    require(arguments.is_object() && arguments.size() <= 64);
    for (const auto &[key, item] : arguments.items()) {
        require(!key.empty() && key.size() <= 255 && key.find('\0') == key.npos);
        fields(item, {"type", "value"});
        const auto type = string(item.at("type"));
        const auto &argument = item.at("value");
        if (type == "string") result.arguments.emplace(key, string(argument));
        else if (type == "integer") result.arguments.emplace(key, signed64(argument));
        else if (type == "number") {
            require(argument.is_number_float() && std::isfinite(argument.get<double>()));
            result.arguments.emplace(key, argument.get<double>());
        } else fail();
    }
    if (version >= 7) {
        const auto &references = value.at("references");
        require(references.is_object() && references.size() + result.arguments.size() <= 64 &&
            (!leaf || references.empty()));
        for (const auto &[name, reference] : references.items()) {
            require(!name.empty() && name.size() <= 64 && !result.arguments.contains(name));
            result.references.emplace(name, text(reference, version, true));
        }
    }
    return result;
}
Json codesJson(const std::vector<SessionCode> &codes) {
    auto result = Json::array();
    for (const auto &code : codes) {
        Json row{{"address", code.address}, {"value", code.value}};
        if (code.lanNode) row["lan_node"] = *code.lanNode;
        result.push_back(std::move(row));
    }
    return result;
}
std::vector<SessionCode> codes(const Json &value, unsigned version) {
    auto result = array(value, [version](const Json &item) {
        const bool scoped = version >= 115 && item.contains("lan_node");
        fields(item, {"address", "value"}, scoped ? "lan_node" : nullptr);
        SessionCode result{string(item.at("address")), string(item.at("value"))};
        if (scoped) result.lanNode = unsigned32(item.at("lan_node"));
        return result;
    });
    if (version < 5) {
        std::set<std::string_view> hosts;
        for (const auto &code : result) require(hosts.emplace(code.address).second);
    }
    return result;
}
std::uint32_t little32(const std::uint8_t *p) {
    return std::uint32_t{p[0]} | (std::uint32_t{p[1]} << 8) | (std::uint32_t{p[2]} << 16) | (std::uint32_t{p[3]} << 24);
}
std::vector<std::uint8_t> envelope(std::span<const std::uint8_t> header, std::string_view body) {
    std::vector<std::uint8_t> result;
    result.reserve(header.size() + body.size() + 4);
    result.insert(result.end(), header.begin(), header.end());
    result.insert(result.end(), body.begin(), body.end());
    const auto crc = static_cast<std::uint32_t>(mz_crc32(MZ_CRC32_INIT, result.data(), result.size()));
    for (unsigned shift = 0; shift < 32; shift += 8) result.push_back(static_cast<std::uint8_t>(crc >> shift));
    return result;
}
void supported(const OnboardingProfile &profile) {
    if (!validStandaloneOnboarding(profile) || profile.stage != OnboardingProfile::Stage::GatewayConnected)
        fail(SessionRecordCode::AgentMismatch);
    // No provider-state export/import API exists yet. Never discard required state.
    if (!profile.identity->stateSchemas.empty()) fail(SessionRecordCode::UnsupportedState);
}
Json fileJson(const FileData &file) {
    return {{"title", file.title},
            {"type", file.type},
            {"size", file.size},
            {"encrypted", file.encrypted},
            {"compressed", file.compressed},
            {"version", file.version},
            {"software_type", file.softwareType}};
}
FileData fileData(const Json &value) {
    fields(value, {"title", "type", "size", "encrypted", "compressed", "version", "software_type"});
    FileData file{string(value.at("title")),          signed32(value.at("type")),       signed32(value.at("size")),
                  signed32(value.at("encrypted")),    signed32(value.at("compressed")), binary32(value.at("version"), 0.0f),
                  signed32(value.at("software_type"))};
    file.validate();
    return file;
}
Json bankJson(const FileBank &bank) {
    auto entries = Json::array();
    for (const auto &file : bank.entries())
        entries.push_back(file ? Json{{"id", file->id}, {"data", fileJson(file->data)}} : Json(nullptr));
    return {{"entries", std::move(entries)},
            {"memory", bank.memory()},
            {"formatted", bank.formatted()},
            {"next_id", bank.nextId()}};
}
FileBank fileBank(const Json &value) {
    fields(value, {"entries", "memory", "formatted", "next_id"});
    auto entries = array(value.at("entries"), [](const Json &entry) -> std::optional<FileInstance> {
        if (entry.is_null()) return {};
        fields(entry, {"id", "data"});
        require(entry.at("id").is_number_unsigned());
        return FileInstance{entry.at("id").get<FileId>(), fileData(entry.at("data"))};
    });
    const auto &memory = value.at("memory");
    require(memory.is_array() && memory.size() <= FileBank::maxCapacity);
    std::vector<std::int32_t> map;
    map.reserve(memory.size());
    for (const auto &slot : memory)
        map.push_back(signed32(slot));
    require(value.at("next_id").is_number_unsigned());
    return FileBank::restore(std::move(entries), std::move(map), boolean(value.at("formatted")),
                             value.at("next_id").get<FileId>());
}
FileBank legacyBank(const Json &gateway) {
    struct Software {
        FileData data;
        std::uint32_t slot;
    };
    auto software = array(gateway.at("software"), [](const Json &item) {
        fields(item, {"title", "size", "slot", "version"});
        const auto title = string(item.at("title"));
        const auto size = unsigned32(item.at("size"));
        require(size > 0 && size <= FileBank::maxCapacity);
        // Only these categories were known by the version-1 launcher adapter.
        // Unknown legacy software remains type 2 with explicitly unknown category 0.
        const int category = title == "Tutorial" ? 10 : (title == "File_Copier" || title == "File_Deleter") ? 1 : 0;
        return Software{{title, 2, static_cast<std::int32_t>(size), 0, 0, binary32(item.at("version")), category},
                        unsigned32(item.at("slot"))};
    });
    FileBank bank(unsigned32(gateway.at("memory")));
    std::stable_sort(software.begin(), software.end(), [](const auto &a, const auto &b) { return a.slot < b.slot; });
    for (auto &item : software) {
        require(item.slot < bank.memory().size());
        require(bank.insert(std::move(item.data), static_cast<std::int32_t>(item.slot)).has_value());
    }
    return bank;
}
Json claimsJson(const std::vector<MissionClaim> &claims) {
    auto result = Json::array();
    for (const auto &claim : claims)
        result.push_back({{"mission", claim.mission}, {"description", claim.description}});
    return result;
}
std::vector<MissionClaim> claims(const Json &value) {
    return array(value, [](const Json &item) {
        fields(item, {"mission", "description"});
        return MissionClaim{unsigned32(item.at("mission")), string(item.at("description"))};
    });
}
Json draftJson(const SessionDraft &draft) {
    return {{"to", draft.to},
            {"subject", draft.subject},
            {"body", draft.body},
            {"attachment", draft.attachment ? fileJson(*draft.attachment) : Json(nullptr)},
            {"claims", claimsJson(draft.claims)}};
}
SessionDraft draftValue(const Json &value, unsigned version) {
    fields(value, {"to", "subject", "body", "attachment"}, version >= 7 ? "claims" : nullptr);
    SessionDraft result{string(value.at("to")), string(value.at("subject")), string(value.at("body")), {}};
    if (version >= 2 && !value.at("attachment").is_null()) result.attachment = fileData(value.at("attachment"));
    if (version >= 7) result.claims = claims(value.at("claims"));
    return result;
}
Json mailJson(const SessionMailState &mail) {
    auto pending = Json::array();
    for (const auto &queued : mail.pending)
        pending.push_back({{"id", queued.id},
                           {"date", queued.date},
                           {"sender", queued.sender},
                           {"mailbox", queued.mailbox},
                           {"draft", draftJson(queued.draft)},
                           {"after_incoming", queued.afterIncoming ? Json(*queued.afterIncoming) : Json(nullptr)}});
    return {{"uplink_score", mail.uplinkScore},
            {"neuromancer_score", mail.neuromancerScore},
            {"next_queue_id", mail.nextQueueId},
            {"next_message_id", mail.nextMessageId},
            {"pending", std::move(pending)}};
}
SessionMailState mailValue(const Json &value, unsigned version) {
    fields(value, {"uplink_score", "neuromancer_score", "next_queue_id", "next_message_id", "pending"});
    return {signed32(value.at("uplink_score")), signed32(value.at("neuromancer_score")),
            unsigned32(value.at("next_queue_id")), unsigned32(value.at("next_message_id")),
            array(value.at("pending"), [version](const Json &item) {
                fields(item, {"id", "date", "sender", "mailbox", "draft"}, version >= 43 ? "after_incoming" : nullptr);
                return SessionQueuedMail{unsigned32(item.at("id")), unsigned32(item.at("date")),
                                         string(item.at("sender")), string(item.at("mailbox")),
                                         draftValue(item.at("draft"), 7),
                                         version >= 43 && !item.at("after_incoming").is_null() ?
                                             std::optional(unsigned32(item.at("after_incoming"))) : std::nullopt};
            })};
}
Json contactJson(const SessionMissionContact &contact) {
    const auto answer = [](const auto &value) { return value ? textJson(*value) : Json(nullptr); };
    return {{"maximum_payment", contact.maximumPayment}, {"money_reason", answer(contact.moneyReason)},
            {"target_information", answer(contact.targetInformation)}, {"security_information", answer(contact.securityInformation)}};
}
SessionMissionContact contactValue(const Json &value, unsigned version) {
    fields(value, {"maximum_payment", "money_reason", "target_information", "security_information"});
    const auto answer = [&](const char *key) -> std::optional<SessionText> {
        return value.at(key).is_null() ? std::nullopt : std::optional(text(value.at(key), version));
    };
    return {signed32(value.at("maximum_payment")), answer("money_reason"), answer("target_information"),
            answer("security_information")};
}
Json accountReferenceJson(const FinancialAccountReference &reference) {
    return {{"bank", reference.bank}, {"number", reference.number}};
}
FinancialAccountReference accountReferenceValue(const Json &value) {
    fields(value, {"bank", "number"});
    return {string(value.at("bank")), signed32(value.at("number"))};
}
Json missionJson(const SessionMission &mission) {
    Json result{{"id", mission.id}, {"type", mission.type}, {"difficulty", mission.difficulty},
            {"payment", mission.payment}, {"payment_status", mission.paymentStatus}, {"employer", textJson(mission.employer)},
            {"contact", mission.contact}, {"description", textJson(mission.description)}, {"details", textJson(mission.details)},
            {"target", mission.target}, {"data", mission.data}, {"display_file", mission.displayFile}, {"links", mission.links},
            {"contact_terms", mission.contactTerms ? contactJson(*mission.contactTerms) : Json(nullptr)}};
    if (mission.recordChange) {
        const auto &change = *mission.recordChange;
        result["record_change"] = {{"record", change.record}, {"field", change.field},
                                   {"first_fragment", change.firstFragment}, {"second_fragment", change.secondFragment}};
    }
    if (mission.financialQuery) {
        const auto &query = *mission.financialQuery;
        result["financial_query"] = {
            {"account", query.account},
            {"mode", financialQueryModeName(query.mode)},
            {"receiver", query.receiver ? Json(*query.receiver) : Json(nullptr)}};
    }
    if (mission.traceHacker) result["trace_hacker"] = *mission.traceHacker;
    if (mission.traceReceiver) result["trace_receiver"] = *mission.traceReceiver;
    if (mission.accountChange) {
        const auto &change = *mission.accountChange;
        result["account_change"] = {{"source", accountReferenceJson(change.source)},
            {"destination", accountReferenceJson(change.destination)}, {"amount", change.amount},
            {"source_balance", change.sourceBalance}, {"destination_balance", change.destinationBalance}};
    }
    if (mission.fine) {
        const auto &fine = *mission.fine;
        result["fine"] = {{"destination", accountReferenceJson(fine.destination)}, {"payer", fine.payer},
            {"amount", fine.amount}, {"due_date", fine.dueDate}, {"offence", textJson(fine.offence)}};
    }
    if (mission.allDeletionCategory) result["all_deletion_category"] = *mission.allDeletionCategory;
    if (mission.frameUserCrime) result["frame_user_crime"] = frameUserCrimeName(*mission.frameUserCrime);
    if (mission.specialMission) result["special_mission"] = *mission.specialMission;
    if (mission.definition) result["definition"] = *mission.definition;
    if (mission.ruleState) result["rule_state"] = *mission.ruleState;
    if (mission.allFileTheft) {
        const auto &objective = *mission.allFileTheft;
        result["all_file_theft"] = {{"delivery", objective.delivery}, {"file_count", objective.fileCount},
            {"total_size", objective.totalSize}, {"category", objective.category}};
    }
    if (!mission.codes.empty()) result["codes"] = codesJson(mission.codes);
    if (mission.npcPriority) result["npc_priority"] = true;
    return result;
}
unsigned repeatedSpecialMissionVersion(const SessionState &state) {
    std::set<std::uint32_t> objectives;
    unsigned version = 0;
    for (const auto &mission : state.missions) {
        if (mission.specialMission && !objectives.insert(*mission.specialMission).second)
            version = 132;
    }
    if (state.missionBoard) {
        for (const auto &offer : state.missionBoard->offers) {
            const auto objective = offer.mission.specialMission;
            if (objective && !objectives.insert(*objective).second)
                return 133;
        }
    }
    return version;
}
SessionMission missionValue(const Json &item, unsigned version) {
    const auto kind = unsigned32(item.at("type"));
    require((kind == 0 && version >= 104) || kind == 1 || (kind == 2 && version >= 14) || (kind == 3 && version >= 24) ||
            (kind == 4 && version >= 17) || (kind == 5 && version >= 62) ||
            (kind == 6 && version >= 27) || (kind == 7 && version >= 29) ||
            (kind == 8 && version >= 56) || (kind == 10 && version >= 61) ||
            (kind == 20 && version >= 47));
    if (version >= 13)
        fields(item,
               {"id", "type", "difficulty", "payment", "employer", "contact", "description", "details",
                "target", "data", "display_file", "links", "payment_status", "contact_terms"},
               kind == 0   ? "special_mission"
               : kind == 4 ? "record_change"
               : kind == 3 ? "financial_query"
               : kind == 5 ? "frame_user_crime"
               : kind == 6 ? "trace_hacker"
               : kind == 7 ? "account_change"
               : kind == 20 ? "fine"
                           : nullptr,
               version >= 27 && item.contains("codes") ? "codes" : nullptr,
               version >= 27 && item.contains("npc_priority") ? "npc_priority" : nullptr,
               version >= 31 && kind == 6 && item.contains("trace_receiver") ? "trace_receiver" : nullptr,
               version >= 49 && kind == 1 && item.contains("all_file_theft") ? "all_file_theft" : nullptr,
               version >= 55 && kind == 2 && item.contains("all_deletion_category") ? "all_deletion_category" : nullptr,
               version >= 141 && item.contains("definition") ? "definition" : nullptr,
               version >= 142 && item.contains("rule_state") ? "rule_state" : nullptr);
    else fields(item, {"id", "type", "difficulty", "payment", "employer", "contact", "description", "details", "target", "data", "display_file", "links"}, version >= 7 ? "payment_status" : nullptr);
    SessionMission result{unsigned32(item.at("id")), unsigned32(item.at("type")), unsigned32(item.at("difficulty")), signed32(item.at("payment")),
            text(item.at("employer"), version), text(item.at("description"), version), text(item.at("details"), version),
            string(item.at("contact")), string(item.at("target")), string(item.at("data")), string(item.at("display_file")),
            strings(item.at("links")), version >= 7 ? signed32(item.at("payment_status")) : 0, {}};
    if (version >= 13 && !item.at("contact_terms").is_null()) result.contactTerms = contactValue(item.at("contact_terms"), version);
    if (version >= 141 && item.contains("definition")) result.definition = boundedString(item.at("definition"), 257);
    if (version >= 142 && item.contains("rule_state")) result.ruleState = signed64(item.at("rule_state"));
    if (kind == 0) {
        result.specialMission = unsigned32(item.at("special_mission"));
        require(version >= 128 || *result.specialMission < 32);
        require(version >= 136 || result.target.empty());
    }
    if (kind == 4) {
        const auto &change = item.at("record_change");
        fields(change, {"record", "field", "first_fragment", "second_fragment"});
        result.recordChange = SessionRecordChange{string(change.at("record")), string(change.at("field")),
            string(change.at("first_fragment")), string(change.at("second_fragment"))};
    }
    if (kind == 3) {
        const auto &query = item.at("financial_query");
        if (version >= 26) fields(query, {"account", "mode", "receiver"});
        else fields(query, {"account", "mode"});
        const auto mode = string(query.at("mode"));
        require(mode == "Balance" || mode == "Loan" || (version >= 26 && mode == "TraceTransfer"));
        result.financialQuery = SessionFinancialQuery{
            signed32(query.at("account")),
            mode == "Balance" ? FinancialQueryMode::Balance : mode == "Loan" ? FinancialQueryMode::Loan
                                                                          : FinancialQueryMode::TraceTransfer};
        if (version >= 26 && !query.at("receiver").is_null())
            result.financialQuery->receiver = string(query.at("receiver"));
        result.financialQuery->validate();
    }
    if (kind == 5) {
        result.frameUserCrime = parseFrameUserCrime(string(item.at("frame_user_crime")));
        require(result.frameUserCrime.has_value());
    }
    if (kind == 6) result.traceHacker = string(item.at("trace_hacker"));
    if (version >= 31 && kind == 6 && item.contains("trace_receiver")) {
        result.traceReceiver = string(item.at("trace_receiver"));
        require(version >= 59 || !result.traceReceiver->empty());
    }
    if (kind == 7) {
        const auto &change = item.at("account_change");
        fields(change, {"source", "destination", "amount", "source_balance", "destination_balance"});
        result.accountChange = AccountChangeObjective{accountReferenceValue(change.at("source")),
            accountReferenceValue(change.at("destination")), signed32(change.at("amount")),
            signed32(change.at("source_balance")), signed32(change.at("destination_balance"))};
        result.accountChange->validate();
    }
    if (kind == 20) {
        const auto &fine = item.at("fine");
        fields(fine, {"destination", "payer", "amount", "due_date", "offence"});
        result.fine = FineObjective{accountReferenceValue(fine.at("destination")), string(fine.at("payer")),
            signed32(fine.at("amount")), unsigned32(fine.at("due_date")), text(fine.at("offence"), version)};
        result.fine->validate();
    }
    if (version >= 55 && kind == 2 && item.contains("all_deletion_category"))
        result.allDeletionCategory = string(item.at("all_deletion_category"));
    if (version >= 49 && kind == 1 && item.contains("all_file_theft")) {
        const auto &objective = item.at("all_file_theft");
        fields(objective, {"delivery", "file_count", "total_size", "category"});
        result.allFileTheft = AllFileTheftObjective{string(objective.at("delivery")),
            signed32(objective.at("file_count")), signed32(objective.at("total_size")), string(objective.at("category"))};
        result.allFileTheft->validate();
    }
    if (version >= 27 && item.contains("codes")) result.codes = codes(item.at("codes"), version);
    if (version >= 27 && item.contains("npc_priority")) result.npcPriority = boolean(item.at("npc_priority"));
    return result;
}
Json boardJson(const SessionMissionBoard &board) {
    auto offers = Json::array();
    for (const auto &offer : board.offers)
        offers.push_back({{"mission", missionJson(offer.mission)}, {"date", offer.date},
                          {"public_details", textJson(offer.publicDetails)}, {"minimum_rating", offer.minimumRating},
                          {"accept_rating", offer.acceptRating}});
    return {{"next_mission_id", board.nextMissionId}, {"offers", std::move(offers)}};
}
SessionMissionBoard boardValue(const Json &value, unsigned version) {
    fields(value, {"next_mission_id", "offers"});
    const auto &next = value.at("next_mission_id");
    require(next.is_number_unsigned() && next >= 1 && next <= std::uint64_t(UINT32_MAX) + 1);
    return {next.get<std::uint64_t>(), array(value.at("offers"), [version](const Json &item) {
        fields(item, {"mission", "date", "public_details", "minimum_rating", "accept_rating"});
        auto mission = missionValue(item.at("mission"), version);
        require(!mission.specialMission || version >= 105);
        return SessionMissionOffer{std::move(mission), unsigned32(item.at("date")),
                                   text(item.at("public_details"), version), signed32(item.at("minimum_rating")),
                                   signed32(item.at("accept_rating"))};
    })};
}
Json recordsJson(const RecordBank &bank) {
    Json::array_t entries;
    entries.reserve(bank.entries().size());
    for (const auto &record : bank.entries()) {
        auto &entry = entries.emplace_back(Json::object());
        entry["id"] = record.id;
        entry["fields"] = record.fields;
    }

    Json result = Json::object();
    result["next_id"] = bank.nextId();
    result["entries"] = std::move(entries);
    return result;
}
RecordBank recordsValue(const Json &value) {
    fields(value, {"next_id", "entries"});
    require(value.at("next_id").is_number_unsigned());
    const auto &entries = value.at("entries");
    require(entries.is_array() && entries.size() <= RecordBank::maxRecords);
    std::vector<DataRecord> records;
    records.reserve(entries.size());
    for (const auto &entry : entries) {
        fields(entry, {"id", "fields"});
        require(entry.at("id").is_number_unsigned());
        const auto &values = entry.at("fields");
        require(values.is_object() && values.size() <= RecordBank::maxFields);
        RecordFields record;
        for (const auto &[key, value] : values.items()) record.emplace(key, string(value));
        records.push_back({entry.at("id").get<RecordId>(), std::move(record)});
    }
    return RecordBank::restore(std::move(records), value.at("next_id").get<RecordId>());
}
Json accessLogJson(const AccessLog &log) {
    Json::array_t data;
    data.reserve(log.data.size());
    for (const auto &field : log.data) data.push_back(field ? Json(*field) : Json(nullptr));

    Json result = Json::object();
    result["date"] = log.date;
    result["source"] = log.source;
    result["owner"] = log.owner;
    result["type"] = log.type;
    result["suspicious"] = log.suspicious;
    result["data"] = std::move(data);
    return result;
}
AccessLog accessLogValue(const Json &value) {
    fields(value, {"date", "source", "owner", "type", "suspicious", "data"});
    require(value.at("data").is_array() && value.at("data").size() == 3);
    AccessLog result{unsigned32(value.at("date")), string(value.at("source")), string(value.at("owner")),
                        signed32(value.at("type")), signed32(value.at("suspicious")), {}};
    for (std::size_t i = 0; i < result.data.size(); ++i)
        if (!value.at("data")[i].is_null()) result.data[i] = string(value.at("data")[i]);
    result.validate();
    return result;
}
Json accessLogBankJson(const AccessLogBank &bank) {
    Json::array_t result;
    result.reserve(bank.entries().size());
    for (const auto &pair : bank.entries()) {
        auto &slot = result.emplace_back(Json::object());
        slot["visible"] = pair.visible ? accessLogJson(*pair.visible) : Json(nullptr);
        slot["original"] = pair.original ? accessLogJson(*pair.original) : Json(nullptr);
    }
    return result;
}
AccessLogBank accessLogBankValue(const Json &value) {
    auto logs = array(value, [](const Json &pair) {
        fields(pair, {"visible", "original"});
        return AccessLogPair{
            pair.at("visible").is_null() ? std::nullopt : std::optional(accessLogValue(pair.at("visible"))),
            pair.at("original").is_null() ? std::nullopt : std::optional(accessLogValue(pair.at("original")))};
    }, AccessLogBank::maxSlots);
    return AccessLogBank::restore(std::move(logs));
}
Json accountLogJson(const SessionAccountLogValue &value) {
    if (const auto *log = std::get_if<SessionAccountLog>(&value))
        return {{"date", log->date}, {"source", log->source}, {"owner", log->owner}, {"type", log->type},
            {"suspicious", log->suspicious}, {"description", textJson(log->description)}};
    return accessLogJson(std::get<AccessLog>(value));
}
SessionAccountLogValue accountLogValue(const Json &value, unsigned version) {
    if (!value.contains("description")) { require(version >= 50); return accessLogValue(value); }
    fields(value, {"date", "source", "owner", "type", "suspicious", "description"});
    return SessionAccountLog{unsigned32(value.at("date")), string(value.at("source")), string(value.at("owner")),
        signed32(value.at("type")), signed32(value.at("suspicious")), text(value.at("description"), version)};
}
Json accountLogsJson(const SessionAccountLogBank &bank) {
    auto result = Json::array();
    for (const auto &pair : bank.entries()) {
        // Keep the existing compact form for identical catalog-backed copies.
        if (pair.visible && pair.visible == pair.original && std::holds_alternative<SessionAccountLog>(*pair.visible))
            result.push_back(accountLogJson(*pair.visible));
        else result.push_back({{"visible", pair.visible ? accountLogJson(*pair.visible) : Json(nullptr)},
                               {"original", pair.original ? accountLogJson(*pair.original) : Json(nullptr)}});
    }
    return result;
}
SessionAccountLogBank accountLogsValue(const Json &value, unsigned version) {
    auto logs = array(value, [version](const Json &entry) {
        if (version >= 50 && entry.contains("visible")) {
            fields(entry, {"visible", "original"});
            return SessionAccountLogPair{
                entry.at("visible").is_null() ? std::nullopt : std::optional(accountLogValue(entry.at("visible"), version)),
                entry.at("original").is_null() ? std::nullopt : std::optional(accountLogValue(entry.at("original"), version))};
        }
        require(entry.contains("description"));
        auto log = accountLogValue(entry, version);
        return SessionAccountLogPair{log, std::move(log)};
    }, version >= 57 ? SessionAccountLogBank::maxSlots : 256);
    return SessionAccountLogBank::restore(std::move(logs));
}
Json lanDiscoveryParametersJson(const LanDiscoveryParameters &value) {
    return {{"threshold", value.threshold}, {"difficulty", value.difficulty}};
}
LanDiscoveryParameters lanDiscoveryParametersValue(const Json &value) {
    fields(value, {"threshold", "difficulty"});
    return {unsigned32(value.at("threshold")), signed32(value.at("difficulty"))};
}
Json lanTopologyJson(const LanTopology &topology) {
    auto nodes = Json::array(), links = Json::array();
    for (const auto &node : topology.nodes) {
        const char *kind = node.kind == LanNodeKind::RadioTransmitter ? "radio-transmitter" :
                           node.kind == LanNodeKind::RadioReceiver ? "radio-receiver" :
                           node.kind == LanNodeKind::IsolationBridge ? "isolation-bridge" :
                           node.kind == LanNodeKind::Authentication ? "authentication" :
                           node.kind == LanNodeKind::Lock ? "lock" :
                           node.kind == LanNodeKind::Terminal ? "terminal" :
                           node.kind == LanNodeKind::LogServer ? "log-server" :
                           node.kind == LanNodeKind::FileServer ? "file-server" :
                           node.kind == LanNodeKind::FaxPrinter ? "fax-printer" :
                           node.kind == LanNodeKind::SessionKeyServer ? "session-key-server" :
                           node.kind == LanNodeKind::Modem ? "modem" :
                           node.kind == LanNodeKind::MainServer ? "main-server" :
                           node.kind == LanNodeKind::Hub ? "hub" : "router";
        Json value{{"id", node.id}, {"kind", kind},
                   {"x", node.x}, {"y", node.y}, {"visibility", node.visibility}};
        if (node.scan) value["scan"] = lanDiscoveryParametersJson(*node.scan);
        if (node.passwordChallenge) {
            const auto key = node.kind == LanNodeKind::Terminal ? "terminal_password" :
                             node.kind == LanNodeKind::LogServer ? "log_server_password" : "modem_password";
            value[key] = {{"password", node.passwordChallenge->password}, {"difficulty", node.passwordChallenge->difficulty}};
        }
        if (node.authentication) {
            const auto &auth = *node.authentication;
            auto locks = Json::array();
            for (const auto id : auth.locks) locks.push_back(id ? Json(*id) : Json(nullptr));
            value["authentication"] = {{"password", auth.password.password}, {"difficulty", auth.password.difficulty},
                {"cypher_difficulty", auth.cypherDifficulty}, {"password_level", auth.requirements.at(0).security},
                {"cypher_level", auth.requirements.at(1).security}, {"locks", std::move(locks)}};
        }
        if (node.lock) value["lock_state"] = {{"enabled", node.lock->enabled}, {"auxiliary", node.lock->auxiliary}};
        if (node.isolationBridge) {
            auto locks = Json::array();
            for (const auto id : node.isolationBridge->locks) locks.push_back(id ? Json(*id) : Json(nullptr));
            value["isolation_locks"] = std::move(locks);
        }
        if (!node.validSubnets.empty()) value["valid_subnets"] = node.validSubnets;
        if (node.terminalDialUp) value["terminal_dial_up"] = *node.terminalDialUp;
        if (node.receiverFrequency) value["receiver_frequency"] = *node.receiverFrequency;
        if (node.terminalRadios.size() == 1) value["terminal_radio"] = node.terminalRadios.front();
        else if (!node.terminalRadios.empty()) value["terminal_radios"] = node.terminalRadios;
        if (node.mainServerGuards) {
            auto guards = Json::array();
            for (const auto id : *node.mainServerGuards) guards.push_back(id ? Json(*id) : Json(nullptr));
            value["main_server_guards"] = std::move(guards);
        }
        if (node.mainServerSecurity) {
            const auto &security = *node.mainServerSecurity;
            value["main_server_security"] = {{"password", security.password.password},
                {"password_level", security.requirements.at(0).security},
                {"voice_level", security.requirements.at(1).security}};
        }
        if (node.faxNote) value["fax_note"] = textJson(*node.faxNote);
        if (node.authoredNote) value["authored_note"] = *node.authoredNote;
        nodes.push_back(std::move(value));
    }
    for (const auto &link : topology.links) {
        Json value{{"from", link.from}, {"to", link.to}, {"visibility", link.visibility}};
        if (link.probe) value["probe"] = lanDiscoveryParametersJson(*link.probe);
        if (link.anchors) {
            const auto &anchors = *link.anchors;
            value["anchors"] = {{"from", {anchors.from.x, anchors.from.y}}, {"to", {anchors.to.x, anchors.to.y}}};
        }
        links.push_back(std::move(value));
    }
    return {{"nodes", std::move(nodes)}, {"links", std::move(links)}};
}
LanTopology lanTopologyValue(const Json &value, unsigned version) {
    fields(value, {"nodes", "links"});
    LanTopology topology{
        array(value.at("nodes"), [version](const Json &node) {
            const bool hasScan = version >= 66 && node.contains("scan");
            const auto kind = string(node.at("kind"));
            require(kind == "router" || kind == "hub" || (version >= 68 && kind == "main-server") ||
                    (version >= 69 && kind == "modem") || (version >= 70 && kind == "terminal") ||
                    (version >= 71 && (kind == "lock" || kind == "authentication")) ||
                    (version >= 72 && kind == "isolation-bridge") ||
                    (version >= 75 && (kind == "radio-transmitter" || kind == "radio-receiver")) ||
                    (version >= 79 && kind == "log-server") ||
                    (version >= 80 && (kind == "fax-printer" || kind == "session-key-server")) ||
                    (version >= 135 && kind == "file-server"));
            const char *passwordKey = kind == "terminal" ? "terminal_password" :
                kind == "modem" ? "modem_password" : kind == "log-server" ? "log_server_password" : nullptr;
            const bool hasPassword = passwordKey && node.contains(passwordKey);
            const bool hasFrequency = kind == "radio-receiver" && (version < 88 || node.contains("receiver_frequency"));
            fields(node, {"id", "kind", "x", "y", "visibility"}, hasScan ? "scan" : nullptr,
                   hasPassword ? passwordKey : nullptr, kind == "authentication" ? "authentication" : nullptr,
                   kind == "lock" ? "lock_state" : nullptr, kind == "isolation-bridge" ? "isolation_locks" : nullptr,
                   version >= 73 && node.contains("valid_subnets") ? "valid_subnets" : nullptr,
                   version >= 74 && node.contains("terminal_dial_up") ? "terminal_dial_up" : nullptr,
                   hasFrequency ? "receiver_frequency" : nullptr,
                   version >= 75 && node.contains("terminal_radio") ? "terminal_radio" : nullptr,
                   version >= 76 && node.contains("main_server_guards") ? "main_server_guards" : nullptr,
                   version >= 77 && node.contains("terminal_radios") ? "terminal_radios" : nullptr,
                   version >= 80 && kind == "fax-printer" && node.contains("fax_note") ? "fax_note" : nullptr,
                   version >= 86 && node.contains("authored_note") ? "authored_note" : nullptr,
                   version >= 115 && kind == "main-server" && node.contains("main_server_security") ? "main_server_security" : nullptr);
            const auto type = kind == "radio-transmitter" ? LanNodeKind::RadioTransmitter :
                              kind == "radio-receiver" ? LanNodeKind::RadioReceiver :
                              kind == "isolation-bridge" ? LanNodeKind::IsolationBridge :
                              kind == "authentication" ? LanNodeKind::Authentication : kind == "lock" ? LanNodeKind::Lock :
                              kind == "terminal" ? LanNodeKind::Terminal : kind == "modem" ? LanNodeKind::Modem :
                              kind == "log-server" ? LanNodeKind::LogServer :
                              kind == "file-server" ? LanNodeKind::FileServer :
                              kind == "fax-printer" ? LanNodeKind::FaxPrinter :
                              kind == "session-key-server" ? LanNodeKind::SessionKeyServer :
                              kind == "main-server" ? LanNodeKind::MainServer :
                              kind == "hub" ? LanNodeKind::Hub : LanNodeKind::Router;
            LanNode result{unsigned32(node.at("id")), type,
                           signed32(node.at("x")), signed32(node.at("y")), unsigned32(node.at("visibility"))};
            if (hasScan) result.scan = lanDiscoveryParametersValue(node.at("scan"));
            if (hasPassword) {
                const auto &password = node.at(passwordKey);
                fields(password, {"password", "difficulty"});
                result.passwordChallenge = SessionPasswordChallenge{string(password.at("password")),
                                                                signed32(password.at("difficulty"))};
            }
            if (type == LanNodeKind::Authentication) {
                const auto &auth = node.at("authentication");
                fields(auth, {"password", "difficulty", "cypher_difficulty", "password_level", "cypher_level", "locks"});
                const auto &locks = auth.at("locks");
                require(locks.is_array() && locks.size() == 3);
                LanAuthentication observed{{string(auth.at("password")), signed32(auth.at("difficulty"))},
                    signed32(auth.at("cypher_difficulty")), {
                        {SecurityChallengeKind::Password, signed32(auth.at("password_level"))},
                        {SecurityChallengeKind::Cypher, signed32(auth.at("cypher_level"))}}};
                for (unsigned i = 0; i < observed.locks.size(); ++i)
                    if (!locks[i].is_null()) observed.locks[i] = unsigned32(locks[i]);
                result.authentication = std::move(observed);
            }
            if (type == LanNodeKind::Lock) {
                const auto &lock = node.at("lock_state");
                fields(lock, {"enabled", "auxiliary"});
                result.lock = LanLock{boolean(lock.at("enabled")), boolean(lock.at("auxiliary"))};
            }
            if (type == LanNodeKind::IsolationBridge) {
                const auto &locks = node.at("isolation_locks");
                require(locks.is_array() && locks.size() == 2);
                auto &bridge = result.isolationBridge.emplace();
                for (unsigned i = 0; i < bridge.locks.size(); ++i)
                    if (!locks[i].is_null()) bridge.locks[i] = unsigned32(locks[i]);
            }
            if (node.contains("valid_subnets"))
                result.validSubnets = array(node.at("valid_subnets"), unsigned32, LanTopology::maxNodes);
            if (node.contains("terminal_dial_up")) result.terminalDialUp = unsigned32(node.at("terminal_dial_up"));
            if (hasFrequency) result.receiverFrequency = signed32(node.at("receiver_frequency"));
            if (node.contains("terminal_radios")) {
                require(!node.contains("terminal_radio"));
                result.terminalRadios = array(node.at("terminal_radios"), unsigned32, LanNode::maxTerminalReceivers);
                require(result.terminalRadios.size() >= 2);
            } else if (node.contains("terminal_radio")) {
                result.terminalRadios.push_back(unsigned32(node.at("terminal_radio")));
            }
            if (node.contains("main_server_guards")) {
                auto &guards = result.mainServerGuards.emplace();
                const auto &slots = node.at("main_server_guards");
                require(slots.is_array() && slots.size() == guards.size());
                for (std::size_t i = 0; i < guards.size(); ++i)
                    if (!slots[i].is_null()) guards[i] = unsigned32(slots[i]);
            }
            if (node.contains("main_server_security")) {
                const auto &security = node.at("main_server_security");
                fields(security, {"password", "password_level", "voice_level"});
                result.mainServerSecurity = LanMainServerSecurity{
                    {string(security.at("password")), LanMainServerSecurity::passwordDifficulty},
                    {{SecurityChallengeKind::Password, signed32(security.at("password_level"))},
                     {SecurityChallengeKind::Voice, signed32(security.at("voice_level"))}}};
            }
            if (node.contains("fax_note")) result.faxNote = text(node.at("fax_note"), version);
            if (node.contains("authored_note")) {
                require(version >= 87 || type == LanNodeKind::Terminal || type == LanNodeKind::FaxPrinter);
                result.authoredNote = boundedString(node.at("authored_note"), 4096);
            }
            return result;
        }, LanTopology::maxNodes),
        array(value.at("links"), [version](const Json &link) {
            const bool hasProbe = version >= 67 && link.contains("probe");
            const bool hasAnchors = version >= 85 && link.contains("anchors");
            fields(link, {"from", "to", "visibility"}, hasProbe ? "probe" : nullptr, hasAnchors ? "anchors" : nullptr);
            LanLink result{unsigned32(link.at("from")), unsigned32(link.at("to")), unsigned32(link.at("visibility"))};
            if (hasProbe) result.probe = lanDiscoveryParametersValue(link.at("probe"));
            if (hasAnchors) {
                const auto &anchors = link.at("anchors");
                fields(anchors, {"from", "to"});
                const auto offset = [](const Json &point) {
                    require(point.is_array() && point.size() == 2);
                    return LanLinkAnchors::Offset{binary32(point[0], 0.0f), binary32(point[1], 0.0f)};
                };
                result.anchors = LanLinkAnchors{offset(anchors.at("from")), offset(anchors.at("to"))};
            }
            return result;
        }, LanTopology::maxLinks)
    };
    require(version >= 116 || !topology.hasParallelOrLoopbackLinks());
    return topology;
}
Json companyWorldJson(const SessionCompanyWorld &world) {
    auto companies = Json::array(), computers = Json::array();
    for (const auto &company : world.companies) {
        Json value{{"name", company.name}, {"mailbox", company.mailbox}, {"public_host", company.publicHost},
            {"type", company.type}, {"size", company.size}, {"growth", company.growth}, {"alignment", company.alignment},
            {"mailbox_targetable", company.mailboxTargetable}};
        if (company.administrator) value["administrator"] = *company.administrator;
        if (company.managingDirector) value["managing_director"] = *company.managingDirector;
        if (company.stock) value["stock"] = {{"month", company.stock->month}, {"prices", company.stock->prices}};
        if (company.repeatedName) value["native_name"] = *company.repeatedName;
        companies.push_back(std::move(value));
    }
    for (const auto &computer : world.computers) {
        Json challenges = nullptr;
        if (computer.highSecurity) {
            challenges = Json::array();
            for (const auto &challenge : *computer.highSecurity)
                challenges.push_back({{"kind", challenge.kind == SecurityChallengeKind::Password ? "password" :
                    challenge.kind == SecurityChallengeKind::Voice ? "voice" : "cypher"},
                                      {"security", challenge.security}});
        }
        auto systems = Json::array();
        for (const auto &system : computer.security.systems)
            systems.push_back({{"type", system.type}, {"level", system.level}, {"enabled", system.enabled}});
        Json value{{"address", computer.address}, {"name", computer.name}, {"company", computer.company},
            {"running", computer.running}, {"externally_open", computer.externallyOpen},
            {"login_difficulty", computer.loginDifficulty}, {"records", recordsJson(computer.records)},
            {"cypher_difficulty", computer.cypherDifficulty ? Json(*computer.cypherDifficulty) : Json(nullptr)},
            {"high_security", std::move(challenges)},
            {"logs", computer.logs ? accessLogBankJson(*computer.logs) : Json(nullptr)},
            {"security", {{"type", computer.security.type}, {"speed", computer.security.speed},
                {"action", computer.security.action}, {"systems", std::move(systems)}}}};
        if (computer.passwordChallenge)
            value["password_challenge"] = {{"password", computer.passwordChallenge->password},
                                            {"difficulty", computer.passwordChallenge->difficulty}};
        if (computer.layout) {
            switch (*computer.layout) {
            case ComputerLayout::FileServer: value["layout"] = "file-server"; break;
            case ComputerLayout::LanRouter: value["layout"] = "lan-router"; break;
            case ComputerLayout::AccessTerminal: value["layout"] = "access-terminal"; break;
            case ComputerLayout::PlotPersonal: value["layout"] = "plot-personal"; break;
            }
        }
        if (computer.revelationVersion) value["revelation_version"] = *computer.revelationVersion;
        if (computer.revelationDate) value["revelation_date"] = *computer.revelationDate;
        if (computer.lanTopology) value["lan_topology"] = lanTopologyJson(*computer.lanTopology);
        if (computer.siteNotice) {
            const auto &notice = *computer.siteNotice;
            value["site_notice"] = {{"title", textJson(notice.title)}, {"subtitle", textJson(notice.subtitle)},
                                    {"body", textJson(notice.body)}};
        }
        computers.push_back(std::move(value));
    }
    return {{"companies", std::move(companies)}, {"computers", std::move(computers)}};
}
SessionCompanyWorld companyWorldValue(const Json &value, unsigned version) {
    fields(value, {"companies", "computers"});
    return {
        array(value.at("companies"), [version](const Json &item) {
            fields(item, {"name", "mailbox", "public_host", "type", "size", "growth", "alignment", "mailbox_targetable"},
                   version >= 33 && item.contains("administrator") ? "administrator" : nullptr,
                   version >= 44 && item.contains("managing_director") ? "managing_director" : nullptr,
                   version >= 83 && item.contains("stock") ? "stock" : nullptr,
                   version >= 139 && item.contains("native_name") ? "native_name" : nullptr);
            if (version < 16) require(!string(item.at("mailbox")).empty() && !string(item.at("public_host")).empty());
            const auto size = signed32(item.at("size"));
            require(size >= 0 || version >= 84);
            std::optional<CompanyStockHistory> stock;
            if (item.contains("stock")) {
                const auto &value = item.at("stock");
                fields(value, {"month", "prices"});
                const auto month = unsigned32(value.at("month"));
                const auto prices = array(value.at("prices"), signed32, 12);
                require(month < 12 && prices.size() == 12);
                stock.emplace();
                stock->month = static_cast<std::uint8_t>(month);
                std::ranges::copy(prices, stock->prices.begin());
            }
            return SessionCompany{string(item.at("name")), string(item.at("mailbox")), string(item.at("public_host")),
                signed32(item.at("type")), size, signed32(item.at("growth")),
                signed32(item.at("alignment")), boolean(item.at("mailbox_targetable")),
                version >= 33 && item.contains("administrator") && !item.at("administrator").is_null()
                    ? std::optional(string(item.at("administrator"))) : std::nullopt,
                version >= 44 && item.contains("managing_director") && !item.at("managing_director").is_null()
                    ? std::optional(string(item.at("managing_director"))) : std::nullopt, stock,
                item.contains("native_name") ? std::optional(string(item.at("native_name"))) : std::nullopt};
        }),
        array(value.at("computers"), [version](const Json &item) {
            fields(item, {"address", "name", "company", "running", "externally_open", "login_difficulty", "security"},
                   version >= 15 ? "records" : "accounts", version >= 21 ? "cypher_difficulty" : nullptr,
                   version >= 22 ? "high_security" : nullptr, version >= 25 ? "logs" : nullptr,
                   version >= 30 && item.contains("password_challenge") ? "password_challenge" : nullptr,
                   version >= 52 && item.contains("layout") ? "layout" : nullptr,
                   version >= 60 && item.contains("revelation_version") ? "revelation_version" : nullptr,
                   version >= 101 && item.contains("revelation_date") ? "revelation_date" : nullptr,
                   version >= 65 && item.contains("lan_topology") ? "lan_topology" : nullptr,
                   version >= 122 && item.contains("site_notice") ? "site_notice" : nullptr);
            const auto &security = item.at("security");
            fields(security, {"type", "speed", "action", "systems"});
            SessionComputer result{string(item.at("address")), string(item.at("name")), string(item.at("company")),
                {signed32(security.at("type")), signed32(security.at("speed")), signed32(security.at("action")),
                    array(security.at("systems"), [](const Json &system) {
                        fields(system, {"type", "level", "enabled"});
                        return SecuritySystemState{signed32(system.at("type")), signed32(system.at("level")),
                            boolean(system.at("enabled")), false};
                    })},
                signed32(item.at("login_difficulty")), boolean(item.at("running")), boolean(item.at("externally_open")), {}};
            if (version >= 15) result.records = recordsValue(item.at("records"));
            else {
                const auto accounts = array(item.at("accounts"), [](const Json &account) {
                    fields(account, {"name", "password", "security"});
                    return SessionComputerAccount{string(account.at("name")), string(account.at("password")),
                        signed32(account.at("security"))};
                });
                for (const auto &account : accounts) result.addAccount(account);
            }
            if (version >= 30 && item.contains("password_challenge") && !item.at("password_challenge").is_null()) {
                const auto &challenge = item.at("password_challenge");
                fields(challenge, {"password", "difficulty"});
                result.passwordChallenge = SessionPasswordChallenge{string(challenge.at("password")), signed32(challenge.at("difficulty"))};
            }
            if (version >= 25 && !item.at("logs").is_null()) result.logs = accessLogBankValue(item.at("logs"));
            if (version >= 52 && item.contains("layout")) {
                const auto layout = string(item.at("layout"));
                if (layout == "file-server") result.layout = ComputerLayout::FileServer;
                else if (version >= 63 && layout == "lan-router") result.layout = ComputerLayout::LanRouter;
                else if (version >= 78 && layout == "access-terminal") result.layout = ComputerLayout::AccessTerminal;
                else if (version >= 96 && layout == "plot-personal") result.layout = ComputerLayout::PlotPersonal;
                else require(false);
            }
            if (version >= 60 && item.contains("revelation_version"))
                result.revelationVersion = binary32(item.at("revelation_version"), 0.0f);
            if (version >= 101 && item.contains("revelation_date")) {
                require(version >= 130 || result.revelationVersion > 0.0f);
                result.revelationDate = unsigned32(item.at("revelation_date"));
            }
            if (version >= 65 && item.contains("lan_topology"))
                result.lanTopology = lanTopologyValue(item.at("lan_topology"), version);
            if (version >= 122 && item.contains("site_notice")) {
                const auto &notice = item.at("site_notice");
                fields(notice, {"title", "subtitle", "body"});
                result.siteNotice = SessionComputer::SiteNotice{text(notice.at("title"), version),
                    text(notice.at("subtitle"), version), text(notice.at("body"), version)};
            }
            if (version >= 21 && !item.at("cypher_difficulty").is_null())
                result.cypherDifficulty = signed32(item.at("cypher_difficulty"));
            if (version >= 22 && !item.at("high_security").is_null()) {
                result.highSecurity = array(item.at("high_security"), [version](const Json &challenge) {
                    fields(challenge, {"kind", "security"});
                    const auto kind = string(challenge.at("kind"));
                    require(kind == "password" || kind == "cypher" || (version >= 40 && kind == "voice"));
                    return SessionSecurityChallenge{kind == "password" ? SecurityChallengeKind::Password :
                        kind == "voice" ? SecurityChallengeKind::Voice : SecurityChallengeKind::Cypher,
                                                    signed32(challenge.at("security"))};
                });
            }
            return result;
        }, version >= 53 ? maxWorldHosts : 256)};
}
Json messageJson(const SessionMessage &message) {
    Json value{{"id", message.id}, {"date", message.date}, {"to", message.to}, {"sender", message.sender},
               {"from", textJson(message.from)}, {"subject", textJson(message.subject)}, {"body", textJson(message.body)},
               {"links", message.links}, {"codes", codesJson(message.codes)}};
    if (message.attachment) value["attachment"] = fileJson(*message.attachment);
    return value;
}
SessionMessage messageValue(const Json &item, unsigned version) {
    const bool attached = version >= 109 && item.contains("attachment");
    fields(item, {"id", "date", "to", "from", "subject", "body", "links", "codes"}, version >= 7 ? "sender" : nullptr,
           attached ? "attachment" : nullptr);
    return {unsigned32(item.at("id")), unsigned32(item.at("date")), string(item.at("to")),
        text(item.at("from"), version), text(item.at("subject"), version), text(item.at("body"), version),
        strings(item.at("links")), codes(item.at("codes"), version), version >= 7 ? string(item.at("sender")) : std::string{},
        attached ? std::optional(fileData(item.at("attachment"))) : std::nullopt};
}
Json incomingMailJson(const std::optional<SessionIncomingMail> &incoming) {
    if (!incoming) return nullptr;
    auto messages = Json::array();
    for (const auto &message : incoming->messages) messages.push_back(messageJson(message));
    return {{"next_message_id", incoming->nextMessageId}, {"messages", std::move(messages)}};
}
std::optional<SessionIncomingMail> incomingMailValue(const Json &value, unsigned version) {
    if (value.is_null()) return {};
    fields(value, {"next_message_id", "messages"});
    return SessionIncomingMail{unsigned32(value.at("next_message_id")),
        array(value.at("messages"), [version](const Json &item) { return messageValue(item, version); })};
}
Json personRatingsJson(const SessionRatings &ratings) {
    const auto value = [](const auto &field) { return field ? Json(*field) : Json(nullptr); };
    return {{"uplink", value(ratings.uplink)}, {"neuromancer", value(ratings.neuromancer)},
            {"credit", value(ratings.credit)}, {"uplink_score", value(ratings.uplinkScore)},
            {"neuromancer_score", value(ratings.neuromancerScore)}};
}
SessionRatings personRatingsValue(const Json &ratings) {
    fields(ratings, {"uplink", "neuromancer", "credit", "uplink_score", "neuromancer_score"});
    const auto value = [&](const char *key) -> std::optional<std::int32_t> {
        return ratings.at(key).is_null() ? std::nullopt : std::optional(signed32(ratings.at(key)));
    };
    return {value("uplink"), value("neuromancer"), value("credit"), value("uplink_score"), value("neuromancer_score")};
}
Json actorConnectionJson(const std::optional<SessionActorConnection> &connection) {
    if (!connection) return nullptr;
    return {{"trace", connection->trace}, {"cursor", connection->cursor}, {"route", connection->route}};
}
std::optional<SessionActorConnection> actorConnectionValue(const Json &value) {
    if (value.is_null()) return {};
    fields(value, {"trace", "cursor", "route"});
    const auto trace = unsigned32(value.at("trace")); require(trace <= UINT8_MAX);
    return SessionActorConnection{std::uint8_t(trace), signed32(value.at("cursor")), strings(value.at("route"))};
}
Json actorWorldJson(const SessionActorWorld &world) {
    Json order = Json::array(), mailboxes = Json::array();
    for (const auto &reference : world.order)
        order.push_back(std::visit([](const auto &actor) -> Json {
            using T = std::decay_t<decltype(actor)>;
            if constexpr (std::is_same_v<T, PlayerActor>) return {{"kind", "player"}};
            else if constexpr (std::is_same_v<T, PersonActor>) return {{"kind", "person"}, {"person", actor.person}};
            else return {{"kind", "mailbox"}, {"company", actor.company}};
        }, reference));
    for (const auto &mailbox : world.mailboxes) {
        Json value = {{"company", mailbox.company},
            {"local_host", mailbox.localHost ? Json(*mailbox.localHost) : Json(nullptr)},
            {"status", mailbox.status ? Json(*mailbox.status) : Json(nullptr)}, {"ratings", personRatingsJson(mailbox.ratings)},
            {"incoming_mail", incomingMailJson(mailbox.incomingMail)}, {"connection", actorConnectionJson(mailbox.connection)}};
        if (mailbox.remoteHost) value["remote_host"] = *mailbox.remoteHost;
        mailboxes.push_back(std::move(value));
    }
    return {{"order", std::move(order)}, {"mailboxes", std::move(mailboxes)}};
}
SessionActorWorld actorWorldValue(const Json &value, unsigned version) {
    fields(value, {"order", "mailboxes"});
    return {array(value.at("order"), [](const Json &reference) -> SessionActorReference {
        const auto kind = string(reference.at("kind"));
        if (kind == "player") { fields(reference, {"kind"}); return PlayerActor{}; }
        if (kind == "person") { fields(reference, {"kind", "person"}); return PersonActor{unsigned32(reference.at("person"))}; }
        require(kind == "mailbox"); fields(reference, {"kind", "company"});
        return MailboxActor{string(reference.at("company"))};
    }, SessionActorWorld::maxActors), array(value.at("mailboxes"), [version](const Json &mailbox) {
        if (version >= 45) fields(mailbox, {"company", "local_host", "status", "ratings", "incoming_mail", "connection"},
            version >= 54 && mailbox.contains("remote_host") ? "remote_host" : nullptr);
        else if (version >= 42) fields(mailbox, {"company", "local_host", "status", "ratings", "incoming_mail"});
        else if (version >= 41) fields(mailbox, {"company", "local_host", "status", "ratings"});
        else fields(mailbox, {"company", "local_host", "status"});
        return SessionMailboxPerson{string(mailbox.at("company")),
            mailbox.at("local_host").is_null() ? std::nullopt : std::optional(string(mailbox.at("local_host"))),
            mailbox.at("status").is_null() ? std::nullopt : std::optional(signed32(mailbox.at("status"))),
            version >= 41 ? personRatingsValue(mailbox.at("ratings")) : SessionRatings{},
            version >= 42 ? incomingMailValue(mailbox.at("incoming_mail"), version) : std::nullopt,
            version >= 45 ? actorConnectionValue(mailbox.at("connection")) : std::nullopt,
            version >= 54 && mailbox.contains("remote_host") && !mailbox.at("remote_host").is_null()
                ? std::optional(string(mailbox.at("remote_host"))) : std::nullopt};
    })};
}
Json populationJson(const SessionPopulation &population) {
    auto people = Json::array();
    for (const auto &person : population.people)
        people.push_back({{"id", person.id}, {"name", person.name}, {"local_host", person.localHost},
            {"remote_host", person.remoteHost}, {"phone", person.phone}, {"age", person.age},
            {"photo", person.photo}, {"voice", person.voice}, {"targetable", person.targetable},
            {"agent", person.agent ? Json{{"handle", person.agent->handle}} : Json(nullptr)},
            {"ratings", personRatingsJson(person.ratings)}, {"incoming_mail", incomingMailJson(person.incomingMail)},
            {"connection", actorConnectionJson(person.connection)}});
    return {{"next_person_id", population.nextPersonId}, {"people", std::move(people)},
            {"academic_host", population.academicHost ? Json(*population.academicHost) : Json(nullptr)}};
}
SessionPopulation populationValue(const Json &value, unsigned version) {
    fields(value, {"next_person_id", "people", "academic_host"});
    return {unsigned32(value.at("next_person_id")), array(value.at("people"), [version](const Json &person) {
        if (version >= 45)
            fields(person, {"id", "name", "local_host", "remote_host", "phone", "age", "photo", "voice", "targetable", "agent", "ratings", "incoming_mail", "connection"});
        else if (version >= 42)
            fields(person, {"id", "name", "local_host", "remote_host", "phone", "age", "photo", "voice", "targetable", "agent", "ratings", "incoming_mail"});
        else if (version >= 41)
            fields(person, {"id", "name", "local_host", "remote_host", "phone", "age", "photo", "voice", "targetable", "agent", "ratings"});
        else fields(person, {"id", "name", "local_host", "remote_host", "phone", "age", "photo", "voice", "targetable", "agent"});
        SessionPerson result{unsigned32(person.at("id")), string(person.at("name")), string(person.at("local_host")),
            string(person.at("remote_host")), string(person.at("phone")), signed32(person.at("age")),
            signed32(person.at("photo")), signed32(person.at("voice")), boolean(person.at("targetable")), {}};
        if (version >= 41) result.ratings = personRatingsValue(person.at("ratings"));
        if (version >= 42) result.incomingMail = incomingMailValue(person.at("incoming_mail"), version);
        if (version >= 45) result.connection = actorConnectionValue(person.at("connection"));
        if (!person.at("agent").is_null()) {
            const auto &agent = person.at("agent");
            if (version >= 41) fields(agent, {"handle"});
            else fields(agent, {"handle", "uplink_rating"});
            result.agent = SessionAgentFacts{string(agent.at("handle"))};
            if (version < 41) result.ratings.uplink = signed32(agent.at("uplink_rating"));
        }
        return result;
    }), value.at("academic_host").is_null() ? std::nullopt : std::optional(string(value.at("academic_host")))};
}
SessionSocialSecurity socialSecurityValue(const Json &value) {
    fields(value, {"host"});
    return {value.at("host").is_null() ? std::nullopt : std::optional(string(value.at("host")))};
}
SessionCriminalDatabase criminalDatabaseValue(const Json &value) {
    fields(value, {"host"});
    return {value.at("host").is_null() ? std::nullopt : std::optional(string(value.at("host")))};
}
Json financialJson(const SessionFinancialWorld &world) {
    auto banks = Json::array(), people = Json::array();
    for (const auto &bank : world.banks) {
        Json::array_t accounts;
        accounts.reserve(bank.accounts.entries().size());
        for (const auto &entry : bank.accounts.entries()) {
            auto &value = accounts.emplace_back(Json::object());
            value["number"] = entry.number;
            if (entry.holder) value["holder"] = *entry.holder;
            if (const auto *owned = std::get_if<OwnedFinancialAccount>(&entry.value)) {
                value["kind"] = "owned";
                value["person"] = owned->person;
                value["balance"] = owned->balance;
                value["loan"] = owned->loan;
                value["logs"] = accessLogBankJson(owned->logs);
            } else if (const auto *player = std::get_if<PlayerFinancialAccount>(&entry.value)) {
                value["kind"] = "player";
                value["balance"] = player->balance;
                value["loan"] = player->loan;
                value["logs"] = accountLogsJson(player->logs);
            } else {
                value["kind"] = "current";
            }
        }
        const auto previous = bank.accounts.previousNumber();
        banks.push_back({{"host", bank.host}, {"previous_number", previous ? Json(*previous) : Json(nullptr)},
                         {"accounts", std::move(accounts)}});
    }
    for (const auto &person : world.people) {
        auto accounts = Json::array();
        for (const auto &reference : person.accounts)
            accounts.push_back(accountReferenceJson(reference));
        people.push_back({{"person", person.person},
                          {"current_account", person.currentAccount ? Json(*person.currentAccount) : Json(nullptr)},
                          {"accounts", std::move(accounts)}});
    }
    Json result{{"banks", std::move(banks)}, {"people", std::move(people)}};
    if (world.playerAccounts) {
        result["player_accounts"] = Json::array();
        for (const auto &reference : *world.playerAccounts)
            result["player_accounts"].push_back(accountReferenceJson(reference));
    }
    return result;
}
SessionFinancialWorld financialValue(const Json &value, unsigned version, SessionState &state) {
    fields(value, {"banks", "people"}, version >= 39 && value.contains("player_accounts") ? "player_accounts" : nullptr);
    SessionFinancialWorld result{array(value.at("banks"), [version](const Json &bank) {
        fields(bank, {"host", "previous_number", "accounts"});
        auto accounts = array(bank.at("accounts"), [version](const Json &account) -> FinancialAccount {
            const auto kind = string(account.at("kind"));
            const auto hasHolder = version >= 97 && account.contains("holder");
            const auto holder = [&]() -> std::optional<std::string> {
                if (!hasHolder) return {};
                return boundedString(account.at("holder"), 32);
            };
            if (kind == "current") {
                fields(account, {"number", "kind"}, hasHolder ? "holder" : nullptr);
                return {signed32(account.at("number")), CurrentFinancialAccount{}, holder()};
            }
            if (kind == "player") {
                require(version >= 39);
                fields(account, {"number", "kind", "balance", "loan", "logs"}, hasHolder ? "holder" : nullptr);
                return {signed32(account.at("number")), PlayerFinancialAccount{
                    signed32(account.at("balance")), signed32(account.at("loan")),
                    version >= 57 ? accountLogsValue(account.at("logs"), version) :
                    SessionAccountLogBank::fromRaw(accessLogBankValue(account.at("logs")))}, holder()};
            }
            require(kind == "owned");
            fields(account, {"number", "kind", "person", "balance", "loan", "logs"});
            auto logs = accessLogBankValue(account.at("logs"));
            return {signed32(account.at("number")), OwnedFinancialAccount{unsigned32(account.at("person")),
                signed32(account.at("balance")), signed32(account.at("loan")), std::move(logs)}};
        }, FinancialBank::maxAccounts);
        return SessionFinancialBank{string(bank.at("host")), FinancialBank::restore(std::move(accounts),
            bank.at("previous_number").is_null() ? std::nullopt : std::optional(signed32(bank.at("previous_number"))))};
    }), array(value.at("people"), [version, &state](const Json &person) {
        if (version >= 41) fields(person, {"person", "current_account", "accounts"});
        else fields(person, {"person", "credit_rating", "current_account", "accounts"});
        const auto id = unsigned32(person.at("person"));
        if (version < 41) {
            auto *owner = state.findPerson(id); require(owner);
            owner->ratings.credit = signed32(person.at("credit_rating"));
        }
        return SessionPersonFinancial{id,
            person.at("current_account").is_null() ? std::nullopt : std::optional(unsigned32(person.at("current_account"))),
            array(person.at("accounts"), [](const Json &reference) {
                return accountReferenceValue(reference);
            })};
    })};
    if (value.contains("player_accounts") && !value.at("player_accounts").is_null())
        result.playerAccounts = array(value.at("player_accounts"), [](const Json &reference) {
            return accountReferenceValue(reference);
        }, 256);
    return result;
}
Json initializedWorldJson(const SessionInitializedWorld &world) {
    auto roles = Json::object();
    for (const auto &[role, address] : world.roles) roles[initializedComputerRoleName(role)] = address;
    return {{"roles", std::move(roles)}};
}
SessionInitializedWorld initializedWorldValue(const Json &value, unsigned version) {
    fields(value, {"roles"});
    const auto roleLimit = 6U + (version >= 89) + (version >= 92 ? fixedNoticeRoles.size() : 0U) +
        (version >= 93) + (version >= 94);
    require(value.at("roles").is_object() && value.at("roles").size() <= roleLimit);
    SessionInitializedWorld result;
    for (const auto &[name, address] : value.at("roles").items()) {
        const auto role = initializedComputerRole(name);
        require(role && (*role != InitializedComputerRole::StockMarket || version >= 89) &&
                (!isFixedNoticeRole(*role) || version >= 92) &&
                (*role != InitializedComputerRole::Introversion || version >= 93) &&
                (*role != InitializedComputerRole::Protovision || version >= 94));
        result.roles.emplace(*role, string(address));
    }
    return result;
}
Json npcWorldJson(const SessionNpcWorld &world) {
    auto people = Json::array();
    for (const auto &person : world.people) {
        auto missions = Json::array();
        for (const auto &mission : person.missions) missions.push_back(missionJson(mission));
        people.push_back({{"person", person.person}, {"status", person.status}, {"links", person.links},
                          {"codes", codesJson(person.codes)}, {"missions", std::move(missions)}});
    }
    return {{"player_status", world.playerStatus}, {"people", std::move(people)}};
}
SessionNpcWorld npcWorldValue(const Json &value, unsigned version) {
    fields(value, {"player_status", "people"});
    return {signed32(value.at("player_status")), array(value.at("people"), [version](const Json &item) {
        fields(item, {"person", "status", "links", "codes", "missions"});
        return SessionNpcPerson{unsigned32(item.at("person")), signed32(item.at("status")),
            strings(item.at("links")), codes(item.at("codes"), version),
            array(item.at("missions"), [version](const Json &mission) { return missionValue(mission, version); })};
    })};
}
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
Json newsTextJson(const SessionNewsText &value) {
    if (const auto *literal = std::get_if<std::string>(&value)) return *literal;
    return textJson(std::get<SessionText>(value));
}
SessionNewsText newsTextValue(const Json &value, unsigned version, std::size_t maximum) {
    if (value.is_string()) return boundedString(value, maximum);
    return text(value, version);
}
Json newsJson(const std::vector<SessionNews> &news) {
    auto result = Json::array();
    for (const auto &item : news)
        result.push_back({{"date", item.date}, {"type", item.type}, {"data1", item.data1}, {"data2", item.data2},
            {"headline", newsTextJson(item.headline)}, {"details", item.details ? newsTextJson(*item.details) : Json(nullptr)}});
    return result;
}
std::vector<SessionNews> newsValue(const Json &value, unsigned version) {
    return array(value, [version](const Json &item) {
        fields(item, {"date", "type", "data1", "data2", "headline", "details"});
        SessionNews result{unsigned32(item.at("date")), signed32(item.at("type")),
            boundedString(item.at("data1"), 127), boundedString(item.at("data2"), 127),
            newsTextValue(item.at("headline"), version, 127)};
        if (!item.at("details").is_null()) result.details = newsTextValue(item.at("details"), version, 16383);
        return result;
    }, 4096);
}
Json obituaryJson(const SessionObituary &value) {
    return {{"handle", value.handle}, {"date", value.date}, {"reason", textJson(value.reason)},
        {"money", value.money}, {"uplink", value.uplink}, {"neuromancer", value.neuromancer},
        {"special_missions", value.specialMissions}, {"lives_ruined", value.livesRuined},
        {"systems_destroyed", value.systemsDestroyed}, {"high_security_hacks", value.highSecurityHacks},
        {"score", value.score}, {"demo", value.demo}, {"warez", value.warez}};
}
SessionObituary obituaryValue(const Json &value, unsigned version) {
    fields(value, {"handle", "date", "reason", "money", "uplink", "neuromancer", "special_missions",
        "lives_ruined", "systems_destroyed", "high_security_hacks", "score", "demo", "warez"});
    return {string(value.at("handle")), unsigned32(value.at("date")), text(value.at("reason"), version),
        signed32(value.at("money")), signed32(value.at("uplink")), signed32(value.at("neuromancer")),
        signed32(value.at("special_missions")), signed32(value.at("lives_ruined")), signed32(value.at("systems_destroyed")),
        signed32(value.at("high_security_hacks")), signed32(value.at("score")), boolean(value.at("demo")), boolean(value.at("warez"))};
}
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
constexpr unsigned gatewayNameBytesVersion = 145;
constexpr unsigned gatewaySnapshotVersion = 146;

Json gatewayBytesJson(const std::string &name) {
    if (validUtf8(name)) return name;
    auto bytes = Json::array();
    for (const unsigned char byte : name)
        bytes.push_back(byte);
    return bytes;
}

std::string gatewayBytesValue(const Json &value, unsigned version, std::size_t maximum = 127) {
    if (value.is_string()) return boundedString(value, maximum);
    require(version >= gatewayNameBytesVersion && value.is_array() && !value.empty() && value.size() <= maximum);
    std::string name;
    name.reserve(value.size());
    for (const auto &item : value) {
        const auto byte = unsigned32(item);
        require(byte > 0 && byte <= 255);
        name.push_back(static_cast<char>(byte));
    }
    require(!validUtf8(name));
    return name;
}

Json gatewaySnapshotJson(const GatewayDefinition &definition) {
    const auto point = [](GatewayPoint value) { return Json::array({value.x, value.y}); };
    const auto slots = [&](const auto &locations) {
        auto result = Json::array();
        for (const auto value : locations) result.push_back(point(value));
        return result;
    };
    return {{"description", gatewayBytesJson(definition.description)}, {"cost", definition.cost},
        {"max_upgrades", definition.maxUpgrades}, {"bandwidth", definition.bandwidth},
        {"width", definition.width}, {"height", definition.height}, {"cpus", slots(definition.cpus)},
        {"memory", slots(definition.memory)}, {"security", slots(definition.security)},
        {"modem", point(definition.modem)}, {"power", point(definition.power)},
        {"image_index", definition.imageIndex}, {"artwork_stem", gatewayBytesJson(definition.artworkStem)}};
}

GatewayDefinition gatewaySnapshotValue(const Json &value, std::string_view name, unsigned version) {
    fields(value, {"description", "cost", "max_upgrades", "bandwidth", "width", "height", "cpus",
                   "memory", "security", "modem", "power", "image_index", "artwork_stem"});
    const auto point = [](const Json &item) {
        require(item.is_array() && item.size() == 2);
        return GatewayPoint{signed32(item[0]), signed32(item[1])};
    };
    GatewayDefinition result{std::string(name), gatewayBytesValue(value.at("description"), version, 255),
        signed32(value.at("cost")), signed32(value.at("max_upgrades")), signed32(value.at("bandwidth")),
        signed32(value.at("width")), signed32(value.at("height")), array(value.at("cpus"), point, 32),
        array(value.at("memory"), point, 1024), array(value.at("security"), point, 64),
        point(value.at("modem")), point(value.at("power")), unsigned32(value.at("image_index")),
        gatewayBytesValue(value.at("artwork_stem"), version, 255)};
    require(result.validSnapshot());
    return result;
}

Json exchangeJson(const GatewayExchange &order) {
    Json result{{"definition", gatewayBytesJson(order.definition)}, {"cpus", order.maxCpus}, {"memory", order.maxMemory},
        {"security", order.maxSecurity}, {"value", order.value}};
    if (order.snapshot) result["definition_snapshot"] = gatewaySnapshotJson(*order.snapshot);
    return result;
}
GatewayExchange exchangeValue(const Json &value, unsigned version) {
    fields(value, {"definition", "cpus", "memory", "security", "value"},
        version >= gatewaySnapshotVersion && value.contains("definition_snapshot") ? "definition_snapshot" : nullptr);
    GatewayExchange result{gatewayBytesValue(value.at("definition"), version), unsigned32(value.at("cpus")),
        unsigned32(value.at("memory")), unsigned32(value.at("security")), signed32(value.at("value"))};
    if (value.contains("definition_snapshot"))
        result.snapshot = gatewaySnapshotValue(value.at("definition_snapshot"), result.definition, version);
    result.validate();
    return result;
}
Json gatewayJson(const SessionGateway &gateway) {
    Json result{{"definition", gatewayBytesJson(gateway.definition)}, {"cpus", gateway.cpus}, {"modem", gateway.modem},
        {"memory", gateway.memory}, {"security", gateway.security}, {"upgrades", gateway.upgrades},
        {"files", bankJson(gateway.files)}};
    if (gateway.instanceId) result["instance_id"] = *gateway.instanceId;
    if (gateway.proximity) result["proximity"] = *gateway.proximity;
    if (gateway.snapshot) result["definition_snapshot"] = gatewaySnapshotJson(*gateway.snapshot);
    if (gateway.definitionValue) result["definition_value"] = *gateway.definitionValue;
    if (gateway.selfDestructed) result["self_destructed"] = true;
    if (gateway.readyExchange) result["ready_exchange"] = exchangeJson(*gateway.readyExchange);
    return result;
}
SessionGateway gatewayValue(const Json &gateway, unsigned version) {
    const bool legacy = version == 1;
    fields(gateway, {"definition", "cpus", "modem", "memory", "security", "upgrades", legacy ? "software" : "files"},
        version >= 34 && gateway.contains("instance_id") ? "instance_id" : nullptr,
        version >= 36 && gateway.contains("proximity") ? "proximity" : nullptr,
        version >= 38 && gateway.contains("definition_value") ? "definition_value" : nullptr,
        version >= 118 && gateway.contains("self_destructed") ? "self_destructed" : nullptr,
        version >= 119 && gateway.contains("ready_exchange") ? "ready_exchange" : nullptr,
        version >= gatewaySnapshotVersion && gateway.contains("definition_snapshot") ? "definition_snapshot" : nullptr);
    SessionGateway result{gatewayBytesValue(gateway.at("definition"), version), array(gateway.at("cpus"), unsigned32),
        unsigned32(gateway.at("modem")), unsigned32(gateway.at("memory")), strings(gateway.at("security")),
        strings(gateway.at("upgrades")), legacy ? legacyBank(gateway) : fileBank(gateway.at("files"))};
    if (gateway.contains("instance_id") && !gateway.at("instance_id").is_null())
        result.instanceId = signed32(gateway.at("instance_id"));
    if (gateway.contains("proximity") && !gateway.at("proximity").is_null())
        result.proximity = signed32(gateway.at("proximity"));
    if (gateway.contains("definition_value") && !gateway.at("definition_value").is_null())
        result.definitionValue = signed32(gateway.at("definition_value"));
    if (gateway.contains("self_destructed")) result.selfDestructed = boolean(gateway.at("self_destructed"));
    if (gateway.contains("definition_snapshot"))
        result.snapshot = gatewaySnapshotValue(gateway.at("definition_snapshot"), result.definition, version);
    if (gateway.contains("ready_exchange")) result.readyExchange = exchangeValue(gateway.at("ready_exchange"), version);
    return result;
}
Json scheduleJson(const WorldSchedule &schedule) {
    auto events = Json::array();
    for (const auto &event : schedule.events) {
        Json item{{"kind", worldEventKindName(event.kind)}, {"date", event.date}, {"sequence", event.sequence}};
        if (event.agent) item["agent"] = *event.agent;
        if (event.mission) item["mission"] = *event.mission;
        if (event.seizure) item["seizure"] = seizureJson(*event.seizure);
        if (event.legal) item["legal"] = legalJson(*event.legal,
            event.kind == WorldEventKind::Arrest || event.kind == WorldEventKind::ArrestWarning);
        if (event.robbery) item["robbery"] = robberyJson(*event.robbery);
        if (event.hardware) item["hardware"] = hardwareJson(*event.hardware);
        if (event.exchange) item["exchange"] = exchangeJson(*event.exchange);
        if (event.plot) item["plot"] = {{"act", event.plot->act}, {"scene", event.plot->scene}};
        events.push_back(std::move(item));
    }
    Json result{{"next_sequence", schedule.nextSequence}, {"events", std::move(events)}};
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
           version >= 114 && value.contains("pending_plots") ? "pending_plots" : nullptr);
    require(value.at("next_sequence").is_number_unsigned());
    WorldSchedule result{value.at("next_sequence").get<std::uint64_t>(),
        array(value.at("events"), [version](const Json &item) {
            require(item.is_object() && item.contains("kind"));
            const auto kind = string(item.at("kind"));
            const bool seizure = kind == "gateway-seizure" || kind == "gateway-seizure-warning";
            const bool arrest = kind == "arrest" || kind == "arrest-warning";
            const bool shooting = kind == "shot-by-feds" || kind == "shot-by-feds-warning";
            const bool legal = arrest || shooting;
            const bool robbery = kind == "bank-robbery";
            const bool hardware = kind == "hardware-warning" || kind == "hardware-install";
            const bool plot = kind == "plot-scene";
            const bool exchange = kind == "gateway-exchange";
            const bool missionDeadline = kind == "mission-deadline";
            fields(item, {"kind", "date", "sequence"}, version >= 28 && kind == "npc-attempt" ? "agent" : nullptr,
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
            std::optional<PlotScene> scene;
            if (plot) {
                const auto &payload = item.at("plot");
                fields(payload, {"act", "scene"});
                scene = PlotScene{unsigned32(payload.at("act")), unsigned32(payload.at("scene"))};
            }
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
        }, version >= 98 ? 260 : version >= 84 ? 259 : version >= 82 ? 258 : version >= 81 ? 257 : 256)};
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
    const auto runnableScenes = std::ranges::count(result.events, WorldEventKind::PlotScene, &WorldEvent::kind);
    require(version >= 114 || runnableScenes <= 1);
    require(version >= 120 || result.pendingPlots.empty() || runnableScenes == 0);
    require(version >= 138 || result.hasLegacyEventOrder());
    result.validate();
    return result;
}
void appendCampaignFields(Json &result, const SessionState &state, unsigned version) {
    if (state.campaignPrograms && version >= 126) {
        result["campaign_programs"] = *state.campaignPrograms;
    } else {
        if (const auto stored = state.campaignProgramVersion("revelation")) result["plot_revelation_version"] = *stored;
        if (const auto stored = state.campaignProgramVersion("faith")) result["plot_faith_version"] = *stored;
    }
    if (state.plotPhase) result["plot_phase"] = {{"act", state.plotPhase->act}, {"scene", state.plotPhase->scene}};
    for (const auto &[owner, values] : state.campaignState.owners())
        for (const auto &[key, value] : values)
            result["campaign_state"][owner][key] = std::visit([](const auto &entry) { return Json(entry); }, value);
    if (state.hasCampaignVersionReport()) {
        Json rows = Json::array();
        for (const auto &row : state.campaignVersionReport)
            rows.push_back({{"program", row.program}, {"label", textJson(row.label)}});
        result["campaign_version_report"] = std::move(rows);
        if (state.additionalCampaignVersionReportEntries)
            result["campaign_version_report_extra_entries"] = state.additionalCampaignVersionReportEntries;
    }
    if (state.plotVictory) {
        const auto &victory = *state.plotVictory;
        result["plot_victory"] = {{"description", textJson(victory.description)},
                                  {"code", victory.code ? Json(*victory.code) : Json(nullptr)}};
    }
    if (state.plotRecoveryGate) result["plot_recovery_gate"] = *state.plotRecoveryGate;
    if (!state.plotAgents.empty()) {
        auto roles = Json::array();
        for (const auto &[role, person] : state.plotAgents) roles.push_back({{"role", role}, {"person", person}});
        result["plot_agents"] = std::move(roles);
    }
    if (!state.plotPersonNames.empty()) {
        auto names = Json::array();
        for (const auto &[role, name] : state.plotPersonNames) names.push_back({{"role", role}, {"name", name}});
        result["plot_agent_names"] = std::move(names);
    }
    if (state.plotInfections) result["plot_infections"] = *state.plotInfections;
    if (state.plotInfectionAttempts) result["plot_infection_attempts"] = *state.plotInfectionAttempts;
    if (state.plotTracerAddress) result["plot_tracer_address"] = *state.plotTracerAddress;
}

void readCampaignFields(const Json &value, SessionState &result, unsigned version) {
    if (value.contains("plot_revelation_version"))
        result.setCampaignProgramVersion("revelation", binary32(value.at("plot_revelation_version"), 0.0f, std::numeric_limits<float>::max()));
    if (value.contains("plot_faith_version")) {
        require(result.campaignPrograms.has_value());
        result.setCampaignProgramVersion("faith", binary32(value.at("plot_faith_version"), 0.0f, std::numeric_limits<float>::max()));
    }
    if (value.contains("campaign_programs")) {
        const auto &programs = value.at("campaign_programs");
        require(programs.is_object() && programs.size() <= SessionState::maxCampaignPrograms);
        result.campaignPrograms.emplace();
        for (const auto &[name, stored] : programs.items())
            result.setCampaignProgramVersion(name, binary32(stored, 0.0f, std::numeric_limits<float>::max()));
    }
    if (version >= 111 && value.contains("plot_phase")) {
        const auto &phase = value.at("plot_phase");
        fields(phase, {"act", "scene"});
        result.plotPhase = PlotScene{unsigned32(phase.at("act")), unsigned32(phase.at("scene"))};
    }
    if (version >= 112 && value.contains("plot_victory")) {
        const auto &victory = value.at("plot_victory");
        fields(victory, {"description", "code"});
        result.plotVictory = SessionCampaignVictory{text(victory.at("description"), version),
            victory.at("code").is_null() ? std::nullopt : std::optional(string(victory.at("code")))};
    }
    if (version >= 113 && value.contains("plot_recovery_gate"))
        result.plotRecoveryGate = boolean(value.at("plot_recovery_gate"));
    if (version >= 121 && version < 124 && value.contains("plot_site_visited") && boolean(value.at("plot_site_visited"))) {
        require(result.campaignPrograms.has_value());
        result.campaignState.set(baseCampaignOwner, campaignSiteVisitedKey, 1);
    }
    if (version >= 124 && value.contains("campaign_state")) {
        const auto &owners = value.at("campaign_state");
        const auto maxOwners = version == 124 ? 32u : CampaignState::maxOwners;
        const auto maxValues = version == 124 ? 64u : CampaignState::maxValuesPerOwner;
        require(owners.is_object() && !owners.empty() && owners.size() <= maxOwners);
        for (const auto &[owner, values] : owners.items()) {
            require(values.is_object() && !values.empty() && values.size() <= maxValues);
            for (const auto &[key, entry] : values.items()) {
                if (version >= 144 && entry.is_string()) result.campaignState.set(owner, key, string(entry));
                else result.campaignState.set(owner, key, signed64(entry));
            }
        }
    }
    if (version >= 110 && version < 125 && value.contains("plot_faction")) {
        const auto faction = signed32(value.at("plot_faction"));
        require(result.campaignPrograms && faction >= -1 && faction <= 1);
        const auto scoped = result.campaignState.get(baseCampaignOwner, campaignFactionKey);
        require(!scoped || *scoped == faction);
        result.campaignState.set(baseCampaignOwner, campaignFactionKey, faction);
    }
    if (value.contains("plot_versions_published") && boolean(value.at("plot_versions_published")))
        result.campaignVersionReport = SessionState::legacyCampaignVersionReport();
    if (value.contains("campaign_version_report")) {
        result.campaignVersionReport = array(value.at("campaign_version_report"), [version](const Json &row) {
            fields(row, {"program", "label"});
            return SessionState::CampaignVersionRow{boundedString(row.at("program"), 64), text(row.at("label"), version)};
        }, SessionState::maxCampaignVersionRows);
        require(result.hasCampaignVersionReport());
    }
    if (value.contains("campaign_version_report_extra_entries")) {
        result.additionalCampaignVersionReportEntries = unsigned32(value.at("campaign_version_report_extra_entries"));
        require(result.additionalCampaignVersionReportEntries > 0);
    }
    if (version >= 99 && value.contains("plot_agents")) {
        const auto &roles = value.at("plot_agents");
        require(roles.is_array() && !roles.empty() && roles.size() <= maxPlotRoles);
        for (const auto &row : roles) {
            fields(row, {"role", "person"});
            require(result.plotAgents.emplace(boundedString(row.at("role"), 64), unsigned32(row.at("person"))).second);
        }
    }
    if (version >= 137 && value.contains("plot_agent_names")) {
        const auto &names = value.at("plot_agent_names");
        require(names.is_array() && !names.empty() && names.size() <= maxPlotRoles);
        for (const auto &row : names) {
            fields(row, {"role", "name"});
            require(result.plotPersonNames.emplace(boundedString(row.at("role"), 64),
                                                  boundedString(row.at("name"), 127)).second);
        }
    }
    if (version >= 100 && value.contains("plot_infections")) {
        result.plotInfections = array(value.at("plot_infections"),
            [](const Json &address) { return boundedString(address, 23); }, maxWorldHosts);
    }
    if (version >= 102 && value.contains("plot_infection_attempts"))
        result.plotInfectionAttempts = unsigned32(value.at("plot_infection_attempts"));
    if (version >= 103 && value.contains("plot_tracer_address"))
        result.plotTracerAddress = boundedString(value.at("plot_tracer_address"), 23);
}

Json stateJson(const SessionState &state, unsigned version) {
    Json::array_t hosts;
    hosts.reserve(state.hosts.size());
    for (const auto &host : state.hosts) {
        auto &value = hosts.emplace_back(Json::object());
        value["address"] = host.address;
        value["targetable"] = host.targetable ? Json(*host.targetable) : Json(nullptr);
        value["name"] = textJson(host.name);
        value["owner"] = textJson(host.owner);
        value["x"] = host.location.x;
        value["y"] = host.location.y;
        value["listed"] = host.listed;
        value["display"] = host.display;
        value["files"] = host.files ? bankJson(*host.files) : Json(nullptr);

        auto &hacks = value["recent_hacks"];
        hacks["recent"] = host.recentHacks.recent;
        hacks["current_period"] = host.recentHacks.currentPeriod;
        hacks["previous_period"] = host.recentHacks.previousPeriod;
        if (host.lanDialUp) value["lan_dial_up"] = {{"computer", host.lanDialUp->computer}, {"node", host.lanDialUp->node}};
    }

    auto logs = accountLogsJson(state.account.logs);
    auto messages = Json::array(), missions = Json::array();
    for (const auto &message : state.messages) messages.push_back(messageJson(message));
    for (const auto &mission : state.missions) missions.push_back(missionJson(mission));
    Json result{{"generation", state.generation}, {"random_state", sessionRandomStateJson(state.randomSeed)}, {"date", state.date},
        {"remote_files_initialized", state.remoteFilesInitialized},
        {"world_next_update", state.worldNextUpdate}, {"mail", state.mail ? mailJson(*state.mail) : Json(nullptr)},
        {"mission_board", state.missionBoard ? boardJson(*state.missionBoard) : Json(nullptr)},
        {"company_world", state.companyWorld ? companyWorldJson(*state.companyWorld) : Json(nullptr)},
        {"population", state.population ? populationJson(*state.population) : Json(nullptr)},
        {"social_security", state.socialSecurity ? Json{{"host", state.socialSecurity->host ? Json(*state.socialSecurity->host) : Json(nullptr)}} : Json(nullptr)},
        {"initialized_world", state.initializedWorld ? initializedWorldJson(*state.initializedWorld) : Json(nullptr)},
        {"criminal", state.criminal ? Json{{"host", state.criminal->host ? Json(*state.criminal->host) : Json(nullptr)}} : Json(nullptr)},
        {"high_security_hacks", state.highSecurityHacks ? Json(*state.highSecurityHacks) : Json(nullptr)},
        {"financial", state.financial ? financialJson(*state.financial) : Json(nullptr)},
        {"loan_interest_next", state.worldSchedule ? Json(nullptr) : Json(*state.loanInterestNext)},
        {"world_schedule", state.worldSchedule ? scheduleJson(*state.worldSchedule) : Json(nullptr)},
        {"player_convictions", state.playerConvictions ? Json(*state.playerConvictions) : Json(nullptr)},
        {"boot_complete", state.bootComplete}, {"connected", state.connected}, {"speed", state.speed}, {"age", state.age},
        {"ratings", {{"uplink", state.uplinkRating}, {"neuromancer", state.neuromancerRating}, {"credit", state.creditRating}}},
        {"gateway", gatewayJson(state.gateway)},
        {"account", {{"bank", state.account.bank}, {"number", state.account.number}, {"balance", state.account.balance}, {"loan", state.account.loan}, {"logs", std::move(logs)}}},
        {"hosts", std::move(hosts)}, {"links", state.links}, {"codes", codesJson(state.codes)}, {"route", state.route}, {"saved_route", state.savedRoute},
        {"messages", std::move(messages)}, {"missions", std::move(missions)},
        {"draft", draftJson(state.draft)}};
    if (state.winningCodeMask) result["winning_code_mask"] = *state.winningCodeMask;
    if (state.npcWorld) result["npc_world"] = npcWorldJson(*state.npcWorld);
    if (state.actorWorld) result["actor_world"] = actorWorldJson(*state.actorWorld);
    if (state.personNames) result["person_names"] = {{"forenames", state.personNames->forenames},
        {"surnames", state.personNames->surnames}, {"aliases", state.personNames->aliases}};
    if (state.obituary) result["obituary"] = obituaryJson(*state.obituary);
    if (state.news) result["news"] = newsJson(*state.news);
    if (!state.stockHoldings.empty()) {
        auto positions = Json::array();
        for (const auto &[company, holding] : state.stockHoldings)
            positions.push_back({{"company", company}, {"shares", holding.shares}, {"paid", holding.paid}});
        result["stock_holdings"] = std::move(positions);
    }
    if (state.progress) {
        auto &progress = result["progress"];
        progress = {{"lives_ruined", state.progress->livesRuined}, {"systems_destroyed", state.progress->systemsDestroyed}};
        if (version >= 128) progress["completed_objectives"] = state.progress->completedObjectives;
        else progress["special_missions"] = state.progress->legacySpecialMask();
    }
    appendCampaignFields(result, state, version);
    if (!state.personalMail.empty()) {
        auto rows = Json::array();
        for (const auto &message : state.personalMail) {
            Json row{{"computer", message.computer}, {"id", message.id}, {"recipient", message.recipient},
                {"subject", textJson(message.subject)}, {"body", textJson(message.body)}};
            if (version >= 107) row["status"] = personalMailStatusName(message.status);
            else row["cancelled"] = message.status == SessionPersonalMail::Status::Cancelled;
            if (message.additionalPending) row["additional_pending"] = message.additionalPending;
            rows.push_back(std::move(row));
        }
        result["personal_mail"] = std::move(rows);
    }
    return result;
}
SessionState state(const Json &value, OnboardingProfile profile, unsigned version) {
    const bool legacy = version == 1;
    if (version >= 13)
        fields(value, {"generation", "random_state", "date", "boot_complete", "connected", "speed", "age", "ratings",
            "gateway", "account", "hosts", "links", "codes", "route", "saved_route", "messages", "missions", "draft",
            "remote_files_initialized", "world_next_update", "mail", "mission_board", "loan_interest_next",
            "company_world", "world_schedule", "player_convictions"}, version >= 16 ? "population" : nullptr,
            version >= 18 ? "social_security" : nullptr, version >= 20 ? "initialized_world" : nullptr,
            version >= 21 ? "criminal" : nullptr, version >= 22 ? "high_security_hacks" : nullptr,
            version >= 23 ? "financial" : nullptr,
            version >= 28 && value.contains("npc_world") ? "npc_world" : nullptr,
            version >= 32 && value.contains("actor_world") ? "actor_world" : nullptr,
            version >= 35 && value.contains("person_names") ? "person_names" : nullptr,
            version >= 36 && value.contains("obituary") ? "obituary" : nullptr,
            version >= 37 && value.contains("progress") ? "progress" : nullptr,
            version >= 46 && value.contains("news") ? "news" : nullptr,
            version >= 91 && value.contains("stock_holdings") ? "stock_holdings" : nullptr,
            version >= 95 && version < 126 && value.contains("plot_revelation_version") ? "plot_revelation_version" : nullptr,
            version >= 99 && value.contains("plot_agents") ? "plot_agents" : nullptr,
            version >= 100 && value.contains("plot_infections") ? "plot_infections" : nullptr,
            version >= 102 && value.contains("plot_infection_attempts") ? "plot_infection_attempts" : nullptr,
            version >= 103 && value.contains("plot_tracer_address") ? "plot_tracer_address" : nullptr,
            version >= 106 && value.contains("personal_mail") ? "personal_mail" : nullptr,
            version >= 108 && version < 126 && value.contains("plot_faith_version") ? "plot_faith_version" : nullptr,
            version >= 110 && version < 125 && value.contains("plot_faction") ? "plot_faction" : nullptr,
            version >= 111 && value.contains("plot_phase") ? "plot_phase" : nullptr,
            version >= 112 && value.contains("plot_victory") ? "plot_victory" : nullptr,
            version >= 113 && value.contains("plot_recovery_gate") ? "plot_recovery_gate" : nullptr,
            version >= 121 && version < 124 && value.contains("plot_site_visited") ? "plot_site_visited" : nullptr,
            version >= 123 && version < 127 && value.contains("plot_versions_published") ? "plot_versions_published" : nullptr,
            version >= 124 && value.contains("campaign_state") ? "campaign_state" : nullptr,
            version >= 126 && value.contains("campaign_programs") ? "campaign_programs" : nullptr,
            version >= 127 && value.contains("campaign_version_report") ? "campaign_version_report" : nullptr,
            version >= 131 && value.contains("campaign_version_report_extra_entries")
                ? "campaign_version_report_extra_entries" : nullptr,
            version >= 129 && value.contains("winning_code_mask") ? "winning_code_mask" : nullptr,
            version >= 137 && value.contains("plot_agent_names") ? "plot_agent_names" : nullptr);
    else if (version >= 11)
        fields(value, {"generation", "random_state", "date", "boot_complete", "connected", "speed", "age", "ratings",
            "gateway", "account", "hosts", "links", "codes", "route", "saved_route", "messages", "missions", "draft",
            "remote_files_initialized", "world_next_update", "mail", "mission_board", "loan_interest_next",
            "company_world", "world_schedule"});
    else if (version >= 9)
        fields(value, {"generation", "random_state", "date", "boot_complete", "connected", "speed", "age", "ratings",
            "gateway", "account", "hosts", "links", "codes", "route", "saved_route", "messages", "missions", "draft",
            "remote_files_initialized", "world_next_update", "mail", "mission_board", "loan_interest_next"},
            version >= 10 ? "company_world" : nullptr);
    else if (version >= 7)
        fields(value, {"generation", "random_state", "date", "boot_complete", "connected", "speed", "age", "ratings",
            "gateway", "account", "hosts", "links", "codes", "route", "saved_route", "messages", "missions", "draft",
            "remote_files_initialized", "world_next_update", "mail"}, version >= 8 ? "mission_board" : nullptr);
    else fields(value, {"generation", "random_state", "date", "boot_complete", "connected", "speed", "age", "ratings",
        "gateway", "account", "hosts", "links", "codes", "route", "saved_route", "messages", "missions", "draft"},
        version >= 3 ? "remote_files_initialized" : nullptr);
    SessionState result;
    if (value.contains("winning_code_mask")) result.winningCodeMask = unsigned32(value.at("winning_code_mask"));
    readCampaignFields(value, result, version);
    if (version >= 106 && value.contains("personal_mail"))
        result.personalMail = array(value.at("personal_mail"), [version](const Json &row) {
            const bool repeated = version >= 134 && row.contains("additional_pending");
            fields(row, {"computer", "id", "recipient", "subject", "body"}, version >= 107 ? "status" : "cancelled",
                    repeated ? "additional_pending" : nullptr);
            using Status = SessionPersonalMail::Status;
            auto status = Status::Pending;
            if (version >= 107) {
                const auto &value = row.at("status");
                if (value == "cancelled") status = Status::Cancelled;
                else if (value == "sent") status = Status::Sent;
                else require(value == "pending");
            } else if (boolean(row.at("cancelled"))) status = Status::Cancelled;
            const auto additionalPending = repeated ? unsigned32(row.at("additional_pending")) : 0;
            require(!repeated || additionalPending > 0);
            return SessionPersonalMail{boundedString(row.at("computer"), 23), unsigned32(row.at("id")),
                boundedString(row.at("recipient"), 127), text(row.at("subject"), version), text(row.at("body"), version),
                status, additionalPending};
        }, SessionPersonalMail::maxMessages);
    if (version >= 91 && value.contains("stock_holdings")) {
        const auto &positions = value.at("stock_holdings");
        require(positions.is_array() && positions.size() <= 256);
        for (const auto &row : positions) {
            fields(row, {"company", "shares", "paid"});
            require(result.stockHoldings.emplace(boundedString(row.at("company"), 63),
                StockHolding{signed32(row.at("shares")), signed32(row.at("paid"))}).second);
        }
    }
    if (version >= 46 && value.contains("news") && !value.at("news").is_null())
        result.news = newsValue(value.at("news"), version);
    if (version >= 37 && value.contains("progress") && !value.at("progress").is_null()) {
        const auto &progress = value.at("progress");
        const auto objectives = version >= 128 ? "completed_objectives" : "special_missions";
        fields(progress, {"lives_ruined", "systems_destroyed", objectives});
        const auto lives = signed32(progress.at("lives_ruined"));
        const auto systems = signed32(progress.at("systems_destroyed"));
        result.progress.emplace(lives, systems, version < 128 ? signed32(progress.at(objectives)) : 0);
        if (version >= 128) {
            const auto &completed = progress.at(objectives);
            require(completed.is_array());
            for (const auto &number : completed)
                require(result.progress->completedObjectives.insert(unsigned32(number)).second);
        }
    }
    if (version >= 36 && value.contains("obituary") && !value.at("obituary").is_null())
        result.obituary = obituaryValue(value.at("obituary"), version);
    result.profile = std::move(profile);
    if (version >= 35 && value.contains("person_names") && !value.at("person_names").is_null()) {
        const auto &names = value.at("person_names");
        fields(names, {"forenames", "surnames", "aliases"});
        result.personNames = SessionPersonNames{boundedString(names.at("forenames"), 65536),
            boundedString(names.at("surnames"), 65536), boundedString(names.at("aliases"), 65536)};
    }
    if (version >= 32 && value.contains("actor_world") && !value.at("actor_world").is_null())
        result.actorWorld = actorWorldValue(value.at("actor_world"), version);
    if (version >= 28 && value.contains("npc_world") && !value.at("npc_world").is_null())
        result.npcWorld = npcWorldValue(value.at("npc_world"), version);
    if (version >= 16 && !value.at("population").is_null()) result.population = populationValue(value.at("population"), version);
    if (version >= 23 && !value.at("financial").is_null()) result.financial = financialValue(value.at("financial"), version, result);
    if (version >= 22 && !value.at("high_security_hacks").is_null()) result.highSecurityHacks = signed32(value.at("high_security_hacks"));
    if (version >= 21 && !value.at("criminal").is_null()) result.criminal = criminalDatabaseValue(value.at("criminal"));
    if (version >= 20 && !value.at("initialized_world").is_null())
        result.initializedWorld = initializedWorldValue(value.at("initialized_world"), version);
    if (version >= 18 && !value.at("social_security").is_null()) result.socialSecurity = socialSecurityValue(value.at("social_security"));
    if (version >= 13 && !value.at("player_convictions").is_null()) result.playerConvictions = string(value.at("player_convictions"));
    if (version >= 10 && !value.at("company_world").is_null())
        result.companyWorld = companyWorldValue(value.at("company_world"), version);
    if (version >= 11 && !value.at("world_schedule").is_null()) {
        require(value.at("loan_interest_next").is_null());
        result.worldSchedule = scheduleValue(value.at("world_schedule"), version);
        result.loanInterestNext = result.worldSchedule->firstDeadline(WorldEventKind::LoanInterest);
        require(result.loanInterestNext.has_value());
    } else if (version >= 9) {
        result.loanInterestNext = unsigned32(value.at("loan_interest_next"));
        require(*result.loanInterestNext != 0);
    }
    if (version >= 7) {
        result.worldNextUpdate = unsigned32(value.at("world_next_update"));
        if (!value.at("mail").is_null()) result.mail = mailValue(value.at("mail"), version);
    }
    result.remoteFilesInitialized = version >= 3 && boolean(value.at("remote_files_initialized"));
    result.generation = unsigned32(value.at("generation")); require(result.generation != 0);
    result.randomSeed = randomState(value.at("random_state"), version); result.date = unsigned32(value.at("date"));
    result.bootComplete = boolean(value.at("boot_complete")); result.connected = boolean(value.at("connected"));
    result.speed = unsigned32(value.at("speed")); result.age = unsigned32(value.at("age"));
    const auto &ratings = value.at("ratings"); fields(ratings, {"uplink", "neuromancer", "credit"});
    result.uplinkRating = unsigned32(ratings.at("uplink")); result.neuromancerRating = unsigned32(ratings.at("neuromancer"));
    result.creditRating = unsigned32(ratings.at("credit"));
    result.gateway = gatewayValue(value.at("gateway"), version);
    const auto &account = value.at("account"); fields(account, {"bank", "number", "balance", "loan"}, version >= 4 ? "logs" : nullptr);
    result.account = {string(account.at("bank")), signed32(account.at("number")), signed32(account.at("balance")), signed32(account.at("loan")), {}};
    if (version >= 4) result.account.logs = accountLogsValue(account.at("logs"), version);
    result.hosts = array(value.at("hosts"), [&](const Json &item) {
        if (version >= 6)
            fields(item, {"address", "name", "owner", "x", "y", "listed", "display", "files", "recent_hacks"},
                version >= 7 ? "targetable" : nullptr, version >= 69 && item.contains("lan_dial_up") ? "lan_dial_up" : nullptr);
        else
            fields(item, {"address", "name", "owner", "x", "y", "listed", "display"}, version >= 3 ? "files" : nullptr);
        RecentHacks counters;
        if (version >= 6) {
            const auto &hacks = item.at("recent_hacks");
            fields(hacks, {"recent", "current_period", "previous_period"});
            counters = {signed32(hacks.at("recent")), signed32(hacks.at("current_period")),
                        signed32(hacks.at("previous_period"))};
        }
        SessionHost host{string(item.at("address")),
                           text(item.at("name"), version),
                           text(item.at("owner"), version),
                           {signed32(item.at("x")), signed32(item.at("y"))},
                           unsigned32(item.at("display")),
                           boolean(item.at("listed")),
                           version >= 3 && !item.at("files").is_null() ? std::optional(fileBank(item.at("files")))
                                                                       : std::nullopt,
                           counters,
                           version >= 7 && !item.at("targetable").is_null()
                               ? std::optional(boolean(item.at("targetable"))) : std::nullopt};
        if (version >= 69 && item.contains("lan_dial_up")) {
            const auto &entry = item.at("lan_dial_up");
            fields(entry, {"computer", "node"});
            host.lanDialUp = LanDialUp{string(entry.at("computer")), unsigned32(entry.at("node"))};
        }
        return host;
    }, version >= 53 ? maxWorldHosts : 256);
    result.links = strings(value.at("links")); result.codes = codes(value.at("codes"), version);
    result.route = strings(value.at("route")); result.savedRoute = strings(value.at("saved_route"));
    result.messages = array(value.at("messages"), [version](const Json &item) { return messageValue(item, version); });
    result.missions = array(value.at("missions"), [version](const Json &item) { return missionValue(item, version); });
    if (version >= 8 && !value.at("mission_board").is_null()) result.missionBoard = boardValue(value.at("mission_board"), version);
    require(version >= repeatedSpecialMissionVersion(result));
    const auto &draft = value.at("draft");
    result.draft = draftValue(draft, version);
    if (legacy) {
        const auto slot = signed32(draft.at("attachment"));
        require(slot >= -1 && (slot < 0 || std::uint32_t(slot) < result.gateway.memory));
        if (const auto *file = result.gateway.files.atMemory(slot)) result.draft.attachment = file->data;
    }
    if (version < 58) {
        require(result.account.number >= 0 && result.account.loan >= 0);
        if (result.initializedWorld) {
            const auto role = result.initializedWorld->roles.find(InitializedComputerRole::PlayerBank);
            require(role == result.initializedWorld->roles.end() || role->second == result.account.bank);
        }
    }
    return result;
}

constexpr unsigned baseRecordVersion = 62;

unsigned lanRecordVersion(const SessionState &value) {
    unsigned version = baseRecordVersion;
    if (value.companyWorld && std::ranges::any_of(value.companyWorld->computers, [](const auto &computer) {
            return computer.lanTopology && std::ranges::any_of(computer.lanTopology->nodes, [](const auto &node) {
                return node.kind == LanNodeKind::FaxPrinter || node.kind == LanNodeKind::SessionKeyServer;
            });
        })) {
        version = 80;
    } else if (value.companyWorld && std::ranges::any_of(value.companyWorld->computers, [](const auto &computer) {
            return computer.lanTopology &&
                std::ranges::find(computer.lanTopology->nodes, LanNodeKind::LogServer, &LanNode::kind) !=
                    computer.lanTopology->nodes.end();
        })) {
        version = 79;
    } else if (value.companyWorld && std::ranges::any_of(value.companyWorld->computers, [](const auto &computer) {
            return computer.layout == ComputerLayout::AccessTerminal;
        })) {
        version = 78;
    } else if (value.companyWorld) {
        for (const auto &computer : value.companyWorld->computers) {
            if (computer.lanTopology) {
                const auto &nodes = computer.lanTopology->nodes;
                if (std::ranges::any_of(nodes, [](const auto &node) { return node.terminalRadios.size() > 1; })) {
                    version = 77;
                    break;
                }
                if (std::ranges::any_of(nodes, [](const auto &node) { return node.mainServerGuards.has_value(); })) {
                    version = 76;
                } else if (std::ranges::any_of(nodes, [](const auto &node) {
                    return node.kind == LanNodeKind::RadioTransmitter || node.kind == LanNodeKind::RadioReceiver;
                })) {
                    version = std::max(version, 75U);
                } else if (std::ranges::any_of(nodes, [](const auto &node) { return node.terminalDialUp.has_value(); })) {
                    version = std::max(version, 74U);
                } else if (std::ranges::any_of(nodes, [](const auto &node) { return !node.validSubnets.empty(); })) {
                    version = std::max(version, 73U);
                } else if (std::ranges::find(nodes, LanNodeKind::IsolationBridge, &LanNode::kind) != nodes.end()) {
                    version = std::max(version, 72U);
                } else if (std::ranges::any_of(nodes, [](const auto &node) {
                    return node.kind == LanNodeKind::Lock || node.kind == LanNodeKind::Authentication;
                })) {
                    version = std::max(version, 71U);
                } else if (std::ranges::find(computer.lanTopology->nodes, LanNodeKind::Terminal, &LanNode::kind) !=
                    computer.lanTopology->nodes.end()) {
                    version = std::max(version, 70U);
                } else if (std::ranges::find(computer.lanTopology->nodes, LanNodeKind::MainServer, &LanNode::kind) !=
                    computer.lanTopology->nodes.end()) {
                    version = std::max(version, 68U);
                } else if (std::ranges::any_of(computer.lanTopology->links, [](const auto &link) { return link.probe.has_value(); }))
                    version = std::max(version, 67U);
                else if (std::ranges::any_of(computer.lanTopology->nodes, [](const auto &node) { return node.scan.has_value(); }))
                    version = std::max(version, 66U);
                else version = std::max(version, 65U);
            }
            if (version == baseRecordVersion && computer.layout == ComputerLayout::LanRouter) version = 63;
        }
    }
    if (version < 69 && std::ranges::any_of(value.hosts, [](const auto &host) { return host.lanDialUp.has_value(); })) version = 69;
    if (value.companyWorld && std::ranges::any_of(value.companyWorld->computers, [](const auto &computer) {
            return computer.lanTopology && std::ranges::any_of(computer.lanTopology->links, [](const auto &link) {
                return link.anchors.has_value();
            });
        })) version = 85;
    if (value.companyWorld) for (const auto &computer : value.companyWorld->computers) {
        if (!computer.lanTopology) continue;
        for (const auto &node : computer.lanTopology->nodes) {
            if (node.kind == LanNodeKind::RadioReceiver && !node.receiverFrequency) version = 88;
            if (!node.authoredNote) continue;
            const bool legacy = node.kind == LanNodeKind::Terminal || node.kind == LanNodeKind::FaxPrinter;
            version = std::max(version, legacy ? 86U : 87U);
        }
    }
    if (value.companyWorld && std::ranges::any_of(value.companyWorld->computers, [](const auto &computer) {
            return computer.lanTopology && std::ranges::any_of(computer.lanTopology->nodes,
                [](const auto &node) { return node.mainServerSecurity.has_value(); });
        })) version = 115;
    if (value.companyWorld && std::ranges::any_of(value.companyWorld->computers, [](const auto &computer) {
            return computer.lanTopology && computer.lanTopology->hasParallelOrLoopbackLinks();
        })) version = 116;
    if (value.companyWorld && std::ranges::any_of(value.companyWorld->computers, [](const auto &computer) {
            return computer.lanTopology && std::ranges::find(computer.lanTopology->nodes, LanNodeKind::FileServer,
                &LanNode::kind) != computer.lanTopology->nodes.end();
        })) version = 135;
    return version;
}

unsigned worldRecordVersion(const SessionState &value) {
    unsigned version = baseRecordVersion;
    if (value.companyWorld && std::ranges::any_of(value.companyWorld->companies,
            [](const auto &company) { return company.stock.has_value(); })) version = 83;
    if ((value.worldSchedule && std::ranges::find(value.worldSchedule->events, WorldEventKind::CompanyGrowth,
            &WorldEvent::kind) != value.worldSchedule->events.end()) ||
        (value.companyWorld && std::ranges::any_of(value.companyWorld->companies,
            [](const auto &company) { return company.size < 0; }))) version = 84;
    if (value.initializedWorld) {
        const auto market = value.initializedWorld->roles.find(InitializedComputerRole::StockMarket);
        if (market != value.initializedWorld->roles.end()) {
            version = 89;
            std::set<std::string, std::less<>> names;
            for (const auto &account : value.findComputer(market->second)->accounts(InitializedComputerRole::StockMarket)) {
                if (account.name.empty() || account.password.empty() || !names.insert(account.name).second) {
                    version = 90;
                    break;
                }
            }
        }
    }
    if (!value.stockHoldings.empty()) version = 91;
    if (value.initializedWorld && std::ranges::any_of(fixedNoticeRoles,
            [&](auto role) { return value.initializedWorld->roles.contains(role); }))
        version = 92;
    if (value.initializedWorld && value.initializedWorld->roles.contains(InitializedComputerRole::Introversion))
        version = 93;
    if (value.initializedWorld && value.initializedWorld->roles.contains(InitializedComputerRole::Protovision))
        version = 94;
    if (value.financial && std::ranges::any_of(value.financial->banks, [](const auto &bank) {
            return std::ranges::any_of(bank.accounts.entries(), [](const auto &account) {
                return account.holder.has_value();
            });
        })) version = 97;
    if (value.companyWorld && std::ranges::any_of(value.companyWorld->companies,
            [](const auto &company) { return company.repeatedName.has_value(); })) version = 139;
    return version;
}

unsigned campaignRecordVersion(const SessionState &value) {
    unsigned version = baseRecordVersion;
    if (value.campaignProgramVersion("revelation")) version = 95;
    if (value.companyWorld && std::ranges::any_of(value.companyWorld->computers, [](const auto &computer) {
            return computer.layout == ComputerLayout::PlotPersonal;
        })) version = 96;
    if (!value.plotAgents.empty()) version = 99;
    if (value.plotInfections) version = 100;
    if (value.companyWorld && std::ranges::any_of(value.companyWorld->computers,
            [](const auto &computer) { return computer.revelationDate.has_value(); })) version = 101;
    if (value.plotInfectionAttempts) version = 102;
    if (value.plotTracerAddress) version = 103;
    if (value.campaignProgramVersion("faith")) version = 108;
    if (value.plotPhase) version = 111;
    if (value.plotVictory) version = 112;
    if (value.plotRecoveryGate) version = 113;
    if (value.companyWorld && std::ranges::any_of(value.companyWorld->computers,
            [](const auto &computer) { return computer.siteNotice.has_value(); })) version = 122;
    if (!value.campaignState.owners().empty()) version = 125;
    if (value.campaignPrograms && (!value.campaignPrograms->contains("revelation") ||
        std::ranges::any_of(*value.campaignPrograms, [](const auto &entry) {
            return entry.first != "revelation" && entry.first != "faith";
        }))) version = 126;
    if (value.hasCampaignVersionReport()) version = 127;
    if (value.companyWorld && std::ranges::any_of(value.companyWorld->computers,
            [](const auto &computer) { return computer.revelationDate && computer.revelationVersion == 0.0f; }))
        version = 130;
    if (value.additionalCampaignVersionReportEntries) version = 131;
    if (!value.plotPersonNames.empty()) version = 137;
    if (value.campaignState.hasText()) version = 144;
    return version;
}

unsigned missionRecordVersion(const SessionState &value) {
    unsigned version = baseRecordVersion;
    if (std::ranges::any_of(value.missions, [](const auto &mission) { return mission.specialMission.has_value(); })) version = 104;
    if (value.missionBoard && std::ranges::any_of(value.missionBoard->offers,
            [](const auto &offer) { return offer.mission.specialMission.has_value(); })) version = 105;
    const auto extendedObjective = [](const SessionMission &mission) {
        return mission.specialMission && *mission.specialMission >= 32;
    };
    if ((value.progress && !value.progress->completedObjectives.empty() &&
            *value.progress->completedObjectives.rbegin() >= 32) ||
        std::ranges::any_of(value.missions, extendedObjective) ||
        (value.missionBoard && std::ranges::any_of(value.missionBoard->offers,
            [&](const auto &offer) { return extendedObjective(offer.mission); })))
        version = 128;
    if (value.winningCodeMask) version = 129;
    version = std::max(version, repeatedSpecialMissionVersion(value));
    const auto hasDeliveryTarget = [](const SessionMission &mission) {
        return mission.specialMission && !mission.target.empty();
    };
    if (std::ranges::any_of(value.missions, hasDeliveryTarget) ||
        (value.missionBoard && std::ranges::any_of(value.missionBoard->offers,
            [&](const auto &offer) { return hasDeliveryTarget(offer.mission); })))
        version = 136;
    if (std::ranges::any_of(value.missions, [](const auto &mission) { return mission.definition.has_value(); }) ||
        (value.missionBoard && std::ranges::any_of(value.missionBoard->offers,
            [](const auto &offer) { return offer.mission.definition.has_value(); })))
        version = 141;
    if (std::ranges::any_of(value.missions, [](const auto &mission) { return mission.ruleState.has_value(); }))
        version = 142;
    return version;
}

unsigned mailRecordVersion(const SessionState &value) {
    unsigned version = baseRecordVersion;
    if (!value.personalMail.empty()) version = 106;
    if (std::ranges::any_of(value.personalMail, [](const auto &row) { return row.status == SessionPersonalMail::Status::Sent; }))
        version = 107;
    if (std::ranges::any_of(value.messages, [](const auto &message) { return message.attachment.has_value(); }))
        version = 109;
    if (std::ranges::any_of(value.personalMail, [](const auto &row) { return row.additionalPending != 0; }))
        version = 134;
    return version;
}

unsigned scheduleRecordVersion(const SessionState &value) {
    if (!value.worldSchedule)
        return baseRecordVersion;
    const auto &schedule = *value.worldSchedule;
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
    if (schedule.firstDeadline(WorldEventKind::MissionDeadline)) version = 143;
    return version;
}

unsigned gatewayRecordVersion(const SessionState &value) {
    const bool pendingHardware = value.worldSchedule && std::ranges::any_of(value.worldSchedule->events,
        [](const auto &event) { return event.hardware.has_value(); });
    unsigned version = pendingHardware ? 64 : baseRecordVersion;
    if (value.worldSchedule && std::ranges::any_of(value.worldSchedule->events, [](const auto &event) {
            return event.hardware && event.hardware->kind == HardwareKind::Security;
        })) version = 117;
    if (value.gateway.selfDestructed) version = 118;
    if (value.gateway.readyExchange || (value.worldSchedule &&
            std::ranges::find(value.worldSchedule->events, WorldEventKind::GatewayExchange,
                &WorldEvent::kind) != value.worldSchedule->events.end())) version = 119;
    if (!validUtf8(value.gateway.definition) ||
        (value.gateway.readyExchange && !validUtf8(value.gateway.readyExchange->definition)) ||
        (value.worldSchedule && std::ranges::any_of(value.worldSchedule->events, [](const auto &event) {
            return event.exchange && !validUtf8(event.exchange->definition);
        })))
        version = gatewayNameBytesVersion;
    if (value.gateway.snapshot || (value.gateway.readyExchange && value.gateway.readyExchange->snapshot) ||
        (value.worldSchedule && std::ranges::any_of(value.worldSchedule->events, [](const auto &event) {
            return event.exchange && event.exchange->snapshot;
        })))
        version = gatewaySnapshotVersion;
    return version;
}

unsigned minimumRecordVersion(const SessionState &value) {
    const unsigned randomVersion =
        std::holds_alternative<SessionRandomState::Linux>(value.randomSeed.value()) ? 140 : baseRecordVersion;
    return std::max({lanRecordVersion(value), worldRecordVersion(value), campaignRecordVersion(value),
                     missionRecordVersion(value), mailRecordVersion(value), scheduleRecordVersion(value),
                     gatewayRecordVersion(value), randomVersion});
}
}
const char *sessionRecordCode(SessionRecordCode code) {
    switch (code) {
        case SessionRecordCode::UnsupportedFormat: return "unsupported-format";
        case SessionRecordCode::SizeLimit: return "size-limit";
        case SessionRecordCode::Checksum: return "checksum";
        case SessionRecordCode::Version: return "version";
        case SessionRecordCode::InvalidFields: return "invalid-fields";
        case SessionRecordCode::AgentMismatch: return "agent-mismatch";
        case SessionRecordCode::UnsupportedState: return "unsupported-provider-state";
    }
    return "invalid-fields";
}
SessionRecordError::SessionRecordError(SessionRecordCode code) : std::runtime_error(sessionRecordCode(code)), _code(code) {}
MissingMissionDefinition::MissingMissionDefinition(std::string_view id)
    : std::runtime_error("Missing saved mission definition '" + std::string(id) + "'") {}

std::uint64_t Debug::sessionRecordEncodes() noexcept { return recordEncodes; }

std::vector<std::uint8_t> encodeSessionRecord(const SessionState &value, const ContentSet &content) {
    ++recordEncodes;
    try {
        supported(value.profile); value.validate(content); require(value.generation != 0 && value.loanInterestNext);
        const auto onboarding = ProfileDetail::encodeStandalone(value.profile);
        auto profile = parseWireJson(std::span(onboarding).subspan(8, onboarding.size() - 12));
        const auto version = minimumRecordVersion(value);
        std::vector<std::uint8_t> bytes;
        {
            const Json body{{"version", version}, {"encoding", "UTF-8"},
                            {"profile", std::move(profile)}, {"state", stateJson(value, version)}};
            bytes = envelope(magic, body.dump());
        }
        if (bytes.size() > maxSessionRecordBytes) fail(SessionRecordCode::SizeLimit);
        // Apply the same wire bounds to authored values and imported records.
        (void)decodeSessionRecord(bytes, value.profile, content);
        return bytes;
    } catch (const SessionRecordError &) { throw; }
    catch (const std::exception &) { fail(); }
}
SessionState decodeSessionRecord(std::span<const std::uint8_t> bytes, const OnboardingProfile &expected, const ContentSet &content) {
    try {
        supported(expected);
        if (!captureOnboardingIdentity(content).stateSchemas.empty()) fail(SessionRecordCode::UnsupportedState);
        if (bytes.size() > maxSessionRecordBytes) fail(SessionRecordCode::SizeLimit);
        if (bytes.size() < magic.size() || !std::equal(magic.begin(), magic.end(), bytes.begin())) fail(SessionRecordCode::UnsupportedFormat);
        require(bytes.size() >= 14);
        if (little32(bytes.data() + bytes.size() - 4) != static_cast<std::uint32_t>(mz_crc32(MZ_CRC32_INIT, bytes.data(), bytes.size() - 4)))
            fail(SessionRecordCode::Checksum);
        const auto body = parseWireJson(bytes.subspan(8, bytes.size() - 12));
        fields(body, {"version", "encoding", "profile", "state"});
        if (!body.at("version").is_number_unsigned() || (body.at("version") < 1 || body.at("version") > gatewaySnapshotVersion))
            fail(SessionRecordCode::Version);
        require(body.at("encoding") == "UTF-8");
        const auto profileBytes = envelope(ProfileDetail::standaloneMagic, body.at("profile").dump());
        OnboardingProfile profile;
        const auto decoded = ProfileDetail::decodeStandalone(profileBytes, expected.registration.name, profile);
        if (decoded.error == OnboardingError::NameMismatch) fail(SessionRecordCode::AgentMismatch);
        if (!decoded.succeeded()) fail();
        if (profile.registration != expected.registration || profile.gateway != expected.gateway || profile.stage != expected.stage)
            fail(SessionRecordCode::AgentMismatch);
        supported(profile);
        const auto version = unsigned32(body.at("version"));
        auto result = state(body.at("state"), std::move(profile), version);
        const auto requireDefinition = [&](const SessionMission &mission) {
            if (!mission.definition) return;
            require(validMissionDefinitionId(*mission.definition));
            if (!content.missions().contains(*mission.definition))
                throw MissingMissionDefinition(*mission.definition);
        };
        for (const auto &mission : result.missions) requireDefinition(mission);
        if (result.missionBoard)
            for (const auto &offer : result.missionBoard->offers) requireDefinition(offer.mission);
        result.validate(content);
        if (version < 90 && result.initializedWorld) {
            const auto market = result.initializedWorld->roles.find(InitializedComputerRole::StockMarket);
            if (market != result.initializedWorld->roles.end()) (void)result.findComputer(market->second)->accounts();
        }
        return result;
    } catch (const MissingMissionDefinition &) { throw; }
    catch (const SessionRecordError &) { throw; }
    catch (const std::exception &) { fail(); }
}
}
