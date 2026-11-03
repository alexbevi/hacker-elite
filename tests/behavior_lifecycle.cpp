// SPDX-License-Identifier: GPL-3.0-or-later

#include "content/content_set.h"

#include <array>
#include <iostream>
#include <stdexcept>

namespace {
using namespace HackerElite;
constexpr auto target = "org.example.flow:sample.flow";
void require(bool value, const char *reason) { if (!value) throw std::runtime_error(reason); }
template<class F> void rejects(F operation, std::string_view message) {
    try { operation(); }
    catch (const std::exception &error) {
        if (std::string_view(error.what()).find(message) != std::string_view::npos) return;
        throw std::runtime_error("Expected '" + std::string(message) + "', got: " + error.what());
    }
    throw std::runtime_error("Expected failure: " + std::string(message));
}

void run(const std::filesystem::path &root) {
    const std::array<ScriptValue, 1> input{std::int64_t{41}};
    unsigned effects = 0;
    const auto host = [&] { return std::vector<ScriptHostFunction>{{"notice", {}, ScriptKind::Nil,
        [&](std::span<const ScriptValue>) -> ScriptValue { ++effects; return {}; }}}; };
    std::unique_ptr<BehaviorInstance> active, isolated;
    {
        const auto selection = ContentSet::load({root / "custom", root / "owner"});
        const auto fingerprint = selection.sha256();
        rejects([&] { ContentSet::load({root / "custom"}); }, "missing dependency");
        require(selection.sha256() == fingerprint, "Failed selection construction changed the existing owner");
        std::filesystem::remove_all(root / "custom/scripts");
        active = selection.activate(target, host());
        isolated = selection.activate(target, host());
        require(effects == 0, "Activation executed a game host operation");
        require(std::get<std::int64_t>(active->invoke("start", input)) == 51, "Custom provider did not dispatch");
        require(std::get<std::int64_t>(active->invoke("start", input)) == 52, "Instance state did not persist between calls");
        require(std::get<std::int64_t>(isolated->invoke("start", input)) == 51, "Independent instances shared Lua state");
        const auto missing = ContentSet::load({root / "owner", root / "missing"});
        rejects([&] { active = missing.activate(target, host()); }, "declared export");
        const auto initializer = ContentSet::load({root / "owner", root / "init"});
        rejects([&] { active = initializer.activate(target, host()); }, "host calls require an exported invocation");
        require(effects == 3, "Failed activation called the host or replaced a live instance");
        auto cancelled = std::make_shared<std::atomic_bool>(true);
        rejects([&] { active = selection.activate(target, host(), cancelled); }, "execution cancelled");
    }
    require(std::get<std::int64_t>(active->invoke("start", input)) == 53, "Instance depended on destroyed selection/files");
    const std::array<ScriptValue, 1> wrong{41.0};
    rejects([&] { active->invoke("start", wrong); }, "wrong argument kind");
    rejects([&] { active->invoke("absent", input); }, "undeclared operation");
    require(std::get<std::int64_t>(active->invoke("start", input)) == 54, "Caller preflight error mutated the VM");
    active->cancel();
    rejects([&] { active->invoke("start", input); }, "context closed");
    require(std::get<std::int64_t>(isolated->invoke("start", input)) == 52, "Cancellation affected another instance");
    const auto bad = ContentSet::load({root / "owner", root / "bad"});
    auto failing = bad.activate(target);
    rejects([&] { failing->invoke("start", input); }, "wrong result kind");
    rejects([&] { failing->invoke("start", input); }, "context closed");
    std::cout << "Resolved providers retain bytes; instances isolate state, activation, errors and cancellation\n";
}
}
#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
#else
int main(int argc, char *argv[]) {
#endif
    try { if (argc != 2) return 2; run(std::filesystem::path(argv[1])); return 0; }
    catch (const std::exception &error) { std::cerr << "Behavior lifecycle: " << error.what() << '\n'; return 1; }
}
