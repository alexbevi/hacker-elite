// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"
#include "scripts/extended_math.h"
#include <array>
#include <optional>

namespace HackerElite {
struct VoiceTransferProgress {
    bool complete = false;
    std::optional<std::int32_t> percentage;
};

// Work and progress candidates are evaluated for one captured download.
class VoiceTransferRule {
  public:
    explicit VoiceTransferRule(const ContentSet &content, ScriptCancellation cancellation = {});
    VoiceTransferRule(const VoiceTransferRule &) = delete;
    VoiceTransferRule &operator=(const VoiceTransferRule &) = delete;
    std::int32_t required(std::int32_t size, std::int32_t modem, std::int32_t bandwidthLimit);
    // Required zero still needs one positive unit in the default provider.
    std::int32_t advance(std::int32_t required, std::int32_t completed, std::int32_t units);
    VoiceTransferProgress progress(std::int32_t required, std::int32_t completed, std::int32_t units);
    bool checkActive();

  private:
    std::int32_t invoke(std::string_view operation, const std::array<ScriptValue, 3> &arguments,
                        std::int32_t minimum, std::int32_t maximum);
    void fail() noexcept;
    ScriptCancellation _cancellation;
    ScriptExtendedMath _math;
    std::unique_ptr<BehaviorInstance> _instance;
    std::unique_ptr<BehaviorInstance> _progressRule;
    std::optional<std::int32_t> *_percentage = nullptr;
    bool _failed = false;
};
} // namespace HackerElite
