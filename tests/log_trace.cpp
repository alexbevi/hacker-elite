// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/world_limits.h"
#include "game/log_trace.h"
#include "game/session_state.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include "actor_world_fixture.h"
#include "financial_world_fixture.h"
#include "debug/log.h"
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>

namespace {
using namespace HackerElite;
using Json = nlohmann::json;
namespace fs = std::filesystem;
void require(bool value, const char *why) { if (!value) throw std::runtime_error(why); }
template<class F> void rejects(F action) {
    try { action(); } catch (const std::exception &error) {
        require(std::string_view(error.what()).find("private-trace-payload") == std::string_view::npos,
                "Provider failure escaped its safe category");
        return;
    }
    throw std::runtime_error("Expected log-trace rejection");
}
std::optional<AccessLog> entry(const Json &value) {
    if (value.is_null()) return {};
    AccessLog log{value.at("date").get<std::uint32_t>(), value.at("source").get<std::string>(),
        value.at("owner").get<std::string>(), value.at("type").get<std::int32_t>(), value.at("suspicious").get<std::int32_t>(), {}};
    for (unsigned i = 0; i < 3; ++i)
        if (!value.at("data").at(i).is_null()) log.data[i] = value.at("data").at(i).get<std::string>();
    return log;
}
AccessLogBank bank(const Json &values) {
    std::vector<AccessLogPair> pairs;
    for (const auto &pair : values) pairs.push_back({entry(pair.at(0)), entry(pair.at(1))});
    return AccessLogBank::restore(std::move(pairs));
}
Json json(const std::optional<AccessLog> &value) {
    if (!value) return nullptr;
    Json data = Json::array();
    for (const auto &field : value->data) data.push_back(field ? Json(*field) : Json(nullptr));
    return {{"date", value->date}, {"source", value->source}, {"owner", value->owner},
            {"type", value->type}, {"suspicious", value->suspicious}, {"data", data}};
}
Json json(const AccessLogBank &bank) {
    Json values = Json::array();
    for (const auto &pair : bank.entries()) values.push_back(Json::array({json(pair.visible), json(pair.original)}));
    return values;
}
Json json(const LogTraceStep &step) {
    Json recovered = Json::array(), rejected = Json::array();
    for (const auto &value : step.recoveries) recovered.push_back({value.slot, int(value.kind), value.changed});
    for (const auto &value : step.rejected) rejected.push_back({value.slot, int(value.reason)});
    return {{"bank", json(step.bank)}, {"outcome", int(step.outcome)}, {"slot", step.slot},
            {"next", step.next}, {"recoveries", recovered}, {"rejected", rejected}};
}
Json json(const LogTraceObservation &step) {
    Json recovered = Json::array(), rejected = Json::array();
    for (const auto &value : step.recoveries) recovered.push_back({value.slot, int(value.kind), value.changed});
    for (const auto &value : step.rejected) rejected.push_back({value.slot, int(value.reason)});
    return {{"bank", step.bank}, {"destination", step.destination}, {"outcome", int(step.outcome)}, {"slot", step.slot},
            {"next", step.next}, {"recoveries", recovered}, {"rejected", rejected}};
}
Json json(const LogTraceAttempt &attempt) {
    Json banks = Json::array(), observations = Json::array();
    for (const auto &edit : attempt.banks) banks.push_back({{"address", edit.address}, {"bank", json(edit.bank)}});
    for (const auto &observation : attempt.observations) {
        if (const auto *r = std::get_if<LogTraceRecovery>(&observation))
            observations.push_back({{"kind", "recovery"}, {"slot", r->slot}, {"recovery", int(r->kind)}, {"changed", r->changed}});
        else if (const auto *c = std::get_if<LogTraceClear>(&observation))
            observations.push_back({{"kind", "clear"}, {"slot", c->slot}, {"visible_changed", c->visibleChanged}, {"original_changed", c->originalChanged}});
        else if (const auto *u = std::get_if<LogTraceUnattributed>(&observation))
            observations.push_back({{"kind", "unattributed"}, {"slot", u->slot}});
        else {
            const auto &lookup = std::get<LogTraceLookup>(observation);
            Json steps = Json::array(); for (const auto &step : lookup.steps) steps.push_back(json(step));
            observations.push_back({{"kind", "lookup"}, {"slot", lookup.slot}, {"stop", int(lookup.stop)},
                {"endpoint", lookup.endpoint}, {"stopped_at", lookup.stoppedAt}, {"steps", steps}});
        }
    }
    return {{"stop", int(attempt.stop)}, {"person", attempt.person}, {"slot", attempt.slot},
            {"banks", banks}, {"observations", observations}};
}
AccessLog routing(std::string source, std::string next, int type = 5) {
    return {100, std::move(source), "private-trace-owner", type, 1, {std::move(next), "private-trace-data2", "private-trace-data3"}};
}
SessionComputer computer(std::string address, int type, AccessLogBank logs = {}) {
    SessionComputer result{std::move(address), "Synthetic", "Example", {type, 0, 0, {}}, 0, true, true, {}};
    result.logs = std::move(logs); return result;
}
SessionCompanyWorld world(const Json &value) {
    SessionCompanyWorld result;
    for (const auto &c : value.at("companies"))
        result.companies.push_back({c.at("name").get<std::string>(), "", "", c.at("type").get<std::int32_t>(), 0, 0, 0, false});
    for (const auto &c : value.at("computers")) {
        auto item = computer(c.at("address").get<std::string>(), c.at("type").get<std::int32_t>());
        item.company = c.at("company").get<std::string>();
        if (c.at("bank").is_null()) item.logs.reset(); else item.logs = bank(c.at("bank"));
        result.computers.push_back(std::move(item));
    }
    return result;
}
void chains(const ContentSet &content) {
    const std::string gateway = "192.0.2.1", relay = "192.0.2.2", target = "192.0.2.3";
    AccessLogBank local, middle;
    local.append(routing("LOCAL", relay, 4)); middle.append(routing(gateway, target));
    auto pairs = middle.entries(); pairs[0].visible = AccessLog{100, "Unknown", " ", -1, 0, {}};
    const auto marker = AccessLogBank::restore(pairs);
    SessionCompanyWorld world{{{"Example", "", "", 0, 0, 0, 0, false}},
        {computer(gateway, 16, local), computer(relay, 2, marker), computer(target, 2)}};
    const auto original = world;
    LogTraceRule rule(content);
    const auto found = rule.trace(world, relay, target, 100, 7);
    require(world == original && found.stop == LogTraceStop::Origin && found.endpoint == gateway && found.steps.size() == 2 &&
        found.banks.size() == 1 && found.banks[0].address == relay && found.banks[0].bank == middle &&
        found.steps[0].next == gateway && found.steps[0].recoveries == std::vector{LogTraceRecovery{0, LogRecoveryKind::Marker, true}},
        "Recovery/continuation mutated the input or lost the native path");
    {
        auto large=original;
        while(large.computers.size()<maxWorldHosts-1)
            large.computers.push_back(computer("unused-"+std::to_string(large.computers.size()),2));
        AccessLogBank origin,link;origin.append(routing("LOCAL",relay,4));link.append(routing("last-origin",target));
        large.computers.push_back(computer("last-origin",16,origin));large.computers[1].logs=link;
        const auto result=rule.trace(large,relay,target,100,7);
        require(result.stop==LogTraceStop::Origin&&result.endpoint=="last-origin"&&result.steps.size()==2,
            "Large-world lookup failed to follow evidence to the last computer");
    }
    const auto weak = rule.trace(world, relay, target, 100, 6);
    require(weak.stop == LogTraceStop::Missing && weak.endpoint.empty() && weak.banks.empty(), "Skill six recovered a deleted marker");
    auto localPairs = local.entries(); localPairs[0].visible = AccessLog{100, "Unknown", " ", -1, 0, {}};
    world.computers[0].logs = AccessLogBank::restore(localPairs);
    const auto both = rule.trace(world, relay, target, 100, 7);
    require(both.banks.size() == 2 && both.banks[0].address == gateway && both.banks[1].address == relay &&
        both.steps[0].bank == relay && both.steps[1].bank == gateway,
        "Publication-bank order replaced the actual traversal observation order");
    world = original;
    pairs[0].visible.reset(); world.computers[1].logs = AccessLogBank::restore(pairs);
    require(rule.trace(world, relay, target, 100, 9).stop == LogTraceStop::Missing, "An original-only hole became visible evidence");
    world = original; world.computers[0].logs = AccessLogBank{};
    require(rule.trace(world, relay, target, 100, 7).stop == LogTraceStop::Gateway, "Gateway fallback required a matching log");
    world.computers[0].security.type = 2;
    world.computers[1].logs->append(routing("LOCAL", target, 4));
    const auto failedChild = rule.trace(world, relay, target, 100, 7);
    require(failedChild.stop == LogTraceStop::Missing && failedChild.stoppedAt == gateway && failedChild.steps.size() == 2 &&
        failedChild.banks.size() == 1, "A failed child resumed later parent logs or discarded earlier recovery");
    world = original; world.computers[0].logs.reset();
    require(rule.trace(world, relay, target, 100, 7).stop == LogTraceStop::BankUnavailable, "Unknown bank was treated as empty");
    world.computers[0].company = "Missing";
    require(rule.trace(world, relay, target, 100, 7).stop == LogTraceStop::CompanyUnavailable, "Missing company metadata was invented");
    require(rule.trace(world, "192.0.2.99", target, 100, 7).stop == LogTraceStop::ComputerUnavailable, "Missing initial computer was invented");
    world = original;
    AccessLogBank repeated;
    repeated.append(routing(relay, target)); repeated.append(routing("LOCAL", relay, 4));
    world.computers[1].logs = repeated;
    const auto revisit = rule.trace(world, relay, target, 100, 9);
    require(revisit.stop == LogTraceStop::Origin && revisit.steps.size() == 2 && revisit.endpoint == relay,
        "A legitimate revisit with a different destination was treated as a cycle");
    pairs = repeated.entries(); pairs[1].visible = pairs[1].original = routing(relay, relay);
    world.computers[1].logs = AccessLogBank::restore(pairs);
    require(rule.trace(world, relay, target, 100, 9).stop == LogTraceStop::Cycle, "Cyclic evidence did not stop explicitly");
    SessionCompanyWorld deep{{{"Example", "", "", 0, 0, 0, 0, false}}, {}};
    for (unsigned i = 0; i < LogTraceRule::maxDepth; ++i) {
        const auto current = "node" + std::to_string(i);
        AccessLogBank logs;
        logs.append(routing("node" + std::to_string((i + 1) % LogTraceRule::maxDepth), i ? "node" + std::to_string(i - 1) : target));
        deep.computers.push_back(computer(current, 2, std::move(logs)));
    }
    deep.computers.front().logs->append(routing("node1", "node255"));
    const auto bounded = rule.trace(deep, "node0", target, 100, 9);
    require(bounded.stop == LogTraceStop::DepthLimit && bounded.steps.size() == 256 && bounded.stoppedAt == "node0",
        "Depth bound changed the last accepted step or fabricated an endpoint");
    deep.computers.back().logs = AccessLogBank{}; deep.computers.back().logs->append(routing("LOCAL", "node254", 4));
    require(rule.trace(deep, "node0", target, 100, 9).stop == LogTraceStop::Origin, "The final admitted depth could not resolve an origin");
    require(rule.checkActive(), "Ordinary lookup outcomes retired the provider");
    rejects([&] { (void)rule.step({}, {target, 0, 7, 2, 0}, {}); });
    require(rule.checkActive(), "Invalid caller input retired the selected provider");
}
void providers(const ContentSet &baseContent, const IcuData &data, const fs::path &base, const fs::path &root) {
    AccessLogBank logs; logs.append(routing("192.0.2.1", "192.0.2.3"));
    const auto original = logs;
    const LogTraceContext context{"192.0.2.3", 100, 9, 2, 0};
    const std::vector<std::string> computers{"192.0.2.1"};
    const auto custom = ContentSet::load({base, root / "custom"}, &data);
    LogTraceRule selected(custom);
    require(selected.step(logs, context, computers).outcome == LogTraceOutcome::Gateway &&
        selected.step(logs, context, computers).outcome == LogTraceOutcome::Gateway && logs == original,
        "Custom replacement was ignored, retained a VM or changed the input");
    for (const auto name : {"load-host", "missing-result", "invalid-slot", "invalid-field", "after-publish",
                            "duplicate-publish", "duplicate-restore", "duplicate-reject", "bad-source", "late-error", "instructions", "step-attempt-host"}) {
        const auto broken = ContentSet::load({base, root / name}, &data);
        const auto available = std::string_view(name) == "bad-source" ? std::span<const std::string>{} : std::span<const std::string>(computers);
        LogTraceRule rule(broken); rejects([&] { (void)rule.step(logs, context, available); });
        require(logs == original && !rule.checkActive(), "Failed lookup leaked recovery or retained its provider");
        rejects([&] { (void)rule.step(logs, context, available); });
    }
    for (const auto name : {"signature", "attempt-signature", "attribute-signature", "missing-attribute", "missing-attempt", "missing-export", "extra-export", "schema", "missing-feature", "old-feature"})
        rejects([&] { const auto broken = ContentSet::load({base, root / name}, &data); LogTraceRule rule(broken); });
    const auto late = ContentSet::load({base, root / "chain-error"}, &data);
    LogTraceRule chainFailure(late);
    auto pairs = logs.entries(); pairs[0].visible = AccessLog{100, "Unknown", " ", -1, 0, {}};
    SessionCompanyWorld world{{{"Example", "", "", 0, 0, 0, 0, false}},
        {computer("192.0.2.2", 2, AccessLogBank::restore(pairs)), computer("192.0.2.1", 16)}};
    const auto before = world;
    rejects([&] { (void)chainFailure.trace(world, "192.0.2.2", "192.0.2.3", 100, 9); });
    require(world == before && !chainFailure.checkActive(), "A later hop failure leaked an earlier recovery or used a default provider");
    auto token = std::make_shared<std::atomic_bool>(false); LogTraceRule cancelled(baseContent, token);
    token->store(true); rejects([&] { (void)cancelled.step(logs, context, computers); });
    require(!cancelled.checkActive() && logs == original, "Cancellation published recovery or retained the rule");
}
void attemptProviders(const ContentSet &content, const IcuData &data, const fs::path &base, const fs::path &root) {
    AccessLogBank target, source; target.append(routing("192.0.2.1", "", 2)); source.append(routing("LOCAL", "192.0.2.3", 4));
    auto pairs = source.entries(); pairs[0].visible = AccessLog{100, "Unknown", " ", -1, 0, {}};
    SessionCompanyWorld facts{{{"Example", "", "", 0, 0, 0, 0, false}},
        {computer("192.0.2.3", 2, target), computer("192.0.2.1", 16, AccessLogBank::restore(pairs))}};
    const auto before = facts;
    std::vector<LogTracePerson> people{{"private-trace-owner", "192.0.2.1"}, {"Other", "elsewhere"}};
    const auto custom = ContentSet::load({base, root / "custom-attempt"}, &data);
    LogTraceRule selected(custom);
    for (unsigned i = 0; i < 2; ++i) {
        const auto result = selected.attempt(facts, people, 0, "192.0.2.3", 9);
        require(result.stop == LogTraceAttemptStop::Attributed && result.person == 1 && result.banks.size() == 1 && facts == before,
                "Custom attribution/child provider was ignored or retained its VM");
    }
    for (const auto name : {"attribute-custom", "attribute-missing"}) {
        const auto replacement = ContentSet::load({base, root / name}, &data);
        LogTraceRule rule(replacement);
        for (unsigned i = 0; i < 2; ++i) {
            const auto result = rule.attempt(facts, people, 0, "192.0.2.3", 9);
            require(result.person == (std::string_view(name) == "attribute-custom" ? 1 : -1) &&
                result.banks.size() == 2 && facts == before, "Selected attribution did not run with fresh VM/cumulative chain edits");
        }
    }
    for (const auto name : {"attempt-after-publish", "attempt-double-clear", "attempt-double-lookup", "attempt-bad-person",
                            "attempt-missing-result", "attempt-late-error", "attempt-chain-error", "attempt-step-host",
                            "attempt-bad-slot", "attempt-bad-kind", "attempt-instructions", "attempt-load-host", "attempt-long-name",
                            "attempt-unattributed-before-lookup", "attempt-double-unattributed", "attribute-bad-person",
                            "attribute-bad-result", "attribute-step-host", "attribute-late-error", "attribute-instructions"}) {
        const auto replacement = ContentSet::load({base, root / name}, &data);
        LogTraceRule rule(replacement);
        auto actors = people; if (std::string_view(name) == "attempt-long-name") actors[1].name = std::string(64, 'x');
        rejects([&] { (void)rule.attempt(facts, actors, 0, "192.0.2.3", 9); });
        require(facts == before && !rule.checkActive(), "Failed attempt leaked earlier target/chain edits or retained the rule");
        rejects([&] { (void)rule.trace(facts, "192.0.2.1", "192.0.2.3", 100, 9); });
    }
    LogTraceRule valid(content);
    rejects([&] { (void)valid.attempt(facts, people, people.size(), "192.0.2.3", 9); });
    auto duplicate = people; duplicate[1].name = duplicate[0].name;
    rejects([&] { (void)valid.attempt(facts, duplicate, 0, "192.0.2.3", 9); });
    require(valid.checkActive() && facts == before, "Invalid attempt caller input retired policy or edited the world");
    auto cancellation = std::make_shared<std::atomic_bool>(true); LogTraceRule cancelled(content, cancellation);
    rejects([&] { (void)cancelled.attempt(facts, people, 0, "192.0.2.3", 9); });
    require(!cancelled.checkActive() && facts == before, "Cancelled attempt leaked evidence edits");
}
void canonicalActors(const ContentSet &content, const IcuData &data, const fs::path &base, const fs::path &root) {
    const OnboardingProfile profile{{"Agent", "private-actor-key"}, {3, true},
        OnboardingProfile::Stage::GatewayConnected, captureOnboardingIdentity(content)};
    auto state = createSession(content, profile, {594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)}, SessionRandom(4));
    Test::addFinancialWorld(state); Test::addActorWorld(state);
    state.actorWorld->mailboxes[0].localHost = Test::companyPublic;
    auto &source = state.companyWorld->computers[0];
    source.logs.emplace(); source.logs->append(routing("LOCAL", Test::companyInternal, 4));
    auto &target = state.companyWorld->computers[1];
    auto incident = routing(Test::companyPublic, "", 2);
    incident.owner = state.population->people[1].name;
    target.logs.emplace(); target.logs->append(incident);
    state.validate(content);
    const auto before = state;
    LogTraceRule rule(content);
    const auto result = rule.attempt(state, incident.owner, Test::companyInternal, 9);
    require(result.stop == LogTraceAttemptStop::Attributed && result.person == 0 && result.slot == 0 &&
        std::holds_alternative<MailboxActor>(state.actorWorld->order[result.person]) && state.sameWorld(before),
        "Canonical attempt omitted the untargetable mailbox or changed its input");
    auto unknown = state; unknown.actorWorld->mailboxes[0].localHost.reset();
    rejects([&] { (void)rule.attempt(unknown, incident.owner, Test::companyInternal, 9); });
    unknown.actorWorld.reset();
    rejects([&] { (void)rule.attempt(unknown, incident.owner, Test::companyInternal, 9); });
    rejects([&] { (void)rule.attempt(state, "unresolved", Test::companyInternal, 9); });
    require(rule.checkActive() && state.sameWorld(before), "Invalid actor facts activated or retired the policy");
    const auto custom = ContentSet::load({base, root / "attribute-custom"}, &data);
    LogTraceRule changed(custom);
    require(changed.attempt(state, incident.owner, Test::companyInternal, 9).person == 1 && state.sameWorld(before),
        "Canonical capture bypassed the selected attribution policy");
    auto large = state; large.financial.reset();
    while (large.companyWorld->companies.size() < 256) {
        const auto name = "Company " + std::to_string(large.companyWorld->companies.size());
        large.companyWorld->companies.push_back({name, "internal@" + name + ".net", "", 0, 0, 0, 0, false});
        large.actorWorld->order.push_back(MailboxActor{name});
        large.actorWorld->mailboxes.push_back({name, Test::companyPublic, 0});
    }
    for (PersonId id = 10; large.population->people.size() < 256; ++id) {
        large.population->people.push_back({id, "Person " + std::to_string(id), Test::companyInternal,
            Test::companyPublic, Test::companyPublic, 30, 0, 0, false, {}});
        large.actorWorld->order.push_back(PersonActor{id}); large.population->nextPersonId = id + 1;
    }
    const auto largeBefore = large;
    require(large.actorWorld->order.size() == 513 &&
        rule.attempt(large, incident.owner, Test::companyInternal, 9).person == 0 && large.sameWorld(largeBefore),
        "Canonical attempt lost actors at the full storage bound");
    const auto lastProvider = ContentSet::load({base, root / "attribute-last"}, &data);
    LogTraceRule last(lastProvider);
    require(last.attempt(large, incident.owner, Test::companyInternal, 9).person == 512 && large.sameWorld(largeBefore),
        "Canonical capture did not expose the final actor to a custom provider");
    std::vector<LogTracePerson> excessive;
    for (int i = 0; i < 514; ++i) excessive.push_back({"Person " + std::to_string(i), Test::companyPublic});
    rejects([&] { (void)rule.attempt(*state.companyWorld, excessive, 0, Test::companyInternal, 9); });
    require(rule.checkActive(), "Oversize facts retired a healthy policy");
}
void run(const fs::path &icu, const fs::path &base, const fs::path &root, bool logging) {
    const IcuData data(icu); const auto content = ContentSet::load({base}, &data);
    if (logging) Debug::configure({3, std::uint64_t{1} << static_cast<unsigned>(Debug::Component::Tracing)});
    std::ifstream input(root / "vectors.json"); Json cases; input >> cases;
    Json results = Json::array(); LogTraceRule rule(content);
    for (const auto &test : cases) {
        const auto logs = bank(test.at("bank")); const auto before = logs;
        const auto result = rule.step(logs, {test.at("destination").get<std::string>(), test.at("date").get<std::uint32_t>(),
            test.at("skill").get<std::int32_t>(), test.at("type").get<std::int32_t>(), test.at("company").get<std::int32_t>()},
            test.at("computers").get<std::vector<std::string>>());
        require(logs == before, "Lookup mutated its input bank"); results.push_back(json(result));
    }
    Json attempts; std::ifstream attemptInput(root / "attempts.json"); attemptInput >> attempts;
    Json attempted = Json::array();
    for (const auto &test : attempts) {
        const auto facts = world(test.at("world")); const auto before = facts;
        std::vector<LogTracePerson> people;
        for (const auto &p : test.at("people")) people.push_back({p.at("name").get<std::string>(), p.at("host").get<std::string>()});
        attempted.push_back(json(rule.attempt(facts, people, test.at("suspect").get<std::size_t>(),
            test.at("target").get<std::string>(), test.at("skill").get<std::int32_t>())));
        require(facts == before, "Attempt changed its borrowed world");
    }
    chains(content); providers(content, data, base, root); attemptProviders(content, data, base, root);
    canonicalActors(content, data, base, root);
    std::cout << Json{{"steps", results}, {"attempts", attempted}}.dump() << '\n';
}
} // namespace
#ifdef _WIN32
int wmain(int argc, wchar_t **argv) {
#else
int main(int argc, char **argv) {
#endif
    try {
        if (argc != 4 && argc != 5) throw std::invalid_argument("Expected DATA BASE ROOT [--logging]");
        run(fs::path(argv[1]), fs::path(argv[2]), fs::path(argv[3]), argc == 5); return 0;
    } catch (const std::exception &error) { std::cerr << error.what() << '\n'; return 1; }
}
