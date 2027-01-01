// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/game_entry.h"
#include "app/view_menu.h"
#include "audio/sound_command.h"
#include "game/game_session.h"
#include "ui/message_box.h"
#include <utility>

namespace HackerElite {
class SoftwareLauncher {
public:
    struct Selection {
        InstalledSoftwareSelection program;
        std::vector<PlaySound> cues;
    };
    using Launch = std::function<bool(const Selection &)>;
    static constexpr std::string_view snapshot = "installed-software";
    SoftwareLauncher(SDL_Renderer &renderer, ViewSource source, ButtonManager &buttons, MessageBox &messages,
                     GameSession &session, std::uint32_t now, std::string_view route,
                     ScriptCancellation cancellation = {}, Launch launch = {},
                     std::shared_ptr<const ContentSet> retainedContent = {});
    ~SoftwareLauncher() { cancel(); }
    static void reload(std::unique_ptr<SoftwareLauncher> &active, ViewSource source, std::uint32_t now);
    std::unique_ptr<SoftwareLauncher> prepareForGateway(const CatalogLoginData &shared, const FileBank &bank,
                                                        std::uint32_t now) const;
    std::string_view routeName() const { return _form->operation; }
    std::vector<std::shared_ptr<Button>> registrations() const { return _menu.registrations(); }
    void setEventTime(std::uint32_t now) noexcept { _now = now; }
    void event(const SDL_Event &event, std::uint32_t now);
    void update(std::uint32_t now);
    void draw();
    void raise() { if (live()) _menu.raise(); }
    bool animating() const { return live() && !_failed && _menu.animating(_now); }
    bool visible() const { return live() && _menu.visible(); }
    std::optional<std::string> takeError() { return std::exchange(_error, {}); }
    std::vector<SoundCommand> takeSoundCommands();
    void cancel();

private:
    enum class Composition { Open, Restore };
    SoftwareLauncher(SDL_Renderer &renderer, ViewSource source, ButtonManager &buttons, MessageBox &messages,
                     GameSession &session, std::uint32_t now, ScriptCancellation cancellation, Launch launch,
                     std::string_view route, std::shared_ptr<const ContentSet> retainedContent);
    bool live() const;
    void fail(const std::exception &why);
    void dispatch(const std::string &action, Button &button, ViewMenu::Event event);
    struct InventoryViews {
        std::unique_ptr<ScriptProgram> labels, legacyLaunch;
    };
    void bindInventory(std::vector<ScriptHostFunction> &host, ViewMenu::Batch &batch, const FileBank &bank,
                       InventoryViews &views) const;
    void invoke(const std::string &action, const ViewMenu::Row *row, ViewMenu::Event event,
                Composition composition = Composition::Open, const FileBank *initialBank = nullptr,
                std::optional<bool> *restorePath = nullptr);
    struct NoticeKeys { std::string title, body; };
    std::optional<NoticeKeys> unavailableNotice(const ViewMenu::Row &row) const;
    void launch(const ViewMenu::Row &row, std::optional<NoticeKeys> notice, std::vector<PlaySound> cues);
    CatalogSelection caption(ScriptProgram &policy, const std::string &title, const std::string &fallback) const;

    SDL_Renderer &_renderer;
    ButtonManager &_buttons;
    MessageBox &_messages;
    GameSession &_session;
    std::uint64_t _revision;
    std::string _agent, _locale;
    std::uint32_t _now;
    ScriptCancellation _cancellation;
    Launch _launch;
    Message _canonicalVersion;
    std::optional<std::string> _error;
    bool _failed = false;
    SoundCommandQueue _sounds;
    std::weak_ptr<Button> _dialog;
    std::shared_ptr<const ContentSet> _retainedContent;
    std::shared_ptr<GameEntry::Form> _form;
    ViewMenu _menu;
};
} // namespace HackerElite
