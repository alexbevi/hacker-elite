// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/view_canvas.h"
#include "audio/sound_command.h"
#include "ui/scroll_text.h"
#include "ui/row_gradient.h"
#include <list>

namespace HackerElite {
struct ViewAction;
class ViewList {
public:
    enum class Layout { List, Sheet, Form, Sparse, Strips };
    enum class Queue { None, Append, Advance };
    struct Model {
        int count;
        bool hasSelection, selectionChanged;
        std::function<bool(int)> selected;
        std::function<std::optional<CatalogSelection>(int, std::string_view)> cell;
        std::function<std::int64_t(int, std::string_view)> number{};
        std::vector<ScriptValue> extra{};
        std::vector<ScriptHostFunction> bindings{};
        std::function<void()> accept{};
        Layout layout = Layout::List;
        std::function<std::string(std::string_view)> image{};
        Queue queue = Queue::None;
        std::function<std::optional<double>(int, std::string_view)> decimal{};
        ViewCanvas::Surface surface{};
        std::optional<bool> indicator{};
        std::function<std::string(int, std::string_view, int)> value{};
        bool windowRelative = false;
        bool resetPanel = false;
        const ViewCanvas::Images *images = nullptr;
        bool timed = false;
        bool allowEmpty = false;
        std::string_view reservedPrefix{};
        std::function<std::string(const ContentSet &)> diagram{};
        bool grid = false, preview = false, scrollable = false;
        int selectedRow = 0;
        bool replaceRows = false;
        std::function<std::uint32_t(int)> rowDate{};
    };
    using Dispatch = std::function<void(const std::string &, int)>;

