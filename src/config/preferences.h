// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include <array>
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
inline constexpr int maxAudioVolume = 256;
struct AudioPreferences {
    int musicVolume = 192, effectsVolume = 192;
    bool muted = false, musicEnabled = true;
    void validate() const;
    bool operator==(const AudioPreferences &) const = default;
};
struct WindowResolution { int width, height; };
inline constexpr std::array windowResolutions{WindowResolution{800, 600}, WindowResolution{1024, 768},
    WindowResolution{1280, 720}, WindowResolution{1280, 960}, WindowResolution{1600, 900}, WindowResolution{1920, 1080}};
inline constexpr std::array fontPointAdjustments{-1, 0, 1};
struct OptionsPreferences {
    unsigned resolution = 1, fontSize = 1;
    bool buttonAnimation = true, soundEnabled = true;
    void validate() const;
    bool operator==(const OptionsPreferences &) const = default;
};
struct PreferenceValues {
    std::optional<bool> firstTime;
    AudioPreferences audio;
    OptionsPreferences options;
    bool operator==(const PreferenceValues &) const = default;
};
class Preferences {
public:
    // Explicit existing application directory; never a retail options file.
    explicit Preferences(std::filesystem::path directory);
    PreferenceValues values() const;
    // Missing is distinct from false. Invalid/unsupported files never default.
    std::optional<bool> firstTime() const;
    // Staged replacement; selected bytes survive write/finalize failure.
    // Single writer: the freshness check is not a cross-process lock.
    PreferenceWrite setFirstTime(bool value) const;
    // Upgrade a valid v1 record on an explicit audio write. Preserve first-time
    // state, including unset, and never replace invalid/unsupported records.
    PreferenceWrite setAudio(const AudioPreferences &value) const;
    PreferenceWrite setOptions(const OptionsPreferences &options, const AudioPreferences &audio) const;

private:
    PreferenceWrite update(std::optional<bool> firstTime, std::optional<AudioPreferences> audio,
                           std::optional<OptionsPreferences> options = {}) const;
    std::filesystem::path _directory;
};
} // namespace HackerElite
