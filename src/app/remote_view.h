// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/view_route.h"
#include "game/session_command.h"
#include "game/tutorial_progression.h"
#include "app/view_source.h"
#include "app/remote_page_input.h"
#include "audio/sound_command.h"
#include "game/game_session.h"
#include "ui/button_manager.h"
#include "ui/message_box.h"
#include <functional>
#include <variant>

namespace HackerElite {
struct RemoteActions {
    const ContentSet &rules;
    GatewayDefinitions &gateways;
    std::function<void(SessionSoftwarePurchase &)> software;
    std::function<void(SessionHardwarePurchase &)> hardware;
    std::function<void(SessionGatewayPurchase &)> gateway;
    std::function<void(SessionMissionAdmission &)> admit;
};

class RemoteRows;
struct RemoteBranch {
    static RemoteBranch devices(GameSession &session, const ContentSet &content);
    std::string name;
    std::function<std::unique_ptr<RemoteRows>(const ViewSource &, const ViewRoute &)> open;
    std::uint32_t *recordScanClock = nullptr;
    bool namedAdapter = false;
};

struct RemoteTransition {
    RemoteBranch branch;
    std::function<void()> publish;
    // The pending command owns the preview until publication.
    const SessionState *preview = nullptr;
};

enum class RemoteMenu { Main, Administration };
enum class RemoteViewExit { Menu, Disconnect };
using RemoteRoute = std::variant<RemoteMenu, RemoteOperation>;

class RemoteView final : public RemotePageInput {
  public:
    static std::string_view routeName(RemoteRoute destination, std::string_view branch);
    std::string_view routeName() const { return routeName(destination(), branch().name); }
    static ViewRoute lookup(const ContentSet &content, RemoteRoute destination, std::string_view branch = {});
    // Shared services, renderer and session outlive this embedded page tree.
    RemoteView(SDL_Renderer &renderer, ViewSource shared, ButtonManager &buttons, MessageBox &messages,
               GameSession &session, std::uint32_t now, RemoteRoute destination, ViewRoute route,
               const RemoteView *previous = nullptr, std::optional<RemoteActions> checkout = {},
               RemoteBranch branch = {}, const SessionAuthentication *login = nullptr,
               const RetainedLanMenuChoice *choice = nullptr);
    ~RemoteView() override;
    RemoteView(const RemoteView &) = delete;
    RemoteView &operator=(const RemoteView &) = delete;
    void commitEntry();
    bool reloadInPlace(const ContentSet &content, const ViewRoute &route, std::uint32_t now);
    bool consoleView() const noexcept { return bool(_console); }
    void publishWorld(const SessionState &preview, const std::function<void()> &publish);
    void publishFileBank(std::string_view address, const FileBank &preview, const std::function<void()> &publish);
    std::optional<RemoteTransition> takeTransition();
    const RemoteBranch &branch() const;
    void start() noexcept;
    bool editableForm() const;
    bool fileView() const;
    bool logView() const;
    void restoreFocus();
    bool takeTaskRevealRequest();
    bool event(const SDL_Event &event, std::uint32_t now) override;
    void update(std::uint32_t now);
    void draw() override;
    bool animating() const override;
    std::optional<int> presentationWakeDelay(std::uint32_t now) const override;
    bool takeRedrawRequest() override;
    const RemoteRoute &destination() const;
    std::optional<RemoteOperation> takeSelection();
    std::vector<RemoteOperation> allowedSelections() const;
    std::optional<RetainedLanMenuChoice> retainedChoice(RemoteOperation operation) const;
    TutorialRemotePage observation() const;
    std::optional<RemoteViewExit> takeExit();
    std::optional<SessionConsoleChange> takeConsoleDisconnection();
    std::optional<RemoteMenu> parentMenu() const;
    bool stopsOnError() const;
    std::vector<SoundCommand> takeSoundCommands() override;
    std::optional<PreparedSessionCommand> takeCommand();
    std::optional<std::string> takeError();
    std::vector<std::shared_ptr<Button>> registrations() const override;

  private:
    struct State;
    struct Console;
    std::shared_ptr<State> _state;
    std::unique_ptr<Console> _console;
};
} // namespace HackerElite
