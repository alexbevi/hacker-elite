// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/meter_strip.h"
#include "math/extended_float.h"
#include "ui/button_background.h"
#include <algorithm>

namespace HackerElite {
namespace {
void check(bool ok) {
    if (!ok) throw std::runtime_error(SDL_GetError());
}
int allocationWidth(double fraction, int width) {
    return (ExtendedFloat::fromDouble(fraction) * ExtendedFloat::fromInteger(width)).truncate();
}
ImageTexture gradientTexture(SDL_Renderer &renderer, const MeterPainter::Gradient &gradient) {
    return ImageTexture(renderer, makeButtonBackground(gradient.width, gradient.height, gradient.first, gradient.second));
}
} // namespace

void MeterStrip::settle(double fraction) {
    if (!meter) return;
    start = target = allocationWidth(fraction, width);
    parts[*meter].button->bounds.w = target;
}

double MeterStrip::displayedFraction() const {
    return meter ? double(parts[*meter].button->bounds.w) / width : 0.0;
}

void MeterStrip::update(double fraction, std::uint32_t now) {
    if (!meter) return;
    auto &current = parts[*meter].button->bounds.w;
    const auto elapsed = now - started;
    if (elapsed >= duration) {
        current = target;
        start = target;
    } else {
        const float rate = static_cast<float>(target - start) / duration;
        current = start + static_cast<int>(static_cast<double>(rate) * elapsed);
    }
    const int next = allocationWidth(fraction, width);
    if (target != next) {
        start = current;
        target = next;
        started = now;
    }
}

bool MeterStrip::animating() const {
    return meter && parts[*meter].button->bounds.w != target;
}

MeterPainter::MeterPainter(SDL_Renderer &renderer, const FontSet &fonts, const Palette &palette)
    : _renderer(renderer), _legacy(renderer, fonts.get(FontRole::Small)), _shaped(renderer, fonts.cascade(FontRole::Small)),
      _scale(gradientTexture(renderer, palette.scale)),
      _arrows{gradientTexture(renderer, palette.arrows[0]), gradientTexture(renderer, palette.arrows[1]),
              gradientTexture(renderer, palette.arrows[2])} {}

void MeterPainter::draw(const MeterStrip &strip, const ButtonManager &buttons) {
    using enum MeterStrip::Kind;
    for (const auto &part : strip.parts) {
        const auto &control = part.button;
        if (part.kind == Mask || !buttons.contains(control)) continue;
        const auto &b = control->bounds;
        check(SDL_SetRenderClipRect(&_renderer, nullptr));
        if (part.kind == Arrow) {
            const auto &texture = _arrows[static_cast<std::size_t>(buttons.state(control))];
            texture.draw(b.x, b.y, b.w, b.h, ImageDrawMode::Blend, {255, 255, 255}, 153);
            _legacy.drawLegacy(control->caption, b.x + 2, b.y + 1 + b.h / 2, {255, 255, 255}, 204);
            continue;
        }
        if (part.kind == Scale) _scale.draw(b.x, b.y, b.w, b.h, ImageDrawMode::Opaque);
        if (part.kind == Meter && b.w) {
            float intensity = 2.f * b.w / strip.width;
            if (buttons.state(control) == ButtonState::Highlighted) intensity *= 2;
            check(SDL_SetRenderDrawBlendMode(&_renderer, SDL_BLENDMODE_BLEND));
            check(SDL_SetRenderDrawColorFloat(&_renderer, 0, std::clamp(2 - intensity, 0.f, 1.f),
                                             std::min(intensity, 1.f), .6f));
            const SDL_FRect rect{float(b.x), float(b.y), float(b.w), float(b.h)};
            check(SDL_RenderFillRect(&_renderer, &rect));
        }
        const bool bar = part.kind == Meter;
        const int baseline = b.y + b.h / 2 + (bar ? 2 : 1);
        int x = b.x + (bar ? 5 : 2);
        if (!part.shaped) {
            _legacy.drawLegacy(control->caption, x, baseline, {255, 255, 255});
            continue;
        }
        const auto &box = *part.shaped;
        const auto &line = box.lines.front();
        if (bar) {
            x -= line.left;
        } else {
            const SDL_Rect clip{b.x, baseline - box.above, b.w, box.above + box.below};
            check(SDL_SetRenderClipRect(&_renderer, &clip));
            if (line.rightToLeft) x = b.x + b.w - 2 - line.right;
        }
        _shaped.drawShaped(line.shaped.runs, x, baseline, {255, 255, 255});
    }
}
} // namespace HackerElite
