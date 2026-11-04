// SPDX-License-Identifier: GPL-3.0-or-later
#include "audio/un05_decoder.h"
#include "content/sha256.h"
#include "resources/detail.h"
#include <algorithm>
#include <charconv>
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>

#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
#else
int main(int argc, char *argv[]) {
#endif
    namespace fs = std::filesystem;
    using namespace HackerElite;
    try {
        if (argc < 3 || argc > 5) {
            std::cerr << "Usage: hacker-elite-music-probe INPUT_UNI OUTPUT_PCM [FRAMES [RATE]]\n";
            return 2;
        }
        const auto number = [&](int index, unsigned fallback) {
            if (argc <= index)
                return fallback;
            const auto encoded = fs::path(argv[index]).u8string();
            const std::string text(encoded.begin(), encoded.end());
            unsigned value = 0;
            const auto result = std::from_chars(text.data(), text.data() + text.size(), value);
            if (result.ec != std::errc{} || result.ptr != text.data() + text.size())
                throw std::invalid_argument("Expected an unsigned decimal value");
            return value;
        };
        const auto rate = number(4, 48000), requested = number(3, 48000);
        Un05Decoder decoder(rate);
        if (!requested || requested > 30u * rate)
            throw std::invalid_argument("Probe frame count must be within 30 seconds");
        const fs::path input(argv[1]), destination(argv[2]);
        std::error_code error;
        if (fs::equivalent(input, destination, error))
            throw std::invalid_argument("PCM output must differ from module input");
        decoder.replace(Detail::readFile(input, maxUn05Bytes));
        const auto info = decoder.info();
        std::vector<std::uint8_t> pcm;
        pcm.reserve(static_cast<std::size_t>(requested) * 4);
        std::vector<std::int16_t> block(4096 * 2);
        std::size_t frames = 0, nonzero = 0;
        while (frames < requested && !decoder.finished()) {
            const auto count = std::min<std::size_t>(4096, requested - frames);
            const auto got = decoder.read(std::span(block).first(count * 2));
            if (!got)
                break;
            for (const auto sample : std::span(block).first(got * 2)) {
                nonzero += sample != 0;
                const auto value = static_cast<std::uint16_t>(sample);
                pcm.push_back(static_cast<std::uint8_t>(value));
                pcm.push_back(static_cast<std::uint8_t>(value >> 8));
            }
            frames += got;
        }
        std::ofstream output(destination, std::ios::binary);
        if (!output)
            throw std::runtime_error("Cannot open PCM output");
        output.write(reinterpret_cast<const char *>(pcm.data()), static_cast<std::streamsize>(pcm.size()));
        output.close();
        if (!output)
            throw std::runtime_error("Cannot finish PCM output");
        std::cout << nlohmann::json{{"rate", rate},
                                    {"channels", 2},
                                    {"format", "s16le"},
                                    {"frames", frames},
                                    {"nonzero_samples", nonzero},
                                    {"finished", decoder.finished()},
                                    {"sha256",
                                     ContentDetail::sha256({reinterpret_cast<const char *>(pcm.data()), pcm.size()})},
                                    {"module",
                                     {{"channels", info.channels},
                                      {"positions", info.positions},
                                      {"patterns", info.patterns},
                                      {"instruments", info.instruments},
                                      {"samples", info.samples}}}}
                         .dump()
                  << '\n';
        return 0;
    } catch (const std::exception &error) {
        std::cerr << "Music probe: " << error.what() << '\n';
        return 1;
    }
}
