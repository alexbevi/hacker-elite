// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/plot.h"
#include "game/plot_scene_version.h"
#include "debug/log.h"
#include "engine/pack_rule.h"
#include "game/access_codes.h"
#include "game/company_world.h"
#include "game/company_administrators.h"
#include "game/game_date.h"
#include "game/incoming_mail.h"
#include "game/log_trace.h"
#include "game/mission_board.h"
#include "game/npc_connection.h"
#include "game/npc_mission_dispatch.h"
#include "game/obituary.h"
#include "game/player_balance_change.h"
#include "game/rating_change.h"
#include "game/session_random.h"
#include "game/world_limits.h"
#include "game/world_population.h"
#include "i18n/utf8.h"
#include "scripts/extended_math.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <iterator>
#include <limits>
#include <map>
#include <numeric>
#include <ranges>
#include <variant>

namespace HackerElite {
namespace {
constexpr std::string_view plotSceneEventTarget = "hacker-elite:events.plot-scene";
constexpr std::string_view legacyAdmissionTarget = "hacker-elite:world.plot-scene-admission";
constexpr std::string_view admissionSelector = "hacker-elite:world.plot-admission-policy";
constexpr std::string_view visitTarget = "hacker-elite:world.plot-site-visit";
constexpr std::string_view replyTarget = "hacker-elite:world.plot-reply";
constexpr std::string_view recoveryTarget = "hacker-elite:world.plot-recovery";
constexpr std::string_view transmissionTarget = "hacker-elite:world.plot-transmission";
constexpr std::string_view outbreakTarget = "hacker-elite:world.plot-outbreak";
constexpr std::string_view programTarget = "hacker-elite:world.plot-program";

template <class Rows, class Name>
std::vector<std::size_t> plotTargetOrder(const ContentSet &content, const Rows &rows, Name name,
                                         const ScriptCancellation &cancellation) {
    return selectPackNameOrder(content,
        {"hacker-elite:world.plot-target-order", "plot-target-order-v1", "name_compare"}, rows, name, cancellation);
}

std::int64_t legacyTracePhase(const PlotSecurityContext &context) {
    if (!context.tracing) return 0;
    return std::size_t(context.cursor) == context.lastHop ? 2 : 1;
}
struct PlotPropagation {
    float version;
    PlotSecurityContext context;
    std::string connectedComputer;
};
std::string runPlotTransmissionRule(const ContentSet &content, SessionState &candidate,
                                    std::variant<PlotPropagation, std::int32_t> action, SessionRandom &random,
                                    const CompanyWorldSource *source, ScriptCancellation cancellation,
                                    std::size_t &releases);
void require(bool condition, const char *reason) {
    if (!condition) throw std::runtime_error(reason);
}
std::int64_t runningSystems(std::span<const SecuritySystemState> systems) {
    return std::ranges::count_if(systems, [](const auto &system) { return system.enabled && !system.bypassed; });
}
void appendCampaignStateHosts(std::vector<ScriptHostFunction> &hosts, CampaignState &state,
                              const ResolvedBehavior &selected, std::function<void()> active) {
    if (!selected.requirements.contains("campaign-state-v1")) return;
    const auto owner = selected.provider.substr(0, selected.provider.find(':'));
    using enum ScriptKind;
    hosts.push_back({"campaign_state_get", {String, Integer}, Integer, [&state, owner, active](auto args) -> ScriptValue {
        active();
        return state.get(owner, std::get<std::string>(args[0])).value_or(std::get<std::int64_t>(args[1]));
    }});
    hosts.push_back({"campaign_state_set", {String, Integer}, Nil, [&state, owner, active](auto args) -> ScriptValue {
        active();
        state.set(owner, std::get<std::string>(args[0]), std::get<std::int64_t>(args[1]));
        return {};
    }});
    if (!selected.requirements.contains("campaign-state-text-v1")) return;
    hosts.push_back({"campaign_state_get_text", {String, String}, String, [&state, owner, active](auto args) -> ScriptValue {
        active();
        const auto &fallback = std::get<std::string>(args[1]);
        require(fallback.size() <= CampaignState::maxTextBytes && fallback.find('\0') == fallback.npos &&
                    validUtf8(fallback), "Invalid campaign state text default");
        return state.getText(owner, std::get<std::string>(args[0])).value_or(fallback);
    }});
    hosts.push_back({"campaign_state_set_text", {String, String}, Nil, [&state, owner, active](auto args) -> ScriptValue {
        active();
        state.set(owner, std::get<std::string>(args[0]), std::get<std::string>(args[1]));
        return {};
    }});
}
std::int32_t integer(const ScriptValue &value) {
    const auto number = std::get<std::int64_t>(value);
    require(number >= INT32_MIN && number <= INT32_MAX, "Plot argument is out of range");
    return static_cast<std::int32_t>(number);
}
ScriptHostFunction plotDateHost(std::function<void()> active) {
    using enum ScriptKind;
    return {"date", {Integer, Integer, Integer, Integer}, Integer, [active = std::move(active)](auto args) -> ScriptValue {
        active();
        const auto date = GameDate::fromFields({integer(args[0]), integer(args[1]), integer(args[2]), integer(args[3]), 0, 0});
        require(date.has_value(), "Plot calendar date is unavailable");
        return std::int64_t(date->seconds());
    }};
}
std::uint32_t positive(const ScriptValue &value) {
    const auto number = std::get<std::int64_t>(value);
    require(number > 0 && number <= UINT32_MAX, "Invalid plot date or scene identity");
    return static_cast<std::uint32_t>(number);
}
std::string winningCode(std::uint32_t mask, std::string_view suffix) {
    constexpr std::string_view key = "UPLI";
    std::vector<std::uint8_t> bytes(suffix.begin(), suffix.end());
    for (unsigned i = 0; i < key.size(); ++i)
        bytes.push_back(static_cast<std::uint8_t>(key[i] ^ (mask >> (i * 8))));
    const auto payloadSize = bytes.size();
    // Each check byte can incorporate the check bytes already calculated.
    for (unsigned offset = 0; offset < 4; ++offset) {
        unsigned stride = 1;
        std::uint8_t check = 0;
        std::size_t index = offset;
        while (index < payloadSize + offset) {
            check ^= static_cast<std::uint8_t>(bytes[index] >> offset);
            index += stride;
            stride = std::min(4u, stride * 2);
        }
        bytes.push_back(check);
    }
    std::string code(suffix);
    for (auto byte : std::span(bytes).subspan(suffix.size())) {
        code.push_back(static_cast<char>('A' + (byte >> 4)));
        code.push_back(static_cast<char>('A' + (byte & 15)));
    }
    return code;
}
void recordInfection(SessionState &candidate, SessionComputer &computer, float version) {
    if (!candidate.plotInfections) candidate.plotInfections.emplace();
    auto &affected = *candidate.plotInfections;
    const bool cleanNotice = computer.siteNotice && computer.revelationVersion == 0.0f;
    require(affected.size() < maxWorldHosts &&
                (cleanNotice || std::ranges::find(affected, computer.address) == affected.end()),
            "Plot infection is already tracked or the list is full");
    affected.push_back(computer.address);
    if (computer.revelationVersion == 0.0f) computer.revelationDate = candidate.date;
    computer.revelationVersion = version;
}
constexpr unsigned legacyInfectionEffects = InfectionEffects::stop | InfectionEffects::formatFiles | InfectionEffects::clearLogs;
unsigned infectionEffects(const ScriptValue &value) {
    const auto mask = std::get<std::int64_t>(value);
    require(mask >= 0 && mask <= legacyInfectionEffects, "Invalid infection effects");
    return static_cast<unsigned>(mask);
}
}
void removeTrackedInfectionRows(std::vector<std::string> &tracked, std::string_view address) {
    // Retail advances the index even when removal shifts the next row into this slot.
    for (std::size_t index = 0; index < tracked.size(); ++index) {
        if (tracked[index] == address) tracked.erase(tracked.begin() + index);
    }
}

void applyInfectionEffects(SessionState &candidate, SessionComputer &computer, unsigned mask) {
    using namespace InfectionEffects;
    FileBank *files = nullptr;
    if (mask & formatFiles) {
        auto host = std::ranges::find(candidate.hosts, computer.address, &SessionHost::address);
        require(host != candidate.hosts.end() && host->files, "Formatting requires a captured file bank");
        files = &*host->files;
    }
    if (mask & clearLogs) require(computer.logs.has_value(), "Clearing logs requires a captured log bank");
    if (mask & stop) computer.running = false;
    if (files) files->format();
    if (mask & clearLogs) computer.logs.emplace();
}
namespace {
void appendCampaignProgramHosts(std::vector<ScriptHostFunction> &hosts, SessionState &state, bool named,
                                std::function<void()> active) {
    using enum ScriptKind;
    const auto program = [named, active](const ScriptValue &value) -> const std::string & {
        active();
        const auto &name = std::get<std::string>(value);
        require(named ? validPlotRole(name) : (name == "revelation" || name == "faith"), "Invalid campaign program ID");
        return name;
    };
    hosts.push_back({"campaign_program_version", {String}, Number, [&state, program](auto args) -> ScriptValue {
        return double(state.campaignProgramVersion(program(args[0])).value_or(-1.0f));
    }});
    hosts.push_back({"set_campaign_program_version", {String, Number}, Nil, [&state, program](auto args) -> ScriptValue {
        const auto &name = program(args[0]);
        const auto version = std::get<double>(args[1]);
        require(state.campaignPrograms && std::isfinite(version) && version >= 0 &&
                version <= std::numeric_limits<float>::max(), "Invalid campaign program version");
        state.setCampaignProgramVersion(name, static_cast<float>(version));
        return {};
    }});
}
}
SessionState prepareOpeningPlot(const ContentSet &content, const SessionState &state,
                                std::string_view rule, ScriptCancellation cancellation) {
    require(state.worldSchedule && !state.campaignPrograms &&
                !state.plotPhase && !state.plotVictory && !state.plotInfectionAttempts &&
                !state.hasCampaignVersionReport() && state.worldSchedule->pendingPlots.empty(),
            "Plot opening requires the new world's schedule");
    const auto selected = content.behavior(rule);
    const auto &exports = selected.declaration.exports;
    using enum ScriptKind;
    const bool namedPrograms = selected.requirements.contains("plot-opening-v4");
    const bool choosesScenes = namedPrograms || selected.requirements.contains("plot-opening-v3");
    const bool ownsState = choosesScenes || selected.requirements.contains("plot-opening-v2");
    require((ownsState || selected.requirements.contains("plot-opening-v1")) && !selected.declaration.stateSchema &&
            exports.size() == 1 && exports.contains("initialize") && exports.at("initialize").arguments.empty() &&
            exports.at("initialize").result == Nil, "Plot opening requires stateless initialize() -> nil");
    auto candidate = state;
    candidate.plotInfectionAttempts = 0;
    candidate.campaignPrograms.emplace();
    if (!namedPrograms) {
        invokeCheckedPackEffect(content, "hacker-elite:world.legacy-plot-opening-values",
                                "legacy-plot-opening-values-v1", {
            {"seed_defaults", {Number, Integer}, Nil, [&](auto args) -> ScriptValue {
                const auto faith = std::get<double>(args[0]);
                const auto faction = std::get<std::int64_t>(args[1]);
                require(!candidate.campaignProgramVersion("faith") && std::isfinite(faith) &&
                            faith >= 0 && faith <= std::numeric_limits<float>::max() && faction >= -1 && faction <= 1,
                        "Invalid or repeated legacy plot opening values");
                candidate.setCampaignProgramVersion("faith", static_cast<float>(faith));
                if (!ownsState) candidate.campaignState.set(baseCampaignOwner, campaignFactionKey, faction);
                return {};
            }},
        }, cancellation);
        require(candidate.campaignProgramVersion("faith").has_value(), "Legacy plot opening omitted its starting values");
    }
    candidate.plotPhase = PlotScene{0, 0};
    if (!selected.requirements.contains("campaign-recovery-state-v1"))
        candidate.campaignState.set(baseCampaignOwner, campaignRecoveryGateKey, 0);
    SessionRandom random(state.randomSeed);
    bool invoking = false;
    const auto active = [&] {
        if (cancellation && cancellation->load())
            throw ScriptError(ScriptFailure::Cancelled, "Plot opening cancelled");
        require(invoking, "Plot opening hosts require an active initializer");
    };
    try {
        std::vector<ScriptHostFunction> hosts{
            {"random", {Integer, Integer}, Integer, [&](auto a) -> ScriptValue {
                active();
                return std::int64_t(random.draw(integer(a[0]), integer(a[1])));
            }},
            plotDateHost(active),
        };
        if (namedPrograms) {
            appendCampaignProgramHosts(hosts, candidate, true, active);
        } else {
            hosts.push_back({"revelation_version", {Number}, Nil, [&](auto a) -> ScriptValue {
                active();
                const auto value = std::get<double>(a[0]);
                require(!candidate.campaignProgramVersion("revelation") && std::isfinite(value) && value >= 0 &&
                        value <= std::numeric_limits<float>::max(), "Invalid or repeated plot Revelation version");
                candidate.setCampaignProgramVersion("revelation", static_cast<float>(value));
                return {};
            }});
        }
        const auto checkSceneRequest = [&] {
            active();
            require(namedPrograms || candidate.campaignProgramVersion("revelation").has_value(),
                    "Plot deadline requires an initialized campaign");
        };
        const auto scheduleScene = [&](std::uint32_t date, PlotScene scene) {
            auto &schedule = *candidate.worldSchedule;
            if (schedule.pendingPlots.empty()) schedule.retainPlotScene(date, scene.act, scene.scene);
            else schedule.insertPlotScene(date, scene);
        };
        if (choosesScenes) {
            hosts.push_back({"schedule_scene", {Integer, Integer, Integer}, Nil, [&](auto args) -> ScriptValue {
                checkSceneRequest();
                scheduleScene(positive(args[0]), {positive(args[1]), positive(args[2])});
                return {};
            }});
        } else {
            hosts.push_back({"schedule_scene_two", {Integer}, Nil, [&](auto args) -> ScriptValue {
                checkSceneRequest();
                require(candidate.worldSchedule->pendingPlots.empty(), "Legacy plot opening already has a scene");
                const auto date = positive(args[0]);
                std::optional<PlotScene> scene;
                invokeCheckedPackEffect(content, "hacker-elite:world.legacy-plot-opening-scene",
                                        "legacy-plot-opening-scene-v1", {
                    {"select_scene", {Integer, Integer}, Nil, [&](auto selection) -> ScriptValue {
                        require(!scene, "Legacy plot opening selected more than one scene");
                        scene = PlotScene{positive(selection[0]), positive(selection[1])};
                        return {};
                    }},
                }, cancellation);
                require(scene.has_value(), "Legacy plot opening selector omitted its scene");
                scheduleScene(date, *scene);
                return {};
            }});
        }
        if (ownsState) appendCampaignStateHosts(hosts, candidate.campaignState, selected, active);
        auto instance = content.activate(rule, std::move(hosts), cancellation);
        invoking = true;
        (void)instance->invoke("initialize", {}, cancellation);
        active();
        require(namedPrograms || candidate.campaignProgramVersion("revelation").has_value(), "Plot opening did not initialize the campaign");
        if (!choosesScenes)
            require(candidate.worldSchedule->pendingPlots.size() == 1, "Plot opening omitted its first scene");
        candidate.randomSeed = random.state();
        candidate.validate(content);
        return candidate;
    } catch (const ScriptError &error) {
        throw ScriptError(error.reason, "Plot opening failed: " + selected.provider);
    }
}
void recordPlotSiteVisit(const ContentSet &content, SessionState &candidate, std::string_view destination,
                         ScriptCancellation cancellation) {
    if (!candidate.campaignPrograms || !content.providers().contains(visitTarget)) return;
    const auto *computer = candidate.findComputer(destination);
    if (!computer) return;
    const auto selected = content.behavior(visitTarget);
    const bool ownsState = selected.requirements.contains("plot-site-visit-v2");
    using enum ScriptKind;
    const auto checkVisitRule = [&] {
        const auto &exports = selected.declaration.exports;
        require((ownsState ? selected.requirements.contains("campaign-state-v1") :
                             selected.requirements.contains("plot-site-visit-v1")) && !selected.declaration.stateSchema &&
                    exports.size() == 1 && exports.contains("visits") &&
                    exports.at("visits").arguments == std::vector{String} && exports.at("visits").result == Boolean,
                "Plot site visits require stateless visits(company) -> boolean");
    };
    try {
        auto staged = candidate.campaignState;
        const std::array<ScriptValue, 1> args{computer->company};
        if (!ownsState) {
            invokeCheckedPackEffect(content, "hacker-elite:world.legacy-plot-site-visit",
                                    "legacy-plot-site-visit-v1", {
                {"visit_marker", {}, Integer, [&](auto) -> ScriptValue {
                    return staged.get(baseCampaignOwner, campaignSiteVisitedKey).value_or(0);
                }},
                {"legacy_company_matches", {}, Boolean, [&](auto) -> ScriptValue {
                    checkVisitRule();
                    auto rule = content.activate(visitTarget, {}, cancellation);
                    return rule->invoke("visits", args, cancellation);
                }},
                {"set_visit_marker", {Integer}, Nil, [&](auto values) -> ScriptValue {
                    staged.set(baseCampaignOwner, campaignSiteVisitedKey, std::get<std::int64_t>(values[0]));
                    return {};
                }},
            }, cancellation);
            candidate.campaignState = std::move(staged);
            return;
        }

        checkVisitRule();
        bool invoking = false;
        std::vector<ScriptHostFunction> hosts;
        appendCampaignStateHosts(hosts, staged, selected, [&] {
            require(invoking, "Campaign state requires an active callback");
        });
        auto rule = content.activate(visitTarget, std::move(hosts), cancellation);
        invoking = true;
        if (std::get<bool>(rule->invoke("visits", args, cancellation)))
            candidate.campaignState = std::move(staged);
    } catch (const ScriptError &error) {
        throw ScriptError(error.reason, "Plot site visit failed: " + selected.provider);
    }
}
namespace {
bool readPlotSiteVisit(const ContentSet &content, const CampaignState &state,
                       const ScriptCancellation &cancellation) {
    using enum ScriptKind;
    constexpr auto target = "hacker-elite:world.plot-site-visit-fact";
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    const auto visited = exports.find("visited");
    require(selected.requirements.contains("plot-site-visit-fact-v1") && !selected.declaration.stateSchema &&
                exports.size() == 1 && visited != exports.end() && visited->second.arguments == std::vector{Integer} &&
                visited->second.result == Boolean, "Plot site visit fact requires stateless visited(marker) -> boolean");
    auto rule = content.activate(target, {}, cancellation);
    const std::array<ScriptValue, 1> args{state.get(baseCampaignOwner, campaignSiteVisitedKey).value_or(0)};
    return std::get<bool>(rule->invoke("visited", args, cancellation));
}

std::string recoveryPhaseName(PlotRecoveryPhase phase) {
    switch (phase) {
    case PlotRecoveryPhase::OfflineSweep: return "offline";
    case PlotRecoveryPhase::RunningShutdown: return "shutdown";
    case PlotRecoveryPhase::Program: return "program";
    }
    throw std::logic_error("Unknown plot recovery phase");
}

bool admitRecoveryPhase(const ContentSet &content, PlotRecoveryPhase phase, bool supported,
                        const ScriptCancellation &cancellation) {
    using enum ScriptKind;
    constexpr auto target = "hacker-elite:world.plot-recovery-phase-policy";
    if (!content.providers().contains(target)) return supported;

    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    const auto admits = exports.find("admits");
    require(selected.requirements.contains("plot-recovery-phase-policy-v1") && !selected.declaration.stateSchema &&
                exports.size() == 1 && admits != exports.end() && admits->second.arguments == std::vector{String, Boolean} &&
                admits->second.result == Boolean, "Invalid plot recovery phase policy");
    auto rule = content.activate(target, {}, cancellation);
    const std::array<ScriptValue, 2> args{recoveryPhaseName(phase), supported};
    return std::get<bool>(rule->invoke("admits", args, cancellation));
}

std::unique_ptr<BehaviorInstance> activateCampaignFaction(const ContentSet &content,
                                                          const ScriptCancellation &cancellation) {
    using enum ScriptKind;
    constexpr auto target = "hacker-elite:world.legacy-campaign-faction";
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    const auto name = exports.find("name");
    const auto alignment = exports.find("alignment");
    require(selected.requirements.contains("legacy-campaign-faction-v1") && !selected.declaration.stateSchema &&
                exports.size() == 2 && name != exports.end() &&
                name->second.arguments == std::vector{Boolean, Integer} && name->second.result == String &&
                alignment != exports.end() && alignment->second.arguments == std::vector{String} &&
                alignment->second.result == Integer, "Invalid legacy campaign faction contract");
    return content.activate(target, {}, cancellation);
}

std::unique_ptr<BehaviorInstance> activatePlotReplyScope(const ContentSet &content,
                                                        const ScriptCancellation &cancellation) {
    using enum ScriptKind;
    constexpr auto target = "hacker-elite:world.plot-reply-scope";
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    const auto ordered = exports.find("ordered");
    const auto legacy = exports.find("legacy_claim");
    const std::vector facts{Boolean, Boolean};
    require(selected.requirements.contains("plot-reply-scope-v1") && !selected.declaration.stateSchema &&
                exports.size() == 2 && ordered != exports.end() &&
                ordered->second.arguments == facts && ordered->second.result == Boolean &&
                legacy != exports.end() && legacy->second.arguments == facts && legacy->second.result == String,
            "Invalid plot reply scope contract");
    return content.activate(target, {}, cancellation);
}

std::unique_ptr<BehaviorInstance> activateReplyObjectiveScope(const ContentSet &content,
                                                             const ScriptCancellation &cancellation) {
    using enum ScriptKind;
    constexpr auto target = "hacker-elite:world.plot-reply-objective-scope";
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    const auto scope = exports.find("scope");
    require(selected.requirements.contains("plot-reply-objective-scope-v1") && !selected.declaration.stateSchema &&
                exports.size() == 1 && scope != exports.end() &&
                scope->second.arguments == std::vector{Boolean, Boolean, Integer, Integer} &&
                scope->second.result == String, "Invalid plot reply objective scope contract");
    return content.activate(target, {}, cancellation);
}

ScriptHostFunction literalMatchHost(auto active) {
    using enum ScriptKind;
    return {"contains_literal", {String, String}, Boolean, [active](auto args) -> ScriptValue {
        active();
        const auto &text = std::get<std::string>(args[0]);
        const auto &literal = std::get<std::string>(args[1]);
        return text.find(literal) != std::string::npos;
    }};
}

std::unique_ptr<BehaviorInstance> activateLegacyDeliveryClaim(const ContentSet &content,
                                                              const ScriptCancellation &cancellation) {
    using enum ScriptKind;
    constexpr auto target = "hacker-elite:world.legacy-delivery-claim";
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    const auto matches = exports.find("matches");
    require(selected.requirements.contains("legacy-delivery-claim-v1") && !selected.declaration.stateSchema &&
                exports.size() == 1 && matches != exports.end() &&
                matches->second.arguments == std::vector{String, String} &&
                matches->second.result == Boolean, "Invalid legacy delivery claim contract");
    return content.activate(target, {literalMatchHost([] {})}, cancellation);
}

std::optional<std::string> selectAdmissionRule(const ContentSet &content, bool runnerAvailable, bool requestsFilter,
                                                const ScriptCancellation &cancellation) {
    if (!content.providers().contains(admissionSelector)) {
        if (!runnerAvailable) return std::nullopt;
        return std::string(requestsFilter ? legacyAdmissionTarget : "admit-all");
    }

    const auto selected = content.behavior(admissionSelector);
    const bool modern = selected.requirements.contains("pack-plot-admission-policy-v2");
    if (!modern && !runnerAvailable) return std::nullopt;
    const auto &exports = selected.declaration.exports;
    const auto entry = modern ? "select_for_runner" : "select";
    const auto operation = exports.find(entry);
    using enum ScriptKind;
    const auto signature = modern ? std::vector{Boolean, Boolean} : std::vector{Boolean};
    require(selected.requirements.contains("pack-plot-admission-policy-v1") && !selected.declaration.stateSchema &&
            exports.size() == (modern ? 2u : 1u) && operation != exports.end() &&
            operation->second.arguments == signature && operation->second.result == String,
            "Invalid plot admission policy contract");

    auto policy = content.activate(admissionSelector, {}, cancellation);
    const std::array<ScriptValue, 2> args{requestsFilter, runnerAvailable};
    const auto facts = std::span(args).first(signature.size());
    auto choice = std::get<std::string>(policy->invoke(entry, facts, cancellation));
    if (choice == "admit-all" || choice == "defer-all") {
        const auto target = choice == "admit-all" ? "hacker-elite:world.plot-admit-all" : "hacker-elite:world.plot-defer-all";
        return content.providers().contains(target) ? target : choice;
    }
    return requirePackBehavior(choice, "hacker-elite", selected.provider, "Unavailable plot admission rule");
}

void reconcilePlotScenePlacement(const ContentSet &content, WorldSchedule &schedule, bool runnerAvailable,
                                 const std::function<bool(PlotScene)> &admits, const ScriptCancellation &cancellation) {
    using enum ScriptKind;
    struct Placement {
        PlotScene scene;
        std::optional<bool> admission, runnable;
    };
    std::vector<Placement> placements;
    std::map<std::pair<std::uint32_t, std::uint32_t>, std::size_t> indices;
    const auto capture = [&](PlotScene scene) {
        if (indices.try_emplace({scene.act, scene.scene}, placements.size()).second)
            placements.push_back({scene, {}, {}});
    };
    for (const auto &scene : schedule.pendingPlots) capture({scene.act, scene.scene});
    for (const auto &event : schedule.events)
        if (const auto scene = event.plotScene()) capture(*scene);
    if (placements.empty()) return;

    const auto placement = [&](const ScriptValue &value) -> Placement & {
        const auto index = std::get<std::int64_t>(value);
        require(index > 0 && std::uint64_t(index) <= placements.size(), "Unknown captured plot scene");
        return placements[static_cast<std::size_t>(index - 1)];
    };
    const auto admitted = [&](Placement &entry) {
        if (!entry.admission) entry.admission = runnerAvailable && admits(entry.scene);
        return *entry.admission;
    };
    constexpr auto flow = "hacker-elite:world.plot-scene-reconciliation";
    if (content.providers().contains(flow)) {
        const std::array<ScriptValue, 1> count{std::int64_t(placements.size())};
        invokeCheckedPackEffect(content, flow, "plot-scene-reconciliation-v1", {
            {"act", {Integer}, Integer, [&](auto args) { return std::int64_t(placement(args[0]).scene.act); }},
            {"scene", {Integer}, Integer, [&](auto args) { return std::int64_t(placement(args[0]).scene.scene); }},
            {"admits", {Integer}, Boolean, [&](auto args) { return admitted(placement(args[0])); }},
            {"place", {Integer, Boolean}, Nil, [&](auto args) -> ScriptValue {
                auto &entry = placement(args[0]);
                const bool runnable = std::get<bool>(args[1]);
                require(!entry.runnable && (!runnable || admitted(entry)), "Invalid plot scene placement");
                entry.runnable = runnable;
                return {};
            }},
        }, cancellation, count);
        require(std::ranges::all_of(placements, [](const auto &entry) { return entry.runnable.has_value(); }),
                "Plot scene reconciliation omitted placements");
    } else {
        for (auto &entry : placements) entry.runnable = admitted(entry);
    }
    schedule.selectPlotScenes([&](PlotScene scene) {
        return *placements[indices.at({scene.act, scene.scene})].runnable;
    });
}
void applySelectedPlotAdmission(const ContentSet &content, WorldSchedule &schedule, std::string_view target,
                                bool runnerAvailable, const ScriptCancellation &cancellation) {
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    using enum ScriptKind;
    require(selected.requirements.contains("plot-scene-admission-v1") && !selected.declaration.stateSchema &&
            exports.size() == 1 && exports.contains("admits") &&
            exports.at("admits").arguments == std::vector{Integer, Integer} && exports.at("admits").result == Boolean,
            "Plot scene admission requires stateless admits(act, scene) -> boolean");
    auto rule = runnerAvailable ? content.activate(target, {}, cancellation) : nullptr;
    const auto admits = [&](PlotScene scene) {
        const std::array<ScriptValue, 2> args{std::int64_t(scene.act), std::int64_t(scene.scene)};
        return std::get<bool>(rule->invoke("admits", args, cancellation));
    };
    reconcilePlotScenePlacement(content, schedule, runnerAvailable, admits, cancellation);
}
}

void selectPlotSceneDispatch(const ContentSet &content, WorldSchedule &schedule, const ScriptCancellation &cancellation) {
    if (schedule.pendingPlots.empty() && std::ranges::none_of(schedule.events, isPlotSceneEvent)) return;
    const auto &providers = content.providers();
    bool available = false;
    bool requestsFilter = false;
    if (providers.contains(plotSceneTarget) && providers.contains(plotSceneEventTarget)) {
        const auto requirements = content.behavior(plotSceneTarget).requirements;
        available = plotSceneVersion(requirements) != 0;
        requestsFilter = available && requirements.contains("plot-scene-admission-v1");
    }
    const auto target = selectAdmissionRule(content, available, requestsFilter, cancellation);
    if (!target) {
        schedule.selectPlotScenes([](PlotScene) { return false; });
    } else if (*target == "admit-all" || *target == "defer-all") {
        reconcilePlotScenePlacement(content, schedule, available,
                                    [runnable = *target == "admit-all"](PlotScene) { return runnable; }, cancellation);
    } else {
        applySelectedPlotAdmission(content, schedule, *target, available, cancellation);
    }
}

void applyPlotSceneAdmission(const ContentSet &content, WorldSchedule &schedule, std::string_view target,
                             const ScriptCancellation &cancellation) {
    applySelectedPlotAdmission(content, schedule, target, true, cancellation);
}

namespace {
struct PlotDeliveryClaim {
    const SessionDraft &draft;
    std::string_view recipient;
};
struct PlotHosts {
    bool personalComputers;
    bool notices;
    bool roles;
    bool infections = false;
    std::optional<PlotRecoveryPhase> recovery{};
    bool recoveryPhaseQuery = false;
    bool orderedRecoveryNotices = false;
    bool campaignState = false;
    bool revelationRelease = false;
    SessionComputer *programComputer = nullptr;
    const SecurityComputer *programSecurity = nullptr;
    bool recordTracer = false;
    bool installTracer = false;
    bool readTracer = false;
    float launchVersion = 0.0f;
    const CompanyWorldSource *sceneSource = nullptr;
    bool specialAssignments = false;
    bool specialOffers = false;
    bool agentStatusChanges = false;
    bool computerLogs = false;
    bool personalMail = false;
    bool agentActions = false;
    bool optionalAgentFileDeposit = false;
    bool personalMailDelivery = false;
    bool specialExpiry = false;
    bool inspectDelivery = false;
    bool campaignDeliveryBank = false;
    const std::optional<FileData> *replyAttachment = nullptr;
    bool campaignVersions = false;
    bool noticePrograms = false;
    bool readFaction = false;
    bool chooseFaction = false;
    bool readPhase = false;
    bool setPhase = false;
    bool inspectInfection = false;
    bool inspectDisruption = false;
    std::optional<PlotScene> endingScene;
    bool recordVictory = false;
    bool readRecoveryGate = false;
    bool armRecoveryGate = false;
    bool settleRecovery = false;
    bool sceneInfectionLaunch = false;
    bool sceneInfectionTarget = false;
    bool randomPersonStatus = false;
    bool readSpecialAssignment = false;
    bool readSettlementContact = false;
    bool specialAward = false;
    bool specialDelivery = false;
    std::optional<PlotDeliveryClaim> deliveryClaim{};
    bool inspectAgentHome = false;
    bool agentNews = false;
    bool agentNameNews = false;
    bool snapshotAgentNames = false;
    bool savedPersonNames = false;
    bool savedAgentAliases = false;
    bool inquiryLogs = false;
    bool agentPersonalAddress = false;
    bool agentPersonalDelivery = false;
    bool closeAgentHome = false;
    bool agentHomeEffects = false;
    bool savedAgentHome = false;
    bool retainHomeTracking = false;
    bool sceneInfectionNews = false;
    bool explicitInfectionEffects = false;
    bool infectionHeadlines = false;
    bool publishVersionReport = false;
    bool specialProgramDelivery = false;
    bool repeatableProgramDelivery = false;
    bool expireSpecialOffer = false;
    bool sceneFileDeposit = false;
    bool credentialedProgramDelivery = false;
    bool scenePersonAssignment = false;
    bool offlineDeliveryAccount = false;
    bool offlineDeliveryServer = false;
    bool sceneLaunchPreparation = false;
    bool repeatablePlayerAssignment = false;
    bool sceneRepeatableSettlement = false;
    bool sceneFaithDispatch = false;
    bool calendarDate = false;
    bool campaignContact = false;
    bool orderedReplyNotices = false;
    bool campaignDataNotice = false;
    bool campaignTraceEvidence = false;
    bool campaignDeliveryReceipt = false;
    bool completedSpecialWithdrawal = false;
    bool repeatableSpecialAssignments = false;
    std::optional<PlotReplyScope> replyScope{};
    bool *deferredReply = nullptr;
    bool *continueReply = nullptr;
};
struct PlotRun {
    ScriptValue result;
    PlotEffects effects;
    bool launched = false;
    bool tracerInstalled = false;
};
struct PlotProgramInvocation {
    std::string_view address, title;
    float version;
    PlotSecurityContext context;
    bool sceneFaith = false;
};
std::optional<PlotRun> invokePlotProgram(const ContentSet &content, SessionState &candidate, WorldSchedule *schedule,
                                        const PlotProgramInvocation &invocation, ScriptCancellation cancellation);
std::size_t observeInfection(const ContentSet &content, SessionState &candidate, WorldSchedule *schedule,
                      std::string_view address, SessionRandom &random, const ScriptCancellation &cancellation);
class PlotRoles {
public:
    PlotRoles(SessionState &candidate, std::function<void()> active)
        : _candidate(candidate), _active(std::move(active)) {}

