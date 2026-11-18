// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"
#include "game/file_bank.h"

namespace HackerElite {
inline constexpr std::string_view allFileTheftTarget = "org.hackerelite.base:missions.all-file-theft";
struct AllFileTheftInput {
    std::int32_t fileCount, totalSize, payment;
    std::string category;
    std::optional<std::string> sourceCompany;
    std::optional<FileBank> delivered;
};
enum class AllFileTheftOutcome {
    Completed, Partial, MissingFiles, EncryptedFiles, InsufficientData, InsufficientEncryptedData,
    SourceUnavailable, DeliveryUnavailable, UnsupportedCategory, UnsupportedCount, IndeterminateIndex
};
std::string_view allFileTheftOutcomeName(AllFileTheftOutcome outcome);
struct AllFileTheftResult {
    AllFileTheftOutcome outcome;
    std::optional<std::int32_t> payment;
    bool operator==(const AllFileTheftResult &) const = default;
};
// Read-only captured evidence. The parent owns matching mail, payment mutation,
// replies, news/investigation composition, assignment removal and publication.
AllFileTheftResult evaluateAllFileTheft(const ContentSet &content, const AllFileTheftInput &input,
                                      ScriptCancellation cancellation = {});
} // namespace HackerElite
