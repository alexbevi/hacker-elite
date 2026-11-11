// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/game_session.h"
#include "resources/resources.h"
#include "ui/button_manager.h"
#include "ui/text_renderer.h"

namespace HackerElite {
// Native signed width, including masked x87 integer-indefinite for a zero divisor.
std::int32_t fileCopierProgressWidth(const FileCopierState &state);
class FileCopierWindow {
  public:
    // Shared services and session outlive the view. Destruction hides it;
    // Close removes its task. Captions/movement are separate from game counters.
    FileCopierWindow(SDL_Renderer &renderer, const IcuData &data, const ContentSet &content, std::string locale,
                     const FontSet &fonts, const Resources &resources, ButtonManager &buttons, GameSession &session,
                     TaskHandle task, std::uint32_t now, bool localized);
    ~FileCopierWindow();
    FileCopierWindow(const FileCopierWindow &) = delete;
    FileCopierWindow &operator=(const FileCopierWindow &) = delete;
    TaskHandle task() const;
    bool active() const;
    bool animating() const;
    void update(std::uint32_t now, bool inputBlocked);
    void draw();
    void raise();

  private:
    struct State;
    std::shared_ptr<State> _state;
};
} // namespace HackerElite