    const std::string &role(const ScriptValue &key) const {
        _active();
        const auto &name = std::get<std::string>(key);
        require(validPlotRole(name), "Invalid plot role");
        return name;
    }
    const SessionPerson *personForRole(const ScriptValue &key) const {
        const auto found = _candidate.plotAgents.find(role(key));
        return found == _candidate.plotAgents.end() ? nullptr : _candidate.findPerson(found->second);
    }
    const std::string *savedPersonName(const ScriptValue &key) const {
        const auto found = _candidate.plotPersonNames.find(role(key));
        return found == _candidate.plotPersonNames.end() ? nullptr : &found->second;
    }
    const SessionPerson *personByName(std::string_view name) const {
        if (!_candidate.population) return nullptr;
        const auto &people = _candidate.population->people;
        const auto found = std::ranges::find(people, name, &SessionPerson::name);
        return found == people.end() ? nullptr : &*found;
    }
    void rememberPersonName(const std::string &name, const std::string &person) {
        require(_candidate.campaignPrograms.has_value(), "Plot state is unavailable");
        require(_candidate.plotPersonNames.contains(name) || _candidate.plotPersonNames.size() < maxPlotRoles,
                "Plot person name table is full");
        _candidate.plotPersonNames.insert_or_assign(name, person);
    }
    const SessionPerson *agentBySavedName(const ScriptValue &key) const {
        const auto *name = savedPersonName(key);
        const auto *person = name ? personByName(*name) : personForRole(key);
        return person && person->agent ? person : nullptr;
    }
    std::string_view alias(const ScriptValue &key, bool preferSavedName) const {
        const auto *person = preferSavedName ? agentBySavedName(key) : personForRole(key);
        return person && person->agent ? std::string_view(person->agent->handle) : std::string_view{};
    }

private:
    SessionState &_candidate;
    std::function<void()> _active;
};

void addAgentNewsHosts(std::vector<ScriptHostFunction> &hosts, const PlotHosts &capabilities, PlotRoles &roles,
                       const std::function<void(std::span<const ScriptValue>, MessageArguments)> &appendNews,
                       const std::function<const SessionPerson &(const ScriptValue &)> &agent) {
    using enum ScriptKind;
    if (capabilities.agentNews) {
        hosts.push_back({"agent_news", {Integer, String, String, String}, Boolean,
            [&roles, appendNews, preferSavedName = capabilities.savedAgentAliases](auto args) -> ScriptValue {
                const auto alias = roles.alias(args[3], preferSavedName);
                if (alias.empty()) return false;
                appendNews(args, {{"alias", std::string(alias)}});
                return true;
            }});
    }
    if (capabilities.agentNameNews) {
        hosts.push_back({"agent_name_news", {Integer, String, String, String}, Boolean,
            [&roles, appendNews, snapshotNames = capabilities.snapshotAgentNames](auto args) -> ScriptValue {
                if (snapshotNames) {
                    if (const auto *name = roles.savedPersonName(args[3])) {
                        appendNews(args, {{"person", *name}});
                        return true;
                    }
                }
                const auto *person = roles.personForRole(args[3]);
                if (!person || person->name.empty()) return false;
                appendNews(args, {{"person", person->name}});
                return true;
            }});
    }
    if (capabilities.snapshotAgentNames && !capabilities.savedPersonNames) {
        hosts.push_back({"remember_agent_name", {String, Integer}, Nil, [&roles, agent](auto args) -> ScriptValue {
            const auto &role = roles.role(args[0]);
            roles.rememberPersonName(role, agent(args[1]).name);
            return {};
        }});
    }
    if (capabilities.inquiryLogs) {
        hosts.push_back({"agent_pair_news", {Integer, String, String, String, String}, Boolean,
            [&roles, appendNews, preferSavedName = capabilities.savedAgentAliases](auto args) -> ScriptValue {
                const auto lead = roles.alias(args[3], preferSavedName);
                if (lead.empty()) return false;
                const auto runner = roles.alias(args[4], preferSavedName);
                if (runner.empty()) return false;
                appendNews(args, {{"lead", std::string(lead)}, {"runner", std::string(runner)}});
                return true;
            }});
    }
}

PlotRun runPlot(const ContentSet &content, std::string_view behavior, std::string_view operation,
                SessionState &candidate, WorldSchedule &schedule, std::span<const ScriptValue> arguments,
                PlotHosts capabilities, ScriptCancellation cancellation) {
    using enum ScriptKind;
    SessionRandom random(candidate.randomSeed);
    bool invoking = false;
    const auto active = [&] {
        if (cancellation && cancellation->load()) throw ScriptError(ScriptFailure::Cancelled, "Plot operation cancelled");
        require(invoking, "Plot hosts require an active callback");
    };
    PlotRoles roles(candidate, active);
    const auto sceneText = [&](const ScriptValue &key, std::size_t limit, MessageArguments arguments = {}) {
        SessionText text{std::string(behavior), std::get<std::string>(key), std::move(arguments)};
        require(!text.key.empty() && text.key.size() <= 255 &&
                formatSessionText(content, "en", text).size() <= limit, "Invalid plot display text");
        return text;
    };
    const auto scenePerson = [&](const ScriptValue &value) -> const SessionPerson & {
        active();
        const auto *person = candidate.findPerson(positive(value));
        require(person, "Unknown scene person");
        return *person;
    };
    const auto sceneHome = [&](std::string_view name) -> const SessionComputer * {
        if (!candidate.companyWorld) return nullptr;
        const auto &computers = candidate.companyWorld->computers;
        const auto found = std::ranges::find(computers, std::string(name) + "'s Personal Computer", &SessionComputer::name);
        return found == computers.end() ? nullptr : &*found;
    };
    const auto grantAddress = [&](const ScriptValue &value) -> const std::string & {
        const auto &address = std::get<std::string>(value);
        require(candidate.findHost(address), "Plot grant requires a known host");
        return address;
    };
    const auto grantCode = [&](std::span<const ScriptValue> args) -> SessionCode {
        const auto &login = std::get<std::string>(args[1]);
        const auto &secret = std::get<std::string>(args[2]);
        require(login.find('\'') == login.npos && secret.find('\'') == secret.npos,
                "Plot grant code fields must fit the access-code protocol");
        return {grantAddress(args[0]), login.empty() ? passwordAccessCode(secret) : userIdAccessCode(login, secret)};
    };
    const auto appendNews = [&](std::span<const ScriptValue> args, MessageArguments details = {}) {
        active();
        require(candidate.news && candidate.news->size() < 4096, "Plot news history is unavailable or full");
        candidate.news->insert(candidate.news->begin(), {candidate.date, integer(args[0]), {}, {},
            sceneText(args[1], 127), sceneText(args[2], 16383, std::move(details))});
    };
    const auto appendInfectionNews = [&](const SessionComputer &target, std::span<const ScriptValue> args) {
        require(candidate.news && candidate.news->size() < 4096, "Infection news history is unavailable or full");
        MessageArguments headline;
        if (args.size() == 3 && std::get<bool>(args[2])) headline.emplace("company", target.company);
        candidate.news->insert(candidate.news->begin(), {candidate.date, 6, target.address, {},
            sceneText(args[0], 127, std::move(headline)),
            sceneText(args[1], 16383, {{"company", target.company}, {"computer", target.name}})});
    };
    std::vector<ScriptHostFunction> hosts{
        {"random", {Integer, Integer}, Integer, [&](auto args) -> ScriptValue {
            active();
            return std::int64_t(random.draw(integer(args[0]), integer(args[1])));
        }},
        {"schedule_scene", {Integer, Integer, Integer}, Nil, [&](auto args) -> ScriptValue {
            active();
            schedule.insertPlotScene(positive(args[0]), {positive(args[1]), positive(args[2])});
            return {};
        }},
        {"news", {Integer, String, String}, Nil, [&](auto args) -> ScriptValue {
            appendNews(args);
            return {};
        }}};
    if (capabilities.calendarDate) hosts.push_back(plotDateHost(active));
    PlotEffects effects;
    bool launched = false;
    bool launchReported = false;
    bool tracerInstalled = false;
    if (capabilities.campaignContact) {
        hosts.push_back({"credit_player", {Integer, String}, Nil, [&](auto args) -> ScriptValue {
            active();
            const auto payment = integer(args[0]);
            require(payment > 0, "Campaign credit must be positive");
            const auto receipt = sceneText(args[1], 127);
            candidate.randomSeed = random.state();
            auto credited = preparePlayerBalanceChange(content, candidate, payment, receipt, cancellation);
            candidate.account = std::move(credited.account);
            candidate.missionBoard = std::move(credited.missionBoard);
            candidate.missions = std::move(credited.missions);
            candidate.mail = std::move(credited.mail);
            candidate.messages = std::move(credited.messages);
            random = SessionRandom(credited.randomSeed);
            return {};
        }});
    }
    if (capabilities.continueReply) {
        hosts.push_back({"continue_reply", {}, Nil, [&](auto) -> ScriptValue {
            active();
            *capabilities.continueReply = true;
            return {};
        }});
        hosts.push_back({"change_player_score", {String, Integer}, Nil, [&](auto args) -> ScriptValue {
            active();
            const auto &score = std::get<std::string>(args[0]);
            require(score == "uplink" || score == "neuromancer", "Unknown campaign rating score");
            candidate.randomSeed = random.state();
            auto rated = prepareRatingChange(content, candidate, PlayerActor{},
                score == "uplink" ? RatingScore::Uplink : RatingScore::Neuromancer, integer(args[1]), cancellation);
            candidate.uplinkRating = rated.uplinkRating;
            candidate.neuromancerRating = rated.neuromancerRating;
            candidate.creditRating = rated.creditRating;
            candidate.mail = std::move(rated.mail);
            candidate.messages = std::move(rated.messages);
            random = SessionRandom(rated.randomSeed);
            return {};
        }});
    }
    if (capabilities.orderedReplyNotices) {
        hosts.push_back({"reply_text", {String}, String, [&](auto args) -> ScriptValue {
            active();
            const auto &key = std::get<std::string>(args[0]);
            require(!key.empty() && key.size() <= 255, "Invalid campaign reply text key");
            auto text = formatSessionText(content, "en", {std::string(behavior), key, {}});
            require(!text.empty() && text.size() <= 127, "Invalid campaign reply text length");
            return text;
        }});
    }
    std::unique_ptr<BehaviorInstance> replyObjectiveScope;
    std::unique_ptr<BehaviorInstance> legacyDeliveryClaim;
    if (capabilities.replyScope) {
        hosts.push_back({"reply_scope", {Integer}, String, [&](auto args) -> ScriptValue {
            active();
            const auto &captured = *capabilities.replyScope;
            const bool ordered = captured.mode != PlotReplyScope::Mode::Combined;
            const bool assignment = captured.mode == PlotReplyScope::Mode::Assignment;
            const auto objective = std::get<std::int64_t>(args[0]);
            const std::array<ScriptValue, 4> facts{ordered, assignment, std::int64_t(captured.objective), objective};
            if (!replyObjectiveScope) replyObjectiveScope = activateReplyObjectiveScope(content, cancellation);
            auto scope = std::get<std::string>(replyObjectiveScope->invoke("scope", facts, cancellation));
            require(scope == "skip" || (scope == "combined" && !ordered) ||
                        (scope == "contact" && ordered && !assignment) ||
                        (scope == "assignment" && assignment && objective == captured.objective),
                    "Plot reply scope exceeds the captured mail or assignment");
            return scope;
        }});
    }
    if (capabilities.deferredReply) {
        hosts.push_back({"defer_reply", {}, Nil, [&](auto) -> ScriptValue {
            active();
            *capabilities.deferredReply = true;
            return {};
        }});
        hosts.push_back(literalMatchHost(active));
    }
    if (capabilities.readRecoveryGate) {
        hosts.push_back({"campaign_recovery_gate", {}, Integer, [&](auto) -> ScriptValue {
            active();
            const auto gate = candidate.campaignState.get(baseCampaignOwner, campaignRecoveryGateKey).value_or(-1);
            require(gate >= -1 && gate <= 1, "Invalid stored campaign recovery gate");
            return gate;
        }});
    }
    if (capabilities.armRecoveryGate) {
        hosts.push_back({"arm_campaign_recovery", {}, Nil, [&](auto) -> ScriptValue {
            active();
            require(candidate.campaignPrograms.has_value(), "Recovery gate requires an initialized campaign");
            candidate.campaignState.set(baseCampaignOwner, campaignRecoveryGateKey, 1);
            return {};
        }});
    }
    if (capabilities.recordVictory) {
        const auto recordVictory = [&](const ScriptValue &description, std::string code) {
            active();
            require(candidate.campaignPrograms.has_value(), "Campaign victory requires an initialized campaign");
            SessionCampaignVictory victory{sceneText(description, 16383),
                code.empty() ? std::nullopt : std::optional(std::move(code))};
            victory.validate(content);
            candidate.plotVictory = std::move(victory);
        };
        hosts.push_back({"record_campaign_victory", {String, String}, Nil, [recordVictory](auto args) -> ScriptValue {
            recordVictory(args[0], std::get<std::string>(args[1]));
            return {};
        }});
        if (content.behavior(behavior).requirements.contains("campaign-winning-code-v1")) {
            hosts.push_back({"record_campaign_win_code", {String, String}, Nil, [&, recordVictory](auto args) -> ScriptValue {
                const auto &suffix = std::get<std::string>(args[1]);
                require(suffix.size() <= 111 && suffix.find('\0') == suffix.npos && validUtf8(suffix),
                        "Invalid campaign code suffix");
                recordVictory(args[0], candidate.winningCodeMask ? winningCode(*candidate.winningCodeMask, suffix)
                                                                 : std::string{});
                return {};
            }});
        }
    }
    if (capabilities.endingScene) {
        hosts.push_back({"end_campaign", {String}, Nil, [&](auto args) -> ScriptValue {
            active();
            require(candidate.bootComplete, "Campaign ending requires a live session");
            candidate.obituary = captureObituary(content, candidate, sceneText(args[0], 16383), cancellation);
            HE_DEBUG(3, Debug::Component::World, "Campaign ending candidate act=%u scene=%u date=%u",
                     static_cast<unsigned>(capabilities.endingScene->act),
                     static_cast<unsigned>(capabilities.endingScene->scene), static_cast<unsigned>(candidate.date));
            return {};
        }});
    }
    if (capabilities.readPhase) {
        hosts.push_back({"campaign_act", {}, Integer, [&](auto) -> ScriptValue {
            active();
            return candidate.plotPhase ? std::int64_t(candidate.plotPhase->act) : -1;
        }});
        hosts.push_back({"campaign_scene", {}, Integer, [&](auto) -> ScriptValue {
            active();
            return candidate.plotPhase ? std::int64_t(candidate.plotPhase->scene) : -1;
        }});
    }
    std::vector<SessionState::CampaignVersionRow> versionRows;
    if (capabilities.publishVersionReport) {
        const auto requirements = content.behavior(behavior).requirements;
        const bool namedRows = requirements.contains("campaign-version-report-v1");
        const bool explicitEntries = requirements.contains("version-report-entries-v1");
        if (explicitEntries) {
            hosts.push_back({"version_report_entries", {}, Integer, [&](auto) -> ScriptValue {
                active();
                return std::int64_t(candidate.campaignVersionReportEntries());
            }});
        }
        if (namedRows) {
            hosts.push_back({"version_report_row", {String, String}, Nil, [&](auto args) -> ScriptValue {
                active();
                const auto &program = std::get<std::string>(args[0]);
                require(validPlotRole(program) && versionRows.size() < SessionState::maxCampaignVersionRows,
                        "Invalid campaign version report row");
                versionRows.push_back({program, sceneText(args[1], 127)});
                return {};
            }});
        }
        const auto arguments = explicitEntries ? std::vector{String, Integer} : std::vector{String};
        hosts.push_back({"publish_version_report", arguments, Boolean, [&, namedRows, explicitEntries](auto args) -> ScriptValue {
            active();
            const auto &address = std::get<std::string>(args[0]);
            if (!candidate.findComputer(address) || !candidate.isInternalServices(address)) return false;
            require(candidate.campaignPrograms.has_value(), "Version report requires an initialized campaign");
            require(!namedRows || !versionRows.empty(), "Version report requires at least one row");
            const auto entries = explicitEntries ? std::get<std::int64_t>(args[1]) :
                std::int64_t(candidate.campaignVersionReportEntries()) + 1;
            require(entries > 0 && entries <= UINT32_MAX, "Invalid version report entry count");
            candidate.campaignState.set(baseCampaignOwner, campaignVersionReportEntriesKey, entries);
            candidate.campaignVersionReport = namedRows ? versionRows : SessionState::legacyCampaignVersionReport();
            return true;
        }});
    }
    if (capabilities.setPhase) {
        hosts.push_back({"set_campaign_phase", {Integer, Integer}, Nil, [&](auto args) -> ScriptValue {
            active();
            require(candidate.campaignPrograms.has_value(), "Campaign phase requires an initialized campaign");
            candidate.plotPhase = PlotScene{positive(args[0]), positive(args[1])};
            return {};
        }});
    }
    if (capabilities.sceneLaunchPreparation) {
        hosts.push_back({"set_campaign_speed", {Integer}, Nil, [&](auto args) -> ScriptValue {
            active();
            const auto speed = integer(args[0]);
            require(speed >= 0 && speed <= 4, "Invalid campaign speed");
            candidate.speed = static_cast<unsigned>(speed);
            return {};
        }});
    }
    if (capabilities.readFaction) {
        hosts.push_back({"campaign_faction", {}, String, [&](auto) -> ScriptValue {
            active();
            const auto faction = candidate.campaignState.get(baseCampaignOwner, campaignFactionKey);
            const std::array<ScriptValue, 2> args{faction.has_value(), faction.value_or(0)};
            auto rule = activateCampaignFaction(content, cancellation);
            return rule->invoke("name", args, cancellation);
        }});
    }
    if (capabilities.chooseFaction) {
        hosts.push_back({"set_campaign_faction", {String}, Nil, [&](auto args) -> ScriptValue {
            active();
            require(candidate.campaignPrograms.has_value(), "Faction selection requires an initialized campaign");
            auto rule = activateCampaignFaction(content, cancellation);
            const auto alignment = std::get<std::int64_t>(rule->invoke("alignment", args, cancellation));
            candidate.campaignState.set(baseCampaignOwner, campaignFactionKey, alignment);
            return {};
        }});
    }
    if (capabilities.campaignVersions)
        appendCampaignProgramHosts(hosts, candidate,
            content.behavior(behavior).requirements.contains("campaign-program-versions-v1"), active);
    using MailStatus = SessionPersonalMail::Status;
    const auto findMail = [&](std::string_view address, std::uint32_t id) {
        return std::ranges::find_if(candidate.personalMail, [&](const auto &message) {
            return message.computer == address && message.id == id;
        });
    };
    if (capabilities.personalMail) {
        const auto queueMail = [&](auto args, bool repeatable) -> ScriptValue {
            active();
            const auto &address = std::get<std::string>(args[0]);
            const auto id = positive(args[1]);
            const auto *computer = candidate.findComputer(address);
            const auto &recipient = std::get<std::string>(args[2]);
            const auto row = findMail(address, id);
            const auto count = std::accumulate(candidate.personalMail.begin(), candidate.personalMail.end(),
                    candidate.personalMail.size(), [](std::size_t total, const auto &message) {
                        return total + message.additionalPending;
                    });
            require(computer && computer->layout == ComputerLayout::PlotPersonal && !recipient.empty() &&
                        recipient.size() <= 127 && (repeatable || row == candidate.personalMail.end()) &&
                        count < SessionPersonalMail::maxMessages,
                    "Cannot queue personal computer mail");
            SessionPersonalMail message{address, id, recipient, sceneText(args[3], 127), sceneText(args[4], 4096)};
            if (row == candidate.personalMail.end()) {
                candidate.personalMail.push_back(std::move(message));
            } else {
                require(row->recipient == message.recipient && row->subject == message.subject && row->body == message.body,
                        "Repeated personal mail must match its existing row");
                ++row->additionalPending;
            }
            return {};
        };
        const std::vector<ScriptKind> mailArguments{String, Integer, String, String, String};
        hosts.push_back({"queue_personal_mail", mailArguments, Nil,
                [queueMail](auto args) { return queueMail(args, false); }});
        if (capabilities.sceneLaunchPreparation) {
            hosts.push_back({"queue_repeatable_personal_mail", mailArguments, Nil,
                    [queueMail](auto args) { return queueMail(args, true); }});
        }
        hosts.push_back({"personal_mail_state", {String, Integer}, String,
                [&](auto args) -> ScriptValue {
            active();
            const auto found = findMail(std::get<std::string>(args[0]), positive(args[1]));
            if (found == candidate.personalMail.end()) return std::string("absent");
            const auto status = found->pending() && found->status != MailStatus::Cancelled ? MailStatus::Pending : found->status;
            if (!capabilities.personalMailDelivery && status == MailStatus::Sent) return std::string("absent");
            return std::string(personalMailStatusName(status));
        }});
        if (capabilities.agentPersonalDelivery) {
            hosts.push_back({"personal_mail_address", {Integer, String}, String, [&](auto args) -> ScriptValue {
                active();
                const auto id = positive(args[0]);
                const auto &recipient = std::get<std::string>(args[1]);
                require(!recipient.empty() && recipient.size() <= 127, "Invalid personal mail recipient");
                const auto matches = [&](const auto &row) { return row.id == id && row.recipient == recipient; };
                const auto found = std::ranges::find_if(candidate.personalMail, matches);
                if (found == candidate.personalMail.end()) return std::string{};
                require(std::none_of(std::next(found), candidate.personalMail.end(), matches), "Ambiguous personal mail row");
                return found->computer;
            }});
            if (capabilities.sceneLaunchPreparation) {
                hosts.push_back({"personal_mail_cancelled", {Integer, String}, Boolean, [&](auto args) -> ScriptValue {
                    active();
                    const auto id = positive(args[0]);
                    const auto &recipient = std::get<std::string>(args[1]);
                    require(!recipient.empty() && recipient.size() <= 127, "Invalid personal mail recipient");
                    return std::ranges::any_of(candidate.personalMail, [&](const auto &row) {
                        return row.status == MailStatus::Cancelled && row.id == id && row.recipient == recipient;
                    });
                }});
            }
        }
    }
    const auto computerNamed = [&](const ScriptValue &key) -> const SessionComputer * {
        active();
        const auto &name = std::get<std::string>(key);
        require(!name.empty() && name.size() <= 63 && name.find('\0') == name.npos, "Invalid campaign computer name");
        if (!candidate.companyWorld) return nullptr;
        const auto &computers = candidate.companyWorld->computers;
        const auto found = std::ranges::find(computers, name, &SessionComputer::name);
        return found == computers.end() ? nullptr : &*found;
    };
    std::vector<std::size_t> locationOrder;
    if (capabilities.computerLogs) {
        if (capabilities.inquiryLogs) {
            hosts.push_back({"scene_log_address", {String}, String, [&](auto args) -> ScriptValue {
                const auto *computer = computerNamed(args[0]);
                return computer && computer->logs ? computer->address : std::string{};
            }});
        }
        hosts.push_back({"location_count", {}, Integer, [&](auto) -> ScriptValue {
            active();
            return std::int64_t(candidate.hosts.size());
        }});
        hosts.push_back({"location_address", {Integer}, String, [&](auto args) -> ScriptValue {
            active();
            const auto position = positive(args[0]);
            const auto &locations = candidate.hosts;
            require(position <= locations.size(), "Unknown plot location index");
            if (locationOrder.size() != locations.size())
                locationOrder = plotTargetOrder(content, locations, &SessionHost::address, cancellation);
            return locations[locationOrder[position - 1]].address;
        }});
        hosts.push_back({"append_scene_log", {String, String, String, String}, Nil, [&](auto args) -> ScriptValue {
            active();
            require(candidate.companyWorld.has_value(), "Scene log requires a known computer world");
            const auto &address = std::get<std::string>(args[0]);
            auto &computers = candidate.companyWorld->computers;
            const auto computer = std::ranges::find(computers, address, &SessionComputer::address);
            require(computer != computers.end() && computer->logs, "Scene log requires a captured log bank");
            auto detail = content.lookupOwnerDefaultText(behavior, std::get<std::string>(args[3]));
            computer->logs->append({candidate.date, std::get<std::string>(args[1]), std::get<std::string>(args[2]),
                                    1, 0, {std::move(detail), {}, {}}});
            effects.computerLogsChanged = true;
            return {};
        }});
    }
    if (capabilities.specialAssignments || capabilities.settleRecovery) {
        const bool extendedObjectives = content.behavior(behavior).requirements.contains("special-objectives-v1");
        const auto specialNumber = [&, extendedObjectives](const ScriptValue &value) {
            active();
            const auto number = std::get<std::int64_t>(value);
            require(number >= 0 && number <= (extendedObjectives ? UINT32_MAX : 31u), "Special mission number is out of range");
            return static_cast<std::uint32_t>(number);
        };
        const auto findSpecial = [&](std::uint32_t number) {
            return std::ranges::find_if(candidate.missions, [number](const auto &mission) {
                return mission.specialMission == number;
            });
        };
        const auto finished = [&](std::uint32_t number) {
            return candidate.progress->completedObjectives.contains(number);
        };
        hosts.push_back({"special_completed", {Integer}, Integer, [&, specialNumber, finished](auto args) -> ScriptValue {
            const auto number = specialNumber(args[0]);
            return candidate.progress ? std::int64_t(finished(number)) : std::int64_t(-1);
        }});
        if (capabilities.continueReply) {
            hosts.push_back({"record_special_completed", {Integer}, Nil, [&, specialNumber, findSpecial](auto args) -> ScriptValue {
                const auto number = specialNumber(args[0]);
                require(candidate.progress && findSpecial(number) == candidate.missions.end(),
                        "Cannot directly complete an assigned special objective");
                candidate.progress->completedObjectives.insert(number);
                return {};
            }});
        }
        if (capabilities.specialAssignments) {
            if (capabilities.readSpecialAssignment) {
                hosts.push_back({"special_assigned", {Integer}, Boolean, [&, specialNumber, findSpecial](auto args) -> ScriptValue {
                    return findSpecial(specialNumber(args[0])) != candidate.missions.end();
                }});
            }
            const auto findOffer = [&](std::uint32_t number) {
                return std::ranges::find_if(candidate.missionBoard->offers, [number](const auto &offer) {
                    return offer.mission.specialMission == number;
                });
            };
            enum class AssignmentMode { Unique, RepeatableAssignment, RepeatableDelivery };
            const auto newSpecial = [&, specialNumber, findSpecial, findOffer, finished](
                    std::span<const ScriptValue> args, MessageArguments employerArgs = {}, MessageArguments briefArgs = {},
                    AssignmentMode mode = AssignmentMode::Unique) {
                const auto number = specialNumber(args[0]);
                const auto difficulty = integer(args[1]);
                const auto &contact = std::get<std::string>(args[3]);
                require(candidate.progress && candidate.missionBoard && candidate.missionBoard->nextMissionId <= UINT32_MAX &&
                            (mode != AssignmentMode::Unique ||
                                (!finished(number) && findSpecial(number) == candidate.missions.end())) &&
                            (mode == AssignmentMode::RepeatableDelivery ||
                                findOffer(number) == candidate.missionBoard->offers.end()) &&
                            difficulty >= 0 && difficulty <= 65535 &&
                            !contact.empty() && contact.size() <= 127,
                        "Cannot issue this special objective");
                SessionMission mission;
                mission.id = static_cast<std::uint32_t>(candidate.missionBoard->nextMissionId++);
                mission.specialMission = number;
                mission.difficulty = static_cast<std::uint32_t>(difficulty);
                mission.payment = integer(args[2]);
                mission.contact = contact;
                mission.employer = sceneText(args[4], 127, std::move(employerArgs));
                mission.description = sceneText(args[5], 127);
                briefArgs.emplace("contact", contact);
                mission.details = sceneText(args[6], 16383, std::move(briefArgs));
                return mission;
            };
            const auto publishOffer = [&](SessionMission mission, const ScriptValue &overview,
                                          const ScriptValue &minimumRank, const ScriptValue &acceptRank) {
                const auto minimum = integer(minimumRank);
                const auto acceptance = integer(acceptRank);
                require(candidate.missionBoard && candidate.missionBoard->offers.size() < 256 &&
                            minimum >= 0 && minimum <= 65535 && acceptance >= -1 && acceptance <= 65535,
                        "Invalid special offer capacity or ranks");
                auto &offers = candidate.missionBoard->offers;
                const auto position = std::ranges::find_if(offers, [&](const auto &offer) { return offer.date < candidate.date; });
                offers.insert(position, {std::move(mission), candidate.date, sceneText(overview, 16383), minimum, acceptance});
            };
            const auto assignSpecial = [&, newSpecial](auto args, MessageArguments details,
                    AssignmentMode mode = AssignmentMode::Unique) -> ScriptValue {
                require(candidate.missions.size() < 256, "Special assignment list is full");
                candidate.missions.push_back(newSpecial(args, {}, std::move(details), mode));
                return {};
            };
            hosts.push_back({"assign_special", {Integer, Integer, Integer, String, String, String, String}, Nil,
                    [assignSpecial](auto args) -> ScriptValue { return assignSpecial(args, {}); }});
            if (capabilities.repeatableSpecialAssignments ||
                (capabilities.sceneLaunchPreparation && capabilities.repeatablePlayerAssignment)) {
                hosts.push_back({"assign_repeatable_special", {Integer, Integer, Integer, String, String, String, String}, Nil,
                        [assignSpecial](auto args) -> ScriptValue { return assignSpecial(args, {}, AssignmentMode::RepeatableAssignment); }});
            }
            if (capabilities.sceneLaunchPreparation) {
                const auto assignForPlayer = [&, assignSpecial](auto args, AssignmentMode mode) {
                    return assignSpecial(args, {{"player", candidate.profile.registration.name}}, mode);
                };
                hosts.push_back({"assign_special_for_player", {Integer, Integer, Integer, String, String, String, String}, Nil,
                        [assignForPlayer](auto args) { return assignForPlayer(args, AssignmentMode::Unique); }});
                if (capabilities.repeatablePlayerAssignment) {
                    hosts.push_back({"assign_repeatable_special_for_player",
                            {Integer, Integer, Integer, String, String, String, String}, Nil,
                            [assignForPlayer](auto args) { return assignForPlayer(args, AssignmentMode::RepeatableAssignment); }});
                }
            }
            if (capabilities.specialDelivery) {
                const auto deliveryAccount = [&](std::span<const ScriptValue> args) -> const SessionComputer & {
                    const auto *computer = candidate.findComputer(grantAddress(args[0]));
                    const auto &login = std::get<std::string>(args[1]);
                    const auto &password = std::get<std::string>(args[2]);
                    require(computer && computer->layout == ComputerLayout::FileServer &&
                            std::ranges::any_of(computer->records.entries(), [&](const auto &record) {
                                const auto *name = record.field("Name"), *code = record.field("Password");
                                return name && code && *name == login && *code == password;
                            }), "Special delivery requires the issued File Server account");
                    return *computer;
                };
                const auto giveSpecialWithAccess = [&](SessionMission mission) {
                    require(candidate.missions.size() < 256, "Special assignment list is full");
                    grantPlayerMissionAccess(candidate, mission);
                    candidate.missions.push_back(std::move(mission));
                    effects.playerGrants = true;
                };
                if (capabilities.scenePersonAssignment) {
                    const auto assignPerson = [&, newSpecial, giveSpecialWithAccess](auto args, AssignmentMode mode) -> ScriptValue {
                        const auto &person = scenePerson(args[7]);
                        const auto *home = sceneHome(person.name);
                        const auto *site = candidate.findComputer(grantAddress(args[8]));
                        require(home && site && site->address != home->address, "Special assignment requires two captured sites");
                        auto mission = newSpecial(args, {}, {{"person", person.name}, {"home", home->address},
                                                            {"computer", site->name}, {"target", site->address}}, mode);
                        mission.links = {site->address, home->address};
                        giveSpecialWithAccess(std::move(mission));
                        return {};
                    };
                    const std::vector<ScriptKind> personArguments{Integer, Integer, Integer, String, String,
                        String, String, Integer, String};
                    hosts.push_back({"assign_special_person_at", personArguments, Nil,
                            [assignPerson](auto args) { return assignPerson(args, AssignmentMode::Unique); }});
                    if (capabilities.sceneLaunchPreparation && capabilities.repeatablePlayerAssignment) {
                        hosts.push_back({"assign_repeatable_special_person_at", personArguments, Nil,
                                [assignPerson](auto args) { return assignPerson(args, AssignmentMode::RepeatableAssignment); }});
                    }
                }
                const auto assignDelivery = [&, newSpecial, deliveryAccount, giveSpecialWithAccess](
                        auto args, bool credentials, AssignmentMode mode = AssignmentMode::Unique) {
                    const auto &computer = deliveryAccount(args.subspan(7));
                    MessageArguments details{{"address", computer.address}};
                    if (credentials) {
                        details.emplace("login", std::get<std::string>(args[8]));
                        details.emplace("password", std::get<std::string>(args[9]));
                    }
                    auto mission = newSpecial(args, {{"company", computer.company}}, std::move(details), mode);
                    mission.target = computer.address;
                    mission.links.push_back(computer.address);
                    mission.codes.push_back(grantCode(args.subspan(7)));
                    giveSpecialWithAccess(std::move(mission));
                    return ScriptValue{};
                };
                hosts.push_back({"assign_special_delivery", {Integer, Integer, Integer, String, String, String,
                        String, String, String, String}, Nil,
                        [assignDelivery](auto args) -> ScriptValue { return assignDelivery(args, false); }});
                if (capabilities.sceneLaunchPreparation) {
                    hosts.push_back({"assign_special_delivery_with_credentials", {Integer, Integer, Integer, String,
                            String, String, String, String, String, String}, Nil,
                            [assignDelivery](auto args) -> ScriptValue { return assignDelivery(args, true); }});
                    if (capabilities.repeatablePlayerAssignment) {
                        hosts.push_back({"assign_repeatable_special_delivery_with_credentials",
                                {Integer, Integer, Integer, String, String, String, String, String, String, String}, Nil,
                                [assignDelivery](auto args) { return assignDelivery(args, true, AssignmentMode::RepeatableAssignment); }});
                    }
                }
                if (capabilities.specialProgramDelivery) {
                    const auto newFileDelivery = [&, newSpecial, deliveryAccount](std::span<const ScriptValue> args,
                            bool includeCredentials, AssignmentMode mode = AssignmentMode::Unique) {
                        const auto &targetAddress = grantAddress(args[7]);
                        const auto *target = candidate.findComputer(targetAddress);
                        const auto &source = deliveryAccount(args.subspan(8));
                        require(target && targetAddress != source.address, "File delivery requires a separate target");
                        MessageArguments details{{"source", source.address}, {"target", targetAddress}, {"computer", target->name}};
                        if (includeCredentials) {
                            details.emplace("source_computer", source.name);
                            details.emplace("login", std::get<std::string>(args[9]));
                            details.emplace("password", std::get<std::string>(args[10]));
                        }
                        auto mission = newSpecial(args, {}, std::move(details), mode);
                        mission.links = {targetAddress, source.address};
                        mission.codes.push_back(grantCode(args.subspan(8)));
                        return mission;
                    };
                    const auto issueDelivery = [newFileDelivery, giveSpecialWithAccess, publishOffer](auto args,
                            bool includeCredentials, AssignmentMode mode = AssignmentMode::Unique) {
                        auto mission = newFileDelivery(args, includeCredentials, mode);
                        const auto id = mission.id;
                        if (std::get<std::string>(args[11]).empty()) giveSpecialWithAccess(std::move(mission));
                        else publishOffer(std::move(mission), args[11], args[12], args[13]);
                        return std::int64_t(id);
                    };
                    const std::vector<ScriptKind> deliveryArguments{Integer, Integer, Integer, String, String, String,
                        String, String, String, String, String, String, Integer, Integer};
                    hosts.push_back({"issue_special_program_delivery", deliveryArguments, Nil,
                            [issueDelivery](auto args) -> ScriptValue {
                        issueDelivery(args, false);
                        return {};
                    }});
                    if (capabilities.credentialedProgramDelivery) {
                        hosts.push_back({"issue_credentialed_program_delivery", deliveryArguments, Nil,
                                [issueDelivery](auto args) -> ScriptValue {
                            issueDelivery(args, true);
                            return {};
                        }});
                    }
                    if (capabilities.sceneFileDeposit) {
                        hosts.push_back({"assign_special_data_delivery", {Integer, Integer, Integer, String, String, String,
                                String, String, String, String, String}, Nil, [newFileDelivery, giveSpecialWithAccess](auto args) -> ScriptValue {
                            giveSpecialWithAccess(newFileDelivery(args, true));
                            return {};
                        }});
                    }
                    const auto contactTerms = [&](SessionMission &mission, auto args) {
                        const auto maximum = integer(args[0]);
                        require(!mission.contactTerms && maximum >= mission.payment, "Invalid special assignment Contact terms");
                        mission.contactTerms = SessionMissionContact{maximum, sceneText(args[1], 4096),
                            sceneText(args[2], 4096), sceneText(args[3], 4096)};
                    };
                    if (capabilities.repeatableProgramDelivery) {
                        hosts.push_back({"issue_repeatable_program_delivery", deliveryArguments, Integer,
                                [issueDelivery](auto args) -> ScriptValue {
                            return issueDelivery(args, false, AssignmentMode::RepeatableDelivery);
                        }});
                        if (capabilities.credentialedProgramDelivery) {
                            hosts.push_back({"issue_repeatable_credentialed_delivery", deliveryArguments, Integer,
                                    [issueDelivery](auto args) -> ScriptValue {
                                return issueDelivery(args, true, AssignmentMode::RepeatableDelivery);
                            }});
                        }
                        hosts.push_back({"special_mission_contact_terms", {Integer, Integer, String, String, String}, Nil,
                                [&, contactTerms](auto args) -> ScriptValue {
                            active();
                            const auto id = std::get<std::int64_t>(args[0]);
                            require(candidate.missionBoard && id > 0 && id <= UINT32_MAX,
                                    "Special assignment Contact requires a mission ID");
                            const auto assignment = std::ranges::find(candidate.missions, id, &SessionMission::id);
                            auto &offers = candidate.missionBoard->offers;
                            const auto offer = std::ranges::find(offers, id, [](const auto &row) { return row.mission.id; });
                            auto *mission = assignment != candidate.missions.end() ? &*assignment :
                                offer != offers.end() ? &offer->mission : nullptr;
                            require(mission && mission->specialMission, "Special assignment Contact requires a special mission");
                            contactTerms(*mission, args.subspan(1));
                            return {};
                        }});
                    }
                    hosts.push_back({"special_contact_terms", {Integer, Integer, String, String, String}, Nil,
                            [&, specialNumber, findSpecial, findOffer, contactTerms](auto args) -> ScriptValue {
                        const auto objective = specialNumber(args[0]);
                        require(candidate.missionBoard.has_value(), "Special assignment Contact requires a mission board");
                        const auto assignment = findSpecial(objective);
                        const auto offer = findOffer(objective);
                        auto *mission = assignment != candidate.missions.end() ? &*assignment :
                            offer != candidate.missionBoard->offers.end() ? &offer->mission : nullptr;
                        require(mission, "Special assignment Contact requires a mission");
                        contactTerms(*mission, args.subspan(1));
                        return {};
                    }});
                }
            }
            if (capabilities.specialExpiry) {
                hosts.push_back({"expire_special", {Integer}, Boolean, [&, specialNumber, findSpecial](auto args) -> ScriptValue {
                    const auto assignment = findSpecial(specialNumber(args[0]));
                    if (assignment == candidate.missions.end()) return false;
                    effects.expiredSpecialAssignments.push_back(assignment->id);
                    candidate.missions.erase(assignment);
                    return true;
                }});
            }
            if (capabilities.specialOffers) {
                if (capabilities.expireSpecialOffer) {
                    hosts.push_back({"expire_special_offer", {Integer}, Boolean, [&, specialNumber, findOffer](auto args) -> ScriptValue {
                        const auto number = specialNumber(args[0]);
                        require(candidate.missionBoard.has_value(), "Special offer expiry requires a mission board");
                        auto &offers = candidate.missionBoard->offers;
                        const auto offer = findOffer(number);
                        if (offer == offers.end()) return false;
                        offers.erase(offer);
                        return true;
                    }});
                }
                hosts.push_back({"offer_special", {Integer, Integer, Integer, String, String, String, String, String, Integer, Integer},
                        Nil, [newSpecial, publishOffer](auto args) -> ScriptValue {
                    auto mission = newSpecial(args);
                    mission.contactTerms = SessionMissionContact{mission.payment, {}, {}, {}};
                    publishOffer(std::move(mission), args[7], args[8], args[9]);
                    return {};
                }});
                const auto offeredSpecial = [&, specialNumber, findOffer](const ScriptValue &value) -> SessionMission & {
                    const auto number = specialNumber(value);
                    require(candidate.missionBoard.has_value(), "Special offer requires a mission board");
                    const auto offer = findOffer(number);
                    require(offer != candidate.missionBoard->offers.end(), "Unknown special offer");
                    return offer->mission;
                };
                hosts.push_back({"special_offer_link", {Integer, String}, Nil, [&, offeredSpecial](auto args) -> ScriptValue {
                    auto &links = offeredSpecial(args[0]).links;
                    require(links.size() < 256, "Special offer link list is full");
                    links.push_back(grantAddress(args[1]));
                    return {};
                }});
                hosts.push_back({"special_offer_code", {Integer, String, String, String}, Nil, [&, offeredSpecial](auto args) -> ScriptValue {
                    auto &codes = offeredSpecial(args[0]).codes;
                    require(codes.size() < 256, "Special offer code list is full");
                    codes.push_back(grantCode(args.subspan(1)));
                    return {};
                }});
            }
        }
        const auto specialAssignment = [&, specialNumber, findSpecial, finished](const ScriptValue &value, bool includeCompleted)
                -> const SessionMission * {
            const auto number = specialNumber(value);
            const auto assignment = findSpecial(number);
            if (assignment == candidate.missions.end()) return nullptr;
            require(candidate.progress.has_value(), "Special mission progress is unavailable");
            return includeCompleted || !finished(number) ? &*assignment : nullptr;
        };
        const auto pendingSpecial = [specialAssignment](const ScriptValue &value) {
            return specialAssignment(value, false);
        };
        if (capabilities.readSettlementContact || (capabilities.deliveryClaim && capabilities.deferredReply)) {
            const auto *name = capabilities.sceneRepeatableSettlement ? "repeatable_special_assignment_contact" : "special_assignment_contact";
            const bool includeCompleted = capabilities.sceneRepeatableSettlement || capabilities.completedSpecialWithdrawal;
            hosts.push_back({name, {Integer}, String,
                    [specialAssignment, includeCompleted](auto args) -> ScriptValue {
                        const auto *assignment = specialAssignment(args[0], includeCompleted);
                        return assignment ? assignment->contact : std::string{};
                    }});
        }
        if (capabilities.completedSpecialWithdrawal) {
            hosts.push_back({"withdraw_completed_special", {Integer}, Boolean,
                    [&, specialNumber, findSpecial, finished](auto args) -> ScriptValue {
                const auto number = specialNumber(args[0]);
                const auto assignment = findSpecial(number);
                if (assignment == candidate.missions.end() || !candidate.progress || !finished(number)) return false;
                candidate.missions.erase(assignment);
                return true;
            }});
        }
        struct SpecialAward {
            std::int32_t payment;
            std::optional<std::int32_t> uplink, neuromancer;
        };
        const auto settleSpecial = [&](const SessionMission &assignment, SpecialAward award,
                                       const ScriptValue &receiptKey) {
            const auto id = assignment.id;
            const auto number = *assignment.specialMission;
            const auto receipt = sceneText(receiptKey, 127);
            candidate.randomSeed = random.state();
            auto settled = preparePlayerBalanceChange(content, candidate, award.payment, receipt, cancellation);
            if (award.uplink)
                settled = prepareRatingChange(content, settled, PlayerActor{}, RatingScore::Uplink, *award.uplink, cancellation);
            std::erase_if(settled.missions, [id](const auto &mission) { return mission.id == id; });
            settled.progress->completedObjectives.insert(number);
            if (award.neuromancer)
                settled = prepareRatingChange(content, settled, PlayerActor{}, RatingScore::Neuromancer, *award.neuromancer, cancellation);

            // Recovery callers still borrow the current computer and scheduler.
            candidate.account = std::move(settled.account);
            candidate.missionBoard = std::move(settled.missionBoard);
            candidate.missions = std::move(settled.missions);
            candidate.mail = std::move(settled.mail);
            candidate.messages = std::move(settled.messages);
            candidate.progress = std::move(settled.progress);
            candidate.uplinkRating = settled.uplinkRating;
            candidate.neuromancerRating = settled.neuromancerRating;
            candidate.creditRating = settled.creditRating;
            candidate.randomSeed = settled.randomSeed;
            random = SessionRandom(candidate.randomSeed);
        };
        const auto completeSpecial = [specialAssignment, settleSpecial](auto args, bool includeCompleted) -> ScriptValue {
            const auto *assignment = specialAssignment(args[0], includeCompleted);
            if (!assignment) return false;
            const auto difficulty = static_cast<std::int32_t>(assignment->difficulty);
            const auto moralScore = std::get<bool>(args[1]) ? -difficulty : difficulty;
            settleSpecial(*assignment, {assignment->payment, difficulty, moralScore}, args[2]);
            return true;
        };
        const bool repeatableSettlement = capabilities.sceneRepeatableSettlement;
        hosts.push_back({repeatableSettlement ? "complete_repeatable_special" : "complete_special", {Integer, Boolean, String}, Boolean,
                [completeSpecial, repeatableSettlement](auto args) -> ScriptValue { return completeSpecial(args, repeatableSettlement); }});
        if (capabilities.repeatableSpecialAssignments) {
            hosts.push_back({"complete_repeatable_special", {Integer, Boolean, String}, Boolean,
                    [completeSpecial](auto args) -> ScriptValue { return completeSpecial(args, true); }});
        }
        if (const auto *claim = capabilities.deliveryClaim ? &*capabilities.deliveryClaim : nullptr) {
            const auto description = [&, claim](const SessionMission &assignment) {
                const auto wording = std::ranges::find(claim->draft.claims, assignment.id, &MissionClaim::mission);
                return wording != claim->draft.claims.end() ? wording->description :
                    formatSessionText(content, "en", assignment.description);
            };
            if (capabilities.deferredReply) {
                const auto savedAssignment = [specialAssignment, includeCompleted = capabilities.completedSpecialWithdrawal]
                        (const ScriptValue &number) {
                    return specialAssignment(number, includeCompleted);
                };
                hosts.push_back({"special_assignment_description", {Integer}, String,
                        [savedAssignment, description](auto args) -> ScriptValue {
                    const auto *assignment = savedAssignment(args[0]);
                    return assignment ? description(*assignment) : std::string{};
                }});
                hosts.push_back({"special_assignment_link_count", {Integer}, Integer, [pendingSpecial](auto args) -> ScriptValue {
                    const auto *assignment = pendingSpecial(args[0]);
                    return assignment ? std::int64_t(assignment->links.size()) : 0;
                }});
                hosts.push_back({"special_assignment_link", {Integer, Integer}, String, [pendingSpecial](auto args) -> ScriptValue {
                    const auto *assignment = pendingSpecial(args[0]);
                    const auto index = integer(args[1]);
                    require(assignment && index >= 0 && static_cast<std::size_t>(index) < assignment->links.size(),
                            "Special assignment link is out of range");
                    return assignment->links[index];
                }});
                if (capabilities.replyScope) {
                    hosts.push_back({"special_assignment_target", {Integer}, String, [pendingSpecial](auto args) -> ScriptValue {
                        const auto *assignment = pendingSpecial(args[0]);
                        return assignment ? assignment->target : std::string{};
                    }});
                }
            } else {
                hosts.push_back({"special_delivery_claim", {Integer}, String,
                        [&, claim, pendingSpecial, description](auto args) -> ScriptValue {
                    const auto *assignment = pendingSpecial(args[0]);
                    if (!assignment || assignment->contact != claim->recipient || assignment->links.size() != 1)
                        return std::string{};
                    if (!legacyDeliveryClaim) legacyDeliveryClaim = activateLegacyDeliveryClaim(content, cancellation);
                    const std::array<ScriptValue, 2> facts{claim->draft.body, description(*assignment)};
                    const auto matches = std::get<bool>(legacyDeliveryClaim->invoke("matches", facts, cancellation));
                    return matches ? assignment->links.front() : std::string{};
                }});
            }
        }
        if (capabilities.specialAward) {
            hosts.push_back({"complete_special_award", {Integer, Integer, Integer, Integer, String}, Boolean,
                    [pendingSpecial, settleSpecial](auto args) -> ScriptValue {
                const auto *assignment = pendingSpecial(args[0]);
                if (!assignment) return false;
                const auto payment = integer(args[1]);
                require(payment >= 0, "Special mission award must be nonnegative");
                const auto uplink = integer(args[2]);
                const auto neuromancer = integer(args[3]);
                settleSpecial(*assignment,
                    {payment, uplink == 0 ? std::nullopt : std::optional(uplink),
                     neuromancer == 0 ? std::nullopt : std::optional(neuromancer)},
                    args[4]);
                return true;
            }});
        }
    }
    if (capabilities.inspectInfection || capabilities.agentPersonalDelivery || capabilities.specialProgramDelivery) {
        hosts.push_back({"campaign_computer_address", {String}, String, [&](auto args) -> ScriptValue {
            const auto *computer = computerNamed(args[0]);
            return computer ? computer->address : std::string{};
        }});
    }
    if (capabilities.inspectInfection) {
        const auto computer = [&](const ScriptValue &address) -> const SessionComputer & {
            active();
            const auto *found = candidate.findComputer(std::get<std::string>(address));
            require(found, "Campaign computer is unavailable");
            return *found;
        };
        hosts.push_back({"campaign_infection_version", {String}, Number, [computer](auto args) -> ScriptValue {
            return double(computer(args[0]).revelationVersion.value_or(-1.0f));
        }});
        if (capabilities.inspectDisruption) {
            hosts.push_back({"campaign_computer_running", {String}, Boolean, [computer](auto args) -> ScriptValue {
                return computer(args[0]).running;
            }});
            hosts.push_back({"campaign_deletion_pending", {String}, Boolean, [&, computer](auto args) -> ScriptValue {
                const auto *host = candidate.findHost(computer(args[0]).address);
                require(host && host->files, "Campaign deletion history is unavailable");
                return host->files->formatted();
            }});
        }
    }
    if (capabilities.inspectDelivery) {
        const auto bank = [&](std::string_view address) -> const FileBank * {
            const auto *computer = candidate.findComputer(address);
            const auto *host = candidate.findHost(address);
            return computer && (capabilities.campaignDeliveryBank || computer->layout == ComputerLayout::FileServer) &&
                host && host->files ?
                &*host->files : nullptr;
        };
        const auto file = [&, bank](auto args) -> const FileInstance * {
            active();
            const auto *source = bank(std::get<std::string>(args[0]));
            const auto slot = integer(args[1]);
            require(source && slot >= 0 && static_cast<std::size_t>(slot) < source->entries().size(),
                    "Delivery file slot is unavailable");
            return source->at(slot);
        };
        hosts.push_back({"delivery_bank_address", {String}, String, [&, bank](auto args) -> ScriptValue {
            if (capabilities.campaignDeliveryBank) {
                const auto *computer = computerNamed(args[0]);
                return computer && bank(computer->address) ? computer->address : std::string{};
            }
            active();
            const auto &name = std::get<std::string>(args[0]);
            require(!name.empty() && name.size() <= 63 && name.find('\0') == name.npos, "Invalid delivery computer name");
            if (!candidate.companyWorld) return std::string{};
            auto matches = candidate.companyWorld->computers | std::views::filter([&](const auto &computer) {
                return computer.name == name && bank(computer.address);
            });
            auto match = matches.begin();
            if (match == matches.end()) return std::string{};
            const auto &address = match->address;
            return ++match == matches.end() ? address : std::string{};
        }});
        hosts.push_back({"delivery_slot_count", {String}, Integer, [&, bank](auto args) -> ScriptValue {
            active();
            const auto *source = bank(std::get<std::string>(args[0]));
            return source ? static_cast<std::int64_t>(source->entries().size()) : std::int64_t{-1};
        }});
        hosts.push_back({"delivery_slot_title", {String, Integer}, String, [file](auto args) -> ScriptValue {
            const auto *entry = file(args);
            return entry ? entry->data.title : std::string{};
        }});
        hosts.push_back({"delivery_slot_size", {String, Integer}, Integer, [file](auto args) -> ScriptValue {
            const auto *entry = file(args);
            require(entry, "Delivery file slot is empty");
            return static_cast<std::int64_t>(entry->data.size);
        }});
        hosts.push_back({"delivery_slot_encryption", {String, Integer}, Integer, [file](auto args) -> ScriptValue {
            const auto *entry = file(args);
            require(entry, "Delivery file slot is empty");
            return static_cast<std::int64_t>(entry->data.encrypted);
        }});
    }
    if (const auto *attachment = capabilities.replyAttachment) {
        const auto attachedFile = [&active, attachment]() -> const FileData & {
            active();
            require(attachment->has_value(), "Campaign reply has no attached file");
            return **attachment;
        };
        hosts.push_back({"attachment_present", {}, Boolean, [&active, attachment](auto) -> ScriptValue {
            active();
            return attachment->has_value();
        }});
        hosts.push_back({"attachment_title", {}, String, [attachedFile](auto) -> ScriptValue {
            return attachedFile().title;
        }});
        hosts.push_back({"attachment_type", {}, Integer, [attachedFile](auto) -> ScriptValue {
            return std::int64_t(attachedFile().type);
        }});
        hosts.push_back({"attachment_version", {}, Number, [attachedFile](auto) -> ScriptValue {
            return double(attachedFile().version);
        }});
    }
    if (capabilities.campaignTraceEvidence) {
        const auto selected = content.behavior(behavior);
        if (selected.requirements.contains("campaign-state-text-v1")) {
            const auto owner = selected.provider.substr(0, selected.provider.find(':'));
            hosts.push_back({"legacy_jury_bank", {}, String, [&, owner](auto) -> ScriptValue {
                active();
                std::string address;
                for (unsigned part = 1; part <= 4; ++part) {
                    const auto bytes = static_cast<std::uint64_t>(
                        candidate.campaignState.get(owner, "jury-bank-" + std::to_string(part)).value_or(0));
                    for (unsigned shift = 0; shift < 48; shift += 8) {
                        const auto byte = static_cast<char>((bytes >> shift) & 0xff);
                        if (byte == 0) return address;
                        address.push_back(byte);
                    }
                }
                return address;
            }});
        }
        const auto logBank = [&](const ScriptValue &value) -> AccessLogBank * {
            active();
            if (!candidate.companyWorld) return nullptr;
            auto &computers = candidate.companyWorld->computers;
            auto entry = std::ranges::find(computers, std::get<std::string>(value), &SessionComputer::address);
            return entry != computers.end() && entry->logs ? &*entry->logs : nullptr;
        };
        const auto logSlot = [&](const AccessLogBank *bank, const ScriptValue &value) {
            const auto slot = integer(value);
            require(bank && slot >= 0 && std::size_t(slot) < bank->entries().size(), "Unknown campaign log slot");
            return std::size_t(slot);
        };
        hosts.push_back({"campaign_person_text", {Integer, String}, String, [&](auto args) -> ScriptValue {
            active();
            const auto *person = candidate.findPerson(positive(args[0]));
            const auto &field = std::get<std::string>(args[1]);
            if (field == "name") return person ? person->name : std::string{};
            require(field == "home", "Unknown campaign person field");
            const auto *home = person ? sceneHome(person->name) : nullptr;
            return home ? home->address : std::string{};
        }});
        hosts.push_back({"campaign_log_count", {String}, Integer, [logBank](auto args) -> ScriptValue {
            const auto *bank = logBank(args[0]);
            return bank ? std::int64_t(bank->entries().size()) : -1;
        }});
        hosts.push_back({"campaign_log_integer", {String, Integer, String}, Integer, [logBank, logSlot](auto args) -> ScriptValue {
            const auto *bank = logBank(args[0]);
            const auto slot = logSlot(bank, args[1]);
            const auto &visible = bank->entries()[slot].visible;
            const auto &field = std::get<std::string>(args[2]);
            if (field == "type") return visible ? std::int64_t(visible->type) : 0;
            require(field == "suspicious", "Unknown campaign log field");
            return visible ? std::int64_t(visible->suspicious) : 0;
        }});
        hosts.push_back({"campaign_trace_log", {String, Integer, Integer}, String, [&, logBank, logSlot](auto args) -> ScriptValue {
            const auto *bank = logBank(args[0]);
            const auto slot = logSlot(bank, args[1]);
            const auto &log = bank->entries()[slot].visible;
            require(log.has_value(), "Cannot trace an invisible campaign log");
            LogTraceRule rule(content, cancellation);
            auto trace = rule.trace(candidate, log->source, std::get<std::string>(args[0]), log->date, integer(args[2]));
            effects.computerLogsChanged |= !trace.banks.empty();
            for (auto &edit : trace.banks) {
                auto &computers = candidate.companyWorld->computers;
                auto entry = std::ranges::find(computers, edit.address, &SessionComputer::address);
                require(entry != computers.end() && entry->logs, "Campaign trace returned an unavailable log bank");
                entry->logs = std::move(edit.bank);
            }
            return std::move(trace.endpoint);
        }});
        hosts.push_back({"campaign_clear_suspicion", {String, Integer}, Nil, [&, logBank, logSlot](auto args) -> ScriptValue {
            auto *bank = logBank(args[0]);
            const auto slot = logSlot(bank, args[1]);
            bank->setSuspicious(slot, 0);
            effects.computerLogsChanged = true;
            return {};
        }});
        hosts.push_back({"campaign_has_news", {Integer, String, String}, Boolean, [&](auto args) -> ScriptValue {
            active();
            const auto type = integer(args[0]);
            const auto &first = std::get<std::string>(args[1]);
            const auto &second = std::get<std::string>(args[2]);
            return candidate.news && std::ranges::any_of(*candidate.news, [&](const auto &story) {
                return story.type == type && story.data1 == first && story.data2 == second;
            });
        }});
    }
    if (capabilities.specialDelivery) {
        const auto companyAt = [&](const ScriptValue &value) -> const SessionCompany & {
            active();
            const auto slot = positive(value);
            require(candidate.companyWorld && slot <= candidate.companyWorld->companies.size(), "Unknown scene company index");
            return candidate.companyWorld->companies[slot - 1];
        };
        hosts.push_back({"company_count", {}, Integer, [&](auto) -> ScriptValue {
            active();
            return std::int64_t(candidate.companyWorld ? candidate.companyWorld->companies.size() : 0);
        }});
        hosts.push_back({"company_index", {Integer}, Integer, [&, companyAt, order = std::vector<std::size_t>()](auto args) mutable -> ScriptValue {
            (void)companyAt(args[0]);
            const auto &companies = candidate.companyWorld->companies;
            if (order.size() != companies.size())
                order = plotTargetOrder(content, companies, &SessionCompany::nativeName, cancellation);
            return std::int64_t(order[positive(args[0]) - 1] + 1);
        }});
        hosts.push_back({"company_name", {Integer}, String, [companyAt](auto args) -> ScriptValue {
            return std::string(companyAt(args[0]).nativeName());
        }});
        hosts.push_back({"company_type", {Integer}, Integer, [companyAt](auto args) -> ScriptValue {
            return std::int64_t(companyAt(args[0]).type);
        }});
        hosts.push_back({"delivery_wordlist", {}, String, [&](auto) -> ScriptValue {
            active();
            require(capabilities.sceneSource && capabilities.sceneSource->read, "Delivery password data is unavailable");
            const auto bytes = capabilities.sceneSource->read("data/wordlist.txt");
            return std::string(bytes.begin(), bytes.end());
        }});
    }
    std::vector<std::size_t> scenePeople, sceneComputers;
    if (capabilities.scenePersonAssignment) {
        const auto actor = [&](const ScriptValue &arg) -> const SessionActorReference & {
            active();
            const auto position = positive(arg);
            require(candidate.actorWorld && position <= scenePeople.size(), "Unknown scene person index");
            return candidate.actorWorld->order[scenePeople[position - 1]];
        };
        const auto computer = [&](const ScriptValue &arg) -> const SessionComputer & {
            active();
            const auto position = positive(arg);
            require(candidate.companyWorld && position <= sceneComputers.size(), "Unknown scene computer index");
            return candidate.companyWorld->computers[sceneComputers[position - 1]];
        };
        hosts.push_back({"scene_person_count", {}, Integer, [&](auto) -> ScriptValue {
            active();
            require(candidate.actorWorld.has_value(), "Scene person index is unavailable");
            const auto &order = candidate.actorWorld->order;
            if (scenePeople.size() != order.size())
                scenePeople = plotTargetOrder(content, order, [&](const auto &actor) {
                    return candidate.actorFacts(actor)->name;
                }, cancellation);
            return std::int64_t(scenePeople.size());
        }});
        hosts.push_back({"scene_person_id", {Integer}, Integer, [actor](auto args) -> ScriptValue {
            const auto *person = std::get_if<PersonActor>(&actor(args[0]));
            return person ? std::int64_t(person->person) : std::int64_t(0);
        }});
        hosts.push_back({"scene_person_targetable", {Integer}, Boolean, [&, actor](auto args) -> ScriptValue {
            const auto &ref = actor(args[0]);
            if (const auto *person = std::get_if<PersonActor>(&ref))
                return candidate.findPerson(person->person)->targetable;
            if (const auto *mailbox = std::get_if<MailboxActor>(&ref)) {
                const auto &companies = candidate.companyWorld->companies;
                return std::ranges::find(companies, mailbox->company, &SessionCompany::name)->mailboxTargetable;
            }
            return false;
        }});
        hosts.push_back({"scene_person_status", {Integer}, Integer, [&, actor](auto args) -> ScriptValue {
            const auto status = candidate.actorFacts(actor(args[0]))->status;
            require(status.has_value(), "Scene person status is unavailable");
            return std::int64_t(*status);
        }});
        hosts.push_back({"scene_person_has_home", {Integer}, Boolean, [&](auto args) -> ScriptValue {
            return sceneHome(scenePerson(args[0]).name) != nullptr;
        }});
        hosts.push_back({"create_scene_person", {}, Integer, [&](auto) -> ScriptValue {
            active();
            candidate.randomSeed = random.state();
            auto created = preparePersonCreation(content, candidate, *capabilities.sceneSource, PersonKind::Ordinary, cancellation);
            candidate = std::move(created.state);
            random = SessionRandom(candidate.randomSeed);
            return std::int64_t(created.person);
        }});
        hosts.push_back({"scene_computer_count", {}, Integer, [&](auto) -> ScriptValue {
            active();
            require(candidate.companyWorld.has_value(), "Scene computer index is unavailable");
            const auto &computers = candidate.companyWorld->computers;
            if (sceneComputers.size() != computers.size())
                sceneComputers = plotTargetOrder(content, computers, &SessionComputer::name, cancellation);
            return std::int64_t(sceneComputers.size());
        }});
        hosts.push_back({"scene_computer_text", {Integer, String}, String, [&candidate, computer](auto args) -> ScriptValue {
            const auto &entry = computer(args[0]);
            const auto &field = std::get<std::string>(args[1]);
            if (field == "name") return entry.name;
            if (field == "company") return std::string(candidate.nativeCompanyName(entry.company));
            require(field == "address", "Unknown scene computer field");
            return entry.address;
        }});
        hosts.push_back({"scene_computer_type", {Integer}, Integer, [computer](auto args) -> ScriptValue {
            return std::int64_t(computer(args[0]).security.type);
        }});
        hosts.push_back({"scene_computer_available", {Integer}, Boolean, [&, computer](auto args) -> ScriptValue {
            const auto &entry = computer(args[0]);
            const auto *host = candidate.findHost(entry.address);
            return entry.running && host && host->targetable == true;
        }});
        if (!content.behavior(behavior).requirements.contains("campaign-state-text-v1")) {
            hosts.push_back({"scene_address_chunk", {String, Integer}, Integer, [&, grantAddress](auto args) -> ScriptValue {
                active();
                const auto &address = grantAddress(args[0]);
                const auto chunk = positive(args[1]);
                require(chunk <= 4, "Unknown scene address chunk");
                constexpr std::size_t chunkSize = 6;
                const auto start = (chunk - 1) * chunkSize;
                std::int64_t value = 0;
                for (std::size_t i = 0; i < chunkSize && start + i < address.size(); ++i)
                    value |= std::int64_t(static_cast<unsigned char>(address[start + i])) << (8 * i);
                return value;
            }});
        }
        hosts.push_back({"create_scene_public_bank", {String}, String, [&](auto args) -> ScriptValue {
            active();
            candidate.randomSeed = random.state();
            auto created = preparePublicBank(content, candidate, std::get<std::string>(args[0]), *capabilities.sceneSource, cancellation);
            candidate = std::move(created.state);
            random = SessionRandom(candidate.randomSeed);
            return std::move(created.address);
        }});
    }
    if (capabilities.sceneSource) {
        const auto capturedDeliveryServer = [&](std::string_view address) -> std::pair<SessionComputer &, FileBank &> {
            active();
            require(candidate.companyWorld.has_value(), "Program delivery requires a computer world");
            auto &computers = candidate.companyWorld->computers;
            const auto computer = std::ranges::find(computers, address, &SessionComputer::address);
            auto host = std::ranges::find(candidate.hosts, address, &SessionHost::address);
            require(computer != computers.end() && computer->layout == ComputerLayout::FileServer &&
                        host != candidate.hosts.end() && host->files,
                    "Program delivery requires a file server with a captured bank");
            return {*computer, *host->files};
        };
        const auto deliveryServer = [capturedDeliveryServer](std::string_view address) {
            auto captured = capturedDeliveryServer(address);
            require(captured.first.running, "Program delivery requires a running file server");
            return captured;
        };
        hosts.push_back({"delivery_server", {String}, String, [&, capturedDeliveryServer, deliveryServer](auto args) -> ScriptValue {
            active();
            const auto &company = std::get<std::string>(args[0]);
            candidate.randomSeed = random.state();
            auto result = prepareFileServer(content, candidate, company, *capabilities.sceneSource, cancellation);
            candidate.hosts = std::move(result.state.hosts);
            candidate.companyWorld = std::move(result.state.companyWorld);
            random = SessionRandom(result.state.randomSeed);
            const auto &server = (capabilities.offlineDeliveryServer ? capturedDeliveryServer(result.address)
                                                                   : deliveryServer(result.address)).first;
            require(server.company == company, "Delivery server belongs to a different company");
            return std::move(result.address);
        }});
        const auto sceneDeliveryBank = [&, capturedDeliveryServer, deliveryServer](std::string_view address) -> FileBank & {
            return (capabilities.sceneLaunchPreparation ? capturedDeliveryServer(address) : deliveryServer(address)).second;
        };
        hosts.push_back({"format_delivery_bank", {String}, Nil, [sceneDeliveryBank](auto args) -> ScriptValue {
            sceneDeliveryBank(std::get<std::string>(args[0])).format();
            return {};
        }});
        const auto placeProgram = [](FileBank &bank, auto args) {
            const auto size = integer(args[2]);
            const auto version = std::get<double>(args[3]);
            require(size > 0 && std::isfinite(version) && version >= 0 && version <= 1000, "Invalid delivery program size or version");
            return bank.insert({std::get<std::string>(args[1]), 2, size, 0, 0, static_cast<float>(version), integer(args[4])}).has_value();
        };
        hosts.push_back({"delivery_program", {String, String, Integer, Number, Integer}, Nil, [deliveryServer, placeProgram](auto args) -> ScriptValue {
            require(std::get<double>(args[3]) != 0, "Invalid delivery program size or version");
            auto &bank = deliveryServer(std::get<std::string>(args[0])).second;
            require(placeProgram(bank, args), "Program does not fit the delivery bank");
            return {};
        }});
        if (capabilities.credentialedProgramDelivery) {
            hosts.push_back({"try_delivery_program", {String, String, Integer, Number, Integer}, Boolean,
                    [sceneDeliveryBank, placeProgram](auto args) -> ScriptValue {
                return placeProgram(sceneDeliveryBank(std::get<std::string>(args[0])), args);
            }});
        }
        using AccountAdmission = SessionComputer::AccountAdmission;
        const auto addDeliveryAccount = [&, deliveryServer, capturedDeliveryServer](auto args, AccountAdmission admission) -> ScriptValue {
            const auto &address = std::get<std::string>(args[0]);
            auto &computer = (capabilities.offlineDeliveryAccount ? capturedDeliveryServer(address) : deliveryServer(address)).first;
            computer.addAccount({std::get<std::string>(args[1]), std::get<std::string>(args[2]), integer(args[3])}, admission);
            effects.computersChanged = true;
            return {};
        };
        hosts.push_back({"delivery_account", {String, String, String, Integer}, Nil,
                [addDeliveryAccount](auto args) { return addDeliveryAccount(args, AccountAdmission::UniqueName); }});
        if (capabilities.repeatableProgramDelivery) {
            hosts.push_back({"append_delivery_account", {String, String, String, Integer}, Nil,
                    [addDeliveryAccount](auto args) { return addDeliveryAccount(args, AccountAdmission::AppendFileServer); }});
        }
    }
    if (capabilities.sceneFileDeposit) {
        hosts.push_back({"campaign_computer_company", {String}, String, [&](auto args) -> ScriptValue {
            active();
            const auto *computer = candidate.findComputer(std::get<std::string>(args[0]));
            require(computer, "File deposit requires a captured computer");
            return std::string(candidate.nativeCompanyName(computer->company));
        }});
        hosts.push_back({"deposit_mission_data", {String, String, Integer, Integer}, Nil, [&](auto args) -> ScriptValue {
            active();
            const auto &address = std::get<std::string>(args[0]);
            const auto host = std::ranges::find(candidate.hosts, address, &SessionHost::address);
            require(host != candidate.hosts.end() && host->files && candidate.findComputer(address),
                    "Mission data requires a captured computer and bank");
            FileData file{std::get<std::string>(args[1]), 1, integer(args[2]), integer(args[3]), 0, 1.0f, 0};
            require(file.size > 0, "Mission data must occupy memory");
            auto &bank = *host->files;
            if (!bank.findPlacement(file)) bank.grow(bank.memory().size() + static_cast<std::size_t>(file.size));
            require(bank.insert(std::move(file)).has_value(), "Cannot place mission data");
            effects.computersChanged = true;
            return {};
        }});
    }
    if (capabilities.recovery) {
        hosts.push_back({"running_shutdown", {}, Boolean, [&](auto) -> ScriptValue {
            active();
            return capabilities.recovery == PlotRecoveryPhase::RunningShutdown;
        }});
        if (capabilities.recoveryPhaseQuery) {
            hosts.push_back({"recovery_phase", {}, String, [&](auto) -> ScriptValue {
                active();
                return recoveryPhaseName(*capabilities.recovery);
            }});
        }
    }
    if (capabilities.launchVersion > 0.0f || capabilities.sceneInfectionNews) {
        hosts.push_back({"infection_attempts", {}, Integer, [&](auto) -> ScriptValue {
            active();
            return candidate.plotInfectionAttempts ? std::int64_t(*candidate.plotInfectionAttempts) : std::int64_t(-1);
        }});
    }
    if (auto *target = capabilities.programComputer) {
        if (capabilities.launchVersion > 0.0f) {
            const std::span systems = capabilities.programSecurity ? capabilities.programSecurity->systems
                                                                   : target->security.systems;
            hosts.push_back({"infection_systems", {}, Integer, [&, systems](auto) -> ScriptValue {
                active();
                return std::int64_t(systems.size());
            }});
            hosts.push_back({"infection_running_systems", {}, Integer, [&, systems](auto) -> ScriptValue {
                active();
                return runningSystems(systems);
            }});
            const auto launchInfection = [&, target](bool succeeded, unsigned mask) {
                active();
                require(candidate.campaignPrograms && target->revelationVersion == 0.0f && !launched,
                        "Console infection launch requires a known clean computer");
                launched = true;
                if (candidate.plotInfectionAttempts) ++*candidate.plotInfectionAttempts;
                if (!succeeded) return;
                recordInfection(candidate, *target, capabilities.launchVersion);
                applyInfectionEffects(candidate, *target, mask);
                effects.revelationReleases += observeInfection(content, candidate, &schedule, target->address, random, cancellation);
                effects.computersChanged = true;
            };
            if (capabilities.explicitInfectionEffects) {
                hosts.push_back({"launch_infection_effects", {Boolean, Integer}, Nil, [launchInfection](auto args) -> ScriptValue {
                    launchInfection(std::get<bool>(args[0]), infectionEffects(args[1]));
                    return {};
                }});
            } else {
                hosts.push_back({"launch_infection", {Boolean, Boolean}, Nil, [launchInfection](auto args) -> ScriptValue {
                    launchInfection(std::get<bool>(args[0]), std::get<bool>(args[1]) ? legacyInfectionEffects : 0);
                    return {};
                }});
            }
            std::vector headlineArgs{String, String};
            if (capabilities.infectionHeadlines) headlineArgs.push_back(Boolean);
            hosts.push_back({"infection_news", std::move(headlineArgs), Nil, [&, target](auto args) -> ScriptValue {
                active();
                require(launched && !launchReported, "Infection news requires one unreported launch");
                launchReported = true;
                appendInfectionNews(*target, args);
                return {};
            }});
        }
        if (capabilities.recordTracer) {
            const auto recordTracer = [&, target] {
                active();
                candidate.plotTracerAddress = target->address;
            };
            hosts.push_back({"record_tracer", {}, Nil, [recordTracer](auto) -> ScriptValue {
                recordTracer();
                return {};
            }});
            if (capabilities.installTracer) {
                hosts.push_back({"install_tracer", {}, Nil, [&, target, recordTracer](auto) -> ScriptValue {
                    require(!tracerInstalled, "Cannot install the tracer twice in one program execution");
                    recordTracer();
                    tracerInstalled = true;
                    auto host = std::ranges::find(candidate.hosts, target->address, &SessionHost::address);
                    if (host == candidate.hosts.end() || !host->files) return {};
                    auto &bank = *host->files;
                    const auto occupied = std::ranges::count_if(bank.entries(), [](const auto &entry) { return entry.has_value(); });
                    // Native scans physical slots below the occupied count, so holes can leave a copy visible.
                    const auto slots = std::span(bank.entries()).first(static_cast<std::size_t>(occupied));
                    const auto copy = std::ranges::find_if(slots, [](const auto &entry) {
                        return entry && entry->data.title == "RevelationTracer";
                    });
                    if (copy != slots.end()) bank.erase((*copy)->id);
                    return {};
                }});
            }
        }
        hosts.push_back({"infection_version", {}, Number, [&, target](auto) -> ScriptValue {
            active();
            return double(target->revelationVersion.value_or(-1));
        }});
        hosts.push_back({"disinfect", {}, Nil, [&, target](auto) -> ScriptValue {
            active();
            require(target->revelationVersion > 0.0f, "Program disinfection requires a known infection");
            if (candidate.plotInfections) {
                removeTrackedInfectionRows(*candidate.plotInfections, target->address);
                candidate.randomSeed = random.state();
                runPlotRecovery(content, candidate, &schedule, target->address, *target->revelationVersion,
                                PlotRecoveryPhase::Program, cancellation);
                random = SessionRandom(candidate.randomSeed);
            }
            target->revelationVersion = 0.0f;
            effects.computersChanged = true;
            return {};
        }});
    }
    if (capabilities.readTracer) {
        hosts.push_back({"tracer_address", {}, String, [&](auto) -> ScriptValue {
            active();
            return candidate.plotTracerAddress.value_or("");
        }});
    }
    if (capabilities.infections) {
        hosts.push_back({"track_infection", {String, Number}, Nil, [&](auto a) -> ScriptValue {
            active();
            const auto &address = std::get<std::string>(a[0]);
            const auto version = std::get<double>(a[1]);
            require(candidate.campaignPrograms && candidate.companyWorld &&
                    std::isfinite(version) && version > 0 && version <= 1000,
                    "Invalid plot infection");
            const auto stored = static_cast<float>(version);
            const auto target = std::ranges::find(candidate.companyWorld->computers, address, &SessionComputer::address);
            require(stored > 0 && target != candidate.companyWorld->computers.end() &&
                    (target->revelationVersion == 0.0f || target->revelationVersion == stored),
                    "Plot infection requires a computer with a known version");
            const bool started = target->revelationVersion == 0.0f;
            recordInfection(candidate, *target, stored);
            if (started) effects.revelationReleases += observeInfection(content, candidate, &schedule, address, random, cancellation);
            effects.computersChanged = true;
            return {};
        }});
    }
    if (capabilities.sceneInfectionLaunch) {
        hosts.push_back({"count_infection_attempt", {}, Nil, [&](auto) -> ScriptValue {
            active();
            require(candidate.campaignPrograms.has_value(), "Infection attempt requires an initialized campaign");
            if (candidate.plotInfectionAttempts) ++*candidate.plotInfectionAttempts;
            return {};
        }});
        const auto infectComputer = [&](auto args, unsigned mask) -> const SessionComputer * {
            active();
            const auto &address = std::get<std::string>(args[0]);
            const auto version = std::get<double>(args[1]);
            require(candidate.campaignPrograms && candidate.companyWorld && std::isfinite(version) &&
                        version > 0 && version <= 1000,
                    "Invalid scene infection");
            const auto stored = static_cast<float>(version);
            require(stored > 0, "Invalid stored scene infection version");
            auto &computers = candidate.companyWorld->computers;
            const auto target = std::ranges::find(computers, address, &SessionComputer::address);
            require(target != computers.end() && target->revelationVersion.has_value(),
                    "Scene infection requires a computer with a known version");
            if (*target->revelationVersion > 0.0f) return nullptr;
            recordInfection(candidate, *target, stored);
            applyInfectionEffects(candidate, *target, mask);
            effects.computerLogsChanged |= (mask & InfectionEffects::clearLogs) != 0;
            effects.revelationReleases += observeInfection(content, candidate, &schedule, address, random, cancellation);
            effects.computersChanged = true;
            return &*target;
        };
        const auto explicitEffects = capabilities.explicitInfectionEffects;
        const auto effectsArgument = explicitEffects ? Integer : Boolean;
        const auto mask = [explicitEffects](const ScriptValue &value) {
            if (explicitEffects) return infectionEffects(value);
            return std::get<bool>(value) ? legacyInfectionEffects : 0;
        };
        hosts.push_back({explicitEffects ? "infect_computer_effects" : "infect_computer",
                {String, Number, effectsArgument}, Boolean, [infectComputer, mask](auto args) -> ScriptValue {
            return infectComputer(args, mask(args[2])) != nullptr;
        }});
        if (capabilities.sceneInfectionNews) {
            std::vector infectionArgs{String, Number, effectsArgument, String, String};
            if (capabilities.infectionHeadlines) infectionArgs.push_back(Boolean);
            hosts.push_back({explicitEffects ? "infect_computer_effects_with_news" : "infect_computer_with_news",
                    std::move(infectionArgs), Boolean,
                    [&, infectComputer, mask](auto args) -> ScriptValue {
                const auto *target = infectComputer(args, mask(args[2]));
                if (!target) return false;
                appendInfectionNews(*target, args.subspan(3));
                return true;
            }});
        }
    }
    if (capabilities.sceneInfectionTarget) {
        hosts.push_back({"choose_infection_target", {Integer}, String, [&](auto args) -> ScriptValue {
            active();
            const auto mask = integer(args[0]);
            require(candidate.campaignPrograms && (mask == 2 || mask == 6),
                    "Invalid campaign infection target mask");
            return runPlotTransmissionRule(content, candidate, mask, random, capabilities.sceneSource, cancellation,
                                           effects.revelationReleases);
        }});
    }
    if (capabilities.sceneFaithDispatch) {
        hosts.push_back({"tracked_infection_count", {}, Integer, [&](auto) -> ScriptValue {
            active();
            return candidate.plotInfections ? std::int64_t(candidate.plotInfections->size()) : 0;
        }});
        hosts.push_back({"run_tracked_faith", {Integer, Number}, Nil, [&](auto args) -> ScriptValue {
            active();
            const auto index = positive(args[0]);
            const auto version = std::get<double>(args[1]);
            require(candidate.plotInfections && index <= candidate.plotInfections->size() &&
                        std::isfinite(version) && version >= 0 && version <= std::numeric_limits<float>::max(),
                    "Invalid campaign Faith target or version");
            const auto address = (*candidate.plotInfections)[index - 1];
            candidate.randomSeed = random.state();
            const auto result = invokePlotProgram(content, candidate, &schedule,
                {address, "Faith", static_cast<float>(version), {}, true}, cancellation);
            require(result.has_value(), "No selected Faith program rule");
            effects.merge(result->effects);
            random = SessionRandom(candidate.randomSeed);
            return {};
        }});
    }
    std::optional<std::vector<PersonId>> agents;
    const auto cohort = [&]() -> const std::vector<PersonId> & {
        active();
        require(candidate.actorWorld && candidate.population, "Unknown plot Agent cohort");
        if (!agents) {
            const auto &order = candidate.actorWorld->order;
            const auto traversal = plotTargetOrder(content, order, [&](const auto &actor) {
                return candidate.actorFacts(actor)->name;
            }, cancellation);
            agents.emplace();
            for (const auto i : traversal) {
                const auto *actor = std::get_if<PersonActor>(&order[i]);
                if (actor && candidate.findPerson(actor->person)->agent) agents->push_back(actor->person);
            }
        }
        return *agents;
    };
    const auto agent = [&](const ScriptValue &index) -> const SessionPerson & {
        const auto &people = cohort();
        const auto position = positive(index);
        require(position <= people.size(), "Unknown plot Agent index");
        return *candidate.findPerson(people[position - 1]);
    };
    if (capabilities.agentPersonalDelivery) {
        hosts.push_back({"agent_alias", {Integer}, String, [&](auto args) -> ScriptValue {
            return agent(args[0]).agent->handle;
        }});
    }
    if (capabilities.agentActions) {
        const auto personalHost = [&](const SessionPerson &person) -> SessionHost * {
            const auto *computer = candidate.findComputer(person.localHost);
            const auto host = std::ranges::find(candidate.hosts, person.localHost, &SessionHost::address);
            return computer && computer->layout == ComputerLayout::PlotPersonal && computer->company == person.name &&
                   host != candidate.hosts.end() && host->files ? &*host : nullptr;
        };
        if (capabilities.agentPersonalAddress) {
            hosts.push_back({"agent_personal_address", {Integer}, String, [&, personalHost](auto args) -> ScriptValue {
                const auto *host = personalHost(agent(args[0]));
                return host ? host->address : std::string{};
            }});
        }
        hosts.push_back({"connect_agent", {Integer, String}, Nil, [&](auto args) -> ScriptValue {
            const auto id = agent(args[0]).id;
            const auto &address = std::get<std::string>(args[1]);
            require(candidate.findComputer(address), "Agent connection requires a captured computer");
            candidate.randomSeed = random.state();
            auto connected = prepareNpcConnection(content, candidate, id, address, *capabilities.sceneSource, cancellation);
            candidate = std::move(connected.state);
            random = SessionRandom(candidate.randomSeed);
            effects.agentConnectionsChanged = true;
            effects.computerLogsChanged = true;
            return {};
        }});
        const bool optionalDeposit = capabilities.optionalAgentFileDeposit;
        hosts.push_back({optionalDeposit ? "try_deposit_agent_file" : "deposit_agent_file",
                {Integer, String, Integer, Integer, Number, Integer}, optionalDeposit ? Boolean : Nil,
                [&, personalHost, optionalDeposit](auto args) -> ScriptValue {
            auto *host = personalHost(agent(args[0]));
            require(host, "File deposit requires the Agent's personal computer");
            const auto size = integer(args[2]);
            const auto encryption = integer(args[3]);
            const auto version = std::get<double>(args[4]);
            const auto growth = integer(args[5]);
            require(size > 0 && growth >= 0 &&
                        static_cast<std::size_t>(growth) <= FileBank::maxCapacity - host->files->memory().size() &&
                        encryption >= 0 && std::isfinite(version) && version > 0 && version <= 1000,
                    "Invalid Agent file metadata or bank capacity");
            auto bank = *host->files;
            bank.grow(bank.memory().size() + growth);
            const auto file = bank.insert({std::get<std::string>(args[1]), 1, size,
                                           encryption, 0, static_cast<float>(version), 0});
            require(file || optionalDeposit, "Cannot place the Agent's file");
            *host->files = std::move(bank);
            if (optionalDeposit) return file.has_value();
            return {};
        }});
    }
    if (capabilities.savedPersonNames && capabilities.scenePersonAssignment) {
        hosts.push_back({"remember_scene_person_name", {String, Integer}, Nil, [&](auto args) -> ScriptValue {
            const auto &role = roles.role(args[0]);
            if (std::get<std::int64_t>(args[1]) == 0) {
                candidate.plotPersonNames.erase(role);
            } else {
                roles.rememberPersonName(role, scenePerson(args[1]).name);
            }
            return {};
        }});
    }
    if (capabilities.savedPersonNames && capabilities.campaignTraceEvidence) {
        hosts.push_back({"campaign_saved_person", {String, Integer}, Integer, [&](auto args) -> ScriptValue {
            if (const auto *name = roles.savedPersonName(args[0])) {
                const auto *person = roles.personByName(*name);
                return person ? std::int64_t(person->id) : std::int64_t(0);
            }
            const auto id = std::get<std::int64_t>(args[1]);
            return id > 0 && id <= std::numeric_limits<PersonId>::max() ? id : std::int64_t(0);
        }});
    }
    addAgentNewsHosts(hosts, capabilities, roles, appendNews, agent);
    if (capabilities.roles) {
        hosts.push_back({"remember_agent", {String, Integer}, Nil, [&](auto a) -> ScriptValue {
            const auto &role = roles.role(a[0]);
            const auto &person = agent(a[1]);
            require(candidate.campaignPrograms.has_value(), "Plot state is unavailable");
            require(candidate.plotAgents.contains(role) || candidate.plotAgents.size() < maxPlotRoles,
                    "Plot role table is full");
            candidate.plotAgents.insert_or_assign(role, person.id);
            if (capabilities.snapshotAgentNames && capabilities.savedPersonNames)
                roles.rememberPersonName(role, person.name);
            return {};
        }});
        hosts.push_back({"remembered_agent", {String}, Integer, [&](auto a) -> ScriptValue {
            const auto found = candidate.plotAgents.find(roles.role(a[0]));
            if (found == candidate.plotAgents.end()) return std::int64_t(0);
            const auto &people = cohort();
            const auto position = std::ranges::find(people, found->second);
            require(position != people.end(), "Remembered Agent is outside the current cohort");
            return std::int64_t(position - people.begin() + 1);
        }});
    }
    if (capabilities.personalComputers) {
        hosts.push_back({"agent_count", {}, Integer, [&](auto) -> ScriptValue { return std::int64_t(cohort().size()); }});
        hosts.push_back({"agent_name", {Integer}, String, [&](auto a) -> ScriptValue { return agent(a[0]).name; }});
        hosts.push_back({"agent_status", {Integer}, Integer, [&](auto a) -> ScriptValue {
            const auto facts = candidate.actorFacts(PersonActor{agent(a[0]).id});
            require(facts->status.has_value(), "Unknown plot Agent status");
            return std::int64_t(*facts->status);
        }});
        hosts.push_back({"agent_uplink_score", {Integer}, Integer, [&](auto a) -> ScriptValue {
            const auto &score = agent(a[0]).ratings.uplinkScore;
            require(score.has_value(), "Unknown plot Agent score");
            return std::int64_t(*score);
        }});
        if (capabilities.agentStatusChanges) {
            const auto setStatus = [&](PersonId id, std::int32_t status) {
                candidate = preparePersonStatus(content, candidate, *capabilities.sceneSource, PersonActor{id}, status, cancellation);
                random = SessionRandom(candidate.randomSeed);
                effects.agentStatusChanged = true;
            };
            hosts.push_back({"set_agent_status", {Integer, Integer}, Nil, [&, setStatus](auto a) -> ScriptValue {
                const auto id = agent(a[0]).id;
                const auto status = integer(a[1]);
                candidate.randomSeed = random.state();
                setStatus(id, status);
                return {};
            }});
            if (capabilities.randomPersonStatus) {
                hosts.push_back({"set_random_person_status", {Integer}, Integer, [&, setStatus](auto a) -> ScriptValue {
                    active();
                    const auto status = integer(a[0]);
                    candidate.randomSeed = random.state();
                    NpcDispatchObservation selection;
                    prepareNpcInvestigator(content, candidate, *capabilities.sceneSource, selection, cancellation);
                    setStatus(selection.investigator, status);
                    if (selection.created && agents) agents->push_back(selection.investigator);
                    return std::int64_t(selection.investigator);
                }});
            }
        }
        const auto compatibleHome = [&](std::string_view owner, const SessionComputer *computer) {
            return computer && computer->company == owner && computer->address != "127.0.0.1" &&
                (!candidate.initializedWorld || !candidate.initializedWorld->role(computer->address)) &&
                computer->security.type == 16 && !computer->highSecurity &&
                (!computer->layout || computer->layout == ComputerLayout::PlotPersonal);
        };
        const auto openHome = [compatibleHome](const SessionPerson &person, const SessionComputer *computer) {
            return compatibleHome(person.name, computer) && !computer->siteNotice;
        };
        if (capabilities.inspectAgentHome) {
            hosts.push_back({"agent_home_available", {Integer}, Boolean, [&, openHome](auto a) -> ScriptValue {
                const auto &person = agent(a[0]);
                return candidate.findHost(person.localHost) &&
                    openHome(person, candidate.findComputer(person.localHost));
            }});
        }
        if (capabilities.closeAgentHome) {
            constexpr unsigned discardFiles = 1, discardLogs = 2, discardRecords = 4;
            constexpr unsigned discardRecentHacks = 8, discardMail = 16, clearInfection = 32, retainTracking = 64;
            constexpr unsigned legacyClosure = discardFiles | discardLogs | discardRecords |
                discardRecentHacks | discardMail | clearInfection;
            const auto closeHome = [&, compatibleHome](std::string_view owner, std::string_view address,
                    std::span<const ScriptValue> text, unsigned mask) -> ScriptValue {
                if (!candidate.companyWorld) return false;
                auto &computers = candidate.companyWorld->computers;
                const auto computer = std::ranges::find(computers, address, &SessionComputer::address);
                const auto host = std::ranges::find(candidate.hosts, address, &SessionHost::address);
                if (host == candidate.hosts.end() || !compatibleHome(owner, computer != computers.end() ? &*computer : nullptr))
                    return false;
                SessionComputer::SiteNotice notice{sceneText(text[0], 127), sceneText(text[1], 127), sceneText(text[2], 4096)};
                if (computer->siteNotice && *computer->siteNotice != notice) return false;
                SessionComputer closed;
                closed.address = computer->address;
                closed.name = computer->name;
                closed.company = computer->company;
                closed.security = {16, 0, 1, {}};
                const auto atHome = [&](const auto &row) { return row.computer == host->address; };
                require((mask & discardMail) || std::ranges::none_of(candidate.personalMail, atHome),
                        "Closing an Agent home with personal mail requires retiring its rows");
                closed.siteNotice = std::move(notice);
                if (mask & discardLogs) closed.logs.emplace();
                else closed.logs = std::move(computer->logs);
                if (!(mask & discardRecords)) closed.records = std::move(computer->records);
                if (mask & clearInfection) {
                    closed.revelationVersion = 0.0f;
                    if (candidate.plotInfections && !(mask & retainTracking))
                        std::erase(*candidate.plotInfections, host->address);
                } else {
                    closed.revelationVersion = computer->revelationVersion;
                    closed.revelationDate = computer->revelationDate;
                }
                *computer = std::move(closed);
                host->targetable = false;
                if (mask & discardFiles) host->files = FileBank{};
                if (mask & discardRecentHacks) host->recentHacks = {};
                if (mask & discardMail) std::erase_if(candidate.personalMail, atHome);
                effects.computersChanged = true;
                effects.computerLogsChanged |= (mask & discardLogs) != 0;
                return true;
            };
            const auto closureMask = [](const ScriptValue &value, bool canRetainTracking) {
                const auto mask = integer(value);
                const auto allowed = legacyClosure | (canRetainTracking ? retainTracking : 0);
                require(mask >= 0 && static_cast<unsigned>(mask) <= allowed &&
                            (!(mask & retainTracking) || (mask & clearInfection)),
                        "Invalid Agent home closure effects");
                return static_cast<unsigned>(mask);
            };
            if (capabilities.savedAgentHome) {
                hosts.push_back({"close_saved_agent_home", {String, Integer, String, String, String}, Boolean,
                    [&, closeHome, closureMask](auto args) -> ScriptValue {
                        const auto mask = closureMask(args[1], capabilities.retainHomeTracking);
                        if (const auto *name = roles.savedPersonName(args[0])) {
                            const auto *home = sceneHome(*name);
                            return home ? closeHome(*name, home->address, args.subspan(2), mask) : ScriptValue{false};
                        }
                        const auto *person = roles.personForRole(args[0]);
                        return person ? closeHome(person->name, person->localHost, args.subspan(2), mask) : ScriptValue{false};
                    }});
                hosts.push_back({"remembered_agent_by_name", {String}, Integer, [&](auto args) -> ScriptValue {
                    const auto *person = roles.agentBySavedName(args[0]);
                    if (!person) return std::int64_t(0);
                    const auto &people = cohort();
                    const auto position = std::ranges::find(people, person->id);
                    return position == people.end() ? std::int64_t(0) : std::int64_t(position - people.begin() + 1);
                }});
            }
            if (capabilities.agentHomeEffects) {
                hosts.push_back({"close_agent_home_effects", {Integer, Integer, String, String, String}, Boolean,
                    [&, closeHome, closureMask](auto args) -> ScriptValue {
                        const auto &person = agent(args[0]);
                        return closeHome(person.name, person.localHost, args.subspan(2), closureMask(args[1], false));
                    }});
            } else {
                hosts.push_back({"close_agent_home", {Integer, String, String, String}, Boolean,
                    [&, closeHome](auto args) -> ScriptValue {
                        const auto &person = agent(args[0]);
                        return closeHome(person.name, person.localHost, args.subspan(1), legacyClosure);
                    }});
            }
            hosts.push_back({"campaign_site_visited", {}, Boolean, [&](auto) -> ScriptValue {
                active();
                return readPlotSiteVisit(content, candidate.campaignState, cancellation);
            }});
            hosts.push_back({"gateway_has_file", {String}, Boolean, [&](auto args) -> ScriptValue {
                active();
                const auto &title = std::get<std::string>(args[0]);
                require(!title.empty() && title.size() <= 127 && title.find('\0') == title.npos, "Invalid gateway file title");
                return std::ranges::any_of(candidate.gateway.files.entries(), [&](const auto &file) {
                    return file && file->data.title == title;
                });
            }});
        }
        hosts.push_back({"protect_agent_home", {Integer, String, Integer, Integer}, String, [&, openHome](auto a) -> ScriptValue {
            const auto &person = agent(a[0]);
            const auto &password = std::get<std::string>(a[1]);
            const auto difficulty = integer(a[2]);
            const auto capacity = integer(a[3]);
            require(!password.empty() && password.size() <= 63 && difficulty >= 0 && capacity >= 0 &&
                    static_cast<std::size_t>(capacity) <= FileBank::maxCapacity, "Invalid personal computer protection");
            require(candidate.companyWorld.has_value(), "Unknown personal computer world");
            auto &computers = candidate.companyWorld->computers;
            const auto computer = std::ranges::find(computers, person.localHost, &SessionComputer::address);
            const auto host = std::ranges::find(candidate.hosts, person.localHost, &SessionHost::address);
            require(host != candidate.hosts.end() &&
                    openHome(person, computer != computers.end() ? &*computer : nullptr),
                    "Agent has no compatible personal computer");
            if (!host->files) host->files.emplace(capacity);
            computer->passwordChallenge = SessionPasswordChallenge{password, difficulty};
            computer->layout = ComputerLayout::PlotPersonal;
            effects.computersChanged = true;
            return computer->address;
        }});
    }
    struct Notice {
        SessionActorReference recipient;
        MailResponse message;
        MailGrants grants;
        std::optional<FileData> attachment;
        bool published = false;
    };
    std::vector<Notice> notices;
    const auto publishNotice = [&](Notice &delivery) {
        active();
        if (!delivery.grants.links.empty() || !delivery.grants.codes.empty()) {
            if (std::holds_alternative<PlayerActor>(delivery.recipient)) effects.playerGrants = true;
            else effects.agentGrants = true;
        }
        appendActorNotice(candidate, delivery.recipient, std::move(delivery.message), std::move(delivery.grants),
                          std::move(delivery.attachment));
        delivery.published = true;
    };
    const auto notice = [&](const ScriptValue &value) -> Notice & {
        active();
        const auto position = positive(value);
        require(position <= notices.size() && !notices[position - 1].published, "Unknown or published plot notice");
        return notices[position - 1];
    };
    const auto stageNotice = [&](const ScriptValue &receiver, MailResponse message) {
        require(!message.sender.empty() && message.sender.size() <= 127 && message.sender != "PLAYER" && notices.size() < 256,
                "Invalid plot notice sender or capacity");
        SessionActorReference recipient = PlayerActor{};
        if (std::get<std::int64_t>(receiver) != 0) recipient = PersonActor{agent(receiver).id};
        notices.push_back({std::move(recipient), std::move(message), {}, {}});
        return static_cast<std::int64_t>(notices.size());
    };
    if (capabilities.notices || capabilities.recordVictory) {
        hosts.push_back({"notice", {Integer, String, String, String, String}, Integer, [&](auto a) -> ScriptValue {
            active();
            require(capabilities.notices || std::get<std::int64_t>(a[0]) == 0,
                    "Recovery notices require the Player recipient");
            return stageNotice(a[0], {std::get<std::string>(a[1]), sceneText(a[2], 127), sceneText(a[3], 127),
                                     sceneText(a[4], 16383)});
        }});
    }
    if (capabilities.orderedReplyNotices || capabilities.orderedRecoveryNotices) {
        hosts.push_back({"publish_notice", {Integer}, Nil, [&](auto args) -> ScriptValue {
            auto &last = notice(args[0]);
            for (auto &delivery : notices) {
                if (!delivery.published) publishNotice(delivery);
                if (&delivery == &last) break;
            }
            return {};
        }});
    }
    if (capabilities.notices) {
        if (capabilities.closeAgentHome || capabilities.campaignContact) {
            hosts.push_back({"campaign_player_notice", {String, String, String, String, Integer}, Integer,
                    [&](auto args) -> ScriptValue {
                active();
                MessageArguments names{{"player", candidate.profile.registration.name}};
                if (std::get<std::int64_t>(args[4]) != 0) names.emplace("alias", agent(args[4]).agent->handle);
                return stageNotice(std::int64_t{0}, {std::get<std::string>(args[0]), sceneText(args[1], 127),
                    sceneText(args[2], 127), sceneText(args[3], 16383, std::move(names))});
            }});
        }
        if (capabilities.campaignDataNotice) {
            hosts.push_back({"campaign_data_notice", {String, String, String, String, Integer}, Integer,
                    [&](auto args) -> ScriptValue {
                active();
                const auto units = positive(args[4]);
                return stageNotice(std::int64_t{0}, {std::get<std::string>(args[0]), sceneText(args[1], 127),
                    sceneText(args[2], 127), sceneText(args[3], 16383,
                        {{"player", candidate.profile.registration.name}, {"units", std::int64_t(units)}})});
            }});
        }
        if (capabilities.campaignDeliveryReceipt) {
            hosts.push_back({"campaign_delivery_receipt", {String, String, String, String, String, Integer, String, Integer},
                    Integer, [&](auto args) -> ScriptValue {
                active();
                MessageArguments details{{"coverage_kind", std::get<std::string>(args[4])},
                    {"coverage", std::get<std::int64_t>(args[5])}, {"reader", std::get<std::string>(args[6])},
                    {"payment", std::get<std::int64_t>(args[7])}};
                return stageNotice(std::int64_t{0}, {std::get<std::string>(args[0]), sceneText(args[1], 127),
                    sceneText(args[2], 127), sceneText(args[3], 16383, std::move(details))});
            }});
        }
        if (capabilities.agentPersonalDelivery) {
            hosts.push_back({"deliver_agent_mail", {Integer, String, Integer, String, String, String}, Integer,
                    [&](auto args) -> ScriptValue {
                const auto &person = agent(args[0]);
                const auto &address = std::get<std::string>(args[1]);
                const auto id = positive(args[2]);
                auto row = candidate.personalMail.end();
                if (!address.empty()) {
                    row = findMail(address, id);
                    require(address == person.localHost && row != candidate.personalMail.end(), "Unknown Agent mail row");
                    if (!row->pending()) return std::int64_t{0};
                }
                const auto &alias = person.agent->handle;
                const auto staged = stageNotice(std::int64_t{0}, {"Agent " + alias,
                    sceneText(args[3], 127, {{"alias", alias}}), sceneText(args[4], 127), sceneText(args[5], 16383)});
                if (row != candidate.personalMail.end()) {
                    effects.personalMailDeliveries.push_back({row->computer, row->id});
                    row->retirePending(MailStatus::Sent);
                }
                return staged;
            }});
        }
        if (capabilities.personalMailDelivery) {
            hosts.push_back({"send_personal_mail", {String, Integer, Integer, String, String}, Integer,
                    [&](auto args) -> ScriptValue {
                active();
                const auto found = findMail(std::get<std::string>(args[0]), positive(args[1]));
                require(found != candidate.personalMail.end(), "Unknown queued personal message");
                if (!found->pending()) return std::int64_t{0};
                const auto staged = stageNotice(args[2], {std::get<std::string>(args[3]), sceneText(args[4], 127),
                                                          found->subject, found->body});
                effects.personalMailDeliveries.push_back({found->computer, found->id});
                found->retirePending(MailStatus::Sent);
                return staged;
            }});
        }
        if (capabilities.noticePrograms) {
            hosts.push_back({"notice_attach_program", {Integer, String, Integer, Number, Integer}, Nil,
                    [&](auto a) -> ScriptValue {
                auto &delivery = notice(a[0]);
                require(std::holds_alternative<PlayerActor>(delivery.recipient), "Plot attachments require a Player notice");
                const auto size = integer(a[2]);
                const auto version = std::get<double>(a[3]);
                require(size > 0 && std::isfinite(version) && version > 0 && version <= 1000,
                        "Invalid notice program size or version");
                FileData program{std::get<std::string>(a[1]), 2, size, 0, 0, static_cast<float>(version), integer(a[4])};
                program.validate();
                delivery.attachment = std::move(program);
                return {};
            }});
        }
        hosts.push_back({"notice_link", {Integer, String}, Nil, [&](auto a) -> ScriptValue {
            auto &links = notice(a[0]).grants.links;
            require(links.size() < 256, "Plot notice link list is full");
            links.push_back(grantAddress(a[1]));
            return {};
        }});
        hosts.push_back({"notice_code", {Integer, String, String, String}, Nil, [&](auto a) -> ScriptValue {
            auto &codes = notice(a[0]).grants.codes;
            require(codes.size() < 256, "Plot notice code list is full");
            codes.push_back(grantCode(a.subspan(1)));
            return {};
        }});
    }
    std::optional<ScriptExtendedMath> math;
    if (capabilities.deliveryClaim || capabilities.sceneLaunchPreparation) {
        math.emplace();
        auto bindings = math->bindings();
        hosts.insert(hosts.end(), std::make_move_iterator(bindings.begin()), std::make_move_iterator(bindings.end()));
    }
    if (capabilities.revelationRelease) {
        hosts.push_back({"revelation_release", {}, Nil, [&](auto) -> ScriptValue {
            active();
            require(effects.revelationReleases == 0, "An outbreak observation already released Revelation");
            ++effects.revelationReleases;
            return {};
        }});
    }
    if (capabilities.campaignState)
        appendCampaignStateHosts(hosts, candidate.campaignState, content.behavior(behavior), active);
    auto instance = content.activate(behavior, std::move(hosts), cancellation);
    invoking = true;
    if (math) math->begin();
    auto result = instance->invoke(operation, arguments, cancellation);
    active();
    for (auto &delivery : notices)
        if (!delivery.published) publishNotice(delivery);
    candidate.randomSeed = random.state();
    return {std::move(result), effects, launched, tracerInstalled};
}
std::size_t observeInfection(const ContentSet &content, SessionState &candidate, WorldSchedule *schedule,
                      std::string_view address, SessionRandom &random, const ScriptCancellation &cancellation) {
    if (!content.providers().contains(outbreakTarget)) return 0;
    const auto selected = content.behavior(outbreakTarget);
    const bool outbreakState = selected.requirements.contains("plot-outbreak-v2");
    if (!outbreakState && !selected.requirements.contains("plot-outbreak-v1")) return 0;
    const auto &exports = selected.declaration.exports;
    using enum ScriptKind;
    require(schedule && !selected.declaration.stateSchema &&
            exports.size() == 1 && exports.contains("observe") &&
            exports.at("observe").arguments == std::vector{Integer, String, Integer, Integer} &&
            exports.at("observe").result == Nil, "Plot outbreak requires a schedule and stateless observe(date, address, active, attempts) -> nil");
    const std::array<ScriptValue, 4> args{std::int64_t(candidate.date), std::string(address),
        std::int64_t(candidate.plotInfections->size()),
        candidate.plotInfectionAttempts ? std::int64_t(*candidate.plotInfectionAttempts) : -1};
    candidate.randomSeed = random.state();
    const auto result = runPlot(content, outbreakTarget, "observe", candidate, *schedule, args,
                                {.campaignState = outbreakState,
                                 .revelationRelease = selected.requirements.contains("plot-outbreak-release-v1")},
                                cancellation);
    selectPlotSceneDispatch(content, *schedule, cancellation);
    random = SessionRandom(candidate.randomSeed);
    return result.effects.revelationReleases;
}
}
void PlotEffects::merge(const PlotEffects &other) {
    revelationReleases += other.revelationReleases;
    computersChanged |= other.computersChanged;
    playerGrants |= other.playerGrants;
    agentGrants |= other.agentGrants;
    agentStatusChanged |= other.agentStatusChanged;
    agentConnectionsChanged |= other.agentConnectionsChanged;
    computerLogsChanged |= other.computerLogsChanged;
    expiredSpecialAssignments.insert(expiredSpecialAssignments.end(),
        other.expiredSpecialAssignments.begin(), other.expiredSpecialAssignments.end());
    personalMailDeliveries.insert(personalMailDeliveries.end(),
        other.personalMailDeliveries.begin(), other.personalMailDeliveries.end());
}
namespace {
std::optional<PlotRun> invokePlotProgram(const ContentSet &content, SessionState &candidate, WorldSchedule *schedule,
                                        const PlotProgramInvocation &invocation, ScriptCancellation cancellation) {
    if (!content.providers().contains(programTarget)) return {};
    const auto selected = content.behavior(programTarget);
    const bool readsTraceFacts = selected.requirements.contains("plot-program-v5");
    const bool launch = readsTraceFacts || selected.requirements.contains("plot-program-v4");
    const bool tracer = launch || selected.requirements.contains("plot-program-v3");
    const bool supportsCleanup = tracer || selected.requirements.contains("plot-program-v2");
    if (!supportsCleanup && (!selected.requirements.contains("plot-program-v1") || invocation.sceneFaith)) return {};
    if (supportsCleanup && !schedule) return {};
    const auto &exports = selected.declaration.exports;
    using enum ScriptKind;
    const auto hasSignature = [&](const char *name, const std::vector<ScriptKind> &arguments) {
        const auto found = exports.find(name);
        return found != exports.end() && found->second.arguments == arguments && found->second.result == Nil;
    };
    const bool hasLegacyExecute = exports.contains("execute");
    const auto exportCount = readsTraceFacts && hasLegacyExecute ? 2u : 1u;
    require(schedule && !selected.declaration.stateSchema && exports.size() == exportCount &&
            (!hasLegacyExecute || hasSignature("execute", {Integer, String, String, Number, Integer})) &&
            (readsTraceFacts
                ? hasSignature("execute_facts", {Integer, String, String, Number, Boolean, Integer, Integer})
                : hasLegacyExecute),
            "Plot program requires a schedule and a stateless execute export matching its feature version");

    const auto &context = invocation.context;
    const std::array<ScriptValue, 7> args{std::int64_t(candidate.date), std::string(invocation.address),
        std::string(invocation.title), double(invocation.version),
        readsTraceFacts ? ScriptValue{context.tracing} : ScriptValue{legacyTracePhase(context)},
        std::int64_t(context.cursor), std::int64_t(context.lastHop)};
    const auto arguments = std::span(args).first(readsTraceFacts ? 7 : 5);
    SessionComputer *target = nullptr;
    if (supportsCleanup) {
        require(candidate.companyWorld.has_value(), "Program execution requires a computer world");
        auto &computers = candidate.companyWorld->computers;
        const auto found = std::ranges::find(computers, invocation.address, &SessionComputer::address);
        require(found != computers.end(), "Program computer is unavailable");
        target = &*found;
    }
    return runPlot(content, programTarget, readsTraceFacts ? "execute_facts" : "execute", candidate, *schedule, arguments,
                   {.programComputer = target, .programSecurity = invocation.context.liveComputer,
                    .recordTracer = tracer && !invocation.sceneFaith,
                    .installTracer = launch && !invocation.sceneFaith && selected.requirements.contains("plot-tracer-install-v1"),
                    .launchVersion = launch && candidate.campaignPrograms && !invocation.sceneFaith ? invocation.version : 0.0f,
                    .explicitInfectionEffects = selected.requirements.contains("campaign-infection-effects-v1"),
                    .infectionHeadlines = selected.requirements.contains("campaign-infection-headlines-v1")},
                   std::move(cancellation));
}
}
PlotProgramResult runPlotProgram(const ContentSet &content, SessionState &candidate, std::string_view address,
                                 const FileData &program, PlotSecurityContext context, ScriptCancellation cancellation) {
    auto *schedule = candidate.worldSchedule ? &*candidate.worldSchedule : nullptr;
    const auto result = invokePlotProgram(content, candidate, schedule, {address, program.title, program.version, context},
                                          cancellation);
    if (!result) return {};
    selectPlotSceneDispatch(content, *schedule, cancellation);
    return {.ran = true, .launchAttempted = result->launched, .tracerInstalled = result->tracerInstalled,
            .revelationReleases = result->effects.revelationReleases};
}
namespace {
constexpr std::string_view plotCompletionTarget = "hacker-elite:world.plot-scene-completion";

struct PreparedPlotScene {
    PlotEffects effects;
    bool queueChanged;
    bool hostsAdded;
};

struct PlotCompletionAdmission {
    std::string_view choice = "default";
    std::string_view owner = "hacker-elite";
    std::string_view provider;
};

PreparedPlotScene preparePlotScene(const ContentSet &content, SessionState &candidate, WorldSchedule &schedule,
                                  PlotScene scene, const CompanyWorldSource &source, ScriptCancellation cancellation,
                                  std::string_view rule = plotSceneTarget) {
    const auto selected = content.behavior(rule);
    const auto &exports = selected.declaration.exports;
    using enum ScriptKind;
    const auto sceneVersion = plotSceneVersion(selected.requirements);
    const bool specialDelivery = sceneVersion >= 26;
    const bool recoveryGate = sceneVersion >= 21;
    const bool sceneLaunchPreparation = sceneVersion >= 41;
    require(sceneVersion != 0 && !selected.declaration.stateSchema &&
            exports.size() == 1 && exports.contains("run") &&
            exports.at("run").arguments == std::vector{Integer, Integer, Integer} && exports.at("run").result == Nil,
            "Plot scene requires stateless run(date, act, scene) -> nil");
    const std::array<ScriptValue, 3> args{std::int64_t(candidate.date), std::int64_t(scene.act), std::int64_t(scene.scene)};
    if (!specialDelivery) candidate.plotPhase = scene;
    const auto nextSequence = schedule.nextSequence;
    const auto hostCount = candidate.hosts.size();
    auto result = runPlot(content, rule, "run", candidate, schedule, args,
                   {.personalComputers = sceneVersion >= 2,
                    .notices = sceneVersion >= 3,
                    .roles = sceneVersion >= 4,
                    .infections = sceneVersion >= 5,
                    .campaignState = true,
                    .sceneSource = sceneVersion >= 6 ? &source : nullptr,
                    .specialAssignments = sceneVersion >= 7,
                    .specialOffers = sceneVersion >= 8,
                    .agentStatusChanges = sceneVersion >= 9,
                    .computerLogs = sceneVersion >= 10,
                    .personalMail = sceneVersion >= 11,
                    .agentActions = sceneVersion >= 12,
                    .optionalAgentFileDeposit = selected.requirements.contains("plot-scene-try-agent-file-v1"),
                    .personalMailDelivery = sceneVersion >= 13,
                    .specialExpiry = sceneVersion >= 14,
                    .campaignVersions = sceneVersion >= 15,
                    .noticePrograms = sceneVersion >= 16,
                    .readFaction = sceneVersion >= 17,
                    .readPhase = sceneVersion >= 18,
                    .setPhase = specialDelivery,
                    .endingScene = sceneVersion >= 19 ? std::optional{scene} : std::nullopt,
                    .recordVictory = sceneVersion >= 20,
                    .readRecoveryGate = recoveryGate,
                    .armRecoveryGate = recoveryGate,
                    .sceneInfectionLaunch = sceneVersion >= 22,
                    .sceneInfectionTarget = sceneVersion >= 23,
                    .randomPersonStatus = sceneVersion >= 24,
                    .readSpecialAssignment = sceneVersion >= 25,
                    .readSettlementContact = sceneLaunchPreparation && selected.requirements.contains("special-assignment-contact-v1"),
                    .specialDelivery = specialDelivery,
                    .inspectAgentHome = sceneVersion >= 27,
                    .agentNews = sceneVersion >= 28,
                    .agentNameNews = selected.requirements.contains("plot-scene-agent-name-news-v1"),
                    .snapshotAgentNames = selected.requirements.contains("plot-agent-name-snapshot-v1"),
                    .savedPersonNames = selected.requirements.contains("plot-person-name-v1"),
                    .savedAgentAliases = selected.requirements.contains("saved-agent-alias-v1"),
                    .inquiryLogs = sceneVersion >= 29,
                    .agentPersonalAddress = sceneVersion >= 30,
                    .agentPersonalDelivery = sceneVersion >= 31,
                    .closeAgentHome = sceneVersion >= 32,
                    .agentHomeEffects = selected.requirements.contains("campaign-agent-home-effects-v1"),
                    .savedAgentHome = selected.requirements.contains("saved-agent-home-v1"),
                    .retainHomeTracking = selected.requirements.contains("saved-agent-home-v2"),
                    .sceneInfectionNews = sceneVersion >= 33,
                    .explicitInfectionEffects = selected.requirements.contains("campaign-infection-effects-v1"),
                    .infectionHeadlines = selected.requirements.contains("campaign-infection-headlines-v1"),
                    .publishVersionReport = sceneVersion >= 34,
                    .specialProgramDelivery = sceneVersion >= 35,
                    .repeatableProgramDelivery = selected.requirements.contains("repeatable-program-delivery-v1"),
                    .expireSpecialOffer = sceneVersion >= 36,
                    .sceneFileDeposit = sceneVersion >= 37,
                    .credentialedProgramDelivery = sceneVersion >= 38,
                    .scenePersonAssignment = sceneVersion >= 39,
                    .offlineDeliveryAccount = sceneVersion >= 40,
                    .offlineDeliveryServer = selected.requirements.contains("plot-scene-offline-delivery-v1"),
                    .sceneLaunchPreparation = sceneLaunchPreparation,
                    .repeatablePlayerAssignment = selected.requirements.contains("repeatable-special-v1"),
                    .sceneRepeatableSettlement = selected.requirements.contains("plot-scene-repeatable-award-v1"),
                    .sceneFaithDispatch = sceneLaunchPreparation && selected.requirements.contains("plot-scene-faith-v1"),
                    .calendarDate = selected.requirements.contains("plot-scene-calendar-v1")},
                   std::move(cancellation));
    return {std::move(result.effects),
            schedule.nextSequence != nextSequence,
            candidate.hosts.size() > hostCount};
}

PlotEffects completePlotScene(const ContentSet &content, WorldSchedule &schedule, PreparedPlotScene prepared,
                              const ScriptCancellation &cancellation, PlotCompletionAdmission admission = {},
                              std::string_view target = plotCompletionTarget) {
    std::string choice, provider;
    if (admission.choice == "default") {
        using enum ScriptKind;
        const auto selected = content.behavior(target);
        const auto &exports = selected.declaration.exports;
        const auto select = exports.find("select");
        require(selected.requirements.contains("plot-scene-completion-v1") && !selected.declaration.stateSchema &&
                    exports.size() == 1 && select != exports.end() && !select->second.optional &&
                    select->second.arguments == std::vector{Boolean} && select->second.result == String,
                "Invalid plot scene completion policy");
        auto rule = content.activate(target, {}, cancellation);
        const std::array<ScriptValue, 1> args{prepared.queueChanged};
        choice = std::get<std::string>(rule->invoke("select", args, cancellation));
        provider = selected.provider;
        admission = {choice, target.substr(0, target.find(':')), provider};
    }
    if (admission.choice == "selected") {
        selectPlotSceneDispatch(content, schedule, cancellation);
    } else if (!admission.choice.empty()) {
        const auto admissionRule = requirePackBehavior(admission.choice, admission.owner, admission.provider,
                                                       "Unavailable plot admission rule");
        applyPlotSceneAdmission(content, schedule, admissionRule, cancellation);
    } else {
        require(!prepared.queueChanged, "Plot scene queued effects require admission");
    }
    return std::move(prepared.effects);
}

class PlotSceneDispatch {
public:
    PlotSceneDispatch(const ContentSet &content, SessionState &candidate, WorldSchedule &schedule, const WorldEvent &event,
                      const CompanyWorldSource &source, ScriptCancellation cancellation, PlotScenePublisher publish)
        : _content(content), _candidate(candidate), _schedule(schedule), _scene(savedScene(event)),
          _owner(event.pack.owner), _source(source), _cancellation(std::move(cancellation)), _publish(std::move(publish)) {}

