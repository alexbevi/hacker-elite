// SPDX-License-Identifier: GPL-3.0-or-later

#include "content/catalog_set.h"

#include <fstream>
#include <iostream>
#include <optional>
#include <stdexcept>

namespace {

using namespace HackerElite;

void require(bool condition, const char *reason) {
    if (!condition) throw std::runtime_error(reason);
}

template<class F> void fails(F operation, std::string_view expected) {
    try { operation(); }
    catch (const std::exception &error) {
        require(std::string_view(error.what()).find(expected) != std::string_view::npos,
                "Failure did not identify the expected contract");
        return;
    }
    throw std::runtime_error("Expected rejection was accepted");
}

void run(const std::filesystem::path &root, const std::filesystem::path &dataFile) {
    const auto owner = root / "owner", french = root / "french";
    const MessageArguments zero{{"count", std::int64_t{0}}};
    std::optional<CatalogSet> active;
    CatalogSelection retained;
    {
        const IcuData data(dataFile);
        const auto candidate = ContentPack::load(owner, &data);
        require(candidate.format("fr", "org.example.fixture:sample.greeting", zero).text == "0 tâche",
                "Single-owner formatted candidate failed");
        require(candidate.format("fr", "org.example.fixture:sample.fallback", zero).text == "other",
                "Fallback used requested-locale plural rules");
        fails([&] { candidate.lookup("fr", "org.example.fixture:sample.greeting"); }, "requires format()");
        const auto contributor = ContentPack::load(french, &data);
        fails([&] { contributor.format("fr", "org.example.fixture:sample.greeting", zero); }, "requires CatalogSet");
        active.emplace(CatalogSet::load({owner, french}, &data));
        retained = active->format("fr", "org.example.fixture:sample.greeting", zero);
        require(retained.message.text == "0 requête" && retained.provider == "org.example.french",
                "Resolved formatter lost the contributed provider");
        require(active->lookup("en", "org.example.fixture:sample.literal").message.text == "Literal {count} and L'agent %s",
                "Plain lookup interpreted syntax");
        fails([&] { active->format("en", "org.example.fixture:sample.literal", zero); }, "does not accept arguments");
        fails([&] { active->format("fr", "org.example.fixture:sample.greeting", {}); }, "Names/types");
        {
            std::ofstream broken(french / "locales/fr.json", std::ios::binary);
            broken << "{broken";
            require(static_cast<bool>(broken), "Could not mutate synthetic contribution");
        }
        fails([&] { CatalogSet::load({owner, french}, &data); }, "invalid JSON");
        require(active->format("fr", "org.example.fixture:sample.greeting", zero).message.text == "0 requête",
                "Failed replacement mutated the active formatter");
    }
    for (const auto &pack : {owner, french}) {
        std::filesystem::remove(pack / "manifest.json");
        std::filesystem::remove(pack / "locales/en.json");
        std::filesystem::remove(pack / "locales/fr.json");
    }
    const auto copied = *active;
    active.reset();
    require(copied.format("fr", "org.example.fixture:sample.greeting", zero).message.text == "0 requête",
            "Snapshot copy borrowed runtime or file storage");
    require(copied.format("fr-ca", "org.example.fixture:sample.fallback", zero).message.text == "other",
            "Removed files changed default-locale formatting");
    require(retained.message.text == "0 requête" && retained.provider == "org.example.french",
            "Formatted result did not own its strings");
}

} // namespace

#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
#else
int main(int argc, char *argv[]) {
#endif
    try {
        if (argc != 3) return 2;
        run(std::filesystem::path(argv[1]), std::filesystem::path(argv[2]));
        std::cout << "Formatted catalog lifecycle passed\n";
        return 0;
    } catch (const std::exception &error) {
        std::cerr << "Formatted catalog lifecycle: " << error.what() << '\n';
        return 1;
    }
}
