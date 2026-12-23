// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "engine/pack.h"
#include "engine/view.h"

namespace HackerElite::Engine {
struct Rectangle {
    int x, y, w, h, rgb;
};
struct Frame {
    std::vector<Rectangle> rectangles;
};
struct Application {
    World world;
    std::string screen;
    Frame frame;
    std::optional<std::uint64_t> wake;
    bool closing = false;
};

Application open(const Pack &pack, World world, std::uint64_t ticks);
Application prepare(const Pack &pack, const Application &current, const Input &input, std::uint64_t ticks);
}
