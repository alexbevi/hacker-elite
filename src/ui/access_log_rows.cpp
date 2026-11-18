// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/access_log_rows.h"
#include "game/session_account.h"
#include <utility>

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
CatalogSelection accessLogDescription(const CatalogSet &catalogs, std::string_view locale, const AccessLog &log) {
    const std::string prefix = "org.hackerelite.base:remote.logs.action.";
    const auto plain = [&](const char *key) { return catalogs.lookup(locale, prefix + key); };
    const auto format = [&](const char *key, MessageArguments arguments) {
        return catalogs.format(locale, prefix + key, arguments);
    };
    if (log.type == -1) return plain("deleted");
    if (log.type == 2) return format("established", {{"source", log.source}});
    if (log.type == 3) return format("closed", {{"source", log.source}});
    if (log.type == 6 || log.type == 7) {
        const auto invalid = log.type == 6 ? "invalid-transfer-to" : "invalid-transfer-from";
        if (!log.data[0] || !log.data[1]) return plain(invalid);
        const auto &data = *log.data[0];
        const auto token = [&](std::size_t &at) {
            at = data.find_first_not_of(" \t\n\r\f\v", at);
            if (at == data.npos) return std::string{};
            const auto end = data.find_first_of(" \t\n\r\f\v", at);
            auto text = data.substr(at, end == data.npos ? end : end - at);
            at = end; return text;
        };
        std::size_t at = 0;
        auto address = token(at), account = token(at);
        if (address.empty() || address.size() > 23 || account.empty() || account.size() > 15) return plain(invalid);
        return format(log.type == 6 ? "transfer-to" : "transfer-from",
            {{"amount", *log.data[1]}, {"address", std::move(address)}, {"account", std::move(account)}});
    }
    if (!log.data[0]) return plain("invalid");
    if (log.type == 4) return format("opened", {{"destination", *log.data[0]}});
    if (log.type == 5) return format("routed", {{"source", log.source}, {"destination", *log.data[0]}});
    return format("from", {{"source", log.source}, {"description", *log.data[0]}});
}
} // namespace HackerElite
