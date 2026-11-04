// SPDX-License-Identifier: GPL-3.0-or-later
#include "audio/un05_decoder.h"
#include "resources/detail.h"
#include <algorithm>
#include <iostream>
#include <stdexcept>

using namespace HackerElite;
namespace {
void require(bool ok, const char *why) {
    if (!ok)
        throw std::runtime_error(why);
}
template <class F> void rejects(F f) {
    try {
        f();
    } catch (const std::exception &) {
        return;
    }
    throw std::runtime_error("Expected tracker rejection");
}
std::vector<std::int16_t> read(Un05Decoder &decoder, std::size_t frames) {
    std::vector<std::int16_t> result(frames * 2);
    require(decoder.read(result) == frames, "Tracker did not return the requested frame block");
    return result;
}
void run(const std::vector<std::uint8_t> &first, const std::vector<std::uint8_t> &second) {
    rejects([] { Un05Decoder bad(0); });
    rejects([] { Un05Decoder bad(65536); });
    std::vector<std::int16_t> prefix;
    for (unsigned pass = 0; pass < 4; ++pass) {
        Un05Decoder decoder(48000);
        require(decoder.finished() && decoder.rate() == 48000, "Fresh tracker owns a playing module");
        rejects([&] { decoder.rewind(); });
        rejects([&] { decoder.info(); });
        decoder.replace(std::vector(first));
        require(!decoder.finished(), "UN05 fixture was not started");
        const auto info = decoder.info();
        require(info.channels == 1 && info.patterns == 1 && info.samples == 1, "Unexpected fixture geometry");
        const auto initial = read(decoder, 4096);
        require(std::any_of(initial.begin(), initial.end(), [](auto sample) { return sample != 0; }),
                "UN05 decoded silence");
        if (pass == 0)
            prefix = initial;
        else
            require(initial == prefix, "Recreated decoder retained old DSP state or registration");
        rejects([] { Un05Decoder concurrent(44100); });
        const auto next = read(decoder, 4096);
        decoder.rewind();
        require(read(decoder, 4096) == prefix && read(decoder, 4096) == next,
                "Rewind did not reset the stream exactly");
        decoder.rewind();
        auto split = read(decoder, 1024);
        auto rest = read(decoder, 3072);
        split.insert(split.end(), rest.begin(), rest.end());
        require(split == prefix, "PCM depends on caller block partition");
        decoder.replace(std::vector(second));
        require(read(decoder, 4096) != prefix, "Replacement retained old module samples");
        decoder.replace(std::vector(first));
        require(read(decoder, 4096) == prefix, "Replacement failed to reset decoder state");
        for (std::size_t cut : {std::size_t{0}, std::size_t{1}, std::size_t{4}, std::size_t{25}, std::size_t{305}}) {
            rejects([&] { decoder.replace({first.begin(), first.begin() + cut}); });
            require(decoder.finished(), "Failed replacement kept old music running");
            decoder.replace(std::vector(first));
        }
        if (pass == 0) {
            rejects([&] { decoder.replace(std::vector<std::uint8_t>(maxUn05Bytes + 1)); });
            require(decoder.finished(), "Oversized replacement kept old music running");
            decoder.replace(std::vector(first));
        }
        auto wrong = first;
        wrong[3] = '6';
        rejects([&] { decoder.replace(wrong); });
        require(decoder.finished(), "Wrong signature did not stop old music");
        decoder.replace(std::vector(first));
        std::vector<std::int16_t> odd(3);
        rejects([&] { decoder.read(odd); });
        std::vector<std::int16_t> huge((maxTrackerBlockFrames + 1) * 2);
        rejects([&] { decoder.read(huge); });
        require(!decoder.finished(), "Invalid read stopped the active module");
        std::vector<std::int16_t> block(4096 * 2);
        unsigned blocks = 0;
        while (!decoder.finished() && blocks++ < 100)
            require(decoder.read(block) == 4096, "Short finite-module read");
        require(decoder.finished() && blocks < 100, "Finite UN05 fixture did not finish");
        std::fill(block.begin(), block.end(), 123);
        require(decoder.read(block) == 0 && std::all_of(block.begin(), block.end(), [](auto x) { return x == 0; }),
                "Finished read returned stale PCM");
        decoder.rewind();
        require(read(decoder, 4096) == prefix, "Natural end could not rewind");
        decoder.stop();
        require(decoder.finished(), "Stop retained an active module");
        decoder.replace(std::vector(first));
    }
    Un05Decoder rate(22050);
    rate.replace(std::vector(first));
    require(read(rate, 4096) != prefix, "Output rate ignored");
    std::cout << "Owned UN05 input, exclusive backend, deterministic PCM/rewind, failed replacement, end and teardown "
                 "passed\n";
}
} // namespace
#ifdef _WIN32
int wmain(int argc, wchar_t **argv) {
#else
int main(int argc, char **argv) {
#endif
    try {
        if (argc != 3)
            return 2;
        run(Detail::readFile(std::filesystem::path(argv[1]), maxUn05Bytes),
            Detail::readFile(std::filesystem::path(argv[2]), maxUn05Bytes));
        return 0;
    } catch (const std::exception &e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
