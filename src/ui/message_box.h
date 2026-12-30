// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "content/catalog_set.h"
#include "ui/caption_reveal.h"
#include "ui/button_manager.h"
#include "ui/text_box.h"
#include "ui/text_renderer.h"
#include "ui/button_background.h"
#include "ui/theme.h"

#include <functional>
#include <map>

namespace HackerElite {

class ContentSet;

class MessageBox {
public:
    using Callback = std::function<void()>;
    struct Choice {
        CatalogSelection label;
        Callback action;
    };
    // Owner thread. Fonts outlive the box; shared labels and selected messages are copied.
    // The shared manager outlives the box and owns screen-wide pointer routing.
    MessageBox(const IcuData &data, ButtonManager &buttons, const FontSet &fonts, const ContentSet &content,
               std::string_view locale, int width, int height, bool forceLocalized = false);
    ~MessageBox();
    MessageBox(const MessageBox &) = delete;
    MessageBox &operator=(const MessageBox &) = delete;

    // A visible box rejects another request before inspecting it. Callbacks replace dismissal.
    bool show(const CatalogSelection &title, const CatalogSelection &body, std::uint32_t now, Callback close = {});
    bool showError(const CatalogSelection &title, const CatalogSelection &body, std::uint32_t now, Callback close = {});
    bool showErrorWith(const CatalogSelection &title, const CatalogSelection &body, std::uint32_t now,
                       const Callback &publish);
    bool showDiagnostic(const CatalogSelection &title, const CatalogSelection &body, std::string_view reference,
                        std::uint32_t now);
    bool showYesNo(const CatalogSelection &title, const CatalogSelection &body, std::uint32_t now,
                   Callback yes = {}, Callback no = {});
    bool showChoices(const CatalogSelection &title, const CatalogSelection &body, std::uint32_t now,
                     std::vector<Choice> choices);
    void close();
    // Keep the modal above newly published HUD overlays without resetting input.
    void raise();
    void update(std::uint32_t now, bool animations = true);
    // Inclusive hit edges, release-position dispatch, no capture. Keyboard is not blocked.
    // A response may close/replace/destroy this owner; no state is touched after calling out.
    bool pointer(PointerAction action, int x, int y);
    bool visible() const;
    bool animating() const;
    std::string_view text() const;
    std::string_view errorReference() const;
    std::string_view tooltip() const;

private:
    friend class MessageBoxView;
    enum class Kind { Information, Error, Question, Choice };
    struct Layouts;
    struct State;
    bool open(const CatalogSelection &title, const CatalogSelection &body, std::uint32_t now,
              Kind kind, Callback first, Callback second, std::string_view reference = {},
              std::vector<Choice> choices = {}, const Callback &publish = {});
    ButtonManager *_buttons;
    IcuData _data;
    const FontSet *_fonts;
    std::array<CatalogSelection, 4> _labels;
    int _width, _height;
    bool _forceLocalized;
    std::unique_ptr<const Layouts> _layouts;
    std::unique_ptr<State> _state;
};

class MessageBoxView {
public:
    // Main thread; renderer/fonts outlive this cache. Theme colors are snapshotted.
    MessageBoxView(SDL_Renderer &renderer, const FontSet &fonts, const Theme &theme);
    // Draws over the existing frame, with no screen clear or dimming; restores the clip.
    void draw(const MessageBox &box);

private:
    SDL_Renderer *_renderer;
    const FontSet *_fonts;
    Rgb _textColor, _border;
    TextRenderer _text;
    ButtonBackgrounds _background;
};

} // namespace HackerElite
