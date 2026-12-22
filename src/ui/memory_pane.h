// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "game/game_session.h"
#include "resources/resources.h"
#include "ui/message_box.h"
#include "ui/remote_text.h"
#include "ui/scroll_bar.h"
#include "ui/pane_presentation.h"

namespace HackerElite {
struct MemoryViewState {
    int offset = 0, hoveredGroup = 0;
};
class MemoryPane final : public PanePresentation {
public:
    // Renderer, content, fonts, controls/dialogs and session outlive this owner.
    MemoryPane(SDL_Renderer &renderer, const IcuData &data, const ContentSet &content, std::string locale,
               const FontSet &fonts, const Theme &theme, ButtonManager &buttons, MessageBox &messages,
               GameSession &session, const Resources &resources, MemoryViewState initial, std::uint32_t now,
               bool forceLocalized = false, ScriptCancellation cancellation = {});
    ~MemoryPane() override;
    MemoryPane(const MemoryPane &) = delete;
    MemoryPane &operator=(const MemoryPane &) = delete;
    void setEventTime(std::uint32_t now) noexcept;
    void update(std::uint32_t now);
    // Observe scrollbar motion before the shared ButtonManager dispatch, including while paused.
    void event(const SDL_Event &event);
    void draw() override;
    bool takeCloseRequest();
    std::optional<std::string> takeError();
    void cancel();

private:
    friend class Desktop;
    void publishWorld(const SessionState &preview, const std::function<void()> &publish);
    void publishFileBank(const FileBank &preview, const std::function<void()> &publish);
    void publishInventory(const SessionGateway &preview, const std::function<void()> &publish);
    MemoryViewState viewState() const;
    std::vector<std::shared_ptr<Button>> registrations() const override;
    struct State;
    std::shared_ptr<State> _state;
};
} // namespace HackerElite
