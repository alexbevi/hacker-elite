// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/terminal_screen.h"
#include "game/session_text.h"

namespace HackerElite {
namespace {
ViewForm::Model page(std::string operation, std::uint32_t now) {
    ViewForm::Model model{std::move(operation), "", {}, {}, now};
    model.requireControls = true;
    model.localNavigation = true;
    model.reservedPrefix = "recovery_quicksave ";
    return model;
}

void bindReason(ViewForm::Model &model, const CatalogLoginData &shared, const SessionText &saved) {
    model.text = [reason = saved, locale = shared.locale](const ContentSet &content, std::string_view field) {
        if (field != "reason") throw std::runtime_error("Unknown terminal text");
        return formatSessionTextSelection(content, locale, reason);
    };
}

} // namespace

ViewForm::Model TerminalScreen::report(const CatalogLoginData &shared, const SessionObituary &saved, std::uint32_t now) {
    auto model = page("report", now);
    model.extra = {saved.handle};
    model.numbers = {{"money", saved.money}, {"uplink", saved.uplink}, {"neuromancer", saved.neuromancer},
                     {"special_missions", saved.specialMissions}, {"high_security", saved.highSecurityHacks},
                     {"systems", saved.systemsDestroyed}, {"lives", saved.livesRuined}, {"score", saved.score}};
    bindReason(model, shared, saved.reason);
    return model;
}

ViewForm::Model TerminalScreen::ending(const CatalogLoginData &shared, const SessionText &reason, bool released,
                                      std::uint32_t now) {
    auto model = page("ending", now);
    model.timed = true;
    model.extra = {reason.behavior, reason.key, released};
    bindReason(model, shared, reason);
    return model;
}

ViewForm::Model TerminalScreen::gatewayLoss(std::uint32_t now) {
    auto model = page("gateway.loss", now);
    model.timed = true;
    return model;
}

TerminalScreen::TerminalScreen(SDL_Renderer &renderer, const CatalogLoginData &shared, ViewForm::Model model)
    : FormScreen(renderer, shared, *shared.content, std::move(model), shared.assets->theme.color("Background").rgb()),
      _quicksaves(renderer, shared, buttons, messages, QuicksaveBar::Placement::Recovery) {}

void TerminalScreen::reload(const ContentSet &content, std::uint32_t now) {
    _quicksaves.reload(content, now, [&] { FormScreen::reload(content, now); });
}
} // namespace HackerElite
