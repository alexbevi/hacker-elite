// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/obituary_screen.h"
#include "game/session_text.h"

namespace HackerElite {
namespace {
ViewForm::Model report(const CatalogLoginData &shared, const SessionObituary &saved, std::uint32_t now) {
    ViewForm::Model model{"report", "", {saved.handle}, {}, now};
    model.requireControls = true;
    model.localNavigation = true;
    model.numbers = {{"money", saved.money}, {"uplink", saved.uplink}, {"neuromancer", saved.neuromancer},
                     {"special_missions", saved.specialMissions}, {"high_security", saved.highSecurityHacks},
                     {"systems", saved.systemsDestroyed}, {"lives", saved.livesRuined}, {"score", saved.score}};
    model.text = [reason = saved.reason, locale = shared.locale](const ContentSet &content, std::string_view field) {
        if (field != "reason") throw std::runtime_error("Unknown report text");
        return formatSessionTextSelection(content, locale, reason);
    };
    return model;
}
} // namespace

ObituaryScreen::ObituaryScreen(SDL_Renderer &renderer, const CatalogLoginData &shared, const SessionObituary &obituary,
                               std::uint32_t now)
    : FormScreen(renderer, shared, *shared.content, report(shared, obituary, now),
                 shared.assets->theme.color("Background").rgb()),
      _quicksaves(renderer, shared, buttons, messages, QuicksaveBar::Placement::Recovery) {
    for (const auto &control : registrations())
        if (control->id().starts_with("recovery_quicksave "))
            throw std::runtime_error("Reserved recovery control");
}
} // namespace HackerElite
