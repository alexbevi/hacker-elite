// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "profiles/onboarding_profile.h"
#include "ui/caption_reveal.h"
#include "ui/remote_text.h"
#include "ui/tooltip.h"
#include "ui/message_box.h"
#include "ui/image_texture.h"
#include "resources/resources.h"

namespace HackerElite {
enum class GatewayMapVariant { Defcon, Original };
class NearestGateway {
public:
    // Owner thread. Content, fonts and resources outlive this scoped page.
    NearestGateway(const IcuData &data, const ContentSet &content, std::string locale,
        const FontSet &fonts, bool forceLocalized, GatewayMapVariant variant,
        const Resources *resources, std::uint32_t now, ScriptCancellation cancellation = {});
    ~NearestGateway();
    NearestGateway(const NearestGateway &) = delete;
    NearestGateway &operator=(const NearestGateway &) = delete;
    void event(SDL_Renderer &renderer, const SDL_Event &event, std::uint32_t now);
    void update(std::uint32_t now);
    void cancel();
    bool animating() const;
    bool takeReturnRequest();
    std::optional<GatewaySelection> takeRequest();
    std::optional<std::string> takeError();
    const std::string &provider() const;
    const std::string &text() const;
    // The owner calls this only after publishing the checkpoint. Further marker
    // activations stay inert even after the request has been consumed.
    void commitSelection();
    void reportExplanationFailure(std::uint32_t now);
    bool takeExplanationRetry();
    ButtonManager buttons;
    MessageBox messages;
private:
    friend class NearestGatewayView;
    struct State;
    std::shared_ptr<State> _state;
};
class NearestGatewayView {
public:
    // Construct before replacing the previous screen; retains its accepted image.
    NearestGatewayView(SDL_Renderer &renderer, const FontSet &fonts, const Theme &theme, const NearestGateway &page);
    void draw(const NearestGateway &page);
private:
    SDL_Renderer *_renderer;
    const FontSet *_fonts;
    Rgb _background;
    std::shared_ptr<const Image> _image;
    std::unique_ptr<ImageTexture> _map;
    RemoteTextPainter _text;
    ButtonBackgrounds _buttons;
    TooltipView _tooltips;
    MessageBoxView _messages;
};
} // namespace HackerElite
