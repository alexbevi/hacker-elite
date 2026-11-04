// SPDX-License-Identifier: GPL-3.0-or-later
#include "config/preferences.h"
#include "content/json_detail.h"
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
    std::optional<bool> firstTime;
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
        if (!value.is_object() || value.size() != 2 || !value.contains("format") ||
            value.at("format") != "hacker-elite.preferences.v1" || !value.contains("game_firsttime") ||
            !value.at("game_firsttime").is_boolean())
            fail(PreferenceCode::Invalid);
        result.firstTime = value.at("game_firsttime").get<bool>();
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
std::optional<bool> Preferences::firstTime() const {
    try {
        return read(directory(_directory) / "preferences.json").firstTime;
    } catch (const fs::filesystem_error &error) {
        fail(PreferenceCode::Io, error.code());
    }
}
PreferenceWrite Preferences::setFirstTime(bool value) const {
    Staging staging;
    try {
        const auto root = directory(_directory), path = root / "preferences.json";
        const auto previous = read(path);
        if (previous.firstTime && *previous.firstTime == value)
            return {false, {}};
        const auto text = Json{{"format", "hacker-elite.preferences.v1"}, {"game_firsttime", value}}.dump() + "\n";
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
