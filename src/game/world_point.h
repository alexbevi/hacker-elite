// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
namespace HackerElite {
struct WorldPoint {
    int x, y;
    bool operator==(const WorldPoint &) const = default;
};
}
