// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/view_list.h"
#include "app/remote_view.h"
#include "content/view_action.h"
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
    enum class Update { None, Refresh, Redraw };
    static std::unique_ptr<RemoteRows> open(std::string_view collection, RemoteOperation operation, GameSession &session,
                                            const ViewSource &view, const std::string &target,
                                            std::optional<RemoteCheckout> checkout, SoundCommandQueue &sounds);
    virtual ~RemoteRows() = default;
    virtual bool stopsOnError() const { return false; }
    virtual bool selector() const { return false; }
    virtual std::unique_ptr<RemoteRows> browse(const std::string &) const {
        throw std::runtime_error("Collection has no categories");
    }
    virtual void arguments(std::vector<ScriptValue> &args) const = 0;
    virtual void compose(ViewList &list, std::string &state, const std::string &address, std::uint32_t now,
                         const ViewCommand *command) = 0;
    virtual Update update() const = 0;
    virtual void rejectRefresh(const ViewList &) {}

private:
    static std::unique_ptr<RemoteRows> hardwareRows(GameSession &session, RemoteCheckout checkout);
    static std::unique_ptr<RemoteRows> softwareOffers(GameSession &session, const ViewSource &view,
                                                      const std::string &target, RemoteCheckout checkout,
                                                      SoundCommandQueue &sounds);
};

} // namespace HackerElite
