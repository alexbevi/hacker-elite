// SPDX-License-Identifier: GPL-3.0-or-later

#include "profiles/profile_retirement.h"

#include <algorithm>
#include <array>
#include <cerrno>
#include <cstdint>
#include <fstream>
#include <string>
#include <stdexcept>
#include <utility>

namespace HackerElite {
namespace {
namespace fs = std::filesystem;
constexpr std::array<std::string_view, 4> suffixes{".state0", ".state1", ".tmp", ".usr"};

bool validName(std::string_view name) {
    if (name.empty()) return false;
    for (const unsigned char c : name)
        if (c < 32 || std::string_view("<>:\"/\\|?*").find(static_cast<char>(c)) != std::string_view::npos) return false;
    auto stem = std::string(name.substr(0, name.find('.')));
    while (!stem.empty() && stem.back() == ' ') stem.pop_back();
    for (auto &c : stem) if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');
    if (stem == "CON" || stem == "PRN" || stem == "AUX" || stem == "NUL") return false;
    if (stem.starts_with("COM") || stem.starts_with("LPT")) {
        const auto digit = std::string_view(stem).substr(3);
        if ((digit.size() == 1 && digit[0] >= '1' && digit[0] <= '9')
            || digit == "\xc2\xb9" || digit == "\xc2\xb2" || digit == "\xc2\xb3") return false;
    }
    return true;
}

std::error_code ioError() {
    return errno ? std::error_code(errno, std::generic_category()) : std::make_error_code(std::errc::io_error);
}
fs::file_status entryStatus(const fs::path &file, std::error_code &error) {
    const auto result = fs::symlink_status(file, error);
    if (result.type() == fs::file_type::not_found) error.clear();
    return result;
}
std::error_code regularFile(const fs::path &file) {
    std::error_code error;
    const auto info = entryStatus(file, error);
    if (error) return error;
    if (!fs::exists(info)) return std::make_error_code(std::errc::no_such_file_or_directory);
    if (!fs::is_regular_file(info)) return std::make_error_code(std::errc::operation_not_supported);
    return {};
}

std::error_code copyRaw(const fs::path &source, const fs::path &destination) {
    if (auto error = regularFile(source)) return error;
    std::error_code error;
    const auto target = entryStatus(destination, error);
    if (error) return error;
    if (fs::exists(target)) {
        if (!fs::is_regular_file(target)) return std::make_error_code(std::errc::operation_not_supported);
        const auto links = fs::hard_link_count(destination, error);
        if (error) return error;
        if (links > 1) return std::make_error_code(std::errc::too_many_links);
        const bool same = fs::equivalent(source, destination, error);
        if (error) return error;
        if (same) return std::make_error_code(std::errc::invalid_argument);
    }
    auto remaining = fs::file_size(source, error);
    if (error) return error;
    errno = 0; std::ifstream input(source, std::ios::binary);
    if (!input) return ioError();
    // A missing/unreadable source must not truncate a previous retired copy.
    errno = 0; std::ofstream output(destination, std::ios::binary | std::ios::trunc);
    if (!output) return ioError();
    std::array<char, 64 * 1024> buffer;
    while (remaining) {
        const auto count = static_cast<std::streamsize>(std::min<std::uintmax_t>(remaining, buffer.size()));
        errno = 0; input.read(buffer.data(), count);
        if (input.gcount() != count || input.bad()) return ioError();
        errno = 0; output.write(buffer.data(), count);
        if (!output) return ioError();
        remaining -= static_cast<std::uintmax_t>(count);
    }
    errno = 0; char extra; input.read(&extra, 1);
    if (input.gcount() != 0 || !input.eof() || input.bad()) return ioError();
    input.clear(); errno = 0; input.close();
    if (input.fail()) return ioError();
    errno = 0; output.close();
    if (output.fail()) return ioError();
    return {};
}

std::error_code removeRegular(const fs::path &file) {
    if (auto error = regularFile(file)) return error;
    std::error_code error;
    if (!fs::remove(file, error) && !error) return std::make_error_code(std::errc::no_such_file_or_directory);
    return error;
}

std::error_code aliases(const std::array<fs::path, 4> &sources, const std::array<fs::path, 4> &destinations) {
    for (const auto &source : sources) {
        // Nonregular/missing files are handled in their own copy stage.
        if (regularFile(source)) continue;
        for (const auto &destination : destinations) {
            if (regularFile(destination)) continue;
            std::error_code error;
            const bool same = fs::equivalent(source, destination, error);
            if (error) return error;
            if (same) return std::make_error_code(std::errc::invalid_argument);
        }
    }
    return {};
}
}

ProfileRetirement::ProfileRetirement(fs::path activeDirectory, fs::path retiredDirectory)
    : _activeDirectory(fs::absolute(std::move(activeDirectory))), _retiredDirectory(fs::absolute(std::move(retiredDirectory))) {}

RetirementResult ProfileRetirement::retire(std::string_view name) const {
    RetirementResult result;
    if (!validName(name)) { result.error = std::make_error_code(std::errc::invalid_argument); return result; }
    try {
        std::error_code error;
        const auto active = fs::canonical(_activeDirectory, error);
        if (error) { result.error = error; return result; }
        const auto retired = fs::canonical(_retiredDirectory, error);
        if (error) { result.error = error; return result; }
        for (const auto &directory : {active, retired}) {
            if (!fs::is_directory(directory, error)) {
                result.error = error ? error : std::make_error_code(std::errc::not_a_directory); return result;
            }
        }
        const bool same = fs::equivalent(active, retired, error);
        if (same || error) { result.error = error ? error : std::make_error_code(std::errc::invalid_argument); return result; }
        std::array<fs::path, 4> sources, destinations;
        for (std::size_t i = 0; i < suffixes.size(); ++i) {
            const auto filename = std::string(name) + std::string(suffixes[i]);
            const fs::path component(std::u8string(filename.begin(), filename.end()));
            sources[i] = active / component; destinations[i] = retired / component;
        }
        if (auto conflict = aliases(sources, destinations)) { result.error = conflict; return result; }
        std::array<bool, 2> sessions{};
        result.stage = RetirementStage::CopySession;
        for (unsigned i = 0; i < sessions.size(); ++i) {
            result.sessionSlot = i;
            const auto info = entryStatus(sources[i], result.error);
            if (result.error) return result;
            sessions[i] = fs::exists(info);
            if (sessions[i]) {
                result.error = copyRaw(sources[i], destinations[i]);
                if (result.error) return result;
            }
        }
        result.sessionSlot.reset();
        result.companionCopyError = copyRaw(sources[2], destinations[2]);
        result.stage = RetirementStage::CopyProfile;
        result.error = copyRaw(sources[3], destinations[3]);
        if (result.error) return result;
        result.companionRemoveError = removeRegular(sources[2]);
        result.stage = RetirementStage::RemoveProfile;
        result.error = removeRegular(sources[3]);
        if (result.error) return result;
        for (unsigned i = 0; i < sessions.size(); ++i) {
            if (!sessions[i]) continue;
            const auto removed = removeRegular(sources[i]);
            if (removed && !result.error) {
                result.stage = RetirementStage::RemoveSession; result.sessionSlot = i; result.error = removed;
            }
        }
        if (!result.error) result.stage = RetirementStage::Complete;
    } catch (const fs::filesystem_error &failure) { result.error = failure.code(); }
    catch (const std::range_error &) { result.error = std::make_error_code(std::errc::illegal_byte_sequence); }
    return result;
}

} // namespace HackerElite
