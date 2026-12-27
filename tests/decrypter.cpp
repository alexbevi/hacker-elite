// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/decrypter.h"
#include <atomic>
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
void run(const std::filesystem::path &data, const std::filesystem::path &base, const std::filesystem::path &root) {
    const IcuData icu(data);
    const auto content = ContentSet::load({base}, &icu);
    DecrypterRule rule(content);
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
    std::cout << "Decrypter caller bounds, replacement outcomes, VM lifetime and publication guards passed\n";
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
