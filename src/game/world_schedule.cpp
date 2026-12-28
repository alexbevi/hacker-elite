// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/world_schedule.h"
#include "game/session_record_codec.h"
#include "engine/state_key.h"
#include "content/content_pack.h"
#include "content/content_set.h"
#include <algorithm>
#include <array>
#include <charconv>
#include <set>
#include <stdexcept>
#include <tuple>
#include <nlohmann/json.hpp>

namespace HackerElite {
namespace {
constexpr std::size_t maxOtherEvents = 256;
constexpr std::size_t reservedSlots = 4;
constexpr std::string_view baseOwner = "hacker-elite";
constexpr std::string_view attachedEventPayload = "v1";

PackEvent statelessEvent(WorldEventKind kind, std::string payload = {}) {
    return {std::string(baseOwner), std::string(worldEventKindName(kind)), std::move(payload), true};
}

using Reservation = std::pair<std::string, std::string>;
using EventKey = std::pair<std::string_view, std::string_view>;
constexpr EventKey retainedPlot{baseOwner, plotSceneEventName};

// An unprepared queue still accepts insertions from legacy callers.
const std::array<Reservation, reservedSlots> legacyReservations{{
    {std::string(baseOwner), "recent-hack-check"},
    {std::string(baseOwner), "membership-fee"},
    {std::string(baseOwner), "company-growth"},
    {std::string(baseOwner), std::string(plotSceneEventName)},
}};

EventKey reservationKey(const WorldEvent &event) {
    if (!event.pack) return {baseOwner, worldEventKindName(event.kind)};
    if (!event.pack->stateless) return {};
    return {event.pack->owner, event.pack->name};
}

std::size_t countReserved(const WorldSchedule &schedule, std::span<const Reservation> reservations,
                          EventKey incoming = {}) {
    return std::ranges::count_if(reservations, [&](const auto &entry) {
        const EventKey key{entry.first, entry.second};
        return key == incoming || (key == retainedPlot && !schedule.pendingPlots.empty()) ||
            std::ranges::find(schedule.events, key, reservationKey) != schedule.events.end();
    });
}

std::vector<Reservation> selectReservations(const ContentSet &content) {
    using enum ScriptKind;
    constexpr auto target = "hacker-elite:world.scheduler-reservations";
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    const auto reserve = exports.find("reserve");
    if (selected.declaration.stateSchema || exports.size() != 1 || reserve == exports.end() ||
        !reserve->second.arguments.empty() || reserve->second.result != Nil)
        throw std::runtime_error("Invalid world-event reservation contract");

    std::vector<Reservation> keys;
    auto rule = content.activate(target, {{"reserve_event", {String, String}, Nil, [&](auto args) -> ScriptValue {
        Reservation key{std::get<std::string>(args[0]), std::get<std::string>(args[1])};
        if (keys.size() == reservedSlots || !validContentPackId(key.first) || !validStateKey(key.second) ||
            std::ranges::find(keys, key) != keys.end())
            throw std::runtime_error("Invalid or duplicate world-event reservation");
        if (EventKey{key.first, key.second} != retainedPlot) {
            const auto event = content.behavior(key.first + ":events." + key.second);
            const auto &handlerExports = event.declaration.exports;
            const auto accepts = handlerExports.find("accepts");
            const auto dispatch = handlerExports.find("dispatch");
            if (event.declaration.stateSchema || handlerExports.size() != 2 ||
                accepts == handlerExports.end() || dispatch == handlerExports.end() ||
                accepts->second.arguments != std::vector{String} || accepts->second.result != Boolean ||
                dispatch->second.arguments != std::vector{String, Integer, Integer} || dispatch->second.result != Nil)
                throw std::runtime_error("Reservation requires a stateless event handler");
        }
        keys.push_back(std::move(key));
        return {};
    }}});
    rule->invoke("reserve", {});
    return keys;
}

void require(bool value) {
    if (!value) throw std::runtime_error("Invalid world event schedule");
}
bool eventPrecedes(const WorldEvent &a, const WorldEvent &b) {
    return std::tie(a.date, a.sequence) < std::tie(b.date, b.sequence);
}
bool plotPrecedes(const PlotSceneEvent &a, const PlotSceneEvent &b) {
    return std::tie(a.date, a.sequence) < std::tie(b.date, b.sequence);
}
void validateText(std::string_view value, std::size_t maximum) {
    require(value.size() <= maximum && value.find('\0') == value.npos);
    try { (void)nlohmann::json(value).dump(); }
    catch (const nlohmann::json::exception &) { require(false); }
}
void validateRobbery(const BankRobberyEventData &data) {
    require(data.attemptDate != 0);
    data.transfer.validate();
}
void validateEvent(const WorldEvent &event) {
    require((event.kind == WorldEventKind::Pack) == event.pack.has_value());
    require((event.kind == WorldEventKind::BankRobbery) == event.robbery.has_value());
    require((event.kind == WorldEventKind::MissionDeadline) == event.mission.has_value());
    require((event.kind == WorldEventKind::PlotScene) == event.legacyPlot.has_value());
    require((event.kind == WorldEventKind::GatewayExchange) == event.exchange.has_value());
    require(isHardwareEvent(event.kind) == event.hardware.has_value());
    require(isGatewaySeizureEvent(event) == event.seizure.has_value());
    require(isPersonLegalEvent(event) == event.legal.has_value());
    if (event.seizure) {
        require(!event.seizure->name.empty());
        validateText(event.seizure->name, 127);
        require(!event.seizure->wrappedDate || (isGatewaySeizureWarningEvent(event) && *event.seizure->wrappedDate));
    }
    if (event.legal) {
        require(!event.legal->name.empty());
        validateText(event.legal->name, 127);
        const bool warning = isPersonLegalWarningEvent(event);
        require(!event.legal->wrappedDate || (warning && *event.legal->wrappedDate));
        require(!event.legal->address || isArrestEvent(event) || isArrestWarningEvent(event));
        if (event.legal->address) validateText(*event.legal->address, 23);
    }
    switch (event.kind) {
    case WorldEventKind::Pack: {
        require(!event.agent);
        require(validContentPackId(event.pack->owner) && validStateKey(event.pack->name));
        if (event.seizure || event.legal) {
            require(event.pack->payload == attachedEventPayload);
        } else if (isNpcAttemptEvent(event)) {
            require(!event.pack->payload.empty());
            validateText(event.pack->payload, 127);
        } else if (isStatelessPackEvent(event, baseOwner, missionDeadlineEventName)) {
            require(missionDeadlineAssignment(event).has_value());
        } else if (isGatewayExchangeEvent(event)) {
            (void)gatewayExchangeOrder(event);
        } else if (isHardwareOrderEvent(event)) {
            hardwareEventOrder(event).validate();
        } else if (isBankRobberyEvent(event)) {
            validateRobbery(bankRobberyEventData(event).value());
        } else if (isPlotSceneEvent(event)) {
            const auto scene = event.plotScene().value();
            require(scene.act && scene.scene);
        } else {
            validateText(event.pack->payload, packPayloadLimit(event));
        }
        break;
    }
    case WorldEventKind::MissionDeadline:
        require(*event.mission && !event.agent && !event.seizure && !event.legal);
        break;
    case WorldEventKind::GatewayExchange:
        require(!event.agent && !event.seizure && !event.legal);
        event.exchange->validate();
        break;
    case WorldEventKind::PlotScene:
        require(!event.agent && !event.seizure && !event.legal && event.legacyPlot->act && event.legacyPlot->scene);
        break;
    case WorldEventKind::HardwareWarning:
    case WorldEventKind::HardwareInstall:
        require(!event.agent && !event.seizure && !event.legal);
        event.hardware->validate();
        break;
    case WorldEventKind::BankRobbery:
        require(!event.agent && !event.seizure && !event.legal);
        validateRobbery(*event.robbery);
        break;
    case WorldEventKind::MissionGeneration:
    case WorldEventKind::MissionDueCheck:
    case WorldEventKind::RecentHackCheck:
    case WorldEventKind::MembershipFee:
    case WorldEventKind::CompanyGrowth:
    case WorldEventKind::OfferExpiry:
    case WorldEventKind::LoanInterest:
    case WorldEventKind::SecurityReset:
    case WorldEventKind::NpcMissionDispatch:
        require(!event.agent && !event.seizure && !event.legal);
        break;
    case WorldEventKind::NpcMissionAttempt:
        require(!event.seizure && !event.legal && event.agent && !event.agent->empty());
        validateText(*event.agent, 127);
        break;
    case WorldEventKind::GatewaySeizure:
    case WorldEventKind::GatewaySeizureWarning:
    case WorldEventKind::Arrest:
    case WorldEventKind::ArrestWarning:
    case WorldEventKind::ShotByFeds:
    case WorldEventKind::ShotByFedsWarning:
        require(!event.agent);
        break;
    default: require(false);
    }
    require(event.date && event.sequence);
}
}
bool usesStatelessPackEvent(WorldEventKind kind) {
    return kind == WorldEventKind::RecentHackCheck || kind == WorldEventKind::MembershipFee ||
        kind == WorldEventKind::CompanyGrowth || kind == WorldEventKind::SecurityReset ||
        kind == WorldEventKind::OfferExpiry || kind == WorldEventKind::MissionGeneration ||
        kind == WorldEventKind::NpcMissionDispatch || kind == WorldEventKind::MissionDueCheck ||
        kind == WorldEventKind::LoanInterest || kind == WorldEventKind::NpcMissionAttempt ||
        kind == WorldEventKind::MissionDeadline || kind == WorldEventKind::GatewayExchange || isHardwareEvent(kind) ||
        kind == WorldEventKind::BankRobbery || kind == WorldEventKind::PlotScene || isGatewaySeizureKind(kind) ||
        kind == WorldEventKind::Arrest || kind == WorldEventKind::ArrestWarning ||
        kind == WorldEventKind::ShotByFeds || kind == WorldEventKind::ShotByFedsWarning;
}

bool isStatelessPackEvent(const WorldEvent &event, std::string_view owner, std::string_view name) {
    return event.pack && event.pack->stateless && event.pack->owner == owner && event.pack->name == name;
}

bool isLoanInterestEvent(const WorldEvent &event) {
    return event.kind == WorldEventKind::LoanInterest || isStatelessPackEvent(event, baseOwner, loanInterestEventName);
}

bool isArrestWarningEvent(const WorldEvent &event) {
    return event.kind == WorldEventKind::ArrestWarning ||
        isStatelessPackEvent(event, baseOwner, arrestWarningEventName);
}

bool isArrestEvent(const WorldEvent &event) {
    return event.kind == WorldEventKind::Arrest ||
        isStatelessPackEvent(event, baseOwner, arrestEventName);
}

bool isPersonLegalWarningEvent(const WorldEvent &event) {
    return isArrestWarningEvent(event) || event.kind == WorldEventKind::ShotByFedsWarning ||
        isStatelessPackEvent(event, baseOwner, shootingWarningEventName);
}

bool isPersonLegalEvent(const WorldEvent &event) {
    return isPersonLegalWarningEvent(event) || isArrestEvent(event) || event.kind == WorldEventKind::ShotByFeds ||
        isStatelessPackEvent(event, baseOwner, shootingEventName);
}

bool isGatewaySeizureWarningEvent(const WorldEvent &event) {
    return event.kind == WorldEventKind::GatewaySeizureWarning ||
        isStatelessPackEvent(event, baseOwner, gatewaySeizureWarningEventName);
}

bool isGatewaySeizureEvent(const WorldEvent &event) {
    return isGatewaySeizureWarningEvent(event) || event.kind == WorldEventKind::GatewaySeizure ||
        isStatelessPackEvent(event, baseOwner, gatewaySeizureEventName);
}

bool isPlotSceneEvent(const WorldEvent &event) {
    return event.kind == WorldEventKind::PlotScene || isStatelessPackEvent(event, baseOwner, plotSceneEventName);
}

PackEvent plotScenePackEvent(PlotScene scene) {
    return {std::string(baseOwner), std::string(plotSceneEventName), SessionRecordCodec::plotSceneJson(scene).dump(), true};
}

std::optional<PlotScene> WorldEvent::plotScene() const {
    if (!isPlotSceneEvent(*this)) return std::nullopt;
    if (legacyPlot) return legacyPlot;
    const auto &payload = pack.value().payload;
    require(payload.size() <= packPayloadLimit(*this));
    return SessionRecordCodec::plotSceneValue(SessionRecordCodec::packPayloadValue(payload));
}

std::size_t packPayloadLimit(const WorldEvent &event) {
    if (isGatewayExchangeEvent(event)) return 32768;
    if (isBankRobberyEvent(event)) return 4096;
    return PackRecord::maxTextBytes;
}

bool isHardwareWarningEvent(const WorldEvent &event) {
    return event.kind == WorldEventKind::HardwareWarning || isStatelessPackEvent(event, baseOwner, hardwareWarningEventName);
}

bool isHardwareOrderEvent(const WorldEvent &event) {
    return isHardwareWarningEvent(event) || event.kind == WorldEventKind::HardwareInstall ||
        isStatelessPackEvent(event, baseOwner, hardwareInstallEventName);
}

HardwareOrder hardwareEventOrder(const WorldEvent &event) {
    require(isHardwareOrderEvent(event));
    if (event.hardware) return *event.hardware;
    const auto &payload = event.pack.value().payload;
    require(payload.size() <= packPayloadLimit(event));
    return SessionRecordCodec::hardwareValue(SessionRecordCodec::packPayloadValue(payload),
                                             SessionRecordCodec::statelessEventRecordVersion);
}

bool isBankRobberyEvent(const WorldEvent &event) {
    return event.kind == WorldEventKind::BankRobbery || isStatelessPackEvent(event, baseOwner, bankRobberyEventName);
}

std::optional<BankRobberyEventData> bankRobberyEventData(const WorldEvent &event) {
    if (!isBankRobberyEvent(event)) return std::nullopt;
    if (event.robbery) return event.robbery;
    const auto &payload = event.pack.value().payload;
    require(payload.size() <= packPayloadLimit(event));
    return SessionRecordCodec::robberyValue(SessionRecordCodec::packPayloadValue(payload));
}

bool isGatewayExchangeEvent(const WorldEvent &event) {
    return event.kind == WorldEventKind::GatewayExchange || isStatelessPackEvent(event, baseOwner, gatewayExchangeEventName);
}

GatewayExchange gatewayExchangeOrder(const WorldEvent &event) {
    require(isGatewayExchangeEvent(event));
    if (event.exchange) return *event.exchange;
    const auto &payload = event.pack.value().payload;
    require(payload.size() <= packPayloadLimit(event));
    return SessionRecordCodec::exchangeValue(SessionRecordCodec::packPayloadValue(payload),
                                             SessionRecordCodec::statelessEventRecordVersion);
}

bool isNpcAttemptEvent(const WorldEvent &event) {
    return event.kind == WorldEventKind::NpcMissionAttempt || isStatelessPackEvent(event, baseOwner, npcAttemptEventName);
}

std::string_view npcAttemptInvestigator(const WorldEvent &event) {
    if (!isNpcAttemptEvent(event)) return {};
    if (event.pack) return event.pack->payload;
    if (event.agent) return *event.agent;
    return {};
}

std::optional<std::uint32_t> missionDeadlineAssignment(const WorldEvent &event) {
    if (event.kind == WorldEventKind::MissionDeadline) return event.mission;
    if (!isStatelessPackEvent(event, baseOwner, missionDeadlineEventName)) return std::nullopt;

    const auto &payload = event.pack->payload;
    if (payload.empty() || payload.front() == '0') return std::nullopt;
    std::uint32_t id;
    const auto end = payload.data() + payload.size();
    const auto [parsed, error] = std::from_chars(payload.data(), end, id);
    if (error != std::errc{} || parsed != end || !id) return std::nullopt;
    return id;
}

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
std::string_view hardwareKindName(HardwareKind kind) {
    switch (kind) {
    case HardwareKind::Cpu: return "cpu";
    case HardwareKind::Memory: return "memory";
    case HardwareKind::Modem: return "modem";
    case HardwareKind::Security: return "security";
    }
    return {};
}
HardwareKind parseHardwareKind(std::string_view name) {
    for (const auto kind : {HardwareKind::Cpu, HardwareKind::Memory, HardwareKind::Modem, HardwareKind::Security})
        if (hardwareKindName(kind) == name) return kind;
    throw std::runtime_error("Unknown hardware category");
}
void HardwareOrder::validate() const {
    require(!hardwareKindName(kind).empty() && amount > 0 && amount <= 65536 && price >= 0);
    if (kind == HardwareKind::Security)
        require(amount == static_cast<std::uint32_t>(GatewaySecurityDevice::SelfDestruct) ||
                amount == static_cast<std::uint32_t>(GatewaySecurityDevice::MotionSensor));
}
void GatewayExchange::validate() const {
    require(!definition.empty() && maxCpus > 0 && maxCpus <= 32 && maxMemory > 0 &&
            maxMemory <= 65536 && maxSecurity <= 256 && value >= 0);
    require(definition.size() <= 127 && definition.find('\0') == std::string::npos);
    if (snapshot)
        require(snapshot->validSnapshot() && snapshot->name == definition && snapshot->cost == value &&
                snapshot->cpus.size() == maxCpus && snapshot->memory.size() * 8 == maxMemory &&
                snapshot->security.size() == maxSecurity);
}

struct WorldSchedule::InsertionRule {
    std::shared_ptr<const void> selection;
    ContentSet::BehaviorActivator active, retained;
    std::vector<Reservation> reservations;

