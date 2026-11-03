// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <filesystem>
#include <string>
#include <system_error>
#include <vector>

namespace HackerElite {

struct ProfileEntry {
    std::filesystem::path filename;
    // Native filename bytes on POSIX; UTF-8 converted from the Windows filename.
    // Do not pass to UI text or reconstruct a filename without an explicit boundary.
    std::string name;
};

struct ProfileListing {
    std::vector<ProfileEntry> entries;
    // An unsuccessful scan returns no partial roster.
    std::error_code error;
};

class ProfileDirectory {
public:
    // The caller selects the active directory. Does not create it or inspect HOME.
    explicit ProfileDirectory(std::filesystem::path activeDirectory);
    // Fresh, nonrecursive discovery in host order. Does not open profile contents.
    ProfileListing list() const;

private:
    std::filesystem::path _activeDirectory;
};

} // namespace HackerElite
