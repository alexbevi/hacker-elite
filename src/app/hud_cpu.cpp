// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/hud_cpu.h"
#include "app/game_entry.h"
#include "app/view_arguments.h"
#include "ui/meter_strip.h"
#include "ui/remote_text.h"
#include "ui/render_state.h"
#include <algorithm>
#include <array>
#include <utility>

namespace HackerElite {
namespace {
MeterPainter::Palette selectMeterPalette(const ContentSet &content) {
    using enum ScriptKind;
    using Args = std::span<const ScriptValue>;
    constexpr std::array slots{"scale", "arrow-normal", "arrow-highlighted", "arrow-pressed"};
    std::array<std::optional<MeterPainter::Gradient>, slots.size()> gradients;
    const auto channel = [](const ScriptValue &value) {
        const auto component = std::get<double>(value);
        if (!(component >= 0 && component <= 1))
            throw std::runtime_error("Meter gradient channel is outside [0, 1]");
        return static_cast<float>(component);
    };
    const auto color = [&](Args args) -> ThemeColor {
        return {channel(args[0]), channel(args[1]), channel(args[2])};
    };
    const auto view = content.activateView("hacker-elite:hud-cpu-gradients", {
        {"gradient", {String, Integer, Integer, Number, Number, Number, Number, Number, Number}, Nil,
            [&](Args args) -> ScriptValue {
                const auto slot = std::ranges::find(slots, ViewArguments::string(args[0]));
                if (slot == slots.end() || gradients[slot - slots.begin()])
                    throw std::runtime_error("Unknown or duplicate CPU gradient");
                gradients[slot - slots.begin()] = MeterPainter::Gradient{
                    ViewArguments::number(args[1], 1, 256), ViewArguments::number(args[2], 1, 256),
                    color(args.subspan(3, 3)), color(args.subspan(6, 3))};
                return {};
            }},
    });
    if (!std::holds_alternative<std::monostate>(view->invoke("compose")) ||
        !std::ranges::all_of(gradients, [](const auto &gradient) { return gradient.has_value(); }))
        throw std::runtime_error("Incomplete CPU gradients");
    return {*gradients[0], {*gradients[1], *gradients[2], *gradients[3]}};
}
} // namespace

struct HudCpu::State : std::enable_shared_from_this<State> {
    struct Row {
        TaskHandle task;
        MeterStrip strip;
    };
    struct Click {
        TaskHandle task;
        std::string action;
        std::weak_ptr<Button> control;
    };
    struct ReloadMeter {
        double shown, priority;
    };
    SDL_Renderer &renderer;
    ViewSource source;
    ButtonManager &buttons;
    GameEntry::Form form;
    MeterPainter painter;
    MeterStrip header;
    std::vector<Row> rows;
    std::optional<Click> pending;

    State(SDL_Renderer &display, ViewSource shared, ButtonManager &manager)
        : renderer(display), source(std::move(shared)), buttons(manager), form(source.content, HudCpu::operation, "", "HUD CPU"),
          painter(renderer, source.assets.fonts, selectMeterPalette(source.content)) {}

    ~State() {
        const auto remove = [this](const MeterStrip &strip) {
            for (const auto &part : strip.parts) buttons.remove(part.button);
        };
        remove(header);
        for (const auto &row : rows) remove(row.strip);
    }

    void caption(MeterStrip::Part &part, const std::string &key, const std::string &title) const {
        auto &button = *part.button;
        auto language = source.locale;
        bool shape = source.localized || language != "en";
        if (key.empty()) {
            button.caption = title;
        } else {
            const auto value = form.content.viewText(form.target, source.locale, key);
            button.caption = value.message.text;
            language = value.message.locale;
            shape = shape || !referenceText(value);
        }
        if (button.caption.find_first_of("\r\n\v\f") != std::string::npos)
            throw std::runtime_error("Meter captions must be single lines");
        if (shape)
            part.shaped = prepareTextLine(source.data, button.caption, language, "meter", source.assets.fonts,
                                          button.bounds, FontRole::Small);
        else
            source.assets.fonts.get(FontRole::Small).layoutLegacy(button.caption);
    }

    void bind(const std::shared_ptr<Button> &button, TaskHandle task, const std::string &action) {
        if (!task || action.empty() || action.size() > 128) throw std::runtime_error("Invalid row action");
        button->on(PointerAction::Up, [weak = weak_from_this(), click = Click{task, action, button}](Button &) {
            if (auto state = weak.lock(); state && state->buttons.contains(click.control.lock()))
                state->pending = click;
        });
    }

