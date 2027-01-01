// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/filtered_list.h"
#include "game/game_session.h"

namespace HackerElite {
using LinkRequest = FilteredList::Selection;
namespace LinkSource {
inline constexpr std::string_view saved = "gateway.links", company = "links.list", directory = "internic.directory";
std::unique_ptr<FilteredList> prepare(SDL_Renderer &renderer, const Theme &theme, const IcuData &data,
    const ContentSet &content, std::string locale, const FontSet &fonts, ButtonManager &buttons, MessageBox &messages,
    GameSession &session, const SessionState &initial, const Resources &resources, int height, bool localized = false,
    ScriptCancellation cancellation = {}, std::string_view operation = saved, const ContentSet *views = nullptr,
    const FilteredList *previous = nullptr, std::shared_ptr<const ContentSet> retained = {});
}
}
