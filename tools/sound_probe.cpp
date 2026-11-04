// SPDX-License-Identifier: GPL-3.0-or-later
#include "audio/wave_sample.h"
#include "content/sha256.h"
#include "resources/detail.h"
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>

#ifdef _WIN32
int wmain(int argc, wchar_t **argv) {
#else
int main(int argc, char **argv) {
#endif
    using namespace HackerElite;
    namespace fs = std::filesystem;
    try {
        if (argc != 3) {
            std::cerr << "Usage: hacker-elite-sound-probe INPUT_WAV OUTPUT_PCM\n";
            return 2;
        }
        const fs::path input(argv[1]), destination(argv[2]);
        std::error_code error;
        if (fs::equivalent(input, destination, error))
            throw std::invalid_argument("PCM output must differ from WAV input");
        const auto wave = decodeWave(Detail::readFile(input, maxWaveBytes));
        std::string pcm;
        pcm.reserve(wave.samples.size() * 2);
        for (const auto sample : wave.samples) {
            const auto bits = static_cast<std::uint16_t>(sample);
            pcm.push_back(static_cast<char>(bits & 255));
            pcm.push_back(static_cast<char>(bits >> 8));
        }
        std::ofstream output(destination, std::ios::binary);
        if (!output)
            throw std::runtime_error("Cannot open PCM output");
        output.write(pcm.data(), static_cast<std::streamsize>(pcm.size()));
        output.close();
        if (!output)
            throw std::runtime_error("Cannot finish PCM output");
        std::cout << nlohmann::json{{"rate", wave.rate},
                                    {"channels", wave.channels},
                                    {"format", "s16le"},
                                    {"frames", wave.samples.size() / wave.channels},
                                    {"sha256", ContentDetail::sha256(pcm)}}
                         .dump()
                  << '\n';
        return 0;
    } catch (const std::exception &error) {
        std::cerr << "Sound probe: " << error.what() << '\n';
        return 1;
    }
}
