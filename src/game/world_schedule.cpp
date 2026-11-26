// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/world_schedule.h"
#include <algorithm>
#include <set>
#include <stdexcept>
#include <tuple>
#include <nlohmann/json.hpp>

namespace HackerElite {
namespace {
constexpr std::size_t maxOtherEvents = 256;
constexpr std::size_t reservedSlots = 4;

bool usesReservedSlot(WorldEventKind kind) {
    return kind == WorldEventKind::RecentHackCheck || kind == WorldEventKind::MembershipFee ||
        kind == WorldEventKind::CompanyGrowth;
}

bool allowsRepeatedReservedEvent(WorldEventKind kind) {
    return kind == WorldEventKind::MembershipFee || kind == WorldEventKind::CompanyGrowth;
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
void validateEvent(const WorldEvent &event) {
    require((event.kind == WorldEventKind::BankRobbery) == event.robbery.has_value());
    require((event.kind == WorldEventKind::PlotScene) == event.plot.has_value());
    require((event.kind == WorldEventKind::GatewayExchange) == event.exchange.has_value());
    require((event.kind == WorldEventKind::HardwareWarning || event.kind == WorldEventKind::HardwareInstall) ==
            event.hardware.has_value());
    switch (event.kind) {
    case WorldEventKind::GatewayExchange:
        require(!event.agent && !event.seizure && !event.legal);
        event.exchange->validate();
        break;
    case WorldEventKind::PlotScene:
        require(!event.agent && !event.seizure && !event.legal && event.plot->act && event.plot->scene);
        break;
    case WorldEventKind::HardwareWarning:
    case WorldEventKind::HardwareInstall:
        require(!event.agent && !event.seizure && !event.legal);
        event.hardware->validate();
        break;
    case WorldEventKind::BankRobbery:
        require(!event.agent && !event.seizure && !event.legal && event.robbery->attemptDate);
        event.robbery->transfer.validate();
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
        require(!event.agent && !event.legal && event.seizure && !event.seizure->name.empty());
        validateText(event.seizure->name, 127);
        require(!event.seizure->wrappedDate || (event.kind == WorldEventKind::GatewaySeizureWarning && *event.seizure->wrappedDate));
        break;
    case WorldEventKind::Arrest:
    case WorldEventKind::ArrestWarning:
    case WorldEventKind::ShotByFeds:
    case WorldEventKind::ShotByFedsWarning:
        require(!event.agent && !event.seizure && event.legal && !event.legal->name.empty());
        validateText(event.legal->name, 127);
        require(!event.legal->wrappedDate || ((event.kind == WorldEventKind::ArrestWarning ||
                event.kind == WorldEventKind::ShotByFedsWarning) && *event.legal->wrappedDate));
        require(!event.legal->address || event.kind == WorldEventKind::Arrest || event.kind == WorldEventKind::ArrestWarning);
        if (event.legal->address) validateText(*event.legal->address, 23);
        break;
    default: require(false);
    }
    require(event.date && event.sequence);
}
}
std::string_view worldEventKindName(WorldEventKind kind) {
    switch (kind) {
    case WorldEventKind::LoanInterest: return "loan-interest";
    case WorldEventKind::MissionGeneration: return "mission-generation";
    case WorldEventKind::MissionDueCheck: return "mission-due-check";
    case WorldEventKind::RecentHackCheck: return "recent-hack-check";
    case WorldEventKind::MembershipFee: return "membership-fee";
    case WorldEventKind::CompanyGrowth: return "company-growth";
    case WorldEventKind::PlotScene: return "plot-scene";
    case WorldEventKind::GatewayExchange: return "gateway-exchange";
    case WorldEventKind::OfferExpiry: return "offer-expiry";
    case WorldEventKind::SecurityReset: return "security-reset";
    case WorldEventKind::NpcMissionDispatch: return "npc-dispatch";
    case WorldEventKind::NpcMissionAttempt: return "npc-attempt";
    case WorldEventKind::GatewaySeizure: return "gateway-seizure";
    case WorldEventKind::GatewaySeizureWarning: return "gateway-seizure-warning";
    case WorldEventKind::Arrest: return "arrest";
    case WorldEventKind::ArrestWarning: return "arrest-warning";
    case WorldEventKind::ShotByFeds: return "shot-by-feds";
    case WorldEventKind::ShotByFedsWarning: return "shot-by-feds-warning";
    case WorldEventKind::BankRobbery: return "bank-robbery";
    case WorldEventKind::HardwareWarning: return "hardware-warning";
    case WorldEventKind::HardwareInstall: return "hardware-install";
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
    validateText(definition, 127);
}
void WorldSchedule::insertGatewayExchange(std::uint32_t date, GatewayExchange order) {
    require(std::ranges::none_of(events, [](const auto &event) { return event.exchange.has_value(); }));
    insert(WorldEvent{.kind=WorldEventKind::GatewayExchange, .date=date, .sequence=nextSequence,
                      .exchange=std::move(order)});
}
void WorldSchedule::insert(WorldEventKind kind, std::uint32_t date, std::optional<std::string> agent) {
    insert(WorldEvent{kind, date, nextSequence, std::move(agent)});
}
void WorldSchedule::insertSeizure(WorldEventKind kind, std::uint32_t date, GatewaySeizureEventData data) {
    insert(WorldEvent{kind, date, nextSequence, {}, std::move(data)});
}
void WorldSchedule::insertLegal(WorldEventKind kind, std::uint32_t date, PersonLegalEventData data) {
    insert(WorldEvent{kind, date, nextSequence, {}, {}, std::move(data)});
}
void WorldSchedule::insertBankRobbery(std::uint32_t date, BankRobberyEventData data) {
    insert(WorldEvent{WorldEventKind::BankRobbery, date, nextSequence, {}, {}, {}, std::move(data)});
}
void WorldSchedule::insertHardware(WorldEventKind kind, std::uint32_t date, HardwareOrder order) {
    require(kind == WorldEventKind::HardwareWarning || kind == WorldEventKind::HardwareInstall);
    insert(WorldEvent{kind, date, nextSequence, {}, {}, {}, {}, order});
}
void WorldSchedule::retainPlotScene(std::uint32_t date, std::uint32_t act, std::uint32_t scene) {
    require(date && act && scene && pendingPlots.empty() && nextSequence && nextSequence != UINT64_MAX);
    require(std::ranges::find(events, WorldEventKind::PlotScene, &WorldEvent::kind) == events.end());
    requireRoom(WorldEventKind::PlotScene);
    pendingPlots.push_back({date, nextSequence, act, scene});
    ++nextSequence;
}
void WorldSchedule::insertPlotScene(std::uint32_t date, PlotScene scene) {
    if (pendingPlots.empty()) {
        insert(WorldEvent{.kind = WorldEventKind::PlotScene, .date = date, .sequence = nextSequence, .plot = scene});
        return;
    }
    require(date && scene.act && scene.scene && nextSequence && nextSequence != UINT64_MAX);
    requireRoom(WorldEventKind::PlotScene);
    const PlotSceneEvent entry{date, nextSequence, scene.act, scene.scene};
    const auto position = std::ranges::lower_bound(pendingPlots, entry, plotPrecedes);
    pendingPlots.insert(position, entry);
    ++nextSequence;
}
void WorldSchedule::selectPlotScenes(const std::function<bool(PlotScene)> &runnable) {
    const auto ready = [&](const PlotSceneEvent &event) {
        return runnable({event.act, event.scene});
    };
    const auto retain = [&](const WorldEvent &event) {
        return event.plot && !runnable(*event.plot);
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
        if (!retain(event)) return false;
        updated.pendingPlots.push_back({event.date, event.sequence, event.plot->act, event.plot->scene});
        return true;
    });
    std::ranges::sort(updated.pendingPlots, plotPrecedes);
    for (const auto &scene : promote)
        updated.place(WorldEvent{.kind = WorldEventKind::PlotScene, .date = scene.date, .sequence = scene.sequence,
                                 .plot = PlotScene{scene.act, scene.scene}});
    *this = std::move(updated);
}
void WorldSchedule::insert(WorldEvent event) {
    require(event.date && nextSequence && nextSequence != UINT64_MAX);
    place(std::move(event));
    ++nextSequence;
}
void WorldSchedule::requireRoom(WorldEventKind kind) const {
    const auto total = events.size() + pendingPlots.size();
    require(total < maxOtherEvents + reservedSlots);
    if (usesReservedSlot(kind)) {
        if (std::ranges::find(events, kind, &WorldEvent::kind) == events.end()) return;
        require(allowsRepeatedReservedEvent(kind));
    }
    if (total < maxOtherEvents) return;
    const bool hasPlot = !pendingPlots.empty() ||
        std::ranges::find(events, WorldEventKind::PlotScene, &WorldEvent::kind) != events.end();
    if (kind == WorldEventKind::PlotScene && !hasPlot) return;
    std::set<WorldEventKind> recurring;
    for (const auto &event : events)
        if (usesReservedSlot(event.kind)) recurring.insert(event.kind);
    require(total < maxOtherEvents + recurring.size() + std::size_t(hasPlot));
}
void WorldSchedule::place(WorldEvent event) {
    requireRoom(event.kind);
    validateEvent(event);
    const bool shiftedHead = events.size() > 1 && eventPrecedes(events[1], events[0]);
    const auto sorted = shiftedHead ? events.begin() + 1 : events.begin();
    const bool displacesHead = shiftedHead && eventPrecedes(event, *sorted);
    const auto at = displacesHead ? events.begin() : std::lower_bound(sorted, events.end(), event, eventPrecedes);
    const auto inserted = events.insert(at, std::move(event));
    if (displacesHead) {
        // Only the queue head can stay out of order after a clock shift.
        const auto head = inserted + 1;
        const auto position = std::lower_bound(head + 1, events.end(), *head, eventPrecedes);
        std::rotate(head, head + 1, position);
    }
}
std::vector<WorldEvent> WorldSchedule::detachDue(std::uint32_t now) {
    const auto end = std::ranges::find_if(events, [&](const auto &event) { return event.date >= now; });
    std::vector<WorldEvent> result(events.begin(), end);
    events.erase(events.begin(), end);
    return result;
}
void WorldSchedule::validate() const {
    require(std::ranges::count(events, WorldEventKind::GatewayExchange, &WorldEvent::kind) <= 1);
    const auto total = events.size() + pendingPlots.size();
    require(nextSequence && total <= maxOtherEvents + reservedSlots);
    std::set<std::uint64_t> seen;
    require(std::ranges::is_sorted(pendingPlots, plotPrecedes));
    for (const auto &scene : pendingPlots) {
        require(scene.date && scene.sequence && scene.sequence < nextSequence && scene.act && scene.scene &&
                seen.insert(scene.sequence).second);
    }
    bool hasPlot = !pendingPlots.empty();
    std::set<WorldEventKind> reserved;
    for (std::size_t i = 0; i < events.size(); ++i) {
        const auto &event = events[i];
        validateEvent(event);
        hasPlot |= event.kind == WorldEventKind::PlotScene;
        if (usesReservedSlot(event.kind))
            require(reserved.insert(event.kind).second || allowsRepeatedReservedEvent(event.kind));
        require(event.sequence < nextSequence && seen.insert(event.sequence).second);
        if (i) {
            const auto &previous = events[i - 1];
            const bool shiftedHead = i == 1 && std::uint64_t(previous.date) <= std::uint64_t(event.date) + 1;
            require(eventPrecedes(previous, event) || shiftedHead);
        }
    }
    require(total - reserved.size() - std::size_t(hasPlot) <= maxOtherEvents);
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
    else _schedule.insertLegal(value.kind, value.date, *value.legal);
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
