// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/session_state.h"
#include "game/session_random.h"
#include "resources/image.h"
#include "scripts/program.h"
namespace HackerElite {
class Resources;
void validateSessionInitializer(const ContentSet &content);
// Fill only missing identities on initializer-owned messages through the selected
// data provider. Known senders and all other world state remain unchanged.
SessionState prepareMessageSenders(const ContentSet &content, const SessionState &state,
                                   ScriptCancellation cancellation = {});
// Caller retains this generator/candidate across later persistence retries.
SessionRandom acquireSessionRandom();
Image loadSessionMask(const Resources &resources, bool defcon);
// Returned state is complete and checked. Inputs, live owners and files stay unchanged.
SessionState createSession(const ContentSet &content, const OnboardingProfile &profile,
                          const Image &mask, SessionRandom random, ScriptCancellation cancellation = {});
}
