// SPDX-License-Identifier: GPL-3.0-or-later

#include "profiles/profile_directory.h"

#include <utility>

namespace HackerElite {

ProfileDirectory::ProfileDirectory(std::filesystem::path activeDirectory)
    : _activeDirectory(std::move(activeDirectory)) {
}

ProfileListing ProfileDirectory::list() const {
    ProfileListing result;
    try {
        std::filesystem::directory_iterator current(_activeDirectory, result.error), end;
        if (result.error) return result;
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
    return result;
}

} // namespace HackerElite
