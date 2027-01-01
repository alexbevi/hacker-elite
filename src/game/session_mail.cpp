// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/session_mail.h"
#include "content/mission_offer.h"
#include "game/fine_failure.h"
#include "game/player_balance_change.h"
#include "debug/log.h"
#include "game/game_session.h"
#include "game/incoming_mail.h"
#include "game/mission_contribution.h"
#include <array>
#include "game/session_creation.h"
#include <algorithm>
#include <exception>
#include <set>
#include <type_traits>

namespace HackerElite {
namespace {
std::vector<std::string> companyMailboxes(const SessionState &state) {
    std::vector<std::string> result;
    std::set<std::string_view> seen;
    if (state.companyWorld)
        for (const auto &company : state.companyWorld->companies)
            if (!company.mailbox.empty() && seen.emplace(company.mailbox).second)
                result.push_back(company.mailbox);
    return result;
}
std::optional<std::uint32_t> incomingCursor(const SessionState &state, std::string_view recipient) {
    if (const auto actor = state.findActor(recipient))
        if (const auto *owner = state.findIncomingMail(*actor); owner && *owner)
            return (*owner)->messages.empty() ? 0 : (*owner)->messages.back().id;
    return {};
}
MailMission failureFacts(const SessionState &state, const SessionMission &mission) {
    MailMission result{mission, {}, {}};
    if (state.companyWorld)
        for (const auto &company : state.companyWorld->companies)
            if (company.mailbox == mission.contact) result.employerName = company.nativeName();
    return result;
}
FinePaymentSource finePaymentSource(const SessionState &state) {
    return {
        [&state](const FinancialAccountReference &destination) -> std::optional<AccessLogBank> {
            const auto *bank = state.findFinancialBank(destination.bank);
            const auto *account = bank ? bank->find(destination.number) : nullptr;
            if (!account) return {};
            if (const auto *owned = std::get_if<OwnedFinancialAccount>(&account->value)) return owned->logs;
            if (const auto *player = std::get_if<PlayerFinancialAccount>(&account->value)) return player->logs.originalEvidence();
            return state.account.logs.originalEvidence();
        },
        [&state]() -> std::optional<std::string> { return state.profile.registration.name; },
        [&state]() -> std::optional<std::size_t> {
            if (!state.financial || !state.financial->playerAccounts) return {};
            return state.financial->playerAccounts->size();
        },
        [&state](std::size_t index) -> FinePaymentOwner {
            if (!state.financial || !state.financial->playerAccounts || index >= state.financial->playerAccounts->size())
                throw std::runtime_error("Fine linked-account observation is invalid");
            const auto &reference = (*state.financial->playerAccounts)[index];
            if (!state.findFinancialBank(reference.bank)) return {};
            const auto account = state.financialAccount(reference);
            return account ? FinePaymentOwner{FinePaymentOwner::State::Known, std::string(account->owner)} :
                FinePaymentOwner{FinePaymentOwner::State::Missing, {}};
        }};
}
MailRatings mailRatings(const SessionState &state) {
    return {state.mail->uplinkScore, state.mail->neuromancerScore, state.uplinkRating, state.neuromancerRating, state.creditRating};
}

std::int32_t advanceMissionProgress(const ContentSet &content, std::string_view name, std::int32_t current,
                                    const ScriptCancellation &cancellation) {
    using enum ScriptKind;
    constexpr auto target = "hacker-elite:world.mission-progress";
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    const auto advance = exports.find("advance");
    if (!selected.requirements.contains("mission-progress-v1") || selected.declaration.stateSchema ||
        exports.size() != 1 || advance == exports.end() || advance->second.result != Integer ||
        !std::ranges::equal(advance->second.arguments, std::array{String, Integer}))
        throw std::runtime_error("Invalid mission progress rule");

    const std::array<ScriptValue, 2> args{std::string(name), std::int64_t(current)};
    auto rule = content.activate(target, {}, cancellation);
    const auto next = std::get<std::int64_t>(rule->invoke("advance", args, cancellation));
    if (next < INT32_MIN || next > INT32_MAX) throw std::runtime_error("Mission progress value is out of range");
    return static_cast<std::int32_t>(next);
}

MailInput mailInput(const ContentSet &content, SessionState &after, MailSubmission submission, MailEvent event,
                   ScriptCancellation cancellation) {
    MailInput input;
    input.agent = after.profile.registration.name;
    input.date = after.date;
    input.balance = after.account.balance;
    input.ratings = mailRatings(after);
    input.connectionAnalysis =
        std::ranges::find(after.gateway.upgrades, "HUD_ConnectionAnalysis") != after.gateway.upgrades.end();
    input.messageCount = after.messages.size();
    input.logCount = after.account.logs.size();
    input.submission = {submission.sender, submission.mailbox, std::move(submission.draft)};
    input.changeBalance = [&content, &after, cancellation = std::move(cancellation)](
        std::int32_t current, std::int32_t amount, const SessionText &description) {
        if (current != after.account.balance) throw std::runtime_error("Mail balance observation changed");
        after = preparePlayerBalanceChange(content, after, amount, description, cancellation);
        return after.account.balance;
    };
    input.filePresence = [&after](std::string_view location, std::string_view title) -> std::optional<bool> {
        const auto *host = after.findHost(after.computerAddressAt(location));
        if (!host || !host->files) return std::nullopt;
        return std::ranges::any_of(host->files->entries(), [&](const auto &entry) {
            return entry && entry->data.title == title;
        });
    };
    input.financialAccount = [&after](const FinancialAccountReference &reference) -> std::optional<FinancialMissionValues> {
        const auto account = after.financialAccount(reference);
        if (!account) return std::nullopt;
        return FinancialMissionValues{account->balance, account->loan};
    };
    input.recordBank = [&after](std::string_view address) -> const RecordBank * {
        const auto *computer = after.findComputer(address);
        return computer ? &computer->records : nullptr;
    };
    if (after.news) {
        input.news.emplace();
        for (const auto &item : *after.news) input.news->push_back({item.type, item.data1, item.data2});
    }
    if (event == MailEvent::Recipient)
        for (const auto &mission : after.missions) {
            MailMission facts = mission.type == 5 ? failureFacts(after, mission) : MailMission{mission, {}, {}};
            facts.targetKnown = after.findHost(mission.target) != nullptr;
            if (mission.type == 8)
                facts.targetKnown = after.computerAt(mission.data) != nullptr;
            if (mission.type == 20 && mission.fine)
                facts.fineSource = [&after] { return finePaymentSource(after); };
            if (mission.type == 7 && mission.accountChange)
                facts.accountChangeSource = [&after](const FinancialAccountReference &reference)
                    -> std::optional<AccountChangeMissionValues> {
                    const auto value = after.financialAccount(reference);
                    const auto *bank = after.findFinancialBank(reference.bank);
                    const auto *entry = bank ? bank->find(reference.number) : nullptr;
                    if (!value || !entry) return {};
                    if (const auto *owned = std::get_if<OwnedFinancialAccount>(&entry->value))
                        return AccountChangeMissionValues{value->balance, owned->logs};
                    if (const auto *player = std::get_if<PlayerFinancialAccount>(&entry->value))
                        return AccountChangeMissionValues{value->balance, player->logs.originalEvidence()};
                    return AccountChangeMissionValues{value->balance, after.account.logs.originalEvidence()};
                };
            if (mission.type == 1 && mission.data == "ALL" && mission.allFileTheft)
                facts.theftSource = [&after, captured = mission] {
                    const auto &objective = *captured.allFileTheft;
                    AllFileTheftInput result{objective.fileCount, objective.totalSize, captured.payment,
                        objective.category, {}, {}};
                    if (const auto *source = after.computerAt(captured.target))
                        result.sourceCompany = source->company;
                    if (const auto *delivery = after.findHost(after.computerAddressAt(objective.delivery)))
                        result.delivered = delivery->files;
                    return result;
                };
            for (const auto &address : mission.links) {
                const auto *owner = after.findHost(after.computerAddressAt(address));
                if (!owner || !owner->targetable) throw std::runtime_error("Mission link targetability is unsupported");
                if (*owner->targetable) facts.targetableLinks.push_back(address);
            }
            input.missions.push_back(std::move(facts));
        }
    return input;
}
struct AppliedMail {
    std::size_t hidden = 0, completed = 0, failed = 0, contributionStates = 0;
};
void applyMailEffects(const ContentSet &content, SessionState &after, const MailEvaluation &result, AppliedMail &applied) {
    if (after.account.balance != result.balance || applied.hidden > result.hidden.size() ||
        applied.completed > result.completed.size() || applied.failed > result.failed.size() ||
        applied.contributionStates > result.contributionStates.size())
        throw std::runtime_error("Mail effects changed an applied result");
    auto &mail = *after.mail;
    mail.uplinkScore = result.ratings.uplinkScore;
    mail.neuromancerScore = result.ratings.neuromancerScore;
    after.uplinkRating = result.ratings.uplink;
    after.neuromancerRating = result.ratings.neuromancer;
    after.creditRating = result.ratings.credit;
    for (auto i = applied.hidden; i < result.hidden.size(); ++i) {
        const auto &address = result.hidden[i];
        const auto host = std::ranges::find(after.hosts, address, &SessionHost::address);
        const auto *owner = after.findHost(after.computerAddressAt(address));
        if (host == after.hosts.end() || !owner || owner->targetable != true)
            throw std::runtime_error("Mail result cannot hide this location");
        host->display = 0;
    }
    for (auto i = applied.contributionStates; i < result.contributionStates.size(); ++i) {
        const auto &[id, progress] = result.contributionStates[i];
        const auto mission = std::ranges::find(after.missions, id, &SessionMission::id);
        if (mission == after.missions.end() || !mission->definition)
            throw std::runtime_error("Mission progress has no active authored assignment");
        mission->ruleState = progress;
    }
    applied.contributionStates = result.contributionStates.size();
    std::set<std::uint32_t> removedIds(result.completed.begin() + applied.completed, result.completed.end());
    for (auto i = applied.failed; i < result.failed.size(); ++i) {
        const auto id = result.failed[i];
        if (!removedIds.insert(id).second) throw std::runtime_error("Duplicate mission removal");
    }
    if (removedIds.size() != result.completed.size() - applied.completed + result.failed.size() - applied.failed)
        throw std::runtime_error("Duplicate mission completion");
    const auto removed =
        std::erase_if(after.missions, [&](const auto &mission) { return removedIds.contains(mission.id); });
    if (removed != removedIds.size()) throw std::runtime_error("Removed mission is missing");
    if (after.worldSchedule && !removedIds.empty())
        std::erase_if(after.worldSchedule->events, [&](const WorldEvent &event) {
            const auto id = missionDeadlineAssignment(content, event);
            return id && removedIds.contains(*id);
        });
    applied = {result.hidden.size(), result.completed.size(), result.failed.size()};
}
void applyMailReplies(SessionState &after, std::vector<MailResponse> responses) {
    auto &mail = *after.mail;
    for (auto &response : responses) {
        if (mail.nextMessageId == UINT32_MAX) throw std::runtime_error("Inbox message identities are exhausted");
        after.messages.push_back({mail.nextMessageId++,
                                  after.date,
                                  "PLAYER",
                                  std::move(response.from),
                                  std::move(response.subject),
                                  std::move(response.body),
                                  {},
                                  {},
                                  std::move(response.sender)});
    }
}
void applyMail(const ContentSet &content, SessionState &after, MailEvaluation result) {
    AppliedMail applied;
    applyMailEffects(content, after, result, applied);
    applyMailReplies(after, std::move(result.responses));
}
MailAdmission selectMailAdmission(const ContentSet &content, std::string_view recipient,
                                  const ScriptCancellation &cancellation) {
    using enum ScriptKind;
    constexpr auto target = "hacker-elite:world.mail-admission";
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    const auto entry = exports.find("select");
    if (selected.declaration.stateSchema || exports.size() != 1 || entry == exports.end() ||
        entry->second.arguments != std::vector{String} || entry->second.result != String)
        throw std::runtime_error("Invalid mail admission rule contract");

    std::string choice;
    try {
        auto rule = content.activate(target, {}, cancellation);
        const std::array<ScriptValue, 1> args{std::string(recipient)};
        choice = std::get<std::string>(rule->invoke("select", args, cancellation));
    } catch (const ScriptError &error) {
        throw ScriptError(error.reason, "Mail admission rule failed");
    }
    if (choice == "deliver" && recipient == "PLAYER") return MailAdmission::Delivered;
    if (choice == "queue" && !recipient.empty() && recipient != "PLAYER") return MailAdmission::Queued;
    if (choice == "bounce") return MailAdmission::Bounced;
    if (choice == "reject") throw std::runtime_error("Mail admission declined by the selected rule");
    throw std::runtime_error("Invalid mail admission disposition");
}

std::unique_ptr<BehaviorInstance> activateMailHeadChoice(const ContentSet &content,
                                                       const ScriptCancellation &cancellation) {
    using enum ScriptKind;
    constexpr auto target = "hacker-elite:world.mail-head-choice";
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    const auto entry = exports.find("prefer_inbox");
    if (selected.declaration.stateSchema || exports.size() != 1 || entry == exports.end() ||
        entry->second.arguments != std::vector{String, Boolean} || entry->second.result != Boolean)
        throw std::runtime_error("Invalid mail head choice contract");
    return content.activate(target, {}, cancellation);
}
enum class RecipientRoute { Retain, Consume, Notice, Ordinary, Report };

RecipientRoute selectRecipientRoute(const ContentSet &content, const ScriptCancellation &cancellation,
                                    std::unique_ptr<BehaviorInstance> &rule, std::string_view mailbox,
                                    bool fromInbox, bool fromPlayer) {
    using enum ScriptKind;
    constexpr auto target = "hacker-elite:world.mail-recipient-route";
    try {
        if (!rule) {
            const auto selected = content.behavior(target);
            const auto &exports = selected.declaration.exports;
            const auto entry = exports.find("route");
            if (selected.declaration.stateSchema || exports.size() != 1 || entry == exports.end() ||
                entry->second.arguments != std::vector{String, Boolean, Boolean} || entry->second.result != String)
                throw std::runtime_error("Invalid recipient mail route contract");
            rule = content.activate(target, {}, cancellation);
        }
        const std::array<ScriptValue, 3> args{std::string(mailbox), fromInbox, fromPlayer};
        const auto route = std::get<std::string>(rule->invoke("route", args, cancellation));
        if (route == "retain") return RecipientRoute::Retain;
        if (route == "consume") return RecipientRoute::Consume;
        if (route == "notice" && fromInbox && !fromPlayer) return RecipientRoute::Notice;
        if (route == "ordinary" && (!fromInbox || fromPlayer)) return RecipientRoute::Ordinary;
        if (route == "report" && fromPlayer) return RecipientRoute::Report;
        throw std::runtime_error("Invalid recipient mail route");
    } catch (const ScriptError &error) {
        throw ScriptError(error.reason, "Recipient mail routing failed");
    }
}

bool processCampaignReport(const ContentSet &content, const std::function<PlotReply()> &contact,
                           const std::function<void()> &settle, const ScriptCancellation &cancellation) {
    using enum ScriptKind;
    constexpr auto target = "hacker-elite:world.campaign-report-flow";
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    const auto entry = exports.find("run");
    if (selected.declaration.stateSchema || exports.size() != 1 || entry == exports.end() ||
        !entry->second.arguments.empty() || entry->second.result != Boolean)
        throw std::runtime_error("Invalid campaign report flow contract");

    enum class Phase { Ready, Fallthrough, Retained, Settled };
    auto phase = Phase::Ready;
    std::exception_ptr childFailure;
    const auto invokeChild = [&](auto action) {
        return [&, action](auto) -> ScriptValue {
            try {
                return action();
            } catch (...) {
                childFailure = std::current_exception();
                throw;
            }
        };
    };
    try {
        auto flow = content.activate(target, {
            {"campaign_contact", {}, String, invokeChild([&]() -> ScriptValue {
                if (phase != Phase::Ready) throw std::runtime_error("Campaign report already evaluated");
                const auto result = contact();
                if (result.retain) {
                    phase = Phase::Retained;
                    return "retain";
                }
                if (result.handled) {
                    phase = Phase::Settled;
                    return "handled";
                }
                phase = Phase::Fallthrough;
                return "ordinary";
            })},
            {"settle_ordinary", {}, Nil, invokeChild([&]() -> ScriptValue {
                if (phase != Phase::Fallthrough) throw std::runtime_error("Campaign report cannot settle out of order");
                settle();
                phase = Phase::Settled;
                return {};
            })},
        }, cancellation);
        const auto consume = std::get<bool>(flow->invoke("run", {}, cancellation));
        if (phase == Phase::Fallthrough || consume != (phase == Phase::Settled))
            throw std::runtime_error("Campaign report flow returned a contradictory disposition");
        return consume;
    } catch (const ScriptError &error) {
        if (childFailure) std::rethrow_exception(childFailure);
        throw ScriptError(error.reason, "Campaign report flow evaluation failed");
    }
}
enum class ClaimCaptureSource { Queue, Inbox };

void captureMissingClaims(const ContentSet &content, const SessionState &state, std::string_view locale,
                          SessionDraft &draft, ClaimCaptureSource source, const ScriptCancellation &cancellation) {
    using enum ScriptKind;
    std::vector<const SessionMission *> candidates;
    for (const auto &mission : state.missions) {
        if (mission.definition || std::ranges::find(draft.claims, mission.id, &MissionClaim::mission) != draft.claims.end())
            continue;
        candidates.push_back(&mission);
    }
    if (candidates.empty()) return;

    constexpr auto target = "hacker-elite:world.mail-claim-capture";
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    const auto entry = exports.find("select");
    if (selected.declaration.stateSchema || exports.size() != 1 || entry == exports.end() ||
        entry->second.arguments != std::vector{String, Integer} || entry->second.result != Nil)
        throw std::runtime_error("Invalid mail claim capture contract");

    const auto indexOf = [&](const ScriptValue &value) {
        const auto index = std::get<std::int64_t>(value);
        if (index < 1 || index > static_cast<std::int64_t>(candidates.size()))
            throw std::runtime_error("Mail claim capture index is out of range");
        return static_cast<std::size_t>(index - 1);
    };
    std::vector<bool> captured(candidates.size(), false);
    std::vector<const SessionMission *> ordered;
    try {
        auto rule = content.activate(target, {
            {"mission_id", {Integer}, Integer, [&](auto args) -> ScriptValue {
                return std::int64_t(candidates[indexOf(args[0])]->id);
            }},
            {"capture", {Integer}, Nil, [&](auto args) -> ScriptValue {
                const auto index = indexOf(args[0]);
                if (captured[index]) throw std::runtime_error("Mail claim capture repeats an index");
                captured[index] = true;
                ordered.push_back(candidates[index]);
                return {};
            }},
        }, cancellation);
        const std::array<ScriptValue, 2> args{
            std::string(source == ClaimCaptureSource::Inbox ? "inbox" : "queue"), std::int64_t(candidates.size())};
        rule->invoke("select", args, cancellation);
    } catch (const ScriptError &error) {
        throw ScriptError(error.reason, "Mail claim capture failed");
    }

    for (const auto *mission : ordered)
        draft.claims.push_back({mission->id, formatSessionText(content, locale, mission->description)});
}
} // namespace
SessionState prepareMailState(const ContentSet &content, const SessionState &state, ScriptCancellation cancellation) {
    auto result = prepareMessageSenders(content, state, cancellation);
    MailRule rule(content, cancellation);
    if (!result.mail) {
        const auto ratings = rule.initialize(state.uplinkRating, state.neuromancerRating, state.creditRating);
        std::uint32_t last = 0;
        for (const auto &message : state.messages)
            last = std::max(last, message.id);
        if (last == UINT32_MAX) throw std::runtime_error("Inbox message identities are exhausted");
        result.mail = SessionMailState{ratings.uplinkScore, ratings.neuromancerScore, 1, last + 1, {}};
        result.uplinkRating = ratings.uplink;
        result.neuromancerRating = ratings.neuromancer;
        result.creditRating = ratings.credit;
    }
    for (auto &host : result.hosts)
        if (!host.targetable) host.targetable = rule.targetable(host.address);
    if (!rule.checkActive()) throw std::runtime_error("Mail initialization is inactive");
    result.validate(content);
    return result;
}
SessionMail::SessionMail(const ContentSet &content, ScriptCancellation cancellation)
    : _content(&content), _cancellation(std::move(cancellation)), _rule(content, _cancellation) {}
MailRecipientOrder captureMailRecipientOrder(const ContentSet &content, const SessionState &state,
                                             const ScriptCancellation &cancellation) {
    using enum ScriptKind;
    std::vector<MailRecipient> captured;
    std::size_t player = 0;
    std::set<std::string_view> known;
    if (state.actorWorld) {
        for (const auto &actor : state.actorWorld->order) {
            const auto facts = state.actorFacts(actor);
            if (!facts) throw std::runtime_error("Missing actor in recipient order");
            captured.push_back({std::string(facts->name), actor});
            if (std::holds_alternative<PlayerActor>(actor))
                player = captured.size();
            else
                known.insert(facts->name);
        }
    }
    const auto actorCount = captured.size();
    if (state.mail)
        for (const auto &queued : state.mail->pending)
            if (known.insert(queued.mailbox).second)
                captured.push_back({queued.mailbox, std::nullopt});
    if (captured.empty()) return {};

    constexpr auto target = "hacker-elite:world.mail-recipient-order";
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    const auto operation = exports.find("order");
    if (selected.declaration.stateSchema || exports.size() != 1 || operation == exports.end() ||
        operation->second.arguments != std::vector{Integer, Integer, Integer} || operation->second.result != Nil)
        throw std::runtime_error("Invalid mail recipient order contract");

    const auto indexOf = [&](const ScriptValue &value) {
        const auto index = std::get<std::int64_t>(value);
        if (index < 1 || index > static_cast<std::int64_t>(captured.size()))
            throw std::runtime_error("Mail recipient order index is out of range");
        return static_cast<std::size_t>(index - 1);
    };
    MailRecipientOrder result;
    result.recipients.reserve(captured.size() - (player != 0));
    std::vector<bool> seen(captured.size(), false);
    std::size_t ordered = 0;
    auto rule = content.activate(target, {
        {"recipient_name", {Integer}, String, [&](auto args) -> ScriptValue {
            return captured[indexOf(args[0])].mailbox;
        }},
        {"compare_names", {Integer, Integer}, Integer, [&](auto args) -> ScriptValue {
            const auto order = captured[indexOf(args[0])].mailbox.compare(captured[indexOf(args[1])].mailbox);
            return std::int64_t((order > 0) - (order < 0));
        }},
        {"append_recipient", {Integer}, Nil, [&](auto args) -> ScriptValue {
            const auto index = indexOf(args[0]);
            if (seen[index]) throw std::runtime_error("Mail recipient order repeats an index");
            seen[index] = true;
            ++ordered;
            if (index + 1 == player)
                result.beforePlayer = result.recipients.size();
            else
                result.recipients.push_back(captured[index]);
            return {};
        }},
    }, cancellation);
    const std::array<ScriptValue, 3> args{
        std::int64_t(actorCount), std::int64_t(captured.size()), std::int64_t(player)};
    try {
        rule->invoke("order", args, cancellation);
    } catch (const ScriptError &error) {
        throw ScriptError(error.reason, "Mail recipient order evaluation failed");
    }
    if (ordered != captured.size()) throw std::runtime_error("Mail recipient order omits an index");
    return result;
}
ContributionEvaluation evaluateMissionContribution(const ContentSet &content, const SessionMission &mission,
                                                const MailSubmission &submission, ScriptCancellation cancellation) {
    if (!mission.definition || submission.sender != "PLAYER" || submission.mailbox != mission.contact ||
        std::ranges::find(submission.draft.claims, mission.id, &MissionClaim::mission) == submission.draft.claims.end())
        return {};

    const auto entry = content.registeredBehaviors().find(*mission.definition);
    if (entry == content.registeredBehaviors().end()) throw MissingMissionDefinition(*mission.definition);
    const auto &behavior = entry->second;
    const auto selected = content.behavior(behavior);
    const auto name = authoredClaimExport(selected.declaration);
    const bool stateful = name == "evaluate_progress";
    if (!stateful && mission.ruleState)
        throw std::runtime_error("Mission progress requires evaluate_progress");
    using enum ScriptKind;

    const auto &attachment = submission.draft.attachment;
    const std::array<ScriptValue, 4> args{mission.data, attachment ? attachment->title : std::string{},
                                          attachment && attachment->encrypted != 0, mission.ruleState.value_or(0)};
    ContributionEvaluation result;
    std::vector<ScriptHostFunction> hosts;
    if (stateful)
        hosts.push_back({"set_progress", {Integer}, Nil, [&](std::span<const ScriptValue> values) -> ScriptValue {
            if (result.ruleState) throw std::runtime_error("Mission callback already set its progress");
            result.ruleState = std::get<std::int64_t>(values[0]);
            return {};
        }});
    auto instance = content.activate(behavior, std::move(hosts), cancellation);
    result.claim = std::get<bool>(instance->invoke(name, std::span(args).first(stateful ? 4 : 3), cancellation))
        ? ContributionClaim::Complete : ContributionClaim::Incomplete;
    return result;
}

MailDispatch SessionMail::prepare(const SessionState &state, const MissionCompletionCallback &completion,
                                  const TraceUserCompletionCallback &traceCompletion,
                                  std::optional<std::span<const MailRecipient>> recipients) {
    state.validate(*_content);
    if (!state.mail || !_rule.checkActive())
        throw std::runtime_error("Mail dispatch requires initialized active rules");
    try {
        MailDispatch prepared{state, 0};
        auto &after = prepared.state;
        const auto mailboxes = companyMailboxes(after);
        const auto order = recipients ? MailRecipientOrder{} : captureMailRecipientOrder(*_content, after, _cancellation);
        std::optional<IncomingMailRule> incomingRule;
        std::unique_ptr<BehaviorInstance> headChoice, recipientRouter;
        const bool plotReply = hasPlotReply(*_content);
        PlotMailRouting plotRouting(*_content, _cancellation);
        std::optional<bool> orderedPlotReplies;
        validateIncomingMailGameplay(after);
        for (const auto &[mailbox, actor] : recipients.value_or(order.recipients)) {
            auto &mail = *after.mail;
            const auto queued = std::ranges::find(mail.pending, mailbox, &SessionQueuedMail::mailbox);
            auto *owner = actor ? after.findIncomingMail(*actor) : nullptr;
            auto *inbox = owner && *owner ? &**owner : nullptr;
            const auto *incoming = inbox && !inbox->messages.empty() ? &inbox->messages.front() : nullptr;
            if (incoming && queued != mail.pending.end()) {
                const auto boundary = queued->afterIncoming.value_or(0);
                const bool predecessorPending = std::ranges::find(inbox->messages, boundary, &SessionMessage::id) !=
                    inbox->messages.end();
                const std::array<ScriptValue, 2> args{mailbox, predecessorPending};
                try {
                    if (!headChoice) headChoice = activateMailHeadChoice(*_content, _cancellation);
                    if (!std::get<bool>(headChoice->invoke("prefer_inbox", args, _cancellation))) incoming = nullptr;
                } catch (const ScriptError &error) {
                    throw ScriptError(error.reason, "Mail head choice evaluation failed");
                }
            }
            if (!incoming && queued == mail.pending.end()) continue;
            const bool fromInbox = incoming != nullptr;
            const auto &sender = fromInbox ? incoming->sender : queued->sender;
            const auto messageId = fromInbox ? incoming->id : queued->id;
            const auto consumeHead = [&] {
                if (fromInbox) {
                    // A child may replace the private world during evaluation.
                    auto *current = after.findIncomingMail(*actor);
                    if (!current || !*current || (*current)->messages.empty() || (*current)->messages.front().id != messageId)
                        throw std::runtime_error("Mail completion lost its incoming request");
                    (*current)->messages.erase((*current)->messages.begin());
                } else if (std::erase_if(after.mail->pending, [messageId](const auto &request) { return request.id == messageId; }) != 1) {
                    throw std::runtime_error("Mail completion lost its queued request");
                }
            };
            const auto recipientRoute = selectRecipientRoute(*_content, _cancellation, recipientRouter, mailbox,
                                                             fromInbox, sender == "PLAYER");
            if (recipientRoute == RecipientRoute::Retain) continue;
            if (recipientRoute == RecipientRoute::Consume) {
                consumeHead();
                continue;
            }
            if (recipientRoute == RecipientRoute::Notice) {
                if (!incomingRule) incomingRule.emplace(*_content, _cancellation);
                if (incomingRule->consume(incomingMailKind(after, *actor))) consumeHead();
                continue;
            }
            const auto plotRoute = recipientRoute == RecipientRoute::Report
                ? plotRouting.choose(mailbox, plotReply && after.worldSchedule.has_value()) : PlotMailRoute::Ordinary;
            if (plotRoute == PlotMailRoute::Retain) continue;
            const bool dispatchPlot = plotRoute == PlotMailRoute::Campaign;
            if (dispatchPlot && !orderedPlotReplies)
                orderedPlotReplies = plotRouting.orderedReplies(_rule.supportsCampaignAssignments());
            const bool orderedPlot = dispatchPlot && orderedPlotReplies.value_or(false);

            MailSubmission submission;
            if (incoming) {
                auto draft = capturedPlayerSubmission(*incoming);
                submission = {incoming->sender, mailbox, std::move(draft)};
            } else {
                const bool knownPerson = actor && std::holds_alternative<PersonActor>(*actor);
                if (_rule.route(mailbox, after.profile.registration.name, mailboxes, knownPerson) != mailbox)
                    throw std::runtime_error("Queued mailbox is unavailable in the selected world");
                submission = {queued->sender, mailbox, queued->draft};
            }
            const auto settleOrdinary = [&] {
                if (fromInbox)
                    captureMissingClaims(*_content, after, "en", submission.draft, ClaimCaptureSource::Inbox,
                                         _cancellation);
                auto input = mailInput(*_content, after, std::move(submission), MailEvent::Recipient, _cancellation);
                AppliedMail applied;
                if (dispatchPlot && orderedPlot) {
                    input.campaignAssignment = [&](MailEvaluation &effects, const SessionMission &mission) {
                        applyMailEffects(*_content, after, effects, applied);
                        std::vector<MailResponse> replies;
                        replies.swap(effects.responses);
                        applyMailReplies(after, std::move(replies));
                        std::vector<std::uint32_t> assignmentIds;
                        for (const auto &current : after.missions) assignmentIds.push_back(current.id);
                        const auto reply = runPlotReply(*_content, after, mailbox, input.submission.draft, _cancellation,
                            {PlotReplyScope::Mode::Assignment, *mission.specialMission});
                        const bool removed = std::ranges::find(after.missions, mission.id, &SessionMission::id) == after.missions.end();
                        if (removed) std::erase(assignmentIds, mission.id);
                        if (reply.retain || (removed && !reply.handled) ||
                            !std::ranges::equal(after.missions, assignmentIds, {}, &SessionMission::id))
                            throw std::runtime_error("Campaign assignment reply changed the recipient scan");
                        prepared.plot.merge(reply.effects);
                        return CampaignAssignmentResult{removed, after.account.balance, mailRatings(after),
                            after.messages.size(), after.account.logs.size()};
                    };
                }
                const auto recordProgress = [&](const MailEvaluation &effects, std::int32_t SessionProgress::*field,
                                                std::string_view name) {
                    applyMailEffects(*_content, after, effects, applied);
                    if (after.progress) {
                        auto &value = (*after.progress).*field;
                        value = advanceMissionProgress(*_content, name, value, _cancellation);
                    }
                };
                input.recordLifeRuined = [&](const MailEvaluation &effects, const SessionMission &) {
                    recordProgress(effects, &SessionProgress::livesRuined, "lives-ruined");
                };
                input.recordDestruction = [&](const MailEvaluation &effects, const SessionMission &) {
                    recordProgress(effects, &SessionProgress::systemsDestroyed, "systems-destroyed");
                };
                input.traceConsequence = [&](const MailEvaluation &effects, const SessionMission &mission) {
                    applyMailEffects(*_content, after, effects, applied);
                    if (!traceCompletion) throw std::runtime_error("Trace-user completion mechanism is unavailable");
                    after = traceCompletion(after, mission);
                    ++prepared.traceConsequences;
                    return after.account.balance;
                };
                input.completion = [&](const MailEvaluation &effects, const SessionMission &mission, MailCompletionEffect effect) {
                    applyMailEffects(*_content, after, effects, applied);
                    if (effect == MailCompletionEffect::Consequence) {
                        if (!completion) throw std::runtime_error("Mission completion requires investigation admission");
                        auto admitted = completion(after, mission);
                        const auto target = mission.type == 7 ? mission.target :
                            mission.links.empty() ? std::string{} : mission.links.front();
                        prepared.investigations.push_back({mission.id, target, admitted.result, mission.type});
                        after = std::move(admitted.state);
                    }
                    return after.account.balance;
                };
                auto result = _rule.process(MailEvent::Recipient, input);
                if (!result) throw std::runtime_error("Selected mail outcome is unsupported");
                applyMailEffects(*_content, after, *result, applied);
                prepared.completed += static_cast<std::uint32_t>(result->completed.size());
                applyMailReplies(after, std::move(result->responses));
            };
            if (dispatchPlot) {
                const auto contact = [&] {
                    const auto scope = orderedPlot ? PlotReplyScope::Mode::Contact : PlotReplyScope::Mode::Combined;
                    auto result = runPlotReply(*_content, after, mailbox, submission.draft, _cancellation, {scope});
                    if (!result.retain) prepared.plot.merge(result.effects);
                    return result;
                };
                if (!processCampaignReport(*_content, contact, settleOrdinary, _cancellation)) continue;
            } else {
                settleOrdinary();
            }
            consumeHead();
        }
        after.validate(*_content);
        if (!_rule.checkActive()) throw std::runtime_error("Mail dispatch is inactive");
        return prepared;
    } catch (...) {
        _rule.cancel();
        throw;
    }
}
SessionState SessionMail::prepareNotice(const SessionState &state, const SessionActorReference &recipient,
                                        MailResponse notice, MailGrants grants) {
    if (!_rule.checkActive()) throw std::runtime_error("Notice delivery is inactive");
    return prepareActorNotice(*_content, state, recipient, std::move(notice), _cancellation, std::move(grants));
}
SessionState SessionMail::prepareGatewayEscape(const SessionState &state, MailRatingDelta delta) {
    state.validate(*_content);
    if (!state.mail || !_rule.checkActive())
        throw std::runtime_error("Gateway escape requires initialized active mail rules");
    try {
        auto after = state;
        auto input = mailInput(*_content, after, {}, MailEvent::GatewayEscape, _cancellation);
        input.ratingDelta = delta;
        auto result = _rule.process(MailEvent::GatewayEscape, input);
        if (!result) throw std::runtime_error("Selected gateway escape mail outcome is unsupported");
        applyMail(*_content, after, std::move(*result));
        after.validate(*_content);
        if (!_rule.checkActive()) throw std::runtime_error("Gateway escape mail is inactive");
        return after;
    } catch (...) { _rule.cancel(); throw; }
}
MailSendResult SessionMail::prepareAbandonment(const SessionState &state, std::uint32_t id) {
    state.validate(*_content);
    const auto mission = std::ranges::find(state.missions, id, &SessionMission::id);
    if (!state.mail || !_rule.checkActive() || mission == state.missions.end())
        throw std::runtime_error("Mission abandonment requires a live assigned identity");
    try {
        MailSendResult prepared{state, MailAdmission::MissionAbandoned};
        auto input = mailInput(*_content, prepared.state, {"PLAYER", {}, {}}, MailEvent::Abandon, _cancellation);
        input.refuseFine = [&](std::int32_t amount, std::string_view target) {
            prepared.state = prepareUnpaidFine(*_content, prepared.state, PlayerActor{}, amount, target, _cancellation);
        };
        input.missions.push_back(failureFacts(state, *mission));
        auto result = _rule.process(MailEvent::Abandon, input);
        if (!result || result->failed != std::vector<std::uint32_t>{id} || !result->completed.empty() || !result->hidden.empty())
            throw std::runtime_error("Selected abandonment outcome is unsupported");
        applyMail(*_content, prepared.state, std::move(*result));
        prepared.state.validate(*_content);
        if (!_rule.checkActive()) throw std::runtime_error("Mission abandonment is inactive");
        return prepared;
    } catch (...) { _rule.cancel(); throw; }
}
MailSendResult SessionMail::prepareSend(const SessionState &state, SessionDraft draft, std::string_view locale) {
    state.validate(*_content);
    draft.validate();
    if (!state.mail || !_rule.checkActive())
        throw std::runtime_error("Mail admission requires initialized active rules");
    const auto actor = state.findActor(draft.to);
    const bool knownPerson = actor && std::holds_alternative<PersonActor>(*actor);
    const auto recipient = _rule.route(draft.to, state.profile.registration.name, companyMailboxes(state), knownPerson);
    const auto outcome = selectMailAdmission(*_content, recipient, _cancellation);
    MailSendResult result{state, outcome};
    auto &after = result.state;
    auto &mail = *after.mail;
    if (outcome == MailAdmission::Delivered && draft.attachment)
        throw std::runtime_error("Incoming player attachments are unsupported");
    if (outcome != MailAdmission::Queued && (after.messages.size() == 256 || mail.nextMessageId == UINT32_MAX))
        throw std::runtime_error("Player inbox is full or its identities are exhausted");

    if (outcome == MailAdmission::Delivered) {
        after.messages.push_back({mail.nextMessageId++,
                                  after.date,
                                  draft.to,
                                  authoredMailText("PLAYER"),
                                  authoredMailText(draft.subject),
                                  authoredMailText(draft.body),
                                  {},
                                  {},
                                  "PLAYER"});
    } else if (outcome == MailAdmission::Bounced) {
        auto input = mailInput(*_content, after, {"PLAYER", {}, std::move(draft)}, MailEvent::Bounce, _cancellation);
        auto response = _rule.process(MailEvent::Bounce, input);
        if (!response) throw std::runtime_error("Selected bounce outcome is unsupported");
        try {
            applyMail(*_content, after, std::move(*response));
            after.validate(*_content);
        } catch (...) {
            _rule.cancel();
            throw;
        }
    } else {
        if (mail.pending.size() == 256 || mail.nextQueueId == UINT32_MAX)
            throw std::runtime_error("Recipient queue is full or its identities are exhausted");
        captureMissingClaims(*_content, state, locale, draft, ClaimCaptureSource::Queue, _cancellation);
        draft.validate();
        mail.pending.push_back({mail.nextQueueId++, after.date, "PLAYER", recipient, std::move(draft),
                                incomingCursor(state, recipient)});
    }
    after.draft = {};
    after.validate(*_content);
    if (!_rule.checkActive()) throw std::runtime_error("Mail admission is inactive");
    return result;
}
namespace {
struct DocumentKeys {
    std::string subject, body;
};

std::optional<DocumentKeys> resolveDocument(const ContentSet &content, std::string_view id,
                                        const ScriptCancellation &cancellation) {
    const std::string target = "hacker-elite:services.help-documents";
    const auto &declaration = content.behavior(target).declaration;
    using enum ScriptKind;
    const auto lookup = declaration.exports.find("lookup");
    if (declaration.stateSchema || declaration.exports.size() != 1 || lookup == declaration.exports.end() ||
        lookup->second.arguments != std::vector{String, String} || lookup->second.result != String)
        throw std::runtime_error("Document lookup requires a stateless lookup(string, string) -> string");

    auto rule = content.activate(target, {}, cancellation);
    const auto key = [&](const char *field) {
        const std::array<ScriptValue, 2> args{std::string(id), std::string(field)};
        return std::get<std::string>(rule->invoke("lookup", args, cancellation));
    };
    auto subject = key("subject");
    if (subject.empty()) return {};
    auto body = key("body");
    if (body.empty()) throw std::runtime_error("Document is missing its body");
    (void)content.lookup(target, "en", subject);
    (void)content.lookup(target, "en", body);
    return DocumentKeys{std::move(subject), std::move(body)};
}
} // namespace

bool GameSession::canMailDocument(std::string_view id) const {
    return _security && resolveDocument(*_security->_content, id, _security->_cancellation).has_value();
}

MailSendResult SessionMail::prepareDocument(const SessionState &state, const SessionHost &source, std::string_view id) {
    auto document = resolveDocument(*_content, id, _cancellation);
    if (!document) throw std::runtime_error("Document is unavailable for mail");
    state.validate(*_content);
    if (!state.mail || !_rule.checkActive())
        throw std::runtime_error("Document mail requires initialized active rules");
    if (_rule.route("PLAYER", state.profile.registration.name, companyMailboxes(state)) != "PLAYER")
        throw std::runtime_error("Document mail requires an available player mailbox");
    if (state.messages.size() == 256 || state.mail->nextMessageId == UINT32_MAX)
        throw std::runtime_error("Player inbox is full or its identities are exhausted");
    SessionMessage message{state.mail->nextMessageId,
                           state.date,
                           "PLAYER",
                           source.name,
                           {source.name.behavior, std::move(document->subject), {}},
                           {source.name.behavior, std::move(document->body), {}},
                           {},
                           {},
                           {}};
    // Catalog references stay localizable; raw routing identity is a selected
    // world-data fact, independent of the current rendered host caption.
    (void)formatSessionText(*_content, "en", message.subject);
    (void)formatSessionText(*_content, "en", message.body);
    message.sender = queryMessageSender(*_content, message, _cancellation);
    if (message.sender.empty()) throw std::runtime_error("Document sender identity is unknown");
    MailSendResult result{state, MailAdmission::Delivered};
    result.state.messages.push_back(std::move(message));
    ++result.state.mail->nextMessageId;
    result.state.validate(*_content);
    if (!_rule.checkActive()) throw std::runtime_error("Document mail preparation is inactive");
    return result;
}
namespace {
struct MailAdmissionFacts {
    std::string player;
    std::uint32_t date;
    std::optional<SessionDraft> draft;
    std::vector<SessionMessage> messages;
    std::vector<SessionMission> missions;
    SessionMailState mail;
    std::vector<std::string> mailboxes;

