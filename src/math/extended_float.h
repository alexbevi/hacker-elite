// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <compare>
#include <cstdint>

namespace HackerElite {
struct ExtendedFloatBits {
    std::uint64_t significand;
    std::uint16_t signExponent;
    bool operator==(const ExtendedFloatBits &) const = default;
};
// Finite binary80 values, rounded to a 64-bit significand after each operation.
// Binary32/64 storage and signed-32 truncation are explicit conversion boundaries.
class ExtendedFloat {
public:
    static ExtendedFloat fromDouble(double value);
    static ExtendedFloat fromInteger(std::int32_t value);
    float toFloat() const;
    double toDouble() const;
    std::int32_t truncate() const;
    ExtendedFloat operator+(ExtendedFloat other) const;
    ExtendedFloat operator-(ExtendedFloat other) const;
    ExtendedFloat operator*(ExtendedFloat other) const;
    ExtendedFloat operator/(ExtendedFloat other) const;
    ExtendedFloat operator-() const;
    bool operator==(ExtendedFloat other) const;
    std::weak_ordering operator<=>(ExtendedFloat other) const;
    ExtendedFloatBits bits() const { return _bits; }

private:
    explicit ExtendedFloat(ExtendedFloatBits bits);
    ExtendedFloatBits _bits;
};
} // namespace HackerElite
