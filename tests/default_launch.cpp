// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/default_launch.h"
#include <SDL3/SDL_main.h>
#include <algorithm>
#include <fstream>
#include <iostream>
#include <stdexcept>
using namespace HackerElite;
namespace fs = std::filesystem;
namespace {
void require(bool ok, const char *why) { if (!ok) throw std::runtime_error(why); }
bool acknowledged = false;
bool SDLCALL acknowledge(const SDL_MessageBoxData *box, int *selected) {
    require(box->flags == SDL_MESSAGEBOX_ERROR && !box->window && box->numbuttons == 1,
            "Startup error must be an asset-free modal with one action");
    const auto &button = box->buttons[0];
    require(std::string_view(button.text) == "OK" && button.buttonID == 0 &&
                (button.flags & SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT) &&
                (button.flags & SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT), "Startup acknowledgement changed");
    require(std::string_view(box->message).find("./game-data") != std::string_view::npos,
            "Missing-data dialog lost its setup instruction");
    acknowledged = true;
    *selected = button.buttonID;
    return true;
}
void run(const fs::path &root) {
    const auto cwd = root / "working", prefix = root / "install";
    fs::create_directories(cwd);
    std::string missing;
    try { findDefaultLaunch(cwd, prefix / "bin"); }
    catch (const std::runtime_error &error) { missing = error.what(); }
    require(!missing.empty() && !fs::exists(cwd / "game-data"), "Missing data did not reject without writes");
    require(showStartupError(missing.c_str(), acknowledge) == 1 && acknowledged,
            "Startup must exit unsuccessfully after acknowledgement");
    fs::create_directory(cwd / "game-data");
    try {
        findDefaultLaunch(cwd, prefix / "bin");
        throw std::logic_error("Absent runtime content accepted");
    } catch (const std::runtime_error &error) {
        require(std::string_view(error.what()).find("runtime files") != std::string_view::npos,
                "Unexpected missing-runtime error");
    }
    const auto shared = prefix / "share/hacker-elite";
    fs::create_directories(shared / "icu");
    fs::create_directories(shared / "packs/org.hackerelite.base");
    std::ofstream(shared / "icu/icudt79l.dat").put('x');
    std::ofstream(shared / "packs/org.hackerelite.base/manifest.json").put('x');
    for (const auto &base : {prefix, prefix / "bin", prefix / "Debug",
                             prefix / "hacker-elite.app/Contents/Resources"}) {
        const auto launch = findDefaultLaunch(cwd, base);
        require(launch.data == cwd / "game-data" && launch.variant == ResourceVariant::MacOS &&
                    launch.icu == fs::canonical(shared / "icu/icudt79l.dat"),
                "Build/install/bundle discovery used the wrong root or dataset");
    }
    std::ofstream(cwd / "game-data/PATCH2.DAT").put('x');
    const auto launch = findDefaultLaunch(cwd, prefix / "bin");
    require(launch.variant == ResourceVariant::WindowsLinux, "Partial patch sets silently lost patch precedence");
    const auto user = root / "user";
    const auto args = defaultLaunchArguments(launch, {}, user);
    require(args.front() == "--login" && args[1] == "windows-linux" &&
                std::find(args.begin(), args.end(), "--profiles") != args.end() &&
                fs::is_directory(user / "profiles") && fs::is_directory(user / "retired-profiles"),
            "Default play did not enable persistent profiles");
    const std::vector<std::string> options{"--localized", "--profiles", "chosen", "--world-map", "original"};
    const auto overridden = defaultLaunchArguments(launch, options, root / "unused");
    require(!fs::exists(root / "unused") && overridden.size() == 5 + options.size(),
            "Explicit options were duplicated or created default storage");
    const std::vector<std::string> value{"--locale", "--profiles"};
    require(!hasLaunchOption(value, "--profiles"), "Option values were mistaken for flags");
    const std::vector<std::string> replay{"--run-tutorial", "--profiles", "chosen", "--world-map", "original"};
    require(hasLaunchOption(replay,"--profiles") && hasLaunchOption(replay,"--world-map"),
            "Replay flag consumed the following option");
    defaultLaunchArguments(launch,replay,root/"replay-unused");
    require(!fs::exists(root/"replay-unused"),"Replay flag created default storage despite explicit profiles");
    std::cout << "Default launch contracts passed\n";
}
} // namespace
int main(int argc, char **argv) {
    try {
        if (argc != 2) throw std::runtime_error("default-launch-contract ROOT");
        const std::string text(argv[1]);
        run(fs::path(std::u8string(text.begin(), text.end())));
    } catch (const std::exception &error) { std::cerr << error.what() << '\n'; return 1; }
}
