// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <miniz.h>
#include <nlohmann/json.hpp>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <initializer_list>
#include <span>
#include <stdexcept>
#include <string_view>
#include <utility>
#include <vector>

namespace HackerElite::Test {
inline std::vector<std::uint8_t> wireTextFrame(std::string_view text) {
    std::vector<std::uint8_t> bytes{'H', 'E', 'S', 'E', 'S', 'S', '0', '1'};
    bytes.insert(bytes.end(), text.begin(), text.end());
    const std::uint32_t checksum = mz_crc32(MZ_CRC32_INIT, bytes.data(), bytes.size());
    for (unsigned shift = 0; shift < 32; shift += 8)
        bytes.push_back(static_cast<std::uint8_t>(checksum >> shift));
    return bytes;
}

inline void convertToLegacyRecurringRows(nlohmann::json &body, std::initializer_list<std::string_view> names) {
    for (const auto name : names) {
        bool found = false;
        for (auto &row : body.at("state").at("world_schedule").at("events")) {
            if (row.at("kind") != "pack-stateless" || row.at("pack").at("owner") != "hacker-elite" ||
                row.at("pack").at("name") != name)
                continue;
            if (row.at("pack").at("payload") != "")
                throw std::runtime_error("Legacy recurring fixture carries a payload");
            row["kind"] = name;
            row.erase("pack");
            found = true;
        }
        if (!found) throw std::runtime_error("Missing recurring event in saved fixture");
    }
}

inline void convertToLegacyAttachedRows(nlohmann::json &body, std::string_view attachment) {
    bool found = false;
    for (auto &row : body.at("state").at("world_schedule").at("events")) {
        if (!row.contains(attachment)) continue;
        const auto &pack = row.at("pack");
        if (row.at("kind") != "pack-stateless" || pack.at("owner") != "hacker-elite" || pack.at("payload") != "v1")
            throw std::runtime_error("Invalid attached event fixture");
        row["kind"] = pack.at("name");
        row.erase("pack");
        found = true;
    }
    if (!found) throw std::runtime_error("Missing attached event in saved fixture");
}

inline void convertToLegacyNpcAttemptRows(nlohmann::json &body) {
    bool found = false;
    for (auto &row : body.at("state").at("world_schedule").at("events")) {
        if (row.at("kind") != "pack-stateless" || row.at("pack").at("owner") != "hacker-elite" ||
            row.at("pack").at("name") != "npc-attempt")
            continue;
        auto name = row.at("pack").at("payload");
        row["kind"] = "npc-attempt";
        row["agent"] = std::move(name);
        row.erase("pack");
        found = true;
    }
    if (!found) throw std::runtime_error("Missing NPC attempt in saved fixture");
}

inline void convertToLegacyPlotSceneRows(nlohmann::json &body) {
    bool found = false;
    for (auto &row : body.at("state").at("world_schedule").at("events")) {
        if (row.at("kind") != "pack-stateless" || row.at("pack").at("owner") != "hacker-elite" ||
            row.at("pack").at("name") != "plot-scene")
            continue;
        row["plot"] = nlohmann::json::parse(row.at("pack").at("payload").get<std::string>());
        row["kind"] = "plot-scene";
        row.erase("pack");
        found = true;
    }
    if (!found) throw std::runtime_error("Missing plot scene in saved fixture");
}

inline void writeSessionWireFrame(const std::filesystem::path &path, const nlohmann::json &body) {
    const auto bytes = wireTextFrame(body.dump());
    std::ofstream output(path, std::ios::binary);
    output.write(reinterpret_cast<const char *>(bytes.data()), bytes.size());
    output.close();
    if (!output) throw std::runtime_error("Cannot write session record fixture");
}

inline void writeLegacyRecurringRows(const std::filesystem::path &path, std::span<const std::uint8_t> record,
                                     std::initializer_list<std::string_view> names) {
    auto body = nlohmann::json::parse(record.begin() + 8, record.end() - 4);
    convertToLegacyRecurringRows(body, names);
    writeSessionWireFrame(path, body);
}

inline void writeLegacyAttachedRows(const std::filesystem::path &path, std::span<const std::uint8_t> record,
                                    std::string_view attachment) {
    auto body = nlohmann::json::parse(record.begin() + 8, record.end() - 4);
    convertToLegacyAttachedRows(body, attachment);
    writeSessionWireFrame(path, body);
}

}
