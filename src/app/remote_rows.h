// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/view_list.h"
#include "game/game_session.h"
#include <map>

namespace HackerElite {
class RemoteRows {
public:
    RemoteRows(std::string_view collection, RemoteOperation operation, const GameSession &session, const ViewSource &view);
    int count() const;
    bool changed() const;
    void rejectRefresh(const ViewList &list);
    void compose(ViewList &list, const std::string &state, const std::string &address, std::uint32_t now,
                 std::optional<std::string_view> selection);

private:
    const GameSession &_session;
    const ViewSource &_view;
    using Snapshot = std::map<int, SessionNews>;
    Snapshot _visible;
    std::optional<Snapshot> _rejected;
    std::optional<SessionNews> _selected;
    int _observedCount = -1;

    CatalogSelection caption(const SessionNewsText &value) const;
    std::optional<CatalogSelection> cell(const SessionNews &story, std::string_view field) const;
};
} // namespace HackerElite
