// SPDX-License-Identifier: GPL-3.0-or-later

#include "content/catalog_set.h"

#include <nlohmann/json.hpp>

#include <algorithm>
#include <fstream>
#include <iostream>
#include <stdexcept>

namespace {

using namespace HackerElite;

void require(bool value, const std::string &reason) { if (!value) throw std::runtime_error(reason); }

void run(const IcuData &data, const std::filesystem::path &pack, const std::filesystem::path &evidence) {
    std::ifstream input(evidence);
    const auto inventory = nlohmann::json::parse(input);
    const auto catalogs = CatalogSet::load({pack}, &data);
    const std::string owner = "org.hackerelite.base";
    std::size_t checked = 0;
    auto entries = inventory.at("messages");
    for (const auto &entry : inventory.at("raster_messages")) entries.push_back(entry);
    for (const auto &entry : entries) {
        const auto id = owner + ":" + entry.at("id").get<std::string>();
        const auto native = entry.at("native_text").get<std::string>();
        const auto compare = [&](const MessageArguments &arguments, const std::string &expected) {
            const auto english = catalogs.format("en", id, arguments);
            require(english.message.text == expected, id + ": English differs from recovered native text");
            require(english.owner == owner && english.provider == owner && english.message.locale == "en"
                    && !english.message.usedFallback, id + ": English selection metadata changed");
            const auto fallback = catalogs.format("fr", id, arguments);
            require(fallback.message.text == expected && fallback.message.locale == "en" && fallback.message.usedFallback,
                    id + ": absent locale did not use the native English default");
        };
        if (entry.contains("cases")) {
            for (const auto &test : entry.at("cases")) {
                MessageArguments arguments;
                for (const auto &[name, value] : test.at("arguments").items()) {
                    if (value.is_string()) arguments.emplace(name, value.get<std::string>());
                    else arguments.emplace(name, value.get<std::int64_t>());
                }
                compare(arguments, test.at("expected").get<std::string>());
            }
        } else if (entry.contains("arguments")) {
            const auto placeholder = native.find("%s");
            require(placeholder != native.npos && native.find("%s", placeholder + 2) == native.npos,
                    id + ": native prompt no longer has one string argument");
            for (const std::string agent : {"O'Connor", "Zoë{agent}%s"}) {
                auto expected = native;
                expected.replace(placeholder, 2, agent);
                compare({{"agent", agent}}, expected);
            }
        } else {
            compare({}, native);
            require(catalogs.lookup("en", id).message.text == native, id + ": plain lookup changed native bytes");
        }
        ++checked;
    }
    const auto help = catalogs.lookup("en", owner + ":login.help.body").message.text;
    require(std::count(help.begin(), help.end(), '\n') == 2, "Native login help lost its explicit line breaks");
    std::cout << "Base catalog checked against " << checked << " native messages and arguments\n";
}

} // namespace

#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
#else
int main(int argc, char *argv[]) {
#endif
    try {
        if (argc != 4) return 2;
        const IcuData data{std::filesystem::path(argv[1])};
        run(data, std::filesystem::path(argv[2]), std::filesystem::path(argv[3]));
        return 0;
    } catch (const std::exception &error) {
        std::cerr << "Base catalog: " << error.what() << '\n';
        return 1;
    }
}
