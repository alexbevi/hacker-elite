// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/access_log_rows.h"
#include "game/session_account.h"
#include <stdexcept>

namespace HackerElite {
namespace {
template<class Bank> AccessLogSpan visibleSpan(const Bank &bank) {
    AccessLogSpan span;
    for (int i = 0; i < static_cast<int>(bank.entries().size()); ++i) {
        if (!bank.entries()[i].visible) continue;
        if (span.first == -1) span.first = i;
        span.last = i;
    }
    return span;
}
}
AccessLogSpan accessLogSpan(const AccessLogBank &bank) { return visibleSpan(bank); }
AccessLogSpan accessLogSpan(const SessionAccountLogBank &bank) { return visibleSpan(bank); }
const AccessLog *visibleAccessLog(const AccessLogBank &bank, int index) {
    const auto &entries = bank.entries();
    if (index < 0 || index >= static_cast<int>(entries.size())) return nullptr;
    const auto &entry = entries[index].visible;
    return entry ? &*entry : nullptr;
}

std::int64_t logNumber(const AccessLog &log, std::string_view field) {
    if (field == "type") return log.type;
    if (field == "date") return log.date;
    if (field == "fields") return int(bool(log.data[0])) + 2 * int(bool(log.data[1]));
    throw std::runtime_error("Unknown log number");
}

std::string logValue(const AccessLog &log, std::string_view field, int word) {
    std::string_view text;
    if (field == "source") text = log.source;
    else if (field == "data1" || field == "data2") {
        const auto &value = log.data[field == "data1" ? 0 : 1];
        if (value) text = *value;
    } else throw std::runtime_error("Unknown log field");

    constexpr std::string_view space = " \t\n\r\f\v";
    while (word > 0) {
        const auto start = text.find_first_not_of(space);
        if (start == text.npos) return {};
        text.remove_prefix(start);
        const auto end = text.find_first_of(space);
        if (--word == 0) return std::string(text.substr(0, end));
        if (end == text.npos) return {};
        text.remove_prefix(end);
    }
    return std::string(text);
}
} // namespace HackerElite
