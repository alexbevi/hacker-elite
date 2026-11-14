// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/file_deleter.h"
#include <atomic>
#include <iostream>
#include <source_location>

namespace {
using namespace HackerElite;
void require(bool value, std::string_view why) {
    if (!value) throw std::runtime_error(std::string(why));
}
template <class F> void rejects(F operation, std::source_location at = std::source_location::current()) {
    try { operation(); }
    catch (const std::exception &why) {
        require(std::string_view(why.what()).find("deleter-private-marker") == std::string_view::npos,
                "Provider diagnostic leaked private error text");
        return;
    }
    throw std::runtime_error("Expected rejection at line " + std::to_string(at.line()));
}
void run(const std::filesystem::path &data, const std::filesystem::path &base, const std::filesystem::path &root) {
    const IcuData icu(data);
    const auto content = ContentSet::load({base}, &icu);
    FileDeleterRule rule(content);
    require(rule.required(0) == 0 && rule.required(1) == 9 && rule.required(3) == 27 &&
                rule.required(65536) == 589824, "Native nine-unit/GQ requirements differ");
    require(rule.advance(0, 0, 0) == FileDeletionProgress{0, false}, "Zero-size deletion consumed no work");
    require(rule.advance(0, 0, 1) == FileDeletionProgress{1, true}, "Zero-size deletion lost its first work unit");
    require(rule.advance(27, 0, 0) == FileDeletionProgress{0, false} &&
                rule.advance(27, 26, 0) == FileDeletionProgress{26, false}, "Zero allocation advanced deletion");
    auto chunked = rule.advance(27, 0, 26);
    require(chunked == FileDeletionProgress{26, false}, "Deletion completed before the boundary");
    require(rule.advance(27, chunked.completed, 1) == FileDeletionProgress{27, true} &&
                rule.advance(27, 0, INT32_MAX) == FileDeletionProgress{27, true}, "Boundary/overrun work differs");
    require(rule.advance(INT32_MAX, INT32_MAX - 1, INT32_MAX) == FileDeletionProgress{INT32_MAX, true},
            "Large work wrapped before completion");
    rejects([&] { rule.required(-1); }); rejects([&] { rule.required(65537); });
    rejects([&] { rule.advance(-1, 0, 0); }); rejects([&] { rule.advance(1, -1, 0); });
    rejects([&] { rule.advance(1, 2, 0); }); rejects([&] { rule.advance(1, 0, -1); });
    require(rule.checkActive() && rule.required(1) == 9, "Caller validation poisoned a live rule");
    {
        const auto custom = ContentSet::load({base, root / "custom"}, &icu);
        FileDeleterRule selected(custom);
        require(selected.required(3) == 7 && selected.advance(7, 0, 2) == FileDeletionProgress{6, false} &&
                    selected.advance(7, 6, 1) == FileDeletionProgress{7, true},
                "Selected work policy fell back to native cost/progress");
    }
    {
        const auto custom = ContentSet::load({base, root / "suppress"}, &icu);
        FileDeleterRule selected(custom);
        require(selected.required(3) == 0 && selected.advance(0, 0, INT32_MAX) == FileDeletionProgress{0, false},
                "C++ inferred a delete outcome from custom zero required work");
    }
    {
        const auto custom = ContentSet::load({base, root / "early"}, &icu);
        FileDeleterRule selected(custom);
        require(selected.required(3) == 99 && selected.advance(99, 0, 0) == FileDeletionProgress{0, true},
                "C++ imposed the default completion predicate on a replacement");
    }
    {
        const auto custom = ContentSet::load({base, root / "fresh"}, &icu);
        FileDeleterRule selected(custom);
        require(selected.required(3) == 1 && selected.required(3) == 1 &&
                    selected.advance(9, 0, 1) == FileDeletionProgress{1, false} &&
                    selected.advance(9, 0, 1) == FileDeletionProgress{1, false}, "Export calls retained VM locals");
    }
    for (const auto name : {"feature", "schema", "signature", "extra-export"}) rejects([&] {
        const auto custom = ContentSet::load({base, root / name}, &icu);
        FileDeleterRule selected(custom);
    });
    for (const auto name : {"required-negative", "required-overflow", "required-type", "required-host", "module-host"}) {
        const auto custom = ContentSet::load({base, root / name}, &icu);
        FileDeleterRule selected(custom);
        rejects([&] { selected.required(3); });
        require(!selected.checkActive(), "Failed required-work provider remained active");
        rejects([&] { selected.advance(9, 0, 1); });
    }
    for (const auto name : {"missing", "duplicate", "negative", "overflow", "extent", "flag-type", "result",
                            "late-error", "random", "budget", "heap", "module-host"}) {
        const auto custom = ContentSet::load({base, root / name}, &icu);
        FileDeleterRule selected(custom);
        rejects([&] { selected.advance(9, 0, 1); });
        require(!selected.checkActive(), "Failed progress provider remained active");
        rejects([&] { selected.required(3); });
    }
    auto cancellation = std::make_shared<std::atomic_bool>(false);
    FileDeleterRule cancelled(content, cancellation);
    require(cancelled.required(1) == 9, "Initial cancellable query failed");
    cancellation->store(true);
    rejects([&] { cancelled.advance(9, 0, 1); });
    require(!cancelled.checkActive(), "Cancelled rule remained active");
    std::cout << "Native/custom deletion work, zero/boundary allocations, failures and cancellation passed\n";
}
}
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