    void bind(std::vector<ScriptHostFunction> &actions, const ResolvedBehavior &handler) {
        using enum ScriptKind;
        actions.push_back({"plot_act", {}, Integer, [this](auto) { return std::int64_t(_scene.act); }});
        actions.push_back({"plot_scene", {}, Integer, [this](auto) { return std::int64_t(_scene.scene); }});
        if (handler.requirements.contains("plot-event-admission-v1")) {
            actions.push_back(packRuleOperation("select_plot_scene", Boolean, _owner, handler,
                "Unavailable plot scene rule", [this](std::string_view rule) {
                    prepare(rule);
                    return _prepared->queueChanged;
                }));
            actions.push_back({"complete_plot_scene", {String}, Nil, [this, provider = handler.provider](auto args) {
                return complete({std::get<std::string>(args[0]), _owner, provider});
            }});
            actions.push_back(packRuleOperation("complete_plot_scene_with_policy", Nil, _owner, handler,
                "Unavailable plot completion policy", [this](std::string_view policy) {
                    return complete({}, policy);
                }));
            return;
        }

        const ScriptHostFunction completion{"complete_plot_scene", {}, Nil, [this](auto) { return complete(); }};
        if (handler.requirements.contains("pack-plot-scene-rule-v1")) {
            actions.push_back(packRuleOperation("select_plot_scene", Nil, _owner, handler,
                "Unavailable plot scene rule", [this](std::string_view rule) { return prepare(rule); }));
            actions.push_back(completion);
            return;
        }

        actions.push_back({"run_plot_scene", {Integer, Integer}, Nil, [this, completion](auto args) {
            checkIdentity(args);
            return playLegacy(completion);
        }});
        actions.push_back({"apply", {}, Nil, [this, completion](auto) { return playLegacy(completion); }});
        if (handler.requirements.contains("plot-scene-effects-v1")) {
            actions.push_back({"prepare_plot_scene", {Integer, Integer}, Nil, [this](auto args) {
                checkIdentity(args);
                return prepare(legacyRule());
            }});
            actions.push_back(completion);
        }
    }

