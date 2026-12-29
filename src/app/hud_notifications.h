// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "audio/sound_command.h"
#include "game/session_hud_state.h"
#include "resources/resources.h"
#include "scripts/program.h"
#include "ui/message_box.h"
#include "ui/notification_identity.h"
#include <string>

namespace HackerElite {
struct NotificationRequest {
    NotificationIdentity entry;
    bool close;
    std::string action;
};
class HudNotifications {
public:
    static constexpr std::string_view operation = "hud.notifications";
    class Change {
    public:
        Change(Change &&) noexcept;
        ~Change();
        Change(const Change &) = delete;
        Change &operator=(const Change &) = delete;
        void select(std::optional<NotificationIdentity> entry);

    private:
        friend class HudNotifications;
        friend class HudNotificationsView;
        struct Data;
        explicit Change(std::unique_ptr<Data> data);
        std::unique_ptr<Data> _data;
    };
    // Initial presentation can prepare from a candidate before live publication.
    HudNotifications(const ContentSet &content, std::string locale, ButtonManager &buttons, MessageBox &messages,
                     HudNotificationState initial, const Resources &resources, int width,
                     int height, std::uint32_t now, ScriptCancellation cancellation = {});
    // After candidate preflight and live publication; does not allocate.
    void start() noexcept;
    ~HudNotifications();
    HudNotifications(const HudNotifications &) = delete;
    HudNotifications &operator=(const HudNotifications &) = delete;
    // Route shared input/overlays only once in the desktop owner.
    void setEventTime(std::uint32_t now) noexcept;
    void event(SDL_Renderer &renderer, const SDL_Event &event, std::uint32_t now);
    void update(std::uint32_t now, bool running, std::optional<HudNotificationState> next = {},
                bool animations = true);
    void rebaseClock(std::uint32_t now) noexcept;
    void setSelection(std::optional<NotificationIdentity> selected);
    bool current(NotificationIdentity entry) const;
    bool animating() const;
    std::optional<NotificationRequest> takeRequest();
    std::optional<std::string> takeError();
    std::vector<SoundCommand> takeSoundCommands();
    void cancel();

private:
    friend class HudNotificationsView;
    friend class Desktop;
    // Synchronous owner-thread preflight; do not dispatch input while it exists.
    std::vector<std::shared_ptr<Button>> registrations() const;
    std::unique_ptr<HudNotifications> prepareReload(const ContentSet &content, const Resources &resources,
                                                     std::uint32_t now) const;
    const HudNotificationState &published() const noexcept;
    Change prepareChange(HudNotificationState next, std::uint32_t now);
    void publishChange(Change &change) noexcept;
    struct State;
    std::shared_ptr<State> _state;
};
class HudNotificationsView {
public:
    HudNotificationsView(SDL_Renderer &renderer, const HudNotifications &notifications);
    void draw(const HudNotifications &notifications);

private:
    friend class Desktop;
    void preflight(const HudNotifications::Change &change);
    SDL_Renderer *_renderer;
    std::array<std::array<std::unique_ptr<ImageTexture>, 3>, 2> _images;
};
} // namespace HackerElite
