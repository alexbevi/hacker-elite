// SPDX-License-Identifier: GPL-3.0-or-later

#include "content/catalog_pack.h"

#include <nlohmann/json.hpp>

#include <exception>
#include <iostream>

#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
#else
int main(int argc, char *argv[]) {
#endif
    try {
        if (argc != 4) {
            std::cerr << "Usage: hacker-elite-catalog-probe PACK_DIRECTORY LOCALE QUALIFIED_STRING_ID\n";
            return 2;
        }
        const auto argument = [&](int i) {
            const auto utf8 = std::filesystem::path(argv[i]).u8string();
            return std::string(utf8.begin(), utf8.end());
        };
        const auto pack = HackerElite::CatalogPack::load(std::filesystem::path(argv[1]));
        const auto requested = argument(2), key = argument(3);
        const auto selected = pack.lookup(requested, key);
        const nlohmann::json output{
            {"pack", pack.identity().id}, {"version", pack.identity().version}, {"key", key},
            {"requested_locale", requested}, {"locale", selected.locale}, {"fallback", selected.usedFallback},
            {"text", selected.text}, {"context", selected.context}
        };
        std::cout << output.dump(2) << '\n';
        return 0;
    } catch (const std::exception &error) {
        std::cerr << "Catalog probe: " << error.what() << '\n';
        return 1;
    }
}
