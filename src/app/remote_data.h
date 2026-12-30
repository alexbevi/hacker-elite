// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/session_state.h"
#include <stdexcept>
#include <string_view>

namespace HackerElite {

// The caller grants access and resolves the computer address before borrowing its bank.
inline const FileBank &readRemoteFileBank(const SessionState &world, std::string_view computer) {
    const auto *host = world.findHost(computer);
    if (!host || !host->files) throw std::logic_error("Remote file bank is unavailable");
    return *host->files;
}

inline const AccessLogBank &readRemoteLogBank(const SessionState &world, std::string_view computer) {
    const auto *host = world.findComputer(computer);
    if (!host || !host->logs) throw std::logic_error("Remote log bank is unavailable");
    return *host->logs;
}

inline std::int64_t remoteFileNumber(const FileData &file, std::string_view field) {
    if (field == "size") return file.size;
    if (field == "type") return file.type;
    if (field == "encrypted") return file.encrypted;
    if (field == "compressed") return file.compressed;
    throw std::runtime_error("Unknown file field");
}

} // namespace HackerElite
