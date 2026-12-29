// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/phone_presentation.h"
#include "game/session_random.h"
#include <algorithm>
#include <array>

namespace HackerElite::PhonePresentation {
namespace {
enum class Phase { Ringing, Connecting, Speaking, HungUp, Complete };

Phase phonePhase(std::string_view tag) {
    constexpr std::array<std::string_view, 5> phases{"ringing", "connecting", "speaking", "hung-up", "complete"};
    const auto phase = std::ranges::find(phases, tag);
    if (phase == phases.end()) throw std::runtime_error("Invalid phone cue phase");
    return static_cast<Phase>(phase - phases.begin());
}

bool follows(Phase previous, Phase phase, bool answered) {
    switch (previous) {
    case Phase::Ringing: return phase == Phase::Ringing || phase == (answered ? Phase::Connecting : Phase::HungUp);
    case Phase::Connecting: return phase == Phase::Speaking;
    case Phase::Speaking: return phase == Phase::Speaking || phase == Phase::HungUp;
    case Phase::HungUp: return phase == Phase::Complete;
    case Phase::Complete: return false;
    }
    return false;
}

void validate(std::span<const CaptionCues::Step> steps, bool answered) {
    if (phonePhase(steps.front().tag) != Phase::Ringing)
        throw std::runtime_error("Phone must start with a ringing cue");
    auto previous = Phase::Ringing;
    for (const auto &step : steps.subspan(1)) {
        const auto phase = phonePhase(step.tag);
        if (!step.sound || !follows(previous, phase, answered) || (phase == Phase::Complete) != (step.delay == 0))
            throw std::runtime_error("Invalid phone sequence");
        previous = phase;
    }
}
} // namespace

TimedRemoteForm::Inputs inputs(const VoicePhoneFacts &facts, std::uint32_t seed) {
    SessionRandom random(seed);
    const auto rings = random.draw(0, 2);
    const auto speech = random.draw(0, 1);
    return {std::string(snapshot), {facts.name}, {facts.answered, std::int64_t(facts.voice), rings, speech},
            [answered = facts.answered](auto steps) { validate(steps, answered); }};
}

std::optional<VoicePhoneObservation> observe(const TimedRemoteForm *form) {
    if (!form || form->snapshot() != snapshot || !form->current()) return {};
    using Stage = VoicePhoneObservation::Stage;
    auto stage = Stage::Other;
    switch (phonePhase(form->tag())) {
    case Phase::Speaking: stage = Stage::Speaking; break;
    case Phase::HungUp:
    case Phase::Complete: stage = Stage::HungUp; break;
    default: break;
    }
    return VoicePhoneObservation{std::string(form->address()), stage};
}
} // namespace HackerElite::PhonePresentation
