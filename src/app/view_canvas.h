// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "app/view_source.h"
#include "ui/button_background.h"
#include "ui/caption_reveal.h"
#include "ui/login_input.h"
#include "ui/public_server_controls.h"
#include "ui/remote_text.h"
#include <tuple>

namespace HackerElite {
class CaptionBatch;
class ViewCanvas {
public:
    struct Images {
        std::map<std::tuple<std::string, int, ImageSampling>, std::shared_ptr<const ImageTexture>> textures;
        std::size_t bytes = 0;
    };
    using Surface = std::function<void(SDL_Rect, ButtonState)>;
    using Bind = std::function<void(const std::shared_ptr<Button> &, std::string)>;
    template<class Dispatch>
    static void bindPointerEvents(const std::shared_ptr<Button> &control, const Dispatch &dispatch) {
        const std::weak_ptr<Button> weak = control;
        for (const auto event : {PointerAction::Move, PointerAction::Down, PointerAction::Up}) {
            control->on(event, [weak, event, dispatch](Button &) {
                if (const auto button = weak.lock()) dispatch(event, button);
            });
        }
    }
    ViewCanvas(SDL_Renderer &renderer, ViewSource shared, ButtonManager &buttons, MessageBox &messages,
               std::string target, std::uint32_t now, Bind bind);
    std::vector<ScriptHostFunction> bindings(std::function<CatalogSelection(const ScriptValue &)> resolve = {});
    SDL_Renderer &renderer() const { return _renderer; }
    const auto &registrations() const { return _controls.registrations(); }
    std::shared_ptr<Button> registerControl(std::string id, SDL_Rect bounds) {
        return _controls.addNew(std::move(id), bounds);
    }
    std::shared_ptr<Button> registerRegion(const std::string &id, SDL_Rect bounds);
    std::shared_ptr<Button> addRegion(std::span<const ScriptValue> args);
    void bindControlImages(const std::shared_ptr<Button> &control, std::span<const ScriptValue, 3> names,
                           int opacity, ImageDrawMode mode = ImageDrawMode::Opaque);
    bool hasControlImages(const std::shared_ptr<Button> &control) const;
    PublicServerControls::Replacement replaceControls(std::span<const std::shared_ptr<Button>> removed) {
        return PublicServerControls::Replacement(_controls, removed);
    }
    void cancelControls() { _controls.cancel(); }
    std::size_t imageBytes() const { return _images.bytes + _generatedBytes; }
    bool inputRegion(std::string_view id) const;
    struct InputLayout {
        InputConfiguration config;
        std::optional<std::string> placeholder;
    };
    std::vector<ScriptHostFunction> inputBindings(InputLayout &layout) const;
    std::unique_ptr<LoginInput> prepareInput(InputConfiguration config, std::span<const InputFieldReplacement> values,
                                             std::span<const std::shared_ptr<Button>> controls, bool referenceEnglish);
    void setRegionAppearance(std::string_view id, Rgb fill, const std::string &tooltipKey);
    struct Caption {
        std::size_t index;
        RemoteText label;
        std::string text;
    };
    struct PreparedReveal {
        Caption target;
        CatalogSelection source;
        CaptionReveal timer;
    };
    std::size_t bindCaption();
    std::size_t bindCenteredCaption(int normalOpacity);
    std::size_t bindBodyCaption();
    std::size_t bindFillCaption();
    std::size_t bindBaselineCaption(const std::shared_ptr<Button> &control, SDL_Point offset);
    RemoteText prepareBaselineLine(const CatalogSelection &value, int width) const;
    void drawBaselineCaption(std::size_t index);
    void publishProgressWidth(std::size_t index, int width) noexcept;
    void restoreBaselineCaption(std::size_t index, const ViewCanvas &previous, std::size_t previousIndex);
    Caption prepareCaption(std::size_t index, const CatalogSelection &value,
                           RemoteTextStyle style = RemoteTextStyle::ClippedButton) const;
    Caption prepareLiveCaption(std::size_t index, const CatalogSelection &value, RemoteTextStyle style);
    void bindRegionCaption(const std::shared_ptr<Button> &control, const CatalogSelection &source, RemoteTextStyle style);
    void bindRegionButton(const std::shared_ptr<Button> &control, const std::string &labelKey);
    std::string_view captionText(const std::shared_ptr<Button> &control) const;
    Caption prepareRegionCaption(const std::shared_ptr<Button> &control, std::string_view text) const;
    std::array<Caption, 2> alternateCaptions(const std::shared_ptr<Button> &control,
                                            const CatalogSelection &alternate) const;
    void preflightCaption(const Caption &caption);
    void publishCaption(Caption value) noexcept;
    PreparedReveal prepareCaptionReveal(std::size_t index, CatalogSelection source, RemoteTextStyle style,
                                         std::uint32_t rate, std::uint32_t now);
    void publishCaptionReveal(PreparedReveal value) noexcept;
    void restoreCaptionReveal(std::size_t index, const ViewCanvas &previous, std::size_t previousIndex);
    bool captionRevealing(std::size_t index) const;
    bool updateCaption(std::size_t index, std::uint32_t now);
    void updateCaptions(std::uint32_t now);
    void clearCaption(std::size_t index) noexcept;
    void startCaptionReveal(std::string_view name, std::uint32_t started, std::uint32_t now);
    void pressWhen(int value, bool invertPress = false);
    void restartSlides(std::uint32_t now) noexcept;
    void select(int value) noexcept { _selected = value; }
    void signals(float level, bool enabled) noexcept { _level = level; _enabled = enabled; }
    void drawFrame();
    using Fill = std::pair<SDL_Rect, Rgb>;
    struct PanelBorder {
        SDL_Rect bounds;
        Rgb color;
    };
    struct SurfaceBorder {
        SDL_Rect bounds;
        Rgb normal, highlighted;
    };
    struct SurfaceOverlay {};
    using SurfaceElement = std::variant<SDL_Rect, SurfaceBorder, SurfaceOverlay>;
    static std::vector<SurfaceElement> prepareSurface(const ContentSet &content, std::string_view target, SDL_Point size,
                                                     std::span<const ScriptValue> borderColors = {}, std::string_view overlay = {});
    static void drawSurface(SDL_Renderer &renderer, const ImageTexture &image, SDL_Rect bounds,
                            SDL_Point imageOffset, std::span<const SurfaceElement> elements,
                            bool highlighted = false, const std::function<void()> &overlay = {});
    struct Halo {
        float width;
        SDL_FColor inner, outer;
    };
    static void drawHalos(SDL_Renderer &renderer, std::span<const SDL_Rect> targets, const Halo &style, float intensity);
    using PanelElement = std::variant<std::shared_ptr<const ImageTexture>, PanelBorder, RemoteText>;
    std::shared_ptr<const ImageTexture> panelBackground(SDL_Point size, Rgb first, Rgb last);
    void drawPanel(std::span<const PanelElement> elements, SDL_Point origin, const SDL_Rect &clip);
    void drawText(const RemoteText &text, SDL_Point origin, const SDL_Rect *clip = nullptr, std::uint8_t opacity = 255);
    void drawFill(SDL_Rect bounds, Rgb color);
    void drawClippedControl(const std::shared_ptr<Button> &control, SDL_Rect clip,
                            std::span<const Fill> decorations = {});
    void draw(bool complete = false, const std::function<void()> &overlay = {}, bool highlightIdle = false,
              std::span<const int> samples = {});
    void update(std::uint32_t now, bool animateButtons = true);
    bool animating(std::uint32_t now) const;
    bool showErrorWith(const std::string &title, const std::string &body, std::uint32_t now,
                       const MessageBox::Callback &publish) {
        return _controls.showErrorWith(lookup(title), lookup(body), now, publish);
    }
    void showError(const std::string &title, const std::string &body, std::uint32_t now) {
        showError(lookup(title), lookup(body), now);
    }
    void showError(const CatalogSelection &title, const CatalogSelection &body, std::uint32_t now) {
        _controls.showError(title, body, now);
    }

private:
    friend class ViewList;
    friend class ViewDiagram;
    enum class Shape { None, Button, ButtonFrame, Icon, Panel, PanelLabel, Up, Down, Frame, MenuFrame, TextFrame, Highlight };
    struct SamplePlot {
        float height, colorRange;
        std::array<float, 3> base, slope;
        int baselineInset = 1;
    };
    struct Item {
        Shape shape = Shape::None;
        bool button = false, link = false, region = false, hitBox = false;
        bool regionCaption = false;
        std::optional<Rgb> fill;
        std::optional<Rgb> boxColor;
        bool outline = false, activeOnly = false;
        std::optional<int> pressedWhen;
        bool invertPress = false, settled = false;
        bool sprite = false, scaled = false, hidden = false, hoverBorder = false;
        std::optional<std::array<Rgb, 3>> gradient;
        std::optional<std::array<SDL_FColor, 2>> signalGradient;
        bool imageSwitch = false, enabledOnly = false, liveBody = false;
        std::optional<SamplePlot> plot;
        std::uint8_t normalTextOpacity = 255;
        std::shared_ptr<Button> control;
        SDL_Rect destination{};
        SDL_Point origin{};
        std::uint32_t duration = 0;
        std::array<const ImageTexture *, 3> images{};
        ImageDrawMode imageMode = ImageDrawMode::Opaque;
        std::uint8_t imageOpacity = 255;
        std::optional<RemoteText> text, shown;
        std::optional<CatalogSelection> source;
        std::optional<CaptionReveal> caption;
        std::optional<SDL_Point> captionBaseline;
    };

