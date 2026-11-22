// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/plot.h"
#include "game/game_date.h"
#include "game/session_random.h"
#include "game/world_name_index.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <limits>

namespace HackerElite {
namespace {
constexpr std::string_view target = "org.hackerelite.base:world.plot-opening";
constexpr std::string_view sceneTarget = "org.hackerelite.base:world.plot-scene";
void require(bool condition, const char *reason) {
    if (!condition) throw std::runtime_error(reason);
}
std::int32_t integer(const ScriptValue &value) {
    const auto number = std::get<std::int64_t>(value);
    require(number >= INT32_MIN && number <= INT32_MAX, "Plot argument is out of range");
    return static_cast<std::int32_t>(number);
}
std::uint32_t positive(const ScriptValue &value) {
    const auto number = std::get<std::int64_t>(value);
    require(number > 0 && number <= UINT32_MAX, "Invalid plot date or scene identity");
    return static_cast<std::uint32_t>(number);
}
}
SessionState prepareOpeningPlot(const ContentSet &content, const SessionState &state, ScriptCancellation cancellation) {
    require(state.worldSchedule && !state.plotRevelationVersion && !state.worldSchedule->pendingPlot,
            "Plot opening requires the new world's schedule");
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    using enum ScriptKind;
    require(selected.requirements.contains("plot-opening-v1") && !selected.declaration.stateSchema &&
            exports.size() == 1 && exports.contains("initialize") && exports.at("initialize").arguments.empty() &&
            exports.at("initialize").result == Nil, "Plot opening requires stateless initialize() -> nil");
    auto candidate = state;
    SessionRandom random(state.randomSeed);
    bool invoking = false;
    const auto active = [&] {
        if (cancellation && cancellation->load())
            throw ScriptError(ScriptFailure::Cancelled, "Plot opening cancelled");
        require(invoking, "Plot opening hosts require an active initializer");
    };
    try {
        auto instance = content.activate(target, {
            {"random", {Integer, Integer}, Integer, [&](auto a) -> ScriptValue {
                active();
                return std::int64_t(random.draw(integer(a[0]), integer(a[1])));
            }},
            {"date", {Integer, Integer, Integer, Integer}, Integer, [&](auto a) -> ScriptValue {
                active();
                const auto date = GameDate::fromFields({integer(a[0]), integer(a[1]), integer(a[2]), integer(a[3]), 0, 0});
                require(date.has_value(), "Plot opening date is unavailable");
                return std::int64_t(date->seconds());
            }},
            {"revelation_version", {Number}, Nil, [&](auto a) -> ScriptValue {
                active();
                const auto value = std::get<double>(a[0]);
                require(!candidate.plotRevelationVersion && std::isfinite(value) && value >= 0 &&
                        value <= std::numeric_limits<float>::max(), "Invalid or repeated plot Revelation version");
                candidate.plotRevelationVersion = static_cast<float>(value);
                return {};
            }},
            {"schedule_scene_two", {Integer}, Nil, [&](auto a) -> ScriptValue {
                active();
                const auto date = std::get<std::int64_t>(a[0]);
                require(candidate.plotRevelationVersion && date > 0 && std::uint64_t(date) <= UINT32_MAX,
                        "Plot deadline requires its initialized version and a valid date");
                candidate.worldSchedule->retainPlotScene(static_cast<std::uint32_t>(date), 1, 2);
                return {};
            }}}, cancellation);
        invoking = true;
        (void)instance->invoke("initialize", {}, cancellation);
        active();
        require(candidate.worldSchedule->pendingPlot.has_value(), "Plot opening omitted its first scene");
        candidate.randomSeed = random.state();
        candidate.validate(content);
        return candidate;
    } catch (const ScriptError &error) {
        throw ScriptError(error.reason, "Plot opening failed: " + selected.provider);
    }
}
void selectPlotSceneDispatch(const ContentSet &content, WorldSchedule &schedule) {
    if (!content.providers().contains(sceneTarget)) {
        schedule.setPlotSceneRunnable(false);
        return;
    }
    const auto &requirements = content.behavior(sceneTarget).requirements;
    schedule.setPlotSceneRunnable(requirements.contains("plot-scene-v1") || requirements.contains("plot-scene-v2"));
}
bool runPlotScene(const ContentSet &content, SessionState &candidate, WorldSchedule &schedule,
                  PlotScene scene, ScriptCancellation cancellation) {
    const auto selected = content.behavior(sceneTarget);
    const auto &exports = selected.declaration.exports;
    using enum ScriptKind;
    const bool personalComputers = selected.requirements.contains("plot-scene-v2");
    require((personalComputers || selected.requirements.contains("plot-scene-v1")) && !selected.declaration.stateSchema &&
            exports.size() == 1 && exports.contains("run") &&
            exports.at("run").arguments == std::vector{Integer, Integer, Integer} && exports.at("run").result == Nil,
            "Plot scene requires stateless run(date, act, scene) -> nil");
    SessionRandom random(candidate.randomSeed);
    bool invoking = false;
    const auto active = [&] {
        if (cancellation && cancellation->load()) throw ScriptError(ScriptFailure::Cancelled, "Plot scene cancelled");
        require(invoking, "Plot scene hosts require an active scene");
    };
    const auto newsText = [&](const ScriptValue &key, std::size_t limit) {
        SessionText text{std::string(sceneTarget), std::get<std::string>(key), {}};
        require(!text.key.empty() && text.key.size() <= 255 &&
                formatSessionText(content, "en", text).size() <= limit, "Invalid plot news text");
        return text;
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
            active();
            require(candidate.news && candidate.news->size() < 4096, "Plot news history is unavailable or full");
            candidate.news->insert(candidate.news->begin(), {candidate.date, integer(args[0]), {}, {},
                newsText(args[1], 127), newsText(args[2], 16383)});
            return {};
        }}};
    bool computersChanged = false;
    std::optional<std::vector<PersonId>> agents;
    const auto cohort = [&]() -> const std::vector<PersonId> & {
        active();
        require(candidate.actorWorld && candidate.population, "Unknown plot Agent cohort");
        if (!agents) {
            const auto &order = candidate.actorWorld->order;
            const auto traversal = namePreorder(order.size(), [&](std::size_t i) { return candidate.actorFacts(order[i])->name; });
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
    if (personalComputers) {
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
        hosts.push_back({"protect_agent_home", {Integer, String, Integer, Integer}, String, [&](auto a) -> ScriptValue {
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
            require(computer != computers.end() && host != candidate.hosts.end() && computer->company == person.name &&
                    computer->address != "127.0.0.1" &&
                    (!candidate.initializedWorld || !candidate.initializedWorld->role(computer->address)) &&
                    computer->security.type == 16 && !computer->highSecurity &&
                    (!computer->layout || computer->layout == ComputerLayout::PlotPersonal),
                    "Agent has no compatible personal computer");
            if (!host->files) host->files.emplace(capacity);
            computer->passwordChallenge = SessionPasswordChallenge{password, difficulty};
            computer->layout = ComputerLayout::PlotPersonal;
            computersChanged = true;
            return computer->address;
        }});
    }
    auto instance = content.activate(sceneTarget, std::move(hosts), cancellation);
    invoking = true;
    const std::array<ScriptValue, 3> args{std::int64_t(candidate.date), std::int64_t(scene.act), std::int64_t(scene.scene)};
    (void)instance->invoke("run", args, cancellation);
    active();
    candidate.randomSeed = random.state();
    return computersChanged;
}
}