    MailAdmissionFacts(const SessionState &state, std::optional<SessionDraft> capturedDraft)
        : player(state.profile.registration.name), date(state.date), draft(std::move(capturedDraft)),
          messages(state.messages), missions(state.missions), mail(*state.mail), mailboxes(companyMailboxes(state)) {}

    bool matches(const SessionState &state) const {
        return player == state.profile.registration.name && date == state.date && (!draft || *draft == state.draft) &&
               messages == state.messages && missions == state.missions && state.mail == mail &&
               mailboxes == companyMailboxes(state);
    }
};
} // namespace

struct SessionMailSend::Data {
    struct RemoteScope {
        RemotePrincipal principal;
        SessionText sourceName;
    };
    GameSession::PublicationScope scope;
    std::shared_ptr<SessionSecurity> owner;
    // Custom bounce and abandonment rules may apply money, ratings and legal effects.
    std::variant<MailAdmissionFacts, SessionState> before;
    MailSendResult result;
    std::optional<RemoteScope> remote;
};
SessionMailSend::SessionMailSend(std::unique_ptr<Data> data) : _data(std::move(data)) {}
SessionMailSend::SessionMailSend(SessionMailSend &&) noexcept = default;
SessionMailSend &SessionMailSend::operator=(SessionMailSend &&) noexcept = default;
SessionMailSend::~SessionMailSend() = default;
const SessionState &SessionMailSend::state() const {
    if (!_data) throw std::logic_error("Consumed mail preparation");
    return _data->result.state;
}
MailAdmission SessionMailSend::outcome() const {
    if (!_data) throw std::logic_error("Consumed mail preparation");
    return _data->result.outcome;
}
SessionMailSend GameSession::prepareMissionAbandonment(std::uint32_t id) {
    if (!_state || !_state->bootComplete || !_security || !usesGameplay(*_security->_content))
        throw std::logic_error("Mission abandonment requires a live session");
    const auto scope = publicationScope(PublicationAccess::Session, _security->_cancellation);
    auto before = *_state;
    auto result = _security->_mail.prepareAbandonment(before, id);
    return SessionMailSend(std::make_unique<SessionMailSend::Data>(SessionMailSend::Data{
        scope, _security, std::move(before), std::move(result), {}}));
}
SessionMailSend GameSession::prepareMailSend(SessionDraft draft, std::string_view locale) {
    if (!_state || !_state->bootComplete || !_security || !usesGameplay(*_security->_content))
        throw std::logic_error("Mail admission requires a live session");
    const auto scope = publicationScope(PublicationAccess::Session, _security->_cancellation);
    auto result = _security->_mail.prepareSend(*_state, std::move(draft), locale);
    decltype(SessionMailSend::Data::before) before = MailAdmissionFacts(*_state, _state->draft);
    if (result.outcome == MailAdmission::Bounced) before = *_state;
    return SessionMailSend(std::make_unique<SessionMailSend::Data>(SessionMailSend::Data{
        scope, _security, std::move(before), std::move(result), {}}));
}
SessionMailSend GameSession::prepareDocumentMail(std::string_view id) {
    if (!_state || !_state->bootComplete || !_security || !usesGameplay(*_security->_content) || !_state->connected ||
        _state->route.size() < 2 || !_state->isInternalServices(_state->route.back()) ||
        !permitsRemote(RemoteOperation::ReadHelp))
        throw std::logic_error("Document mail requires current Help access");
    const auto *principal = remotePrincipal();
    const auto *source = _state->findHost(_state->route.back());
    if (!principal || !source) throw std::logic_error("Document mail connection is stale");
    const auto scope = publicationScope(PublicationAccess::Connection, _security->_cancellation);
    const SessionMailSend::Data::RemoteScope remote{*principal, source->name};
    auto result = _security->_mail.prepareDocument(*_state, *source, id);
    return SessionMailSend(std::make_unique<SessionMailSend::Data>(SessionMailSend::Data{
        scope, _security, MailAdmissionFacts(*_state, {}), std::move(result), remote}));
}
void GameSession::commitMailSend(SessionMailSend &change) {
    if (!change._data || !change._data->scope.matches(*this) ||
        change._data->owner != _security || !_security->_mail.active())
        throw std::logic_error("Mail preparation is stale, consumed or inactive");
    auto &data = *change._data;
    if (data.remote) {
        const auto *principal = remotePrincipal();
        const auto *source = _state->connected && !_state->route.empty() ? _state->findHost(_state->route.back()) : nullptr;
        if (!principal || data.remote->principal != *principal || !source || source->name != data.remote->sourceName)
            throw std::logic_error("Document mail access is stale");
    }
    auto &after = data.result.state;
    if (const auto *facts = std::get_if<MailAdmissionFacts>(&data.before)) {
        if (!facts->matches(*_state))
            throw std::logic_error("Mail admission dependencies changed after preparation");
        if (!data.remote) {
            const auto &requested = data.result.outcome == MailAdmission::Queued
                ? after.mail->pending.back().draft.to : after.messages.back().to;
            if (_state->findActor(requested) != after.findActor(requested))
                throw std::logic_error("Addressed actor changed after mail admission");
        }
        if (data.result.outcome == MailAdmission::Queued) {
            const auto &queued = after.mail->pending.back();
            if (_state->findActor(queued.mailbox) != after.findActor(queued.mailbox) ||
                incomingCursor(*_state, queued.mailbox) != queued.afterIncoming)
                throw std::logic_error("Recipient changed after mail admission");
        }
        // Check record capacity against the current world, including any
        // unrelated changes since preparation, before publishing mail.
        auto candidate = *_state;
        if (facts->draft) candidate.draft = after.draft;
        candidate.messages = after.messages;
        candidate.mail = after.mail;
        (void)encodeSessionRecord(candidate, *_security->_content);
        static_assert(std::is_nothrow_swappable_v<SessionDraft>);
        if (facts->draft) std::swap(_state->draft, after.draft);
        _state->messages.swap(after.messages);
        _state->mail.swap(after.mail);
    } else {
        if (!std::get<SessionState>(data.before).sameWorld(*_state))
            throw std::logic_error("World changed after mail preparation");
        after.generation = _state->generation;
        (void)encodeSessionRecord(after, *_security->_content);
        using std::swap;
        static_assert(std::is_nothrow_swappable_v<SessionDraft> && std::is_nothrow_swappable_v<SessionAccount>);
        swap(_state->draft, after.draft);
        swap(_state->account, after.account);
        _state->messages.swap(after.messages);
        _state->missions.swap(after.missions);
        _state->worldSchedule.swap(after.worldSchedule);
        _state->mail.swap(after.mail);
        _state->uplinkRating = after.uplinkRating;
        _state->neuromancerRating = after.neuromancerRating;
        _state->creditRating = after.creditRating;
        for (std::size_t i = 0; i < _state->hosts.size(); ++i)
            _state->hosts[i].display = after.hosts[i].display;
        if (data.result.outcome == MailAdmission::MissionAbandoned) {
            const auto fine = std::ranges::find_if(after.missions, [&](const auto &mission) {
                return mission.type == 20 && mission.fine &&
                    std::ranges::find(_state->missions, mission.id, &SessionMission::id) == _state->missions.end();
            });
            if (fine != after.missions.end())
                HE_DEBUG(1, Debug::Component::Tracing,
                    "Fine abandonment published id=%u messages-added=%zu legal-requests=%zu game-date=%u mail-provider=%s failure-selection=%s",
                    fine->id, _state->messages.size() - after.messages.size(),
                    (_state->worldSchedule ? _state->worldSchedule->events.size() : 0) -
                        (after.worldSchedule ? after.worldSchedule->events.size() : 0), _state->date,
                    _security->_content->behavior("hacker-elite:world.mail").provider.c_str(),
                    _security->_content->behavior("hacker-elite:missions.fine-failure").provider.c_str());
        }
    }
    HE_DEBUG(1, Debug::Component::World, "Mail submission published outcome=%u inbox=%zu pending=%zu",
             static_cast<unsigned>(data.result.outcome), _state->messages.size(), _state->mail->pending.size());
    change._data.reset();
}
} // namespace HackerElite
