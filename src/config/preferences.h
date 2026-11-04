// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <filesystem>
#include <optional>
#include <stdexcept>

namespace HackerElite {
enum class PreferenceCode { Io, NotRegular, Aliased, Invalid, Stale };
const char *preferenceCode(PreferenceCode code);
class PreferenceError : public std::runtime_error {
public:
    explicit PreferenceError(PreferenceCode code, std::error_code system = {});
    PreferenceCode code() const { return _code; }
    std::error_code system;

private:
    PreferenceCode _code;
};
struct PreferenceWrite {
    bool changed;
    std::error_code cleanup;
};
class Preferences {
public:
    // Explicit existing application directory; never a retail options file.
    explicit Preferences(std::filesystem::path directory);
    // Missing is distinct from false. Invalid/unsupported files never default.
    std::optional<bool> firstTime() const;
    // Staged replacement; selected bytes survive write/finalize failure.
    // Single writer: the freshness check is not a cross-process lock.
    PreferenceWrite setFirstTime(bool value) const;

private:
    std::filesystem::path _directory;
};
} // namespace HackerElite
