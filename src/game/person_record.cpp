// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/person_record.h"
#include "game/session_random.h"
#include "scripts/extended_math.h"
#include <array>

namespace HackerElite {
namespace {
void require(bool value) {
    if (!value) throw std::runtime_error("Invalid person record contract or fields");
}
std::int32_t integer(const ScriptValue &value) {
    const auto number = std::get<std::int64_t>(value);
    require(number >= INT32_MIN && number <= INT32_MAX);
    return static_cast<std::int32_t>(number);
}
} // namespace
PersonRecordRule::PersonRecordRule(const ContentSet &content, Contract contract, ScriptCancellation cancellation)
    : _content(&content), _target(contract.target), _cancellation(std::move(cancellation)),
      _extendedMath(contract.extendedMath) {
    const auto selected = content.behavior(_target);
    _provider = selected.provider;
    const auto &exports = selected.declaration.exports;
    const auto matches = [&](std::string_view name, std::vector<ScriptKind> arguments) {
        const auto found = exports.find(std::string(name));
        return found != exports.end() && found->second.arguments == arguments && found->second.result == ScriptKind::Nil;
    };
    std::vector inputs{ScriptKind::String, ScriptKind::Integer};
    if (contract.inputs == GenerationInputs::NameAgeAndRating) inputs.push_back(ScriptKind::Integer);
    require(selected.requirements.contains(std::string(contract.feature)) && !selected.declaration.stateSchema &&
            exports.size() == 2 && matches("generate", inputs) &&
            matches("registered", {ScriptKind::String}));
}
bool PersonRecordRule::checkActive() {
    if (_cancellation && _cancellation->load()) _failed = true;
    return !_failed;
}
PersonRecordCandidate PersonRecordRule::generate(std::string_view name, std::int32_t age, SessionRandomState randomSeed) {
    require(age >= 0 && age <= 150);
    const std::array<ScriptValue, 2> arguments{std::string(name), std::int64_t(age)};
    return prepare("generate", arguments, name, randomSeed);
}
PersonRecordCandidate PersonRecordRule::registered(std::string_view name, SessionRandomState randomSeed) {
    const std::array<ScriptValue, 1> arguments{std::string(name)};
    return prepare("registered", arguments, name, randomSeed);
}
PersonRecordCandidate PersonRecordRule::prepare(std::string_view operation, std::span<const ScriptValue> arguments,
                                               std::string_view name, SessionRandomState randomSeed) {
    require(!name.empty() && name.size() <= 127 && randomSeed.valid());
    RecordBank{}.append({{"Name", std::string(name)}});
    if (!checkActive()) throw std::runtime_error("Person record rule is inactive");
    try {
        RecordFields fields;
        SessionRandom random(randomSeed);
        ScriptExtendedMath math;
        bool running = false;
        std::vector<ScriptHostFunction> hosts;
        if (_extendedMath) {
            hosts = math.bindings();
            hosts.push_back(math.binary32StoreBinding());
        }
        hosts.push_back({"field", {ScriptKind::String, ScriptKind::String}, ScriptKind::Nil,
            [&](std::span<const ScriptValue> values) -> ScriptValue {
                const auto &key = std::get<std::string>(values[0]);
                require(running && fields.size() < RecordBank::maxFields && !fields.contains(key));
                fields.emplace(key, std::get<std::string>(values[1]));
                return {};
            }});
        hosts.push_back({"random", {ScriptKind::Integer, ScriptKind::Integer}, ScriptKind::Integer,
            [&](std::span<const ScriptValue> values) -> ScriptValue {
                require(running);
                return std::int64_t(random.draw(integer(values[0]), integer(values[1])));
            }});
        if (_extendedMath) hosts.push_back({"random31", {}, ScriptKind::Integer,
            [&](std::span<const ScriptValue>) -> ScriptValue {
                require(running);
                return std::int64_t(random.draw(0, INT32_MAX));
            }});
        auto instance = _content->activate(_target, std::move(hosts), _cancellation);
        math.begin();
        running = true;
        (void)instance->invoke(operation, arguments, _cancellation);
        running = false;
        math.end();
        const auto identity = fields.find("Name");
        require(identity != fields.end() && identity->second == name);
        RecordBank{}.append(fields);
        require(checkActive());
        return {std::move(fields), random.state()};
    } catch (const ScriptError &error) {
        _failed = true;
        throw ScriptError(error.reason, "Person record generation failed: " + _provider);
    } catch (...) {
        _failed = true;
        throw std::runtime_error("Person record generation failed: " + _provider);
    }
}
} // namespace HackerElite
