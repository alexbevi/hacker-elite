// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/game_session.h"
#include "game/plot.h"
#include "game/world_name_index.h"
#include <algorithm>
#include <array>
#include <charconv>
#include <optional>
#include <stdexcept>

namespace HackerElite {
namespace {
std::optional<int> directoryPart(std::string_view title) {
    if (title.find("Uplink_Agent_Data") == std::string_view::npos) return {};
    constexpr std::string_view space = " \t\n\r\v\f";
    const auto first = title.find_first_not_of(space);
    const auto separator = title.find_first_of(space, first);
    const auto number = title.find_first_not_of(space, separator);
    if (number == std::string_view::npos) return {};
    title.remove_prefix(number);
    if (title.front() == '+') {
        title.remove_prefix(1);
        if (title.empty() || title.front() == '-') return {};
    }
    int part;
    // Native assigns the integer before attempting to match the literal suffix.
    const auto parsed = std::from_chars(title.data(), title.data() + title.size(), part);
    if (parsed.ec != std::errc{} || part < 0 || part >= 10) return {};
    return part;
}

std::vector<AgentDirectoryRow> readDirectory(const SessionState &world) {
    enum class Part { Missing, Encrypted, Readable };
    std::array<Part, 10> parts{};
    for (const auto &entry : world.gateway.files.entries()) {
        if (!entry) continue;
        if (const auto part = directoryPart(entry->data.title))
            parts[*part] = entry->data.encrypted ? Part::Encrypted : Part::Readable;
    }

    std::vector<AgentDirectoryRow> rows;
    if (world.actorWorld) {
        const auto &actors = world.actorWorld->order;
        const auto traversal = namePreorder(actors.size(), [&](std::size_t i) { return world.actorFacts(actors[i])->name; });
        for (const auto i : traversal) {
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

    // The directory inserts later equal handles before their earlier matches.
    std::ranges::reverse(rows);
    std::ranges::stable_sort(rows, {}, &AgentDirectoryRow::handle);
    for (std::size_t i = 0; i < rows.size(); ++i) {
        auto &row = rows[i];
        if (!row.name) continue;
        const auto part = parts[i * parts.size() / rows.size()];
        row.encrypted = part == Part::Encrypted;
        if (part != Part::Readable) row.name.reset();
    }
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
    const auto traversal = namePreorder(actors.size(), [&](std::size_t index) -> std::string_view {
        const auto facts = state.actorFacts(actors[index]);
        require(facts.has_value());
        return facts->name;
    });
    for (const auto index : traversal) {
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

    constexpr auto target = "org.hackerelite.base:world.agent-rankings";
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
            else {
                row.status = 0;
                result.outsidePlayer.emplace(std::move(row));
            }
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
    explicit AgentDirectoryTask(const SessionState &world) : rows(readDirectory(world)) {}
    void tick(std::int32_t) override {}
    void cancel() noexcept override { rows.clear(); }
    std::vector<AgentDirectoryRow> rows;
    bool opened = false;
};

TaskHandle GameSession::addAgentDirectoryTask(float version) {
    return _tasks->add(agentDirectoryProgram, version, std::make_unique<AgentDirectoryTask>(*_state));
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
    constexpr std::string_view target = "org.hackerelite.base:world.agent-directory-launch";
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
