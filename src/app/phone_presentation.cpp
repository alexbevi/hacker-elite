// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/phone_presentation.h"
#include "game/session_random.h"
#include <array>

namespace HackerElite::PhonePresentation {
TimedRemoteForm::Inputs inputs(const VoicePhoneFacts &facts, std::uint32_t seed) {
    static constexpr std::array<std::string_view, 3> observations{"other", "speaking", "hung-up"};
    SessionRandom random(seed);
    const auto rings = random.draw(0, 2);
    const auto speech = random.draw(0, 1);
    return {std::string(snapshot), {facts.name}, {facts.answered, std::int64_t(facts.voice), rings, speech},
            CaptionCues::PhasePolicy{"hacker-elite:remote-phone-phases", {facts.answered}, observations}};
}

std::optional<VoicePhoneObservation> observe(const TimedRemoteForm *form) {
    if (!form || form->snapshot() != snapshot || !form->current()) return {};
    using Stage = VoicePhoneObservation::Stage;
    auto stage = Stage::Other;
    const auto observation = form->cueObservation();
    if (observation == "speaking") stage = Stage::Speaking;
    if (observation == "hung-up") stage = Stage::HungUp;
    return VoicePhoneObservation{std::string(form->address()), stage};
}
} // namespace HackerElite::PhonePresentation
