// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/voice_transfer.h"
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>
#include <source_location>

namespace {
using namespace HackerElite;
void require(bool ok, const char *message) {
    if (!ok) throw std::runtime_error(message);
}
template <class F>
void rejects(F operation, std::string_view part = {}, std::source_location at = std::source_location::current()) {
    try {
        operation();
    } catch (const std::exception &why) {
        const std::string_view message(why.what());
        require(message.find("voice-transfer-private") == message.npos, "Provider diagnostic leaked private text");
        require(message.find(part) != message.npos, "Wrong voice transfer rejection");
        return;
    }
    throw std::runtime_error("Expected rejection at line " + std::to_string(at.line()));
}
void run(const std::filesystem::path &data, const std::filesystem::path &base, const std::filesystem::path &root) {
    const IcuData icu(data);
    const auto content = ContentSet::load({base}, &icu);
    VoiceTransferRule rule(content);
    std::ifstream input(root / "reference.json");
    const auto references = nlohmann::json::parse(input);
    for (const auto &row : references)
        require(rule.required(row.at("size").get<std::int32_t>(), row.at("modem").get<std::int32_t>(),
                              row.at("limit").get<std::int32_t>()) == row.at("required").get<std::int32_t>(),
                "Native extended work count differs");
    // Compare batches with the native increment-then-test loop, including
    // zero required work and a budget larger than the remaining download.
    for (const int required : {0, 1, 2, 3, 7, 105, 270}) {
        for (int completed = 0; completed < std::max(1, required); ++completed) {
            for (const int units : {0, 1, 2, 3, 17, 300}) {
                int expected = completed;
                for (int used = 0; used < units; ++used) {
                    ++expected;
                    if (expected >= required) break;
                }
                require(rule.advance(required, completed, units) == expected, "Native per-unit completion differs");
            }
        }
    }
    require(rule.advance(INT32_MAX, INT32_MAX - 1, INT32_MAX) == INT32_MAX,
            "Large work batch overflowed completion");
    require(rule.advance(0, 0, 0) == 0 && rule.advance(0, 0, INT32_MAX) == 1,
            "Zero required work lost its first positive unit");
    for (const auto &operation : std::array<std::function<void()>, 10>{
             [&] { rule.required(-1, 1, 1); },
             [&] { rule.required(65537, 1, 1); }, [&] { rule.required(1, 0, 1); },
             [&] { rule.required(1, 100001, 1); }, [&] { rule.required(1, 1, 0); },
             [&] { rule.advance(-1, 0, 1); }, [&] { rule.advance(1, -1, 1); },
             [&] { rule.advance(1, 0, -1); }, [&] { rule.advance(1, 1, 1); },
             [&] { rule.advance(0, 1, 1); }})
        rejects(operation);
    require(rule.checkActive() && rule.required(7, 3, INT32_MAX) == 105,
            "Invalid caller facts retired a healthy provider");

    const auto replacement = ContentSet::load({base, root / "custom"}, &icu);
    VoiceTransferRule custom(replacement);
    require(custom.required(7, 3, INT32_MAX) == 3 && custom.advance(3, 0, 1) == 2,
            "Selected custom work fell back to default");
    require(custom.advance(3, 2, 1) == 3 && rule.required(7, 3, INT32_MAX) == 105,
            "Custom selection contaminated the default");
    for (const auto variant : {"zero", "maximum"}) {
        const auto selected = ContentSet::load({base, root / variant}, &icu);
        VoiceTransferRule boundary(selected);
        const auto required = boundary.required(7, 3, INT32_MAX);
        require(required == (std::string_view(variant) == "zero" ? 0 : INT32_MAX), "Custom work bound was replaced");
        require(boundary.advance(required, 0, 0) == std::max(1, required),
                "Custom completion was silently constrained to native timing");
    }
    for (const auto variant : {"negative", "large", "type", "error", "budget", "heap", "rng", "clock"}) {
        const auto selected = ContentSet::load({base, root / variant}, &icu);
        for (const bool loading : {false, true}) {
            VoiceTransferRule broken(selected);
            rejects([&] {
                if (loading) broken.required(7, 3, INT32_MAX);
                else broken.advance(3, 1, 1);
            }, "org.example.flow");
            require(!broken.checkActive(), "Failed provider stayed active");
            rejects([&] { broken.required(7, 3, INT32_MAX); }, "inactive");
        }
    }
    for (const auto variant : {"regress", "extent", "advance-math", "stale-math"}) {
        const auto selected = ContentSet::load({base, root / variant}, &icu);
        VoiceTransferRule broken(selected);
        require(broken.required(7, 3, INT32_MAX) == 3, "Setup failed before advance-only rejection");
        rejects([&] { broken.advance(3, 1, 1); }, "org.example.flow");
        require(!broken.checkActive(), "Invalid advance did not retire provider");
    }
    for (const auto variant : {"signature", "schema", "feature", "extra", "module-host"})
        rejects([&] {
            const auto selected = ContentSet::load({base, root / variant}, &icu);
            VoiceTransferRule invalid(selected);
        });
    auto cancellation = std::make_shared<std::atomic_bool>(false);
    VoiceTransferRule cancelled(content, cancellation);
    cancellation->store(true);
    rejects([&] { cancelled.required(7, 3, INT32_MAX); }, "inactive");
    require(!cancelled.checkActive(), "Cancelled provider stayed active");
    std::cout << references.size() << " native work vectors, per-unit completion, custom selection and failures passed\n";
}
} // namespace
#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
#else
int main(int argc, char *argv[]) {
#endif
    try {
        if (argc != 4) return 2;
        run(std::filesystem::path(argv[1]), std::filesystem::path(argv[2]), std::filesystem::path(argv[3]));
        return 0;
    } catch (const std::exception &why) {
        std::cerr << why.what() << '\n';
        return 1;
    }
}
