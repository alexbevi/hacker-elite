// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/plot.h"
#include "game/game_date.h"
#include "game/session_random.h"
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
    const bool runnable = content.providers().contains(sceneTarget) &&
        content.behavior(sceneTarget).requirements.contains("plot-scene-v1");
    schedule.setPlotSceneRunnable(runnable);
}
void runPlotScene(const ContentSet &content, SessionState &candidate, WorldSchedule &schedule,
                  PlotScene scene, ScriptCancellation cancellation) {
    const auto selected = content.behavior(sceneTarget);
    const auto &exports = selected.declaration.exports;
    using enum ScriptKind;
    require(selected.requirements.contains("plot-scene-v1") && !selected.declaration.stateSchema &&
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
    auto instance = content.activate(sceneTarget, {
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
        }}}, cancellation);
    invoking = true;
    const std::array<ScriptValue, 3> args{std::int64_t(candidate.date), std::int64_t(scene.act), std::int64_t(scene.scene)};
    (void)instance->invoke("run", args, cancellation);
    active();
    candidate.randomSeed = random.state();
}
}
