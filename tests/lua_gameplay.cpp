// SPDX-License-Identifier: GPL-3.0-or-later
#include "content/content_set.h"
#include "i18n/icu_data.h"
#include "resources/detail.h"
#include <algorithm>
#include <filesystem>
#include <iostream>
#include <map>
#include <set>
#include <string>
#include <vector>

using namespace HackerElite;
namespace {
namespace fs = std::filesystem;

struct Case {
    std::string name, target, fixture;
};

void invoke(ScriptProgram &suite, const std::string &entry) {
    if (!std::holds_alternative<std::monostate>(suite.invoke(entry)))
        throw std::runtime_error("Lua test export " + entry + " must assert expectations and return nil");
}

std::vector<Case> discover(const std::string &source, const std::string &file) {
    std::vector<Case> cases;
    std::set<std::string> names;
    const auto add = [&](std::span<const ScriptValue> arguments) -> ScriptValue {
        Case test{std::get<std::string>(arguments[0]), std::get<std::string>(arguments[1]),
                  std::get<std::string>(arguments[2])};
        if (!scriptIdentifier(test.name) || !names.insert(test.name).second)
            throw std::runtime_error("Invalid or duplicate Lua case " + test.name);
        if (!test.fixture.empty() && !validContentPackId(test.fixture))
            throw std::runtime_error("Invalid fixture pack ID");
        cases.push_back(std::move(test));
        return {};
    };
    using enum ScriptKind;
    ScriptProgram suite(source, file, {{"test", {String, String, String}, Nil, add}});
    invoke(suite, "cases");
    if (cases.empty()) throw std::runtime_error("No Lua cases declared in " + file);
    return cases;
}

void runViewCase(const ContentSet &content, const Case &test, const std::string &source, const std::string &file) {
    const auto &provider = content.views().at(test.target);
    if (!test.fixture.empty() && !provider.starts_with(test.fixture + ":"))
        throw std::runtime_error("Fixture did not replace " + test.target);

    using enum ScriptKind;
    using Args = std::span<const ScriptValue>;
    std::string command, argument;
    const ScriptHostFunction submit{"command", {String, String}, Nil, [&](Args args) -> ScriptValue {
        if (!command.empty()) throw std::runtime_error("Duplicate command");
        command = std::get<std::string>(args[0]);
        argument = std::get<std::string>(args[1]);
        return {};
    }};
    ScriptProgram suite(source, file, {
        {"open", {}, String, [&](Args) { return content.invokeView(test.target, "open", {}, {}); }},
        {"handle", {String, String, Boolean}, String, [&](Args args) {
            command.clear();
            argument.clear();
            return content.invokeView(test.target, "handle", args, {submit});
        }},
        {"command", {}, String, [&](Args) { return command; }},
        {"argument", {}, String, [&](Args) { return argument; }},
    });
    invoke(suite, test.name);
}

void runCase(const ContentSet &content, const Case &test, const std::string &source, const std::string &file) {
    const auto selected = content.behavior(test.target);
    if (!test.fixture.empty() && !selected.provider.starts_with(test.fixture + ":"))
        throw std::runtime_error("Fixture did not replace " + test.target);

    auto rule = content.activate(test.target);
    std::vector<ScriptHostFunction> operations;
    for (const auto &[name, signature] : selected.declaration.exports) {
        operations.push_back({name, signature.arguments, signature.result,
                              [&rule, name](std::span<const ScriptValue> args) { return rule->invoke(name, args); }});
    }
    ScriptProgram suite(source, file, std::move(operations));
    invoke(suite, test.name);
}

void run(const fs::path &dataFile, const fs::path &pack, const fs::path &tests, const std::string &filter) {
    const IcuData data(dataFile);
    std::map<std::string, ContentSet> selections;
    const auto root = tests / "lua";
    std::vector<fs::path> files;
    for (const auto &entry : fs::recursive_directory_iterator(root)) {
        if (entry.is_regular_file() && entry.path().filename().string().ends_with("_test.lua"))
            files.push_back(entry.path().lexically_relative(root));
    }
    std::ranges::sort(files);

    unsigned count = 0;
    for (const auto &path : files) {
        const auto file = path.generic_string();
        const auto suite = file.substr(0, file.size() - std::string_view("_test.lua").size());
        if (!filter.empty() && !filter.starts_with(suite + ".")) continue;
        const auto bytes = Detail::readFile(root / path, maxScriptSourceBytes);
        const std::string source(bytes.begin(), bytes.end());
        for (const auto &test : discover(source, file)) {
            const auto id = suite + "." + test.name;
            if (!filter.empty() && filter != id) continue;
            std::cout << "Running " << id << std::endl;

            const bool view = file.starts_with("ui/");
            const auto key = test.fixture.empty() ? "" : (view ? "view-packs/" : "rule-packs/") + test.fixture;
            if (!selections.contains(key)) {
                std::vector<fs::path> packs{pack};
                if (!key.empty()) packs.push_back(tests / "fixtures" / key);
                selections.emplace(key, ContentSet::load(packs, &data));
            }
            if (view) runViewCase(selections.at(key), test, source, file);
            else runCase(selections.at(key), test, source, file);
            ++count;
        }
    }
    if (!count) throw std::runtime_error("No Lua cases matched " + filter);
    std::cout << "Lua cases passed: " << count << '\n';
}
}

#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
#else
int main(int argc, char *argv[]) {
#endif
    try {
        if (argc != 4 && !(argc == 6 && fs::path(argv[4]) == "--case" && *argv[5]))
            throw std::runtime_error("Expected ICU_DATA PACK TESTS [--case NAME]");
        run(argv[1], argv[2], argv[3], argc == 6 ? fs::path(argv[5]).generic_string() : "");
        return 0;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
