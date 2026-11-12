/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#include "resources/gateway_definitions.h"
#include "resources/resources.h"

#include <iostream>
#include <stdexcept>

namespace {

using HackerElite::GatewayDefinitions;
using HackerElite::GatewayPoint;

void require(bool condition, const char *reason) {
    if (!condition)
        throw std::runtime_error(reason);
}

void load(GatewayDefinitions &catalog, std::string_view text) {
    catalog.load(std::span(reinterpret_cast<const std::uint8_t *>(text.data()), text.size()));
}

std::string one(std::string_view fields = "0 0 0 0 0 1 200 200 Raw description") {
    return "Columns\nnumgateways 1\nEmpty slots  \n" + std::string(fields) + "\nmodem 32767 0\npower 0 32767\n";
}

void preservedFormat() {
    GatewayDefinitions catalog;
    load(catalog, "Columns\r\nnumgateways 2\r\n\r\nGateway ALPHA       \r\n15000 1 4 0 0 1 200 200 Description\r\n"
                  "cpu 86 80\r\nmem 33 142 57 142\r\n81 142 105 142\r\nmodem 137 49\r\npower 15 28\r\n\r\n"
                  "Other\r\n1 0 0 7 1 2 300 230 \tOther  description  \t\r\nsec 10 20\r\nmodem 1 2\r\npower 3 4\r\n");
    const auto *first = catalog.find("Gateway ALPHA       ");
    require(first && catalog.entries().size() == 2, "missing ordered entries");
    require(!catalog.find("Gateway ALPHA") && !catalog.find("gateway ALPHA       "), "lookup trimmed or folded name");
    require(first->imageIndex == 0 && first->width == 200 && first->height == 200 && first->bandwidth == 1,
            "incorrect first metadata");
    require(first->cost == 15000 && first->maxUpgrades == 0 && first->description == "Description",
            "first catalogue metadata lost");
    require(first->cpus == std::vector<GatewayPoint>{{86, 80}} &&
                first->memory == std::vector<GatewayPoint>{{33, 142}, {57, 142}, {81, 142}, {105, 142}} &&
                first->security.empty() && first->modem == GatewayPoint{137, 49} &&
                first->power == GatewayPoint{15, 28},
            "slot order or continuation lost");
    const auto *second = catalog.find("Other");
    require(second && second->imageIndex == 1 && second->cpus.empty() && second->memory.empty() &&
                second->security == std::vector<GatewayPoint>{{10, 20}} && second->bandwidth == 2,
            "zero groups or image order lost");
    require(second->cost == 1 && second->maxUpgrades == 7 && second->description == "Other  description  \t",
            "description bytes or declaration order changed");

    auto text = one();
    for (auto &c : text)
        if (c == '\n')
            c = '\r';
    load(catalog, text + "ignored trailing file data");
    require(catalog.entries().size() == 1 && catalog.find("Empty slots  "), "reload did not replace catalog");
    require(catalog.entries().front().modem == GatewayPoint{32767, 0}, "coordinate bound rejected");

    text = one();
    text.replace(text.find("Empty slots  "), 13, std::string("Legacy ") + char(0xe9) + "  ");
    load(catalog, text);
    require(catalog.find(std::string("Legacy ") + char(0xe9) + "  "), "legacy bytes transcoded");
    const std::string description = std::string("Legacy ") + char(0xe9) + "  \t";
    load(catalog, one("9 0 0 12 0 1 200 200 \t" + description));
    require(catalog.entries().front().description == description, "legacy description bytes transcoded or trimmed");
    load(catalog, one("0 0 0 0 0 1 200 200 \t"));
    require(catalog.entries().front().description.empty() && catalog.entries().front().power == GatewayPoint{0, 32767},
            "empty description consumed a slot line");
}

void acceptedBounds() {
    GatewayDefinitions catalog;
    std::string text = "Columns\nnumgateways 128\n";
    for (int i = 0; i < 128; ++i) {
        text += "Gateway " + std::to_string(i) + "\n0 0 0 0 0 999999999 4096 4096\nmodem 0 0\npower 0 0\n";
    }
    load(catalog, text);
    require(catalog.entries().size() == 128 && catalog.entries().back().imageIndex == 127 &&
                catalog.entries().back().bandwidth == 999999999,
            "catalog or number bound rejected");
    text = "Columns\nnumgateways 1\n" + std::string(127, 'n') + "\n999999999 64 1024 999999999 64 1 4096 4096 " +
           std::string(255, 'd') + "\n";
    const auto group = [&](std::string_view label, int count) {
        text += label;
        for (int i = 0; i < count; ++i)
            text += " 32767 32767";
        text += '\n';
    };
    group("cpu", 64);
    group("mem", 1024);
    group("sec", 64);
    text += "modem 0 0\npower 0 0";
    load(catalog, text);
    const auto &entry = catalog.entries().front();
    require(entry.name.size() == 127 && entry.cpus.size() == 64 && entry.memory.size() == 1024 &&
                entry.security.size() == 64 && entry.memory.back() == GatewayPoint{32767, 32767},
            "name or slot bound rejected");
    require(entry.cost == 999999999 && entry.maxUpgrades == 999999999 && entry.description == std::string(255, 'd'),
            "catalogue metadata bound rejected");
}

void failedReloads() {
    GatewayDefinitions catalog;
    load(catalog, one());
    const auto *old = catalog.find("Empty slots  ");
    const auto reject = [&](std::string_view text) {
        try {
            load(catalog, text);
            throw std::logic_error("malformed catalog accepted");
        } catch (const std::runtime_error &error) {
            require(std::string_view(error.what()).starts_with("Gateway definitions:"), "unexpected parser error");
        }
        require(catalog.entries().size() == 1 && catalog.find("Empty slots  ") == old && old->bandwidth == 1 &&
                    old->description == "Raw description" && old->cost == 0 && old->maxUpgrades == 0,
                "failed reload replaced or invalidated catalog");
    };
    for (const auto count : {"0", "129", "-1", "1 extra", "1000000000", "+1"})
        reject("Columns\nnumgateways " + std::string(count) + "\n");
    for (const auto fields :
         {"-1 0 0 0 0 1 200 200", "0 65 0 0 0 1 200 200", "0 0 1025 0 0 1 200 200", "0 0 0 0 65 1 200 200",
          "0 0 0 0 0 0 200 200", "0 0 0 0 0 1 0 200", "0 0 0 0 0 1 200 4097", "0 0 0 0 0 1 200", "0 0 0 0 0 1 2x 200"})
        reject(one(fields));
    for (const auto slots :
         {"modem 32768 0\npower 0 0", "modem 0 -1\npower 0 0", "modem 1\n2\npower 0 0", "modem 1 2 3\npower 0 0",
          "MODEM 1 2\npower 0 0", "modem 1 2", "cpu 1 2\nmodem 1 2\npower 0 0"})
        reject("Columns\nnumgateways 1\nBad\n0 0 0 0 0 1 200 200\n" + std::string(slots));
    reject("");
    reject("numgateways 1\n");
    reject("Columns\nnumgateways 1\n" + std::string(128, 'n') + "\n0 0 0 0 0 1 200 200\nmodem 1 2\npower 3 4");
    reject(one("0 0 0 0 0 1 200 200 " + std::string(256, 'd')));
    reject(one("1000000000 0 0 0 0 1 200 200"));
    reject(one("0 0 0 1000000000 0 1 200 200"));
    auto duplicate = one();
    duplicate.replace(duplicate.find("numgateways 1"), 13, "numgateways 2");
    duplicate += one().substr(one().find("Empty slots"));
    reject(duplicate);
    auto nul = one();
    nul[nul.find("Empty")] = '\0';
    reject(nul);
    const auto valid = one();
    for (std::size_t i = 0; i < valid.find("power") + 6; ++i)
        reject(std::string_view(valid).substr(0, i));
    try {
        catalog.load(HackerElite::Resources{});
        throw std::logic_error("unmounted resources accepted");
    } catch (const std::runtime_error &) {
        require(catalog.find("Empty slots  ") == old, "failed resource read invalidated catalog");
    }
}

} // namespace

int main() {
    try {
        preservedFormat();
        acceptedBounds();
        failedReloads();
        std::cout << "Gateway definition contracts passed\n";
        return 0;
    } catch (const std::exception &error) {
        std::cerr << "Gateway definitions: " << error.what() << '\n';
        return 1;
    }
}
