// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "engine/record.h"
#include "game/session_text.h"
#include "resources/gateway_definitions.h"
#include "game/bank_transfer_submission.h"
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <variant>
#include <string>
#include <string_view>
#include <vector>

namespace HackerElite {
class ContentSet;

enum class WorldEventKind { MissionGeneration, MissionDueCheck, OfferExpiry, LoanInterest, SecurityReset,
                            NpcMissionDispatch, NpcMissionAttempt, GatewaySeizure, GatewaySeizureWarning,
                            Arrest, ArrestWarning, ShotByFeds, ShotByFedsWarning, BankRobbery, HardwareWarning, HardwareInstall,
                            RecentHackCheck, MembershipFee, CompanyGrowth, PlotScene, GatewayExchange, Pack };
std::string_view worldEventKindName(WorldEventKind kind);
struct GatewaySeizureEventData {
    std::string name;
    std::int32_t gatewayId;
    SessionText reason;
    // Warning wrappers can retain the wrapped event's separate run date.
    std::optional<std::uint32_t> wrappedDate{};
    bool operator==(const GatewaySeizureEventData &) const = default;
};
struct PersonLegalEventData {
    std::string name;
    SessionText reason;
    // Arrest can omit its computer. Shooting has no address field.
    std::optional<std::string> address{};
    std::optional<std::uint32_t> wrappedDate{};
    bool operator==(const PersonLegalEventData &) const = default;
};
struct BankRobberyEventData {
    BankTransferSubmission transfer;
    std::uint32_t attemptDate;
    void validate() const;
    bool operator==(const BankRobberyEventData &) const = default;
};
enum class HardwareKind { Cpu, Memory, Modem, Security };
enum class GatewaySecurityDevice : std::uint32_t { SelfDestruct = 1, MotionSensor = 2 };
std::string_view hardwareKindName(HardwareKind kind);
HardwareKind parseHardwareKind(std::string_view name);
struct HardwareOrder {
    HardwareKind kind;
    std::uint32_t amount;
    std::int32_t price;
    void validate() const;
    bool operator==(const HardwareOrder &) const = default;
};
struct PlotScene {
    std::uint32_t act, scene;
    bool operator==(const PlotScene &) const = default;
};
struct GatewayExchange {
    std::string definition;
    std::uint32_t maxCpus, maxMemory, maxSecurity;
    std::int32_t value;
    std::optional<GatewayDefinition> snapshot = {};
    void validate() const;
    bool operator==(const GatewayExchange &) const = default;
};
inline constexpr std::string_view attachedEventPayload = "v1";
struct PackEvent {
    std::string owner, name, payload;
    bool stateless = false;
    bool operator==(const PackEvent &) const = default;
};
struct WorldEvent {
    WorldEventKind kind;
    std::uint32_t date;
    std::uint64_t sequence;
    std::optional<std::string> agent{};
    std::optional<GatewaySeizureEventData> seizure{};
    std::optional<PersonLegalEventData> legal{};
    std::optional<BankRobberyEventData> robbery{};
    std::optional<HardwareOrder> hardware{};
    std::optional<PlotScene> legacyPlot{};
    std::optional<GatewayExchange> exchange{};
    std::optional<PackEvent> pack{};
    std::optional<PlotScene> plotScene() const;
    bool operator==(const WorldEvent &) const = default;
};
inline constexpr std::string_view loanInterestEventName = "loan-interest";
bool isLoanInterestEvent(const WorldEvent &event);
bool isStatelessPackEvent(const WorldEvent &event, std::string_view owner, std::string_view name);
inline constexpr std::string_view gatewaySeizureEventName = "gateway-seizure";
inline constexpr std::string_view gatewaySeizureWarningEventName = "gateway-seizure-warning";
bool isGatewaySeizureEvent(const WorldEvent &event);
bool isGatewaySeizureWarningEvent(const WorldEvent &event);
constexpr bool isGatewaySeizureKind(WorldEventKind kind) {
    return kind == WorldEventKind::GatewaySeizure || kind == WorldEventKind::GatewaySeizureWarning;
}
inline constexpr std::string_view plotSceneEventName = "plot-scene";
bool isPlotSceneEvent(const WorldEvent &event);
PackEvent plotScenePackEvent(PlotScene scene);
constexpr bool isHardwareEvent(WorldEventKind kind) {
    return kind == WorldEventKind::HardwareWarning || kind == WorldEventKind::HardwareInstall;
}
inline constexpr std::string_view arrestEventName = "arrest";
inline constexpr std::string_view arrestWarningEventName = "arrest-warning";
inline constexpr std::string_view shootingEventName = "shot-by-feds";
inline constexpr std::string_view shootingWarningEventName = "shot-by-feds-warning";
bool isArrestEvent(const WorldEvent &event);
bool isArrestWarningEvent(const WorldEvent &event);
bool isPersonLegalEvent(const WorldEvent &event);
bool isPersonLegalWarningEvent(const WorldEvent &event);
inline constexpr std::string_view hardwareWarningEventName = "hardware-warning";
inline constexpr std::string_view hardwareInstallEventName = "hardware-install";
bool isHardwareWarningEvent(const WorldEvent &event);
bool isHardwareOrderEvent(const WorldEvent &event);
HardwareOrder hardwareEventOrder(const WorldEvent &event);
inline constexpr std::string_view bankRobberyEventName = "bank-robbery";
bool isBankRobberyEvent(const WorldEvent &event);
std::optional<BankRobberyEventData> bankRobberyEventData(const WorldEvent &event);
std::size_t packPayloadLimit(const WorldEvent &event);
inline constexpr std::string_view gatewayExchangeEventName = "gateway-exchange";
bool isGatewayExchangeEvent(const WorldEvent &event);
GatewayExchange gatewayExchangeOrder(const WorldEvent &event);
inline constexpr std::string_view npcAttemptEventName = "npc-attempt";
bool isNpcAttemptEvent(const WorldEvent &event);
std::string_view npcAttemptInvestigator(const WorldEvent &event);
inline constexpr std::string_view missionDeadlineEventName = "mission-deadline";
inline constexpr std::string_view assignmentExpiryEffect = "assignment-expiry";
std::optional<std::uint32_t> parseMissionAssignmentId(std::string_view payload);
bool isAssignmentDeadlineEvent(const ContentSet &content, const PackEvent &event);
std::optional<std::uint32_t> missionDeadlineAssignment(const ContentSet &content, const WorldEvent &event);
void validateWorldEventAttachments(const WorldEvent &event);
struct PlotSceneEvent {
    std::uint32_t date;
    std::uint64_t sequence;
    std::uint32_t act, scene;
    bool operator==(const PlotSceneEvent &) const = default;
};

// Sequence identifies an insertion, including equal-date successors. The native
// fast clock may move the head one second forward without sorting it again.
struct WorldSchedule {
    std::uint64_t nextSequence = 1;
    std::vector<WorldEvent> events;
    // Unknown history is distinct from a selected disabled phase.
    std::optional<bool> missionDueEnabled{};
    // Scenes without a selected handler retain their deadlines and insertion identities.
    std::vector<PlotSceneEvent> pendingPlots{};
    std::map<std::string, PackRecord, std::less<>> records{};
    void selectInsertion(const ContentSet &content);
    void insertPack(std::uint32_t date, PackEvent event);
    void insertSeizure(WorldEventKind kind, std::uint32_t date, GatewaySeizureEventData data);
    void insertLegal(std::string_view name, std::uint32_t date, PersonLegalEventData data);
    void retainPlotScene(std::uint32_t date, std::uint32_t act, std::uint32_t scene);
    void insertPlotScene(std::uint32_t date, PlotScene scene);
    void selectPlotScenes(const std::function<bool(PlotScene)> &runnable);
    std::optional<std::uint32_t> firstLoanInterestDeadline() const;
    std::vector<WorldEvent> detachDue(std::uint32_t now);
    bool hasLegacyEventOrder() const;
    bool hasLegacyRetainedOrder() const;
    void validate() const;
    friend void swap(WorldSchedule &left, WorldSchedule &right) noexcept;
    bool operator==(const WorldSchedule &other) const;
private:
    struct InsertionRule;
    std::shared_ptr<const InsertionRule> _insertion;
    void insert(WorldEvent event);
    void place(WorldEvent event);
    void placeRetained(PlotSceneEvent entry);
    void requireRoom(std::string_view owner, std::string_view name) const;
};
// Invocation-local handles for owned terminal events and independent warnings.
// The borrowed schedule must outlive this builder.
class LegalEventRequests {
public:
    explicit LegalEventRequests(WorldSchedule &schedule) : _schedule(schedule) {}
    LegalEventRequests(const LegalEventRequests &) = delete;
    LegalEventRequests &operator=(const LegalEventRequests &) = delete;
    std::int64_t create(WorldEvent event);
    void warning(std::int64_t handle, std::uint32_t date);
    void schedule(std::int64_t handle);
private:
    struct CapturedEvent { WorldEvent value; bool warned = false, scheduled = false; };
    WorldSchedule &_schedule;
    std::vector<CapturedEvent> _events;
    CapturedEvent &event(std::int64_t handle);
    void insert(const WorldEvent &value);
};
} // namespace HackerElite
