// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "audio/sound_command.h"
#include "ui/message_box.h"
#include "ui/remote_text.h"
#include "ui/tooltip.h"

namespace HackerElite {
class GatewayBoot {
  public:
    // Main thread. Selected content and fonts outlive this transient screen.
    GatewayBoot(const IcuData &data, const ContentSet &content, std::string locale, const FontSet &fonts,
                bool forceLocalized, std::uint32_t now, ScriptCancellation cancellation = {});
    ~GatewayBoot();
    GatewayBoot(const GatewayBoot &) = delete;
    GatewayBoot &operator=(const GatewayBoot &) = delete;
    void event(SDL_Renderer &renderer, const SDL_Event &event);
    void update(std::uint32_t now);
    // Rebase a prepared screen at publication, before its first update.
    // This does not run Lua or allocate after the session save commits.
    void rebaseClock(std::uint32_t now) noexcept;
    void cancel();
    bool animating() const;
    bool takeReturnRequest();
    // Prepared screens retain commands until the session owner publishes them.
    std::vector<SoundCommand> takeSoundCommands();
    // Intent only. The session owner must persist completion before handoff.
    bool takeCompletionRequest();
    std::optional<std::string> takeError();
    const std::string &provider() const;
    ButtonManager buttons;
    MessageBox messages;

  private:
    friend class GatewayBootView;
    struct State;
    std::shared_ptr<State> _state;
};

class GatewayBootView {
  public:
    // Renderer and fonts outlive this screen's drawing caches.
    GatewayBootView(SDL_Renderer &renderer, const FontSet &fonts, const Theme &theme);
    void draw(const GatewayBoot &screen);

  private:
    SDL_Renderer *_renderer;
    const FontSet *_fonts;
    Rgb _background;
    RemoteTextPainter _text;
    ButtonBackgrounds _buttons;
    TooltipView _tooltips;
    MessageBoxView _messages;
};
} // namespace HackerElite