    using Args = std::span<const ScriptValue>;
    MeterStrip::Part &add(MeterStrip &strip, MeterStrip::Kind kind, const std::string &id, Args rect) {
        using ViewArguments::number;
        if (strip.parts.size() >= 16 || id.empty() || id.size() > 256 || id.find('\0') != id.npos || buttons.get(id))
            throw std::runtime_error("Invalid or duplicate meter control");
        // Rows below the visible canvas still belong to live tasks.
        SDL_Rect bounds{number(rect[0], 0, 1023), number(rect[1], 0, 4095),
                        number(rect[2], 1, 1024), number(rect[3], 1, 768)};
        if (bounds.x + bounds.w > 1024) throw std::runtime_error("Meter exceeds canvas width");
        return strip.parts.emplace_back(MeterStrip::Part{kind, buttons.add(id, bounds), {}});
    }

    MeterStrip compose(int index, TaskHandle task, const std::string &title, std::optional<ReloadMeter> reload = {}) {
        using enum ScriptKind;
        using enum MeterStrip::Kind;
        using namespace ViewArguments;
        MeterStrip strip;
        const auto passive = [&](MeterStrip::Kind kind, Args a) -> ScriptValue {
            auto &part = add(strip, kind, string(a[0]), a.subspan(kind == Mask ? 1 : 2));
            if (kind != Mask) caption(part, string(a[1]), title);
            for (auto event : {PointerAction::Move, PointerAction::Down, PointerAction::Up})
                part.button->on(event, {});
            return {};
        };
        const auto meter = [&](Args a) -> ScriptValue {
            if (strip.meter) throw std::runtime_error("Duplicate meter");
            auto &part = add(strip, Meter, string(a[0]), a.subspan(2));
            caption(part, string(a[1]), title);
            strip.meter = strip.parts.size() - 1;
            strip.width = part.button->bounds.w;
            strip.duration = number(a[6], 1, 60000);
            part.button->bounds.w = 0;
            bind(part.button, task, string(a[7]));
            return {};
        };
        const auto arrow = [&](Args a) -> ScriptValue {
            auto &part = add(strip, Arrow, string(a[0]), a.subspan(2));
            const auto &glyph = string(a[1]);
            if (glyph != "<" && glyph != ">") throw std::runtime_error("Invalid arrow");
            part.button->caption = glyph;
            bind(part.button, task, string(a[6]));
            return {};
        };
        std::vector<ScriptValue> args{form.page, std::int64_t(index), title};
        std::vector<ScriptHostFunction> host{
            {"mask", {String, Integer, Integer, Integer, Integer}, Nil, [&](Args a) { return passive(Mask, a); }},
            {"label", {String, String, Integer, Integer, Integer, Integer}, Nil, [&](Args a) { return passive(Label, a); }},
            {"scale", {String, String, Integer, Integer, Integer, Integer}, Nil, [&](Args a) { return passive(Scale, a); }},
            {"meter", {String, String, Integer, Integer, Integer, Integer, Integer, String}, Nil, meter},
            {"arrow", {String, String, Integer, Integer, Integer, Integer, String}, Nil, arrow},
        };
        std::optional<double> fill;
        if (reload) {
            args.push_back(reload->shown);
            args.push_back(reload->priority);
            host.push_back({"restore_meter", {Number}, Nil, [&](Args a) -> ScriptValue {
                const auto fraction = std::get<double>(a[0]);
                if (fill || !(fraction >= 0.0 && fraction <= 1.0))
                    throw std::runtime_error("CPU meter restore requires one fraction from zero to one");
                fill = fraction;
                return {};
            }});
        }
        const auto result = form.content.invokeView(form.target, "compose", args, std::move(host));
        if (result != "form" || strip.parts.empty() || (task && !strip.meter))
            throw std::runtime_error("Incomplete meter strip");
        if (reload) strip.settle(fill.value_or(reload->priority));
        return strip;
    }
};

HudCpu::HudCpu(SDL_Renderer &renderer, ViewSource source, ButtonManager &buttons)
    : _state(std::make_shared<State>(renderer, std::move(source), buttons)) {
    ButtonManager::Replacement replacement(buttons, {});
    _state->header = _state->compose(-1, {}, "");
    replacement.commit(ButtonManager::Replacement::Interaction::Retain);
}
HudCpu::~HudCpu() = default;
void HudCpu::cancel() { _state.reset(); }

std::vector<std::shared_ptr<Button>> HudCpu::registrations() const {
    std::vector<std::shared_ptr<Button>> controls;
    if (!_state) return controls;
    const auto append = [&](const MeterStrip &strip) {
        for (const auto &part : strip.parts) controls.push_back(part.button);
    };
    append(_state->header);
    for (const auto &row : _state->rows) append(row.strip);
    return controls;
}

void HudCpu::reload(ViewSource source, std::span<const TaskRecord> tasks, std::uint32_t now) {
    if (!_state || _state->pending)
        throw std::runtime_error("CPU HUD cannot reload during a pending task action");
    using Replacement = ButtonManager::Replacement;
    Replacement replacement(_state->buttons, registrations());
    HudCpu next(_state->renderer, std::move(source), _state->buttons);
    next.synchronize(tasks, now, _state.get());
    next.draw();

    _state.swap(next._state);
    replacement.commit(Replacement::Interaction::Retain, Replacement::Placement::PreviousLayer);
}

void HudCpu::synchronize(std::span<const TaskRecord> tasks, std::uint32_t now) {
    synchronize(tasks, now, nullptr);
}

void HudCpu::synchronize(std::span<const TaskRecord> tasks, std::uint32_t now, const State *previous) {
    if (!_state) return;
    auto &rows = _state->rows;
    std::size_t retained = 0;
    while (retained < rows.size() && retained < tasks.size() && rows[retained].task == tasks[retained].handle)
        ++retained;
    if (retained != rows.size() || retained != tasks.size()) {
        std::vector<std::shared_ptr<Button>> removed;
        for (std::size_t i = retained; i < rows.size(); ++i)
            for (const auto &part : rows[i].strip.parts) removed.push_back(part.button);
        std::vector<State::Row> added;
        added.reserve(tasks.size() - retained);
        rows.reserve(tasks.size());
        ButtonManager::Replacement replacement(_state->buttons, removed);
        for (std::size_t i = retained; i < tasks.size(); ++i) {
            const auto &task = tasks[i];
            std::optional<State::ReloadMeter> reload;
            if (previous) {
                const auto old = std::ranges::find(previous->rows, task.handle, &State::Row::task);
                const auto shown = old == previous->rows.end() ? task.cpu.priority : old->strip.displayedFraction();
                reload = State::ReloadMeter{shown, task.cpu.priority};
            }
            added.push_back({task.handle, _state->compose(static_cast<int>(i), task.handle, task.title, reload)});
        }
        rows.resize(retained);
        for (auto &row : added) rows.push_back(std::move(row));
        replacement.commit(ButtonManager::Replacement::Interaction::Retain);
    }
    for (std::size_t i = 0; i < tasks.size(); ++i) rows[i].strip.update(tasks[i].cpu.priority, now);
}

std::optional<HudCpu::TaskRequest> HudCpu::takeTaskRequest(const std::function<bool(TaskHandle)> &available) {
    if (!_state) return {};
    auto click = std::exchange(_state->pending, {});
    if (!click || !_state->buttons.contains(click->control.lock())) return {};
    const auto command = _state->form.dispatch({"action", click->action}, false).command;
    if (!command) return {};
    const bool offered = available(click->task);
    const std::array<ScriptValue, 3> args{command->name, command->argument, offered};
    auto policy = _state->form.content.activateView("hacker-elite:desktop-cpu-request");
    const auto action = std::get<std::string>(policy->invoke("handle", args));
    if (action.empty()) return {};
    if (!offered) throw std::runtime_error("CPU task is unavailable");

    using enum TaskRequest::Action;
    if (action == "show") return TaskRequest{click->task, Show};
    if (action == "increase") return TaskRequest{click->task, IncreasePriority};
    if (action == "decrease") return TaskRequest{click->task, DecreasePriority};
    throw std::runtime_error("Invalid CPU task request");
}

bool HudCpu::animating() const {
    return _state && std::ranges::any_of(_state->rows, [](const auto &row) { return row.strip.animating(); });
}

void HudCpu::draw() {
    if (!_state) return;
    const RenderState restore(_state->renderer);
    _state->painter.draw(_state->header, _state->buttons);
    for (const auto &row : _state->rows) _state->painter.draw(row.strip, _state->buttons);
}
} // namespace HackerElite
