// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/mail_rule.h"
#include "engine/pack_rule.h"
#include "game/fine_failure.h"
#include "game/session_account.h"
#include <algorithm>
#include <array>
#include <nlohmann/json.hpp>
#include <set>

namespace HackerElite {
namespace {
constexpr std::array fileOutcomes{"unmatched", "missing-file", "encrypted-file",
                                  "completed", "rejected",     "unsupported"};
constexpr std::array deletionOutcomes{"unmatched", "file-present", "completed", "rejected", "unsupported", "awaiting-news"};
constexpr std::array recordOutcomes{"unmatched", "unchanged", "completed", "rejected", "unsupported"};
void require(bool ok) {
    if (!ok) throw std::runtime_error("Invalid mail rule contract, input or candidate");
}
void text(std::string_view value, std::size_t maximum) {
    require(value.size() <= maximum && value.find('\0') == value.npos);
    (void)nlohmann::json(value).dump();
}
const std::string &string(const ScriptValue &value) { return std::get<std::string>(value); }
std::int64_t integer(const ScriptValue &value) { return std::get<std::int64_t>(value); }
std::int32_t signed32(const ScriptValue &value) {
    const auto n = integer(value);
    require(n >= INT32_MIN && n <= INT32_MAX);
    return static_cast<std::int32_t>(n);
}
std::uint32_t rank(const ScriptValue &value) {
    const auto n = integer(value);
    require(n >= 0 && n <= 65535);
    return static_cast<std::uint32_t>(n);
}
void ratings(const MailRatings &value) {
    require(value.uplink <= 65535 && value.neuromancer <= 65535 && value.credit <= 65535);
}
void validateReference(const SessionText &value, const ContentSet &content) {
    text(value.behavior, 255);
    text(value.key, 255);
    require(!value.behavior.empty() && !value.key.empty() && value.references.empty());
    (void)formatSessionText(content, "en", value);
}
bool isAllFileClaim(const SessionMission &mission) {
    return (mission.type == 1 || mission.type == 2) && mission.data == "ALL";
}
} // namespace
MailRule::MailRule(const ContentSet &content, ScriptCancellation cancellation)
    : _content(&content), _cancellation(std::move(cancellation)) {
    const auto selected = content.behavior(mailRuleTarget);
    const std::map<std::string, std::pair<std::vector<ScriptKind>, ScriptKind>, std::less<>> exports{
        {"initialize", {{ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer}, ScriptKind::Nil}},
        {"route", {{ScriptKind::String, ScriptKind::String}, ScriptKind::String}},
        {"process", {{ScriptKind::String}, ScriptKind::String}},
        {"targetable", {{ScriptKind::String}, ScriptKind::String}}};
    const bool selectsFineFollowup = selected.requirements.contains("world-mail-v21");
    _explicitFileConsequences = selectsFineFollowup || selected.requirements.contains("world-mail-v20");
    _campaignAssignments = _explicitFileConsequences || selected.requirements.contains("world-mail-v19");
    const bool personRouting = _campaignAssignments || selected.requirements.contains("world-mail-v18");
    _frameUsers = personRouting || selected.requirements.contains("world-mail-v17");
    _removeUsers = _frameUsers || selected.requirements.contains("world-mail-v16");
    _removeComputers = _removeUsers || selected.requirements.contains("world-mail-v15");
    _traceUsers = _removeComputers || selected.requirements.contains("world-mail-v14");
    const bool accountChange = _traceUsers || selected.requirements.contains("world-mail-v13");
    const bool allTheft = accountChange || selected.requirements.contains("world-mail-v12");
    _fineAbandonment = allTheft || selected.requirements.contains("world-mail-v11");
    const bool fineConfirmation = _fineAbandonment || selected.requirements.contains("world-mail-v10");
    _gatewayEscape = fineConfirmation || selected.requirements.contains("world-mail-v9");
    require((_gatewayEscape || selected.requirements.contains("world-mail-v8")) && !selected.declaration.stateSchema &&
            selected.declaration.exports.size() == exports.size());
    for (const auto &[name, expected] : exports) {
        const auto found = selected.declaration.exports.find(name);
        require(found != selected.declaration.exports.end() && found->second.arguments == expected.first &&
                found->second.result == expected.second);
    }
    _files = std::make_unique<FileMissionRule>(content, _cancellation);
    _deletions = std::make_unique<FileDeleteMissionRule>(content, _cancellation);
    std::vector<ScriptHostFunction> hosts;
    hosts.push_back({"mailbox_count", {}, ScriptKind::Integer, [this](std::span<const ScriptValue>) -> ScriptValue {
        require(_phase == Phase::Route);
        return std::int64_t(_mailboxes.size());
    }});
    hosts.push_back({"mailbox_name", {ScriptKind::Integer}, ScriptKind::String,
        [this](std::span<const ScriptValue> a) -> ScriptValue {
            require(_phase == Phase::Route);
            const auto index = integer(a[0]);
            require(index >= 0 && std::uint64_t(index) < _mailboxes.size());
            return _mailboxes[index];
        }});
    if (personRouting)
        hosts.push_back({"person_recipient_known", {}, ScriptKind::Boolean, [this](auto) -> ScriptValue {
            require(_phase == Phase::Route);
            return _knownPerson;
        }});
    const auto read = [&](std::string name, ScriptKind kind, auto getter) {
        hosts.push_back({std::move(name), {}, kind, [this, getter](std::span<const ScriptValue>) -> ScriptValue {
                             active();
                             return getter();
                         }});
    };
    read("agent", ScriptKind::String, [this] { return _input->agent; });
    read("sender", ScriptKind::String, [this] { return _input->submission.sender; });
    read("mailbox", ScriptKind::String, [this] { return _input->submission.mailbox; });
    read("body", ScriptKind::String, [this] { return _input->submission.draft.body; });
    read("analysis", ScriptKind::Boolean, [this] { return _input->connectionAnalysis; });
    read("mission_count", ScriptKind::Integer, [this] { return std::int64_t(_remaining.size()); });
    read("balance", ScriptKind::Integer, [this] { return std::int64_t(_pending->balance); });
    if (_campaignAssignments) {
        hosts.push_back({"campaign_assignment", {ScriptKind::Integer}, ScriptKind::Nil, [this](auto args) -> ScriptValue {
            const auto &value = mission(args[0]).mission;
            require(_event == MailEvent::Recipient && value.specialMission && value.contact == _input->submission.mailbox);
            if (!_input->campaignAssignment) return {};
            try {
                validateReplies();
                const auto result = _input->campaignAssignment(*_pending, value);
                _pending->balance = result.balance;
                _pending->ratings = result.ratings;
                _messageCount = result.messageCount;
                _logCount = result.logCount;
                if (result.removed) _remaining.erase(_remaining.begin() + integer(args[0]));
                return {};
            } catch (const ScriptError &error) { _nestedFailure = error.reason; throw; }
            catch (...) { _nestedFailure = ScriptFailure::Runtime; throw; }
        }});
    }
    const auto newsResult = [&](std::string name, std::uint32_t kind, auto evaluate) {
        hosts.push_back({std::move(name), {ScriptKind::Integer}, ScriptKind::String,
            [this, kind, evaluate](std::span<const ScriptValue> a) -> ScriptValue {
                const auto &facts = mission(a[0]);
                require(_event == MailEvent::Recipient && facts.mission.type == kind);
                if ((kind == 8 && !facts.targetKnown) || !_input->news) return std::string("unsupported");
                if (const auto found = _newsResults.find(facts.mission.id); found != _newsResults.end())
                    return std::string(missionNewsOutcomeNames[static_cast<unsigned>(found->second)]);
                try {
                    const auto outcome = evaluate(*_content, facts.mission, *_input->news, _cancellation);
                    _newsResults.emplace(facts.mission.id, outcome);
                    return std::string(missionNewsOutcomeNames[static_cast<unsigned>(outcome)]);
                } catch (const ScriptError &error) { _nestedFailure = error.reason; throw; }
                catch (...) { _nestedFailure = ScriptFailure::Runtime; throw; }
            }});
    };
    if (_frameUsers) newsResult("frame_user_result", 5,
        [](const ContentSet &content, const SessionMission &value, std::span<const MissionNews> news, ScriptCancellation token) {
            if (!value.frameUserCrime) return MissionNewsOutcome::Unsupported;
            return evaluateFrameUserMission(content, value.data, *value.frameUserCrime, value.target, news, token);
        });
    if (_removeUsers) newsResult("remove_user_result", 10,
        [](const ContentSet &content, const SessionMission &value, std::span<const MissionNews> news, ScriptCancellation token) {
            return evaluateRemoveUserMission(content, value.data, news, token);
        });
    if (_removeComputers) {
        newsResult("remove_computer_result", 8,
            [](const ContentSet &content, const SessionMission &value, std::span<const MissionNews> news, ScriptCancellation token) {
                return evaluateRemoveComputerMission(content, value.data, news, token);
            });
        hosts.push_back({"record_destruction", {ScriptKind::Integer}, ScriptKind::Nil,
            [this](std::span<const ScriptValue> a) -> ScriptValue {
                const auto &value = mission(a[0]).mission;
                const auto result = _newsResults.find(value.id);
                const bool accepted = result != _newsResults.end() &&
                    ((value.type == 8 && result->second == MissionNewsOutcome::Completed) ||
                     (_frameUsers && value.type == 5 && result->second == MissionNewsOutcome::CompletedDestruction &&
                      _livesRuined.contains(value.id)));
                require(_event == MailEvent::Recipient && _input->submission.sender == "PLAYER" && accepted &&
                    _input->recordDestruction &&
                    _destructions.insert(value.id).second);
                try { _input->recordDestruction(*_pending, value); }
                catch (const ScriptError &error) { _nestedFailure = error.reason; throw; }
                catch (...) { _nestedFailure = ScriptFailure::Runtime; throw; }
                return {};
            }});
    }
    const auto lifeRuined = [&](std::string name, std::uint32_t kind) {
        hosts.push_back({std::move(name), {ScriptKind::Integer}, ScriptKind::Nil,
            [this, kind](std::span<const ScriptValue> a) -> ScriptValue {
                const auto &value = mission(a[0]).mission;
                const auto news = _newsResults.find(value.id);
                const auto accepted = kind == 6 ? _traceAccepted.contains(value.id)
                    : news != _newsResults.end() && (news->second == MissionNewsOutcome::Completed ||
                       (_frameUsers && value.type == 5 && news->second == MissionNewsOutcome::CompletedDestruction));
                require(_event == MailEvent::Recipient && (value.type == kind ||
                        (_frameUsers && kind == 10 && value.type == 5)) &&
                    _input->submission.sender == "PLAYER" && accepted &&
                    _input->recordLifeRuined && _livesRuined.insert(value.id).second);
                try { _input->recordLifeRuined(*_pending, value); }
                catch (const ScriptError &error) { _nestedFailure = error.reason; throw; }
                catch (...) { _nestedFailure = ScriptFailure::Runtime; throw; }
                return {};
            }});
    };
    if (_removeUsers) lifeRuined("record_life_ruined", 10);
    if (_traceUsers) {
        hosts.push_back({"trace_user_result", {ScriptKind::Integer}, ScriptKind::String,
            [this](std::span<const ScriptValue> a) -> ScriptValue {
                const auto &value = mission(a[0]).mission;
                require(_event == MailEvent::Recipient && value.type == 6);
                if (!value.traceHacker) return std::string("unsupported");
                try {
                    const auto outcome = evaluateTraceUserMission(*_content, *value.traceHacker,
                        value.traceReceiver, _input->submission.draft.body, _cancellation);
                    if (outcome == TraceUserMissionOutcome::Completed) _traceAccepted.insert(value.id);
                    constexpr std::array outcomes{"completed", "receiver-only", "not-responsible", "unsupported"};
                    return std::string(outcomes[static_cast<unsigned>(outcome)]);
                } catch (const ScriptError &error) { _nestedFailure = error.reason; throw; }
                catch (...) { _nestedFailure = ScriptFailure::Runtime; throw; }
            }});
        lifeRuined("identify_hacker", 6);
        hosts.push_back({"trace_consequence", {ScriptKind::Integer}, ScriptKind::Nil,
            [this](std::span<const ScriptValue> a) -> ScriptValue {
                const auto &value = mission(a[0]).mission;
                require(_event == MailEvent::Recipient && value.type == 6 &&
                    _livesRuined.contains(value.id) && _input->traceConsequence &&
                    _traceConsequences.insert(value.id).second);
                try { _pending->balance = _input->traceConsequence(*_pending, value); }
                catch (const ScriptError &error) { _nestedFailure = error.reason; throw; }
                catch (...) { _nestedFailure = ScriptFailure::Runtime; throw; }
                return {};
            }});
    }
    if (accountChange) {
        hosts.push_back({"account_change_result", {ScriptKind::Integer}, ScriptKind::String,
            [this](std::span<const ScriptValue> a) -> ScriptValue {
                const auto &facts = mission(a[0]);
                require(_event == MailEvent::Recipient && facts.mission.type == 7);
                if (!facts.mission.accountChange) return std::string("unsupported");
                require(bool(facts.accountChangeSource));
                const auto &objective = *facts.mission.accountChange;
                try {
                    const auto source = facts.accountChangeSource(objective.source);
                    const auto destination = facts.accountChangeSource(objective.destination);
                    constexpr std::array outcomes{"completed", "not-transferred", "incorrect-amount", "unsupported"};
                    return std::string(outcomes[static_cast<unsigned>(evaluateAccountChangeMission(
                        *_content, objective, source, destination, _cancellation))]);
                } catch (const ScriptError &error) { _nestedFailure = error.reason; throw; }
                catch (...) { _nestedFailure = ScriptFailure::Runtime; throw; }
            }});
        hosts.push_back({"transfer_consequence", {ScriptKind::Integer}, ScriptKind::Nil,
            [this](std::span<const ScriptValue> a) -> ScriptValue {
                const auto &value = mission(a[0]).mission;
                require(_event == MailEvent::Recipient && value.type == 7 && value.accountChange &&
                    _input->completion && _transferConsequences.emplace(value.id).second);
                try { _pending->balance = _input->completion(*_pending, value, MailCompletionEffect::Consequence); }
                catch (const ScriptError &error) { _nestedFailure = error.reason; throw; }
                catch (...) { _nestedFailure = ScriptFailure::Runtime; throw; }
                return {};
            }});
    }
    if (allTheft) {
        hosts.push_back({"all_theft", {ScriptKind::Integer}, ScriptKind::Boolean,
            [this](std::span<const ScriptValue> a) -> ScriptValue {
                const auto &value = mission(a[0]).mission;
                require(_event == MailEvent::Recipient);
                return value.type == 1 && value.data == "ALL";
            }});
        hosts.push_back({"theft_result", {ScriptKind::Integer}, ScriptKind::String,
            [this](std::span<const ScriptValue> a) -> ScriptValue {
                const auto &facts = mission(a[0]);
                require(_event == MailEvent::Recipient && facts.mission.type == 1 && facts.mission.data == "ALL");
                if (!facts.mission.allFileTheft) return std::string("unsupported");
                require(bool(facts.theftSource));
                const auto found = _theftResults.find(facts.mission.id);
                if (found != _theftResults.end()) return std::string(allFileTheftOutcomeName(found->second.outcome));
                try {
                    const auto result = evaluateAllFileTheft(*_content, facts.theftSource(), _cancellation);
                    _theftResults.emplace(facts.mission.id, result);
                    return std::string(allFileTheftOutcomeName(result.outcome));
                } catch (const ScriptError &error) { _nestedFailure = error.reason; throw; }
                catch (...) { _nestedFailure = ScriptFailure::Runtime; throw; }
            }});
        hosts.push_back({"theft_payment", {ScriptKind::Integer}, ScriptKind::Integer,
            [this](std::span<const ScriptValue> a) -> ScriptValue {
                const auto &facts = mission(a[0]);
                require(_event == MailEvent::Recipient);
                const auto found = _theftResults.find(facts.mission.id);
                require(found != _theftResults.end() && found->second.outcome == AllFileTheftOutcome::Partial && found->second.payment);
                return std::int64_t(*found->second.payment);
            }});
    }
    hosts.push_back({"mission",
                     {ScriptKind::Integer, ScriptKind::String},
                     ScriptKind::Integer,
                     [this](std::span<const ScriptValue> a) -> ScriptValue {
                         const auto &m = mission(a[0]);
                         const auto &key = string(a[1]);
                         if (key == "type") return std::int64_t(m.mission.type);
                         if (key == "difficulty") return std::int64_t(m.mission.difficulty);
                         if (key == "payment") return std::int64_t(m.mission.payment);
                         if (key == "payment_status") return std::int64_t(m.mission.paymentStatus);
                         throw std::runtime_error("Unknown mail mission field");
                     }});
    hosts.push_back(
        {"contact", {ScriptKind::Integer}, ScriptKind::String, [this](std::span<const ScriptValue> a) -> ScriptValue {
             return mission(a[0]).mission.contact;
         }});
    hosts.push_back({"has_claim",
                     {ScriptKind::Integer},
                     ScriptKind::Boolean,
                     [this](std::span<const ScriptValue> a) -> ScriptValue {
                         const auto id = mission(a[0]).mission.id;
                         return std::ranges::any_of(_input->submission.draft.claims,
                                                    [&](const auto &c) { return c.mission == id; });
                     }});
    if (_explicitFileConsequences) {
        hosts.push_back({"all_file_claim", {ScriptKind::Integer}, ScriptKind::Boolean,
            [this](auto args) -> ScriptValue {
                const auto &value = mission(args[0]).mission;
                require(_event == MailEvent::Recipient);
                return !value.definition && isAllFileClaim(value);
            }});
        hosts.push_back({"file_consequence", {ScriptKind::Integer}, ScriptKind::Nil,
            [this](auto args) -> ScriptValue {
                const auto &value = mission(args[0]).mission;
                const auto theft = _theftResults.find(value.id);
                const auto accepted = theft != _theftResults.end() &&
                    (theft->second.outcome == AllFileTheftOutcome::Completed ||
                     theft->second.outcome == AllFileTheftOutcome::Partial);
                require(_event == MailEvent::Recipient && _input->submission.sender == "PLAYER" &&
                        value.contact == _input->submission.mailbox && !value.definition &&
                        isAllFileClaim(value) && (accepted || _completedAllDeletions.contains(value.id)) &&
                        std::ranges::find(_input->submission.draft.claims, value.id, &MissionClaim::mission) !=
                            _input->submission.draft.claims.end() &&
                        _input->completion && _fileConsequences.insert(value.id).second);
                return {};
            }});
    }
    hosts.push_back(
        {"file_result",
         {ScriptKind::Integer},
         ScriptKind::String,
         [this](std::span<const ScriptValue> a) -> ScriptValue {
             const auto &facts = mission(a[0]);
             const auto &m = facts.mission;
             const auto &claims = _input->submission.draft.claims;
             const auto found = std::ranges::find(claims, m.id, &MissionClaim::mission);
             require(found != claims.end());
             if (m.definition) {
                 try {
                     auto result = _contributionClaims.find(m.id);
                     if (result == _contributionClaims.end()) {
                         const auto evaluated = evaluateMissionContribution(*_content, m, _input->submission, _cancellation);
                         if (evaluated.ruleState) _pending->contributionStates.emplace_back(m.id, *evaluated.ruleState);
                         result = _contributionClaims.emplace(m.id, evaluated).first;
                     }
                     if (result->second.claim == ContributionClaim::Complete) return std::string("completed");
                     if (result->second.claim == ContributionClaim::Incomplete && !result->second.ruleState)
                         return std::string("missing-file");
                     return std::string("unmatched");
                 } catch (const ScriptError &error) {
                     _nestedFailure = error.reason;
                     throw;
                 } catch (...) {
                     _nestedFailure = ScriptFailure::Runtime;
                     throw;
                 }
             }
             if (m.type == 1)
                 return std::string(fileOutcomes[static_cast<unsigned>(
                     _files->evaluate(m, _input->submission.draft, *found))]);
             if (m.type == 2) {
                 const auto outcome = _deletions->evaluate(m, _input->submission.draft, *found, {
                     facts.targetKnown,
                     _input->news ? std::optional(std::span<const MissionNews>(*_input->news)) : std::nullopt,
                     [&]() -> std::optional<bool> {
                         if (!_input->filePresence) return std::nullopt;
                         return _input->filePresence(m.target, m.data);
                     },
                 });
                 if (_explicitFileConsequences && isAllFileClaim(m) && outcome == FileDeleteMissionOutcome::Completed)
                     _completedAllDeletions.insert(m.id);
                 return std::string(deletionOutcomes[static_cast<unsigned>(outcome)]);
             }
             return std::string("unsupported");
         }});
    hosts.push_back({"encryption", {}, ScriptKind::Integer, [this](std::span<const ScriptValue>) -> ScriptValue {
                         active();
                         const auto &file = _input->submission.draft.attachment;
                         require(file.has_value());
                         return std::int64_t(file->encrypted);
                     }});
    hosts.push_back({"record_result", {ScriptKind::Integer}, ScriptKind::String,
        [this](std::span<const ScriptValue> a) -> ScriptValue {
            const auto &m = mission(a[0]).mission;
            const auto &draft = _input->submission.draft;
            const auto claim = std::ranges::find(draft.claims, m.id, &MissionClaim::mission);
            require(claim != draft.claims.end());
            std::optional<RecordBank> bank;
            const auto found = _input->recordBanks.find(m.target);
            if (found != _input->recordBanks.end()) bank = found->second;
            return std::string(recordOutcomes[static_cast<unsigned>(
                evaluateRecordChange(*_content, m, draft, *claim, bank, _cancellation))]);
        }});
    hosts.push_back(
        {"financial_result",
         {ScriptKind::Integer},
         ScriptKind::String,
         [this](std::span<const ScriptValue> a) -> ScriptValue {
             const auto &facts = mission(a[0]);
             const auto &draft = _input->submission.draft;
             const auto claim = std::ranges::find(draft.claims, facts.mission.id, &MissionClaim::mission);
             require(claim != draft.claims.end());
             constexpr std::array outcomes{"unmatched", "inaccurate", "completed", "rejected", "unsupported", "not-responsible"};
             return std::string(outcomes[static_cast<unsigned>(evaluateFinancialMission(
                 *_content, facts.mission, draft, *claim, _input->financialAccount, _cancellation))]);
         }});
    hosts.push_back(
        {"rating", {ScriptKind::String}, ScriptKind::Integer, [this](std::span<const ScriptValue> a) -> ScriptValue {
             active();
             const auto &r = _pending->ratings;
             const auto &key = string(a[0]);
             if (key == "uplink_score") return std::int64_t(r.uplinkScore);
             if (key == "neuromancer_score") return std::int64_t(r.neuromancerScore);
             if (key == "uplink") return std::int64_t(r.uplink);
             if (key == "neuromancer") return std::int64_t(r.neuromancer);
             if (key == "credit") return std::int64_t(r.credit);
             throw std::runtime_error("Unknown mail rating field");
         }});
    if (fineConfirmation) {
        hosts.push_back({"claim_description", {ScriptKind::Integer}, ScriptKind::String,
            [this](std::span<const ScriptValue> a) -> ScriptValue {
                const auto id = mission(a[0]).mission.id;
                const auto &claims = _input->submission.draft.claims;
                const auto found = std::ranges::find(claims, id, &MissionClaim::mission);
                require(found != claims.end()); return found->description;
            }});
        hosts.push_back({"contains", {ScriptKind::String, ScriptKind::String}, ScriptKind::Boolean,
            [this](std::span<const ScriptValue> a) -> ScriptValue {
                active(); text(string(a[0]), 32768); text(string(a[1]), 32768);
                return string(a[0]).find(string(a[1])) != std::string::npos;
            }});
        hosts.push_back({"fine_result", {ScriptKind::Integer}, ScriptKind::String,
            [this](std::span<const ScriptValue> a) -> ScriptValue {
                const auto &facts = mission(a[0]);
                require(_event == MailEvent::Recipient && facts.mission.type == 20 && facts.mission.fine && facts.fineSource);
                constexpr std::array outcomes{"paid", "unpaid", "unsupported"};
                try {
                    return std::string(outcomes[static_cast<unsigned>(evaluateFinePayment(
                        *_content, *facts.mission.fine, facts.fineSource(), _cancellation))]);
                } catch (const ScriptError &error) { _nestedFailure = error.reason; throw; }
            }});
        hosts.push_back({"fine_offence", {ScriptKind::Integer}, ScriptKind::String,
            [this](std::span<const ScriptValue> a) -> ScriptValue {
                const auto &value = mission(a[0]).mission;
                require(_event == MailEvent::Recipient && value.type == 20 && value.fine);
                return formatSessionText(*_content, "en", value.fine->offence);
            }});
    }
    if (_fineAbandonment) {
        using enum ScriptKind;
        const auto refuseFine = [this](const ScriptValue &index, std::string_view rule) -> ScriptValue {
            const auto &value = mission(index).mission;
            require(_event == MailEvent::Abandon && value.type == 20 && value.fine &&
                    _input->refuseFine && !_fineFailureRequested);
            try { _input->refuseFine(value.fine->amount, rule); }
            catch (const ScriptError &error) { _nestedFailure = error.reason; throw; }
            _fineFailureRequested = true;
            return {};
        };
        if (selectsFineFollowup) {
            hosts.push_back({"select_fine_followup", {Integer, String}, Nil,
                [provider = selected.provider, refuseFine](auto args) -> ScriptValue {
                    const auto owner = mailRuleTarget.substr(0, mailRuleTarget.find(':'));
                    const auto target = requirePackBehavior(string(args[1]), owner, provider,
                                                            "Unavailable fine follow-up provider");
                    return refuseFine(args[0], target);
                }});
        } else {
            hosts.push_back({"refuse_fine", {Integer}, Nil, [refuseFine](auto args) {
                return refuseFine(args[0], fineFailureTarget);
            }});
        }
    }
    if (_gatewayEscape)
        hosts.push_back({"rating_delta", {ScriptKind::String}, ScriptKind::Integer,
                         [this](std::span<const ScriptValue> a) -> ScriptValue {
                             active();
                             require(_event == MailEvent::GatewayEscape && _input->ratingDelta);
                             const auto &key = string(a[0]);
                             if (key == "uplink") return std::int64_t(_input->ratingDelta->uplink);
                             if (key == "neuromancer") return std::int64_t(_input->ratingDelta->neuromancer);
                             throw std::runtime_error("Unknown mail rating delta");
                         }});
    hosts.push_back({"ratings", std::vector(5, ScriptKind::Integer), ScriptKind::Nil,
                     [this](std::span<const ScriptValue> a) -> ScriptValue {
                         require(_pending && (_phase == Phase::Initialize || _phase == Phase::Process));
                         require(_phase != Phase::Initialize || !_initialized);
                         _pending->ratings = {signed32(a[0]), signed32(a[1]), rank(a[2]), rank(a[3]), rank(a[4])};
                         _initialized = true;
                         return {};
                     }});
    hosts.push_back({"pay",
                     {ScriptKind::Integer, ScriptKind::String},
                     ScriptKind::Nil,
                     [this](std::span<const ScriptValue> a) -> ScriptValue {
                         active();
                         require(_event != MailEvent::GatewayEscape && _input->changeBalance &&
                                 _logCount < SessionAccountLogBank::maxSlots);
                         const auto amount = signed32(a[0]);
                         SessionText description{std::string(mailRuleTarget), string(a[1]), {}};
                         validateReference(description, *_content);
                         try {
                             _pending->balance = _input->changeBalance(_pending->balance, amount, description);
                         } catch (const ScriptError &error) { _nestedFailure = error.reason; throw; }
                         catch (...) { _nestedFailure = ScriptFailure::Runtime; throw; }
                         _pending->logs.push_back(std::move(description));
                         ++_logCount;
                         return {};
                     }});
    auto replies = mailReplyHosts({_content, std::string(mailRuleTarget), [this] { active(); },
        [this]() -> std::vector<MailResponse> & { return _pending->responses; },
        [this] { return _messageCount; }});
    for (auto &binding : replies) hosts.push_back(std::move(binding));
    hosts.push_back({"employer",
                     {ScriptKind::Integer, ScriptKind::String, ScriptKind::String},
                     ScriptKind::Nil,
                     [this](std::span<const ScriptValue> a) -> ScriptValue {
                         const auto &m = mission(a[0]);
                         auto &target = messageText(string(a[1]));
                         const auto &name = string(a[2]);
                         require(mailReplyArgument(name) && target.references.size() + target.arguments.size() < 32 &&
                                 !target.arguments.contains(name));
                         validateReference(m.mission.employer, *_content);
                         require(target.references.emplace(name, m.mission.employer).second);
                         return {};
                     }});
    hosts.push_back(
        {"hide_links", {ScriptKind::Integer}, ScriptKind::Nil, [this](std::span<const ScriptValue> a) -> ScriptValue {
             require(_event == MailEvent::Recipient);
             for (const auto &address : mission(a[0]).targetableLinks)
                 if (std::ranges::find(_pending->hidden, address) == _pending->hidden.end()) {
                     require(_pending->hidden.size() < 256);
                     _pending->hidden.push_back(address);
                 }
             return {};
         }});
    hosts.push_back(
        {"complete", {ScriptKind::Integer}, ScriptKind::Nil, [this](std::span<const ScriptValue> a) -> ScriptValue {
             require(_event == MailEvent::Recipient);
             const auto &value = mission(a[0]).mission;
             const auto id = value.id;
             const auto kind = value.type;
             require(!_traceUsers || kind != 6 || _livesRuined.contains(id));
             require(kind != 10 || (_removeUsers && _livesRuined.contains(id)));
             if (kind == 5) {
                 const auto result = _newsResults.find(id);
                 require(_frameUsers && _livesRuined.contains(id) && result != _newsResults.end() &&
                     (_destructions.contains(id) == (result->second == MissionNewsOutcome::CompletedDestruction)));
             }
             if (_removeComputers && mission(a[0]).mission.type == 8) {
                 const auto result = _newsResults.find(id);
                 require(result != _newsResults.end() &&
                     (result->second == RemoveComputerMissionOutcome::Partial ||
                      (result->second == RemoveComputerMissionOutcome::Completed && _destructions.contains(id))));
             }
             _pending->completed.push_back(id);
             if (_input->completion && kind != 7 && (!_traceUsers || kind != 6)) {
                 const bool consequence = _explicitFileConsequences ? _fileConsequences.contains(id) : isAllFileClaim(value);
                 const auto effect = consequence ? MailCompletionEffect::Consequence : MailCompletionEffect::Settlement;
                 try { _pending->balance = _input->completion(*_pending, value, effect); }
                 catch (const ScriptError &error) { _nestedFailure = error.reason; throw; }
                 catch (...) { _nestedFailure = ScriptFailure::Runtime; throw; }
             }
             _remaining.erase(_remaining.begin() + integer(a[0]));
             return {};
         }});
    hosts.push_back({"employer_name", {ScriptKind::Integer}, ScriptKind::String,
                     [this](std::span<const ScriptValue> a) -> ScriptValue {
                         return mission(a[0]).employerName;
                     }});
    hosts.push_back({"failure", {ScriptKind::Integer}, ScriptKind::Nil,
                     [this](std::span<const ScriptValue> a) -> ScriptValue {
                         require(_event == MailEvent::Abandon);
                         const auto id = mission(a[0]).mission.id;
                         _pending->failed.push_back(id);
                         _remaining.erase(_remaining.begin() + integer(a[0]));
                         return {};
                     }});
    hosts.push_back({"mission_description", {ScriptKind::Integer, ScriptKind::String, ScriptKind::String},
                     ScriptKind::Nil, [this](std::span<const ScriptValue> a) -> ScriptValue {
                         const auto &value = mission(a[0]).mission.description;
                         auto &target = messageText(string(a[1]));
                         const auto &name = string(a[2]);
                         require(mailReplyArgument(name) && target.references.size() + target.arguments.size() < 32 &&
                                 !target.arguments.contains(name));
                         validateReference(value, *_content);
                         require(target.references.emplace(name, value).second);
                         return {};
                     }});
    _instance = content.activate(mailRuleTarget, std::move(hosts), _cancellation);
}
void MailRule::active() const { require(_phase == Phase::Process && _input && _pending); }
const MailMission &MailRule::mission(const ScriptValue &index) const {
    active();
    const auto i = integer(index);
    require(i >= 0 && std::uint64_t(i) < _remaining.size());
    return _input->missions[_remaining[static_cast<std::size_t>(i)]];
}
MailText &MailRule::messageText(std::string_view slot) {
    active();
    require(!_pending->responses.empty());
    return mailTextField(_pending->responses.back(), slot);
}
void MailRule::validateReplies() const {
    for (const auto &response : _pending->responses)
        for (const auto *value : {&response.from, &response.subject, &response.body})
            (void)formatMailText(*_content, "en", *value);
}
void MailRule::idle() noexcept {
    _phase = Phase::Idle;
    _input = nullptr;
    _pending.reset();
    _remaining.clear();
    _theftResults.clear();
    _mailboxes.clear();
    _knownPerson = false;
    _initialized = false;
    _nestedFailure.reset();
    _fineFailureRequested = false;
    _transferConsequences.clear();
    _fileConsequences.clear();
    _completedAllDeletions.clear();
    _traceAccepted.clear();
    _livesRuined.clear();
    _traceConsequences.clear();
    _newsResults.clear();
    _contributionClaims.clear();
    _destructions.clear();
}
void MailRule::fail() noexcept {
    _failed = true;
    idle();
    _files.reset();
    _deletions.reset();
    if (_instance) _instance->cancel();
}
bool MailRule::checkActive() {
    if (!_failed && _cancellation && _cancellation->load()) fail();
    return !_failed;
}
MailRatings MailRule::initialize(std::uint32_t uplink, std::uint32_t neuromancer, std::uint32_t credit) {
    require(_phase == Phase::Idle && uplink <= 65535 && neuromancer <= 65535 && credit <= 65535);
    if (!checkActive()) throw std::runtime_error("Mail rule is inactive");
    _phase = Phase::Initialize;
    _pending = MailEvaluation{};
    try {
        const std::array<ScriptValue, 3> args{std::int64_t(uplink), std::int64_t(neuromancer), std::int64_t(credit)};
        (void)_instance->invoke("initialize", args, _cancellation);
        require(_initialized && checkActive());
        const auto result = _pending->ratings;
        idle();
        return result;
    } catch (...) {
        fail();
        throw std::runtime_error("Mail initialization failed: " + _instance->provider());
    }
}
std::string MailRule::route(std::string_view recipient, std::string_view agent,
                           std::span<const std::string> mailboxes, bool knownPerson) {
    require(_phase == Phase::Idle);
    text(recipient, 127);
    text(agent, 63);
    require(!agent.empty());
    require(mailboxes.size() <= 256);
    std::set<std::string_view> seen;
    for (const auto &mailbox : mailboxes) {
        text(mailbox, 127);
        require(!mailbox.empty() && mailbox != "PLAYER" && mailbox != agent && seen.emplace(mailbox).second);
    }
    if (!checkActive()) throw std::runtime_error("Mail rule is inactive");
    try {
        _mailboxes.assign(mailboxes.begin(), mailboxes.end());
        _knownPerson = knownPerson;
        _phase = Phase::Route;
        const std::array<ScriptValue, 2> args{std::string(recipient), std::string(agent)};
        auto result = std::get<std::string>(_instance->invoke("route", args, _cancellation));
        text(result, 127);
        require(checkActive());
        idle();
        return result;
    } catch (...) {
        fail();
        throw std::runtime_error("Mail routing failed: " + _instance->provider());
    }
}
std::optional<bool> MailRule::targetable(std::string_view address) {
    require(_phase == Phase::Idle);
    text(address, 23);
    require(!address.empty());
    if (!checkActive()) throw std::runtime_error("Mail rule is inactive");
    try {
        const std::array<ScriptValue, 1> args{std::string(address)};
        const auto result = std::get<std::string>(_instance->invoke("targetable", args, _cancellation));
        require(checkActive());
        if (result == "targetable") return true;
        if (result == "protected") return false;
        require(result == "unsupported");
        return {};
    } catch (...) {
        fail();
        throw std::runtime_error("Mail targetability failed: " + _instance->provider());
    }
}
std::optional<MailEvaluation> MailRule::process(MailEvent event, const MailInput &input) {
    require(_phase == Phase::Idle && (event == MailEvent::Recipient || event == MailEvent::Bounce ||
                                     event == MailEvent::Abandon || event == MailEvent::GatewayEscape) && input.date &&
            input.messageCount <= 256 && input.logCount <= SessionAccountLogBank::maxSlots && input.missions.size() <= 256 &&
            input.submission.draft.claims.size() <= 256);
    text(input.agent, 63);
    text(input.submission.sender, 127);
    text(input.submission.mailbox, 127);
    require(!input.agent.empty() && (event != MailEvent::Recipient ||
                                     (!input.submission.mailbox.empty() && input.submission.mailbox != "PLAYER")));
    const auto &draft = input.submission.draft;
    text(draft.to, 127);
    text(draft.subject, 127);
    text(draft.body, 32768);
    if (draft.attachment) draft.attachment->validate();
    ratings(input.ratings);
    require(event != MailEvent::Abandon || (input.missions.size() == 1 && draft.claims.empty() && !draft.attachment));
    require((event == MailEvent::GatewayEscape) == input.ratingDelta.has_value());
    require(event != MailEvent::GatewayEscape || (input.missions.empty() && input.recordBanks.empty() &&
            draft.claims.empty() && !draft.attachment && input.submission.sender.empty() &&
            input.submission.mailbox.empty() && draft.to.empty() && draft.subject.empty() && draft.body.empty()));
    std::set<std::uint32_t> ids;
    for (const auto &c : input.submission.draft.claims) {
        require(c.mission && ids.emplace(c.mission).second);
        text(c.description, 32768);
    }
    ids.clear();
    require(input.recordBanks.size() <= 256);
    for (const auto &[address, bank] : input.recordBanks) {
        text(address, 63); require(!address.empty()); bank.validate();
    }
    for (const auto &value : input.missions) {
        const auto &m = value.mission;
        require(m.id && ids.emplace(m.id).second && m.difficulty <= 65535 && value.targetableLinks.size() <= 256);
        text(m.contact, 127);
        text(value.employerName, 63);
        text(m.data, 63);
        validateReference(m.employer, *_content);
        std::set<std::string> hidden;
        for (const auto &address : value.targetableLinks) {
            text(address, 23);
            require(std::ranges::find(m.links, address) != m.links.end() && hidden.emplace(address).second);
        }
    }
    if (!checkActive()) throw std::runtime_error("Mail rule is inactive");
    if (event == MailEvent::GatewayEscape && !_gatewayEscape) return {};
    if (event == MailEvent::Abandon && input.missions.front().mission.type == 20 && !_fineAbandonment) return {};
    std::vector<std::size_t> remaining(input.missions.size());
    for (std::size_t i = 0; i < remaining.size(); ++i)
        remaining[i] = i;
    _pending = MailEvaluation{input.balance, input.ratings, {}, {}, {}, {}, {}};
    _remaining = std::move(remaining);
    _messageCount = input.messageCount;
    _logCount = input.logCount;
    _phase = Phase::Process;
    _event = event;
    _input = &input;
    try {
        const std::array<ScriptValue, 1> args{std::string(event == MailEvent::Recipient ? "recipient" :
                                                       event == MailEvent::Bounce ? "bounce" :
                                                       event == MailEvent::Abandon ? "abandon" : "gateway-escape")};
        const auto outcome = std::get<std::string>(_instance->invoke("process", args, _cancellation));
        if (_nestedFailure) throw ScriptError(*_nestedFailure, "Nested mail query failed");
        require((outcome == "processed" || outcome == "unsupported") && checkActive());
        if (outcome == "unsupported") {
            idle();
            return {};
        }
        for (const auto id : _livesRuined)
            require(std::ranges::find(_pending->completed, id) != _pending->completed.end());
        for (const auto id : _fileConsequences)
            require(std::ranges::find(_pending->completed, id) != _pending->completed.end());
        for (const auto id : _destructions)
            require(std::ranges::find(_pending->completed, id) != _pending->completed.end());
        require(event != MailEvent::GatewayEscape || (_pending->balance == input.balance &&
                _pending->logs.empty() && _pending->hidden.empty() && _pending->completed.empty() && _pending->failed.empty()));
        validateReplies();
        auto result = std::move(*_pending);
        idle();
        return result;
    } catch (const ScriptError &error) {
        const auto reason = _nestedFailure.value_or(error.reason);
        fail();
        throw ScriptError(reason, "Mail processing failed: " + _instance->provider());
    } catch (...) {
        fail();
        throw std::runtime_error("Mail processing failed: " + _instance->provider());
    }
}
} // namespace HackerElite
