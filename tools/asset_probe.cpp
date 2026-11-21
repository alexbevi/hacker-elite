// SPDX-License-Identifier: GPL-3.0-or-later

#include "resources/archive.h"
#include "resources/resources.h"
#include "resources/gateway_definitions.h"
#include "resources/image.h"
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
        int first = imageMode || gatewaysMode || listMode ? 2 : 1;
        const auto options = imageMode ? HackerElite::ImageOptions::parse(argc, first, argument) : HackerElite::ImageOptions{};
        const int count = argc - first;
        std::vector<std::uint8_t> bytes;
        HackerElite::GatewayDefinitions gateways;
        if (!listMode && count == 2) {
            bytes = HackerElite::ResourceArchive(std::filesystem::path(argv[first])).read(argument(first + 1));
            if (gatewaysMode)
                gateways.load(bytes);
        } else if (count == (listMode ? 5 : gatewaysMode ? 3 : 4) && argument(first) == "--dataset"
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
            } else {
                bytes = resources.read(argument(first + 3));
            }
        } else {
            std::cerr << "Usage: hacker-elite-probe [--image [--scale WIDTH HEIGHT] [--alpha OPACITY]]\n"
                         "       {ARCHIVE MEMBER | --dataset windows-linux|macos DIRECTORY MEMBER}\n"
                         "       hacker-elite-probe --gateways {ARCHIVE MEMBER | --dataset VARIANT DIRECTORY}\n"
                         "       hacker-elite-probe --list --dataset VARIANT DIRECTORY RESOURCE-DIRECTORY NAME-FRAGMENT\n";
            return 2;
        }
        if (gatewaysMode) {
            std::cout << gatewayReport(gateways).dump(2) << '\n';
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