    bool applied() const {
        if (_prepared) throw ScriptError(ScriptFailure::Runtime, "Prepared plot scene was not completed");
        return _applied;
    }

private:
    static PlotScene savedScene(const WorldEvent &event) {
        const auto captured = event.plotScene();
        if (!captured) throw std::runtime_error("Plot dispatch requires a saved scene");
        return *captured;
    }

    void checkIdentity(std::span<const ScriptValue> args) const {
        if (std::get<std::int64_t>(args[0]) != _scene.act || std::get<std::int64_t>(args[1]) != _scene.scene)
            throw std::runtime_error("Plot dispatch requires the saved act and scene");
    }

    std::string legacyRule() const {
        std::array<std::string, 1> selection;
        const std::array<ScriptValue, 2> args{std::int64_t(_scene.act), std::int64_t(_scene.scene)};
        selectPackPolicyTargets(_content, "hacker-elite:world.plot-scene-compatibility",
                                "plot-scene-rule-selector-v1", selection, _cancellation, args);
        return std::move(selection.front());
    }

    ScriptValue prepare(std::string_view rule) {
        if (_applied || _prepared) throw std::runtime_error("Duplicate pack event effect");
        _prepared.emplace(preparePlotScene(_content, _candidate, _schedule, _scene, _source, _cancellation, rule));
        return {};
    }

