// SPDX-License-Identifier: GPL-3.0-or-later
#include "debug/log.h"
#include "content/content_set.h"
#include <array>
#include <cstdio>
#include <exception>

int main(int argc, char **argv) {
    using namespace HackerElite;
    try {
        auto arguments = Debug::parseArguments(std::vector<std::string>(argv, argv + argc));
        Debug::configure(arguments.configuration);
        if (arguments.remaining.size() < 2) return 2;
        std::vector<std::filesystem::path> paths;
        for (std::size_t i = 1; i < arguments.remaining.size(); ++i) paths.emplace_back(arguments.remaining[i]);
        const auto content = ContentSet::load(paths);
        const auto instance = content.activate("org.example.flow:sample.flow");
        const std::array<ScriptValue, 1> values{std::int64_t{7}};
        const auto result = std::get<std::int64_t>(instance->invoke("start", values));
        HE_DEBUG(2, Debug::Component::Mission, "Host checked result=%lld", static_cast<long long>(result));
        std::printf("%s %lld\n", content.sha256().c_str(), static_cast<long long>(result));
        return result == 8 ? 0 : 1;
    } catch (const std::exception &error) {
        std::fprintf(stderr, "%s\n", error.what());
        return 1;
    }
}
