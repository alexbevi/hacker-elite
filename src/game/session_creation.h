// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/session_state.h"
#include "game/session_random.h"
#include "resources/image.h"
#include "resources/resources.h"
#include "scripts/program.h"
#include <optional>
#include <utility>
namespace HackerElite {
void validateSessionInitializer(const ContentSet &content);
// Query raw computer data by its initializer-owned, static name reference.
// Empty means unknown. Catalog text never supplies the returned identity.
std::string queryComputerName(const ContentSet &content, const SessionText &name,
                              ScriptCancellation cancellation = {});
// Read canonical sender data for an initializer-owned message without hosts.
// Empty means unknown; callers validate the returned fact before publication.
std::string queryMessageSender(const ContentSet &content, const SessionMessage &message,
                               ScriptCancellation cancellation = {});
// Fill only missing identities on initializer-owned messages through the selected
// data provider. Known senders and all other world state remain unchanged.
SessionState prepareMessageSenders(const ContentSet &content, const SessionState &state,
                                   ScriptCancellation cancellation = {});
// Caller retains this generator/candidate across later persistence retries.
SessionRandom acquireSessionRandom();
Image loadSessionMask(const ContentSet &content, const Resources &resources, bool defcon,
                      ScriptCancellation cancellation = {});
Image loadSessionMask(const ContentSet &content, const Resources::Reader &resources, bool defcon,
                      ScriptCancellation cancellation = {});
enum class SessionCreationFacts { Starter, PendingWorld };
// PendingWorld leaves Contact facts for opening, after canonical criminal records.
// Inputs, live owners and files stay unchanged; both candidates are checked.
SessionState createSession(const ContentSet &content, const OnboardingProfile &profile,
                          const Image &mask, SessionRandom random, ScriptCancellation cancellation = {},
                          SessionCreationFacts facts = SessionCreationFacts::Starter);

struct NewSessionCandidate {
    NewSessionCandidate(SessionState initial, std::optional<std::int32_t> openingRank = {})
        : state(std::move(initial)), openingRank(openingRank) {}
    SessionState state;
    std::optional<std::int32_t> openingRank;
};
bool supportsOpeningBeforeGatewaySelection(const ContentSet &content);
NewSessionCandidate createOpeningSession(const ContentSet &content, const OnboardingProfile &profile,
                                         const Image &mask, SessionRandom random, ScriptCancellation cancellation);
SessionState prepareOpeningDelivery(const ContentSet &content, const SessionState &state,
                                    ScriptCancellation cancellation);
}
