// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/canvas_task_window.h"
#include "app/task_panel.h"
#include "app/view_arguments.h"
#include "app/view_audio.h"
#include "ui/panel_motion.h"
#include "ui/render_state.h"
#include "content/view_action.h"
#include "engine/state_key.h"
#include "engine/view.h"
#include <iterator>
#include <utility>

namespace HackerElite {

namespace {
class PublishStatus final : public TaskPanelCommit {
public:
    explicit PublishStatus(std::function<void()> operation) : _operation(std::move(operation)) {}
    void publish() noexcept override { _operation(); }

private:
    std::function<void()> _operation;
};
}

class CanvasTaskWindow::Observer final : public TaskPanelPresentation {
public:
    explicit Observer(CanvasTaskWindow &window) : _window(&window) {}
    void detach() noexcept { _window = nullptr; }
    bool active() const noexcept override { return _window && _window->active(); }
    std::optional<std::uint32_t> activeTime() const {
        if (active()) return _window->_now;
        return {};
    }

    std::unique_ptr<TaskPanelCommit> prepare(const TaskPanelStatus &label, bool cue) override {
        if (!active()) throw std::runtime_error("Task panel is no longer current");
        auto &window = *_window;
        auto &sounds = window.status()->sounds;
        auto caption = window.prepareStatus(window._page, window.content(), label);
        std::optional<SoundCommand> sound;
        if (cue) {
            sound = *window._page.live->cue;
            if (sounds.size() == maxPendingSoundCommands) throw std::runtime_error("Task panel sound queue is full");
            sounds.reserve(sounds.size() + 1);
        }
        return std::make_unique<PublishStatus>([this, caption = std::move(caption), sound = std::move(sound)]() mutable {
            _window->_page.canvas->publishCaption(std::move(caption));
            if (sound) _window->status()->sounds.push_back(std::move(*sound));
        });
    }

private:
    CanvasTaskWindow *_window;
};

class CanvasTaskWindow::PanelLayout {
public:
    using Controls = std::span<const std::shared_ptr<Button>>;

    PanelLayout(const AnchoredPanel &model, const ButtonManager &buttons, const ContentSet &content,
                const PanelLayout *previous)
        : _model(model), _buttons(buttons), _facts(model.facts()) {
        if (previous) {
            _facts.contextVisible = previous->_facts.contextVisible;
            _origin = previous->_origin;
            _movement = previous->_movement;
        }
        _placement = readPlacement(content);
        _motion = readMotion(content);
    }

    void bind(const ContentSet &content, std::string_view target, std::string_view locale,
              std::vector<ScriptValue> &args, std::vector<ScriptHostFunction> &hosts) {
        using enum ScriptKind;
        args.emplace_back(std::int64_t(_model.variant()));
        hosts.push_back({std::string(_model.captionOperation), {String}, Nil,
            [this, &content, target, locale](auto values) -> ScriptValue {
                if (!_caption.empty()) throw std::runtime_error("Duplicate panel caption argument");
                _caption.emplace(_model.captionArgument, content.viewText(
                    target, locale, ViewArguments::string(values[0])).message.text);
                return {};
            }});
    }

    const MessageArguments &captionArguments() const {
        if (_caption.empty()) throw std::runtime_error("Missing panel caption argument");
        return _caption;
    }

    void place(Controls controls) {
        const auto base = controls.front()->bounds;
        if (!_origin) _origin = SDL_Point{base.x, base.y};
        _offsets.reserve(controls.size());
        for (const auto &control : controls) {
            const auto bounds = control->bounds;
            _offsets.push_back({bounds.x - base.x, bounds.y - base.y, bounds.w, bounds.h});
        }
        position(controls);
    }

    bool visible() const { return _placement != Placement::Hidden; }

    void anchor(SDL_Rect target, std::uint32_t now) {
        const auto dy = _motion.alignBottom ? std::int64_t(target.h) - _offsets.front().h : 0;
        const auto destination = offsetPanelPoint({target.x, target.y}, 0, dy);
        _movement.emplace(*_origin, destination, now, _motion.duration, PanelMotion::Sampling::IntegerOffset);
    }

