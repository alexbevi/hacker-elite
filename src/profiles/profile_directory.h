// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <filesystem>
#include <string>
#include <string_view>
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

enum class NewAgentStatus { Available, InvalidName, Duplicate, Io };
const char *newAgentStatusCode(NewAgentStatus status);

class ProfileDirectory {
public:
    // The caller selects the active directory. Does not create it or inspect HOME.
    explicit ProfileDirectory(std::filesystem::path activeDirectory);
    // Fresh, nonrecursive discovery in host order. Does not open profile contents.
    ProfileListing list() const;
    // Read-only advisory check, not a reservation. Recheck before any later write.
    NewAgentStatus checkNewAgent(std::string_view name) const;

private:
    std::filesystem::path _activeDirectory;
};

} // namespace HackerElite
