// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "scripts/program.h"
#include <string>
#include <string_view>

namespace HackerElite {

class ContentSet;

std::string statelessEventTarget(std::string_view owner, std::string_view name);
void validateStatelessEventHandler(const ContentSet &content, std::string_view target);
void validateStatelessEventPayload(const ContentSet &content, std::string_view target, const std::string &payload,
                                   ScriptCancellation cancellation);

}
