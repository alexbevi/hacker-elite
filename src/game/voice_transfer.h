// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"
#include "scripts/extended_math.h"
#include <array>

namespace HackerElite {
// Download work candidates only. The analyser's controls, phases, source
// lifetime and checked file publication belong to its C++ controller.
class VoiceTransferRule {
  public:
    explicit VoiceTransferRule(const ContentSet &content, ScriptCancellation cancellation = {});
    VoiceTransferRule(const VoiceTransferRule &) = delete;
    VoiceTransferRule &operator=(const VoiceTransferRule &) = delete;
    std::int32_t required(std::int32_t size, std::int32_t modem, std::int32_t bandwidthLimit);
    // Required zero still needs one positive unit in the default provider.
    std::int32_t advance(std::int32_t required, std::int32_t completed, std::int32_t units);
    bool checkActive();

  private:
    std::int32_t invoke(std::string_view operation, const std::array<ScriptValue, 3> &arguments,
                        std::int32_t minimum, std::int32_t maximum);
    void fail() noexcept;
    ScriptCancellation _cancellation;
    ScriptExtendedMath _math;
    std::unique_ptr<BehaviorInstance> _instance;
    bool _failed = false;
};
} // namespace HackerElite
