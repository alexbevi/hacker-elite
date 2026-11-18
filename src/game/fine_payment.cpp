// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/fine_payment.h"
#include "i18n/utf8.h"
#include <array>
#include <exception>
#include <map>

namespace HackerElite {
namespace {
void require(bool value) {
    if (!value) throw std::runtime_error("Invalid fine payment query or observation");
}
void ownerName(std::string_view value) {
    require(value.size() <= 127 && value.find('\0') == value.npos && validUtf8(value));
}
}
FinePaymentOutcome evaluateFinePayment(const ContentSet &content, const FineObjective &fine,
        const FinePaymentSource &source, ScriptCancellation cancellation) {
    const auto stopped = [&] {
        if (cancellation && cancellation->load())
            throw ScriptError(ScriptFailure::Cancelled, "Fine payment query cancelled");
    };
    stopped(); fine.validate();
    const auto selected = content.behavior(finePaymentTarget);
    const auto entry = selected.declaration.exports.find("evaluate");
    require(selected.requirements.contains("fine-payment-v1") && !selected.declaration.stateSchema &&
        selected.declaration.exports.size() == 1 && entry != selected.declaration.exports.end() &&
        entry->second.arguments == std::vector{ScriptKind::String, ScriptKind::Integer} &&
        entry->second.result == ScriptKind::String);
    bool running = false, ledgerRead = false, playerRead = false, countRead = false;
    std::optional<AccessLogBank> ledger;
    std::optional<std::string> player;
    std::optional<std::size_t> count;
    std::map<std::size_t, FinePaymentOwner> owners;
    std::exception_ptr sourceError;
    const auto active = [&] { stopped(); require(running); };
    const auto read = [&](auto query) {
        try { return query(); }
        catch (...) { if (!sourceError) sourceError = std::current_exception(); throw; }
    };
    const auto logs = [&]() -> const AccessLogBank * {
        active();
        if (!ledgerRead) {
            ledger = read([&] { return source.destinationLogs ? source.destinationLogs(fine.destination) : std::nullopt; });
            ledgerRead = true;
        }
        return ledger ? &*ledger : nullptr;
    };
    const auto playerName = [&]() -> const std::optional<std::string> & {
        active();
        if (!playerRead) {
            player = read([&] {
                auto value = source.playerHandle ? source.playerHandle() : std::nullopt;
                if (value) ownerName(*value); return value;
            });
            playerRead = true;
        }
        return player;
    };
    const auto linkedCount = [&]() -> const std::optional<std::size_t> & {
        active();
        if (!countRead) {
            count = read([&] {
                auto value = source.linkedCount ? source.linkedCount() : std::nullopt;
                require(!value || *value <= 256); return value;
            });
            countRead = true;
        }
        return count;
    };
    const auto linkedOwner = [&](const ScriptValue &value) -> const FinePaymentOwner & {
        const auto &size = linkedCount(); const auto slot = std::get<std::int64_t>(value);
        require(size && slot >= 0 && std::uint64_t(slot) < *size);
        const auto index = std::size_t(slot);
        if (const auto found = owners.find(index); found != owners.end()) return found->second;
        auto owner = read([&] {
            auto result = source.linkedOwner ? source.linkedOwner(index) : FinePaymentOwner{};
            switch (result.state) {
            case FinePaymentOwner::State::Known: ownerName(result.name); break;
            case FinePaymentOwner::State::Missing:
            case FinePaymentOwner::State::Unavailable: require(result.name.empty()); break;
            default: require(false);
            }
            return result;
        });
        return owners.emplace(index, std::move(owner)).first->second;
    };
    const auto log = [&](const ScriptValue &value) -> const std::optional<AccessLog> & {
        const auto *bank = logs(); const auto slot = std::get<std::int64_t>(value);
        require(bank && slot >= 0 && std::uint64_t(slot) < bank->entries().size());
        return bank->entries()[std::size_t(slot)].original;
    };
    std::vector<ScriptHostFunction> hosts{
        {"destination_known", {}, ScriptKind::Boolean,
            [&](std::span<const ScriptValue>) -> ScriptValue { return logs() != nullptr; }},
        {"log_count", {}, ScriptKind::Integer, [&](std::span<const ScriptValue>) -> ScriptValue {
            const auto *bank = logs(); require(bank); return std::int64_t(bank->entries().size());
        }},
        {"log_exists", {ScriptKind::Integer}, ScriptKind::Boolean,
            [&](std::span<const ScriptValue> a) -> ScriptValue { return log(a[0]).has_value(); }},
        {"log_type", {ScriptKind::Integer}, ScriptKind::Integer,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                const auto &value = log(a[0]); require(value.has_value()); return std::int64_t(value->type);
            }},
        {"log_data_mask", {ScriptKind::Integer}, ScriptKind::Integer,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                const auto &value = log(a[0]); require(value.has_value()); std::int64_t mask = 0;
                for (std::size_t i = 0; i < value->data.size(); ++i) if (value->data[i]) mask |= std::int64_t{1} << i;
                return mask;
            }},
        {"log_data", {ScriptKind::Integer, ScriptKind::Integer}, ScriptKind::String,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                const auto &value = log(a[0]); const auto field = std::get<std::int64_t>(a[1]);
                require(value && field >= 0 && field < 3 && value->data[std::size_t(field)]);
                return *value->data[std::size_t(field)];
            }},
        {"player_handle_known", {}, ScriptKind::Boolean,
            [&](std::span<const ScriptValue>) -> ScriptValue { return playerName().has_value(); }},
        {"player_handle", {}, ScriptKind::String, [&](std::span<const ScriptValue>) -> ScriptValue {
            const auto &value = playerName(); require(value.has_value()); return *value;
        }},
        {"links_known", {}, ScriptKind::Boolean,
            [&](std::span<const ScriptValue>) -> ScriptValue { return linkedCount().has_value(); }},
        {"linked_count", {}, ScriptKind::Integer, [&](std::span<const ScriptValue>) -> ScriptValue {
            const auto &value = linkedCount(); require(value.has_value()); return std::int64_t(*value);
        }},
        {"owner_state", {ScriptKind::Integer}, ScriptKind::String,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                const auto &value = linkedOwner(a[0]);
                if (value.state == FinePaymentOwner::State::Known) return std::string("known");
                if (value.state == FinePaymentOwner::State::Missing) return std::string("missing");
                return std::string("unavailable");
            }},
        {"owner", {ScriptKind::Integer}, ScriptKind::String, [&](std::span<const ScriptValue> a) -> ScriptValue {
            const auto &value = linkedOwner(a[0]); require(value.state == FinePaymentOwner::State::Known); return value.name;
        }}
    };
    try {
        auto instance = content.activate(finePaymentTarget, std::move(hosts), cancellation);
        running = true;
        const std::array<ScriptValue, 2> args{fine.payer, std::int64_t(fine.amount)};
        ScriptValue result;
        try { result = instance->invoke("evaluate", args, cancellation); }
        catch (...) { if (sourceError) std::rethrow_exception(sourceError); throw; }
        if (sourceError) std::rethrow_exception(sourceError);
        running = false; stopped();
        const auto &outcome = std::get<std::string>(result);
        if (outcome == "paid") return FinePaymentOutcome::Paid;
        if (outcome == "unpaid") return FinePaymentOutcome::Unpaid;
        require(outcome == "unsupported"); return FinePaymentOutcome::Unsupported;
    } catch (const ScriptError &error) {
        throw ScriptError(error.reason, "Fine payment evaluation failed: " + selected.provider);
    } catch (...) { throw std::runtime_error("Fine payment evaluation failed: " + selected.provider); }
}
}
