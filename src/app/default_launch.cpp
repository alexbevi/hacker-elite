// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/default_launch.h"
#include "resources/detail.h"
#include <array>
#include <cstdio>

namespace HackerElite {
DefaultLaunch findDefaultLaunch(const std::filesystem::path &workingDirectory,
                                const std::filesystem::path &baseDirectory) {
    const auto data = workingDirectory / "game-data";
    if (!std::filesystem::is_directory(data))
        throw std::runtime_error("Game data was not found.\n\nPlace your Uplink data files in ./game-data, then launch "
                                 "Hacker Elite again.\n\nLooked in: " + Detail::pathString(data));
    auto variant = ResourceVariant::MacOS;
    for (const auto &entry : std::filesystem::directory_iterator(data)) {
        auto name = Detail::pathString(entry.path().filename());
        for (auto &c : name)
            if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
        if (name == "patch.dat" || name == "patch2.dat" || name == "patch3.dat")
            variant = ResourceVariant::WindowsLinux;
    }
    // Build trees, installed bin/, and macOS Contents/Resources/ respectively.
    for (const auto &root : std::array{baseDirectory / "share/hacker-elite",
                                      baseDirectory / "../share/hacker-elite",
                                      baseDirectory / "../../../share/hacker-elite"}) {
        const auto icu = (root / "icu/icudt79l.dat").lexically_normal();
        const auto pack = (root / "packs/org.hackerelite.base").lexically_normal();
        if (std::filesystem::is_regular_file(icu) && std::filesystem::is_regular_file(pack / "manifest.json"))
            return {data, std::filesystem::canonical(icu), std::filesystem::canonical(pack), variant};
    }
    throw std::runtime_error("Hacker Elite runtime files were not found. Rebuild or reinstall the application.");
}

bool hasLaunchOption(std::span<const std::string> options, std::string_view name) {
    for (std::size_t i = 0; i < options.size();) {
        const auto &option = options[i++];
        if (option == name) return true;
        if (option != "--localized" && option != "--run-tutorial" && i < options.size()) ++i;
    }
    return false;
}

std::vector<std::string> defaultLaunchArguments(const DefaultLaunch &launch,
                                               std::span<const std::string> options,
                                               const std::filesystem::path &userDirectory) {
    std::vector<std::string> args{"--login", launch.variant == ResourceVariant::MacOS ? "macos" : "windows-linux",
                                  Detail::pathString(launch.data), Detail::pathString(launch.icu),
                                  Detail::pathString(launch.pack)};
    if (!hasLaunchOption(options, "--world-map")) {
        args.push_back("--world-map");
        args.push_back(launch.variant == ResourceVariant::MacOS ? "original" : "defcon");
    }
    if (!hasLaunchOption(options, "--profiles")) {
        const auto active = userDirectory / "profiles", retired = userDirectory / "retired-profiles";
        std::filesystem::create_directories(active);
        args.insert(args.end(), {"--profiles", Detail::pathString(active)});
        if (!hasLaunchOption(options, "--retired-profiles")) {
            std::filesystem::create_directories(retired);
            args.insert(args.end(), {"--retired-profiles", Detail::pathString(retired)});
        }
        if (!hasLaunchOption(options, "--preferences"))
            args.insert(args.end(), {"--preferences", Detail::pathString(userDirectory)});
    }
    args.insert(args.end(), options.begin(), options.end());
    return args;
}

int showStartupError(const char *message, bool (SDLCALL *show)(const SDL_MessageBoxData *, int *)) {
    const SDL_MessageBoxButtonData ok{SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT | SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT,
                                      0, "OK"};
    const SDL_MessageBoxData dialog{SDL_MESSAGEBOX_ERROR, nullptr, "Hacker Elite", message, 1, &ok, nullptr};
    int selected = -1;
    if (!show(&dialog, &selected))
        std::fprintf(stderr, "Hacker Elite: Could not display startup error: %s\n", SDL_GetError());
    return 1;
}
} // namespace HackerElite
