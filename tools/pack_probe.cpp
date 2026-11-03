// SPDX-License-Identifier: GPL-3.0-or-later

#include "content/content_pack.h"
#include "resources/detail.h"

#include <nlohmann/json.hpp>
#include <iostream>

#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
#else
int main(int argc, char *argv[]) {
#endif
    try {
        if (argc != 2 && argc != 4) {
            std::cerr << "Usage: hacker-elite-pack-probe PACK_DIRECTORY [--icu ICU_DATA_FILE]\n";
            return 2;
        }
        std::optional<HackerElite::IcuData> data;
        if (argc == 4) {
            if (HackerElite::Detail::pathString(std::filesystem::path(argv[2])) != "--icu") return 2;
            data.emplace(std::filesystem::path(argv[3]));
        }
        const auto pack = HackerElite::ContentPack::load(std::filesystem::path(argv[1]), data ? &*data : nullptr);
        nlohmann::json output{{"pack", pack.identity().id}, {"version", pack.identity().version}, {"gameplay", nullptr}};
        if (const auto &gameplay = pack.gameplay()) {
            auto scripts = nlohmann::json::object();
            for (const auto &[path, source] : gameplay->scripts)
                scripts[path] = {{"bytes", source.source.size()}, {"sha256", source.sha256}};
            output["gameplay"] = {{"sha256", gameplay->sha256}, {"record", nlohmann::json::parse(gameplay->canonical)},
                                  {"scripts", std::move(scripts)}};
        }
        std::cout << output.dump() << '\n';
        return 0;
    } catch (const std::exception &error) {
        std::cerr << "Pack probe: " << error.what() << '\n'; return 1;
    }
}
