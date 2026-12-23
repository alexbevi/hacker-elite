// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/view_list.h"
#include "game/game_session.h"
#include <map>

namespace HackerElite {
class RemoteSnapshot {
public:
    RemoteSnapshot(std::string_view source, RemoteOperation operation, const SessionState &state,
                   const RemoteSnapshot *previous);
    ViewList::Model model(const ViewSource &view) const;

private:
    struct Version {
        SessionText label;
        std::optional<float> value;
    };
    std::vector<Version> _versions;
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
