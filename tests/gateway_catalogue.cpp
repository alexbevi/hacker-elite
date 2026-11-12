// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/gateway_catalogue.h"
#include "resources/resources.h"
#include <algorithm>
#include <array>
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>

using namespace HackerElite;
namespace {
using Json = nlohmann::json;
void require(bool value, const char *reason) {
    if (!value) throw std::runtime_error(reason);
}
template <class F> void rejects(F operation) {
    try {
        operation();
    } catch (const std::exception &) {
        return;
    }
    throw std::runtime_error("Expected gateway contract rejection");
}
void load(GatewayDefinitions &definitions, const Json &records) {
    std::string text = "Columns\nnumgateways " + std::to_string(records.size()) + "\n";
    for (const auto &record : records) {
        text += record.at("name").get<std::string>() + '\n';
        for (const auto field :
             {"cost", "max_cpus", "memory_slots", "max_upgrades", "max_security", "bandwidth", "width", "height"})
            text += std::to_string(record.at(field).get<int>()) + ' ';
        text += record.at("raw_description").get<std::string>() + '\n';
        for (const auto &[label, count] : std::array{std::pair{"cpu", record.at("max_cpus").get<int>()},
                                                     std::pair{"mem", record.at("memory_slots").get<int>()},
                                                     std::pair{"sec", record.at("max_security").get<int>()},
                                                     std::pair{"modem", 1}, std::pair{"power", 1}}) {
            if (!count) continue;
            text += label;
            for (int i = 0; i < count; ++i)
                text += " 0 0";
            text += '\n';
        }
    }
    definitions.load(std::span(reinterpret_cast<const std::uint8_t *>(text.data()), text.size()));
}
std::size_t offer(const GatewayCatalogue &catalogue, std::string_view name) {
    for (std::size_t i = 0; i < catalogue.offers().size(); ++i)
        if (catalogue.definition(catalogue.offers()[i].definitionIndex).name == name) return i;
    throw std::runtime_error("Expected gateway offer");
}
void native(const ContentSet &content, const GatewayDefinitions &definitions, const Json &ledger) {
    GatewayCatalogue catalogue(content, definitions);
    require(catalogue.offers().size() == ledger.size(), "Native catalogue omitted definitions");
    for (const auto &entry : ledger) {
        const auto index = offer(catalogue, entry.at("name").get<std::string>());
        const auto &row = catalogue.offers()[index];
        const auto &definition = catalogue.definition(row.definitionIndex);
        require(definition.name == entry.at("name").get<std::string>() && definition.cost == entry.at("cost") &&
                    definition.description == entry.at("raw_description").get<std::string>() &&
                    definition.imageIndex == row.definitionIndex,
                "Resource identity, metadata or raw description changed");
        require(content.lookup(gatewayCatalogueTarget, "en", row.name).message.text ==
                        entry.at("name").get<std::string>() &&
                    content.lookup(gatewayCatalogueTarget, "en", row.description).message.text ==
                        entry.at("native_description").get<std::string>(),
                "Native name padding or corrected description differs");
        require(content.lookup(gatewayCatalogueTarget, "en-xa", row.description).message.text.starts_with("⟦") &&
                    content.lookup(gatewayCatalogueTarget, "fr", row.description).message.usedFallback,
                "Gateway localization or normal locale fallback failed");
    }
    const auto alpha = ledger.at(0).at("name").get<std::string>();
    require(catalogue.quote(offer(catalogue, alpha), alpha) == 3750, "Current gateway quote became free");
    for (std::size_t i = 0; i < catalogue.offers().size(); ++i)
        require(catalogue.definition(catalogue.offers()[i].definitionIndex).name ==
                    ledger.at(i).at("name").get<std::string>(),
                "Native cost/name ordering differs");
}
void run(const std::filesystem::path &root, const IcuData &data, const std::filesystem::path &base,
         const std::filesystem::path &evidence, const std::filesystem::path &example,
         const std::optional<std::pair<ResourceVariant, std::filesystem::path>> &retail) {
    Json ledger;
    std::ifstream(evidence) >> ledger;
    const auto records = ledger.at("definitions");
    const auto alpha = records.at(0).at("name").get<std::string>();
    const auto cpu = records.at(1).at("name").get<std::string>();
    const auto content = ContentSet::load({base}, &data);
    GatewayDefinitions definitions;
    load(definitions, records);
    native(content, definitions, records);
    if (retail) {
        Resources resources;
        resources.load(retail->second, retail->first);
        GatewayDefinitions actual;
        actual.load(resources);
        native(content, actual, records);
    }

    auto shuffled = records;
    std::reverse(shuffled.begin(), shuffled.end());
    load(definitions, shuffled);
    GatewayCatalogue sorted(content, definitions);
    for (std::size_t i = 0; i < records.size(); ++i)
        require(sorted.offers()[i].definitionIndex == records.size() - 1 - i &&
                    sorted.definition(sorted.offers()[i].definitionIndex).name ==
                        records.at(i).at("name").get<std::string>(),
                "Sorting detached source image/definition identity");
    require(!sorted.find("Gateway ALPHA") && sorted.find(alpha).has_value(), "Legacy identity was trimmed");
    rejects([&] { sorted.quote(128, alpha); });
    rejects([&] { sorted.quote(0, "Gateway ALPHA"); });
    require(sorted.checkActive(), "Invalid caller arguments retired a healthy provider");
    shuffled = records;
    for (auto &entry : shuffled)
        entry["cost"] = 100;
    load(definitions, shuffled);
    GatewayCatalogue tied(content, definitions);
    std::vector<std::string> names;
    for (const auto &entry : records)
        names.push_back(entry.at("name").get<std::string>());
    std::sort(names.begin(), names.end());
    for (std::size_t i = 0; i < names.size(); ++i)
        require(tied.definition(tied.offers()[i].definitionIndex).name == names[i], "Tie-break differs from strcmp");

    auto pair = Json::array({records.at(0), records.at(1)});
    for (const auto &[cost, credit] :
         std::array{std::pair{0, 0}, std::pair{1, 0}, std::pair{2, 1}, std::pair{3, 2}, std::pair{4, 3},
                    std::pair{16777219, 12582914}, std::pair{999999999, 749999999}}) {
        pair[0]["cost"] = cost;
        pair[1]["cost"] = 0;
        load(definitions, pair);
        GatewayCatalogue numeric(content, definitions);
        require(numeric.quote(offer(numeric, cpu), alpha) == -credit,
                "Native truncation or intermediate precision differs");
    }
    load(definitions, records);
    GatewayCatalogue frozen(content, definitions);
    GatewayCatalogue independent(ContentSet::load({base}, &data), definitions);
    pair[0]["cost"] = 0;
    load(definitions, pair);
    require(frozen.quote(offer(frozen, alpha), alpha) == 3750 && frozen.offers().size() == 10,
            "Resource reload changed a frozen catalogue");
    require(independent.quote(offer(independent, alpha), alpha) == 3750,
            "Catalogue borrowed the destroyed content selection");
    auto unusable = records;
    unusable[0]["max_cpus"] = 0;
    load(definitions, unusable);
    GatewayCatalogue admitted(content, definitions);
    require(admitted.offers().size() == 9, "Native unusable definition was offered");
    rejects([&] { admitted.quote(0, alpha); });
    const auto malicious = ContentSet::load({base, root / "unusable"}, &data);
    rejects([&] { GatewayCatalogue invalid(malicious, definitions); });

    auto unknown = Json::array({records.at(0)});
    unknown[0]["name"] = std::string("Legacy ") + char(233) + "  ";
    unknown[0]["raw_description"] = std::string("Raw ") + char(233) + "  \t";
    for (const auto &[key, value] :
         std::array{std::pair{"cost", 123}, std::pair{"max_cpus", 2}, std::pair{"memory_slots", 3},
                    std::pair{"max_upgrades", 4}, std::pair{"max_security", 5}, std::pair{"bandwidth", 6},
                    std::pair{"width", 200}, std::pair{"height", 180}})
        unknown[0][key] = value;
    load(definitions, unknown);
    rejects([&] { GatewayCatalogue unsupported(content, definitions); });
    const auto raw = ContentSet::load({base, root / "raw"}, &data);
    GatewayCatalogue authored(raw, definitions);
    require(authored.offers().size() == 1 && authored.quote(0, unknown[0]["name"].get<std::string>()) == 123 &&
                raw.lookup(gatewayCatalogueTarget, "en", authored.offers()[0].name).message.text == "Custom gateway é",
            "Custom raw-byte/text contract did not replace the default");

    load(definitions, records);
    const auto custom = ContentSet::load({base, example}, &data);
    GatewayCatalogue replacement(custom, definitions);
    require(custom.providers().at(std::string(gatewayCatalogueTarget)) == "org.example.gateway-catalogue:gateway" &&
                replacement.offers().front().definitionIndex == 9 &&
                replacement.quote(offer(replacement, alpha), alpha) == 3000,
            "Selected custom order/quote did not replace default behavior");
    for (const auto name : {"module-host", "duplicate", "index", "upper-index", "field", "text", "schema", "signature",
                            "feature", "requires-behavior"})
        rejects([&] { GatewayCatalogue invalid(ContentSet::load({base, root / name}, &data), definitions); });
    for (const auto name : {"error", "wrong-result", "overflow", "underflow", "budget", "quote-host"}) {
        const auto bad = ContentSet::load({base, root / name}, &data);
        GatewayCatalogue failed(bad, definitions);
        rejects([&] { failed.quote(0, alpha); });
        require(!failed.checkActive(), "Provider error left the catalogue active");
        rejects([&] { failed.quote(0, alpha); });
    }
    const auto negative = ContentSet::load({base, root / "negative"}, &data);
    GatewayCatalogue minimum(negative, definitions);
    require(minimum.quote(0, alpha) == INT32_MIN, "Valid custom negative quote rejected or clamped");
    const auto empty = ContentSet::load({base, root / "empty"}, &data);
    GatewayCatalogue hidden(empty, definitions);
    require(hidden.offers().empty(), "Explicit empty custom catalogue fell back");
    rejects([&] { hidden.quote(0, alpha); });
    auto token = std::make_shared<std::atomic_bool>(false);
    GatewayCatalogue cancelled(content, definitions, token);
    token->store(true);
    require(!cancelled.checkActive(), "Cancelled catalogue stayed active");
    rejects([&] { cancelled.quote(0, alpha); });
    rejects([&] { GatewayCatalogue stopped(content, definitions, token); });
    rejects([&] { GatewayCatalogue unloaded(content, GatewayDefinitions{}); });
    std::cout
        << "Gateway catalogue native data/order/quotes, localization, custom providers and failure lifetime passed\n";
}
} // namespace

#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
#else
int main(int argc, char *argv[]) {
#endif
    try {
        if (argc != 6 && argc != 8) return 2;
        std::optional<std::pair<ResourceVariant, std::filesystem::path>> retail;
        if (argc == 8)
            retail.emplace(std::filesystem::path(argv[6]) == "macos" ? ResourceVariant::MacOS
                                                                     : ResourceVariant::WindowsLinux,
                           std::filesystem::path(argv[7]));
        const IcuData data{std::filesystem::path(argv[2])};
        run(std::filesystem::path(argv[1]), data, std::filesystem::path(argv[3]), std::filesystem::path(argv[4]),
            std::filesystem::path(argv[5]), retail);
        return 0;
    } catch (const std::exception &error) {
        std::cerr << "Gateway catalogue: " << error.what() << '\n';
        return 1;
    }
}