    ScriptValue complete(PlotCompletionAdmission admission = {}, std::string_view policy = plotCompletionTarget) {
        if (!_prepared) throw std::runtime_error("Plot scene completion requires a prepared scene");
        auto effects = completePlotScene(_content, _schedule, std::move(*_prepared), _cancellation, admission, policy);
        _publish(effects, _prepared->hostsAdded);
        _prepared.reset();
        _applied = true;
        return {};
    }

    ScriptValue playLegacy(const ScriptHostFunction &completion) {
        invokeCheckedPackEffect(_content, "hacker-elite:world.plot-scene-legacy-dispatch",
                                "legacy-plot-scene-dispatch-v1", {
            {"prepare_plot_scene", {}, ScriptKind::Nil, [this](auto) { return prepare(legacyRule()); }},
            completion,
        }, _cancellation);
        if (!_applied) throw std::runtime_error("Legacy plot scene omitted its effect");
        return {};
    }

    const ContentSet &_content;
    SessionState &_candidate;
    WorldSchedule &_schedule;
    const PlotScene _scene;
    const std::string &_owner;
    const CompanyWorldSource &_source;
    ScriptCancellation _cancellation;
    PlotScenePublisher _publish;
    std::optional<PreparedPlotScene> _prepared;
    bool _applied = false;
};

} // namespace

std::function<bool()> bindPlotSceneEvent(std::string_view effect, std::vector<ScriptHostFunction> &actions,
    const ContentSet &content, SessionState &candidate, WorldSchedule &schedule, const WorldEvent &event,
    const ResolvedBehavior &handler, const CompanyWorldSource &source, ScriptCancellation cancellation,
    PlotScenePublisher publish) {
    if (effect != "plot-scene") return {};
    auto scene = std::make_shared<PlotSceneDispatch>(content, candidate, schedule, event, source,
                                                    std::move(cancellation), std::move(publish));
    scene->bind(actions, handler);
    return [scene = std::move(scene)] { return scene->applied(); };
}

PlotEffects runPlotScene(const ContentSet &content, SessionState &candidate, WorldSchedule &schedule,
                         PlotScene scene, const CompanyWorldSource &source, ScriptCancellation cancellation) {
    auto prepared = preparePlotScene(content, candidate, schedule, scene, source, cancellation);
    return completePlotScene(content, schedule, std::move(prepared), cancellation);
}
bool hasPlotReply(const ContentSet &content) {
    if (!content.providers().contains(replyTarget)) return false;
    const auto &requirements = content.behavior(replyTarget).requirements;
    return requirements.contains("plot-reply-v1") || requirements.contains("plot-reply-v2") ||
        requirements.contains("plot-reply-v3") || requirements.contains("plot-reply-v4") ||
        requirements.contains("plot-reply-v5") || requirements.contains("plot-reply-v6") ||
        requirements.contains("plot-reply-v7") || requirements.contains("plot-reply-v8") ||
        requirements.contains("plot-reply-v9") || requirements.contains("plot-reply-v10") ||
        requirements.contains("plot-reply-v11") || requirements.contains("plot-reply-v12") ||
        requirements.contains("plot-reply-v13") || requirements.contains("plot-reply-v14") ||
        requirements.contains("plot-reply-v15") || requirements.contains("plot-reply-v16") ||
        requirements.contains("plot-reply-v17") || requirements.contains("plot-reply-v18") ||
        requirements.contains("plot-reply-v19") || requirements.contains("plot-reply-v20") ||
        requirements.contains("plot-reply-v21") || requirements.contains("plot-reply-v22");
}
bool revelationReleased(const ContentSet &content, const SessionState &state,
                        const ScriptCancellation &cancellation) {
    using enum ScriptKind;
    constexpr auto target = "hacker-elite:world.revelation-release-fact";
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    const auto released = exports.find("released");
    require(selected.requirements.contains("revelation-release-fact-v1") && !selected.declaration.stateSchema &&
                exports.size() == 1 && released != exports.end() &&
                released->second.arguments.empty() && released->second.result == Boolean,
            "Invalid Revelation release fact contract");

    bool invoking = false;
    const auto marker = [&](std::string_view behavior) -> ScriptValue {
        require(invoking, "Revelation release facts require an active rule");
        const auto provider = content.providers().find(behavior);
        if (provider == content.providers().end()) return std::int64_t{0};
        const auto owner = std::string_view(provider->second).substr(0, provider->second.find(':'));
        return state.campaignState.get(owner, "revelation-released").value_or(0);
    };
    auto rule = content.activate(target, {
        {"outbreak_marker", {}, Integer, [&](auto) { return marker(outbreakTarget); }},
        {"scene_marker", {}, Integer, [&](auto) { return marker(plotSceneTarget); }},
    }, cancellation);
    invoking = true;
    return std::get<bool>(rule->invoke("released", {}, cancellation));
}
PlotMailRouting::PlotMailRouting(const ContentSet &content, ScriptCancellation cancellation)
    : _content(content), _cancellation(std::move(cancellation)) {}

PlotMailRouting::~PlotMailRouting() = default;

PlotMailRoute PlotMailRouting::choose(std::string_view recipient, bool contactAvailable) {
    using enum ScriptKind;
    constexpr auto target = "hacker-elite:world.plot-mail-routing";
    try {
        if (!_rule) {
            const auto selected = _content.behavior(target);
            const auto &exports = selected.declaration.exports;
            const auto entry = exports.find("route");
            require(!selected.declaration.stateSchema && exports.size() == 1 && entry != exports.end() &&
                        entry->second.arguments == std::vector{String, Boolean} && entry->second.result == String,
                    "Invalid campaign mail routing contract");
            _rule = _content.activate(target, {}, _cancellation);
        }
        const std::array<ScriptValue, 2> args{std::string(recipient), contactAvailable};
        const auto route = std::get<std::string>(_rule->invoke("route", args, _cancellation));
        if (route == "ordinary") return PlotMailRoute::Ordinary;
        if (route == "retain") return PlotMailRoute::Retain;
        if (route == "campaign" && contactAvailable) return PlotMailRoute::Campaign;
        throw std::runtime_error("Invalid campaign mail route");
    } catch (const ScriptError &error) {
        throw ScriptError(error.reason, "Campaign mail routing failed");
    }
}

bool PlotMailRouting::orderedReplies(bool mailSupportsAssignments) {
    const bool repliesSupportAssignments = _content.behavior(replyTarget).requirements.contains("plot-reply-v22");
    const std::array<ScriptValue, 2> args{mailSupportsAssignments, repliesSupportAssignments};
    auto rule = activatePlotReplyScope(_content, _cancellation);
    const auto ordered = std::get<bool>(rule->invoke("ordered", args, _cancellation));
    require(!ordered || (mailSupportsAssignments && repliesSupportAssignments),
            "Selected mail or reply provider does not support ordered campaign assignments");
    return ordered;
}

PlotReply runPlotReply(const ContentSet &content, SessionState &candidate, std::string_view recipient,
                       const SessionDraft &draft, ScriptCancellation cancellation, PlotReplyScope scope) {
    require(candidate.worldSchedule.has_value(), "Plot replies require a saved world schedule");
    const auto selected = content.behavior(replyTarget);
    const auto &exports = selected.declaration.exports;
    using enum ScriptKind;
    const bool orderedAssignments = selected.requirements.contains("plot-reply-v22");
    const bool completedSpecialWithdrawal = orderedAssignments || selected.requirements.contains("plot-reply-v21");
    const bool deliveryReceipt = completedSpecialWithdrawal || selected.requirements.contains("plot-reply-v20");
    const bool traceEvidence = deliveryReceipt || selected.requirements.contains("plot-reply-v19");
    const bool dataNotice = traceEvidence || selected.requirements.contains("plot-reply-v18");
    const bool orderedNotices = dataNotice || selected.requirements.contains("plot-reply-v17");
    const bool acceptsCampaignProgram = orderedNotices || selected.requirements.contains("plot-reply-v16");
    const bool campaignContact = acceptsCampaignProgram || selected.requirements.contains("plot-reply-v15");
    const bool controlsRouting = campaignContact || selected.requirements.contains("plot-reply-v14");
    const bool scopedDelivery = controlsRouting || selected.requirements.contains("plot-reply-v13");
    const bool specialAward = scopedDelivery || selected.requirements.contains("plot-reply-v12");
    const bool inspectDisruption = specialAward || selected.requirements.contains("plot-reply-v11");
    const bool inspectInfection = inspectDisruption || selected.requirements.contains("plot-reply-v10");
    const bool phase = inspectInfection || selected.requirements.contains("plot-reply-v9");
    const bool faction = phase || selected.requirements.contains("plot-reply-v8");
    const bool versions = faction || selected.requirements.contains("plot-reply-v7");
    const bool readAttachment = versions || selected.requirements.contains("plot-reply-v6");
    const bool inspectDelivery = readAttachment || selected.requirements.contains("plot-reply-v5");
    const bool campaignDeliveryBank = selected.requirements.contains("campaign-delivery-bank-v1");
    const bool special = inspectDelivery || selected.requirements.contains("plot-reply-v4");
    const bool tracer = special || selected.requirements.contains("plot-reply-v3");
    const bool roles = tracer || selected.requirements.contains("plot-reply-v2");
    require((roles || selected.requirements.contains("plot-reply-v1")) && !selected.declaration.stateSchema &&
            exports.size() == 1 && exports.contains("handle") &&
            exports.at("handle").arguments == std::vector{Integer, String, String} && exports.at("handle").result == Boolean,
            "Plot reply requires stateless handle(date, recipient, body) -> boolean");
    require(!campaignDeliveryBank || inspectDelivery, "Campaign delivery banks require plot-reply-v5 or later");
    require(orderedAssignments || scope.mode == PlotReplyScope::Mode::Combined, "Plot reply does not support an ordered scope");
    bool retainOnDecline = false;
    if (scopedDelivery && !controlsRouting) {
        const bool retainRecipient = PlotMailRouting(content, cancellation).choose(recipient, false) == PlotMailRoute::Retain;
        const bool hasAssignment = std::ranges::any_of(candidate.missions, [&](const auto &mission) {
            return mission.specialMission && mission.contact == recipient;
        });
        auto rule = activatePlotReplyScope(content, cancellation);
        const std::array<ScriptValue, 2> facts{hasAssignment, retainRecipient};
        const auto decision = std::get<std::string>(rule->invoke("legacy_claim", facts, cancellation));
        if (decision == "pass" || decision == "retain") return {false, {}, decision == "retain"};
        require(decision == "reply" || decision == "reply-retain", "Invalid legacy plot reply scope");
        retainOnDecline = decision == "reply-retain";
    }
    const std::array<ScriptValue, 3> args{std::int64_t(candidate.date), std::string(recipient), draft.body};
    auto &schedule = *candidate.worldSchedule;
    auto before = controlsRouting || retainOnDecline ? std::optional(candidate) : std::nullopt;
    bool deferred = false;
    bool continueReply = false;
    try {
        if (readAttachment && draft.attachment) draft.attachment->validate();
        const auto result = runPlot(content, replyTarget, "handle", candidate, schedule, args,
                                    {.personalComputers = true, .notices = true, .roles = roles, .campaignState = true,
                                     .readTracer = tracer,
                                     .specialAssignments = special, .inspectDelivery = inspectDelivery,
                                     .campaignDeliveryBank = campaignDeliveryBank,
                                     .replyAttachment = readAttachment ? &draft.attachment : nullptr,
                                     .campaignVersions = versions, .noticePrograms = campaignContact,
                                     .readFaction = faction, .chooseFaction = faction,
                                     .readPhase = phase, .setPhase = phase, .inspectInfection = inspectInfection,
                                     .inspectDisruption = inspectDisruption, .readSpecialAssignment = controlsRouting,
                                     .specialAward = specialAward,
                                     .deliveryClaim = scopedDelivery ? std::optional(PlotDeliveryClaim{draft, recipient}) :
                                         std::nullopt,
                                     .savedPersonNames = selected.requirements.contains("plot-person-name-v1"),
                                     .campaignContact = campaignContact,
                                     .orderedReplyNotices = orderedNotices,
                                     .campaignDataNotice = dataNotice, .campaignTraceEvidence = traceEvidence,
                                     .campaignDeliveryReceipt = deliveryReceipt,
                                     .completedSpecialWithdrawal = completedSpecialWithdrawal,
                                     .repeatableSpecialAssignments = selected.requirements.contains("repeatable-special-v1"),
                                     .replyScope = orderedAssignments ? std::optional(scope) : std::nullopt,
                                     .deferredReply = controlsRouting ? &deferred : nullptr,
                                     .continueReply = acceptsCampaignProgram ? &continueReply : nullptr},
                                    cancellation);
        const auto handled = std::get<bool>(result.result);
        require(!handled || !deferred, "Plot reply cannot both handle and defer a submission");
        require(!continueReply || (!handled && !deferred), "Plot reply fallthrough conflicts with its submission outcome");
        if (!handled && before && !continueReply) {
            candidate = std::move(*before);
            return {false, {}, deferred || retainOnDecline};
        }
        selectPlotSceneDispatch(content, schedule, cancellation);
        return {handled, result.effects};
    } catch (const ScriptError &error) {
        throw ScriptError(error.reason, "Plot reply failed: " + selected.provider);
    } catch (...) {
        throw std::runtime_error("Plot reply failed: " + selected.provider);
    }
}
void runPlotRecovery(const ContentSet &content, SessionState &candidate, WorldSchedule *schedule,
                     std::string_view address, float version, PlotRecoveryPhase phase, ScriptCancellation cancellation) {
    if (phase != PlotRecoveryPhase::OfflineSweep && !content.providers().contains(recoveryTarget)) return;
    const auto selected = content.behavior(recoveryTarget);
    const auto &exports = selected.declaration.exports;
    using enum ScriptKind;
    const bool orderedNotices = selected.requirements.contains("plot-recovery-v6");
    const bool settleRecovery = orderedNotices || selected.requirements.contains("plot-recovery-v5");
    const bool recordVictory = settleRecovery || selected.requirements.contains("plot-recovery-v4");
    const bool phaseQuery = recordVictory || selected.requirements.contains("plot-recovery-v3");
    const bool phaseHost = phaseQuery || selected.requirements.contains("plot-recovery-v2");
    const bool supported = phaseQuery || (phase == PlotRecoveryPhase::RunningShutdown && phaseHost) ||
        (phase == PlotRecoveryPhase::OfflineSweep && (phaseHost || selected.requirements.contains("plot-recovery-v1")));
    if (phase == PlotRecoveryPhase::OfflineSweep) require(supported, "No selected plot recovery rule");
    try {
        if (!admitRecoveryPhase(content, phase, supported, cancellation)) return;
        require(supported, "Plot recovery policy admitted an unsupported phase");
        require(schedule && candidate.plotInfections.has_value(), "Plot recovery requires a saved schedule and infection list");
        require(!selected.declaration.stateSchema &&
                    exports.size() == 1 && exports.contains("recover") &&
                    exports.at("recover").arguments == std::vector{Integer, String, Number, Integer} &&
                    exports.at("recover").result == Nil, "No selected plot recovery rule");
        const std::array<ScriptValue, 4> args{std::int64_t(candidate.date), std::string(address), double(version),
            std::int64_t(candidate.plotInfections->size())};
        (void)runPlot(content, recoveryTarget, "recover", candidate, *schedule, args,
                      {.recovery = phaseHost ? std::optional(phase) : std::nullopt, .recoveryPhaseQuery = phaseQuery,
                       .orderedRecoveryNotices = orderedNotices, .campaignState = true,
                       .readFaction = settleRecovery, .recordVictory = recordVictory,
                       .readRecoveryGate = settleRecovery, .settleRecovery = settleRecovery,
                       .readSettlementContact = orderedNotices && selected.requirements.contains("special-assignment-contact-v1")},
                      cancellation);
        selectPlotSceneDispatch(content, *schedule, cancellation);
    } catch (const ScriptError &error) {
        throw ScriptError(error.reason, "Plot recovery failed: " + selected.provider);
    }
}
namespace {
std::string runPlotTransmissionRule(const ContentSet &content, SessionState &candidate,
                                    std::variant<PlotPropagation, std::int32_t> action, SessionRandom &random,
                                    const CompanyWorldSource *source, ScriptCancellation cancellation,
                                    std::size_t &releases) {
    require(candidate.companyWorld.has_value(), "Transmission requires a captured computer world");
    const auto *spread = std::get_if<PlotPropagation>(&action);
    require(!spread || (candidate.plotInfections && std::isfinite(spread->version) && spread->version > 0.0f),
            "Transmission requires a positive version and captured infection history");
    const auto selected = content.behavior(transmissionTarget);
    const auto &exports = selected.declaration.exports;
    using enum ScriptKind;
    const bool readsTraceFacts = selected.requirements.contains("plot-transmission-v4");
    const bool choosesTarget = readsTraceFacts || selected.requirements.contains("plot-transmission-v3");
    const bool reportsResistance = choosesTarget || selected.requirements.contains("plot-transmission-v2");
    const auto hasSignature = [&](const char *name, const std::vector<ScriptKind> &arguments, ScriptKind result) {
        const auto found = exports.find(name);
        return found != exports.end() && found->second.arguments == arguments && found->second.result == result;
    };
    const bool hasLegacySpread = exports.contains("spread");
    const auto spreadExportCount = readsTraceFacts && hasLegacySpread ? 2u : 1u;
    require((reportsResistance || selected.requirements.contains("plot-transmission-v1")) &&
            !selected.declaration.stateSchema && exports.size() == spreadExportCount + (choosesTarget ? 1u : 0u) &&
            (!hasLegacySpread || hasSignature("spread", {Integer}, Nil)) &&
            (readsTraceFacts ? hasSignature("spread_facts", {Boolean, Integer, Integer}, Nil) : hasLegacySpread),
            "Plot transmission requires a stateless spread export matching its feature version");
    if (choosesTarget)
        require(hasSignature("choose", {Integer}, Integer), "Plot transmission requires stateless choose(mask) -> integer");
    require(spread || choosesTarget, "Scene target selection requires plot-transmission-v3 or later");
    bool invoking = false;
    const auto active = [&] {
        if (cancellation && cancellation->load())
            throw ScriptError(ScriptFailure::Cancelled, "Plot transmission cancelled");
        require(invoking, "Transmission hosts require an active callback");
    };
    const auto index = [&](const ScriptValue &arg, std::size_t count) {
        active();
        const auto slot = positive(arg);
        require(slot <= count, "Unknown transmission index");
        return std::size_t(slot - 1);
    };
    const auto computer = [&](const ScriptValue &arg) -> SessionComputer & {
        auto &computers = candidate.companyWorld->computers;
        return computers[index(arg, computers.size())];
    };
    const auto company = [&](const ScriptValue &arg) -> const SessionCompany & {
        const auto &companies = candidate.companyWorld->companies;
        return companies[index(arg, companies.size())];
    };
    std::vector<std::size_t> computers, companies;
    const auto ordered = [&](const auto &entries, auto &order, const ScriptValue &arg, auto name) -> ScriptValue {
        active();
        if (entries.size() != order.size())
            order = plotTargetOrder(content, entries, name, cancellation);
        return std::int64_t(order[index(arg, order.size())] + 1);
    };
    const auto attempt = [&](SessionComputer &target, bool infected) {
        require(target.revelationVersion == 0.0f && target.running, "Transmission requires a running, known clean target");
        if (candidate.plotInfectionAttempts) ++*candidate.plotInfectionAttempts;
        if (!infected) return;
        recordInfection(candidate, target, spread->version);
        releases += observeInfection(content, candidate, candidate.worldSchedule ? &*candidate.worldSchedule : nullptr,
                                     target.address, random, cancellation);
    };
    try {
        std::vector<ScriptHostFunction> hosts{
            {"random", {Integer, Integer}, Integer, [&](auto a) -> ScriptValue {
                active(); return std::int64_t(random.draw(integer(a[0]), integer(a[1])));
            }},
            {"computer_count", {}, Integer, [&](auto) -> ScriptValue {
                active(); return std::int64_t(candidate.companyWorld->computers.size());
            }},
            {"computer_index", {Integer}, Integer, [&](auto a) -> ScriptValue {
                return ordered(candidate.companyWorld->computers, computers, a[0], &SessionComputer::name);
            }},
            {"computer_name", {Integer}, String, [&](auto a) -> ScriptValue { return computer(a[0]).name; }},
            {"computer_company", {Integer}, String, [&](auto a) -> ScriptValue { return std::string(candidate.nativeCompanyName(computer(a[0]).company)); }},
            {"computer_type", {Integer}, Integer, [&](auto a) -> ScriptValue { return std::int64_t(computer(a[0]).security.type); }},
            {"available", {Integer}, Boolean, [&](auto a) -> ScriptValue {
                const auto &target = computer(a[0]);
                const auto *location = candidate.findHost(target.address);
                return target.running && location && location->targetable == true;
            }},
            {"company_count", {}, Integer, [&](auto) -> ScriptValue {
                active(); return std::int64_t(candidate.companyWorld->companies.size());
            }},
            {"company_index", {Integer}, Integer, [&](auto a) -> ScriptValue {
                return ordered(candidate.companyWorld->companies, companies, a[0], &SessionCompany::nativeName);
            }},
            {"company_name", {Integer}, String, [&](auto a) -> ScriptValue { return std::string(company(a[0]).nativeName()); }},
            {"company_type", {Integer}, Integer, [&](auto a) -> ScriptValue { return std::int64_t(company(a[0]).type); }},
            {"internal_services", {Integer}, Integer, [&](auto a) -> ScriptValue {
                const auto name = company(a[0]).name;
                require(source, "Transmission computer creation requires mounted world resources");
                candidate.randomSeed = random.state();
                auto created = prepareInternalServices(content, candidate, name, *source, cancellation);
                candidate.hosts = std::move(created.state.hosts);
                candidate.companyWorld = std::move(created.state.companyWorld);
                random = SessionRandom(created.state.randomSeed);
                const auto &entries = candidate.companyWorld->computers;
                const auto result = std::ranges::find(entries, created.address, &SessionComputer::address);
                require(result != entries.end(), "Transmission computer creation returned no target");
                return std::int64_t(result - entries.begin() + 1);
            }}};
        if (spread) {
            const auto security = [spread](const SessionComputer &target) -> const SecurityComputer & {
                if (spread->context.liveComputer && target.address == spread->connectedComputer)
                    return *spread->context.liveComputer;
                return target.security;
            };
            hosts.push_back({"clean", {Integer}, Boolean, [&](auto a) -> ScriptValue {
                return computer(a[0]).revelationVersion == 0.0f;
            }});
            hosts.push_back({"system_count", {Integer}, Integer, [&, security](auto a) -> ScriptValue {
                return std::int64_t(security(computer(a[0])).systems.size());
            }});
            hosts.push_back({"running_systems", {Integer}, Integer, [&, security](auto a) -> ScriptValue {
                return runningSystems(security(computer(a[0])).systems);
            }});
            hosts.push_back({"infect", {Integer}, Nil, [&](auto a) -> ScriptValue {
                attempt(computer(a[0]), true);
                return {};
            }});
            if (reportsResistance) {
                hosts.push_back({"attempt", {Integer, Boolean}, Nil, [&](auto a) -> ScriptValue {
                    attempt(computer(a[0]), std::get<bool>(a[1]));
                    return {};
                }});
            }
        }
        auto rule = content.activate(transmissionTarget, std::move(hosts), cancellation);
        invoking = true;
        if (spread) {
            const auto &context = spread->context;
            if (readsTraceFacts) {
                const std::array<ScriptValue, 3> args{
                    context.tracing, std::int64_t(context.cursor), std::int64_t(context.lastHop),
                };
                (void)rule->invoke("spread_facts", args, cancellation);
            } else {
                const std::array<ScriptValue, 1> args{legacyTracePhase(context)};
                (void)rule->invoke("spread", args, cancellation);
            }
            active();
            candidate.randomSeed = random.state();
            return {};
        }
        const std::array<ScriptValue, 1> args{std::int64_t(std::get<std::int32_t>(action))};
        const auto result = rule->invoke("choose", args, cancellation);
        active();
        candidate.randomSeed = random.state();
        return computer(result).address;
    } catch (const ScriptError &error) {
        throw ScriptError(error.reason, "Plot transmission failed: " + selected.provider);
    }
}
}
std::size_t runPlotTransmission(const ContentSet &content, SessionState &candidate, float version, PlotSecurityContext context,
                         const CompanyWorldSource *source, ScriptCancellation cancellation) {
    SessionRandom random(candidate.randomSeed);
    const auto destination = context.liveComputer && candidate.connected
        ? candidate.computerAddressAt(candidate.route.back()) : std::string_view{};
    std::size_t releases = 0;
    (void)runPlotTransmissionRule(content, candidate, PlotPropagation{version, context, std::string(destination)},
                                  random, source, std::move(cancellation), releases);
    return releases;
}
}
