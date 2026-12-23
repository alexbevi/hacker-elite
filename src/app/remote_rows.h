// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/view_list.h"
#include "game/game_session.h"
#include <map>
#include <variant>

namespace HackerElite {
class RemoteSnapshot {
public:
    RemoteSnapshot(std::string_view source, RemoteOperation operation, GameSession &session,
                   const RemoteSnapshot *previous);
    ViewList::Model model(const ViewSource &view) const;
    void commit(GameSession &session);

private:
    struct Version {
        SessionText label;
        std::optional<float> value;
    };
    using Versions = std::vector<Version>;
    std::variant<Versions, AgentRankings> _rows;
    std::optional<SessionRankings> _pending;

    static ViewList::Model versionsModel(const Versions &rows, const ViewSource &view);
    static ViewList::Model rankingsModel(const AgentRankings &standings);
};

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
