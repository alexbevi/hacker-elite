// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/decrypter.h"
#include "game/file_task_target.h"
#include "game/session_state.h"
#include <functional>

namespace HackerElite {
enum class DecrypterPhase { Target, Decrypting, Finished };
struct DecrypterState {
    DecrypterPhase phase = DecrypterPhase::Target;
    std::int32_t required = 0, completed = 0;
    DecryptionOutcome outcome = DecryptionOutcome::Progress;
    bool operator==(const DecrypterState &) const = default;
};
struct DecrypterChange {
    DecrypterState before, after;
    std::optional<FileTargetPosition> target;
    bool pickup = false, retired = false;
    bool sourceMissing = false;
    bool work = false;
};
class DecrypterPresentationCommit {
  public:
    virtual ~DecrypterPresentationCommit() = default;
    virtual void publish() noexcept = 0;
};
class DecrypterPresentation {
  public:
    virtual ~DecrypterPresentation() = default;
    virtual bool active() const noexcept = 0;
    virtual std::unique_ptr<DecrypterPresentationCommit> prepare(const DecrypterChange &change) = 0;
    // Prepare affected bank views before calling publish once. Nothing after
    // that call may throw. The preview and callable last only for this call.
    virtual void publishFileBank(std::optional<std::string_view> address, const FileBank &preview,
                                 const std::function<void()> &publish) = 0;
};
} // namespace HackerElite
