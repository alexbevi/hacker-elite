// SPDX-License-Identifier: GPL-3.0-or-later

#include "content/content_set.h"
#include "content/sha256.h"
#include "debug/log.h"
#include "scripts/program.h"

#include <array>
#include <future>
#include <iostream>

namespace {
using namespace HackerElite;
void require(bool value, const char *reason) { if (!value) throw std::runtime_error(reason); }
template<class F> void rejects(F operation, std::string_view reason) {
    try { operation(); }
    catch (const std::exception &error) {
        if (std::string_view(error.what()).find(reason) != std::string_view::npos) return;
        throw;
    }
    throw std::runtime_error("Expected failure: " + std::string(reason));
}

void activation(const ContentSet &set) {
    const auto activate = [](const ContentSet &selection, std::int64_t offset, ScriptCancellation stop = {}) {
        return selection.activate("org.example.flow:sample.flow", {{"offset", {}, ScriptKind::Integer,
                                     [offset](auto) -> ScriptValue { return offset; }}}, stop);
    };
    const auto invoke = [](BehaviorInstance &instance, std::int64_t input) {
        const std::array<ScriptValue, 1> arguments{input};
        return std::get<std::int64_t>(instance.invoke("start", arguments));
    };
    const auto stop = std::make_shared<std::atomic_bool>(true);
    rejects([&] { activate(set, 10, stop); }, "cancelled");
    const auto activateAndInvoke = [activate, invoke, copy = set](std::int64_t offset) {
        auto instance = activate(copy, offset);
        return invoke(*instance, 1);
    };
    auto left = std::async(std::launch::async, activateAndInvoke, 70);
    auto right = std::async(std::launch::async, activateAndInvoke, 80);
    require(left.get() == 72 && right.get() == 82, "Concurrent activations shared Lua state or host bindings");

    auto first = activate(set, 10);
    require(invoke(*first, 1) == 12, "First activation lost its host binding");
    rejects([&] { activate(set, 20, stop); }, "cancelled");
    auto second = activate(set, 20);
    require(invoke(*second, 1) == 22, "Warm activation shared Lua state or host bindings");
    require(invoke(*first, 1) == 13, "Warm activation reset an existing instance");
    auto instructions = activate(set, 30);
    rejects([&] { invoke(*instructions, 0); }, "instruction limit");
    auto heap = activate(set, 40);
    rejects([&] { invoke(*heap, -1); }, "heap limit");
    auto calls = activate(set, 50);
    rejects([&] { invoke(*calls, -2); }, "host call limit");
    auto retry = activate(set, 60);
    require(invoke(*retry, 1) == 62, "Failed activation or invocation poisoned a later instance");
}

void retainedActivation(const ContentSet::BehaviorActivator &activate) {
    const auto runWorker = [&](std::int64_t offset) {
        auto instance = activate({{"offset", {}, ScriptKind::Integer, [offset](auto) -> ScriptValue {
            return offset;
        }}}, {});
        const std::array<ScriptValue, 1> input{std::int64_t{1}};
        const auto first = std::get<std::int64_t>(instance->invoke("start", input));
        const auto second = std::get<std::int64_t>(instance->invoke("start", input));
        return std::pair{first, second};
    };
    auto left = std::async(std::launch::async, runWorker, 70);
    auto right = std::async(std::launch::async, runWorker, 80);
    require(left.get() == std::pair<std::int64_t, std::int64_t>{72, 73} &&
            right.get() == std::pair<std::int64_t, std::int64_t>{82, 83},
            "Concurrent retained activations shared private module state or host bindings");
}

void run(const std::filesystem::path &root) {
    Debug::configure({3, std::uint64_t{1} << static_cast<unsigned>(Debug::Component::Scripts)});
    ContentSet::BehaviorActivator retained;
    GameplayPack snapshot;
    {
        const auto selection = ContentSet::load({root});
        retained = selection.retainBehavior("org.example.flow:sample.private");
        const auto pack = ContentPack::load(root);
        require(pack.gameplay().has_value(), "Behavior declaration did not publish candidate source data");
        snapshot = *pack.gameplay();
        std::filesystem::remove_all(root / "scripts");
        try { (void)ContentPack::load(root); throw std::logic_error("Missing source unexpectedly loaded"); }
        catch (const std::filesystem::filesystem_error &) {}
        catch (const std::runtime_error &error) {
            require(std::string_view(error.what()).find("Missing source unexpectedly") == std::string_view::npos,
                    "Missing source unexpectedly loaded");
        }
        require(snapshot.sha256 == pack.gameplay()->sha256, "Failed replacement changed the retained candidate");
        activation(selection);
        constexpr auto oversized = "org.example.flow:sample.compile-heap";
        rejects([&] { selection.activate(oversized); }, "heap limit");
        rejects([&] { selection.activate(oversized); }, "heap limit");
    }
    retainedActivation(retained);
    const auto &declaration = snapshot.behaviors.at("sample.flow");
    const auto &source = snapshot.scripts.at(declaration.script);
    require(source.sha256 == ContentDetail::sha256(source.source), "Retained source differs from hashed bytes");
    require(snapshot.sha256 == ContentDetail::sha256(snapshot.canonical), "Canonical record/digest disagree");
    ScriptProgram program(source.source, "snapshot.lua", {}, declaration.limits);
    const std::array<ScriptValue, 1> arguments{std::int64_t{41}};
    require(std::get<std::int64_t>(program.invoke(declaration.exports.at("start").function, arguments)) == 42,
            "Source did not survive file/pack destruction");
    require(ContentDetail::sha256("") == "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855",
            "SHA-256 empty vector failed");
    require(ContentDetail::sha256("abc") == "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad",
            "SHA-256 abc vector failed");
    std::cout << "Gameplay declaration/source snapshot outlives files and pack; SHA-256 records match\n";
}
}
#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
#else
int main(int argc, char *argv[]) {
#endif
    try { if (argc != 2) return 2; run(std::filesystem::path(argv[1])); return 0; }
    catch (const std::exception &error) { std::cerr << "Gameplay pack: " << error.what() << '\n'; return 1; }
}
