// SPDX-License-Identifier: GPL-3.0-or-later
#include "math/extended_float.h"
#include <nlohmann/json.hpp>
#include <array>
#include <bit>
#include <cfenv>
#include <cmath>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <limits>
#include <thread>

#if (defined(__i386__) || defined(__x86_64__)) && (defined(__GNUC__) || defined(__clang__)) && !defined(_MSC_VER)
#define HE_X87_ORACLE 1
#endif

namespace {
using namespace HackerElite;
using Json = nlohmann::json;
using Number = ExtendedFloat;
void require(bool value, const char *reason) {
    if (!value) throw std::runtime_error(reason);
}
template <class F> void rejects(F operation) {
    try { operation(); } catch (const std::exception &) { return; }
    throw std::runtime_error("Expected extended arithmetic rejection");
}
std::uint64_t hex(std::string_view value) {
    return std::stoull(std::string(value), nullptr, 16);
}
double input(const Json &value) {
    return std::bit_cast<double>(hex(value.get<std::string>()));
}
ExtendedFloatBits bits(const Json &value) {
    return {hex(value.at("significand").get<std::string>()), value.at("sign_exponent").get<std::uint16_t>()};
}
void stored(Number value, const Json &expected) {
    if (expected == "overflow") rejects([&] { value.toDouble(); });
    else require(std::bit_cast<std::uint64_t>(value.toDouble()) == hex(expected.get<std::string>()), "Binary64 store differs from rational reference");
}
void compare(Number value, const Json &expected) {
    require(value.bits() == bits(expected.at("bits")), "Binary80 result differs from rational reference");
    stored(value, expected.at("stored"));
}
#ifdef HE_X87_ORACLE
class X87Mode {
public:
    X87Mode() {
        asm volatile("fnstcw %0" : "=m"(_previous));
        const std::uint16_t mode = 0x037f;
        asm volatile("fldcw %0" : : "m"(mode));
    }
    ~X87Mode() { asm volatile("fldcw %0" : : "m"(_previous)); }
    X87Mode(const X87Mode &) = delete;
    X87Mode &operator=(const X87Mode &) = delete;
private:
    std::uint16_t _previous;
};
ExtendedFloatBits nativeBits(long double value) {
    static_assert(std::numeric_limits<long double>::digits == 64 && std::endian::native == std::endian::little);
    ExtendedFloatBits result{};
    std::memcpy(&result.significand, &value, 8);
    std::memcpy(&result.signExponent, reinterpret_cast<const char *>(&value) + 8, 2);
    return result;
}
void hardware(const Json &record) {
    X87Mode mode;
    volatile long double a = input(record.at("input")[0]), b = input(record.at("input")[1]), c = input(record.at("input")[2]);
    volatile long double sum = a + b, difference = a - b, product = a * b, quotient = a / b;
    volatile long double combined = product + c;
    require(nativeBits(sum) == bits(record.at("add").at("bits")) &&
            nativeBits(difference) == bits(record.at("sub").at("bits")) &&
            nativeBits(product) == bits(record.at("mul").at("bits")) &&
            nativeBits(quotient) == bits(record.at("div").at("bits")) &&
            nativeBits(combined) == bits(record.at("mul_add").at("bits")), "x87 and exact rational references disagree");
}
void hardwareSingle(const Json &record) {
    X87Mode mode;
    volatile long double a = input(record.at("input")[0]), b = input(record.at("input")[1]);
    volatile long double sum = a + b;
    float stored;
    asm volatile("fldt %1; fstps %0" : "=m"(stored) : "m"(sum) : "st");
    if (record.at("stored") == "overflow")
        require(std::isinf(stored), "x87 binary32 overflow differs from rational reference");
    else
        require(std::bit_cast<std::uint32_t>(stored) == hex(record.at("stored").get<std::string>()),
                "x87 binary32 store differs from rational reference");
}
#endif
void contracts() {
    const auto zero = Number::fromInteger(0), one = Number::fromInteger(1);
    const auto halfUlp = Number::fromDouble(0x1p-64), ulp = Number::fromDouble(0x1p-63);
    require(one + halfUlp == one && ((one + halfUlp * Number::fromInteger(3)) - one) / ulp == Number::fromInteger(2), "Binary80 ties-to-even changed");
    const auto total = one + ulp;
    require(total > one && total.toDouble() == 1.0 && (total - one).truncate() + 1 == 1, "Stored double replaced the live strict comparison");
    require((one + Number::fromDouble(0x1p-53)) - one == Number::fromDouble(0x1p-53), "Binary80 rounded early to double");
    const auto floatMidpoint = Number::fromDouble(1.0 + 0x1p-24) + ulp;
    require(std::bit_cast<std::uint32_t>(floatMidpoint.toFloat()) == 0x3f800001 &&
                std::bit_cast<std::uint32_t>(static_cast<float>(floatMidpoint.toDouble())) == 0x3f800000,
            "Binary32 store rounded through binary64");
    require(std::signbit((-zero).toFloat()) && Number::fromDouble(0x1p-149).toFloat() == 0x1p-149f &&
                Number::fromDouble(0x1p-150).toFloat() == 0 &&
                std::bit_cast<std::uint32_t>(Number::fromDouble(0x1.8p-149).toFloat()) == 2 &&
                std::signbit(Number::fromDouble(-0x1p-150).toFloat()),
            "Binary32 signed zero, subnormal or ties-to-even store changed");
    const auto floatOverflow = Number::fromDouble(0x1p128);
    rejects([&] { floatOverflow.toFloat(); });
    require((floatOverflow / Number::fromInteger(2)).toFloat() == 0x1p127f,
            "Rejected binary32 store damaged its source value");
    const auto minimum = Number::fromDouble(std::numeric_limits<double>::denorm_min());
    require(minimum.toDouble() == std::numeric_limits<double>::denorm_min() && (minimum / Number::fromInteger(2)).toDouble() == 0.0,
            "Subnormal promotion/store changed");
    require(std::signbit((-minimum / Number::fromInteger(2)).toDouble()) && std::signbit((-zero).toDouble()) && -zero == zero,
            "Signed zero or tiny negative store changed");
    const auto largest = Number::fromDouble(std::numeric_limits<double>::max());
    const auto twice = largest * Number::fromInteger(2);
    rejects([&] { twice.toDouble(); });
    require(twice / Number::fromInteger(2) == largest, "Rejected double store lost the extended value");
    auto huge = largest, small = Number::fromDouble(0x1p-1022);
    for (unsigned i = 0; i < 4; ++i) { huge = huge * huge; small = small * small; }
    rejects([&] { huge * huge; });
    const auto subnormal = small * Number::fromDouble(0x1p-40);
    require(subnormal > zero && subnormal.bits().signExponent == 0 && subnormal * Number::fromDouble(0x1p40) == small &&
            subnormal * Number::fromDouble(0x1p-64) == zero, "Binary80 overflow/gradual-underflow boundary changed");
    require(Number::fromDouble(2147483647.9).truncate() == INT32_MAX && Number::fromDouble(-2147483648.9).truncate() == INT32_MIN &&
            Number::fromDouble(-0.9).truncate() == 0 && Number::fromDouble(1.9).truncate() == 1, "Signed-32 truncation changed");
    rejects([&] { Number::fromDouble(2147483648.0).truncate(); });
    rejects([&] { Number::fromDouble(-2147483649.0).truncate(); });
    rejects([&] { one / zero; });
    rejects([&] { zero / zero; });
    rejects([&] { Number::fromDouble(std::numeric_limits<double>::infinity()); });
    rejects([&] { Number::fromDouble(std::numeric_limits<double>::quiet_NaN()); });
    std::feclearexcept(FE_ALL_EXCEPT);
    rejects([&] { Number::fromDouble(std::bit_cast<double>(UINT64_C(0x7ff0000000000001))); });
    require(std::fetestexcept(FE_ALL_EXCEPT) == 0, "Rejected signaling NaN changed hardware exception state");
    const auto previous = std::fegetround();
    require(std::fesetround(FE_DOWNWARD) == 0, "Cannot set independent host rounding mode");
    const auto hostIndependent = (one + halfUlp * Number::fromInteger(3)).bits();
    const auto floatHostIndependent = std::bit_cast<std::uint32_t>(floatMidpoint.toFloat());
    std::fesetround(previous);
    require(hostIndependent == (one + ulp * Number::fromInteger(2)).bits(), "Host floating mode changed software rounding");
    require(floatHostIndependent == 0x3f800001, "Host floating mode changed binary32 storage");
    std::array<bool, 4> passed{};
    std::array<std::thread, 4> threads;
    for (std::size_t i = 0; i < threads.size(); ++i) threads[i] = std::thread([&, i] {
        bool good = true;
        for (unsigned n = 0; n < 2000; ++n) {
            rejects([&] { one / zero; });
            good = good && ((one + ulp) - one == ulp) && Number::fromInteger(-17).truncate() == -17 &&
                std::bit_cast<std::uint32_t>(floatMidpoint.toFloat()) == 0x3f800001;
        }
        passed[i] = good;
    });
    for (auto &thread : threads) thread.join();
    for (const auto value : passed) require(value, "Arithmetic threads shared exception/mode state");
}
void run(const std::filesystem::path &path) {
    std::ifstream stream(path);
    const auto reference = Json::parse(stream);
    contracts();
    for (const auto &record : reference.at("arithmetic")) {
        const auto a = Number::fromDouble(input(record.at("input")[0])), b = Number::fromDouble(input(record.at("input")[1])),
                   c = Number::fromDouble(input(record.at("input")[2]));
        compare(a + b, record.at("add"));
        compare(a - b, record.at("sub"));
        compare(a * b, record.at("mul"));
        compare(a / b, record.at("div"));
        compare(a * b + c, record.at("mul_add"));
        const int order = a == b ? 0 : (a < b ? -1 : 1);
        require(order == record.at("compare").get<int>(), "Extended comparison changed");
#ifdef HE_X87_ORACLE
        hardware(record);
#endif
    }
    for (const auto &record : reference.at("cycles")) {
        const auto one = Number::fromInteger(1);
        const auto total = Number::fromInteger(record.at("work").get<std::int32_t>()) * Number::fromDouble(input(record.at("priority"))) +
                           Number::fromDouble(input(record.at("accumulator")));
        require(total.bits() == bits(record.at("total")), "Task work intermediate differs from rational reference");
        stored(total, record.at("stored"));
        const auto units = total > one ? (total - one).truncate() + 1 : 0;
        require(units == record.at("units").get<std::int32_t>(), "Strict task dispatch or truncation changed");
        const auto saved = Number::fromDouble(total.toDouble());
        stored(units ? saved - Number::fromInteger(units) : saved, record.at("remainder"));
    }
    for (const auto &record : reference.at("single_stores")) {
        const auto sum = Number::fromDouble(input(record.at("input")[0])) +
                         Number::fromDouble(input(record.at("input")[1]));
        if (record.at("stored") == "overflow")
            rejects([&] { sum.toFloat(); });
        else
            require(std::bit_cast<std::uint32_t>(sum.toFloat()) == hex(record.at("stored").get<std::string>()),
                    "Binary32 store differs from rational reference");
#ifdef HE_X87_ORACLE
        hardwareSingle(record);
#endif
    }
    std::cout << "Finite binary80 arithmetic, exact rational/work boundaries, storage, truncation and thread isolation passed";
#ifdef HE_X87_ORACLE
    std::cout << "; independent x87 oracle passed";
#endif
    std::cout << '\n';
}
}
#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
#else
int main(int argc, char *argv[]) {
#endif
    try {
        if (argc != 2) return 2;
        run(std::filesystem::path(argv[1]));
        return 0;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
