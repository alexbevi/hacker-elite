// SPDX-License-Identifier: GPL-3.0-or-later

#include "profiles/profile_directory.h"
#include "debug/log.h"
#include "profiles/profile_name.h"

#include <utility>
#include <stdexcept>

namespace HackerElite {

ProfileDirectory::ProfileDirectory(std::filesystem::path activeDirectory)
    : _activeDirectory(std::move(activeDirectory)) {
}

ProfileListing ProfileDirectory::list() const {
    ProfileListing result;
    try {
        std::filesystem::directory_iterator current(_activeDirectory, result.error), end;
        if (result.error) {
            HE_DEBUG(1, Debug::Component::SaveLoad, "Profile discovery failed system=%d", result.error.value());
            return result;
        }
        for (; current != end; current.increment(result.error)) {
            if (result.error) break;
            const auto filename = current->path().filename();
            const auto encoded = filename.u8string();
            const std::string bytes(encoded.begin(), encoded.end());
            const auto marker = bytes.find(".usr");
            if (marker != std::string::npos)
                result.entries.push_back({filename, bytes.substr(0, marker)});
        }
    } catch (const std::filesystem::filesystem_error &failure) {
        result.error = failure.code();
    }
    if (result.error) result.entries.clear();
    HE_DEBUG(2, Debug::Component::SaveLoad, "Profile discovery entries=%zu system=%d", result.entries.size(), result.error.value());
    return result;
}

const char *newAgentStatusCode(NewAgentStatus status) {
    switch (status) {
    case NewAgentStatus::Available: return "available";
    case NewAgentStatus::InvalidName: return "invalid_name";
    case NewAgentStatus::Duplicate: return "duplicate";
    case NewAgentStatus::Io: return "io";
    }
    throw std::logic_error("Unknown new-agent status");
}
NewAgentStatus ProfileDirectory::checkNewAgent(std::string_view name) const {
    if (name.size() > 63 || !ProfileDetail::flatName(name) || name.find_first_of(".,") != name.npos
        || name.back() == ' ') return NewAgentStatus::InvalidName;
    const auto folded = [](std::string_view value) {
        std::string result(value);
        for (auto &c : result) if (c >= 'A' && c <= 'Z') c = static_cast<char>(c - 'A' + 'a');
        return result;
    };
    const auto stem = folded(name);
    try {
        std::error_code error;
        std::filesystem::directory_iterator current(_activeDirectory,error), end;
        if (error) return NewAgentStatus::Io;
        for (; current != end; current.increment(error)) {
            if (error) return NewAgentStatus::Io;
            const auto encoded = current->path().filename().u8string();
            const auto file = folded(std::string(encoded.begin(),encoded.end()));
            if (file.starts_with(stem + ".usr") || file == stem + ".tmp"
                || file == stem + ".state0" || file == stem + ".state1") return NewAgentStatus::Duplicate;
        }
        if (error) return NewAgentStatus::Io;
        // Ask the filesystem too: case/normalization aliases can exceed the
        // deterministic ASCII comparison used for the portable reservation list.
        for (const auto suffix : {".usr", ".tmp", ".state0", ".state1"}) {
            const auto candidate = std::string(name) + suffix;
            const auto path = _activeDirectory / std::filesystem::path(std::u8string(candidate.begin(),candidate.end()));
            const auto status = std::filesystem::symlink_status(path,error);
            if (error && error != std::errc::no_such_file_or_directory) return NewAgentStatus::Io;
            if (!error && status.type() != std::filesystem::file_type::not_found) return NewAgentStatus::Duplicate;
            error.clear();
        }
        return NewAgentStatus::Available;
    } catch (const std::filesystem::filesystem_error &) { return NewAgentStatus::Io; }
}

} // namespace HackerElite
