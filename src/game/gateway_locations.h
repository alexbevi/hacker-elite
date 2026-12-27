// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "scripts/program.h"
#include "game/world_point.h"
#include <array>
namespace HackerElite {
class ContentSet;
WorldPoint resolveOpeningLocalhost(const ContentSet &content, bool defcon,
                                  ScriptCancellation cancellation = {});
std::array<WorldPoint, 8> resolveGatewayLocations(const ContentSet &content, bool defcon,
                                               ScriptCancellation cancellation = {});
}
