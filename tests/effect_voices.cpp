// SPDX-License-Identifier: GPL-3.0-or-later
#include "audio/effect_voices.h"
#include "resources/detail.h"
#include <algorithm>
#include <iostream>
#include <stdexcept>

using namespace HackerElite;
namespace {
void require(bool ok, const char *message) {
    if (!ok)
        throw std::runtime_error(message);
}
template <class F> void rejects(F f) {
    try {
        f();
    } catch (const std::exception &) {
        return;
    }
    throw std::runtime_error("Expected WAV/effects rejection");
}
EffectVoice play(EffectVoices &voices, std::string_view key) {
    const auto handle = voices.play(key);
    require(handle.has_value(), "Expected an available effect voice");
    return *handle;
}
void run(const std::vector<std::uint8_t> &mono, const std::vector<std::uint8_t> &other,
         const std::vector<std::uint8_t> &stereo, const std::vector<std::uint8_t> &large) {
    for (unsigned pass = 0; pass < 4; ++pass) {
        EffectVoices voices;
        require(!voices.play("missing"), "Uncached effect started");
        {
            auto temporary = mono;
            voices.load("click", temporary);
        }
        voices.load("digit", mono);
        auto a = play(voices, "click");
        std::vector<std::int16_t> output(2);
        require(voices.read(a, output) == 2 && output == std::vector<std::int16_t>{-32768, -16384},
                "Unsigned PCM conversion or source lifetime changed");
        auto b = play(voices, "click");
        require(a != b, "Overlapping effects share a voice");
        require(voices.read(b, output) == 2 && output[0] == -32768, "New voice inherited an old cursor");
        for (std::size_t i = 0; i < 64; ++i)
            voices.load("extra" + std::to_string(i), other);
        require(voices.read(a, output) == 2 && output == std::vector<std::int16_t>{0, 16384},
                "Cache growth invalidated active PCM or cursor");
        require(voices.read(b, output) == 2 && output[0] == 0, "Independent cursor changed");
        rejects([&] { voices.load("click", std::span(mono).first(12)); });
        auto c = play(voices, "digit");
        require(voices.info(b).has_value(), "Failed replacement stopped an old effect");
        voices.load("click", other);
        require(!voices.info(a) && !voices.info(b) && voices.info(c), "Replacement stopped the wrong voices");
        auto replacement = play(voices, "click");
        voices.stop(a);
        require(voices.info(replacement).has_value(), "Stale stop cancelled a reused slot");
        std::fill(output.begin(), output.end(), 123);
        require(voices.read(a, output) == 0 && output == std::vector<std::int16_t>{0, 0}, "Stale read returned PCM");
        output.resize(9);
        require(voices.read(replacement, output) == 5 && output[0] == 8192 && output[4] == -1 &&
                    std::all_of(output.begin() + 5, output.end(), [](auto x) { return x == 0; }),
                "Signed PCM or single-shot tail changed");
        require(!voices.info(replacement), "Naturally completed voice retained a slot");
        voices.stopAll();
        require(!voices.info(c), "Stop-all retained effect ownership");
        std::vector<EffectVoice> full;
        for (std::size_t i = 0; i < effectVoiceCount; ++i)
            full.push_back(play(voices, i % 2 ? "click" : "digit"));
        require(!voices.play("click"), "Full pool stole an active voice");
        voices.stop(full[7]);
        auto reused = play(voices, "digit");
        require(reused.slot == full[7].slot && reused != full[7], "Freed slot did not get a fresh handle");
        voices.stop(full[7]);
        require(voices.info(reused).has_value(), "Old generation stopped a new voice");
        voices.stopAll();
        voices.load("stereo", stereo);
        auto s = play(voices, "stereo");
        require(voices.info(s)->channels == 2 && voices.info(s)->rate == 44100, "Stereo geometry changed");
        std::vector<std::int16_t> odd(3), oversized((maxEffectBlockFrames + 1) * 2);
        rejects([&] { voices.read(s, odd); });
        rejects([&] { voices.read(s, oversized); });
        output.resize(4);
        require(voices.read(s, output) == 2 && output == std::vector<std::int16_t>{100, -100, 200, -200},
                "Stereo interleaving or rejected-read cursor changed");
        require(voices.read(s, output) == 1 && output == std::vector<std::int16_t>{300, -300, 0, 0},
                "Stereo end did not preserve whole frames and clear its tail");
        require(!voices.info(s), "Stereo natural end kept a slot");
        voices.stopAll();
        for (std::size_t i = 64; i < maxEffectSamples - 3; ++i)
            voices.load("extra" + std::to_string(i), other);
        rejects([&] { voices.load("overflow", other); });
        voices.load("digit", other);
        play(voices, "digit");
    }
    EffectVoices bounded;
    for (unsigned i = 0; i < 8; ++i)
        bounded.load(std::to_string(i), large);
    auto retained = play(bounded, "0");
    rejects([&] { bounded.load("over-budget", large); });
    require(bounded.info(retained).has_value(), "Budget failure stopped active PCM");
    bounded.load("0", large);
    require(!bounded.info(retained), "Budget-neutral replacement failed to replace old PCM");
    std::cout
        << "Owned PCM, independent voices, bounded cache, selective replacement, exhaustion and stale handles passed\n";
}
} // namespace
#ifdef _WIN32
int wmain(int argc, wchar_t **argv) {
#else
int main(int argc, char **argv) {
#endif
    try {
        if (argc != 5)
            return 2;
        run(Detail::readFile(std::filesystem::path(argv[1]), maxWaveBytes),
            Detail::readFile(std::filesystem::path(argv[2]), maxWaveBytes),
            Detail::readFile(std::filesystem::path(argv[3]), maxWaveBytes),
            Detail::readFile(std::filesystem::path(argv[4]), maxWaveBytes));
        return 0;
    } catch (const std::exception &e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
