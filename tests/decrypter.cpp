// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/decrypter.h"
#include <atomic>
#include <cmath>
#include <iostream>
#include <limits>
#include <source_location>

namespace {
using namespace HackerElite;
using Outcome = DecryptionOutcome;
void require(bool value, std::string_view why) {
    if (!value) throw std::runtime_error(std::string(why));
}
template<class F> void rejects(F operation, std::source_location at = std::source_location::current()) {
    try { operation(); }
    catch (const std::exception &why) {
        require(std::string_view(why.what()).find("decrypter-private-marker") == std::string_view::npos,
                "Provider diagnostic leaked private error text");
        return;
    }
    throw std::runtime_error("Expected rejection at line " + std::to_string(at.line()));
}
DecryptionProgress native(std::int32_t required, std::int32_t completed, std::int32_t units,
                          float version, std::int32_t encrypted) {
    // Retain the recovered per-unit loop independently of Lua's bulk arithmetic.
    for (std::int32_t i = 0; i < units; ++i) {
        completed += version > encrypted ? static_cast<std::int32_t>(version - encrypted) : 1;
        if (completed >= required) return {completed, version >= encrypted ? Outcome::Decrypted : Outcome::Failed};
    }
    return {completed, Outcome::Progress};
}
void run(const std::filesystem::path &data, const std::filesystem::path &base, const std::filesystem::path &root) {
    const IcuData icu(data);
    const auto content = ContentSet::load({base}, &icu);
    DecrypterRule rule(content);
    require(rule.required(0) == 0 && rule.required(1) == 90 && rule.required(3) == 270 &&
                rule.required(65536) == 5898240, "Native ninety-unit/GQ requirements differ");
    unsigned vectors = 0;
    for (const auto required : {0, 90, 270})
        for (const auto completed : {0, required ? required - 1 : 0, required})
            for (const float version : {1.f, 2.f, 7.f})
                for (const auto encrypted : {0, 1, 2, 7, 8, INT32_MAX})
                    for (const auto units : {0, 1, 13, 89, 90, 91, INT32_MAX}) {
                        require(rule.advance(required, completed, units, version, encrypted) ==
                                    native(required, completed, units, version, encrypted),
                                "Native unit order, overshoot or level outcome differs");
                        ++vectors;
                    }
    require(rule.advance(5898240, 0, INT32_MAX, 7, 0) == DecryptionProgress{5898242, Outcome::Decrypted} &&
                rule.advance(5898240, 0, INT32_MAX, 1, 7) == DecryptionProgress{5898240, Outcome::Failed} &&
                rule.advance(INT32_MAX, 0, INT32_MAX, 1, 1) == DecryptionProgress{INT32_MAX, Outcome::Decrypted},
            "Large allocations lost crossing-unit work or discarded a failure");
    require(rule.advance(90, 89, 1, 7, 0) == DecryptionProgress{96, Outcome::Decrypted},
            "Successful decryption clamped native overshoot");
    for (const float version : {.5f, 1.25f, 1.5f, 2.5f, 7.75f})
        for (const auto encrypted : {0, 1, 2, 7, 8})
            for (const auto required : {0, 90})
                require(rule.advance(required, 0, 17, version, encrypted) == native(required, 0, 17, version, encrypted),
                        "Fractional version difference was rounded or forced to one");
    require(rule.advance(90, 0, INT32_MAX, 1.25f, 1) == DecryptionProgress{0, Outcome::Progress} &&
                rule.advance(0, 0, 1, 1.25f, 1) == DecryptionProgress{0, Outcome::Decrypted},
            "Zero increment stalled a zero-sized job or completed positive required work");
    rejects([&] { rule.required(-1); }); rejects([&] { rule.required(65537); });
    rejects([&] { rule.advance(-1, 0, 0, 1, 0); }); rejects([&] { rule.advance(1, -1, 0, 1, 0); });
    rejects([&] { rule.advance(1, 0, -1, 1, 0); }); rejects([&] { rule.advance(1, 0, 0, 1, -1); });
    for (const float version : {0.f, -1.f, 1001.f, std::numeric_limits<float>::infinity(),
                               std::numeric_limits<float>::quiet_NaN()})
        rejects([&] { rule.advance(1, 0, 1, version, 0); });
    require(rule.checkActive() && rule.required(1) == 90, "Caller validation retired a healthy rule");
    const auto selected = [&](std::string_view name) { return ContentSet::load({base, root / name}, &icu); };
    {
        const auto content = selected("custom"); DecrypterRule custom(content);
        require(custom.required(3) == 9 && custom.advance(9, 0, 9, 1, 3) == DecryptionProgress{9, Outcome::Decrypted},
                "Selected cost/level policy fell back to the default");
    }
    for (const auto name : {"suppress", "early", "hold", "fail"}) {
        const auto content = selected(name); DecrypterRule custom(content);
        const auto result = custom.advance(9, 0, 0, 1, 7);
        if (name == std::string_view("suppress"))
            require(custom.required(3) == 0 &&
                        custom.advance(0, 0, INT32_MAX, 1, 7) == DecryptionProgress{0, Outcome::Progress},
                    "C++ inferred completion from zero required work");
        if (name == std::string_view("early"))
            require(result == DecryptionProgress{0, Outcome::Decrypted}, "C++ imposed the native version/work predicate");
        if (name == std::string_view("hold"))
            require(result == DecryptionProgress{10, Outcome::Progress}, "C++ inferred completion above required work");
        if (name == std::string_view("fail"))
            require(custom.advance(9, 0, 0, 7, 0) == DecryptionProgress{0, Outcome::Failed},
                    "C++ overrode a selected failure");
    }
    {
        const auto content = selected("fresh"); DecrypterRule custom(content);
        require(custom.required(3) == 1 && custom.required(3) == 1 &&
                    custom.advance(9, 0, 1, 1, 0) == DecryptionProgress{1, Outcome::Progress} &&
                    custom.advance(9, 0, 1, 1, 0) == DecryptionProgress{1, Outcome::Progress},
                "Decrypter export calls retained VM locals");
    }
    for (const auto name : {"feature", "schema", "signature", "extra-export"}) rejects([&] {
        const auto content = selected(name); DecrypterRule invalid(content);
    });
    for (const auto name : {"required-negative", "required-overflow", "required-type", "required-host", "module-host"}) {
        const auto content = selected(name); DecrypterRule broken(content);
        rejects([&] { broken.required(3); }); require(!broken.checkActive(), "Failed required-work provider stayed active");
        rejects([&] { broken.advance(90, 0, 1, 1, 0); });
    }
    for (const auto name : {"missing", "duplicate", "negative", "overflow", "unknown", "outcome-type", "result",
                           "late-error", "random", "budget", "heap", "module-host"}) {
        const auto content = selected(name); DecrypterRule broken(content);
        rejects([&] { broken.advance(90, 0, 1, 1, 0); }); require(!broken.checkActive(), "Failed progress provider stayed active");
        rejects([&] { broken.required(3); });
    }
    auto token = std::make_shared<std::atomic_bool>(false);
    DecrypterRule cancelled(content, token); require(cancelled.required(1) == 90, "Cancellable required-work query failed");
    token->store(true); rejects([&] { cancelled.advance(90, 0, 1, 1, 0); });
    require(!cancelled.checkActive(), "Cancelled decryption owner remained active");
    std::cout << vectors << " native decryption vectors, fractional/large work, custom outcomes and guards passed\n";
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
    } catch (const std::exception &why) { std::cerr << why.what() << '\n'; return 1; }
}
