// SPDX-License-Identifier: GPL-3.0-or-later

#include "content/content_pack.h"
#include "content/sha256.h"
#include "scripts/program.h"

#include <array>
#include <fstream>
#include <iostream>

namespace {
using namespace HackerElite;
void require(bool value, const char *reason) { if (!value) throw std::runtime_error(reason); }
void run(const std::filesystem::path &root) {
    GameplayPack snapshot;
    {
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
    }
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
