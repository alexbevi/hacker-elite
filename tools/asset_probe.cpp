// SPDX-License-Identifier: GPL-3.0-or-later

#include "resources/archive.h"
#include "resources/resources.h"
#include "resources/gateway_definitions.h"
#include "resources/image.h"
#include "resources/lan_definition.h"
#include "app/image_options.h"

#include <miniz.h>
#include <nlohmann/json.hpp>

#include <exception>
#include <iomanip>
#include <iostream>
#include <string>
#include <string_view>

namespace {

std::string legacyHex(std::string_view bytes) {
    std::string result;
    constexpr char hex[] = "0123456789abcdef";
    for (const unsigned char c : bytes) {
        result += hex[c >> 4];
        result += hex[c & 15];
    }
    return result;
}

nlohmann::json gatewayReport(const HackerElite::GatewayDefinitions &definitions) {
    auto report = nlohmann::json::array();
    for (const auto &entry : definitions.entries()) {
        const auto point = [](const HackerElite::GatewayPoint &p) { return nlohmann::json::array({p.x, p.y}); };
        const auto slots = [&](const std::vector<HackerElite::GatewayPoint> &points) {
            auto result = nlohmann::json::array();
            for (const auto &p : points)
                result.push_back(point(p));
            return result;
        };
        report.push_back({{"name_hex", legacyHex(entry.name)},
                          {"description_hex", legacyHex(entry.description)},
                          {"cost", entry.cost},
                          {"max_upgrades", entry.maxUpgrades},
                          {"image_index", entry.imageIndex},
                          {"bandwidth", entry.bandwidth},
                          {"width", entry.width},
                          {"height", entry.height},
                          {"cpu", slots(entry.cpus)},
                          {"memory", slots(entry.memory)},
                          {"security", slots(entry.security)},
                          {"modem", point(entry.modem)},
                          {"power", point(entry.power)}});
    }
    return report;
}

nlohmann::json lanReport(const std::vector<HackerElite::LanDefinition> &definitions) {
    using Json = nlohmann::json;
    auto report = Json::array();
    for (const auto &entry : definitions) {
        auto nodes = Json::array(), links = Json::array(), subnets = Json::array(), notes = Json::array();
        for (const auto &node : entry.nodes)
            nodes.push_back({{"label", node.label}, {"kind", node.kind}, {"point", {node.x, node.y}},
                {"security", node.security}, {"assignments", node.assignments}, {"phone_hex", legacyHex(node.phone)}});
        const auto endpoint = [](const HackerElite::LanDefinitionLink::Endpoint &point) {
            return Json::array({point.slot, point.x, point.y});
        };
        for (const auto &link : entry.links)
            links.push_back({{"from", endpoint(link.from)}, {"to", endpoint(link.to)}, {"security", link.security}});
        for (const auto &subnet : entry.subnets) subnets.push_back({subnet.slot, subnet.allowed});
        for (const auto &note : entry.notes) notes.push_back({note.slot, legacyHex(note.text)});
        report.push_back({{"source", entry.source}, {"name_hex", legacyHex(entry.name)},
            {"company_hex", legacyHex(entry.company)}, {"address_hex", legacyHex(entry.address)},
            {"position", {entry.x, entry.y}}, {"nodes", std::move(nodes)}, {"links", std::move(links)},
            {"subnets", std::move(subnets)}, {"notes", std::move(notes)}});
    }
    return report;
}

} // namespace

#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
#else
int main(int argc, char *argv[]) {
#endif
    try {
        const auto argument = [&](int index) {
            const auto utf8 = std::filesystem::path(argv[index]).u8string();
            return std::string(utf8.begin(), utf8.end());
        };
        const bool imageMode = argc > 1 && argument(1) == "--image";
        const bool gatewaysMode = argc > 1 && argument(1) == "--gateways";
        const bool listMode = argc > 1 && argument(1) == "--list";
        const bool lanMode = argc > 1 && argument(1) == "--lan-definitions";
        int first = imageMode || gatewaysMode || listMode || lanMode ? 2 : 1;
        const auto options = imageMode ? HackerElite::ImageOptions::parse(argc, first, argument) : HackerElite::ImageOptions{};
        const int count = argc - first;
        std::vector<std::uint8_t> bytes;
        HackerElite::GatewayDefinitions gateways;
        std::vector<HackerElite::LanDefinition> lanDefinitions;
        if (!listMode && count == 2) {
            const auto member = argument(first + 1);
            bytes = HackerElite::ResourceArchive(std::filesystem::path(argv[first])).read(member);
            if (gatewaysMode)
                gateways.load(bytes);
            if (lanMode)
                lanDefinitions.push_back(HackerElite::decodeLanDefinition(bytes, member));
        } else if (count == (listMode ? 5 : (gatewaysMode || lanMode) ? 3 : 4) && argument(first) == "--dataset"
                   && (argument(first + 1) == "windows-linux" || argument(first + 1) == "macos")) {
            HackerElite::Resources resources;
            const auto variant = argument(first + 1) == "macos" ? HackerElite::ResourceVariant::MacOS
                                                               : HackerElite::ResourceVariant::WindowsLinux;
            resources.load(std::filesystem::path(argv[first + 2]), variant);
            if (listMode) {
                const auto entries = resources.reader().list(argument(first + 3), argument(first + 4));
                std::cout << nlohmann::json(entries).dump() << '\n';
                return 0;
            } else if (gatewaysMode) {
                gateways.load(resources);
            } else if (lanMode) {
                lanDefinitions = HackerElite::loadLanDefinitions(resources.reader());
            } else {
                bytes = resources.read(argument(first + 3));
            }
        } else {
            std::cerr << "Usage: hacker-elite-probe [--image [--scale WIDTH HEIGHT] [--alpha OPACITY]]\n"
                         "       {ARCHIVE MEMBER | --dataset windows-linux|macos DIRECTORY MEMBER}\n"
                         "       hacker-elite-probe --gateways {ARCHIVE MEMBER | --dataset VARIANT DIRECTORY}\n"
                         "       hacker-elite-probe --lan-definitions {ARCHIVE MEMBER | --dataset VARIANT DIRECTORY}\n"
                         "       hacker-elite-probe --list --dataset VARIANT DIRECTORY RESOURCE-DIRECTORY NAME-FRAGMENT\n";
            return 2;
        }
        if (gatewaysMode) {
            std::cout << gatewayReport(gateways).dump(2) << '\n';
            return 0;
        }
        if (lanMode) {
            std::cout << lanReport(lanDefinitions).dump(2) << '\n';
            return 0;
        }
        if (imageMode) {
            auto image = HackerElite::decodeTiff(bytes, argument(argc - 1));
            options.apply(image);
            std::cout << "width=" << image.width << "\nheight=" << image.height << '\n';
            bytes = std::move(image.rgba);
        }
        std::cout << "bytes=" << bytes.size() << "\ncrc32=" << std::hex << std::setfill('0')
                  << std::setw(8) << mz_crc32(MZ_CRC32_INIT, bytes.data(), bytes.size()) << '\n';
        return 0;
    } catch (const std::exception &error) {
        std::cerr << "asset probe: " << error.what() << '\n';
        return 1;
    }
}
