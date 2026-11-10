// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstdint>
#include <memory>
#include <span>
#include <vector>

namespace HackerElite {
inline constexpr std::size_t maxUn05Bytes = 32 * 1024 * 1024;
inline constexpr std::size_t maxTrackerBlockFrames = 16384;
struct TrackerInfo {
    unsigned channels, positions, patterns, instruments, samples;
};
class Un05Decoder {
public:
    // Device-free, one process-wide MikMod owner. Serialize all calls externally.
    // A second owner fails without touching the first. Rates are 8000..65535 Hz.
    explicit Un05Decoder(unsigned rate);
    ~Un05Decoder();
    Un05Decoder(const Un05Decoder &) = delete;
    Un05Decoder &operator=(const Un05Decoder &) = delete;
    // Stops/frees the previous module first, including when replacement fails.
    // Owns bytes for the module's lifetime and later rewind; accepts only UN05.
    void replace(std::vector<std::uint8_t> bytes);
    void stop();
    // Recreates the same module/mixer from owned input, resetting DSP state too.
    void rewind();
    // Interleaved native-endian signed-16 stereo. Returns frames, including a
    // silent tail if the song ends within this block. Later reads return zero.
    // Clears valid output; requires whole frames and at most the block limit.
    std::size_t read(std::span<std::int16_t> stereo);
    bool finished() const;
    TrackerInfo info() const;
    unsigned rate() const;

private:
    struct State;
    std::unique_ptr<State> _state;
};
} // namespace HackerElite
