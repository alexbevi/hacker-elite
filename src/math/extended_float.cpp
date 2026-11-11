// SPDX-License-Identifier: GPL-3.0-or-later
#include "math/extended_float.h"
#include <bit>
#include <limits>
#include <stdexcept>
#include "platform.h"
extern "C" {
#include "softfloat.h"
}

namespace HackerElite {
namespace {
static_assert(sizeof(double) == 8 && std::numeric_limits<double>::is_iec559 && std::numeric_limits<double>::digits == 53);
static_assert(sizeof(float) == 4 && std::numeric_limits<float>::is_iec559 && std::numeric_limits<float>::digits == 24);
extFloat80_t raw(ExtendedFloat value) {
    extFloat80_t result{};
    result.signif = value.bits().significand;
    result.signExp = value.bits().signExponent;
    return result;
}
void beginOperation() {
    softfloat_roundingMode = softfloat_round_near_even;
    extF80_roundingPrecision = 80;
    softfloat_detectTininess = softfloat_tininess_afterRounding;
    softfloat_exceptionFlags = 0;
}
void checkOperation() {
    if (softfloat_exceptionFlags & (softfloat_flag_invalid | softfloat_flag_infinite | softfloat_flag_overflow))
        throw std::range_error("Extended arithmetic result is not finite or representable");
}
}
ExtendedFloat::ExtendedFloat(ExtendedFloatBits bits) : _bits(bits) {
    checkOperation();
    if ((_bits.signExponent & 0x7fff) == 0x7fff)
        throw std::range_error("Extended arithmetic requires finite values");
}
ExtendedFloat ExtendedFloat::fromDouble(double value) {
    const auto bits = std::bit_cast<std::uint64_t>(value);
    if ((bits & UINT64_C(0x7ff0000000000000)) == UINT64_C(0x7ff0000000000000))
        throw std::invalid_argument("Extended arithmetic requires a finite double");
    beginOperation();
    const auto result = f64_to_extF80(float64_t{bits});
    return ExtendedFloat({result.signif, result.signExp});
}
ExtendedFloat ExtendedFloat::fromInteger(std::int32_t value) {
    beginOperation();
    const auto result = i32_to_extF80(value);
    return ExtendedFloat({result.signif, result.signExp});
}
float ExtendedFloat::toFloat() const {
    beginOperation();
    const auto result = extF80_to_f32(raw(*this));
    checkOperation();
    return std::bit_cast<float>(result.v);
}
double ExtendedFloat::toDouble() const {
    beginOperation();
    const auto result = extF80_to_f64(raw(*this));
    checkOperation();
    return std::bit_cast<double>(result.v);
}
std::int32_t ExtendedFloat::truncate() const {
    beginOperation();
    const auto result = extF80_to_i32_r_minMag(raw(*this), false);
    checkOperation();
    return static_cast<std::int32_t>(result);
}
ExtendedFloat ExtendedFloat::operator+(ExtendedFloat other) const {
    beginOperation();
    const auto result = extF80_add(raw(*this), raw(other));
    return ExtendedFloat({result.signif, result.signExp});
}
ExtendedFloat ExtendedFloat::operator-(ExtendedFloat other) const {
    beginOperation();
    const auto result = extF80_sub(raw(*this), raw(other));
    return ExtendedFloat({result.signif, result.signExp});
}
ExtendedFloat ExtendedFloat::operator*(ExtendedFloat other) const {
    beginOperation();
    const auto result = extF80_mul(raw(*this), raw(other));
    return ExtendedFloat({result.signif, result.signExp});
}
ExtendedFloat ExtendedFloat::operator/(ExtendedFloat other) const {
    beginOperation();
    const auto result = extF80_div(raw(*this), raw(other));
    return ExtendedFloat({result.signif, result.signExp});
}
ExtendedFloat ExtendedFloat::operator-() const {
    beginOperation();
    return ExtendedFloat({_bits.significand, static_cast<std::uint16_t>(_bits.signExponent ^ 0x8000)});
}
bool ExtendedFloat::operator==(ExtendedFloat other) const {
    return extF80_eq(raw(*this), raw(other));
}
std::weak_ordering ExtendedFloat::operator<=>(ExtendedFloat other) const {
    if (*this == other) return std::weak_ordering::equivalent;
    return extF80_lt(raw(*this), raw(other)) ? std::weak_ordering::less : std::weak_ordering::greater;
}
} // namespace HackerElite
