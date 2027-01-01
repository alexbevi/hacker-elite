// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/bank_loan_interest_event.h"
#include "engine/pack_rule.h"
#include "game/incoming_mail.h"
#include "game/session_creation.h"
#include <algorithm>
#include <array>
#include <limits>
#include <map>
#include <set>
#include <utility>
#include <nlohmann/json.hpp>

namespace HackerElite {
namespace {
void require(bool value) {
    if (!value)
        throw std::runtime_error("Invalid loan-interest contract, input or candidate");
}
void text(std::string_view value, std::size_t maximum) {
    require(!value.empty() && value.size() <= maximum && value.find('\0') == value.npos);
    (void)nlohmann::json(value).dump();
}
ResolvedBehavior interestRule(const ContentSet &content, std::string_view target) {
    auto selected = content.behavior(target);
    const auto evaluate = selected.declaration.exports.find("evaluate");
    const auto initialize = selected.declaration.exports.find("initialize");
    require(selected.requirements.contains("bank-loan-interest-v3") && !selected.declaration.stateSchema &&
            selected.declaration.exports.size() == 2 && initialize != selected.declaration.exports.end() &&
            initialize->second.arguments == std::vector{ScriptKind::Integer} &&
            initialize->second.result == ScriptKind::Integer && evaluate != selected.declaration.exports.end() &&
            evaluate->second.arguments == std::vector{ScriptKind::Integer} &&
            evaluate->second.result == ScriptKind::Nil);
    return selected;
}
bool includeOpeningAccounts(const ContentSet &content, const SessionState &state, LoanInterestPhase phase,
                            const ScriptCancellation &cancellation) {
    using enum ScriptKind;
    constexpr auto target = "hacker-elite:bank.opening-interest-accounts";
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    const auto admit = exports.find("admit");
    require(selected.requirements.contains("opening-interest-accounts-v1") && !selected.declaration.stateSchema &&
            exports.size() == 1 && admit != exports.end() &&
            admit->second.arguments == std::vector{Boolean, Boolean} && admit->second.result == Boolean &&
            !admit->second.optional);
    const bool registered = !state.pendingPlayerBank;
    const std::array<ScriptValue, 2> facts{phase == LoanInterestPhase::WarmUp, registered};
    const auto rule = content.activate(target, {}, cancellation);
    const bool included = std::get<bool>(rule->invoke("admit", facts, cancellation));
    require(!included || registered);
    return included;
}

bool includeInterestAccounts(const ContentSet &content, const SessionState &state, LoanInterestPhase phase,
                             const ScriptCancellation &cancellation) {
    using enum ScriptKind;
    constexpr auto target = "hacker-elite:bank.loan-interest-account-admission";
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    const auto admit = exports.find("admit");
    require(selected.requirements.contains("loan-interest-admission-v1") && !selected.declaration.stateSchema &&
            exports.size() == 1 && admit != exports.end() && !admit->second.optional &&
            admit->second.arguments == std::vector{Boolean, Boolean, Boolean} && admit->second.result == Boolean);

    const bool live = phase == LoanInterestPhase::Live;
    const bool registered = !state.pendingPlayerBank;
    bool invoking = false;
    std::optional<bool> openingAccounts;
    auto rule = content.activate(target, {
        {"opening_accounts", {}, Boolean, [&](auto) -> ScriptValue {
            require(invoking && !live);
            if (!openingAccounts) openingAccounts = includeOpeningAccounts(content, state, phase, cancellation);
            return *openingAccounts;
        }},
    }, cancellation);
    const std::array<ScriptValue, 3> facts{live, phase == LoanInterestPhase::WarmUp, registered};
    invoking = true;
    const auto admitted = std::get<bool>(rule->invoke("admit", facts, cancellation));
    require(!admitted || registered);
    return admitted;
}

LoanInterestInput captureAccounts(const SessionState &state, std::uint32_t deadline, bool includeAccounts) {
    LoanInterestInput input{deadline, {}};
    if (!includeAccounts) return input;

    const auto references = state.financial && state.financial->playerAccounts ? *state.financial->playerAccounts
        : std::vector<FinancialAccountReference>{{state.account.bank, state.account.number}};
    for (const auto &reference : references) {
        const bool current = reference.bank == state.account.bank && reference.number == state.account.number;
        const auto summary = current ? std::optional<FinancialAccountSummary>{} : state.financialAccount(reference);
        const auto *bank = state.findHost(reference.bank);
        if (!bank || (!current && !summary)) throw std::runtime_error("Interest account bank is missing");
        const auto *computer = state.findComputer(reference.bank);
        input.accounts.push_back({current ? state.account.loan : summary->loan, reference.bank, reference.number,
                                  bank->name, computer ? std::optional(computer->name) : std::nullopt});
    }
    return input;
}
} // namespace
SessionState prepareLoanInterestSchedule(const ContentSet &content, const SessionState &state,
                                         ScriptCancellation cancellation) {
    const auto stopped = [&] {
        if (cancellation && cancellation->load())
            throw std::runtime_error("Loan-interest preparation cancelled");
    };
    stopped();
    state.validate(content);
    if (state.loanInterestNext) return state;

    std::array<std::string, 1> targets;
    selectPackPolicyTargets(content, "hacker-elite:bank.loan-interest-opening",
                            "bank-loan-interest-opening-v1", targets, cancellation);
    const auto &target = targets.front();
    interestRule(content, target);
    auto instance = content.activate(target, {}, cancellation);
    const std::array<ScriptValue, 1> args{std::int64_t(state.date)};
    const auto next = std::get<std::int64_t>(instance->invoke("initialize", args, cancellation));
    stopped();
    require(next >= state.date && next > 0 && next <= std::numeric_limits<std::uint32_t>::max());
    auto candidate = state;
    candidate.loanInterestNext = static_cast<std::uint32_t>(next);
    return candidate;
}
BankLoanInterest::BankLoanInterest(const ContentSet &content, BankLoanTerms &terms, ScriptCancellation cancellation)
    : _content(&content), _terms(&terms), _cancellation(std::move(cancellation)) {
    if (_cancellation && _cancellation->load())
        throw std::runtime_error("Loan-interest preparation cancelled");
}

void BankLoanInterest::selectRule(std::string_view target) {
    if (_instance && _target == target) return;

    const auto selected = interestRule(*_content, target);
    auto hosts = _math.bindings();
    hosts.push_back({"account_count", {}, ScriptKind::Integer, [this](std::span<const ScriptValue>) -> ScriptValue {
                         active();
                         return std::int64_t(_input->accounts.size());
                     }});
    hosts.push_back({"loan", {ScriptKind::Integer}, ScriptKind::Integer,
                     [this](std::span<const ScriptValue> values) -> ScriptValue {
                         return std::int64_t(account(std::get<std::int64_t>(values[0])).loan);
                     }});
    hosts.push_back({"address", {ScriptKind::Integer}, ScriptKind::String,
                     [this](std::span<const ScriptValue> values) -> ScriptValue {
                         return account(std::get<std::int64_t>(values[0])).address;
                     }});
    hosts.push_back({"number", {ScriptKind::Integer}, ScriptKind::Integer,
                     [this](std::span<const ScriptValue> values) -> ScriptValue {
                         return std::int64_t(account(std::get<std::int64_t>(values[0])).account);
                     }});
    hosts.push_back({"annual_rate", {ScriptKind::Integer}, ScriptKind::Integer,
                     [this](std::span<const ScriptValue> values) -> ScriptValue {
                         return std::int64_t(_terms->annualRate(account(std::get<std::int64_t>(values[0])).loan));
                     }});
    hosts.push_back({"schedule",
                     {ScriptKind::Integer},
                     ScriptKind::Nil,
                     [this](std::span<const ScriptValue> values) -> ScriptValue {
                         active();
                         const auto next = std::get<std::int64_t>(values[0]);
                         require(!_pending->nextDeadline && next > _input->deadline &&
                                 next <= std::numeric_limits<std::uint32_t>::max());
                         _pending->nextDeadline = static_cast<std::uint32_t>(next);
                         return {};
                     }});
    if (selected.requirements.contains("bank-loan-interest-notice-v1"))
        addStagedChargeBindings(hosts, selected);
    else
        hosts.push_back({"charge",
                         {ScriptKind::Integer, ScriptKind::Integer, ScriptKind::String, ScriptKind::String},
                         ScriptKind::Nil,
                         [this](std::span<const ScriptValue> values) -> ScriptValue {
                             const auto index = std::get<std::int64_t>(values[0]);
                             const auto amount = std::get<std::int64_t>(values[1]);
                             const auto balance = stageCharge(index, amount).loan;
                             const auto &captured = account(index);
                             const std::array<ScriptValue, 6> facts{values[2], values[3], captured.address,
                                 std::int64_t(captured.account), amount, std::int64_t(balance)};
                             std::vector<ScriptHostFunction> noticeHosts;
                             addNoticeBindings(noticeHosts, false);
                             invokeCheckedPackEffect(*_content, "hacker-elite:bank.legacy-interest-notice",
                                                     "legacy-interest-notice-v1", std::move(noticeHosts), _cancellation, facts);
                             return {};
                         }});
    _instance = _content->activate(target, std::move(hosts), _cancellation);
    _target = target;
}
LoanInterestCharge &BankLoanInterest::stageCharge(std::int64_t index, std::int64_t amount,
                                                   std::optional<std::int64_t> resultingLoan) {
    const auto &captured = account(index);
    require(amount >= 0 && amount <= INT32_MAX &&
            std::ranges::none_of(_pending->charges, [&](const auto &charge) {
                return charge.account == static_cast<std::size_t>(index);
            }));
    const auto loan = resultingLoan ? *resultingLoan : capitalize(captured.loan, amount);
    require(loan >= INT32_MIN && loan <= INT32_MAX);
    return _pending->charges.emplace_back(static_cast<std::size_t>(index), static_cast<std::int32_t>(amount),
                                          static_cast<std::int32_t>(loan), SessionText{}, SessionText{});
}
std::int64_t BankLoanInterest::capitalize(std::int32_t principal, std::int64_t amount) {
    if (!_principalRule) {
        using enum ScriptKind;
        constexpr auto target = "hacker-elite:bank.loan-interest-principal";
        const auto selected = _content->behavior(target);
        const auto &exports = selected.declaration.exports;
        const auto apply = exports.find("apply");
        require(selected.requirements.contains("loan-interest-principal-rule-v1") && !selected.declaration.stateSchema &&
                exports.size() == 1 && apply != exports.end() && !apply->second.optional &&
                apply->second.arguments == std::vector{Integer, Integer} && apply->second.result == Integer);
        _principalRule = _content->activate(target, {}, _cancellation);
    }
    const std::array<ScriptValue, 2> args{std::int64_t(principal), amount};
    return std::get<std::int64_t>(_principalRule->invoke("apply", args, _cancellation));
}

void BankLoanInterest::setNotice(LoanInterestCharge &charge, const std::string &subject, const std::string &body) {
    require(charge.subject.key.empty());
    text(subject, 255);
    text(body, 255);
    charge.subject = {_target, subject, {}};
    charge.body = {_target, body, {}};
}
void BankLoanInterest::validateNotice(const LoanInterestCharge &charge) const {
    require(!charge.subject.key.empty() && formatSessionText(*_content, "en", charge.subject).size() <= 127 &&
            formatSessionText(*_content, "en", charge.body).size() <= 32768);
}
std::string BankLoanInterest::resolveSender(const LoanInterestAccount &account, std::string_view source) {
    if (source == "selected") {
        const bool saved = account.computerName.has_value();
        auto &choice = _senderSources[saved];
        if (!choice) {
            constexpr auto target = "hacker-elite:bank.loan-interest-sender";
            const auto selected = _content->behavior(target);
            const auto &exports = selected.declaration.exports;
            const auto entry = exports.find("source");
            using enum ScriptKind;
            require(selected.requirements.contains("loan-interest-sender-rule-v1") && !selected.declaration.stateSchema &&
                    exports.size() == 1 && entry != exports.end() && entry->second.arguments == std::vector{Boolean} &&
                    entry->second.result == String);
            auto rule = _content->activate(target, {}, _cancellation);
            const std::array<ScriptValue, 1> args{saved};
            auto picked = std::get<std::string>(rule->invoke("source", args, _cancellation));
            require(picked == "initializer" || (picked == "saved" && saved));
            choice = std::move(picked);
        }
        source = *choice;
    }
    std::string name;
    if (source == "saved") {
        require(account.computerName.has_value());
        name = *account.computerName;
    } else {
        require(source == "initializer");
        name = queryComputerName(*_content, account.bank, _cancellation);
    }
    text(name, 63);
    return name;
}

void BankLoanInterest::addStagedChargeBindings(std::vector<ScriptHostFunction> &hosts, const ResolvedBehavior &selected) {
    using enum ScriptKind;
    if (selected.requirements.contains("bank-loan-interest-result-v1")) {
        hosts.push_back({"set_loan_after_interest", {Integer, Integer, Integer}, Nil,
            [this](std::span<const ScriptValue> values) -> ScriptValue {
                stageCharge(std::get<std::int64_t>(values[0]), std::get<std::int64_t>(values[1]),
                            std::get<std::int64_t>(values[2]));
                return {};
            }});
    } else {
        hosts.push_back({"charge_account", {Integer, Integer}, Integer,
            [this](std::span<const ScriptValue> values) -> ScriptValue {
                return std::int64_t(stageCharge(std::get<std::int64_t>(values[0]),
                                                 std::get<std::int64_t>(values[1])).loan);
            }});
    }
    addNoticeBindings(hosts, selected.requirements.contains("bank-loan-interest-sender-v1"));
}

void BankLoanInterest::addNoticeBindings(std::vector<ScriptHostFunction> &hosts, bool selectSender) {
    const auto current = [this]() -> LoanInterestCharge & {
        active();
        require(!_pending->charges.empty());
        return _pending->charges.back();
    };
    const auto add = [current](const std::string &name) -> SessionText & {
        auto &body = current().body;
        require(mailReplyArgument(name) && !body.key.empty() && body.arguments.size() + body.references.size() < 32 &&
                !body.arguments.contains(name) && !body.references.contains(name));
        return body;
    };
    using enum ScriptKind;
    std::vector noticeArguments{ScriptKind::String, ScriptKind::String};
    if (selectSender) {
        noticeArguments.push_back(ScriptKind::String);
        hosts.push_back({"has_computer_name", {ScriptKind::Integer}, ScriptKind::Boolean,
                         [this](std::span<const ScriptValue> values) -> ScriptValue {
                             return account(std::get<std::int64_t>(values[0])).computerName.has_value();
                         }});
    }
    hosts.push_back({"notice", std::move(noticeArguments), ScriptKind::Nil,
                     [this, current](std::span<const ScriptValue> values) -> ScriptValue {
                         auto &charge = current();
                         setNotice(charge, std::get<std::string>(values[0]), std::get<std::string>(values[1]));
                         if (values.size() == 3)
                             charge.sender = resolveSender(_input->accounts[charge.account],
                                                           std::get<std::string>(values[2]));
                         return {};
                     }});
    hosts.push_back({"notice_text", {ScriptKind::String, ScriptKind::String}, ScriptKind::Nil,
                     [add](std::span<const ScriptValue> values) -> ScriptValue {
                         const auto &value = std::get<std::string>(values[1]);
                         const auto &name = std::get<std::string>(values[0]);
                         text(value, 32768);
                         add(name).arguments.emplace(name, value);
                         return {};
                     }});
    hosts.push_back({"notice_integer", {ScriptKind::String, ScriptKind::Integer}, ScriptKind::Nil,
                     [add](std::span<const ScriptValue> values) -> ScriptValue {
                         const auto &name = std::get<std::string>(values[0]);
                         add(name).arguments.emplace(name, std::get<std::int64_t>(values[1]));
                         return {};
                     }});
    hosts.push_back({"notice_bank", {ScriptKind::String}, ScriptKind::Nil,
                     [this, add, current](std::span<const ScriptValue> values) -> ScriptValue {
                         const auto &name = std::get<std::string>(values[0]);
                         add(name).references.emplace(name, _input->accounts[current().account].bank);
                         return {};
                     }});
}
BankLoanInterest::Settlement BankLoanInterest::stageEvent(const SessionState &state, std::uint32_t deadline,
                                                          LoanInterestPhase phase, std::string_view target) {
    state.validate(*_content);
    require(!state.worldSchedule && deadline && state.mail && checkActive());
    try {
        const bool includeAccounts = includeInterestAccounts(*_content, state, phase, _cancellation);
        auto input = captureAccounts(state, deadline, includeAccounts);
        auto result = evaluate(input, target);
        return Settlement(std::move(input), std::move(result), includeAccounts);
    } catch (...) {
        fail();
        throw;
    }
}

void BankLoanInterest::settleEvent(SessionState &after, Settlement settlement) {
    try {
        require(!after.worldSchedule && after.mail && checkActive());
        const auto &input = settlement._input;
        require(captureAccounts(after, input.deadline, settlement._includeAccounts).accounts == input.accounts);
        auto &charges = settlement._evaluation.charges;
        enum class Effect { Pending, Applied, Delivered };
        std::vector<Effect> effects(charges.size(), Effect::Pending);
        std::map<std::string, std::map<std::int32_t, std::int32_t>> loans;
        const auto applyLoan = [&](std::size_t index) {
            require(effects[index] == Effect::Pending);
            auto &charge = charges[index];
            const auto &captured = input.accounts[charge.account];
            if (charge.sender.empty())
                charge.sender = resolveSender(captured, "selected");
            if (captured.address == after.account.bank && captured.account == after.account.number)
                after.account.loan = charge.loan;
            else
                loans[captured.address].emplace(captured.account, charge.loan);
            effects[index] = Effect::Applied;
        };
        const auto deliverReceipt = [&](std::size_t index) {
            require(effects[index] == Effect::Applied);
            auto &charge = charges[index];
            const auto &captured = input.accounts[charge.account];
            appendPlayerNotice(after, captured.bank, std::move(charge.subject), std::move(charge.body),
                               std::move(charge.sender));
            effects[index] = Effect::Delivered;
        };
        constexpr auto target = "hacker-elite:bank.loan-interest-settlement";
        if (_content->providers().contains(target)) {
            using enum ScriptKind;
            const auto index = [&](const ScriptValue &value) {
                const auto number = std::get<std::int64_t>(value);
                require(number >= 1 && std::uint64_t(number) <= charges.size());
                return static_cast<std::size_t>(number - 1);
            };
            const std::array<ScriptValue, 1> args{std::int64_t(charges.size())};
            invokeCheckedPackEffect(*_content, target, "loan-interest-settlement-v1", {
                {"apply_loan", {Integer}, Nil, [&](auto values) -> ScriptValue {
                    applyLoan(index(values[0]));
                    return {};
                }},
                {"deliver_receipt", {Integer}, Nil, [&](auto values) -> ScriptValue {
                    deliverReceipt(index(values[0]));
                    return {};
                }},
            }, _cancellation, args);
            require(std::ranges::all_of(effects, [](auto effect) { return effect == Effect::Delivered; }));
        } else {
            for (std::size_t index = 0; index < charges.size(); ++index) {
                applyLoan(index);
                deliverReceipt(index);
            }
        }
        if (after.financial) for (auto &bank : after.financial->banks) {
            const auto changes = loans.find(bank.host);
            if (changes == loans.end()) continue;
            auto entries = bank.accounts.entries();
            for (auto &entry : entries) {
                const auto loan = changes->second.find(entry.number);
                if (loan == changes->second.end()) continue;
                auto *player = std::get_if<PlayerFinancialAccount>(&entry.value);
                if (!player) throw std::runtime_error("Interest account is not Player-owned");
                player->loan = loan->second;
            }
            bank.accounts = FinancialBank::restore(std::move(entries), bank.accounts.previousNumber());
        }
        after.validate(*_content);
        require(checkActive());
    } catch (...) {
        fail();
        throw;
    }
}

void BankLoanInterest::active() const { require(_input && _pending); }
const LoanInterestAccount &BankLoanInterest::account(std::int64_t index) const {
    active();
    require(index >= 0 && std::uint64_t(index) < _input->accounts.size());
    return _input->accounts[static_cast<std::size_t>(index)];
}
void BankLoanInterest::clear() noexcept {
    _math.end();
    _principalRule.reset();
    _input = nullptr;
    _pending.reset();
}
void BankLoanInterest::fail() noexcept {
    _failed = true;
    clear();
    if (_instance)
        _instance->cancel();
}
bool BankLoanInterest::checkActive() {
    if (!_failed && ((_cancellation && _cancellation->load()) || !_terms->checkActive()))
        fail();
    return !_failed;
}
LoanInterestEvaluation BankLoanInterest::evaluate(const LoanInterestInput &input) {
    return evaluate(input, loanInterestTarget);
}

LoanInterestEvaluation BankLoanInterest::evaluate(const LoanInterestInput &input, std::string_view target) {
    require(!_input && input.deadline && input.accounts.size() <= 256);
    std::set<std::pair<std::string, std::int32_t>> references;
    for (const auto &captured : input.accounts) {
        require(captured.bank.references.empty() && references.emplace(captured.address, captured.account).second);
        text(captured.address, 23);
        if (captured.computerName) text(*captured.computerName, 63);
        (void)formatSessionText(*_content, "en", captured.bank);
    }
    if (!checkActive())
        throw std::runtime_error("Loan-interest rule is inactive");
    try {
        selectRule(target);
    } catch (...) {
        fail();
        throw;
    }
    try {
        _input = &input;
        _pending = LoanInterestEvaluation{};
        _math.begin();
        const std::array<ScriptValue, 1> args{std::int64_t(input.deadline)};
        _instance->invoke("evaluate", args, _cancellation);
        require(checkActive() && _pending && _pending->nextDeadline);
        for (const auto &charge : _pending->charges)
            validateNotice(charge);
        require(checkActive());
        auto result = std::move(*_pending);
        clear();
        return result;
    } catch (const std::exception &error) {
        fail();
        throw std::runtime_error("Loan-interest provider '" + _instance->provider() + "' failed: " + error.what());
    } catch (...) {
        fail();
        throw;
    }
}
void LoanInterestEvent::bindSelected(std::vector<ScriptHostFunction> &actions, const ResolvedBehavior &handler,
                                     bool effectRegistered) {
    const bool selectsRule = handler.requirements.contains("pack-loan-interest-rule-v2") ? effectRegistered
        : handler.requirements.contains("pack-loan-interest-rule-v1");
    if (!selectsRule) return;
    claimBindings();
    bindSettlement(actions, packRuleOperation("select_loan_interest", ScriptKind::Integer, _event.pack.owner, handler,
                                             "Unavailable loan-interest rule",
                                             [this](std::string_view rule) { return prepare(rule); }));
}

void LoanInterestEvent::claimBindings() {
    if (std::exchange(_bound, true))
        throw std::runtime_error("Duplicate loan-interest binding");
}

void LoanInterestEvent::bindSettlement(std::vector<ScriptHostFunction> &actions, ScriptHostFunction prepare) {
    actions.push_back(std::move(prepare));
    actions.push_back({"settle_loan_interest", {}, ScriptKind::Nil, [this](auto) -> ScriptValue {
        settle();
        return {};
    }});
}

ScriptValue LoanInterestEvent::prepare(std::string_view rule) {
    if (_pending || _nextDeadline) throw std::runtime_error("Duplicate pack event effect");
    _pending.emplace(_interest.stageEvent(_candidate, _event.date, _phase, rule));
    return std::int64_t(_pending->nextDeadline());
}

void LoanInterestEvent::settle() {
    if (!_pending) throw std::runtime_error("Loan interest requires one staged settlement");
    const auto next = _pending->nextDeadline();
    _interest.settleEvent(_candidate, std::move(*_pending));
    _pending.reset();
    _nextDeadline = next;
}

void LoanInterestEvent::finish() const {
    if (_pending) throw std::runtime_error("Prepared loan interest was not settled");
}

void LoanInterestEvent::bindLegacy(std::vector<ScriptHostFunction> &actions, LegacyMode mode,
                                   std::function<std::string()> selectRule) {
    using enum ScriptKind;
    claimBindings();
    auto prepareLegacy = [this, selectRule = std::move(selectRule)](auto) {
        return prepare(selectRule());
    };
    if (mode == LegacyMode::Staged) {
        bindSettlement(actions, {"prepare_loan_interest", {}, Integer, std::move(prepareLegacy)});
        return;
    }

    const auto charge = [this, prepareLegacy = std::move(prepareLegacy)](auto args) {
        auto next = prepareLegacy(args);
        settle();
        return next;
    };
    actions.push_back({"charge_loan_interest", {}, Integer, charge});
    if (mode == LegacyMode::Original) {
        actions.push_back({"apply", {}, Nil, [charge](auto args) -> ScriptValue {
            (void)charge(args);
            return {};
        }});
        actions.push_back({"next_deadline", {}, Integer, [this](auto) -> ScriptValue {
            if (!_nextDeadline) throw std::runtime_error("Interest deadline requires the event effect");
            return std::int64_t(*_nextDeadline);
        }});
    }
}

} // namespace HackerElite
