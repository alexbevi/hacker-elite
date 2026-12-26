// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/voice_waveform.h"
#include "content/content_set.h"
#include <bitset>
#include <cmath>

namespace HackerElite {
namespace {
constexpr auto target = "hacker-elite:voice.waveform";

void require(bool valid, const char *message) {
    if (!valid) throw std::runtime_error(message);
}

std::size_t index(const ScriptValue &value) {
    const auto slot = std::get<std::int64_t>(value);
    require(slot >= 1 && slot <= std::int64_t(std::tuple_size_v<VoiceWaveHeights>), "Voice waveform index is out of range");
    return static_cast<std::size_t>(slot - 1);
}
} // namespace

struct VoiceWaveformRule::Draft {
    const VoiceWaveHeights &previous;
    VoiceWaveSample frame;
    std::bitset<std::tuple_size_v<VoiceWaveHeights>> written{};
    std::size_t draws = 0;
};

VoiceWaveformRule::Draft &VoiceWaveformRule::draft() {
    require(_draft, "Voice waveform binding requires a sample");
    return *_draft;
}

VoiceWaveformRule::VoiceWaveformRule(const ContentSet &content) {
    using enum ScriptKind;
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    require(selected.requirements.contains("voice-waveform-v1") && !selected.declaration.stateSchema &&
                exports.size() == 1 && exports.contains("observe") &&
                exports.at("observe").arguments == std::vector{String, Number, Number, Integer} &&
                exports.at("observe").result == Boolean,
            "Voice waveform requires a stateless observation rule");
    _instance = content.activate(target, {
        {"height", {Integer}, Integer, [this](auto args) -> ScriptValue {
            return std::int64_t(draft().previous[index(args[0])]);
        }},
        {"draw", {Integer}, Integer, [this](auto args) -> ScriptValue {
            auto &sample = draft();
            const auto maximum = std::get<std::int64_t>(args[0]);
            require(sample.draws < sample.previous.size() && maximum >= 0 && maximum <= INT32_MAX,
                    "Invalid voice waveform draw");
            ++sample.draws;
            return std::int64_t(sample.frame.random.draw(0, static_cast<std::int32_t>(maximum)));
        }},
        {"sample", {Integer, Integer}, Nil, [this](auto args) -> ScriptValue {
            auto &sample = draft();
            const auto slot = index(args[0]);
            const auto height = std::get<std::int64_t>(args[1]);
            require(!sample.written.test(slot) && height >= 0 && height <= 40, "Invalid voice waveform sample");
            sample.frame.heights[slot] = static_cast<int>(height);
            sample.written.set(slot);
            return {};
        }},
    });
}

VoiceWaveformRule::~VoiceWaveformRule() = default;

std::optional<VoiceWaveSample> VoiceWaveformRule::sample(std::string_view phase, double now, double previous,
                                                        const VoiceWaveHeights &heights, const SessionRandom &random) {
    require(!_draft, "Voice waveform sampling is already running");
    Draft candidate{heights, {{}, random, std::trunc(now)}};
    _draft = &candidate;
    struct Reset {
        Draft *&draft;
        ~Reset() { draft = nullptr; }
    } reset{_draft};
    const std::array<ScriptValue, 4> args{std::string(phase), now, previous, std::int64_t(heights.size())};
    const auto sampled = std::get<bool>(_instance->invoke("observe", args));
    if (sampled) {
        require(candidate.written.all(), "Incomplete voice waveform frame");
        return std::move(candidate.frame);
    }
    require(candidate.written.none() && !candidate.draws, "Voice waveform frame was discarded");
    return std::nullopt;
}

} // namespace HackerElite
