// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/task_progress_view.h"
#include "app/view_audio.h"
#include "app/view_canvas.h"
#include "app/view_order.h"
#include "content/content_set.h"
#include "ui/button_background.h"
#include "ui/render_state.h"
#include "ui/view_image.h"
#include <algorithm>
#include <sstream>

namespace HackerElite {
namespace {
void check(bool ok) {
    if (!ok) throw std::runtime_error(SDL_GetError());
}
constexpr std::array<std::string_view, TaskProgressView::ControlCount> controlRoles{"title", "border", "progress", "close"};
constexpr std::array<std::string_view, 3> appearances{"normal", "hover", "pressed"};
constexpr std::array<std::string_view, 2> releaseInputs{"primary", "close"};

std::size_t indexOf(auto const &names, const ScriptValue &value) {
    const auto found = std::ranges::find(names, ViewArguments::string(value));
    if (found == names.end()) throw std::runtime_error("Unknown progress panel role");
    return std::size_t(found - names.begin());
}

constexpr unsigned dispatchCase(bool blocked, bool close, bool work) {
    return (unsigned(blocked) << 2) | (unsigned(close) << 1) | unsigned(work);
}

} // namespace

std::string selectProgressPanelProgram(const ContentSet &content, std::string_view kind) {
    const std::array<ScriptValue, 1> args{std::string(kind)};
    auto view = content.activateView("hacker-elite:progress-panel-program");
    auto program = std::get<std::string>(view->invoke("select", args));
    if (!scriptIdentifier(program)) throw std::runtime_error("Invalid progress panel program key");
    return program;
}

TaskProgressPolicy::TaskProgressPolicy(const ContentSet &content, std::string_view program, std::string_view kind,
                                       Capabilities capabilities) {
    constexpr std::string_view route = "hacker-elite:progress-panel-policy-route";
    const std::array<ScriptValue, 1> args{std::string(program)};
    const auto target = content.invokeView(route, "handle", args, {});
    if (!content.canReferenceView(route, target))
        throw std::runtime_error("Unavailable progress panel update view");

    const std::array<ScriptValue, 2> facts{std::string(kind), std::string(program)};
    std::istringstream selection(content.invokeView("hacker-elite:progress-panel-effects", "handle", facts, {}));
    bool extended = false, motion = false, sound = false;
    const std::array<std::pair<std::string_view, bool *>, 4> effects{{
        {"extended", &extended}, {"motion", &motion}, {"sound", &sound}, {"require-width", &_requireWidth},
    }};
    for (std::string name; selection >> name;) {
        const auto effect = std::ranges::find_if(effects, [&](const auto &entry) { return entry.first == name; });
        if (effect == effects.end() || *effect->second)
            throw std::runtime_error("Unknown or repeated progress panel effect");
        *effect->second = true;
    }
    if ((motion && !capabilities.motion) || (sound && !capabilities.sound))
        throw std::runtime_error("Progress panel effect is unavailable on this presenter");

    using namespace ViewArguments;
    using enum ScriptKind;
    auto bindings = extended ? _math.bindings() : std::vector<ScriptHostFunction>{};
    bindings.push_back({"set_width", {Integer}, Nil, [this](auto args) -> ScriptValue {
        if (_staged.width) throw std::runtime_error("Progress width was already supplied");
        _staged.width = number(args[0], INT32_MIN, INT32_MAX);
        return {};
    }});
    if (sound) bindings.push_back(ViewAudio::cue("play", _staged.cue));
    if (motion) {
        const std::array<ScriptValue, 1> tool{std::string(kind)};
        const auto policy = content.activateView("hacker-elite:progress-panel-sampling");
        const auto selected = policy->invoke("select", tool);
        const auto sampling = PanelMotion::samplingProfile(string(selected));
        const auto move = [this](const ScriptValue &duration, PanelMotion::Sampling sampling) -> ScriptValue {
            if (_staged.motion) throw std::runtime_error("Progress movement duration was already supplied");
            _staged.motion = Motion{static_cast<std::uint32_t>(number(duration, 0, 10000)), sampling};
            return {};
        };
        bindings.push_back({"move_in", {Integer}, Nil, [move, sampling](auto args) {
            return move(args[0], sampling);
        }});
        bindings.push_back({"move_with", {String, Integer}, Nil, [move](auto args) {
            return move(args[1], PanelMotion::samplingProfile(string(args[0])));
        }});
    }
    _program = content.activateView(target, std::move(bindings));
    const std::array<std::string, 1> exports{"handle"};
    _program->requireExports(exports);
}

TaskProgressPolicy::Update TaskProgressPolicy::prepare(std::span<const ScriptValue> args) {
    _staged = {};
    _math.begin();
    struct EndMath {
        ScriptExtendedMath &math;
        ~EndMath() { math.end(); }
    } endMath{_math};
    const auto result = _program->invoke("handle", args);
    if (_requireWidth && !_staged.width) throw std::runtime_error("Progress width was not supplied");
    _staged.caption = ViewArguments::string(result);
    return std::exchange(_staged, {});
}

TaskProgressView::TaskProgressView(SDL_Renderer &renderer, ViewSource source, ButtonManager &buttons, std::string target)
    : _renderer(renderer), _source(std::move(source)), _target(std::move(target)), _buttons(buttons),
      _painter(renderer, _source.assets.fonts, _source.assets.theme) {}

TaskProgressView::~TaskProgressView() { remove(); }

void TaskProgressView::composeInputOrder(const std::string &program, std::string_view workCommand) {
    using enum ScriptKind;
    std::vector<std::string> staged;
    bool mayClose = false;
    bool mayWork = false;
    auto view = _source.content.activateView("hacker-elite:progress-panel-dispatch", {
        {"enqueue", {String}, Nil, [&](auto args) -> ScriptValue {
            const auto &request = ViewArguments::string(args[0]);
            if (!((request == "close" && std::exchange(mayClose, false)) ||
                  (request == workCommand && std::exchange(mayWork, false))))
                throw std::runtime_error("Unavailable or duplicate progress panel dispatch command");
            staged.push_back(request);
            return {};
        }},
    });
    const std::array<std::string, 1> exports{"handle"};
    view->requireExports(exports);
    for (unsigned state = 0; state < _inputOrders.size(); ++state) {
        const bool blocked = (state & dispatchCase(true, false, false)) != 0;
        const bool close = (state & dispatchCase(false, true, false)) != 0;
        const bool work = !workCommand.empty() && (state & dispatchCase(false, false, true)) != 0;
        mayClose = !blocked && close;
        mayWork = !blocked && work;
        const std::array<ScriptValue, 4> args{program, blocked, close, work ? std::string(workCommand) : std::string{}};
        if (ViewArguments::string(view->invoke("handle", args)) != "dispatch")
            throw std::runtime_error("Invalid progress panel input dispatch");
        _inputOrders[state] = std::exchange(staged, {});
    }
}

bool TaskProgressView::hasPendingInput() const {
    return _pendingInput->close || _pendingInput->work;
}

std::span<const std::string> TaskProgressView::takeInput(bool blocked) {
    const auto pending = std::exchange(*_pendingInput, {});
    return _inputOrders[dispatchCase(blocked, pending.close, pending.work)];
}

void TaskProgressView::compose(std::string instance, std::string program, Input input) {
    const auto layout = _source.content.invokeView(_target, "open", {}, {});
    if (layout.empty() || layout.size() > 256) throw std::runtime_error("Invalid progress tool view state");

    using namespace ViewArguments;
    using enum ScriptKind;
    std::size_t imageBytes = 0;
    const auto image = [&](const ScriptValue &asset) {
        return std::make_unique<ImageTexture>(_renderer, loadViewImage(_source.resources, string(asset), -1, 0, imageBytes));
    };
    const std::array<ScriptValue, 3> args{layout, std::move(instance), std::move(program)};
    std::array<std::optional<std::string>, releaseInputs.size()> requests;
    std::string workCommand;
    const auto inputResult = _source.content.invokeView("hacker-elite:progress-panel-input", "compose",
        std::span(args).last<1>(), {
            {"supports_command", {String}, Boolean, [&](auto a) -> ScriptValue {
                return input.supportsCommand(string(a[0]));
            }},
            {"on_release", {String, String}, Nil, [&](auto a) -> ScriptValue {
                auto &request = requests[indexOf(releaseInputs, a[0])];
                const auto &command = string(a[1]);
                if (request) throw std::runtime_error("Duplicate progress panel release input");
                if (!input.supportsCommand(command)) throw std::runtime_error("Unavailable progress panel command");
                if (command != "close") {
                    if (!workCommand.empty() && workCommand != command)
                        throw std::runtime_error("Progress panel inputs must use the same work command");
                    workCommand = command;
                }
                request = command;
                return {};
            }},
        });
    if (inputResult != "input") throw std::runtime_error("Invalid progress panel input composition");
    composeInputOrder(string(args[2]), workCommand);

    struct Layer {
        std::string_view name;
        DrawLayer draw;
    };
    static constexpr std::array layers{
        Layer{"icon", &TaskProgressView::drawIcon},
        Layer{"border", &TaskProgressView::drawBorder},
        Layer{"progress", &TaskProgressView::drawFill},
        Layer{"caption", &TaskProgressView::drawCaption},
        Layer{"close", &TaskProgressView::drawClose},
    };
    static_assert(layers.size() == std::tuple_size_v<decltype(_drawOrder)>);
    auto drawOrder = _source.content.activateView("hacker-elite:progress-panel-layers");
    const auto indices = orderedIndices(string(drawOrder->invoke("order", std::span(args).last<1>())),
                                        layers, "progress panel draw order", &Layer::name);
    std::ranges::transform(indices, _drawOrder.begin(), [&](auto index) { return layers[index].draw; });

    const auto result = _source.content.invokeView(_target, "compose", args, {
        {"control", {String, String, Integer, Integer, Integer, Integer, String, String}, Nil,
         [&](auto a) -> ScriptValue {
            const auto role = indexOf(controlRoles, a[0]);
            const auto &id = string(a[1]);
            const auto &action = string(a[6]);
            const auto &tip = string(a[7]);
            if (_controls[role])
                throw std::runtime_error("Invalid or duplicate progress tool control");
            std::optional<std::string> request;
            if (!action.empty() && action != "hover") request = requests[indexOf(releaseInputs, a[6])];
            const SDL_Rect bounds{number(a[2], 0, 1023), number(a[3], 0, 767),
                number(a[4], role == Progress ? 0 : 1, 1024), number(a[5], 1, 768)};
            if (bounds.x + bounds.w > 1024 || bounds.y + bounds.h > 768 || (role == Border && bounds.w <= 5))
                throw std::runtime_error("Progress tool control exceeds the canvas");

            auto &control = _controls[role];
            control = _buttons.addNew(id, bounds);
            if (!tip.empty()) {
                control->tooltip = _source.content.viewText(_target, _source.locale, tip).message.text;
                _buttons.validateTooltip(control->tooltip);
            }
            if (action.empty()) {
                for (const auto pointer : {PointerAction::Move, PointerAction::Down, PointerAction::Up})
                    control->on(pointer, {});
                return {};
            }
            const auto dispatch = [buttons = &_buttons, active = input.activeTime,
                                   pending = std::weak_ptr(_pendingInput), request]
                                  (PointerAction event, const std::shared_ptr<Button> &button) {
                if (!buttons->contains(button)) return;
                const auto now = active();
                if (!now) return;
                if (event == PointerAction::Move)
                    buttons->hover(button, *now);
                else if (event == PointerAction::Down)
                    buttons->press(button);
                else if (const auto queue = pending.lock(); queue && request) {
                    if (*request == "close") queue->close = true;
                    else queue->work = true;
                }
            };
            ViewCanvas::bindPointerEvents(control, dispatch);
            if (!request) control->on(PointerAction::Up, {});
            return {};
        }},
        {"icon", {String}, Nil, [&](auto a) -> ScriptValue {
            if (_icon) throw std::runtime_error("Duplicate progress tool icon");
            _icon = image(a[0]);
            return {};
        }},
        {"close_images", {String, String, String}, Nil, [&](auto a) -> ScriptValue {
            if (_close.front()) throw std::runtime_error("Duplicate progress tool close artwork");
            for (std::size_t i = 0; i < _close.size(); ++i) _close[i] = image(a[i]);
            return {};
        }},
        {"border", {String, Number, Number, Number, Number, Number, Number}, Nil, [&](auto a) -> ScriptValue {
            const auto appearance = indexOf(appearances, a[0]);
            if (!_controls[Border] || _borders[appearance]) throw std::runtime_error("Invalid progress tool border");
            const auto channel = [&](std::size_t i) {
                const auto value = std::get<double>(a[i]);
                if (!(value >= 0 && value <= 1)) throw std::runtime_error("Progress tool border color out of range");
                return static_cast<float>(value);
            };
            const auto bounds = _controls[Border]->bounds;
            _borders[appearance] = std::make_unique<ImageTexture>(_renderer, makeButtonBackground(bounds.w, bounds.h,
                {channel(1), channel(2), channel(3)}, {channel(4), channel(5), channel(6)}));
            return {};
        }},
        {"motion_adjustment", {String, Integer, Integer}, Nil, [&](auto a) -> ScriptValue {
            const auto role = indexOf(controlRoles, a[0]);
            if (role == Title) throw std::runtime_error("Cannot adjust the progress panel anchor");
            _motionAdjustments[role] = {number(a[1], -1024, 1024), number(a[2], -768, 768)};
            return {};
        }},
        {"caption", {String, String, Integer}, Nil, [&](auto a) -> ScriptValue {
            const auto &phase = string(a[0]);
            const auto &key = string(a[1]);
            const auto delay = number(a[2], 0, 1000);
            if (phase.empty() || phase.size() > 32 || key.empty() || !_captions.emplace(phase, CaptionSpec{key, delay}).second)
                throw std::runtime_error("Invalid progress tool caption");
            return {};
        }},
    });
    const auto hasEntry = [](const auto &entry) { return bool(entry); };
    if (result != "window" || !std::ranges::all_of(_controls, hasEntry) || !_icon || !_close.front() ||
        !std::ranges::all_of(_borders, hasEntry) || !_captions.contains("title"))
        throw std::runtime_error("Incomplete progress tool layout");
    if (_captions.at("title").millisPerGrapheme)
        throw std::runtime_error("Initial progress tool caption must be immediate");

    const auto borderWidth = _controls[Border]->bounds.w;
    const auto progressHeight = _controls[Progress]->bounds.h;
    const std::array<ScriptValue, 3> placementArgs{args.back(), std::int64_t(borderWidth), std::int64_t(progressHeight)};
    std::optional<CaptionPlacement> placement;
    const auto placed = _source.content.invokeView("hacker-elite:progress-panel-caption-placement", "compose", placementArgs, {
        {"place_caption", {Integer, Integer, Integer, Integer, Integer, Integer, Boolean}, Nil, [&](auto a) -> ScriptValue {
            if (placement) throw std::runtime_error("Duplicate progress caption placement");
            const SDL_Point origin{number(a[0], 0, borderWidth - 1), number(a[1], 0, 767)};
            const auto clip = region(a.subspan(2, 4));
            if (clip.x + clip.w > borderWidth || clip.y + clip.h > progressHeight)
                throw std::runtime_error("Progress caption clip exceeds its panel");
            placement = CaptionPlacement{origin, clip, std::get<bool>(a[6])};
            return {};
        }},
    });
    if (placed != "caption-placement" || !placement) throw std::runtime_error("Invalid progress caption placement");
    _captionPlacement = *placement;

    const auto required = _source.content.invokeView("hacker-elite:progress-panel-caption-requirements", "compose",
        std::span(args).last<1>(), {
            {"require_caption", {String}, Nil, [&](auto a) -> ScriptValue {
                const auto &phase = string(a[0]);
                if (phase.empty() || phase.size() > 32)
                    throw std::runtime_error("Invalid required progress tool caption");
                if (!_captions.contains(phase))
                    throw std::runtime_error("Missing progress tool caption '" + phase + "'");
                return {};
            }},
        });
    if (required != "caption-requirements")
        throw std::runtime_error("Invalid progress tool caption requirements composition");

    std::optional<SDL_FColor> outline;
    std::optional<int> opacity;
    const auto palette = _source.content.invokeView("hacker-elite:progress-panel-palette", "compose",
        std::span(args).last<1>(), {
            _fills.binding(),
            {"border_outline", {Number, Number, Number, Number}, Nil, [&](auto a) -> ScriptValue {
                if (outline) throw std::runtime_error("Duplicate progress panel border outline");
                outline = ProgressFills::color(a);
                return {};
            }},
            {"border_opacity", {Integer}, Nil, [&](auto a) -> ScriptValue {
                if (opacity) throw std::runtime_error("Duplicate progress panel border opacity");
                opacity = number(a[0], 0, 255);
                return {};
            }},
        });
    if (palette != "palette" || _fills.empty() || !outline || !opacity)
        throw std::runtime_error("Incomplete progress panel palette");
    _borderOutline = *outline;
    _borderOpacity = static_cast<std::uint8_t>(*opacity);

    _caption = prepareCaption("title", 0);
    _controls[Progress]->caption = _caption->reveal.text();
}

void TaskProgressView::restorePresentation(const TaskProgressView &previous, std::uint32_t now, bool keepPosition) {
    if (keepPosition) {
        const auto &anchor = previous._controls[Title]->bounds;
        const auto &start = _controls[Title]->bounds;
        const auto dx = anchor.x - start.x, dy = anchor.y - start.y;
        for (const auto &control : _controls) {
            control->bounds.x += dx;
            control->bounds.y += dy;
        }
    }
    _controls[Progress]->bounds.w = previous._controls[Progress]->bounds.w;
    const auto &caption = *previous._caption;
    if (caption.phase != "title")
        acceptCaption(prepareCaption(caption.phase, caption.started, caption.reveal.active()));
    advanceCaption(now);
}

void TaskProgressView::remove() noexcept {
    for (const auto &button : _controls) _buttons.remove(button);
}

void TaskProgressView::advanceCaption(std::uint32_t now) {
    _caption->reveal.update(now);
    if (_controls[Progress]->caption == _caption->reveal.text()) return;

    shape(*_caption);
    _controls[Progress]->caption = _caption->reveal.text();
}

void TaskProgressView::shape(Caption &value) {
    const auto &placement = _captionPlacement;
    value.line = prepareMeasuredLine(_source.data, _source.assets.fonts, value.reveal.text(), value.language,
                                     FontRole::Small, placement.clip.h, placement.origin.y, value.reference);
    const bool clipped = !value.reference || placement.clipReference;
    value.line.linePlacement = RemoteText::LinePlacement{placement.origin, clipped ? std::optional(placement.clip) : std::nullopt};
}

std::unique_ptr<TaskProgressView::Caption> TaskProgressView::prepareCaption(std::string_view phase, std::uint32_t now, bool animate) {
    const auto &spec = _captions.at(std::string(phase));
    const auto message = _source.content.viewText(_target, _source.locale, spec.key);
    const auto &text = message.message.text;
    if (text.find_first_of("\r\n\v\f") != text.npos) throw std::runtime_error("Progress caption must be a single line");
    auto result = std::make_unique<Caption>(_source.data, text);
    result->language = message.message.locale;
    result->phase = phase;
    result->started = now;
    result->reference = !_source.localized && _source.locale == "en" && referenceText(message);
    shape(*result);
    _painter.draw(result->line, 0);
    if (animate && spec.millisPerGrapheme) {
        const TextBuffer buffer(_source.data, text);
        if (buffer.graphemes() > std::size_t(INT32_MAX / spec.millisPerGrapheme))
            throw std::runtime_error("Progress tool caption duration exhausted");
        result->reveal = CaptionReveal(_source.data, _caption->reveal.text());
        result->reveal.start(text, now, buffer.graphemes() * spec.millisPerGrapheme);
        shape(*result);
    }
    return result;
}

void TaskProgressView::draw() {
    RenderState restore(_renderer);
    check(SDL_SetRenderClipRect(&_renderer, nullptr));
    check(SDL_SetRenderDrawBlendMode(&_renderer, SDL_BLENDMODE_BLEND));
    for (const auto layer : _drawOrder) (this->*layer)();
}

void TaskProgressView::drawIcon() {
    const auto &bounds = _controls[Title]->bounds;
    _icon->draw(bounds.x, bounds.y, ImageDrawMode::Blend);
}

void TaskProgressView::drawBorder() {
    const auto &border = _controls[Border]->bounds;
    const auto appearance = _buttons.state(_controls[Border]);
    _borders[unsigned(appearance)]->draw(border.x, border.y, ImageDrawMode::Blend, {255, 255, 255}, _borderOpacity);
    if (appearance != ButtonState::Normal) {
        const auto &color = _borderOutline;
        check(SDL_SetRenderDrawColorFloat(&_renderer, color.r, color.g, color.b, color.a));
        const SDL_FRect box{float(border.x), float(border.y), float(border.w), float(border.h)};
        check(SDL_RenderRect(&_renderer, &box));
    }
}

void TaskProgressView::drawFill() {
    _fills.draw(_renderer, _controls[Progress]->bounds, _buttons.state(_controls[Progress]) == ButtonState::Highlighted);
}

void TaskProgressView::drawCaption() {
    const auto &bar = _controls[Progress]->bounds;
    _painter.draw(_caption->line, 255, nullptr, {bar.x, bar.y});
}

void TaskProgressView::drawClose() {
    const auto &bounds = _controls[Close]->bounds;
    _close[unsigned(_buttons.state(_controls[Close]))]->draw(bounds.x, bounds.y, ImageDrawMode::Blend);
}
} // namespace HackerElite
