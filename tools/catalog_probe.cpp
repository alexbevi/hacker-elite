// SPDX-License-Identifier: GPL-3.0-or-later

#include "content/catalog_set.h"

#include <nlohmann/json.hpp>

#include <exception>
#include <iostream>

#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
#else
int main(int argc, char *argv[]) {
#endif
    try {
        const auto argument = [&](int i) {
            const auto utf8 = std::filesystem::path(argv[i]).u8string();
            return std::string(utf8.begin(), utf8.end());
        };
        const bool selectionMode = argc > 1 && argument(1) == "--selection";
        if ((!selectionMode && argc != 4) || (selectionMode && argc < 5)) {
            std::cerr << "Usage: hacker-elite-catalog-probe PACK_DIRECTORY LOCALE QUALIFIED_STRING_ID\n";
            std::cerr << "       hacker-elite-catalog-probe --selection LOCALE QUALIFIED_STRING_ID PACK_DIRECTORY...\n";
            return 2;
        }
        std::vector<std::filesystem::path> directories;
        if (selectionMode) {
            for (int i = 4; i < argc; ++i) directories.emplace_back(argv[i]);
        } else {
            directories.emplace_back(argv[1]);
        }
        const auto catalogs = HackerElite::CatalogSet::load(directories);
        const auto requested = argument(2), key = argument(3);
        const auto selected = catalogs.lookup(requested, key);
        const auto &message = selected.message;
        nlohmann::json output{
            {"pack", selected.owner}, {"version", catalogs.identity(selected.owner).version}, {"key", key},
            {"requested_locale", requested}, {"locale", message.locale}, {"fallback", message.usedFallback},
            {"text", message.text}, {"context", message.context}
        };
        if (selectionMode) {
            output["provider"] = selected.provider;
            output["packs"] = catalogs.order();
        }
        std::cout << output.dump(2) << '\n';
        return 0;
    } catch (const std::exception &error) {
        std::cerr << "Catalog probe: " << error.what() << '\n';
        return 1;
    }
}
