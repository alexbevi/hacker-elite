// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/timed_remote_form.h"
#include "game/voice_analyser.h"
#include "game/world_authentication.h"

namespace HackerElite::PhonePresentation {
inline constexpr std::string_view snapshot = "voice-phone";
TimedRemoteForm::Inputs inputs(const VoicePhoneFacts &facts, std::uint32_t seed);
std::optional<VoicePhoneObservation> observe(const TimedRemoteForm *form);
} // namespace HackerElite::PhonePresentation