    struct Indicator {
        std::shared_ptr<Button> control;
        std::array<RemoteText, 2> labels;
        std::array<const ImageTexture *, 2> images{};
        std::string alternate;
        bool enabled = false;
    };
    std::optional<Indicator> _indicator;
    using Args = std::span<const ScriptValue>;
    CatalogSelection lookup(const std::string &key) const;
    bool localize(const CatalogSelection &value);
    Item &control(const std::string &id, SDL_Rect bounds, bool interactive);
    void sprite(Args args, const std::function<std::string(const ContentSet &)> &diagram);
    Item &add(Args args, std::size_t geometry, std::size_t action);
    std::size_t controlIndex(const std::shared_ptr<Button> &control) const;
    void bindRegionCaption(std::size_t index, const CatalogSelection &source, RemoteTextStyle style);
    const ImageTexture *image(const std::string &name, int opacity, ImageSampling sampling = ImageSampling::Nearest);
    void reveal(int duration, std::string initial);
    void preflightText(const RemoteText &text);
    RemoteText preparePrefix(const Item &item) const;
    void stageCaptionPrefix(Item &item, std::uint32_t now, CaptionBatch &changes);
    void showPrefix(Item &item);
    void clear(SDL_Rect bounds);
    void fill(SDL_Rect bounds, Rgb color);
    void border(SDL_Rect bounds, Rgb color, std::uint8_t opacity = 255);
    void gradient(SDL_Rect bounds, const std::array<Rgb, 3> &colors, const SamplePlot *plot, std::span<const int> samples);
    void plotSamples(SDL_Rect bounds, const SamplePlot &plot, std::span<const int> samples);
    void cornerGradient(SDL_Rect bounds, SDL_FColor first, SDL_FColor second);
    void drawShape(const Item &item, SDL_Rect bounds, ButtonState state);
    void drawImage(const Item &item, SDL_Rect bounds, ButtonState state);
    void render(bool complete, bool highlightIdle, std::span<const int> samples);
    SDL_Renderer &_renderer;
    ViewSource _shared;
    PublicServerControls _controls;
    RemoteTextPainter _painter;
    ButtonBackgrounds _backgrounds;
    std::string _target;
    std::uint32_t _started;
    Bind _bind;
    bool _localized;
    std::optional<int> _selected;
    float _level = 0;
    bool _enabled = false;
    Images _images;
    std::map<std::array<int, 8>, std::weak_ptr<const ImageTexture>> _panelBackgrounds;
    std::unique_ptr<ImageTexture> _diagram;
    std::vector<std::unique_ptr<ImageTexture>> _generatedImages;
    std::size_t _generatedBytes = 0;
    std::size_t _sprites = 0;
    std::vector<std::pair<SDL_Rect, Rgb>> _underlays;
    struct Path {
        Rgb color;
        int radius;
        std::vector<SDL_FPoint> points;
    };
    std::vector<Path> _paths;
    std::vector<Item> _items;
    struct NamedReveal {
        std::size_t index;
        CatalogSelection label;
        std::uint32_t duration;
    };
    std::map<std::string, NamedReveal, std::less<>> _captionReveals;
    Surface _paintSurface;
    std::shared_ptr<Button> _surface;
};
} // namespace HackerElite
