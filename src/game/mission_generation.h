// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/session_state.h"
#include "content/content_set.h"
#include "game/trace_admission.h"
#include <functional>
#include <span>

namespace HackerElite {
struct CompanyWorldSource;
struct WorldEvent;
struct MissionGenerationObservation {
    std::string_view operation;
    std::int32_t first, second, result;
};
inline constexpr std::string_view missionGenerationTarget = "hacker-elite:missions.generate";
using MissionGenerationSource = std::function<std::vector<std::uint8_t>(std::string_view)>;
struct TraceAdmissionCandidate {
    SessionState state;
    TraceAdmissionResult result;
};
struct MoneyTransferInvestigation {
    FinancialAccountReference source, destination;
    std::int32_t amount = 0;
};
struct LegacyMissionOfferRules {
    std::string generation, contacts;
};
struct MissionOfferEvent {
    SessionState &candidate;
    const CompanyWorldSource &source;
    std::span<const SecuritySystemState> connectedSystems;
    bool &generated;
    bool &npcBorn;
    bool &started;
    std::optional<std::size_t> &peopleBefore;
    std::optional<LegacyMissionOfferRules> &legacyRules;
};
// Content outlives this owner. Exports are stateless commands. A provider error
// retires this session owner, including cadence queries; there is no default retry.
class MissionGeneration {
  public:
    explicit MissionGeneration(const ContentSet &content, ScriptCancellation cancellation = {});
    MissionGeneration(const MissionGeneration &) = delete;
    MissionGeneration &operator=(const MissionGeneration &) = delete;
    // Source callbacks are borrowed only during nested delivery/file preparation.
    SessionState generate(const SessionState &state, bool initial = false, const CompanyWorldSource *source = nullptr);
    SessionState observeInitialOffers(const SessionState &state, const CompanyWorldSource *source,
                                      std::vector<MissionGenerationObservation> &observations);
    SessionState starter(const SessionState &state, bool deletion, const CompanyWorldSource &source);
    TraceAdmissionCandidate computerHacked(const SessionState &state, std::string_view address,
        const AccessLog &incident, const MissionGenerationSource &source = {});
    TraceAdmissionCandidate playerMoneyTransferred(const SessionState &state,
        const MoneyTransferInvestigation &request, bool initial = false);
    TraceAdmissionCandidate npcMoneyTransferred(const SessionState &state,
        const MoneyTransferInvestigation &request, PersonId hacker, bool initial = false);
    TraceAdmissionCandidate fileCompleted(const SessionState &state, const SessionMission &mission,
        std::optional<PersonId> hacker = {}, const MissionGenerationSource &source = {});
    // Generates the native type-6 board entry in a private world before direct NPC transfer.
    TraceAdmissionCandidate lanCaught(const SessionState &state, std::string_view address);
    std::uint32_t nextDeadline(std::uint32_t date, bool initial = false,
                               std::string_view target = missionGenerationTarget);
    bool bindOfferEvent(std::vector<ScriptHostFunction> &actions, const WorldEvent &event,
                        const ResolvedBehavior &handler, bool effectRegistered, MissionOfferEvent world);
    void bindLegacyOfferEvent(std::vector<ScriptHostFunction> &actions, MissionOfferEvent world,
                              std::optional<std::uint32_t> originalDate);
    void bindLegacyOfferEffects(std::vector<ScriptHostFunction> &actions, MissionOfferEvent world);
    bool checkActive();
    const std::string &provider() const { return _provider; }
    void cancel() noexcept { _failed = true; }
  private:
    friend class SessionSecurity;
    ScriptValue prepareOfferEvent(MissionOfferEvent world, std::string_view target);
    ScriptValue completeOfferEvent(MissionOfferEvent world, std::string_view target);
    ScriptValue applyOfferEvent(MissionOfferEvent world, std::string_view generation, std::string_view contacts);
    const LegacyMissionOfferRules &legacyOfferRules(MissionOfferEvent world);
    void prepareOffers(SessionState &candidate, bool initial, const CompanyWorldSource *source,
                       std::span<const SecuritySystemState> connectedSystems,
                       std::vector<MissionGenerationObservation> *observations = nullptr,
                       std::string_view target = missionGenerationTarget);
    void captureOfferContacts(SessionState &candidate, std::string_view target);
    // Only the session's private world preparation uses this mutation path.
    // Its outer checked transaction discards all edits if any later rule fails.
    TraceAdmissionResult prepareComputerHack(SessionState &candidate, std::string_view address,
        const AccessLog &incident, const MissionGenerationSource &source);
    TraceAdmissionCandidate moneyTransferred(const SessionState &state, const MoneyTransferInvestigation &request,
        std::optional<PersonId> hacker, bool initial);
    const ContentSet *_content;
    ScriptCancellation _cancellation;
    std::string _provider;
    bool _failed = false;
};
struct InitialMissionOfferRules {
    std::string_view generation, contacts;
};
SessionState prepareInitialMissionOffers(const ContentSet &content, const SessionState &state,
                                        InitialMissionOfferRules rules, const ScriptCancellation &cancellation,
                                        const CompanyWorldSource *source);
// Opening a newly created world calls this once, after company/board preparation.
// Restoring an existing world never replays its initial population.
SessionState prepareInitialMissionOffers(const ContentSet &content, const SessionState &state,
                                        ScriptCancellation cancellation = {}, const CompanyWorldSource *source = nullptr);
} // namespace HackerElite
