// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/decrypter.h"
#include "game/file_bank.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <optional>

namespace HackerElite {
namespace {
constexpr std::string_view target = "org.hackerelite.base:tasks.decrypter";
constexpr std::array outcomes{"progress", "decrypted", "failed"};
void require(bool value) {
    if (!value) throw std::runtime_error("Invalid Decrypter contract or work");
}
std::int32_t work(const ScriptValue &value) {
    const auto result = std::get<std::int64_t>(value);
    require(result >= 0 && result <= INT32_MAX);
    return static_cast<std::int32_t>(result);
}
} // namespace
DecrypterRule::DecrypterRule(const ContentSet &content, ScriptCancellation cancellation)
    : _content(&content), _cancellation(std::move(cancellation)) {
    const auto selected = content.behavior(target);
    _provider = selected.provider;
    const auto &exports = selected.declaration.exports;
    const auto matches = [&](std::string_view name, std::vector<ScriptKind> args, ScriptKind result) {
        const auto found = exports.find(std::string(name));
        return found != exports.end() && found->second.arguments == args && found->second.result == result;
    };
    require(selected.requirements.contains("decrypter-v1") && !selected.declaration.stateSchema &&
            exports.size() == 2 && matches("required", {ScriptKind::Integer}, ScriptKind::Integer) &&
            matches("advance", {ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Integer,
                                ScriptKind::Number, ScriptKind::Integer}, ScriptKind::Nil));
}
bool DecrypterRule::checkActive() {
    if (_cancellation && _cancellation->load()) _failed = true;
    return !_failed;
}
std::int32_t DecrypterRule::required(std::int32_t size) {
    require(size >= 0 && std::size_t(size) <= FileBank::maxCapacity);
    if (!checkActive()) throw std::runtime_error("Decrypter rule is inactive");
    try {
        auto instance = _content->activate(target, {}, _cancellation);
        const std::array<ScriptValue, 1> args{std::int64_t(size)};
        const auto result = work(instance->invoke("required", args, _cancellation));
        require(checkActive());
        return result;
    } catch (...) {
        _failed = true;
        throw std::runtime_error("Decrypter required-work evaluation failed: " + _provider);
    }
}
DecryptionProgress DecrypterRule::advance(std::int32_t required, std::int32_t completed, std::int32_t units,
                                         float version, std::int32_t encrypted) {
    require(required >= 0 && completed >= 0 && units >= 0 && encrypted >= 0 &&
            std::isfinite(version) && version > 0 && version <= 1000);
    if (!checkActive()) throw std::runtime_error("Decrypter rule is inactive");
    try {
        bool running = false;
        std::optional<DecryptionProgress> pending;
        auto instance = _content->activate(target,
            {{"publish", {ScriptKind::Integer, ScriptKind::String}, ScriptKind::Nil,
              [&](std::span<const ScriptValue> args) -> ScriptValue {
                  require(running && !pending);
                  const auto next = work(args[0]);
                  const auto found = std::ranges::find(outcomes, std::get<std::string>(args[1]));
                  require(found != outcomes.end());
                  pending = DecryptionProgress{next, static_cast<DecryptionOutcome>(found - outcomes.begin())};
                  return {};
              }}}, _cancellation);
        const std::array<ScriptValue, 5> args{std::int64_t(required), std::int64_t(completed), std::int64_t(units),
                                             double(version), std::int64_t(encrypted)};
        running = true;
        (void)instance->invoke("advance", args, _cancellation);
        require(pending.has_value() && checkActive());
        return *pending;
    } catch (...) {
        _failed = true;
        throw std::runtime_error("Decrypter progress evaluation failed: " + _provider);
    }
}
} // namespace HackerElite
