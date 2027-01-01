// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/mission_board.h"
#include "content/mission_offer.h"
#include "engine/pack_rule.h"
#include "engine/stateless_event.h"
#include "game/mission_contact_facts.h"
#include "game/player_balance_change.h"
#include "game/game_session.h"
#include "debug/log.h"
#include <algorithm>
#include <array>
#include <limits>
#include <utility>

namespace HackerElite {
namespace {
constexpr std::array<std::string_view,5> admissionOutcomes{
    "accepted", "contact-required", "insufficient-rating", "denied", "unsupported"};
void require(bool value, const char *reason) {
    if (!value) throw std::runtime_error(reason);
}
void contract(const ContentSet &content) {
    const auto selected = content.behavior(missionBoardTarget);
    require(selected.requirements.contains("mission-board-v6") && !selected.declaration.stateSchema &&
                selected.declaration.exports.size() == 3,
            "Mission board requires mission-board-v6 and stateless initialize/visible/admit exports");
    for (const auto &[name, result] :
         std::array{std::pair{"initialize", ScriptKind::Nil}, std::pair{"visible", ScriptKind::Boolean}}) {
        const auto operation = selected.declaration.exports.find(name);
        require(operation != selected.declaration.exports.end() &&
                    operation->second.arguments == std::vector{ScriptKind::Integer, ScriptKind::Integer} &&
                    operation->second.result == result,
                "Invalid mission-board export signature");
    }
    const auto operation = selected.declaration.exports.find("admit");
    require(operation != selected.declaration.exports.end() &&
                operation->second.arguments == std::vector{ScriptKind::Integer, ScriptKind::Integer,
                    ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer, ScriptKind::String, ScriptKind::String} &&
                operation->second.result == ScriptKind::String,
            "Invalid mission-board admission signature");
}
std::uint32_t integer(const ScriptValue &value, std::uint32_t maximum, bool zero = true) {
    const auto number = std::get<std::int64_t>(value);
    require(number >= (zero ? 0 : 1) && number <= maximum, "Mission-board argument is out of range");
    return static_cast<std::uint32_t>(number);
}
std::uint64_t firstUnusedId(const SessionState &state) {
    std::uint64_t next = 1;
    const auto reserve = [&](std::uint32_t id) { next = std::max(next, std::uint64_t(id) + 1); };
    for (const auto &mission : state.missions)
        reserve(mission.id);
    for (const auto &claim : state.draft.claims)
        reserve(claim.mission);
    if (state.mail)
        for (const auto &message : state.mail->pending)
            for (const auto &claim : message.draft.claims)
                reserve(claim.mission);
    return next;
}
struct Contribution {
    std::string_view id, behavior;
    bool requested = false;
};

std::vector<Contribution> selectContributions(const ContentSet &content, const SessionState &state,
                                              const ScriptCancellation &cancellation) {
    using enum ScriptKind;
    constexpr std::string_view target = "hacker-elite:missions.contribution-selection";
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    const auto select = exports.find("select");
    require(selected.requirements.contains("board-contribution-selection-v1") && !selected.declaration.stateSchema &&
                exports.size() == 1 && select != exports.end() && select->second.result == Nil &&
                std::ranges::equal(select->second.arguments, std::array{Integer, Integer, Integer}),
            "Invalid mission contribution selector");
    std::vector<Contribution> definitions;
    definitions.reserve(content.registeredBehaviors().size());
    for (const auto &[id, behavior] : content.registeredBehaviors()) definitions.push_back({id, behavior});

    bool selecting = false;
    std::vector<Contribution> requested;
    const auto definition = [&](const ScriptValue &value) -> Contribution & {
        require(selecting, "Mission contribution hosts require an active selection");
        const auto index = integer(value, static_cast<std::uint32_t>(definitions.size()), false);
        return definitions[index - 1];
    };
    auto rule = content.activate(target, {
        {"definition_id", {Integer}, String, [&](auto args) -> ScriptValue {
            return std::string(definition(args[0]).id);
        }},
        {"select_definition", {Integer}, Nil, [&](auto args) -> ScriptValue {
            auto &entry = definition(args[0]);
            require(!std::exchange(entry.requested, true), "Duplicate mission contribution selection");
            requested.push_back(entry);
            return {};
        }},
    }, cancellation);

    const auto offers = state.missionBoard->offers.size();
    require(offers <= 256, "Mission board exceeds offer capacity");
    const std::array<ScriptValue, 3> args{
        std::int64_t(definitions.size()), std::int64_t(state.date), std::int64_t(256 - offers),
    };
    selecting = true;
    rule->invoke("select", args, cancellation);
    selecting = false;
    return requested;
}
} // namespace
SessionState prepareMissionBoard(const ContentSet &content, const SessionState &state,
                                 ScriptCancellation cancellation) {
    const auto stopped = [&] {
        if (cancellation && cancellation->load()) throw std::runtime_error("Mission-board initialization cancelled");
    };
    stopped();
    state.validate(content);
    contract(content);
    if (state.missionBoard) return state;
    auto candidate = state;
    candidate.missionBoard.emplace(SessionMissionBoard{firstUnusedId(state), {}});
    auto &board = *candidate.missionBoard;
    bool invoking = false, declared = false;
    const auto active = [&] {
        stopped();
        require(invoking, "Mission-board hosts require initialize");
    };
    const auto text = [](const ScriptValue &value) {
        return SessionText{std::string(missionBoardTarget), std::get<std::string>(value), {}};
    };
    const auto lookupOffer = [&](const ScriptValue &value) -> SessionMissionOffer & {
        active();
        const auto id = integer(value, UINT32_MAX, false);
        const auto found =
            std::ranges::find_if(board.offers, [&](const auto &offer) { return offer.mission.id == id; });
        require(found != board.offers.end(), "Unknown mission offer");
        return *found;
    };
    const auto offerText = [&](std::span<const ScriptValue> a) -> SessionText & {
        auto &offer = lookupOffer(a[0]);
        const auto &field = std::get<std::string>(a[1]);
        if (field == "public-details") return offer.publicDetails;
        if (field == "description") return offer.mission.description;
        if (field == "employer") return offer.mission.employer;
        if (field == "details") return offer.mission.details;
        throw std::runtime_error("Unsupported offer text field");
    };
    const auto argument = [&](SessionText &value, const std::string &name) {
        require(!name.empty() && name.size() <= 64 && value.arguments.size() + value.references.size() < 64 &&
                    !value.arguments.contains(name) && !value.references.contains(name),
                "Invalid/duplicate offer argument");
    };
    auto instance = content.activate(
        missionBoardTarget,
        {{"bank",
          {},
          ScriptKind::Nil,
          [&](std::span<const ScriptValue>) -> ScriptValue {
              active();
              require(!declared, "Mission board was already declared");
              declared = true;
              return {};
          }},
         {"offer",
          {ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer,
           ScriptKind::Integer, ScriptKind::Integer, ScriptKind::String, ScriptKind::String,
           ScriptKind::String, ScriptKind::String, ScriptKind::String, ScriptKind::String, ScriptKind::String,
           ScriptKind::String},
          ScriptKind::Integer,
          [&](std::span<const ScriptValue> a) -> ScriptValue {
              active();
              require(declared && board.offers.size() < 256 && board.nextMissionId <= UINT32_MAX,
                      "Mission board is undeclared, full or its ID space is exhausted");
              const auto acceptance = std::get<std::int64_t>(a[2]);
              require(acceptance >= -1 && acceptance <= 65535, "Invalid automatic-accept rating");
              const auto payment = std::get<std::int64_t>(a[5]);
              require(payment >= INT32_MIN && payment <= INT32_MAX, "Invalid offer payment");
              const auto &contact = std::get<std::string>(a[7]), &display = std::get<std::string>(a[13]);
              const auto kind = integer(a[3], 4, false);
              require(kind == 1 || kind == 2 || kind == 3 || kind == 4, "Unsupported mission offer type");
              auto details = text(a[10]);
              details.arguments = {{"contact", contact}};
              if (kind == 1 || kind == 2)
                  details.arguments.emplace("target_file", display);
              const auto id = static_cast<std::uint32_t>(board.nextMissionId++);
              SessionMission mission{id,
                                     kind,
                                     integer(a[4], 65535),
                                     static_cast<std::int32_t>(payment),
                                     text(a[6]),
                                     text(a[8]),
                                     std::move(details),
                                     contact,
                                     std::get<std::string>(a[11]),
                                     std::get<std::string>(a[12]),
                                     display,
                                     {}};
              board.offers.push_back({std::move(mission), integer(a[0], UINT32_MAX, false), text(a[9]),
                                      static_cast<std::int32_t>(integer(a[1], 65535)),
                                      static_cast<std::int32_t>(acceptance)});
              return std::int64_t(id);
          }},
         {"offer_record",
          {ScriptKind::Integer, ScriptKind::String, ScriptKind::String, ScriptKind::String,
           ScriptKind::String},
          ScriptKind::Nil,
          [&](std::span<const ScriptValue> a) -> ScriptValue {
              auto &mission = lookupOffer(a[0]).mission;
              require(mission.type == 4 && !mission.recordChange, "Invalid or duplicate offer record objective");
              mission.recordChange = SessionRecordChange{std::get<std::string>(a[1]),std::get<std::string>(a[2]),
                  std::get<std::string>(a[3]),std::get<std::string>(a[4])};
              return {};
          }},
         {"offer_financial",
          {ScriptKind::Integer, ScriptKind::Integer, ScriptKind::String},
          ScriptKind::Nil,
          [&](std::span<const ScriptValue> a) -> ScriptValue {
              auto &mission = lookupOffer(a[0]).mission;
              const auto number = std::get<std::int64_t>(a[1]);
              const auto &mode = std::get<std::string>(a[2]);
              require(mission.type == 3 && !mission.financialQuery && number >= INT32_MIN &&
                          number <= INT32_MAX && (mode == "Balance" || mode == "Loan"),
                      "Invalid or duplicate financial objective");
              mission.financialQuery = SessionFinancialQuery{static_cast<std::int32_t>(number),
                                                             mode == "Balance" ? FinancialQueryMode::Balance
                                                                               : FinancialQueryMode::Loan};
              return {};
          }},
         {"offer_financial_trace",
          {ScriptKind::Integer, ScriptKind::Integer, ScriptKind::String},
          ScriptKind::Nil,
          [&](std::span<const ScriptValue> a) -> ScriptValue {
              auto &mission = lookupOffer(a[0]).mission;
              const auto number = std::get<std::int64_t>(a[1]);
              require(mission.type == 3 && !mission.financialQuery && number >= INT32_MIN && number <= INT32_MAX,
                      "Invalid or duplicate financial trace objective");
              SessionFinancialQuery query{static_cast<std::int32_t>(number), FinancialQueryMode::TraceTransfer,
                                           std::get<std::string>(a[2])};
              query.validate();
              mission.financialQuery = std::move(query);
              return {};
          }},
         {"offer_contact",
          {ScriptKind::Integer, ScriptKind::Integer, ScriptKind::String, ScriptKind::String,
           ScriptKind::String},
          ScriptKind::Nil,
          [&](std::span<const ScriptValue> a) -> ScriptValue {
              auto &mission = lookupOffer(a[0]).mission;
              const auto maximum = std::get<std::int64_t>(a[1]);
              require(!mission.contactTerms && maximum >= INT32_MIN && maximum <= INT32_MAX, "Invalid or duplicate offer Contact terms");
              const auto answer = [&](const ScriptValue &value) -> std::optional<SessionText> {
                  return std::get<std::string>(value).empty() ? std::nullopt : std::optional(text(value));
              };
              mission.contactTerms = SessionMissionContact{static_cast<std::int32_t>(maximum),answer(a[2]),answer(a[3]),answer(a[4])};
              return {};
          }},
         {"offer_link",
          {ScriptKind::Integer, ScriptKind::String},
          ScriptKind::Nil,
          [&](std::span<const ScriptValue> a) -> ScriptValue {
              active();
              const auto id = integer(a[0], UINT32_MAX, false);
              const auto found =
                  std::ranges::find_if(board.offers, [&](const auto &offer) { return offer.mission.id == id; });
              require(found != board.offers.end() && found->mission.links.size() < 256, "Unknown offer or link limit");
              found->mission.links.push_back(std::get<std::string>(a[1]));
              return {};
          }},
         {"offer_text",
          {ScriptKind::Integer, ScriptKind::String, ScriptKind::String, ScriptKind::String},
          ScriptKind::Nil,
          [&](std::span<const ScriptValue> a) -> ScriptValue {
              auto &value = offerText(a);
              const auto &name = std::get<std::string>(a[2]);
              argument(value, name);
              value.arguments.emplace(name, std::get<std::string>(a[3]));
              return {};
          }},
         {"offer_integer",
          {ScriptKind::Integer, ScriptKind::String, ScriptKind::String, ScriptKind::Integer},
          ScriptKind::Nil,
          [&](std::span<const ScriptValue> a) -> ScriptValue {
              auto &value = offerText(a);
              const auto &name = std::get<std::string>(a[2]);
              argument(value, name);
              value.arguments.emplace(name, std::get<std::int64_t>(a[3]));
              return {};
          }},
         {"offer_reference",
          {ScriptKind::Integer, ScriptKind::String, ScriptKind::String, ScriptKind::String},
          ScriptKind::Nil,
          [&](std::span<const ScriptValue> a) -> ScriptValue {
              auto &value = offerText(a);
              const auto &name = std::get<std::string>(a[2]);
              argument(value, name);
              value.references.emplace(name, text(a[3]));
              return {};
          }}},
        cancellation);
    invoking = true;
    const std::array<ScriptValue, 2> arguments{std::int64_t(board.nextMissionId), std::int64_t(state.date)};
    instance->invoke("initialize", arguments, cancellation);
    invoking = false;
    stopped();
    require(declared, "Mission-board initializer omitted bank declaration");
    candidate.validate(content);
    stopped();
    HE_DEBUG(2, Debug::Component::Mission, "Mission board prepared candidate offers=%zu provider=%s",
             board.offers.size(), instance->provider().c_str());
    return candidate;
}
SessionState prepareMissionContributions(const ContentSet &content, const SessionState &state,
                                         ScriptCancellation cancellation) {
    if (content.registeredBehaviors().empty()) return state;
    require(state.missionBoard.has_value(), "Mission contributions require a prepared board");
    const auto requested = selectContributions(content, state, cancellation);
    if (requested.empty()) return state;

    auto candidate = state;
    auto &board = *candidate.missionBoard;
    for (const auto &entry : requested) {
        const auto &id = entry.id;
        const std::string behavior(entry.behavior);
        const auto offer = evaluateAuthoredOffer(content, behavior, state.date, cancellation);
        if (!offer) continue;
        require(board.offers.size() < 256 && board.nextMissionId <= UINT32_MAX,
                "Mission board is full or its ID space is exhausted");
        require(state.findHost(offer->target), "Invalid file mission target");
        SessionMission mission{};
        mission.id = static_cast<std::uint32_t>(board.nextMissionId++);
        mission.type = 1;
        mission.payment = offer->payment;
        mission.employer = {behavior, offer->employer, {}};
        mission.description = {behavior, offer->title, {}};
        mission.details = {behavior, offer->briefing, {{"contact", offer->contact}, {"target_file", offer->file}}};
        mission.contact = offer->contact;
        mission.target = offer->target;
        mission.data = offer->file;
        mission.displayFile = offer->file;
        mission.links = {offer->target};
        mission.definition = std::string(id);
        board.offers.push_back({std::move(mission), state.date, {behavior, offer->publicDetails, {}},
                               offer->visibleRank, offer->acceptRank});
    }
    return prepareMissionContactFacts(content, std::move(candidate), cancellation);
}

MissionBoardRule::MissionBoardRule(const ContentSet &content, ScriptCancellation cancellation)
    : _cancellation(std::move(cancellation)) {
    contract(content);
    _instance = content.activate(missionBoardTarget,
        {{"pay", {ScriptKind::Integer, ScriptKind::String}, ScriptKind::Nil,
          [this, &content](std::span<const ScriptValue> args) -> ScriptValue {
              require(_admitting && !_payment, "Mission payment requires one active admission");
              const auto amount = std::get<std::int64_t>(args[0]);
              require(amount >= INT32_MIN && amount <= INT32_MAX, "Mission payment is out of range");
              _payment = static_cast<std::int32_t>(amount);
              _paymentDescription = {std::string(missionBoardTarget), std::get<std::string>(args[1]), {}};
              (void)formatSessionText(content, "en", _paymentDescription);
              return {};
          }}}, _cancellation);
}
void MissionBoardRule::fail() noexcept {
    _failed = true;
    if (_instance) _instance->cancel();
}
bool MissionBoardRule::checkActive() {
    if (!_failed && _cancellation && _cancellation->load()) fail();
    return !_failed;
}
bool MissionBoardRule::visible(unsigned rank, std::int32_t minimum) {
    require(rank <= 65535 && minimum >= 0 && minimum <= 65535, "Invalid mission-board visibility input");
    require(checkActive(), "Mission-board rule is inactive");
    try {
        const std::array<ScriptValue, 2> args{std::int64_t(rank), std::int64_t(minimum)};
        const auto result = std::get<bool>(_instance->invoke("visible", args, _cancellation));
        require(checkActive(), "Mission-board rule was cancelled");
        return result;
    } catch (...) {
        fail();
        throw std::runtime_error("Mission-board visibility failed: " + _instance->provider());
    }
}
MissionAdmission MissionBoardRule::admit(unsigned rank, const SessionMissionOffer &offer) {
    require(rank <= 65535 && offer.acceptRating >= -1 && offer.acceptRating <= 65535,
            "Invalid mission-board admission input");
    require(checkActive(), "Mission-board rule is inactive");
    _payment.reset();
    _paymentDescription = {};
    try {
        _admitting = true;
        const auto &mission = offer.mission;
        const std::array<ScriptValue, 7> args{std::int64_t(rank), std::int64_t(offer.acceptRating),
            std::int64_t(mission.type), std::int64_t(mission.payment), std::int64_t(mission.paymentStatus), mission.contact,
            mission.traceHacker.value_or("")};
        const auto value = std::get<std::string>(_instance->invoke("admit", args, _cancellation));
        _admitting = false;
        const auto found = std::ranges::find(admissionOutcomes, value);
        require(found != admissionOutcomes.end() && checkActive(), "Invalid or cancelled mission admission");
        const auto outcome = static_cast<MissionAdmissionOutcome>(found - admissionOutcomes.begin());
        require(outcome == MissionAdmissionOutcome::Accepted || !_payment, "Rejected admission requested payment");
        HE_DEBUG(2, Debug::Component::Mission,
                 "Mission admission evaluated candidate id=%u provider=%s outcome=%s rank=%u acceptance=%d type=%u "
                 "payment=%d status=%d player-target=%u upfront-known=%u upfront=%d",
                 mission.id, _instance->provider().c_str(), value.c_str(), rank, offer.acceptRating, mission.type,
                 mission.payment, mission.paymentStatus, unsigned(mission.traceHacker == "PLAYER"),
                 unsigned(_payment.has_value()), _payment.value_or(0));
        return {outcome, std::exchange(_payment, {}), std::move(_paymentDescription)};
    } catch (...) {
        _admitting = false;
        _payment.reset();
        HE_DEBUG(1, Debug::Component::Mission, "Mission admission evaluation failed candidate id=%u provider=%s",
                 offer.mission.id, _instance->provider().c_str());
        fail();
        throw std::runtime_error("Mission-board admission failed: " + _instance->provider());
    }
}
void grantPlayerMissionAccess(SessionState &state, const SessionMission &mission) {
    for (const auto &address : mission.links) state.rememberLink(address);
    for (const auto &code : mission.codes) (void)state.rememberCode(code);
}

namespace {
struct AssignmentDeadline {
    std::uint32_t date;
    PackEvent event;
};

std::optional<AssignmentDeadline> prepareAssignmentDeadline(const ContentSet &content, const SessionState &state,
        const SessionMission &mission, const ScriptCancellation &cancellation) {
    if (!mission.definition) return std::nullopt;
    const auto definition = content.registeredBehaviors().find(*mission.definition);
    require(definition != content.registeredBehaviors().end(), "Missing mission definition during assignment");
    const auto selected = content.behavior(definition->second);

    using enum ScriptKind;
    constexpr std::string_view assignmentScheduling = "hacker-elite:missions.assignment-scheduling";
    const auto scheduler = content.behavior(assignmentScheduling);
    std::optional<AssignmentDeadline> deadline;
    invokeCheckedPackEffect(content, assignmentScheduling, "mission-assignment-scheduling-v1", {
        {"authored_deadline", {}, Integer, [&](auto) -> ScriptValue {
            if (!hasAuthoredDeadline(selected.declaration)) return std::int64_t(0);
            auto instance = content.activate(definition->second, {}, cancellation);
            const std::array<ScriptValue, 1> args{std::int64_t(state.date)};
            return instance->invoke("deadline", args, cancellation);
        }},
        {"queue_assignment_deadline", {String, Integer}, Nil, [&](auto args) -> ScriptValue {
            const auto identity = resolvePackBehavior(std::get<std::string>(args[0]), "hacker-elite", scheduler.provider);
            const auto date = std::get<std::int64_t>(args[1]);
            require(identity && state.worldSchedule && date > state.date && date <= UINT32_MAX,
                    "Assignment deadline requires an allowed event, prepared schedule and future date");
            require(!deadline && mission.id && std::ranges::none_of(state.worldSchedule->events, [&](const auto &queued) {
                return missionDeadlineAssignment(content, queued) == mission.id;
            }), "Authored assignment requires a unique deadline");
            PackEvent event{std::string(identity->owner), std::string(identity->name), std::to_string(mission.id), true};
            require(isAssignmentDeadlineEvent(content, event), "Event does not register an assignment expiry effect");
            validateStatelessEventPayload(content, statelessEventTarget(event.owner, event.name), event.payload, cancellation);
            deadline = AssignmentDeadline{static_cast<std::uint32_t>(date), std::move(event)};
            return {};
        }},
    }, cancellation);
    return deadline;
}
} // namespace

void assignMissionOffer(const ContentSet &content, SessionState &state, std::uint32_t id,
                        std::optional<std::int32_t> upfront, SessionText paymentDescription,
                        ScriptCancellation cancellation) {
    require(state.missionBoard.has_value(), "Mission assignment requires a board");
    auto &offers = state.missionBoard->offers;
    const auto found = std::ranges::find(offers,id,[](const auto &offer) { return offer.mission.id; });
    require(found != offers.end(), "Mission assignment requires an available offer");
    require(state.missions.size() < 256, "Assigned mission limit reached");
    auto mission = found->mission;
    auto deadline = prepareAssignmentDeadline(content, state, mission, cancellation);
    if (deadline)
        state.worldSchedule->insertPack(deadline->date, std::move(deadline->event));
    // Child rules validate the world, so the moved identity needs one owner
    // before invoking the balance rule.
    offers.erase(found);
    state.missions.push_back(mission);
    if (upfront)
        state = preparePlayerBalanceChange(content, state, *upfront, paymentDescription, std::move(cancellation));
    grantPlayerMissionAccess(state, mission);
}
struct SessionMissionAdmission::Data {
    const GameSession *session;
    const ContentSet *content;
    const MissionBoardRule *rule;
    std::uint64_t revision, access;
    std::uint32_t id;
    SessionState before, after;
    MissionAdmissionOutcome outcome;
};
SessionMissionAdmission::SessionMissionAdmission(std::unique_ptr<Data> data) : _data(std::move(data)) {}
SessionMissionAdmission::SessionMissionAdmission(SessionMissionAdmission &&) noexcept = default;
SessionMissionAdmission::~SessionMissionAdmission() = default;
const SessionState &SessionMissionAdmission::state() const {
    if (!_data) throw std::logic_error("Consumed mission admission");
    return _data->after;
}
std::string_view missionAdmissionName(MissionAdmissionOutcome value) {
    return admissionOutcomes.at(static_cast<std::size_t>(value));
}
MissionAdmissionOutcome SessionMissionAdmission::outcome() const {
    if (!_data) throw std::logic_error("Consumed mission admission");
    return _data->outcome;
}
SessionMissionAdmission GameSession::prepareMissionAdmission(std::uint32_t id, const ContentSet &content) {
    // Visibility and acceptance are different policies. Admission does not reuse
    // the viewing threshold or grant authority from the page's cached row.
    if (!_state || !_state->bootComplete || !_state->missionBoard || !_board || !_board->checkActive() ||
        !usesGameplay(content) || !_state->connected || _state->route.size() < 2 ||
        !_state->isInternalServices(_state->route.back()) || !permitsRemote(RemoteOperation::ListMissions)) {
        HE_DEBUG(1, Debug::Component::Mission, "Mission admission rejected id=%u reason=inactive-or-unauthorized", id);
        throw std::logic_error("Mission admission requires current Internal Services access");
    }
    _state->validate(content);
    auto before = *_state;
    const auto &offers = _state->missionBoard->offers;
    const auto found = std::ranges::find(offers, id, [](const auto &offer) { return offer.mission.id; });
    if (found == offers.end()) {
        HE_DEBUG(1, Debug::Component::Mission, "Mission admission rejected id=%u reason=offer-missing", id);
        throw std::invalid_argument("Mission offer is no longer available");
    }
    auto after = *_state;
    // Stored objectives do not supply their missing execution mechanisms.
    const char *unsupported = found->mission.data == "ALL" && found->mission.type != 2 && found->mission.type != 5 && found->mission.type != 10 &&
                              !found->mission.allFileTheft ? "all-files" :
                              found->mission.type == 20 ? "fine" : nullptr;
    auto result = unsupported
                      ? MissionAdmission{MissionAdmissionOutcome::Unsupported, {}, {}}
                      : _board->admit(_state->uplinkRating, *found);
    if (unsupported)
        HE_DEBUG(2, Debug::Component::Mission, "Mission admission evaluated candidate id=%u outcome=unsupported reason=%s", id, unsupported);
    if (result.outcome == MissionAdmissionOutcome::Accepted)
        assignMissionOffer(content,after,id,result.payment,std::move(result.paymentDescription),_board->cancellation());
    after.validate(content);
    return SessionMissionAdmission(std::make_unique<SessionMissionAdmission::Data>(SessionMissionAdmission::Data{
        this, &content, _board.get(), _revision, _accessEpoch, id,
        std::move(before), std::move(after), result.outcome}));
}
void GameSession::commitMissionAdmission(SessionMissionAdmission &admission) {
    if (!admission._data || admission._data->session != this || !_state || !_state->bootComplete ||
        admission._data->rule != _board.get() || !_board || !_board->checkActive() ||
        admission._data->revision != _revision || admission._data->access != _accessEpoch ||
        !usesGameplay(*admission._data->content) || !permitsRemote(RemoteOperation::ListMissions)) {
        HE_DEBUG(1, Debug::Component::Mission, "Mission admission publication rejected id=%u reason=stale-consumed-or-unauthorized",
                 admission._data ? admission._data->id : 0);
        throw std::logic_error("Mission admission is stale, consumed or unauthorized");
    }
    auto &data = *admission._data;
    if (!_state->sameWorld(data.before)) {
        HE_DEBUG(1, Debug::Component::Mission, "Mission admission publication rejected id=%u reason=world-changed", data.id);
        throw std::logic_error("World changed after mission admission preparation");
    }
    if (data.outcome == MissionAdmissionOutcome::Accepted) {
        using std::swap;
        static_assert(std::is_nothrow_swappable_v<SessionAccount> &&
                      std::is_nothrow_swappable_v<std::optional<SessionMissionBoard>>);
        _state->missions.swap(data.after.missions);
        _state->links.swap(data.after.links);
        _state->codes.swap(data.after.codes);
        swap(_state->account, data.after.account);
        _state->missionBoard.swap(data.after.missionBoard);
        swap(_state->randomSeed, data.after.randomSeed);
        for (std::size_t i = 0; i < _state->hosts.size(); ++i)
            _state->hosts[i].display = data.after.hosts[i].display;
    }
    HE_DEBUG(1, Debug::Component::Mission, "Mission admission published id=%u outcome=%s assigned=%zu offers=%zu balance-change=%lld",
             data.id, missionAdmissionName(data.outcome).data(), _state->missions.size(),
             _state->missionBoard->offers.size(), static_cast<long long>(_state->account.balance) - data.before.account.balance);
    admission._data.reset();
}
} // namespace HackerElite
