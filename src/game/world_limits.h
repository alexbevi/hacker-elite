// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstddef>

namespace HackerElite {
// Normal population plus per-employer delivery servers exceeds 256. This is
// the standalone storage/publication bound, not a native gameplay limit.
inline constexpr std::size_t maxWorldHosts = 512;
inline constexpr int worldMapWidth = 594;
inline constexpr int worldMapHeight = 315;
}
