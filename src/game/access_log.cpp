// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/access_log.h"
#include <nlohmann/json.hpp>
#include <stdexcept>
#include <string_view>
#include <utility>

namespace HackerElite {
namespace {
void require(bool value) {
    if (!value) throw std::runtime_error("Invalid access-log fields or bank");
}
void text(std::string_view value, std::size_t limit) {
    require(value.size() <= limit && value.find('\0') == value.npos);
    (void)nlohmann::json(value).dump();
}
} // namespace
void AccessLog::validate() const {
    require(date != 0);
    text(source, 23);
    text(owner, 127);
    for (const auto &field : data)
        if (field) text(*field, AccessLogBank::maxDataBytes);
}
AccessLogBank AccessLogBank::restore(std::vector<AccessLogPair> logs) {
    AccessLogBank bank;
    bank._logs = std::move(logs);
    bank.validate();
    return bank;
}
void AccessLogBank::append(AccessLog log) {
    log.validate();
    require(_logs.size() < maxSlots);
    AccessLogPair pair{log, std::move(log)};
    _logs.push_back(std::move(pair));
}
void AccessLogBank::validate() const {
    require(_logs.size() <= maxSlots);
    for (const auto &pair : _logs) {
        require(!pair.visible || pair.original);
        if (pair.visible) pair.visible->validate();
        if (pair.original) pair.original->validate();
    }
}
} // namespace HackerElite
