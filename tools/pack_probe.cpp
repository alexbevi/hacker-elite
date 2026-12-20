// SPDX-License-Identifier: GPL-3.0-or-later

#include "content/content_pack.h"
#include "content/content_set.h"
#include "resources/detail.h"
#include "script_values.h"

#include <nlohmann/json.hpp>
#include <iostream>

#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
#else
int main(int argc, char *argv[]) {
#endif
    try {
        using namespace HackerElite;
        const auto argument = [&](int index) { return Detail::pathString(std::filesystem::path(argv[index])); };
        const bool selection = argc > 1 && argument(1) == "--selection";
        const bool invoke = argc > 1 && argument(1) == "--invoke";
        const int start = invoke ? 5 : selection ? 2 : 1;
        const bool icu = argc >= start + 3 && argument(argc - 2) == "--icu";
        const int end = icu ? argc - 2 : argc;
        if (end <= start || (!selection && !invoke && end != 2)) {
            std::cerr << "Usage: hacker-elite-pack-probe PACK_DIRECTORY [--icu ICU_DATA_FILE]\n"
                         "       hacker-elite-pack-probe --selection PACK_DIRECTORY... [--icu ICU_DATA_FILE]\n"
                         "       hacker-elite-pack-probe --invoke TARGET OPERATION ARGUMENTS_JSON PACK_DIRECTORY... [--icu ICU_DATA_FILE]\n";
            return 2;
        }
        std::optional<IcuData> data;
        if (icu) data.emplace(std::filesystem::path(argv[argc - 1]));
        if (selection || invoke) {
            std::vector<std::filesystem::path> directories;
            for (int i = start; i < end; ++i) directories.emplace_back(argv[i]);
            const auto content = ContentSet::load(directories, data ? &*data : nullptr);
            nlohmann::json output;
            if (invoke) {
                const auto values = Probe::scriptArguments(std::filesystem::path(argv[4]));
                const auto instance = content.activate(argument(2));
                output = Probe::scriptResult(instance->invoke(argument(3), values));
                output["target"] = argument(2); output["provider"] = instance->provider();
                output["selection_sha256"] = content.sha256();
            } else {
                output = {{"sha256", content.sha256()}, {"record", nlohmann::json::parse(content.canonical())},
                          {"providers", content.providers()}, {"packs", content.catalogs().order()}};
                if (!content.missions().empty()) output["missions"] = content.missions();
            }
            std::cout << output.dump() << '\n';
            return 0;
        }
        const auto pack = ContentPack::load(std::filesystem::path(argv[1]), data ? &*data : nullptr);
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
