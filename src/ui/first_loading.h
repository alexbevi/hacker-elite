// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "content/content_set.h"
#include "ui/caption_reveal.h"
#include "ui/message_box.h"
#include "ui/tooltip.h"
#include "ui/loading_scene.h"
#include "ui/phone_dialler.h"

namespace HackerElite {

class FirstLoading {
public:
    // Owner thread. Content/fonts/resources outlive this screen.
    // The public-server handoff remains deferred.
    FirstLoading(const IcuData &data, const ContentSet &content, std::string locale, const FontSet &fonts,
                 bool forceLocalized, std::uint32_t now, ScriptCancellation cancellation = {},
                 const Resources *resources = nullptr, ResourceVariant variant = ResourceVariant::WindowsLinux);
    ~FirstLoading();
    FirstLoading(const FirstLoading &) = delete;
    FirstLoading &operator=(const FirstLoading &) = delete;
    void update(std::uint32_t now);
    void cancel();
    bool animating() const;
    bool takeReturnRequest();
    bool takePublicServerRequest();
    std::optional<std::string> takeError();
    const std::string &provider() const;
    const std::string &text() const;
    ButtonManager buttons;
    MessageBox messages;
private:
    friend class FirstLoadingView;
    struct State;
    std::shared_ptr<State> _state;
};

class FirstLoadingView {
public:
    // Renderer/fonts outlive the view. Drawing owns the whole logical canvas,
    // clears its background and leaves no clip; it does not present the frame.
    FirstLoadingView(SDL_Renderer &renderer, const FontSet &fonts, const Theme &theme);
    void draw(const FirstLoading &screen);
private:
    SDL_Renderer *_renderer;
    const FontSet *_fonts;
    Rgb _background, _foreground;
    TextRenderer _text;
    ButtonBackgrounds _buttons;
    TooltipView _tooltips;
    MessageBoxView _messages;
    LoadingSceneView _scene;
    PhoneDiallerView _dialler;
};
} // namespace HackerElite