    template<class Event>
    static std::size_t position(const ContentSet::BehaviorActivator &activate, std::span<const Event> events,
                                const Event &incoming, std::uint64_t allowedSkew) {
        using enum ScriptKind;
        const auto queued = [events](auto args) -> const Event & {
            const auto index = std::get<std::int64_t>(args[0]);
            if (index < 1 || index > static_cast<std::int64_t>(events.size()))
                throw std::runtime_error("World-event insertion index is out of range");
            return events[static_cast<std::size_t>(index - 1)];
        };
        auto rule = activate({
            {"queued_date", {Integer}, Integer, [&](auto args) -> ScriptValue {
                return std::int64_t(queued(args).date);
            }},
            {"queued_first_on_tie", {Integer}, Boolean, [&](auto args) -> ScriptValue {
                return queued(args).sequence < incoming.sequence;
            }},
        }, {});
        const auto count = static_cast<std::int64_t>(events.size());
        const std::array<ScriptValue, 2> args{std::int64_t(incoming.date), count};
        const auto result = std::get<std::int64_t>(rule->invoke("position", args));
        if (result < 1 || result > count + 1)
            throw std::runtime_error("World-event insertion position is out of range");

        const auto index = static_cast<std::size_t>(result - 1);
        const auto date = std::uint64_t(incoming.date);
        if (std::ranges::any_of(events.first(index), [=](const auto &event) { return event.date > date + allowedSkew; }) ||
            std::ranges::any_of(events.subspan(index), [=](const auto &event) { return date > std::uint64_t(event.date) + allowedSkew; }))
            throw std::runtime_error("World-event insertion position violates date order");
        return index;
    }
};

void WorldSchedule::selectInsertion(const ContentSet &content) {
    auto selection = content.selectionIdentity();
    if (_insertion && _insertion->selection == selection) return;

    const auto retain = [&](std::string_view target) {
        using enum ScriptKind;
        const auto selected = content.behavior(target);
        const auto &exports = selected.declaration.exports;
        const auto position = exports.find("position");
        if (selected.declaration.stateSchema || exports.size() != 1 || position == exports.end() ||
            position->second.arguments != std::vector{Integer, Integer} || position->second.result != Integer)
            throw std::runtime_error("Invalid world-event insertion contract for " + std::string(target));
        return content.retainBehavior(target);
    };
    auto reservations = selectReservations(content);
    const auto total = events.size() + pendingPlots.size();
    require(total <= maxOtherEvents + countReserved(*this, reservations));
    _insertion = std::make_shared<const InsertionRule>(InsertionRule{
        std::move(selection), retain("hacker-elite:world.scheduler-insertion"),
        retain("hacker-elite:world.retained-scene-insertion"), std::move(reservations)});
}

bool WorldSchedule::operator==(const WorldSchedule &other) const {
    return std::tie(nextSequence, events, missionDueEnabled, pendingPlots, records) ==
           std::tie(other.nextSequence, other.events, other.missionDueEnabled, other.pendingPlots, other.records);
}

void swap(WorldSchedule &left, WorldSchedule &right) noexcept {
    using std::swap;
    swap(left.nextSequence, right.nextSequence);
    left.events.swap(right.events);
    left.missionDueEnabled.swap(right.missionDueEnabled);
    left.pendingPlots.swap(right.pendingPlots);
    // Moving the map can allocate on MSVC.
    left.records.swap(right.records);
    left._insertion.swap(right._insertion);
}

void WorldSchedule::insert(WorldEventKind kind, std::uint32_t date, std::optional<std::string> agent) {
    if (usesStatelessPackEvent(kind)) {
        require(agent.has_value() == (kind == WorldEventKind::NpcMissionAttempt));
        insertPack(date, statelessEvent(kind, agent ? std::move(*agent) : std::string{}));
    } else {
        insert(WorldEvent{kind, date, nextSequence, std::move(agent)});
    }
}
void WorldSchedule::insertSeizure(WorldEventKind kind, std::uint32_t date, GatewaySeizureEventData data) {
    require(isGatewaySeizureKind(kind));
    insert(WorldEvent{.kind = WorldEventKind::Pack, .date = date, .sequence = nextSequence,
                      .seizure = std::move(data), .pack = statelessEvent(kind, std::string(attachedEventPayload))});
}
void WorldSchedule::insertLegal(std::string_view name, std::uint32_t date, PersonLegalEventData data) {
    insert(WorldEvent{.kind = WorldEventKind::Pack, .date = date, .sequence = nextSequence,
                      .legal = std::move(data),
                      .pack = PackEvent{std::string(baseOwner), std::string(name), std::string(attachedEventPayload), true}});
}
void WorldSchedule::insertPack(std::uint32_t date, PackEvent data) {
    require(data.stateless || records.contains(data.owner));
    WorldEvent event{WorldEventKind::Pack, date, nextSequence};
    event.pack = std::move(data);
    insert(std::move(event));
}
void WorldSchedule::migrateLegacyPackEvents() {
    for (auto &event : events) {
        if (!usesStatelessPackEvent(event.kind)) continue;
        auto payload = event.agent.value_or(std::string{});
        if (event.exchange)
            payload = SessionRecordCodec::exchangeJson(*event.exchange).dump();
        else if (event.hardware)
            payload = SessionRecordCodec::hardwareJson(*event.hardware).dump();
        else if (event.mission)
            payload = std::to_string(*event.mission);
        else if (event.robbery)
            payload = SessionRecordCodec::robberyJson(*event.robbery).dump();
        else if (event.legacyPlot)
            payload = SessionRecordCodec::plotSceneJson(*event.legacyPlot).dump();
        else if (event.seizure || event.legal)
            payload = attachedEventPayload;
        event.pack = statelessEvent(event.kind, std::move(payload));
        event.exchange.reset();
        event.hardware.reset();
        event.mission.reset();
        event.robbery.reset();
        event.legacyPlot.reset();
        event.agent.reset();
        event.kind = WorldEventKind::Pack;
    }
}
void WorldSchedule::insertStatelessPackEvent(WorldEventKind kind, std::uint32_t date) {
    require(usesStatelessPackEvent(kind));
    insertPack(date, statelessEvent(kind));
}
void WorldSchedule::retainPlotScene(std::uint32_t date, std::uint32_t act, std::uint32_t scene) {
    require(date && act && scene && pendingPlots.empty() && nextSequence && nextSequence != UINT64_MAX);
    require(std::ranges::none_of(events, isPlotSceneEvent));
    requireRoom(retainedPlot.first, retainedPlot.second);
    placeRetained({date, nextSequence, act, scene});
    ++nextSequence;
}
void WorldSchedule::insertPlotScene(std::uint32_t date, PlotScene scene) {
    if (pendingPlots.empty()) {
        insertPack(date, plotScenePackEvent(scene));
        return;
    }
    require(date && scene.act && scene.scene && nextSequence && nextSequence != UINT64_MAX);
    requireRoom(retainedPlot.first, retainedPlot.second);
    placeRetained({date, nextSequence, scene.act, scene.scene});
    ++nextSequence;
}
void WorldSchedule::placeRetained(PlotSceneEvent entry) {
    const auto position = _insertion
        ? pendingPlots.begin() + static_cast<std::ptrdiff_t>(InsertionRule::position(
              _insertion->retained, std::span<const PlotSceneEvent>(pendingPlots), entry, 0))
        : std::ranges::find_if(pendingPlots, [&](const auto &queued) { return plotPrecedes(entry, queued); });
    pendingPlots.insert(position, entry);
}
void WorldSchedule::selectPlotScenes(const std::function<bool(PlotScene)> &runnable) {
    const auto ready = [&](const PlotSceneEvent &event) {
        return runnable({event.act, event.scene});
    };
    const auto retain = [&](const WorldEvent &event) {
        const auto scene = event.plotScene();
        return scene && !runnable(*scene);
    };
    if (std::ranges::none_of(pendingPlots, ready) && std::ranges::none_of(events, retain)) return;

    auto updated = *this;
    std::vector<PlotSceneEvent> promote;
    std::erase_if(updated.pendingPlots, [&](const PlotSceneEvent &event) {
        if (!ready(event)) return false;
        promote.push_back(event);
        return true;
    });
    std::erase_if(updated.events, [&](const WorldEvent &event) {
        const auto scene = event.plotScene();
        if (!scene || runnable(*scene)) return false;
        updated.placeRetained({event.date, event.sequence, scene->act, scene->scene});
        return true;
    });
    for (const auto &scene : promote)
        updated.place(WorldEvent{.kind = WorldEventKind::Pack, .date = scene.date, .sequence = scene.sequence,
                                 .pack = plotScenePackEvent({scene.act, scene.scene})});
    *this = std::move(updated);
}
void WorldSchedule::insert(WorldEvent event) {
    require(event.date && nextSequence && nextSequence != UINT64_MAX);
    place(std::move(event));
    ++nextSequence;
}
void WorldSchedule::requireRoom(std::string_view owner, std::string_view name) const {
    const auto total = events.size() + pendingPlots.size();
    require(total < maxOtherEvents + reservedSlots);
    if (total < maxOtherEvents) return;
    const auto reservations = _insertion ? std::span<const Reservation>(_insertion->reservations)
                                         : std::span<const Reservation>(legacyReservations);
    require(total + 1 <= maxOtherEvents + countReserved(*this, reservations, {owner, name}));
}
void WorldSchedule::place(WorldEvent event) {
    const auto [owner, name] = reservationKey(event);
    requireRoom(owner, name);
    validateEvent(event);
    // A clock shift can leave an earlier row with a later deadline.
    const auto at = _insertion
        ? events.begin() + static_cast<std::ptrdiff_t>(InsertionRule::position(
              _insertion->active, std::span<const WorldEvent>(events), event, 1))
        : std::ranges::find_if(events, [&](const auto &queued) { return eventPrecedes(event, queued); });
    events.insert(at, std::move(event));
}
std::optional<std::uint32_t> WorldSchedule::firstLoanInterestDeadline() const {
    const auto first = std::ranges::find_if(events, isLoanInterestEvent);
    if (first == events.end()) return std::nullopt;
    return first->date;
}

std::vector<WorldEvent> WorldSchedule::detachDue(std::uint32_t now) {
    const auto end = std::ranges::find_if(events, [&](const auto &event) { return event.date >= now; });
    std::vector<WorldEvent> result(events.begin(), end);
    events.erase(events.begin(), end);
    return result;
}
bool WorldSchedule::hasLegacyEventOrder() const {
    if (events.size() < 2) return true;
    return events.front().date <= std::uint64_t(events[1].date) + 1 &&
           std::is_sorted(events.begin() + 1, events.end(), eventPrecedes);
}
bool WorldSchedule::hasLegacyRetainedOrder() const {
    return std::ranges::is_sorted(pendingPlots, plotPrecedes);
}
void WorldSchedule::validate() const {
    require(records.size() <= PackRecord::maxOwners);
    for (const auto &[owner, record] : records) {
        require(validContentPackId(owner) && record.schema && record.fields.size() <= PackRecord::maxFields);
        for (const auto &[key, value] : record.fields) {
            require(validStateKey(key));
            if (const auto *text = std::get_if<std::string>(&value))
                validateText(*text, PackRecord::maxTextBytes);
        }
    }
    require(std::ranges::count_if(events, isGatewayExchangeEvent) <= 1);
    const auto total = events.size() + pendingPlots.size();
    require(nextSequence && total <= maxOtherEvents + reservedSlots);
    std::set<std::uint64_t> seen;
    require(std::ranges::is_sorted(pendingPlots, {}, &PlotSceneEvent::date));
    for (const auto &scene : pendingPlots) {
        require(scene.date && scene.sequence && scene.sequence < nextSequence && scene.act && scene.scene &&
                seen.insert(scene.sequence).second);
    }
    std::uint32_t latestDate = 0;
    for (const auto &event : events) {
        validateEvent(event);
        if (event.pack && !event.pack->stateless) require(records.contains(event.pack->owner));
        require(event.sequence < nextSequence && seen.insert(event.sequence).second);
        require(latestDate <= std::uint64_t(event.date) + 1);
        latestDate = std::max(latestDate, event.date);
    }
    if (_insertion && total > maxOtherEvents)
        require(total <= maxOtherEvents + countReserved(*this, _insertion->reservations));
}
std::int64_t LegalEventRequests::create(WorldEvent value) {
    require(_events.size() < 256 && (value.kind == WorldEventKind::GatewaySeizure ||
        value.kind == WorldEventKind::Arrest || value.kind == WorldEventKind::ShotByFeds));
    // Captures have no queue identity; use a placeholder for payload validation.
    value.sequence = 1;
    validateEvent(value);
    value.sequence = 0;
    _events.push_back({std::move(value)});
    return std::int64_t(_events.size() - 1);
}
LegalEventRequests::CapturedEvent &LegalEventRequests::event(std::int64_t handle) {
    require(handle >= 0 && std::uint64_t(handle) < _events.size());
    return _events[std::size_t(handle)];
}
void LegalEventRequests::insert(const WorldEvent &value) {
    if (value.seizure) _schedule.insertSeizure(value.kind, value.date, *value.seizure);
    else _schedule.insertLegal(worldEventKindName(value.kind), value.date, *value.legal);
}
void LegalEventRequests::warning(std::int64_t handle, std::uint32_t date) {
    auto &captured = event(handle); require(!captured.warned);
    auto warning = captured.value;
    warning.kind = warning.kind == WorldEventKind::GatewaySeizure ? WorldEventKind::GatewaySeizureWarning :
        warning.kind == WorldEventKind::Arrest ? WorldEventKind::ArrestWarning : WorldEventKind::ShotByFedsWarning;
    if (warning.seizure) warning.seizure->wrappedDate = captured.value.date;
    else warning.legal->wrappedDate = captured.value.date;
    warning.date = date; insert(warning); captured.warned = true;
}
void LegalEventRequests::schedule(std::int64_t handle) {
    auto &captured = event(handle); require(!captured.scheduled);
    insert(captured.value); captured.scheduled = true;
}
} // namespace HackerElite
