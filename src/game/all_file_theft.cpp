// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/all_file_theft.h"
#include "i18n/utf8.h"
#include "scripts/extended_math.h"
#include <algorithm>
#include <array>

namespace HackerElite {
namespace {
constexpr std::array outcomes{"completed", "partial", "missing-files", "encrypted-files", "insufficient-data",
    "insufficient-encrypted-data", "source-unavailable", "delivery-unavailable", "unsupported-category",
    "unsupported-count", "indeterminate-index"};
void require(bool value) {
    if (!value) throw std::runtime_error("Invalid ALL theft query contract or scope");
}
void text(std::string_view value) {
    require(value.size() <= 63 && value.find('\0') == value.npos && validUtf8(value));
}
} // namespace
std::string_view allFileTheftOutcomeName(AllFileTheftOutcome outcome) {
    const auto index = static_cast<std::size_t>(outcome);
    require(index < outcomes.size());
    return outcomes[index];
}
AllFileTheftResult evaluateAllFileTheft(const ContentSet &content, const AllFileTheftInput &input,
                                      ScriptCancellation cancellation) {
    const auto stopped = [&] {
        if (cancellation && cancellation->load())
            throw ScriptError(ScriptFailure::Cancelled, "ALL theft query cancelled");
    };
    stopped();
    text(input.category);
    if (input.sourceCompany) text(*input.sourceCompany);
    if (input.delivered) input.delivered->validate();
    const auto provider = content.behavior(allFileTheftTarget);
    const auto &exports = provider.declaration.exports;
    require(provider.requirements.contains("all-file-theft-v1") && !provider.declaration.stateSchema &&
        exports.size() == 1 && exports.contains("evaluate") &&
        exports.at("evaluate").arguments == std::vector{ScriptKind::Integer, ScriptKind::Integer,
            ScriptKind::Integer, ScriptKind::String} && exports.at("evaluate").result == ScriptKind::String);
    bool running = false;
    std::optional<std::int32_t> payment;
    ScriptExtendedMath math;
    const auto active = [&] { stopped(); require(running); };
    const auto file = [&](const ScriptValue &value) -> const std::optional<FileInstance> & {
        active();
        require(input.delivered.has_value());
        const auto index = std::get<std::int64_t>(value);
        require(index >= 0 && std::uint64_t(index) < input.delivered->entries().size());
        return input.delivered->entries()[std::size_t(index)];
    };
    auto hosts = math.bindings();
    std::vector<ScriptHostFunction> scoped{
        {"source_known", {}, ScriptKind::Boolean, [&](std::span<const ScriptValue>) -> ScriptValue {
            active(); return input.sourceCompany.has_value();
        }},
        {"source_company", {}, ScriptKind::String, [&](std::span<const ScriptValue>) -> ScriptValue {
            active(); require(input.sourceCompany.has_value()); return *input.sourceCompany;
        }},
        {"delivery_known", {}, ScriptKind::Boolean, [&](std::span<const ScriptValue>) -> ScriptValue {
            active(); return input.delivered.has_value();
        }},
        {"file_count", {}, ScriptKind::Integer, [&](std::span<const ScriptValue>) -> ScriptValue {
            active(); require(input.delivered.has_value());
            return std::int64_t(input.delivered->entries().size());
        }},
        {"file_exists", {ScriptKind::Integer}, ScriptKind::Boolean,
            [&](std::span<const ScriptValue> a) -> ScriptValue { return file(a[0]).has_value(); }},
        {"file_title", {ScriptKind::Integer}, ScriptKind::String,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                const auto &f = file(a[0]); require(f.has_value()); return f->data.title;
            }},
        {"file_encrypted", {ScriptKind::Integer}, ScriptKind::Integer,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                const auto &f = file(a[0]); require(f.has_value()); return std::int64_t(f->data.encrypted);
            }},
        {"file_size", {ScriptKind::Integer}, ScriptKind::Integer,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                const auto &f = file(a[0]); require(f.has_value()); return std::int64_t(f->data.size);
            }},
        {"payment", {ScriptKind::Integer}, ScriptKind::Nil,
            [&](std::span<const ScriptValue> a) -> ScriptValue {
                active();
                const auto amount = std::get<std::int64_t>(a[0]);
                require(!payment && amount >= INT32_MIN && amount <= INT32_MAX);
                payment = std::int32_t(amount);
                return {};
            }}
    };
    for (auto &host : scoped) hosts.push_back(std::move(host));
    try {
        auto instance = content.activate(allFileTheftTarget, std::move(hosts), cancellation);
        math.begin();
        running = true;
        const std::array<ScriptValue, 4> args{std::int64_t(input.fileCount), std::int64_t(input.totalSize),
            std::int64_t(input.payment), input.category};
        const auto result = std::get<std::string>(instance->invoke("evaluate", args, cancellation));
        running = false;
        math.end();
        stopped();
        const auto found = std::ranges::find(outcomes, result);
        require(found != outcomes.end() && payment.has_value() == (result == "partial"));
        return {static_cast<AllFileTheftOutcome>(found - outcomes.begin()), payment};
    } catch (const ScriptError &error) {
        math.end();
        throw ScriptError(error.reason, "ALL theft query failed: " + provider.provider);
    } catch (...) {
        math.end();
        throw std::runtime_error("ALL theft query failed: " + provider.provider);
    }
}
} // namespace HackerElite
