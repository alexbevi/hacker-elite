// SPDX-License-Identifier: GPL-3.0-or-later
#include "debug/log.h"
#include <cstdio>
#include <exception>
#include <stdexcept>
#include <thread>

int main(int argc, char **argv) {
    using namespace HackerElite::Debug;
    try {
        auto arguments = parseArguments(std::vector<std::string>(argv, argv + argc));
        configure(arguments.configuration);
        if (arguments.remaining.size() != 2) return 2;
        const auto &mode = arguments.remaining[1];
        if (mode == "--emit") {
            for (const auto &entry : registry())
                for (unsigned level = 1; level <= maxLevel; ++level)
                    HE_DEBUG(level, entry.component, "event-%u", level);
        } else if (mode == "--lazy") {
            unsigned evaluated = 0;
            HE_DEBUG(1, Component::General, "argument-%u", ++evaluated);
            std::printf("%u\n", evaluated);
        } else if (mode == "--threads") {
            std::vector<std::thread> threads;
            for (unsigned worker = 0; worker < 4; ++worker)
                threads.emplace_back([worker] {
                    for (unsigned event = 0; event < 20; ++event)
                        HE_DEBUG(1, Component::General, "worker-%u event-%u", worker, event);
                });
            for (auto &thread : threads) thread.join();
        } else if (mode == "--escape") {
            writeText(Component::General, 1, std::string_view("first\nsecond\t\0x", 15));
        } else if (mode == "--error") {
            writeError(Component::SaveLoad, "Could not save\nRetry");
        } else if (mode == "--throwing") {
            HE_DEBUG(1, Component::General, "%d", []() -> int { throw std::runtime_error("diagnostic argument"); }());
            std::puts("continued");
        } else if (mode == "--long") {
            const std::string message(maxMessageBytes * 2, 'x');
            HE_DEBUG(1, Component::General, "%s", message.c_str());
        } else if (mode == "--utf8") {
            writeText(Component::General, 1, std::string(maxMessageBytes - 1, 'x') + "\xc3\xa9");
        } else return 2;
        return 0;
    } catch (const std::exception &error) {
        std::fprintf(stderr, "%s\n", error.what());
        return 1;
    }
}
