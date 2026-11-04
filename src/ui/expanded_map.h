// SPDX-License-Identifier: GPL-3.0-or-later
/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#pragma once
#include "audio/sound_command.h"
#include "game/game_session.h"
#include "resources/resources.h"
#include "ui/map_route.h"
#include "ui/message_box.h"
#include "ui/theme.h"

namespace HackerElite {
enum class ExpandedMapAction { Close, Save, Load, Reset, Edit, Connect, Disconnect };
struct ExpandedMapRequest {
    ExpandedMapAction action;
    std::string address;
};
class ExpandedMap {
public:
    // Shared services/renderer outlive this prepared owner. UI seed is independent
    // of gameplay RNG. Construction prepares text, images, labels and controls.
    ExpandedMap(SDL_Renderer &renderer, const IcuData &data, const ContentSet &content, std::string locale,
                const FontSet &fonts, const Theme &theme, ButtonManager &buttons, MessageBox &messages,
                GameSession &session, const SessionState &initial, const Resources &resources, int screenWidth,
                std::uint32_t uiSeed, bool forceLocalized = false, ScriptCancellation cancellation = {});
    ~ExpandedMap();
    ExpandedMap(const ExpandedMap &) = delete;
    ExpandedMap &operator=(const ExpandedMap &) = delete;
    void start() noexcept;
    void setEventTime(std::uint32_t now) noexcept;
    // Convenience dispatch for isolated use. Desktop will dispatch its shared manager once.
    void event(const SDL_Event &event, std::uint32_t now);
    void update(std::uint32_t now);
    void draw();
    bool animating() const;
    // Capture/recheck route, saved route, visible input and session publication before delivery.
    // Requests do not mutate state. Selected save_route publishes a checked in-memory snapshot.
    std::optional<ExpandedMapRequest> takeRequest();
    std::vector<SoundCommand> takeSoundCommands();
    std::optional<std::string> takeError();
    void cancel();

private:
    friend class Desktop;
    std::vector<std::shared_ptr<Button>> registrations() const;
    MapAnimation animation() const noexcept;
    void setAnimation(MapAnimation value) noexcept;
    void prepareResume(const SessionState &model);
    void clearStatus() noexcept;
    struct State;
    std::shared_ptr<State> _state;
};
} // namespace HackerElite
