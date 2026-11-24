// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/hud_cpu.h"
#include "math/extended_float.h"
#include "ui/button_background.h"
#include <algorithm>
#include <iterator>
#include <utility>

namespace HackerElite {
namespace {
constexpr std::array ids{"svb_mask", "svb_titlebar", "svb_scalebar"};
constexpr std::array bounds{SDL_Rect{332, 11, 106, 11}, SDL_Rect{335, 0, 100, 12}, SDL_Rect{335, 15, 100, 5}};
constexpr std::array rowIds{"svb_priority_mask ", "svb_priority ", "svb_decrease ", "svb_increase "};
constexpr std::uint32_t resizeDuration = 500;
void check(bool ok) {
    if (!ok)
        throw std::runtime_error(SDL_GetError());
}
} // namespace
HudCpu::HudCpu(const IcuData &data, const CatalogSet &catalogs, std::string_view locale, const FontSet &fonts,
               ButtonManager &buttons, bool force)
    : _data(&data), _catalogs(&catalogs), _fonts(&fonts), _buttons(&buttons), _locale(locale), _localized(force || locale != "en") {
    for (const auto id : ids)
        if (buttons.get(id))
            throw std::runtime_error("CPU controls are already registered");
    const std::array keys{"org.hackerelite.base:hud.cpu.title", "org.hackerelite.base:hud.cpu.scale"};
    for (unsigned i = 0; i < _labels.size(); ++i) {
        const auto selection = catalogs.lookup(locale, keys[i]);
        auto &label = _labels[i];
        label.bounds = bounds[i + 1];
        label.text = selection.message.text;
        if (label.text.find_first_of("\r\n\v\f") != std::string::npos)
            throw std::runtime_error("CPU captions must be single lines");
        const bool legacy = !force && locale == "en" && selection.provider == "org.hackerelite.base" &&
                            selection.message.locale == "en" &&
                            std::all_of(label.text.begin(), label.text.end(), [](unsigned char c) { return c < 128; });
        if (legacy)
            fonts.get(FontRole::Small).layoutLegacy(label.text);
        else {
            label.shaped = prepareTextLine(data, label.text, selection.message.locale, "hud.cpu", fonts, label.bounds,
                                           FontRole::Small);
            if (label.shaped->lines.size() != 1)
                throw std::runtime_error("CPU captions must be single lines");
        }
    }
    try {
        for (unsigned i = 0; i < ids.size(); ++i) {
            auto control = buttons.add(ids[i], bounds[i]);
            _controls[i] = control;
            if (i)
                control->caption = _labels[i - 1].text;
            for (auto action : {PointerAction::Move, PointerAction::Down, PointerAction::Up})
                control->on(action, {});
        }
    } catch (...) {
        cancel();
        throw;
    }
}
HudCpu::~HudCpu() { cancel(); }
void HudCpu::cancel() {
    _cancelled = true;
    _taskRequest.reset();
    for (const auto &row : _rows)
        for (const auto &control : row.controls)
            _buttons->remove(control);
    _rows.clear();
    for (const auto &control : _controls)
        _buttons->remove(control);
}
void HudCpu::Row::advance(std::uint32_t now) {
    const auto elapsed = now - resizeStarted;
    if (elapsed >= resizeDuration) {
        startWidth = targetWidth;
        controls[1]->bounds.w = targetWidth;
        return;
    }
    const float rate = static_cast<float>(targetWidth - startWidth) / resizeDuration;
    controls[1]->bounds.w = startWidth + static_cast<int>(static_cast<double>(rate) * elapsed);
}
void HudCpu::synchronize(std::span<const TaskRecord> tasks, std::uint32_t now) {
    if (_cancelled)
        return;
    std::size_t retained = 0;
    while (retained < _rows.size() && retained < tasks.size() && _rows[retained].task == tasks[retained].handle)
        ++retained;
    if (retained != _rows.size() || retained != tasks.size()) {
        std::vector<std::shared_ptr<Button>> removed;
        for (std::size_t i = retained; i < _rows.size(); ++i)
            removed.insert(removed.end(), _rows[i].controls.begin(), _rows[i].controls.end());
        std::vector<Row> added;
        added.reserve(tasks.size() - retained);
        _rows.reserve(tasks.size());
        ButtonManager::Replacement replacement(*_buttons, removed);
        for (std::size_t i = retained; i < tasks.size(); ++i) {
            const auto &task = tasks[i];
            const int y = 23 + static_cast<int>(i) * 15;
            std::string caption = task.title, language = _locale;
            bool shaped = _localized;
            const std::string_view taskKey =
                task.title == "File_Copier"        ? "org.hackerelite.base:file-copier.ui.task.title"
                : task.title == "Password_Breaker" ? "org.hackerelite.base:password-breaker.ui.task.title"
                : task.title == "Trace_Tracker"    ? "org.hackerelite.base:trace-tracker.ui.task.title"
                : task.title == "Revelation"      ? "org.hackerelite.base:revelation-release.ui.task.title"
                : task.title == "Faith"           ? "org.hackerelite.base:faith.ui.title"
                : task.title == "Tutorial"         ? "org.hackerelite.base:tutorial.ui.task.title"
                                                   : "";
            if (!taskKey.empty()) {
                const auto selected = _catalogs->lookup(_locale, taskKey);
                caption = selected.message.text;
                if (caption.find_first_of("\r\n\v\f") != std::string::npos)
                    throw std::runtime_error("CPU task captions must be single lines");
                language = selected.message.locale;
                shaped = shaped || selected.provider != "org.hackerelite.base" || language != "en" ||
                         std::ranges::any_of(caption, [](unsigned char c) { return c >= 128; });
            }
            Row row{task.handle, {{335, y, 100, 10}, std::move(caption), {}}, {}};
            if (shaped)
                row.title.shaped = prepareTextLine(*_data, row.title.text, language, "hud.cpu.task", *_fonts,
                                                   row.title.bounds, FontRole::Small);
            else _fonts->get(FontRole::Small).layoutLegacy(row.title.text);
            const std::array boxes{row.title.bounds, SDL_Rect{335, y, 0, 10}, SDL_Rect{324, y, 10, 10},
                                   SDL_Rect{436, y, 10, 10}};
            for (std::size_t j = 0; j < boxes.size(); ++j) {
                auto id = rowIds[j] + std::to_string(i);
                if (_buttons->get(id))
                    throw std::runtime_error("CPU row control is already registered");
                row.controls[j] = _buttons->add(std::move(id), boxes[j]);
            }
            for (auto action : {PointerAction::Move, PointerAction::Down, PointerAction::Up})
                row.controls[0]->on(action, {});
            row.controls[1]->caption = row.title.text;
            row.controls[2]->caption = "<";
            row.controls[3]->caption = ">";
            constexpr std::array actions{TaskRequest::Action::Show, TaskRequest::Action::DecreasePriority,
                                         TaskRequest::Action::IncreasePriority};
            for (std::size_t j = 1; j < row.controls.size(); ++j)
                row.controls[j]->on(PointerAction::Up, [this, handle = row.task, action = actions[j - 1]](Button &) {
                    _taskRequest = TaskRequest{handle, action};
                });
            added.push_back(std::move(row));
        }
        replacement.commit(ButtonManager::Replacement::Interaction::Retain);
        _rows.resize(retained);
        _rows.insert(_rows.end(), std::make_move_iterator(added.begin()), std::make_move_iterator(added.end()));
    }
    for (std::size_t i = 0; i < tasks.size(); ++i) {
        auto &row = _rows[i];
        row.advance(now);
        const int target = (ExtendedFloat::fromDouble(tasks[i].cpu.priority) * ExtendedFloat::fromInteger(100)).truncate();
        if (target != row.targetWidth) {
            row.startWidth = row.controls[1]->bounds.w;
            row.targetWidth = target;
            row.resizeStarted = now;
        }
    }
}
std::optional<HudCpu::TaskRequest> HudCpu::takeTaskRequest() {
    return std::exchange(_taskRequest, {});
}
bool HudCpu::animating() const {
    return std::ranges::any_of(_rows, [](const auto &row) { return row.controls[1]->bounds.w != row.targetWidth; });
}
HudCpuView::HudCpuView(SDL_Renderer &renderer, const FontSet &fonts)
    : _renderer(&renderer), _fonts(&fonts), _legacy(renderer, fonts.get(FontRole::Small)),
      _shaped(renderer, fonts.cascade(FontRole::Small)),
      _scale(renderer, makeButtonBackground(100, 5, {0, 0, .7f}, {0, 0, .4f})),
      _arrows{{{renderer, makeButtonBackground(10, 10, {0, 0, .7f}, {0, 0, .4f})},
               {renderer, makeButtonBackground(10, 10, {.5f, .5f, 1}, {.2f, .2f, .9f})},
               {renderer, makeButtonBackground(10, 10, {.7f, .7f, 1}, {.5f, .5f, 1})}}} {}
void HudCpuView::draw(const HudCpu &cpu) {
    if (cpu._fonts != _fonts)
        throw std::invalid_argument("CPU view requires its presentation's fonts");
    if (cpu._cancelled)
        return;
    const bool clipped = SDL_RenderClipEnabled(_renderer);
    SDL_Rect previous{};
    check(SDL_GetRenderClipRect(_renderer, &previous));
    struct Clip {
        SDL_Renderer *renderer;
        bool enabled;
        SDL_Rect bounds;
        ~Clip() { SDL_SetRenderClipRect(renderer, enabled ? &bounds : nullptr); }
    } restore{_renderer, clipped, previous};
    for (unsigned i = 0; i < cpu._labels.size(); ++i) {
        if (!cpu._buttons->contains(cpu._controls[i + 1]))
            continue;
        const auto &label = cpu._labels[i];
        const int baseline = label.bounds.y + 1 + label.bounds.h / 2;
        check(SDL_SetRenderClipRect(_renderer, nullptr));
        if (i)
            _scale.draw(label.bounds.x, label.bounds.y, ImageDrawMode::Opaque);
        if (!label.shaped)
            _legacy.drawLegacy(label.text, label.bounds.x + 2, baseline, {255, 255, 255});
        else {
            const auto &box = *label.shaped;
            const SDL_Rect clip{label.bounds.x, baseline - box.above, label.bounds.w, box.above + box.below};
            check(SDL_SetRenderClipRect(_renderer, &clip));
            const auto &line = box.lines.front();
            const int x = line.rightToLeft ? label.bounds.x + label.bounds.w - 2 - line.right : label.bounds.x + 2;
            _shaped.drawShaped(line.shaped.runs, x, baseline, {255, 255, 255});
        }
    }
    if (cpu._rows.empty())
        return;
    SDL_BlendMode blend;
    float red, green, blue, alpha;
    check(SDL_GetRenderDrawBlendMode(_renderer, &blend));
    check(SDL_GetRenderDrawColorFloat(_renderer, &red, &green, &blue, &alpha));
    struct RestoreDraw {
        SDL_Renderer *renderer;
        SDL_BlendMode blend;
        float red, green, blue, alpha;
        ~RestoreDraw() {
            SDL_SetRenderDrawBlendMode(renderer, blend);
            SDL_SetRenderDrawColorFloat(renderer, red, green, blue, alpha);
        }
    } restoreDraw{_renderer, blend, red, green, blue, alpha};
    check(SDL_SetRenderClipRect(_renderer, nullptr));
    check(SDL_SetRenderDrawBlendMode(_renderer, SDL_BLENDMODE_BLEND));
    for (const auto &row : cpu._rows) {
        const auto &bar = row.controls[1];
        if (!cpu._buttons->contains(bar))
            continue;
        const auto &b = bar->bounds;
        if (b.w) {
            float intensity = b.w / 50.f;
            if (cpu._buttons->state(bar) == ButtonState::Highlighted)
                intensity *= 2;
            check(SDL_SetRenderDrawColorFloat(_renderer, 0, std::clamp(2 - intensity, 0.f, 1.f),
                                             std::min(intensity, 1.f), .6f));
            const SDL_FRect rect{float(b.x), float(b.y), float(b.w), float(b.h)};
            check(SDL_RenderFillRect(_renderer, &rect));
        }
        const int x = b.x + 5, baseline = b.y + 7;
        if (row.title.shaped) {
            const auto &line = row.title.shaped->lines.front();
            _shaped.drawShaped(line.shaped.runs, x - line.left, baseline, {255, 255, 255});
        } else
            _legacy.drawLegacy(row.title.text, x, baseline, {255, 255, 255});
        for (std::size_t j = 2; j < row.controls.size(); ++j) {
            const auto &arrow = row.controls[j];
            if (!cpu._buttons->contains(arrow))
                continue;
            const auto &a = arrow->bounds;
            _arrows[static_cast<std::size_t>(cpu._buttons->state(arrow))].draw(a.x, a.y, ImageDrawMode::Blend,
                                                                            {255, 255, 255}, 153);
            _legacy.drawLegacy(arrow->caption, a.x + 2, a.y + 6, {255, 255, 255}, 204);
        }
    }
}
} // namespace HackerElite
