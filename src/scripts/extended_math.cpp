// SPDX-License-Identifier: GPL-3.0-or-later
#include "scripts/extended_math.h"
#include <limits>
#include <stdexcept>

namespace HackerElite {
void ScriptExtendedMath::begin() {
    if (_active) throw std::logic_error("Extended arithmetic cannot be reentered");
    _values.clear();
    _first = _next;
    _active = true;
}
void ScriptExtendedMath::end() noexcept {
    _active = false;
    _values.clear();
}
std::int64_t ScriptExtendedMath::keep(ExtendedFloat value) {
    if (!_active || _values.size() == maxValues || _next == std::numeric_limits<std::int64_t>::max())
        throw std::runtime_error("Extended arithmetic is inactive or exhausted");
    _values.push_back(value);
    return _next++;
}
ExtendedFloat ScriptExtendedMath::get(std::int64_t handle) const {
    if (!_active || handle < _first || static_cast<std::uint64_t>(handle - _first) >= _values.size())
        throw std::runtime_error("Extended arithmetic handle is stale or invalid");
    return _values[static_cast<std::size_t>(handle - _first)];
}
std::vector<ScriptHostFunction> ScriptExtendedMath::bindings() {
    std::vector<ScriptHostFunction> result;
    result.push_back({"ext_number", {ScriptKind::Number}, ScriptKind::Integer,
        [this](std::span<const ScriptValue> a) -> ScriptValue { return keep(ExtendedFloat::fromDouble(std::get<double>(a[0]))); }});
    result.push_back({"ext_integer", {ScriptKind::Integer}, ScriptKind::Integer,
        [this](std::span<const ScriptValue> a) -> ScriptValue {
            const auto value = std::get<std::int64_t>(a[0]);
            if (value < INT32_MIN || value > INT32_MAX) throw std::runtime_error("Extended integer input is outside signed-32 range");
            return keep(ExtendedFloat::fromInteger(static_cast<std::int32_t>(value)));
        }});
    using Binary = ExtendedFloat (ExtendedFloat::*)(ExtendedFloat) const;
    const auto binary = [this, &result](std::string name, Binary operation) {
        result.push_back({std::move(name), {ScriptKind::Integer, ScriptKind::Integer}, ScriptKind::Integer,
            [this, operation](std::span<const ScriptValue> a) -> ScriptValue {
                return keep((get(std::get<std::int64_t>(a[0])).*operation)(get(std::get<std::int64_t>(a[1]))));
            }});
    };
    binary("ext_add", &ExtendedFloat::operator+);
    binary("ext_sub", static_cast<Binary>(&ExtendedFloat::operator-));
    binary("ext_mul", &ExtendedFloat::operator*);
    binary("ext_div", &ExtendedFloat::operator/);
    result.push_back({"ext_neg", {ScriptKind::Integer}, ScriptKind::Integer,
        [this](std::span<const ScriptValue> a) -> ScriptValue { return keep(-get(std::get<std::int64_t>(a[0]))); }});
    result.push_back({"ext_compare", {ScriptKind::Integer, ScriptKind::Integer}, ScriptKind::Integer,
        [this](std::span<const ScriptValue> a) -> ScriptValue {
            const auto left = get(std::get<std::int64_t>(a[0])), right = get(std::get<std::int64_t>(a[1]));
            return std::int64_t(left == right ? 0 : (left < right ? -1 : 1));
        }});
    result.push_back({"ext_store", {ScriptKind::Integer}, ScriptKind::Number,
        [this](std::span<const ScriptValue> a) -> ScriptValue { return get(std::get<std::int64_t>(a[0])).toDouble(); }});
    result.push_back({"ext_truncate", {ScriptKind::Integer}, ScriptKind::Integer,
        [this](std::span<const ScriptValue> a) -> ScriptValue { return std::int64_t(get(std::get<std::int64_t>(a[0])).truncate()); }});
    return result;
}
ScriptHostFunction ScriptExtendedMath::binary32StoreBinding() {
    return {"ext_store_float", {ScriptKind::Integer}, ScriptKind::Number,
        [this](std::span<const ScriptValue> a) -> ScriptValue {
            return static_cast<double>(get(std::get<std::int64_t>(a[0])).toFloat());
        }};
}
} // namespace HackerElite
