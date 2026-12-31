// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "content/view_action.h"
#include "ui/login_assets.h"
#include "ui/text_box.h"
#include "ui/text_renderer.h"

#include <map>

namespace HackerElite {
class ButtonManager;
class TooltipView;
struct TooltipLayout;

struct LoginRows {
    SDL_Rect first;
    int stride;
    std::string tooltip, action;
    int pace;
    struct Style {
        FontRole font = FontRole::Small;
        int inset = 10, baseline = 10, spacing = 15;
        std::string ink = "DefaultText", background = "Background", highlight = "TextBorder";
    } style;
    SDL_Rect bounds(std::size_t index) const;
};

class CatalogLogin {
public:
    struct Fill {
        std::string color, border;
        int trim;
        bool hover;
    };
    struct Area {
        std::string id;
        SDL_Rect bounds;
        enum class Mode { Button, Passive, Paint } mode;
        std::string caption, tooltip, action;
        std::array<std::string, 3> images;
        std::optional<Fill> fill;
        int profileBytes = 0;
    };
    static constexpr int profilePromptLimit = 255;
    struct Prompt {
        CatalogSelection title, body;
        bool confirm;
    };

    // Content and fonts outlive the scene and its input handlers.
    CatalogLogin(const IcuData &data, const ContentSet &content, std::string_view locale,
                 const FontSet &fonts, bool forceLocalized = false);
    void setHelpPrefix(std::string_view prefix);
    const std::string &helpText() const { return _help.message.text; }
    std::uint32_t pace() const { return _pace; }
    bool referenceEnglish() const { return _referenceEnglish; }
    TooltipLayout tooltipLayout() const;
    const std::vector<TextBox> &boxes() const { return _boxes; }
    const std::vector<Area> &areas() const { return _areas; }
    std::string mapAction(const std::string &action) const;
    std::optional<Prompt> profilePrompt(const std::string &event, const std::string &name,
                                        bool found, bool available) const;
    std::optional<ViewCommand> dispatch(const std::string &action, std::optional<std::size_t> row = {}) const;
    const std::string *keyAction(SDL_Keycode key) const;
    const LoginRows &rows() const { return _rows; }

private:
    friend class CatalogLoginPreview;
    struct Caption {
        SDL_Rect bounds;
        FontRole role;
        std::string ink;
        int inset, baseline, spacing;
        std::vector<std::string> lines;
    };
    Area &area(std::string_view id);
    void addText(Caption caption, const CatalogSelection &message, std::string key, TextAlignment alignment);

    IcuData _data;
    const ContentSet &_content;
    const FontSet *_fonts;
    bool _referenceEnglish;
    std::string _target, _locale;
    std::vector<Area> _areas;
    std::map<SDL_Keycode, std::string> _keyActions;
    LoginRows _rows{};
    std::vector<Caption> _captions;
    std::vector<TextBox> _boxes;
    CatalogSelection _help;
    std::vector<std::size_t> _helpOffsets;
    std::string _shownHelp;
    std::optional<std::size_t> _helpIndex;
    std::uint32_t _pace = 0;
    int _helpBaseline = 0;
};

class CatalogLoginPreview {
public:
    // Renderer, assets and prepared scene outlive this texture cache.
    CatalogLoginPreview(SDL_Renderer &renderer, const LoginAssets &assets, const CatalogLogin &scene);
    void draw(const ButtonManager *buttons = nullptr, TooltipView *tooltips = nullptr);

private:
    SDL_Renderer *_renderer;
    const Theme *_theme;
    const CatalogLogin *_scene;
    std::array<std::unique_ptr<TextRenderer>, 3> _text;
    std::map<std::string, std::unique_ptr<ImageTexture>> _images;
};
} // namespace HackerElite
