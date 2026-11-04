// SPDX-License-Identifier: GPL-3.0-or-later
#include "audio/un05_decoder.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <mikmod.h>
#include <mutex>
#include <stdexcept>

namespace HackerElite {
namespace {
std::atomic_flag inUse = ATOMIC_FLAG_INIT;
std::once_flag registered;
struct Lease {
    Lease() {
        if (inUse.test_and_set())
            throw std::runtime_error("Tracker decoder already owned");
    }
    ~Lease() { inUse.clear(); }
    Lease(const Lease &) = delete;
    Lease &operator=(const Lease &) = delete;
};
} // namespace
struct Un05Decoder::State {
    Lease lease;
    unsigned sampleRate;
    bool initialized = false;
    MODULE *module = nullptr;
    std::vector<std::uint8_t> bytes;
    explicit State(unsigned rate) : sampleRate(rate) {
        if (rate < 8000 || rate > 65535)
            throw std::invalid_argument("Tracker rate must be 8000..65535 Hz");
        std::call_once(registered, [] {
            MikMod_RegisterDriver(&drv_nos);
            MikMod_RegisterLoader(&load_uni);
        });
    }
    ~State() {
        releaseModule();
        if (initialized)
            MikMod_Exit();
    }
    void releaseModule() {
        if (module) {
            Player_Stop();
            Player_Free(module);
            module = nullptr;
        }
    }
    void initialize() {
        if (initialized) {
            MikMod_Exit();
            initialized = false;
        }
        md_device = 1;
        md_mixfreq = static_cast<UWORD>(sampleRate);
        md_mode =
            DMODE_16BITS | DMODE_STEREO | DMODE_SURROUND | DMODE_SOFT_MUSIC | DMODE_SOFT_SNDFX | DMODE_NOISEREDUCTION;
        md_volume = md_musicvolume = md_sndfxvolume = 128;
        md_pansep = 128;
        md_reverb = 0;
        if (MikMod_Init(""))
            throw std::runtime_error("Tracker software mixer initialization failed");
        initialized = true;
    }
    void load() {
        initialize();
        module = Player_LoadMem(reinterpret_cast<const char *>(bytes.data()), static_cast<int>(bytes.size()), 64, 0);
        if (!module)
            throw std::runtime_error("UN05 decode failed");
        if (!module->numchn || module->numchn > 32 || !module->numpos || !module->numpat || !module->numtrk ||
            !module->numsmp) {
            releaseModule();
            throw std::runtime_error("UN05 has unsupported module geometry");
        }
        module->wrap = 0;
        Player_Start(module);
    }
};
Un05Decoder::Un05Decoder(unsigned rate) : _state(std::make_unique<State>(rate)) {}
Un05Decoder::~Un05Decoder() = default;
void Un05Decoder::stop() {
    _state->releaseModule();
    _state->bytes.clear();
}
void Un05Decoder::replace(std::vector<std::uint8_t> bytes) {
    stop();
    constexpr std::array<std::uint8_t, 4> signature{'U', 'N', '0', '5'};
    if (bytes.size() < signature.size() || bytes.size() > maxUn05Bytes ||
        !std::equal(signature.begin(), signature.end(), bytes.begin()))
        throw std::invalid_argument("Expected bounded UN05 input");
    _state->bytes = std::move(bytes);
    try {
        _state->load();
    } catch (...) {
        stop();
        throw;
    }
}
void Un05Decoder::rewind() {
    if (!_state->module)
        throw std::logic_error("Cannot rewind an unloaded tracker");
    _state->releaseModule();
    try {
        _state->load();
    } catch (...) {
        stop();
        throw;
    }
}
std::size_t Un05Decoder::read(std::span<std::int16_t> stereo) {
    if (stereo.size() % 2 || stereo.size() / 2 > maxTrackerBlockFrames)
        throw std::invalid_argument("Tracker block must contain bounded whole stereo frames");
    std::fill(stereo.begin(), stereo.end(), 0);
    if (stereo.empty() || finished())
        return 0;
    const auto expected = static_cast<ULONG>(stereo.size_bytes());
    const auto written = VC_WriteBytes(reinterpret_cast<SBYTE *>(stereo.data()), expected);
    if (written != expected)
        throw std::runtime_error("Tracker mixer returned a partial frame block");
    return stereo.size() / 2;
}
bool Un05Decoder::finished() const { return !_state->module || !Player_Active(); }
TrackerInfo Un05Decoder::info() const {
    if (!_state->module)
        throw std::logic_error("Tracker is not loaded");
    const auto &m = *_state->module;
    return {m.numchn, m.numpos, m.numpat, m.numins, m.numsmp};
}
unsigned Un05Decoder::rate() const { return _state->sampleRate; }
} // namespace HackerElite
