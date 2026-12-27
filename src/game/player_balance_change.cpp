// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/player_balance_change.h"
#include "game/fine_assignment.h"
#include <array>
#include <bit>

namespace HackerElite {
namespace {
void require(bool value) {
    if (!value) throw std::runtime_error("Invalid Player balance-change contract or scope");
}
}
void applyPlayerBalanceChange(const ContentSet &content, SessionState &after,
    std::int32_t amount, const SessionText &description, ScriptCancellation cancellation) {
    const auto stopped = [&] {
        if (cancellation && cancellation->load())
            throw ScriptError(ScriptFailure::Cancelled, "Player balance change cancelled");
    };
    stopped(); after.validate(content);
    (void)formatSessionText(content, "en", description);
    after.account.balance = std::bit_cast<std::int32_t>(std::uint32_t(after.account.balance) + std::uint32_t(amount));
    after.account.logs.append({after.date, "unknown", after.profile.registration.name, 1, 0, description});
    const auto balance = after.account.balance;
    const auto selected = content.behavior(playerBalanceChangeTarget);
    const auto entry = selected.declaration.exports.find("changed");
    require(selected.requirements.contains("player-balance-change-v1") && !selected.declaration.stateSchema &&
        selected.declaration.exports.size() == 1 && entry != selected.declaration.exports.end() &&
        entry->second.arguments == std::vector{ScriptKind::Integer, ScriptKind::Integer} &&
        entry->second.result == ScriptKind::Nil);
    bool running = false, fined = false;
    std::optional<ScriptFailure> nestedFailure;
    const auto active = [&] { stopped(); require(running); };
    std::vector<ScriptHostFunction> hosts{
        {"date", {}, ScriptKind::Integer, [&](auto) -> ScriptValue { active(); return std::int64_t(after.date); }},
        {"fine", {ScriptKind::Integer, ScriptKind::Integer, ScriptKind::String}, ScriptKind::Nil,
            [&](std::span<const ScriptValue> args) -> ScriptValue {
                active(); require(!fined); fined = true;
                const auto fineAmount = std::get<std::int64_t>(args[0]), due = std::get<std::int64_t>(args[1]);
                require(fineAmount >= INT32_MIN && fineAmount <= INT32_MAX && due > 0 && due <= UINT32_MAX);
                const auto *bank = after.findComputer(after.account.bank);
                require(bank && bank->security.type == 8);
                SessionText offence{std::string(playerBalanceChangeTarget), std::get<std::string>(args[2]),
                    {{"bank", bank->name}, {"account", std::to_string(after.account.number)}}};
                try {
                    after = prepareFineAssignment(content, after,
                        {PlayerActor{}, bank->company, std::int32_t(fineAmount), std::uint32_t(due), std::move(offence)}, cancellation);
                } catch (const ScriptError &error) { nestedFailure = error.reason; throw; }
                return {};
            }}
    };
    try {
        auto instance = content.activate(playerBalanceChangeTarget, std::move(hosts), cancellation);
        running = true;
        const std::array<ScriptValue, 2> args{std::int64_t(amount), std::int64_t(balance)};
        (void)instance->invoke("changed", args, cancellation);
        running = false; stopped(); after.validate(content); stopped();
    } catch (const ScriptError &error) {
        throw ScriptError(nestedFailure.value_or(error.reason), "Player balance change failed: " + selected.provider);
    } catch (...) { throw std::runtime_error("Player balance change failed: " + selected.provider); }
}
SessionState preparePlayerBalanceChange(const ContentSet &content, const SessionState &state,
    std::int32_t amount, const SessionText &description, ScriptCancellation cancellation) {
    auto candidate = state;
    applyPlayerBalanceChange(content, candidate, amount, description, std::move(cancellation));
    return candidate;
}
}
