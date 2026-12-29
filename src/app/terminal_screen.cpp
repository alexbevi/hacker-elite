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

ViewForm::Model TerminalScreen::liveEnding(const CatalogLoginData &shared, std::string operation,
                                          const SessionText *reason, bool released, std::uint32_t now) {
    auto model = page(std::move(operation), now);
    model.timed = true;
    if (reason) {
        model.extra = {reason->behavior, reason->key, released};
        bindReason(model, shared, *reason);
    }
    return model;
}

TerminalScreen::TerminalScreen(SDL_Renderer &renderer, const CatalogLoginData &shared, Kind kind, ViewForm::Model model)
    : FormScreen(renderer, shared, *shared.content, std::move(model), shared.assets->theme.color("Background").rgb()),
      _kind(kind),
      _quicksaves(renderer, shared, buttons, messages, QuicksaveBar::Placement::Recovery) {}

bool TerminalScreen::showLiveRecovery(const ContentSet &content, std::string_view operation, bool eligible) {
    const std::array<ScriptValue, 2> facts{std::string(operation), std::string(eligible ? "eligible" : "unavailable")};
    const auto controls = content.invokeView("hacker-elite:live-ending-recovery", "handle", facts, {});
    if (controls == "hide") return false;
    if (controls == "show" && eligible) return true;
    throw std::runtime_error("Invalid live ending recovery controls");
}

void TerminalScreen::setLiveRecoverySlots(QuicksaveSlots slots, bool show) {
    _liveRecoverySlots = std::move(slots);
    if (show) _quicksaves.setSlots(*_liveRecoverySlots);
}

void TerminalScreen::reload(const ContentSet &content, std::uint32_t now) {
    const auto reloadForm = [&] { FormScreen::reload(content, now); };
    if (_kind == Kind::SavedReport) {
        _quicksaves.reload(content, now, reloadForm);
        return;
    }
    const bool show = showLiveRecovery(content, form.operation(), _liveRecoverySlots.has_value());
    _quicksaves.reloadWithSlots(content, now, show ? &*_liveRecoverySlots : nullptr, reloadForm);
}
} // namespace HackerElite
