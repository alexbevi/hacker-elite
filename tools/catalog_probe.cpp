// SPDX-License-Identifier: GPL-3.0-or-later

#include "content/catalog_set.h"
#include "content/json_detail.h"
#include "resources/detail.h"

#include <nlohmann/json.hpp>

#include <exception>
#include <iostream>
#include <limits>
#include <optional>

namespace {

HackerElite::MessageArguments readArguments(const std::filesystem::path &path) {
    const auto bytes = HackerElite::Detail::readFile(path, 1024 * 1024);
    const auto input = HackerElite::ContentDetail::parseJson(bytes, HackerElite::Detail::pathString(path));
    if (!input.is_object() || input.size() > 64)
        throw std::runtime_error("Arguments: Expected an object with at most 64 names");
    HackerElite::MessageArguments result;
    for (const auto &[name, value] : input.items()) {
        if (value.is_string()) {
            result.emplace(name, value.get<std::string>());
        } else if (value.is_number_unsigned()) {
            const auto number = value.get<std::uint64_t>();
            if (number > static_cast<std::uint64_t>(std::numeric_limits<std::int64_t>::max()))
                throw std::runtime_error("Arguments: Integer exceeds signed 64-bit range");
            result.emplace(name, static_cast<std::int64_t>(number));
        } else if (value.is_number_integer()) {
            result.emplace(name, value.get<std::int64_t>());
        } else if (value.is_number_float()) {
            result.emplace(name, value.get<double>());
        } else {
            throw std::runtime_error("Arguments: Values must be strings, integers or numbers");
        }
    }
    return result;
}

} // namespace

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
        const bool formatMode = argc > 1 && argument(1) == "--format";
        const bool coverageMode = argc > 1 && argument(1) == "--coverage";
        const bool coverageIcu = coverageMode && argc >= 6 && argument(argc - 2) == "--icu";
        if ((!selectionMode && !formatMode && !coverageMode && argc != 4) || (selectionMode && argc < 5)
            || (formatMode && argc < 7) || (coverageMode && argc < 4)) {
            std::cerr << "Usage: hacker-elite-catalog-probe PACK_DIRECTORY LOCALE QUALIFIED_STRING_ID\n";
            std::cerr << "       hacker-elite-catalog-probe --selection LOCALE QUALIFIED_STRING_ID PACK_DIRECTORY...\n";
            std::cerr << "       hacker-elite-catalog-probe --format ICU_DATA_FILE ARGUMENTS_JSON_FILE LOCALE QUALIFIED_STRING_ID PACK_DIRECTORY...\n";
            std::cerr << "       hacker-elite-catalog-probe --coverage LOCALE PACK_DIRECTORY... [--icu ICU_DATA_FILE]\n";
            return 2;
        }
        std::vector<std::filesystem::path> directories;
        if (selectionMode || formatMode || coverageMode) {
            const auto first = formatMode ? 6 : coverageMode ? 3 : 4;
            for (int i = first; i < (coverageIcu ? argc - 2 : argc); ++i) directories.emplace_back(argv[i]);
        } else {
            directories.emplace_back(argv[1]);
        }
        std::optional<HackerElite::IcuData> data;
        HackerElite::MessageArguments arguments;
        if (formatMode) {
            arguments = readArguments(std::filesystem::path(argv[3]));
            data.emplace(std::filesystem::path(argv[2]));
        }
        if (coverageIcu) data.emplace(std::filesystem::path(argv[argc - 1]));
        const auto catalogs = HackerElite::CatalogSet::load(directories, data ? &*data : nullptr);
        if (coverageMode) {
            const auto requested = argument(2);
            auto namespaces = nlohmann::json::object();
            for (const auto &[id, entry] : catalogs.coverage(requested))
                namespaces[id] = {{"default_locale", entry.defaultLocale}, {"total", entry.total},
                                  {"fallback", entry.fallback}};
            const nlohmann::json coverage{{"requested_locale", requested}, {"namespaces", std::move(namespaces)}};
            std::cout << coverage.dump(2) << '\n';
            return 0;
        }
        const auto requested = argument(formatMode ? 4 : 2), key = argument(formatMode ? 5 : 3);
        const auto selected = formatMode ? catalogs.format(requested, key, arguments) : catalogs.lookup(requested, key);
        const auto &message = selected.message;
        nlohmann::json output{
            {"pack", selected.owner}, {"version", catalogs.identity(selected.owner).version}, {"key", key},
            {"requested_locale", requested}, {"locale", message.locale}, {"fallback", message.usedFallback},
            {"text", message.text}
        };
        if (selectionMode || formatMode) {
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
