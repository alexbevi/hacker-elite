// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/view_list.h"
#include "game/game_session.h"

namespace HackerElite {
class RemoteLogRows {
public:
    RemoteLogRows(GameSession &session, const ContentSet &siteContent, ViewSource source, RemoteOperation operation,
                  const SessionAuthentication *pending, const RetainedLanMenuChoice *choice);
    RemoteLogRows(const RemoteLogRows &previous, ViewSource source);
    bool lanLogServer() const { return _site == "lan-log"; }
    void arguments(std::vector<ScriptValue> &args, int slot, bool granted, bool retained) const;
    void compose(ViewList &view, const std::string &page, std::uint32_t now, std::optional<int> retainedOffset = {});
    void refresh(ViewList &view, const std::string &page, std::uint32_t now, bool retained);
    void publishWorld(ViewList &view, const std::string &page, std::uint32_t now,
                      const SessionState &preview, const std::function<void()> &publish);
    bool close(const ViewCommand &command, bool retained) const;
    void apply(ViewList &view, const std::string &page, std::uint32_t now, int slot,
               const ViewCommand &command, std::optional<std::uint32_t> retainedOwner);

private:
    using LogData = std::variant<AccessLogBank, SessionAccountLogBank>;
    bool canClose(bool retained) const;
    LogData read(bool retained) const;
    LogData preview(const SessionState &model) const;
    std::optional<AccessLog> row(const LogData &data, int slot) const;
    void compose(ViewList &view, const std::string &page, std::uint32_t now, const LogData &data,
                 int offset, int scroll, const std::function<void()> &publish = {});
    void refresh(ViewList &view, const std::string &page, std::uint32_t now, LogData data,
                 const std::function<void()> &publish = {});
    void pick(ViewList &view, const std::string &page, std::uint32_t now, int slot,
              std::optional<std::uint32_t> retainedOwner);

    GameSession &_session;
    ViewSource _source;
    LogData _logs;
    int _count = -1, _base = -1;
    std::string _site = "computer";
    std::string _address, _title;
    std::optional<FinancialAccountReference> _account;
};
} // namespace HackerElite
