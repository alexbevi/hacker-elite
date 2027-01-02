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
                   const ContentSet &rules, const RemoteSnapshot *previous);
    ViewList::Model model(const ViewSource &view, const std::string &target, ViewList &list) const;
    void arguments(std::vector<ScriptValue> &args) const;
    void commitEntry(GameSession &session, const ContentSet &rules);
    RemoteSnapshot browse(GameSession &session, const std::string &argument) const;
    void commitRecord(GameSession &session, const ContentSet &rules, ViewList &list, std::uint32_t now);

private:
    struct Version {
        SessionText label;
        std::optional<float> value;
    };
    using Versions = std::vector<Version>;
    explicit RemoteSnapshot(HostRecordView record) : _rows(std::move(record)) {}
    std::variant<Versions, AgentRankings, HostRecordView> _rows;
    std::optional<SessionRankings> _pending;
    std::optional<SessionHostRecords> _entry;

    static ViewList::Model recordModel(const HostRecordView &record, const ViewSource &view,
                                       const std::string &target, ViewList &list);

    static ViewList::Model versionsModel(const Versions &rows, const ViewSource &view);
    static ViewList::Model rankingsModel(const AgentRankings &standings);
};

class RemotePanels {
public:
    enum class Panel { List, Form };
    using Render = std::function<void(ViewList &)>;
    virtual ViewList &show(Panel panel, const Render &render) = 0;

protected:
    ~RemotePanels() = default;
};

class WorldRows {
public:
    virtual void pointer(bool down) = 0;
    virtual void publishWorld(ViewList &list, std::string &page, const std::string &address, std::uint32_t now,
                              const SessionState &preview, const std::function<void()> &publish) = 0;

protected:
    ~WorldRows() = default;
};

class RemoteRows {
public:
    enum class Update { None, Refresh, Redraw };
    static std::unique_ptr<RemoteRows> open(std::string_view collection, RemoteOperation operation, GameSession &session,
                                            ViewSource &view, const std::string &target, RemotePanels &panels,
                                            std::optional<RemoteActions> checkout, SoundCommandQueue &sounds);
    virtual ~RemoteRows() = default;
    virtual WorldRows *world() { return nullptr; }
    virtual std::optional<RemoteTransition> takeTransition() { return {}; }
    virtual bool available() const { return true; }
    virtual bool stopsOnError() const { return false; }
    virtual bool suspended() const { return false; }
    virtual void rejectUpdate() {}
    virtual bool tracksHover() const { return selector(); }
    virtual bool selector() const { return false; }
    virtual std::unique_ptr<RemoteRows> browse(const std::string &) const {
        throw std::runtime_error("Collection has no categories");
    }
    virtual std::string_view stateTransitionCommand() const { return {}; }
    virtual void arguments(std::vector<ScriptValue> &args) const = 0;
    virtual void compose(ViewList &list, std::string &state, const std::string &address, std::uint32_t now,
                         const ViewCommand *command) = 0;
    virtual Update update() const = 0;
    virtual void rejectRefresh(const ViewList &) {}

private:
    static std::unique_ptr<RemoteRows> missionOffers(GameSession &session, const ViewSource &view,
                                                     const std::string &target, RemoteActions actions);
    static std::unique_ptr<RemoteRows> gatewayOffers(GameSession &session, ViewSource &view, const std::string &target,
                                                     RemotePanels &panels, RemoteActions checkout);
    static std::unique_ptr<RemoteRows> hardwareRows(GameSession &session, const ContentSet &views, RemoteActions checkout);
    static std::unique_ptr<RemoteRows> softwareOffers(GameSession &session, const ViewSource &view,
                                                      const std::string &target, RemoteActions checkout,
                                                      SoundCommandQueue &sounds);
};

} // namespace HackerElite
