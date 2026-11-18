// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"
#include "game/mission_claim.h"
#include "game/session_state.h"
#include <span>

namespace HackerElite {
inline constexpr std::string_view fileDeleteMissionTarget = "org.hackerelite.base:missions.file-delete";
enum class FileDeleteMissionOutcome { Unmatched, FilePresent, Completed, Rejected, Unsupported, AwaitingNews };
struct FileDeletionNews {
    std::int32_t type;
    std::string target;
};
// The news span is borrowed only for this synchronous query. Unknown history is
// distinct from a captured empty list; headlines and bodies are not exposed.
struct FileDeletionEvidence {
    bool targetKnown = false;
    std::optional<std::span<const FileDeletionNews>> news{};
};

// The optional observation distinguishes a known empty bank from unavailable
// target data. It is copied at deferred evaluation, never at Send admission.
class FileDeleteMissionRule {
  public:
    explicit FileDeleteMissionRule(const ContentSet &content, ScriptCancellation cancellation = {});
    FileDeleteMissionRule(const FileDeleteMissionRule &) = delete;
    FileDeleteMissionRule &operator=(const FileDeleteMissionRule &) = delete;
    FileDeleteMissionOutcome evaluate(const SessionMission &mission, const SessionDraft &mail,
                                     const MissionClaim &claim, std::optional<bool> filePresent,
                                     FileDeletionEvidence evidence = {});
    bool checkActive();

  private:
    void fail() noexcept;
    ScriptCancellation _cancellation;
    std::unique_ptr<BehaviorInstance> _instance;
    bool _failed = false;
    const FileDeletionEvidence *_evidence = nullptr;
};
} // namespace HackerElite
