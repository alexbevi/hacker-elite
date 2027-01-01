// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine/pack_rule.h"
#include "game/game_session.h"
#include "game/plot.h"
#include <algorithm>
#include <array>
#include <optional>
#include <stdexcept>

namespace HackerElite {
namespace {
std::vector<std::size_t> agentRosterOrder(const ContentSet &content, const SessionState &state) {
    const auto &actors = state.actorWorld->order;
    std::vector<std::string_view> names;
    names.reserve(actors.size());
    for (const auto &actor : actors) {
        const auto facts = state.actorFacts(actor);
        if (!facts) throw std::runtime_error("Agent roster references an unknown actor");
        names.push_back(facts->name);
    }
    return selectPackNameOrder(content,
        {"hacker-elite:world.agent-roster-order", "agent-roster-order-v1", "actor_compare"}, names, {});
}

std::vector<AgentDirectoryRow> directoryRoster(const ContentSet &content, const SessionState &world) {
    std::vector<AgentDirectoryRow> rows;
    if (world.actorWorld) {
        const auto &actors = world.actorWorld->order;
        for (const auto i : agentRosterOrder(content, world)) {
            const auto &actor = actors[i];
            if (std::holds_alternative<PlayerActor>(actor))
                rows.push_back({world.profile.registration.name, {}});
            else if (const auto *person = std::get_if<PersonActor>(&actor)) {
                const auto *entry = world.findPerson(person->person);
                if (entry && entry->agent) rows.push_back({entry->agent->handle, entry->name});
            }
        }
    }
    if (rows.empty()) rows.push_back({world.profile.registration.name, {}});

    return rows;
}

std::vector<AgentDirectoryRow> projectDirectory(const ContentSet &content, const SessionState &world) {
    constexpr auto target = "hacker-elite:world.agent-directory";
    using enum ScriptKind;
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    if (!selected.requirements.contains("agent-directory-projection-v1") || selected.declaration.stateSchema ||
        exports.size() != 1 || !exports.contains("project") ||
        exports.at("project").arguments != std::vector{Integer, Integer} || exports.at("project").result != Nil)
        throw std::runtime_error("Agent Directory requires a stateless project(actor_count, file_count) rule");

    const auto roster = directoryRoster(content, world);
    const auto &files = world.gateway.files.entries();
    std::vector<AgentDirectoryRow> rows;
    rows.reserve(roster.size());
    std::vector<bool> emitted(roster.size());
    bool projecting = false;
    const auto index = [&](const ScriptValue &value, std::size_t count) {
        const auto ordinal = std::get<std::int64_t>(value);
        if (!projecting || ordinal < 1 || std::uint64_t(ordinal) > count)
            throw std::runtime_error("Agent Directory input index is out of range");
        return static_cast<std::size_t>(ordinal - 1);
    };
    auto provider = content.activate(target, {
        {"handle", {Integer}, String, [&](auto args) -> ScriptValue {
            return roster[index(args[0], roster.size())].handle;
        }},
        {"player", {Integer}, Boolean, [&](auto args) -> ScriptValue {
            return !roster[index(args[0], roster.size())].name.has_value();
        }},
        {"file_title", {Integer}, String, [&](auto args) -> ScriptValue {
            const auto &file = files[index(args[0], files.size())];
            return file ? file->data.title : std::string{};
        }},
        {"file_encrypted", {Integer}, Boolean, [&](auto args) -> ScriptValue {
            const auto &file = files[index(args[0], files.size())];
            return file && file->data.encrypted != 0;
        }},
        {"row", {Integer, String}, Nil, [&](auto args) -> ScriptValue {
            const auto person = index(args[0], roster.size());
            const auto &visibility = std::get<std::string>(args[1]);
            auto row = roster[person];
            if (emitted[person] || (!row.name && visibility != "concealed"))
                throw std::runtime_error("Invalid Agent Directory row");
            if (visibility == "encrypted") row.encrypted = true;
            else if (visibility != "concealed" && visibility != "readable")
                throw std::runtime_error("Unknown Agent Directory visibility");
            if (visibility != "readable") row.name.reset();
            rows.push_back(std::move(row));
            emitted[person] = true;
            return {};
        }},
    });
    const std::array<ScriptValue, 2> counts{std::int64_t(roster.size()), std::int64_t(files.size())};
    projecting = true;
    provider->invoke("project", counts);
    if (rows.size() != roster.size())
        throw std::runtime_error("Agent Directory projection omitted rows");
    return rows;
}
} // namespace

AgentRankings prepareAgentRankings(const ContentSet &content, const SessionState &state) {
    const auto require = [](bool value) {
        if (!value) throw std::runtime_error("Invalid or unavailable Agent rankings");
    };
    require(state.actorWorld.has_value());
    struct Entry {
        AgentRankingRow row;
        std::int32_t score;
    };
    std::vector<Entry> cohort;
    std::optional<std::int32_t> playerRank;
    const auto &actors = state.actorWorld->order;
    for (const auto index : agentRosterOrder(content, state)) {
        const auto &actor = actors[index];
        const auto facts = state.actorFacts(actor);
        require(facts.has_value());
        if (std::holds_alternative<PlayerActor>(actor)) {
            require(!playerRank && facts->ratings.uplink && facts->ratings.uplinkScore);
            playerRank = facts->ratings.uplink;
            cohort.push_back({{state.profile.registration.name, facts->status, 0, true}, *facts->ratings.uplinkScore});
        } else if (const auto *reference = std::get_if<PersonActor>(&actor)) {
            const auto *person = state.findPerson(reference->person);
            require(person);
            if (!person->agent) continue;
            require(facts->ratings.uplinkScore.has_value());
            cohort.push_back({{person->agent->handle, facts->status, 0, false}, *facts->ratings.uplinkScore});
        }
    }
    require(playerRank.has_value() && cohort.size() <= 257);

    constexpr auto target = "hacker-elite:world.agent-rankings";
    const auto selected = content.behavior(target);
    using enum ScriptKind;
    const auto &exports = selected.declaration.exports;
    require(selected.requirements.contains("agent-rankings-v1") && !selected.declaration.stateSchema &&
            exports.size() == 1 && exports.contains("open") &&
            exports.at("open").arguments == std::vector{Integer} && exports.at("open").result == Nil);
    const auto leaderCount = std::min<std::size_t>(10, cohort.size());
    AgentRankings result;
    SessionRandom random(state.randomSeed);
    std::vector<bool> published(cohort.size());
    bool invoking = false, drawn = false, playerShown = false;
    const auto ordinal = [&](const ScriptValue &value) {
        const auto index = std::get<std::int64_t>(value);
        require(invoking && index >= 0 && std::uint64_t(index) < cohort.size());
        return static_cast<std::size_t>(index);
    };
    auto rule = content.activate(target, {
        {"count", {}, Integer, [&](auto) -> ScriptValue {
            require(invoking); return std::int64_t(cohort.size());
        }},
        {"score", {Integer}, Integer, [&](auto args) -> ScriptValue {
            return std::int64_t(cohort[ordinal(args[0])].score);
        }},
        {"player", {Integer}, Boolean, [&](auto args) -> ScriptValue {
            return cohort[ordinal(args[0])].row.player;
        }},
        {"draw", {Integer}, Integer, [&](auto args) -> ScriptValue {
            const auto bound = std::get<std::int64_t>(args[0]);
            require(invoking && !drawn && bound > 0 && bound <= INT32_MAX);
            drawn = true;
            return (std::int64_t(random.draw(0, INT32_MAX)) * bound) >> 31;
        }},
        {"row", {Integer, Integer}, Nil, [&](auto args) -> ScriptValue {
            const auto index = ordinal(args[0]);
            const auto rank = std::get<std::int64_t>(args[1]);
            const bool leader = result.leaders.size() < leaderCount;
            auto row = cohort[index].row;
            require(!published[index] && rank <= INT32_MAX &&
                    (leader ? rank == std::int64_t(result.leaders.size() + 1) :
                              row.player && !result.outsidePlayer && rank > std::int64_t(leaderCount)));
            published[index] = true;
            playerShown |= row.player;
            row.rank = static_cast<std::int32_t>(rank);
            if (leader) result.leaders.push_back(std::move(row));
            else result.outsidePlayer.emplace(std::move(row));
            return {};
        }}
    });
    invoking = true;
    const std::array<ScriptValue, 1> args{std::int64_t(*playerRank)};
    (void)rule->invoke("open", args);
    require(playerShown && result.leaders.size() == leaderCount && (!drawn || result.outsidePlayer));
    result.random = random.state();
    return result;
}

class GameSession::AgentDirectoryTask final : public Task {
public:
    TaskWindowKind windowKind() const noexcept override { return TaskWindowKind::AgentDirectory; }
    explicit AgentDirectoryTask(std::vector<AgentDirectoryRow> prepared) : rows(std::move(prepared)) {}
    void tick(std::int32_t) override {}
    void cancel() noexcept override { rows.clear(); }
    std::vector<AgentDirectoryRow> rows;
    bool opened = false;
};

TaskHandle GameSession::addAgentDirectoryTask(const ContentSet &content, const FileData &program) {
    auto rows = projectDirectory(content, *_state);
    return _tasks->add(program.title, program.version, std::make_unique<AgentDirectoryTask>(std::move(rows)));
}

const std::vector<AgentDirectoryRow> *GameSession::agentDirectory(TaskHandle handle) const {
    const auto entry = _tasks ? _tasks->find(handle) : nullptr;
    const auto *task = entry ? dynamic_cast<const AgentDirectoryTask *>(entry->task.get()) : nullptr;
    return task ? &task->rows : nullptr;
}

void GameSession::openAgentDirectory(TaskHandle handle, const ContentSet &content) {
    const auto entry = _tasks && _tasks->active() ? _tasks->find(handle) : nullptr;
    auto *task = entry ? dynamic_cast<AgentDirectoryTask *>(entry->task.get()) : nullptr;
    if (!task || task->opened) throw std::logic_error("Directory opening requires a new task");
    constexpr std::string_view target = "hacker-elite:world.agent-directory-launch";
    if (_state->campaignPrograms && _state->worldSchedule && content.providers().contains(target)) {
        const auto selected = content.behavior(target);
        const auto &exports = selected.declaration.exports;
        using enum ScriptKind;
        if (!selected.requirements.contains("agent-directory-launch-v1") || selected.declaration.stateSchema ||
            exports.size() != 1 || !exports.contains("open") ||
            exports.at("open").arguments != std::vector{Integer} || exports.at("open").result != Nil)
            throw std::runtime_error("Directory launch requires a stateless open(date) callback");

        const bool extendedObjectives = selected.requirements.contains("special-objectives-v1");
        std::optional<WorldSchedule> schedule;
        bool invoking = false;
        auto instance = content.activate(target, {
            {"special_completed", {Integer}, Integer, [&](auto args) -> ScriptValue {
                const auto number = std::get<std::int64_t>(args[0]);
                if (!invoking || number < 0 || number > (extendedObjectives ? UINT32_MAX : 31u))
                    throw std::runtime_error("Invalid directory objective query");
                if (!_state->progress) return std::int64_t(-1);
                return std::int64_t(_state->progress->completedObjectives.contains(static_cast<std::uint32_t>(number)));
            }},
            {"schedule_scene", {Integer, Integer, Integer}, Nil, [&](auto args) -> ScriptValue {
                const auto date = std::get<std::int64_t>(args[0]);
                const auto act = std::get<std::int64_t>(args[1]);
                const auto scene = std::get<std::int64_t>(args[2]);
                if (!invoking || date <= _state->date || date > UINT32_MAX ||
                    act <= 0 || act > UINT32_MAX || scene <= 0 || scene > UINT32_MAX)
                    throw std::runtime_error("Invalid directory callback date or scene");
                if (!schedule) schedule = *_state->worldSchedule;
                schedule->insertPlotScene(static_cast<std::uint32_t>(date),
                    {static_cast<std::uint32_t>(act), static_cast<std::uint32_t>(scene)});
                return {};
            }}
        });
        invoking = true;
        const std::array<ScriptValue, 1> arguments{std::int64_t(_state->date)};
        (void)instance->invoke("open", arguments);
        if (schedule) {
            selectPlotSceneDispatch(content, *schedule);
            schedule->validate();
            *_state->worldSchedule = std::move(*schedule);
        }
    }
    task->opened = true;
}
} // namespace HackerElite
