// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/mission_board.h"
#include "debug/log.h"
#include <algorithm>
#include <array>
#include <limits>

namespace HackerElite {
namespace {
void require(bool value, const char *reason) {
    if (!value) throw std::runtime_error(reason);
}
void contract(const ContentSet &content) {
    const auto selected = content.behavior(missionBoardTarget);
    require(selected.requirements.contains("mission-board-v1") && !selected.declaration.stateSchema &&
                selected.declaration.exports.size() == 2,
            "Mission board requires mission-board-v1 and stateless initialize/visible exports");
    for (const auto &[name, result] :
         std::array{std::pair{"initialize", ScriptKind::Nil}, std::pair{"visible", ScriptKind::Boolean}}) {
        const auto operation = selected.declaration.exports.find(name);
        require(operation != selected.declaration.exports.end() &&
                    operation->second.arguments == std::vector{ScriptKind::Integer, ScriptKind::Integer} &&
                    operation->second.result == result,
                "Invalid mission-board export signature");
    }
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
    const auto offerText = [&](std::span<const ScriptValue> a) -> SessionText & {
        active();
        const auto id = integer(a[0], UINT32_MAX, false);
        const auto found =
            std::ranges::find_if(board.offers, [&](const auto &offer) { return offer.mission.id == id; });
        require(found != board.offers.end(), "Unknown mission offer");
        const auto &field = std::get<std::string>(a[1]);
        if (field == "public-details") return found->publicDetails;
        if (field == "description") return found->mission.description;
        if (field == "employer") return found->mission.employer;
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
          {ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer,
           ScriptKind::Integer, ScriptKind::String, ScriptKind::String, ScriptKind::String, ScriptKind::String,
           ScriptKind::String, ScriptKind::String, ScriptKind::String, ScriptKind::String},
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
              auto details = text(a[10]);
              details.arguments = {{"target_file", display}, {"contact", contact}};
              const auto id = static_cast<std::uint32_t>(board.nextMissionId++);
              SessionMission mission{id,
                                     integer(a[3], 1, false),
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
MissionBoardRule::MissionBoardRule(const ContentSet &content, ScriptCancellation cancellation)
    : _cancellation(std::move(cancellation)) {
    contract(content);
    _instance = content.activate(missionBoardTarget, {}, _cancellation);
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
} // namespace HackerElite