    ViewList(SDL_Renderer &renderer, ViewSource shared, ButtonManager &buttons, MessageBox &messages,
             std::string target, Dispatch dispatch, Button::Callback hover = {});
    ViewList(SDL_Renderer &renderer, ViewSource shared, ButtonManager &buttons, MessageBox &messages,
             std::string target, std::uint32_t now, ViewCanvas::Bind bind);
    std::string composeCanvas(std::span<const ScriptValue> args, std::uint32_t now,
                              std::optional<ScriptHostFunction> query = {});
    void compose(const std::string &state, const std::string &address, const Model &model, std::uint32_t now);
    struct Label {
        CatalogSelection source;
        RemoteText text;
        std::uint32_t duration;
    };
    Label takeLabel(std::string_view id);
    void draw(int selectedRow = 0, std::span<const int> samples = {});
    bool hasSamplePlot() const;
    ViewCanvas::Caption prepareLabel(std::string_view id, const CatalogSelection &value);
    ViewCanvas::Caption alternateCaption(const std::string &key) const;
    ScriptHostFunction captionRegionBinding(std::optional<std::size_t> &index);
    ViewCanvas::Caption prepareCaption(std::size_t index, const CatalogSelection &value, RemoteTextStyle style) const {
        return _canvas.prepareCaption(index, value, style);
    }
    void publishCaption(ViewCanvas::Caption value) noexcept { _canvas.publishCaption(std::move(value)); }
    ScriptHostFunction feedbackBinding();
    void showFeedback(const std::string &reason, std::uint32_t now, const MessageBox::Callback &publish = {});
    void showError(const std::string &title, const std::string &body, std::uint32_t now);
    void showError(const CatalogSelection &title, const CatalogSelection &body, std::uint32_t now) {
        _canvas._controls.showError(title, body, now);
    }
    void event(const SDL_Event &event);
    void behindOverlays();
    void startTimers(std::uint32_t now) noexcept { _origin = now; }
    void update(std::uint32_t now, bool animateButtons = true);
    bool animating() const;
    ViewAction handleEffects(std::span<const ScriptValue> args, std::uint32_t now);
    void resumeEffects(ViewList &previous) noexcept;
    std::vector<SoundCommand> takeSoundCommands() { return std::exchange(_sounds, {}); }
    struct TextWindow {
        int first = 0, capacity = 0, last = 0;
    };
    TextWindow textWindow() const { return _windowLines; }
    void showLines(int first);
    bool revealedButton(std::string_view id) const;
    bool inputRegion(std::string_view id) const;
    std::vector<ScriptHostFunction> inputBindings(ViewCanvas::InputLayout &layout) const { return _canvas.inputBindings(layout); }
    std::unique_ptr<LoginInput> prepareInput(InputConfiguration config, std::span<const InputFieldReplacement> values);
    int highlightRow(int slot);
    SDL_Rect slotBounds(int slot) const { return _bounds.at(slot - 1); }
    SDL_Rect surfaceBounds() const;
    void setIndicator(bool enabled) noexcept;
    const ViewCanvas::Images &images() const { return _canvas._images; }
    bool localized() const { return _canvas._localized; }
    bool queued() const { return !_queue.empty(); }
    int capacity() const { return int(_bounds.size()); }
    int offset() const { return _offset; }
    bool slot(int index) const { return index > _offset && index <= _offset + int(_bounds.size()); }
    bool visible(int index) const { return index > _offset && index <= _offset + int(_rows.size()); }
    const auto &registrations() const { return _registrations; }

private:
    struct Line {
        RemoteText text;
        std::uint8_t opacity;
    };
    struct Row {
        std::string caption;
        std::shared_ptr<ImageTexture> background;
        Rgb border;
        std::vector<Line> lines;
        bool framed = false;
        std::string id{};
        const RowGradient *strip = nullptr;
        int group = 0;
        bool first = false, last = false;
    };
    struct Column {
        std::string field;
        int x, width;
        std::string format, argument;
        bool right = false;
    };
    struct Panel {
        CatalogSelection value;
        RemoteText text;
        CaptionReveal caption;
    };
    struct Reveal {
        CaptionReveal caption;
        WrappedTextInput shown;
    };
    struct Field {
        std::shared_ptr<Button> control;
        std::string border;
        std::shared_ptr<ImageTexture> image;
        std::shared_ptr<Panel> content;
        std::shared_ptr<RemoteText> full;
        bool button = false;
    };
    using Fields = std::map<std::string, Field>;
    Fields _fields;
    std::map<std::string, std::pair<std::string, std::string>> _feedback;
    std::list<CatalogSelection> _queue;
    Layout _layout = Layout::List;
    void syncScrollbar();
    RemoteText fieldText(const Field &field, const CatalogSelection &value) const;
    void drawFields(const Fields &fields, bool complete);
    struct Batch;
    void layoutBindings(std::vector<ScriptHostFunction> &host);
    RemoteText panelText(const CatalogSelection &value) const;
    void drawRows(std::span<const Row> rows, const RemoteText *panel, int selectedRow = 0);
    ViewCanvas _canvas;
    Dispatch _dispatch;
    Button::Callback _hover;
    std::vector<std::shared_ptr<Button>> _registrations, _slots;
    struct Keyed {
        std::string action, tooltip;
        std::shared_ptr<PublicServerControls> controls;
    };
    std::optional<Keyed> _keyed;
    struct Grid {
        Rgb background, border;
        std::unique_ptr<ImageTexture> highlight;
    };
    std::optional<Grid> _grid;
    std::map<std::string, RowGradient> _strips;
    std::vector<SDL_Rect> _bounds;
    std::vector<Row> _rows;
    using Gradients = std::map<std::pair<std::string, std::string>, std::shared_ptr<ImageTexture>>;
    Gradients _gradients;
    std::function<void()> _createScroll;
    std::unique_ptr<ScrollBar> _scroll;
    std::unique_ptr<ScrollBarView> _rail;
    std::unique_ptr<ScrollText> _document;
    std::vector<Column> _columns;
    std::shared_ptr<Button> _panel;
    std::unique_ptr<Panel> _body;
    std::unique_ptr<Reveal> _reveal;
    std::optional<SDL_Rect> _backdrop;
    int _count = 0, _offset = 0, _window = 0;
    struct Cue {
        std::size_t item;
        std::uint32_t delay, quantum, duration;
    };
    void schedule(std::span<const ScriptValue> args);
    void advance(std::uint32_t now);
    struct Outline {
        int x, y, width, height, targetWidth, targetHeight;
        Rgb color;
        std::uint32_t start, duration;
    };
    std::vector<Outline> _outlines;
    std::vector<SoundCommand> _sounds;
    TextWindow _windowLines;
    std::optional<std::size_t> _pagedLabel;
    std::vector<std::size_t> _revealButtons;
    std::vector<Cue> _cues;
    std::size_t _next = 0;
    std::uint32_t _origin = 0;
    std::uint32_t _now = 0;
};
} // namespace HackerElite
