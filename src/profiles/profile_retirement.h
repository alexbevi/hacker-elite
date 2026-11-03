// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <filesystem>
#include <optional>
#include <string_view>
#include <system_error>

namespace HackerElite {

enum class RetirementStage { Validate, CopySession, CopyProfile, RemoveProfile, RemoveSession, Complete };

struct RetirementResult {
    RetirementStage stage = RetirementStage::Validate;
    std::error_code error;
    std::optional<unsigned> sessionSlot;
    // Optional companion failures do not gate profile retirement.
    std::error_code companionCopyError, companionRemoveError;
    bool succeeded() const { return stage == RetirementStage::Complete; }
};

class ProfileRetirement {
public:
    // Captures absolute selections. Directories must already exist; no HOME lookup.
    ProfileRetirement(std::filesystem::path activeDirectory, std::filesystem::path retiredDirectory);
    // Opaque checked copies, then removals. Requires quiescent storage; not atomic
    // across files or protected against concurrent path/content replacement.
    RetirementResult retire(std::string_view name) const;

private:
    std::filesystem::path _activeDirectory, _retiredDirectory;
};

} // namespace HackerElite
