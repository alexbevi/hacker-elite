// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/game_session.h"
#include "game/world_name_index.h"
#include <algorithm>
#include <array>

namespace HackerElite {
namespace {
std::vector<AgentDirectoryRow> readDirectory(const SessionState &world) {
    enum class Part { Missing, Encrypted, Readable };
    std::array<Part, 10> parts{};
    constexpr std::string_view prefix = "Uplink_Agent_Data ";
    for (const auto &entry : world.gateway.files.entries()) {
        if (!entry) continue;
        const std::string_view title = entry->data.title;
        if (!title.starts_with(prefix) || !title.ends_with(".dat") || title.size() != prefix.size() + 5) continue;
        const char digit = title[prefix.size()];
        if (digit >= '0' && digit <= '9')
            parts[digit - '0'] = entry->data.encrypted ? Part::Encrypted : Part::Readable;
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
};

TaskHandle GameSession::addAgentDirectoryTask(float version) {
    return _tasks->add(agentDirectoryProgram, version, std::make_unique<AgentDirectoryTask>(*_state));
}

const std::vector<AgentDirectoryRow> *GameSession::agentDirectory(TaskHandle handle) const {
    const auto entry = _tasks ? _tasks->find(handle) : nullptr;
    const auto *task = entry ? dynamic_cast<const AgentDirectoryTask *>(entry->task.get()) : nullptr;
    return task ? &task->rows : nullptr;
}
} // namespace HackerElite
