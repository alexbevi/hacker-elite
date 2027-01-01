// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "audio/sound_command.h"
#include "game/session_hud_state.h"
#include "app/local_pane.h"
#include "app/view_form.h"
#include <functional>
#include <optional>
#include <string_view>
#include <variant>

struct SDL_Renderer;

namespace HackerElite {
class ButtonManager;
class ContentSet;
class GameSession;
class FileBank;
struct SessionState;
struct CatalogLoginData;
class MessageBox;
class MailDraftEditor;
class NotificationDocument;
struct SessionGateway;
struct GatewayDefinition;

struct MemoryViewState {
    int offset = 0, hoveredGroup = 0;
};

class LocalFormPane final : public LocalPane {
public:
    enum class Display { Pane, Layout };
    // Capture display facts without retaining the file bank or borrowing from the live session.
    struct Hardware {
        const SessionGateway &gateway;
        const GatewayDefinition &definition;
        Display display = Display::Pane;
    };
    struct RegisteredForm {
        std::optional<PlaySound> closeSound;
        std::optional<HudStatusState> status;
    };
    struct Accounts {
        const GameSession &session;
    };
    struct Files {
        GameSession &session;
        MemoryViewState initial;
    };
    struct Connection {
        GameSession &session;
    };
    struct Notification {
        GameSession &session;
        NotificationIdentity entry;
        const SessionState *candidate = nullptr;
    };
    struct Draft {
        GameSession &session;
        SessionDraft value;
        const MailPrefill *reply = nullptr;
    };
    using Source = std::variant<Hardware, RegisteredForm, Accounts, Files, Connection, Notification, Draft>;
    using IsCurrent = std::function<bool()>;
    static constexpr std::string_view draftSnapshot = "mail-draft";
    static constexpr std::string_view connectionSnapshot = "connection-systems";
    static constexpr std::string_view filesSnapshot = "gateway-files";
    static constexpr std::string_view accountsSnapshot = "player-accounts";
    static constexpr std::string_view statusSnapshot = "agent-status";
    static constexpr std::string_view hardwareSnapshot = "gateway-hardware";
    static constexpr std::string_view layoutSnapshot = "gateway-layout";
    std::string_view operation() const { return _operation; }
    std::string_view snapshot() const;
    LocalFormPane(SDL_Renderer &renderer, const CatalogLoginData &shared, const ContentSet &content,
                   ButtonManager &buttons, MessageBox &messages, Source source, IsCurrent current, std::uint32_t now,
                   std::string_view operation, std::shared_ptr<const ContentSet> retainedContent = {});
    ~LocalFormPane() override;
    void setEventTime(std::uint32_t now);
    std::string_view kind() const;
    std::string_view updatePhase() const { return _updatePhase; }
    void update(std::uint32_t now, bool animateButtons = true);
    bool event(const SDL_Event &event);
    void synchronizeInput();
    void storeState();
    SessionDraft draft() const;
    void publishWorld(const SessionState &preview, const std::function<void()> &publish);
    void publishFileBank(const FileBank &preview, const std::function<void()> &publish);
    MemoryViewState memoryViewState() const;
    void preflight(HudStatusRatings ratings);
    void preflight(const SessionState &candidate);
    std::unique_ptr<LocalFormPane> prepareHardware(Hardware source, std::uint32_t now) const;
    void reload(const ContentSet &content, std::uint32_t now);
    void draw() override;
    void raise();
    bool animating() const override;
    std::vector<std::shared_ptr<Button>> registrations() const override;
    const std::optional<PlaySound> &closeSound() const override;
    struct TargetRequest {
        std::string endpoint;
        std::size_t ordinal;
        SDL_Rect bounds;
    };
    std::optional<TargetRequest> takeTargetRequest();
    bool isComposer() const { return _editor != nullptr; }
    bool isNotification() const { return _document != nullptr; }
    bool isMission() const;
    bool current() const;
    NotificationIdentity entry() const;
    bool isConnectionAnalysis() const { return _connection != nullptr; }
    bool isMemory() const { return _files != nullptr; }
    bool isFinance() const { return _accounts != nullptr; }
    bool isStatus() const { return _registeredForm && _registeredForm->status.has_value(); }
    bool isInspection() const { return isStatus() || _hardware != nullptr; }
    std::optional<Command> takeCommand() override;
    std::optional<std::string> takeError() override;
    std::string_view diagnosticSource() const override;
    void cancel();

private:
    struct HardwareSnapshot;
    struct AccountTable;
    struct FileTable;
    struct ConnectionScan;
    std::unique_ptr<ViewForm> compose(const ContentSet &content, std::optional<HudStatusRatings> ratings,
                                      std::optional<PlaySound> &cue, std::uint32_t now,
                                      AccountTable *accounts = nullptr, const FileTable *files = nullptr,
                                      ConnectionScan *connection = nullptr, NotificationDocument *document = nullptr,
                                      const SessionState *notificationCandidate = nullptr);
    std::pair<std::unique_ptr<ViewForm>, std::unique_ptr<MailDraftEditor>> composeDraft(
        const ContentSet &content, const Draft &draft, std::uint32_t now);
    void refreshFiles(FileBank bank, int offset, const std::function<void()> &publish = {});
    void targetFile(int row, std::string_view argument);
    std::optional<HudStatusRatings> ratings() const;
    bool registered() const;
    void activate(const ViewForm::Event &event);
    void failure(const std::exception &why, bool freeze = true);

    SDL_Renderer &_renderer;
    const CatalogLoginData &_shared;
    ButtonManager &_buttons;
    MessageBox &_messages;
    std::string _operation;
    std::optional<RegisteredForm> _registeredForm;
    std::unique_ptr<const HardwareSnapshot> _hardware;
    std::unique_ptr<AccountTable> _accounts;
    std::unique_ptr<FileTable> _files;
    std::unique_ptr<ConnectionScan> _connection;
    std::unique_ptr<NotificationDocument> _document;
    std::optional<TargetRequest> _targetRequest;
    std::shared_ptr<const ContentSet> _retainedContent;
    IsCurrent _current;
    std::uint32_t _now;
    std::unique_ptr<ViewForm> _view;
    std::unique_ptr<MailDraftEditor> _editor;
    std::string_view _updatePhase;
    std::optional<PlaySound> _closeSound;
    std::optional<std::string> _error;
    std::weak_ptr<Button> _dialog;
    std::optional<Command> _request;
    bool _failed = false;
};
} // namespace HackerElite
