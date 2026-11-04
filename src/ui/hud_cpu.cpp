// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/hud_cpu.h"
#include "ui/button_background.h"
#include <algorithm>

namespace HackerElite {
namespace {
constexpr std::array ids{"svb_mask", "svb_titlebar", "svb_scalebar"};
constexpr std::array bounds{SDL_Rect{332, 11, 106, 11}, SDL_Rect{335, 0, 100, 12}, SDL_Rect{335, 15, 100, 5}};
void check(bool ok) {
    if (!ok)
        throw std::runtime_error(SDL_GetError());
}
} // namespace
HudCpu::HudCpu(const IcuData &data, const CatalogSet &catalogs, std::string_view locale, const FontSet &fonts,
               ButtonManager &buttons, bool force)
    : _fonts(&fonts), _buttons(&buttons) {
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
    for (const auto &control : _controls)
        _buttons->remove(control);
}
HudCpuView::HudCpuView(SDL_Renderer &renderer, const FontSet &fonts)
    : _renderer(&renderer), _fonts(&fonts), _legacy(renderer, fonts.get(FontRole::Small)),
      _shaped(renderer, fonts.cascade(FontRole::Small)),
      _scale(renderer, makeButtonBackground(100, 5, {0, 0, .7f}, {0, 0, .4f})) {}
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
}
} // namespace HackerElite
