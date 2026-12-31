// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "audio/sound_command.h"
#include "scripts/extended_math.h"
#include "ui/button_manager.h"
#include "ui/caption_reveal.h"
#include "ui/progress_fills.h"
#include "ui/text_box.h"
#include "ui/text_renderer.h"
#include <array>
#include <map>
#include <memory>
#include <span>
#include <vector>

namespace HackerElite {
class ContentSet;
class ImageTexture;
class Resources;

std::string selectProgressPanelProgram(const ContentSet &content, std::string_view kind);

class TaskProgressPolicy {
public:
    struct Capabilities {
        bool extended = false;
        bool motion = false;
        bool sound = false;
    };
    struct Update {
        std::optional<int> width, duration;
        std::optional<PlaySound> cue;
        std::string caption;
    };

    TaskProgressPolicy(const ContentSet &content, std::string_view program, Capabilities capabilities);
    Update prepare(std::span<const ScriptValue> args);

private:
    ScriptExtendedMath _math;
    Update _staged;
    std::unique_ptr<ScriptProgram> _program;
};

class TaskProgressView {
public:
    enum Role : std::size_t { Title, Border, Progress, Close, ControlCount };
    using Controls = std::array<std::shared_ptr<Button>, ControlCount>;
    enum class Action { Start, Select, Close };
    struct Input {
        Action workAction;
        std::function<std::optional<std::uint32_t>()> activeTime;
    };
    struct Caption {
        std::string language, phase;
        std::uint32_t started = 0;
        bool reference = false;
        CaptionReveal reveal;
        std::optional<TextBox> shaped;

        Caption(const IcuData &data, std::string text) : reveal(data, std::move(text)) {}
    };

    TaskProgressView(SDL_Renderer &renderer, const IcuData &data, const ContentSet &content, std::string locale,
                     const FontSet &fonts, ButtonManager &buttons, bool localized, std::string target);
    ~TaskProgressView();
    TaskProgressView(const TaskProgressView &) = delete;
    TaskProgressView &operator=(const TaskProgressView &) = delete;

    void compose(const Resources &resources, std::string instance, std::string program, Input input);
    std::unique_ptr<TaskProgressView> replacement(const ContentSet &content) const;
    void restorePresentation(const TaskProgressView &previous, std::uint32_t now, bool keepPosition);
    const Controls &controls() const { return _controls; }
    SDL_Point motionAdjustment(Role role) const { return _motionAdjustments[role]; }
    void draw();
    bool hasPendingInput() const;
    std::span<const Action> takeInput(bool blocked);

    std::unique_ptr<Caption> prepareCaption(std::string_view phase, std::uint32_t now, bool animate = true);
    void acceptCaption(std::unique_ptr<Caption> caption) noexcept { _caption = std::move(caption); }
    void advanceCaption(std::uint32_t now);
    bool revealing() const { return _caption->reveal.active(); }

private:
    struct PendingInput {
        bool close = false;
        bool work = false;
    };

    struct CaptionPlacement {
        SDL_Point origin;
        SDL_Rect clip;
        bool clipReference;
    };

    struct CaptionSpec {
        std::string key;
        int millisPerGrapheme;
    };

    void composeInputOrder(const std::string &program, Action workAction);
    void remove() noexcept;
    void shape(Caption &value);
    void paint(const Caption &value, int x, int y, std::uint8_t opacity = 255);
    void drawIcon();
    void drawBorder();
    void drawFill();
    void drawCaption();
    void drawClose();
    using DrawLayer = void (TaskProgressView::*)();

    SDL_Renderer &_renderer;
    const IcuData &_data;
    const ContentSet &_content;
    std::string _locale, _target;
    const FontSet &_fonts;
    ButtonManager &_buttons;
    bool _reference;
    Controls _controls;
    std::array<DrawLayer, 5> _drawOrder{};
    std::array<std::vector<Action>, 8> _inputOrders;
    std::shared_ptr<PendingInput> _pendingInput = std::make_shared<PendingInput>();
    std::array<SDL_Point, ControlCount> _motionAdjustments{};
    std::unique_ptr<ImageTexture> _icon;
    std::array<std::unique_ptr<ImageTexture>, 3> _close, _borders;
    ProgressFills _fills;
    SDL_FColor _borderOutline{};
    std::uint8_t _borderOpacity{};
    TextRenderer _legacy, _shaped;
    CaptionPlacement _captionPlacement{};
    std::map<std::string, CaptionSpec, std::less<>> _captions;
    std::unique_ptr<Caption> _caption;
};
} // namespace HackerElite
