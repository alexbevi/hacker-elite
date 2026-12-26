// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "game/session_random.h"
#include <memory>
#include <optional>
#include <string_view>

namespace HackerElite {
class BehaviorInstance;
class ContentSet;

using VoiceWaveHeights = std::array<int, 25>;

struct VoiceWaveSample {
    VoiceWaveHeights heights;
    SessionRandom random;
    double sampledAt;
};

class VoiceWaveformRule {
public:
    explicit VoiceWaveformRule(const ContentSet &content);
    ~VoiceWaveformRule();
    std::optional<VoiceWaveSample> sample(std::string_view phase, double now, double previous,
                                          const VoiceWaveHeights &heights, const SessionRandom &random);

private:
    struct Draft;
    Draft &draft();
    Draft *_draft = nullptr;
    std::unique_ptr<BehaviorInstance> _instance;
};

} // namespace HackerElite
