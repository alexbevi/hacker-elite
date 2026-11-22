// SPDX-License-Identifier: GPL-3.0-or-later
#include "config/preferences.h"
#include "content/json_detail.h"
#include <algorithm>
#include <atomic>
#include <cerrno>
#include <fstream>
#include <random>

namespace HackerElite {
namespace {
namespace fs = std::filesystem;
using Json = nlohmann::json;
constexpr std::size_t maxBytes = 4096;
[[noreturn]] void fail(PreferenceCode code, std::error_code system = {}) { throw PreferenceError(code, system); }
std::error_code ioError() {
    return errno ? std::error_code(errno, std::generic_category()) : std::make_error_code(std::errc::io_error);
}
fs::path directory(const fs::path &path) {
    const auto root = fs::canonical(path);
    if (!fs::is_directory(root))
        fail(PreferenceCode::Io, std::make_error_code(std::errc::not_a_directory));
    return root;
}
struct Snapshot {
    PreferenceValues values;
    bool explicitAudio = false, explicitOptions = false;
    std::vector<std::uint8_t> bytes;
    fs::file_time_type modified{};
    bool operator==(const Snapshot &) const = default;
};
Snapshot read(const fs::path &path) {
    std::error_code error;
    const auto info = fs::symlink_status(path, error);
    if (info.type() == fs::file_type::not_found)
        return {};
    if (error)
        fail(PreferenceCode::Io, error);
    if (!fs::is_regular_file(info))
        fail(PreferenceCode::NotRegular);
    const auto links = fs::hard_link_count(path, error);
    if (error)
        fail(PreferenceCode::Io, error);
    if (links != 1)
        fail(PreferenceCode::Aliased);
    const auto size = fs::file_size(path, error);
    if (error)
        fail(PreferenceCode::Io, error);
    if (size > maxBytes)
        fail(PreferenceCode::Invalid);
    Snapshot result;
    result.modified = fs::last_write_time(path, error);
    if (error)
        fail(PreferenceCode::Io, error);
    result.bytes.resize(static_cast<std::size_t>(size));
    errno = 0;
    std::ifstream input(path, std::ios::binary);
    if (!input)
        fail(PreferenceCode::Io, ioError());
    errno = 0;
    input.read(reinterpret_cast<char *>(result.bytes.data()), static_cast<std::streamsize>(size));
    if (input.gcount() != static_cast<std::streamsize>(size) || input.bad())
        fail(PreferenceCode::Io, ioError());
    char extra;
    input.read(&extra, 1);
    if (input.gcount() || !input.eof() || input.bad())
        fail(PreferenceCode::Io, ioError());
    input.clear();
    errno = 0;
    input.close();
    if (input.fail())
        fail(PreferenceCode::Io, ioError());
    try {
        const auto value = ContentDetail::parseJson(result.bytes, "Preferences");
        if (!value.is_object() || !value.contains("format") || !value.contains("game_firsttime"))
            fail(PreferenceCode::Invalid);
        const auto &first = value.at("game_firsttime");
        if (value.at("format") == "hacker-elite.preferences.v1") {
            if (value.size() != 2 || !first.is_boolean())
                fail(PreferenceCode::Invalid);
        } else if (value.at("format") == "hacker-elite.preferences.v2" ||
                   value.at("format") == "hacker-elite.preferences.v3") {
            const bool hasOptions = value.at("format") == "hacker-elite.preferences.v3";
            if (value.size() != (hasOptions ? 4u : 3u) || !value.contains("audio") ||
                (!first.is_null() && !first.is_boolean()))
                fail(PreferenceCode::Invalid);
            const auto &audio = value.at("audio");
            if (!audio.is_object() || audio.size() != 4 || !audio.contains("music_volume") ||
                !audio.contains("effects_volume") || !audio.contains("muted") || !audio.contains("music_enabled") ||
                !audio.at("muted").is_boolean() || !audio.at("music_enabled").is_boolean())
                fail(PreferenceCode::Invalid);
            const auto volume = [](const Json &number) {
                if (!number.is_number_integer() || number < 0 || number > maxAudioVolume)
                    fail(PreferenceCode::Invalid);
                return number.get<int>();
            };
            result.values.audio = {volume(audio.at("music_volume")), volume(audio.at("effects_volume")),
                                   audio.at("muted").get<bool>(), audio.at("music_enabled").get<bool>()};
            result.explicitAudio = true;
            if (hasOptions) {
                const auto &options = value.at("options");
                if (!options.is_object() || options.size() != 5 || !options.at("window_width").is_number_unsigned() ||
                    !options.at("window_height").is_number_unsigned() || !options.at("font_size").is_number_unsigned() ||
                    options.at("font_size") >= fontPointAdjustments.size() ||
                    !options.at("button_animation").is_boolean() || !options.at("sound_enabled").is_boolean())
                    fail(PreferenceCode::Invalid);
                const auto resolution = std::ranges::find_if(windowResolutions, [&](WindowResolution preset) {
                    return options.at("window_width") == preset.width && options.at("window_height") == preset.height;
                });
                if (resolution == windowResolutions.end()) fail(PreferenceCode::Invalid);
                result.values.options = {static_cast<unsigned>(resolution - windowResolutions.begin()),
                    options.at("font_size").get<unsigned>(),
                    options.at("button_animation").get<bool>(), options.at("sound_enabled").get<bool>()};
                result.explicitOptions = true;
            }
        } else {
            fail(PreferenceCode::Invalid);
        }
        if (!first.is_null())
            result.values.firstTime = first.get<bool>();
    } catch (const PreferenceError &) {
        throw;
    } catch (const std::exception &) {
        fail(PreferenceCode::Invalid);
    }
    return result;
}
struct Staging {
    fs::path directory;
    Staging() = default;
    Staging(const Staging &) = delete;
    Staging &operator=(const Staging &) = delete;
    std::error_code clear() {
        std::error_code error;
        if (!directory.empty())
            fs::remove_all(directory, error);
        if (!error)
            directory.clear();
        return error;
    }
    ~Staging() { clear(); }
    fs::path write(const fs::path &root, const std::string &bytes) {
        std::random_device entropy;
        static std::atomic_uint sequence{0};
        for (unsigned attempt = 0; attempt < 32 && directory.empty(); ++attempt) {
            const auto candidate =
                root / (".he-preferences-" + std::to_string(entropy()) + "-" + std::to_string(sequence.fetch_add(1)));
            std::error_code error;
            if (fs::create_directory(candidate, error))
                directory = candidate;
            else if (error)
                fail(PreferenceCode::Io, error);
        }
        if (directory.empty())
            fail(PreferenceCode::Io, std::make_error_code(std::errc::file_exists));
        const auto path = directory / "preferences";
        errno = 0;
        std::ofstream output(path, std::ios::binary);
        if (!output)
            fail(PreferenceCode::Io, ioError());
        errno = 0;
        output.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
        output.flush();
        const auto writeError = output.fail() ? ioError() : std::error_code{};
        errno = 0;
        output.close();
        if (writeError || output.fail())
            fail(PreferenceCode::Io, writeError ? writeError : ioError());
        return path;
    }
};
} // namespace
const char *preferenceCode(PreferenceCode code) {
    switch (code) {
    case PreferenceCode::Io:
        return "io";
    case PreferenceCode::NotRegular:
        return "not-regular";
    case PreferenceCode::Aliased:
        return "aliased";
    case PreferenceCode::Invalid:
        return "invalid";
    case PreferenceCode::Stale:
        return "stale";
    }
    return "io";
}
PreferenceError::PreferenceError(PreferenceCode code, std::error_code system)
    : std::runtime_error(preferenceCode(code)), system(system), _code(code) {}
Preferences::Preferences(fs::path directory) {
    if (directory.empty())
        fail(PreferenceCode::Io, std::make_error_code(std::errc::invalid_argument));
    _directory = fs::absolute(std::move(directory));
}
void AudioPreferences::validate() const {
    if (musicVolume < 0 || musicVolume > maxAudioVolume || effectsVolume < 0 || effectsVolume > maxAudioVolume)
        throw std::invalid_argument("Audio volumes must be 0..256");
}
void OptionsPreferences::validate() const {
    if (resolution >= windowResolutions.size() || fontSize >= fontPointAdjustments.size())
        throw std::invalid_argument("Unknown window resolution or font size preset");
}
PreferenceValues Preferences::values() const {
    try {
        return read(directory(_directory) / "preferences.json").values;
    } catch (const fs::filesystem_error &error) {
        fail(PreferenceCode::Io, error.code());
    }
}
std::optional<bool> Preferences::firstTime() const { return values().firstTime; }
PreferenceWrite Preferences::setFirstTime(bool value) const { return update(value, {}); }
PreferenceWrite Preferences::setAudio(const AudioPreferences &value) const {
    value.validate();
    return update({}, value);
}
PreferenceWrite Preferences::setOptions(const OptionsPreferences &options, const AudioPreferences &audio) const {
    options.validate();
    audio.validate();
    return update({}, audio, options);
}
PreferenceWrite Preferences::update(std::optional<bool> firstTime, std::optional<AudioPreferences> audio,
                                    std::optional<OptionsPreferences> options) const {
    Staging staging;
    try {
        const auto root = directory(_directory), path = root / "preferences.json";
        const auto previous = read(path);
        if ((!firstTime || previous.values.firstTime == firstTime) &&
            (!audio || (previous.explicitAudio && previous.values.audio == *audio)) &&
            (!options || (previous.explicitOptions && previous.values.options == *options)))
            return {false, {}};
        auto next = previous.values;
        if (firstTime)
            next.firstTime = firstTime;
        if (audio)
            next.audio = *audio;
        if (options)
            next.options = *options;
        const bool includeAudio = previous.explicitAudio || audio.has_value();
        const bool includeOptions = previous.explicitOptions || options.has_value();
        Json value{{"format", includeOptions ? "hacker-elite.preferences.v3" : includeAudio ?
                       "hacker-elite.preferences.v2" : "hacker-elite.preferences.v1"},
                   {"game_firsttime", next.firstTime ? Json(*next.firstTime) : Json(nullptr)}};
        if (includeAudio)
            value["audio"] = {{"music_volume", next.audio.musicVolume},
                              {"effects_volume", next.audio.effectsVolume},
                              {"muted", next.audio.muted},
                              {"music_enabled", next.audio.musicEnabled}};
        if (includeOptions) {
            const auto [width, height] = windowResolutions[next.options.resolution];
            value["options"] = {{"window_width", width}, {"window_height", height}, {"font_size", next.options.fontSize},
                                {"button_animation", next.options.buttonAnimation}, {"sound_enabled", next.options.soundEnabled}};
        }
        const auto text = value.dump() + "\n";
        const auto temporary = staging.write(root, text);
        if (read(path) != previous)
            fail(PreferenceCode::Stale);
        fs::rename(temporary, path);
        return {true, staging.clear()};
    } catch (const fs::filesystem_error &error) {
        fail(PreferenceCode::Io, error.code());
    }
}
} // namespace HackerElite
