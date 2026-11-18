// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/actor_history.h"
#include "game/session_creation.h"
#include "game/session_record.h"
#include "profiles/onboarding_identity.h"
#include "debug/log.h"
#include "financial_world_fixture.h"
#include "actor_world_fixture.h"
#include <array>
#include <iostream>

namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
void require(bool value, const char *why) { if (!value) throw std::runtime_error(why); }
template<class F> void rejects(F operation, std::optional<ScriptFailure> reason = {}) {
    try { operation(); }
    catch (const ScriptError &error) {
        require(!reason || error.reason == *reason, "Preservation failure lost its category");
        require(std::string_view(error.what()).find("history-private-marker") == std::string_view::npos,
                "Preservation failure exposed private Lua text");
        return;
    } catch (const std::exception &error) {
        require(!reason, "Preservation failure lost its typed error");
        require(std::string_view(error.what()).find("history-private-marker") == std::string_view::npos,
                "Preservation failure exposed private Lua text");
        return;
    }
    throw std::runtime_error("Expected actor history rejection");
}
SessionState prepare(const ContentSet &content, SessionState state) {
    ActorHistoryPreparation preparation(content, std::move(state));
    preparation.prepareRatings();
    preparation.prepareConnections();
    preparation.prepareIncomingMail();
    return preparation.takeState();
}
void checkFilled(const SessionState &before, const SessionState &after) {
    for (const auto &actor : before.actorWorld->order) {
        if (std::holds_alternative<PlayerActor>(actor)) continue;
        const auto oldFacts = before.actorFacts(actor), facts = after.actorFacts(actor);
        require(facts->ratings.uplinkScore == 1 && facts->ratings.neuromancerScore == 1 &&
                    facts->ratings.neuromancer == 1 &&
                    facts->ratings.uplink == oldFacts->ratings.uplink.value_or(1) &&
                    facts->ratings.credit == oldFacts->ratings.credit.value_or(1),
                "Per-actor preparation reused policy globals or replaced known fields");
        const auto &incoming = *after.findIncomingMail(actor);
        require(incoming == SessionIncomingMail{}, "Per-actor inbox preparation shared VM globals");
        const auto connection = std::holds_alternative<PersonActor>(actor)
            ? after.findPerson(std::get<PersonActor>(actor).person)->connection
            : after.actorWorld->mailboxes.front().connection;
        require(connection == SessionActorConnection{1, 1, {std::string(*oldFacts->localHost)}},
                "Per-actor connection preparation lost fresh globals or scoped host observations");
    }
    auto projected = after;
    for (const auto &person : before.population->people) {
        auto &value = *projected.findPerson(person.id);
        value.ratings = person.ratings;
        value.connection = person.connection;
        value.incomingMail = person.incomingMail;
    }
    projected.actorWorld->mailboxes = before.actorWorld->mailboxes;
    require(projected.sameWorld(before) && after.generation == before.generation,
            "Actor history preparation changed another world domain or generation");
}
void run(const fs::path &data, const fs::path &base, const fs::path &root) {
    const IcuData icu(data);
    const auto content = ContentSet::load({base}, &icu);
    const auto selected = [&](std::string_view name) { return ContentSet::load({base, root / name}, &icu); };
    OnboardingProfile profile{{"Agent", "synthetic"}, {3, true}, OnboardingProfile::Stage::GatewayConnected,
                              captureOnboardingIdentity(content)};
    auto state = createSession(content, profile, {594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)},
                               SessionRandom(12345));
    Test::addFinancialWorld(state);
    Test::addActorWorld(state);
    state.population->people[0].agent = SessionAgentFacts{"Captured handle"};
    state.population->people[0].ratings.uplink = 4;
    state.generation = 1;
    const auto original = encodeSessionRecord(state, content);
    require(prepare(content, state).sameWorld(state), "Default preservation invented old history");
    require(prepare(selected("keep"), state).sameWorld(state), "Selected preservation invoked per-actor preparation");
    const auto legacy = prepare(selected("legacy"), state);
    checkFilled(state, legacy);
    checkFilled(state, prepare(selected("per-actor"), state));
    rejects([&] { (void)selected("policy-signature"); });
    for (const auto &[name, reason] : std::array{
        std::pair{"policy-error", std::optional(ScriptFailure::Runtime)},
        std::pair{"policy-module", std::optional(ScriptFailure::Runtime)},
        std::pair{"policy-budget", std::optional(ScriptFailure::Instructions)},
        std::pair{"policy-heap", std::optional(ScriptFailure::Heap)},
        std::pair{"policy-calls", std::optional(ScriptFailure::HostCalls)},
        std::pair{"policy-host", std::optional(ScriptFailure::Runtime)},
        std::pair{"policy-result", std::optional<ScriptFailure>{}},
        std::pair{"policy-feature", std::optional<ScriptFailure>{}},
        std::pair{"late-policy-error", std::optional(ScriptFailure::Runtime)}}) {
        const auto rules = selected(name);
        ActorHistoryPreparation preparation(rules, state);
        rejects([&] {
            preparation.prepareRatings(); preparation.prepareConnections(); preparation.prepareIncomingMail();
        }, reason);
        rejects([&] { preparation.takeState(); });
        require(encodeSessionRecord(state, content) == original, "Failed policy changed the caller's world");
        require(prepare(rules, legacy).sameWorld(legacy), "Known actor history activated a changed/erroring policy");
    }
    auto cancellation = std::make_shared<std::atomic_bool>(false);
    ActorHistoryPreparation cancelled(content, state, cancellation);
    cancellation->store(true);
    rejects([&] { cancelled.prepareRatings(); }, ScriptFailure::Cancelled);
    rejects([&] { cancelled.takeState(); });
    auto unknown = state;
    unknown.actorWorld.reset();
    require(prepare(selected("policy-module"), unknown).sameWorld(unknown), "Unknown cohort activated preservation");
    auto full = state;
    full.financial.reset(); full.npcWorld.reset();
    const auto person = full.population->people[1];
    const auto company = full.companyWorld->companies.front();
    full.population->people.clear(); full.companyWorld->companies.clear();
    full.actorWorld->order.clear(); full.actorWorld->mailboxes.clear();
    for (unsigned id = 1; id <= 256; ++id) {
        auto p = person; p.id = id; p.name = "Person " + std::to_string(id);
        p.ratings = {}; p.connection.reset(); p.incomingMail.reset();
        full.population->people.push_back(std::move(p));
        auto c = company;
        if (id != 1) { c.name = "Company " + std::to_string(id); c.publicHost.clear(); }
        c.mailbox = "mailbox " + std::to_string(id);
        full.companyWorld->companies.push_back(c);
        full.actorWorld->mailboxes.push_back({c.name, {}, {}, {}});
        full.actorWorld->order.push_back(MailboxActor{c.name});
        full.actorWorld->order.push_back(PersonActor{id});
    }
    full.population->nextPersonId = 257;
    full.actorWorld->order.push_back(PlayerActor{});
    const std::array<std::string, 3> debug{"actor-history-contract", "-vvv", "--debug=scripts"};
    Debug::configure(Debug::parseArguments(debug).configuration);
    std::cerr << "HISTORY_PRESERVATION_BEGIN\n";
    require(prepare(content, full).sameWorld(full), "Full-cohort default preservation changed old facts");
    std::cerr << "HISTORY_PRESERVATION_END\n";
    Debug::configure({});
    std::cout << "Uniform preservation, legacy/per-actor isolation, rollback, limits and 513-actor coverage passed\n";
}
}
#ifdef _WIN32
int wmain(int argc, wchar_t **argv) {
#else
int main(int argc, char **argv) {
#endif
    try { if (argc != 4) return 2; run(argv[1], argv[2], argv[3]); return 0; }
    catch (const std::exception &error) { std::cerr << error.what() << '\n'; return 1; }
}