    void update(const ContentSet &content, Controls controls, std::uint32_t now) {
        const auto current = _model.facts();
        if (_placementFailed) {
            _facts = current;
            return;
        }
        if (_facts != current) {
            _facts = current;
            try {
                _placement = readPlacement(content);
            } catch (...) {
                _placementFailed = true;
                throw;
            }
        }
        if (visible()) {
            if (_movement) {
                _origin = _movement->position(now);
                if (_movement->finished(now)) _movement.reset();
            }
            if (_placement == Placement::Follow) {
                if (const auto pointer = _buttons.pointerPosition()) {
                    _origin = offsetPanelPoint(*pointer, _motion.pickupOffset.x, _motion.pickupOffset.y);
                    _movement.reset();
                }
            }
        }
        position(controls);
    }

private:
    enum class Placement { Hidden, Fixed, Follow };
    struct Motion {
        std::uint32_t duration;
        SDL_Point pickupOffset;
        bool alignBottom = true;
    };

    Motion readMotion(const ContentSet &content) const {
        using enum ScriptKind;
        using ViewArguments::number;
        std::optional<Motion> motion;
        std::optional<bool> alignBottom;
        auto policy = content.activateView(_model.motionView, {
            {"motion", {Integer, Integer, Integer}, Nil, [&](auto args) -> ScriptValue {
                if (motion) throw std::runtime_error("Duplicate panel motion settings");
                motion = Motion{std::uint32_t(number(args[0], 1, 60000)),
                                {number(args[1], -1024, 1024), number(args[2], -768, 768)}};
                return {};
            }},
            {"landing_edge", {String}, Nil, [&](auto args) -> ScriptValue {
                const auto &edge = ViewArguments::string(args[0]);
                if (alignBottom.has_value() || (edge != "top" && edge != "bottom"))
                    throw std::runtime_error("Invalid panel landing edge");
                alignBottom = edge == "bottom";
                return {};
            }},
        });
        const std::array<ScriptValue, 1> args{std::int64_t(_model.variant())};
        if (!std::holds_alternative<std::monostate>(policy->invoke("motion", args)) || !motion)
            throw std::runtime_error("Incomplete panel motion settings");
        motion->alignBottom = alignBottom.value_or(true);
        return *motion;
    }

    Placement readPlacement(const ContentSet &content) const {
        auto policy = content.activateView(_model.placementView);
        const std::array<ScriptValue, 4> args{
            std::string(_facts.phase), _facts.selected, std::int64_t(_facts.speed), _facts.contextVisible,
        };
        const auto choice = std::get<std::string>(policy->invoke("placement", args));
        if (choice == "hidden") return Placement::Hidden;
        if (choice == "fixed") return Placement::Fixed;
        if (choice == "follow") return Placement::Follow;
        throw std::runtime_error("Invalid " + std::string(_model.diagnosticName) + " placement");
    }

    void position(Controls controls) const {
        for (std::size_t index = 0; index < _offsets.size(); ++index) {
            const auto &offset = _offsets[index];
            const auto origin = offsetPanelPoint(*_origin, offset.x, offset.y);
            controls[index]->bounds = visible() ? SDL_Rect{origin.x, origin.y, offset.w, offset.h} : SDL_Rect{-1, -1, 0, 0};
        }
    }

