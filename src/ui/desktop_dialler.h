// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "audio/sound_command.h"
#include "content/content_set.h"
#include "ui/phone_dialler.h"

namespace HackerElite {
class DesktopDialler {
public:
    // Owner thread. Renderer, content, font, theme, manager and resources outlive
    // this owner. Construction prepares the selected keypad before registration.
    DesktopDialler(SDL_Renderer &renderer, const ContentSet &content, const Font &font, const Theme &theme,
                   ButtonManager &buttons, const Resources &resources, std::string number,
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
    struct State;
    std::unique_ptr<State> _state;
};
} // namespace HackerElite
