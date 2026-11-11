// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/file_copier.h"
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
        const std::string_view text(why.what());
        require(text.find("copier-private-marker") == text.npos, "Diagnostic leaked provider error text");
        require(text.find(part) != text.npos, "Unexpected File Copier rejection");
        return;
    }
    throw std::runtime_error("Expected File Copier rejection at line " + std::to_string(at.line()));
}
void run(const std::filesystem::path &data, const std::filesystem::path &base, const std::filesystem::path &root,
         const std::filesystem::path &example) {
    const IcuData icu(data);
    const auto content = ContentSet::load({base}, &icu);
    FileCopierRule rule(content);
    const FileCopierSource none{}, local{true, false, true}, remote{true, true, true};
    const FileCopierTarget file{FileCopierTargetKind::Bank, true, false, 6},
        free{FileCopierTargetKind::Bank, false, true, 0};
    const FileCopierBandwidth bandwidth{1, 10};
    std::ifstream input(root / "reference.json");
    const auto references = nlohmann::json::parse(input);
    for (const auto &r : references) {
        const FileCopierTarget target{FileCopierTargetKind::Bank, true, false, r.at("size").get<std::int32_t>()};
        const FileCopierBandwidth speed{r.at("modem").get<std::int32_t>(), r.at("limit").get<std::int32_t>()};
        const auto expected = r.at("required").get<std::int32_t>();
        const auto result = rule.target({}, none, target, speed);
        require(result.action == FileCopierAction::BindSource &&
                    result.state == FileCopierState{FileCopierPhase::Source, expected, 0},
                "Native work conversion or target phase differs");
    }
    const auto zero = rule.target({}, none, {FileCopierTargetKind::Bank, true, false, 1}, {100000, 100000});
    auto zeroTick = rule.advance(zero.state, remote, {INT32_MAX, true, true});
    require(zeroTick.state == FileCopierState{FileCopierPhase::Downloading, 0, 0},
            "Zero work skipped its first phase transition");
    zeroTick = rule.advance(zeroTick.state, remote, {INT32_MAX, true, true});
    require(zeroTick.state == FileCopierState{FileCopierPhase::Destination, 0, 1},
            "Zero work lost the native first positive unit");
    const auto target = rule.target({}, none, file, bandwidth);
    require(target.state.required == 270 && target.action == FileCopierAction::BindSource,
            "Default target lost source/work setup");
    const auto state = target.state;
    auto result = rule.target(state, remote, free, bandwidth);
    require(result.state == state && result.action == FileCopierAction::None, "Free row replaced a pending source");
    result = rule.advance(state, {true, true, false}, {INT32_MAX, false, false});
    require(result.state == state && result.action == FileCopierAction::None,
            "Hidden copy advanced or checked disconnected source");
    result = rule.advance(state, {true, true, false}, {INT32_MAX, true, false});
    const FileCopierState downloading{FileCopierPhase::Downloading, 270, 0};
    require(result.state == downloading && result.action == FileCopierAction::None,
            "First Tick did more than enter downloading");
    result = rule.advance(downloading, remote, {0, true, true});
    require(result.state == downloading && result.action == FileCopierAction::None,
            "Zero units advanced valid download");
    result = rule.advance(downloading, remote, {269, true, true});
    require(result.state == FileCopierState{FileCopierPhase::Downloading, 270, 269},
            "Partial work changed completion boundary");
    result = rule.advance(result.state, remote, {INT32_MAX, true, true});
    const FileCopierState ready{FileCopierPhase::Destination, 270, 270};
    require(result.state == ready && result.action == FileCopierAction::None,
            "Work crossed completion or reset in the same Tick");
    for (const auto source : {FileCopierSource{true, true, false}, remote}) {
        require(rule.advance(downloading, source, {0, true, false}).action == FileCopierAction::Retire,
                "Remote disconnect did not retire before work");
        require(rule.advance(ready, source, {0, true, false}).action == FileCopierAction::Retire,
                "Remote ready state survived observed disconnect");
    }
    require(rule.advance(downloading, {true, false, false}, {0, true, true}).action == FileCopierAction::Retire,
            "Missing source did not retire before zero-work return");
    require(rule.advance(ready, {true, false, false}, {0, true, false}).action == FileCopierAction::None,
            "Ready Tick checked source data before placement");
    require(rule.advance(ready, {true, true, false}, {0, true, true}).action == FileCopierAction::None,
            "Connected ready state prematurely read source data");
    require(rule.target(ready, {true, true, false}, {}, bandwidth).action == FileCopierAction::Retire,
            "Missing source was not checked before target type");
    require(rule.target(ready, local, file, bandwidth).action == FileCopierAction::None,
            "Occupied destination succeeded");
    result = rule.target(ready, local, free, bandwidth);
    const FileCopierState stored{FileCopierPhase::Stored, 270, 270};
    require(result.state == stored && result.action == FileCopierAction::Store,
            "Valid placement did not request one store");
    require(rule.target(ready, local, {FileCopierTargetKind::Message, false, false, 0}, bandwidth).action ==
                FileCopierAction::Attach,
            "Native message attachment branch is missing");
    require(rule.target(ready, local, {}, bandwidth).action == FileCopierAction::None,
            "Wrong target type changed ready copy");
    require(rule.advance(stored, local, {10, false, false}).state == stored, "Hidden stored copy reset");
    result = rule.advance(stored, local, {0, true, false});
    require(result.state == FileCopierState{} && result.action == FileCopierAction::ClearSource,
            "Stored copy did not reset on its next visible Tick");
    require(rule.advance({}, none, {INT32_MAX, true, false}).state == FileCopierState{},
            "Unbound source invented progress");
    require(rule.target(downloading, remote, file, bandwidth).state == downloading,
            "Target changed an active download");
    rejects([&] { rule.advance(downloading, none, {1, true, true}); });
    rejects([&] { rule.target({}, none, file, {0, 1}); });
    rejects([&] { rule.advance({}, none, {-1, true, true}); });
    require(rule.checkActive(), "Invalid caller facts retired selected instance");

    const auto customContent = ContentSet::load({base, example}, &icu);
    FileCopierRule custom(customContent);
    require(custom.target({}, none, file, bandwidth).state.required == 135,
            "Custom work was replaced by native default");
    require(custom.target({}, none, {FileCopierTargetKind::Bank, true, false, 1}, {100000, 100000}).state.required == 1,
            "Custom minimum work fell back to the default zero count");
    for (const auto variant :
         {"missing", "duplicate", "phase", "negative", "extent", "unbound", "retire-unbound", "bind", "store", "attach",
          "clear", "action", "tick-math", "tick-target", "random", "late-error", "result", "budget", "heap"}) {
        const auto selected = ContentSet::load({base, root / variant}, &icu);
        FileCopierRule broken(selected);
        const auto before = FileCopierState{};
        rejects([&] { broken.advance(before, none, {1, true, true}); }, "org.example.flow");
        require(before == FileCopierState{} && !broken.checkActive(),
                "Failed provider changed accepted state or stayed active");
    }
    for (const std::string_view variant : {"bind", "store", "attach"}) {
        const auto selected = ContentSet::load({base, root / variant}, &icu);
        FileCopierRule broken(selected);
        const bool bind = variant == "bind";
        rejects(
            [&] {
                broken.target(bind ? FileCopierState{} : ready, bind ? none : local, bind ? free : file, bandwidth);
            },
            "org.example.flow");
        require(!broken.checkActive(), "A target bypassed source or destination capabilities");
    }
    const auto workContent = ContentSet::load({base, root / "target-work"}, &icu);
    FileCopierRule wrongPhase(workContent);
    rejects([&] { wrongPhase.target({}, none, file, bandwidth); }, "org.example.flow");
    for (const auto variant : {"signature", "schema", "feature", "module-host"})
        rejects([&] {
            const auto selected = ContentSet::load({base, root / variant}, &icu);
            FileCopierRule invalid(selected);
        });
    auto cancellation = std::make_shared<std::atomic_bool>(false);
    FileCopierRule cancelled(content, cancellation);
    cancellation->store(true);
    rejects([&] { cancelled.target({}, none, file, bandwidth); });
    require(!cancelled.checkActive(), "Cancelled File Copier stayed active");
    std::cout << references.size()
              << " rational work vectors; native phases, default/custom candidates and failure contracts passed\n";
}
} // namespace
#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
#else
int main(int argc, char *argv[]) {
#endif
    try {
        if (argc != 5) return 2;
        run(std::filesystem::path(argv[1]), std::filesystem::path(argv[2]), std::filesystem::path(argv[3]),
            std::filesystem::path(argv[4]));
        return 0;
    } catch (const std::exception &why) {
        std::cerr << why.what() << '\n';
        return 1;
    }
}
