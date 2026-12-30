// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "audio/sound_command.h"
#include "scripts/program.h"
#include "ui/button_group.h"
#include "content/content_set.h"
#include <optional>

namespace HackerElite {
class DesktopDialler {
public:
    // Owner thread. Renderer, font, theme, manager, resources and content outlive this owner.
    DesktopDialler(SDL_Renderer &renderer, const Font &font, const Theme &theme, ButtonManager &buttons,
                   const Resources &resources, const ContentSet &content, std::string viewTarget, std::string number,
                   ScriptCancellation cancellation = {});
    ~DesktopDialler();
    DesktopDialler(const DesktopDialler &) = delete;
    DesktopDialler &operator=(const DesktopDialler &) = delete;
    void update(std::uint32_t now, bool running);
    void draw();
    bool active() const;
    // Completion is delivered once. Controls remain until the caller finishes
    // routing and retires the owner, matching native callback-before-removal.
    bool takeCompletion();
    std::vector<SoundCommand> takeSoundCommands();
    std::optional<std::string> takeError();
    void cancel();

private:
    friend class Desktop;
    std::vector<std::shared_ptr<Button>> registrations() const;
    void raise() noexcept;
    bool completionPending();
    struct State;
    std::unique_ptr<State> _state;
};
} // namespace HackerElite
