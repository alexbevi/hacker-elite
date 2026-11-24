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