    const AnchoredPanel &_model;
    const ButtonManager &_buttons;
    AnchoredPanel::Facts _facts;
    Motion _motion{};
    Placement _placement = Placement::Hidden;
    bool _placementFailed = false;
    MessageArguments _caption;
    std::vector<SDL_Rect> _offsets;
    std::optional<SDL_Point> _origin;
    std::optional<PanelMotion> _movement;
};

CanvasTaskWindow::CanvasTaskWindow(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons,
                                   MessageBox &messages, TaskHandle task, std::uint32_t now, std::string target,
                                   std::shared_ptr<const ContentSet> accepted, Model model, TaskWindowActionHandler routeAction)
    : _renderer(renderer), _shared(shared), _buttons(buttons), _messages(messages), _model(std::move(model)), _task(task),
      _target(std::move(target)), _accepted(std::move(accepted)), _routeAction(std::move(routeAction)),
      _started(now), _now(now) {
    if (status()) _observer = std::make_shared<Observer>(*this);
    if (const auto *input = editor()) {
        if (!input->taskActive()) throw std::logic_error("Canvas task is unavailable");
        const std::array<ScriptValue, 1> args{input->alternate()};
        compose(content(), content().invokeView(_target, "open", args, {}), now);
        return;
    }
    if (!active()) throw std::logic_error("Canvas task is unavailable");
    if (!documentView()) {
        auto state = content().invokeView(_target, "open", {}, {});
        if ((status() || interactive()) && (state.empty() || state.size() > 256))
            throw std::runtime_error("Invalid task panel view state");
        compose(content(), std::move(state), now);
        if (const auto *model = interactive(); model && model->visibility) model->visibility(true);
        return;
    }

    using enum ScriptKind;
    const std::array<ScriptValue, 1> args{std::int64_t(now)};
    auto state = content().invokeView(_target, "open", args, {
        {"wake_at", {Integer}, Nil, [&](auto values) -> ScriptValue {
            const auto date = std::get<std::int64_t>(values[0]);
            if (_wake || date < 0 || date > UINT32_MAX || std::uint32_t(date) - now >= 0x80000000u)
                throw std::runtime_error("Invalid canvas document wake time");
            _wake = std::uint32_t(date);
            return {};
        }}
    });
    if (!_wake) throw std::runtime_error("Missing canvas document wake time");
    compose(content(), std::move(state), now);
}

CanvasTaskWindow::~CanvasTaskWindow() {
    if (const auto *model = interactive(); model && model->visibility) model->visibility(false);
    if (_observer) _observer->detach();
    if (auto *input = editor()) input->detach();
}

CanvasTaskWindow::Editor *CanvasTaskWindow::editor() const {
    const auto *value = std::get_if<std::shared_ptr<Editor>>(&_model);
    return value ? value->get() : nullptr;
}

const ContentSet &CanvasTaskWindow::content() const {
    return _accepted ? *_accepted : *_shared.content;
}

bool CanvasTaskWindow::ownsLayoutControl(const std::shared_ptr<Button> &button) const {
    return button && active() && (!_page.panel || _page.panel->visible()) &&
           std::ranges::find(_page.controls, button) != _page.controls.end();
}

void CanvasTaskWindow::reload(std::shared_ptr<const ContentSet> source, std::uint32_t now) {
    if (_page.field && (!active() || *_page.action || _page.field->input->composing()))
        throw std::runtime_error("Canvas task input reload is busy or inactive");
    if (interactive() && (!active() || *_page.action))
        throw std::runtime_error("Task canvas reload is inactive");
    if (_page.panel && (!active() || !_page.panel->visible() || *_page.action))
        throw std::runtime_error("Anchored task panel reload is inactive");
    std::optional<RenderState> render;
    if (_page.live) {
        if (!active() || _page.live->input->pending()) throw std::runtime_error("Task panel reload is inactive");
        render.emplace(_renderer);
    }
    auto state = _page.panel ? source->invokeView(_target, "open", {}, {}) : _page.state;
    compose(*source, std::move(state), now);
    _accepted = std::move(source);
}

bool CanvasTaskWindow::active() const {
    if (const auto *rows = std::get_if<Rows>(&_model)) return rows->count().has_value();
    if (const auto *document = std::get_if<Document>(&_model)) return document->active();
    const auto ownsControls = [this] {
        return std::ranges::all_of(_page.controls, [&](const auto &button) { return _buttons.contains(button); });
    };
    if (const auto *live = status()) return live->current() && ownsControls();
    if (const auto *model = interactive()) return model->current() && ownsControls();
    if (const auto *model = anchoredPanel()) return model->current() && ownsControls();
    return _page.field && editor()->taskActive() && ownsControls();
}

void CanvasTaskWindow::bindStatus(Page &page, std::vector<ScriptHostFunction> &hosts) {
    using namespace ViewArguments;
    using enum ScriptKind;
    auto &live = *page.live;
    hosts.push_back({"live_caption", {Integer}, Nil, [&](auto args) -> ScriptValue {
        if (live.caption) throw std::runtime_error("Duplicate task panel caption");
        live.caption = page.canvas->bindCenteredCaption(number(args[0], 0, 255));
        return {};
    }});
    hosts.push_back({"caption_phase", {String, String, String, String}, Nil, [&](auto args) -> ScriptValue {
        LiveLayout::CaptionRecipe recipe{string(args[1]), {}};
        for (const auto &arg : args.subspan(2)) {
            const auto &name = string(arg);
            if (name.empty()) continue;
            if (!scriptIdentifier(name) || !recipe.example.emplace(name, std::int64_t(0)).second)
                throw std::runtime_error("Invalid task caption argument");
        }
        if (!live.captions.emplace(string(args[0]), std::move(recipe)).second)
            throw std::runtime_error("Duplicate task caption phase");
        return {};
    }});
    hosts.push_back({"signal_style", {Integer, Number, Number}, Nil, [&](auto args) -> ScriptValue {
        if (live.signalStyle) throw std::runtime_error("Duplicate task panel signal style");
        const auto channel = [](const ScriptValue &arg) {
            const auto value = std::get<double>(arg);
            if (!(value >= 0 && value <= 1)) throw std::runtime_error("Task panel signal level is out of range");
            return static_cast<float>(value);
        };
        live.signalStyle = TaskPanelSignalStyle{number(args[0], 1, INT32_MAX), channel(args[1]), channel(args[2])};
        return {};
    }});
    hosts.push_back(ViewAudio::cue("cue", live.cue));
}

ViewCanvas::Caption CanvasTaskWindow::prepareStatus(Page &page, const ContentSet &source, const TaskPanelStatus &label) {
    const auto &live = *page.live;
    const auto entry = live.captions.find(label.phase);
    if (entry == live.captions.end()) throw std::runtime_error("Unknown task panel caption phase");
    const auto text = source.viewText(_target, _shared.locale, entry->second.key, label.arguments);
    return page.canvas->prepareLiveCaption(*live.caption, text, RemoteTextStyle::CenteredCaption);
}

bool CanvasTaskWindow::publishReport(Page &page, const ContentSet &source, ReportPhase phase, int scroll) {
    using enum ScriptKind;
    using namespace ViewArguments;
    const auto &model = std::get<Document>(_model);
    bool published = false;
    model.observe(phase, [&](bool known, int count, std::vector<ScriptHostFunction> hosts,
                             const Document::Arguments &arguments) {
        if (published) throw std::logic_error("Duplicate canvas document observation");
        std::optional<WrappedTextInput> document;
        bool reset = false;
        hosts.push_back({"format", {String, Integer}, String, [&](auto values) -> ScriptValue {
            const auto index = number(values[1], 0, count);
            return source.viewText(_target, _shared.locale, string(values[0]), arguments(index)).message.text;
        }});
        hosts.push_back({"report", {String, Boolean}, Nil, [&](auto values) -> ScriptValue {
            if (document) throw std::runtime_error("Duplicate canvas task report");
            document.emplace(string(values[0]), _shared.locale, !_shared.localized && _shared.locale == "en");
            reset = std::get<bool>(values[1]);
            return {};
        }});
        const std::array<ScriptValue, 4> args{page.state, "report", known, std::int64_t(count)};
        auto state = source.invokeView(_target, "handle", args, std::move(hosts), model.limits);
        if (!document) throw std::runtime_error("Missing canvas task report");
        page.document->setText(std::move(*document));
        page.document->scrollToLine(reset ? 0 : scroll);
        page.state = std::move(state);
        published = true;
    });
    return published;
}

void CanvasTaskWindow::compose(const ContentSet &source, std::string state, std::uint32_t now) {
    using namespace ViewArguments;
    using enum ScriptKind;
    const auto *panel = anchoredPanel();
    if (panel && (state.empty() || state.size() > 256))
        throw std::runtime_error("Invalid task panel view state");
    const bool opening = !_page.canvas;
    const bool focused = _page.field && _buttons.highlighted() == _page.field->control;
    auto reveal = _page.field ? _page.field->input->committedReveal(_page.field->control->id()) : std::nullopt;
    ButtonManager::Replacement replacement(_buttons, _page.controls);
    Page next;
    next.state = std::move(state);
    if (panel) next.panel = std::make_unique<PanelLayout>(*panel, _buttons, source, _page.panel.get());
    ViewCanvas::Bind bind;
    if (status()) {
        auto &live = next.live.emplace();
        live.input = std::make_shared<TaskControlInput>(_buttons, [weak = std::weak_ptr(_observer)] {
            if (auto observer = weak.lock()) return observer->activeTime();
            return std::optional<std::uint32_t>{};
        });
        bind = live.input->binding();
    } else {
        next.action = std::make_shared<std::optional<std::string>>();
        bind = [this, model = interactive(), panel, action = std::weak_ptr(next.action)](
                   const auto &button, std::string name) {
            if (model && name == "hover") {
                button->on(PointerAction::Down, {});
                return;
            }
            if (model && (!validStateKey(name) || name == "initial" || name == model->unavailableEvent ||
                          (model->observation && name == model->observation->event)))
                throw std::runtime_error("Invalid interactive task action");
            if (panel && std::ranges::find(panel->actions, name) == panel->actions.end())
                throw std::runtime_error("Unknown task canvas action");
            button->on(PointerAction::Up, [messages = panel ? &_messages : nullptr, action,
                                          name = std::move(name)](Button &) {
                if (messages && messages->visible()) return;
                if (auto pending = action.lock()) *pending = name;
            });
        };
    }
    next.canvas = std::make_unique<ViewCanvas>(_renderer, ViewSource(_shared, source), _buttons, _messages,
                                               _target, next.live ? _started : now, std::move(bind));

    std::map<std::string, CatalogSelection> captions;
    auto hosts = next.canvas->bindings([&](const ScriptValue &reference) {
        const auto &key = string(reference);
        if (const auto found = captions.find(key); found != captions.end()) return found->second;
        if (next.panel) return source.viewText(_target, _shared.locale, key, next.panel->captionArguments());
        return source.viewText(_target, _shared.locale, key);
    });
    const Caption caption = [&](std::string_view fallback, std::optional<std::string_view> value) -> ScriptValue {
        if (captions.size() == 256) throw std::runtime_error("Too many canvas task captions");
        auto selection = source.viewText(_target, _shared.locale, fallback);
        if (value) selection.message.text = *value;
        auto key = "@" + std::to_string(captions.size());
        captions.emplace(key, std::move(selection));
        return key;
    };
    std::string inputId, prompt, missing;
    std::vector<ScriptValue> args{next.state};
    if (const auto *rows = std::get_if<Rows>(&_model)) {
        const auto count = rows->count();
        if (!count) throw std::logic_error("Canvas task rows are unavailable");
        auto fields = rows->bindings(caption);
        std::move(fields.begin(), fields.end(), std::back_inserter(hosts));
        args.emplace_back(*count);
    } else if (editor()) {
        hosts.push_back({"input", {String, String, String, Integer}, Nil, [&](auto values) -> ScriptValue {
            if (next.field || string(values[0]).empty()) throw std::runtime_error("Expected one canvas task input");
            inputId = string(values[0]);
            next.field.emplace();
            prompt = source.viewText(_target, _shared.locale, string(values[1])).message.text;
            missing = source.viewText(_target, _shared.locale, string(values[2])).message.text;
            next.field->revealRate = number(values[3], 1, 1000);
            return {};
        }});
    } else if (next.live) {
        bindStatus(next, hosts);
    } else if (documentView()) {
        hosts.push_back({"document", {String, Integer, Integer, Integer, Integer, String, String, String, String}, Nil,
            [&](auto values) -> ScriptValue {
                if (next.document) throw std::runtime_error("Duplicate canvas task document");
                const auto text = [&](std::size_t index) { return source.viewText(_target, _shared.locale, string(values[index])); };
                const auto &assets = *_shared.assets;
                next.document = std::make_unique<ScrollText>(_renderer, _shared.data, assets.fonts, assets.theme, _buttons,
                    *_shared.resources, string(values[0]), region(values.subspan(1, 4)),
                    wrappedTextInput(text(5), !_shared.localized),
                    ScrollBarText{text(6).message.text, text(7).message.text, text(8).message.text},
                    ScrollTextOptions{.panelBackground = true});
                return {};
            }});
    }
    args.emplace_back(std::to_string(_task.instance));
    if (const auto *input = editor()) args.emplace_back(input->alternate());
    if (next.panel) next.panel->bind(source, _target, _shared.locale, args, hosts);
    if (source.invokeView(_target, "compose", args, std::move(hosts)) != "window" ||
        (documentView() ? !next.document : next.canvas->registrations().empty()))
        throw std::runtime_error("Incomplete canvas task layout");

    next.controls = next.canvas->registrations();
    if (next.panel) next.panel->place(next.controls);
    if (auto *input = editor()) {
        if (!next.field) throw std::runtime_error("Missing canvas task input");
        auto &field = *next.field;
        field.feedback = input->feedback(source, prompt, missing);
        field.control = _buttons.get(inputId);
        const std::array values{InputFieldReplacement{inputId, opening ? prompt : _page.field->control->caption}};
        field.input = next.canvas->prepareInput(
            InputConfiguration{{{inputId, InputFieldStyle::OverlayText}}, {}, InputReturnAction::Newline},
            values, next.controls, !_shared.localized && _shared.locale == "en");
        if (reveal) {
            reveal->id = inputId;
            field.input->prepareReplacements({}, std::move(reveal))->publish();
        }
        if (opening) input->attach(*this);
    }
    std::optional<SoundCommand> cache;
    if (const auto *model = status()) {
        const auto &live = *next.live;
        if (!live.caption || !live.cue) throw std::runtime_error("Incomplete task panel layout");
        for (const auto phase : model->phases)
            if (!live.captions.contains(phase)) throw std::runtime_error("Required task panel caption phase is missing");
        for (const auto &[phase, recipe] : live.captions)
            (void)prepareStatus(next, source, {phase, recipe.example});
        next.canvas->publishCaption(prepareStatus(next, source, model->caption(opening)));
        if (!opening) next.canvas->update(now, _page.canvas->animating(now));
        if (opening || live.cue->resource != _page.live->cue->resource) {
            cache = CacheSound{live.cue->resource};
            if (model->sounds.size() == maxPendingSoundCommands) throw std::runtime_error("Task panel sound queue is full");
            model->sounds.reserve(model->sounds.size() + 1);
        }
        if (opening) model->attach(_observer);
    }
    if (next.document) {
        const auto controls = next.document->registrations();
        next.controls.insert(next.controls.end(), controls.begin(), controls.end());
        for (const auto &button : next.controls) _buttons.bringToFront(button->id());
        if (!_wake)
            publishReport(next, source, ReportPhase::Reload, _page.document->scrollIndex());
    }
    if (const auto *model = interactive()) {
        if (model->observation) {
            if (next.controls.size() != 1) throw std::runtime_error("Task appearance requires one control");
            updateAppearance(next, source, model->observation->event, _sample);
        }
        if (_reveal) next.canvas->startCaptionReveal(_reveal->name, _reveal->started, now);
    }
    using Replacement = ButtonManager::Replacement;
    replacement.commit(Replacement::Interaction::Retain,
        opening && (editableView() || status() || interactive() || panel)
            ? Replacement::Placement::Front : Replacement::Placement::PreviousLayer);
    _page = std::move(next);
    if (cache) status()->sounds.push_back(std::move(*cache));
    _now = now;
    if (focused) _buttons.highlight(_page.field->control);
}

TaskInputSlot CanvasTaskWindow::inputSlot() const {
    if (documentView()) return TaskInputSlot::Document;
    if (editableView()) return TaskInputSlot::AddressEditor;
    return TaskInputSlot::None;
}

bool CanvasTaskWindow::inputEvent(const SDL_Event &event, std::uint32_t now) {
    if (_page.document) {
        if (active()) _page.document->event(event);
        return false;
    }
    const auto *input = editor();
    if (!input) return false;
    _now = now;
    if (!active() || !input->running()) return false;
    const bool windowEvent = event.type >= SDL_EVENT_WINDOW_FIRST && event.type <= SDL_EVENT_WINDOW_LAST;
    if (_messages.visible() && !windowEvent) return false;
    return _page.field->input->event(event);
}

bool CanvasTaskWindow::animating() const {
    if (const auto *live = status()) return active() && (_page.canvas->animating(_now) || live->animating());
    if (interactive()) return active() && _page.canvas->animating(_now);
    return editableView() && active() && (_page.field->input->animating() || _page.canvas->animating(_now));
}

std::string CanvasTaskWindow::inputText() const {
    if (!_page.field || !active()) throw std::runtime_error("Canvas task input is inactive");
    return _page.field->control->caption;
}

std::unique_ptr<InputFieldPublication> CanvasTaskWindow::prepareInputFeedback(std::string_view outcome,
                                                                           const std::function<std::string()> &value) {
    if (!_page.field || !active()) throw std::runtime_error("Canvas task input is inactive");
    auto &field = *_page.field;
    const auto feedback = field.feedback.find(outcome);
    if (feedback == field.feedback.end()) throw std::runtime_error("Unknown canvas input outcome");
    using enum InputFeedback::Source;
    const auto &caption = feedback->second;
    if (caption.source == Keep) return field.input->prepareReplacements({});
    auto text = caption.source == Value ? value() : caption.text;
    const auto graphemes = TextBuffer(_shared.data, text).graphemes();
    const auto rate = static_cast<std::size_t>(field.revealRate);
    if (graphemes > std::size_t(INT32_MAX) / rate)
        throw std::runtime_error("Canvas task caption is too long");
    const auto duration = static_cast<std::uint32_t>(graphemes * rate);
    const auto &id = field.control->id();
    const std::array values{InputFieldReplacement{id, text}};
    return field.input->prepareReplacements(values, InputFieldReveal{id, std::move(text), duration, _now});
}

void CanvasTaskWindow::dispatchInput(const std::string &action, bool blocked) {
    auto *input = editor();
    const std::array<ScriptValue, 4> args{_page.state, action, input->alternate(), blocked};
    auto result = handleView(content(), _target, args);
    if (result.command) {
        const auto &[name, argument] = *result.command;
        if (!argument.empty()) throw std::runtime_error("Unexpected canvas input command argument");
        if (name == "go") input->submit(_now);
        else if (name == "focus") _buttons.highlight(_page.field->control);
        else if (name == "close") _routeAction(content(), TaskWindowAction::Close);
        else throw std::runtime_error("Unknown canvas input command");
    }
    if (active() && !result.state.empty()) _page.state = std::move(result.state);
}

TaskWindowService CanvasTaskWindow::updateService() const {
    if (status()) return {"task-panel"};
    if (const auto *model = interactive()) return model->service;
    if (const auto *model = anchoredPanel()) return model->service;
    if (editableView()) return {"ip-lookup"};
    return {documentView() ? "revelation-tracker" : "agent-directory"};
}

void CanvasTaskWindow::updateStatus(bool blocked) {
    const auto input = _page.live->input;
    const auto releases = input->take(blocked);
    if (releases.none()) return;
    const auto &model = *status();
    for (std::size_t i = 0; i < input->size(); ++i) {
        const auto *action = input->action(releases, i);
        if (!action) continue;
        const std::array<ScriptValue, 3> args{_page.state, *action, model.audioEnabled()};
        auto result = handleView(content(), _target, args);
        _page.state = std::move(result.state);
        if (!result.command) continue;
        const auto &[command, argument] = *result.command;
        if (command == "close") {
            if (!argument.empty()) throw std::runtime_error("Unexpected task panel close argument");
            _routeAction(content(), TaskWindowAction::Close);
        } else {
            model.command(command, argument);
        }
        if (!active()) return;
    }
}

void CanvasTaskWindow::updateAppearance(Page &page, const ContentSet &source, std::string_view event,
                                        std::optional<std::int32_t> sample) {
    using enum ScriptKind;
    std::optional<Rgb> fill;
    std::string tooltip;
    const std::array<ScriptValue, 3> args{
        page.state, std::string(sample ? event : "initial"), std::int64_t(sample.value_or(0)),
    };
    const auto state = source.invokeView(_target, "handle", args, {
        {"appearance", {Integer, String}, Nil, [&](auto values) -> ScriptValue {
            if (fill) throw std::runtime_error("Duplicate task appearance");
            fill = ViewArguments::packedColor(values[0]);
            tooltip = ViewArguments::string(values[1]);
            return {};
        }}
    });
    if (state != page.state || !fill) throw std::runtime_error("Invalid task appearance");
    page.canvas->setRegionAppearance(page.controls.front()->id(), *fill, tooltip);
}

std::optional<Engine::ViewCommand> CanvasTaskWindow::respond(std::string_view event) {
    using enum ScriptKind;
    std::optional<std::string> reveal;
    const std::array<ScriptValue, 2> args{_page.state, std::string(event)};
    auto choice = handleView(content(), _target, args, {
        {"reveal_title", {String}, Nil, [&](auto values) -> ScriptValue {
            if (reveal) throw std::runtime_error("Duplicate task title reveal");
            reveal = ViewArguments::string(values[0]);
            return {};
        }}
    });
    if (choice.state.empty()) throw std::runtime_error("Invalid interactive task state");
    if (choice.command) {
        if (reveal) throw std::runtime_error("Task command cannot start a title reveal");
        return std::move(choice.command);
    }
    if (reveal) {
        _page.canvas->startCaptionReveal(*reveal, _now, _now);
        _reveal = Reveal{std::move(*reveal), _now};
    }
    _page.state = std::move(choice.state);
    return {};
}

void CanvasTaskWindow::updateInteractive(const Interactive &model, bool blocked) {
    _page.canvas->update(_now);
    if (model.observation) {
        const auto sample = model.observation->sample();
        if (sample != _sample.value_or(0)) {
            updateAppearance(_page, content(), model.observation->event, sample);
            _sample = sample;
        }
    }
    if (blocked) return;
    if (const auto event = std::exchange(*_page.action, {})) {
        _pendingCommand.reset();
        _pendingCommand = respond(*event);
    }
    auto pending = std::exchange(_pendingCommand, {});
    if (!pending) return;
    const auto apply = [this, command = model.command](CommandSource source, const Engine::ViewCommand &request) {
        if (request.name != "close") return command(source, request);
        if (!request.argument.empty()) throw std::runtime_error("Unexpected task canvas close argument");
        auto route = _routeAction;
        route(content(), TaskWindowAction::Close);
        return CommandResult::Applied;
    };
    switch (apply(CommandSource::Control, *pending)) {
    case CommandResult::Applied: return;
    case CommandResult::Deferred:
        _pendingCommand = std::move(pending);
        return;
    case CommandResult::Unavailable:
        if (auto fallback = respond(model.unavailableEvent);
            fallback && apply(CommandSource::Feedback, *fallback) != CommandResult::Applied)
            throw std::runtime_error("Invalid unavailable task command");
        return;
    }
}

void CanvasTaskWindow::serviceUpdate(std::uint32_t now, bool blocked) {
    if (!active()) return;
    if (_page.live) {
        _now = now;
        _page.canvas->update(now);
        updateStatus(blocked);
        return;
    }
    if (const auto *model = interactive()) {
        _now = now;
        updateInteractive(*model, blocked);
        return;
    }
    if (const auto *model = anchoredPanel()) {
        const auto action = std::exchange(*_page.action, {});
        if (blocked) return;
        if (action) model->action(content(), *action);
        if (active() && !_messages.visible()) _page.panel->update(content(), _page.controls, now);
        return;
    }
    if (auto *input = editor()) {
        _now = now;
        if (auto action = std::exchange(*_page.action, {})) dispatchInput(*action, blocked);
        if (!active()) return;
        _page.canvas->update(now);
        _page.field->input->updateCaptions(now, !blocked && input->running());
        return;
    }
    if (auto action = std::exchange(*_page.action, {})) {
        std::optional<Engine::ViewCommand> command;
        std::vector<ScriptValue> args{_page.state, std::move(*action)};
        if (const auto *rows = std::get_if<Rows>(&_model)) args.emplace_back(*rows->count());
        auto state = content().invokeView(_target, "handle", args, {Engine::commandBinding(command)});
        if (command) {
            if (!command->argument.empty()) throw std::runtime_error("Unexpected canvas task command argument");
            if (command->name == "close") _routeAction(content(), TaskWindowAction::Close);
            else if (documentView() && command->name == "select") _routeAction(content(), TaskWindowAction::Select);
            else throw std::runtime_error("Unknown canvas task command");
            if (!active()) return;
        }
        if (documentView()) _page.state = std::move(state);
        else if (!command && state != _page.state) compose(content(), std::move(state), now);
    }

    _page.canvas->update(now);
    if (!_page.document || (_wake && now - *_wake >= 0x80000000u)) return;
    const auto phase = _wake ? ReportPhase::Reveal : ReportPhase::Update;
    if (publishReport(_page, content(), phase, _page.document->scrollIndex()))
        _wake.reset();
}

void CanvasTaskWindow::draw() {
    if (!active()) return;
    if (_page.panel) {
        if (!_page.panel->visible()) return;
        _page.canvas->signals(0, anchoredPanel()->signal());
    }
    if (const auto *live = status()) {
        const auto [level, enabled] = live->signals(_page.live->signalStyle);
        _page.canvas->signals(level, enabled);
    }
    if (_page.document) _page.canvas->draw(false, [this] { _page.document->draw(); });
    else if (_page.field) _page.canvas->draw(false, [this] { _page.field->input->draw(_now / 1000); });
    else _page.canvas->draw();
}

void CanvasTaskWindow::anchor(SDL_Rect target, std::uint32_t now) {
    if (_page.panel && active()) _page.panel->anchor(target, now);
}

void CanvasTaskWindow::raise() {
    if (interactive()) {
        _buttons.raiseGroup(_page.controls);
        return;
    }
    if (active())
        for (const auto &button : _page.controls) _buttons.bringToFront(button->id());
}
} // namespace HackerElite
