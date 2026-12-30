// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "engine/pack.h"
#include "engine/view.h"
#include "ui/text_paragraph.h"
#include <memory>
#include <variant>

namespace HackerElite::Engine {
struct CanvasRect {
    int x, y, w, h;
};
struct Rectangle {
    CanvasRect bounds;
    int rgb;
};
struct ImageDraw {
    CanvasRect bounds;
    std::string id;
};
struct TextDraw {
    CanvasRect bounds;
    std::string font;
    int x, baseline, rgb;
    ShapedParagraphRun run;
};
struct HitRegion {
    std::string id;
    CanvasRect bounds;
};
struct Frame {
    static constexpr std::size_t maxHitRegions = 128;
    std::vector<std::variant<Rectangle, ImageDraw, TextDraw>> draws;
    std::vector<HitRegion> regions;
};
struct Application {
    World world;
    std::string screen;
    std::shared_ptr<const Frame> frame;
    std::optional<std::uint64_t> wake;
    bool closing = false;
    bool pointerEvents = false;
};

Application open(const Pack &pack, World world, std::uint64_t ticks);
Application prepare(const Pack &pack, const Application &current, const Input &input, std::uint64_t ticks);
}
