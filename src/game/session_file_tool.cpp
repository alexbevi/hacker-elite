// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/session_file_tool.h"
#include "game/game_session.h"
#include <algorithm>
#include <array>
#include <deque>
#include <type_traits>
#include <utility>

namespace HackerElite {
std::optional<FileToolKind> fileToolKind(TaskWindowKind window) {
    switch (window) {
    case TaskWindowKind::Defrag: return FileToolKind::Defrag;
    case TaskWindowKind::FileCopier: return FileToolKind::Copier;
    case TaskWindowKind::FileDeleter: return FileToolKind::Deleter;
    case TaskWindowKind::Decrypter: return FileToolKind::Decrypter;
    case TaskWindowKind::LogDeleter: return FileToolKind::LogDeleter;
    case TaskWindowKind::LogUndeleter: return FileToolKind::LogUndeleter;
    case TaskWindowKind::LogModifier: return FileToolKind::LogModifier;
    default: return {};
    }
}

namespace {
TaskRegistry *activeTaskRegistry(GameSession &session) {
    auto *registry = session.tasks();
    const auto *world = session.state();
    return world && world->bootComplete && registry && registry->active() ? registry : nullptr;
}

FileToolInteraction interaction(const GameSession &session, const TaskRegistry &registry, TaskHandle task) {
    return {{task, session.revision()}, session.state()->speed != 0, registry.selected() == task};
}
} // namespace

class GameSession::DefragTask final : public Task {
public:
    TaskWindowKind windowKind() const noexcept override { return TaskWindowKind::Defrag; }
    DefragTask(GameSession &session, const ContentSet &content)
        : session(session), content(content), revision(session.revision()) {
        constexpr auto target = "hacker-elite:files.defrag";
        const auto selected = content.behavior(target);
        const auto &exports = selected.declaration.exports;
        const auto matches = [&](std::string_view name, std::size_t count) {
            const auto entry = exports.find(name);
            return entry != exports.end() && entry->second.arguments == std::vector(count, ScriptKind::Integer) &&
                   entry->second.result == ScriptKind::Integer;
        };
        if (!selected.requirements.contains("file-defrag-v1") || selected.declaration.stateSchema ||
            exports.size() != 2 || !matches("required", 1) || !matches("scan", 3))
            throw std::runtime_error("Invalid gateway compaction rule");
        rule = content.activate(target);

        constexpr auto completionTarget = "hacker-elite:files.defrag-completion";
        const auto completion = content.behavior(completionTarget);
        const auto &completionExports = completion.declaration.exports;
        const auto finish = completionExports.find("finished");
        using enum ScriptKind;
        if (!completion.requirements.contains("file-defrag-v1") || completion.declaration.stateSchema ||
            completionExports.size() != 1 || finish == completionExports.end() ||
            finish->second.arguments != std::vector{Integer, Integer} || finish->second.result != Boolean)
            throw std::runtime_error("Invalid gateway compaction completion rule");
        completionRule = content.activate(completionTarget);

        constexpr auto placementTarget = "hacker-elite:files.defrag-placement";
        const auto placement = content.behavior(placementTarget);
        const auto &placementExports = placement.declaration.exports;
        const auto place = placementExports.find("place");
        if (!placement.requirements.contains("file-defrag-v1") || placement.declaration.stateSchema ||
            placementExports.size() != 1 || place == placementExports.end() ||
            place->second.arguments != std::vector{Integer, Integer} || place->second.result != Boolean)
            throw std::runtime_error("Invalid gateway compaction placement rule");
        placementRule = content.activate(placementTarget);

        const auto finalPlacement = content.behavior(finalPlacementTarget);
        const auto &finalExports = finalPlacement.declaration.exports;
        const auto choose = finalExports.find("choose");
        if (!finalPlacement.requirements.contains("file-defrag-v1") || finalPlacement.declaration.stateSchema ||
            finalExports.size() != 1 || choose == finalExports.end() ||
            choose->second.arguments != std::vector{Integer, Integer} || choose->second.result != Integer)
            throw std::runtime_error("Invalid gateway compaction final placement rule");
    }
    void cancel() noexcept override { stopped = true; }
    void attach(const std::shared_ptr<FileToolPresentation> &presentation) { view = presentation; }
    void start() {
        auto presentation = currentView();
        if (snapshot) return;
        const auto &bank = session.state()->gateway.files;
        const std::array<ScriptValue, 1> args{std::int64_t(bank.memory().size())};
        const auto work = std::get<std::int64_t>(rule->invoke("required", args));
        if (work < 0 || work > 3 * std::int64_t(FileBank::maxCapacity) || (!work && !bank.memory().empty()))
            throw std::runtime_error("Invalid gateway compaction work");
        const auto total = static_cast<std::int32_t>(work);
        const bool complete = shouldFinish(0, total);
        auto original = bank;
        auto memory = original.memory();
        auto prepared = presentation->prepareDefrag(0, total, complete);
        snapshot.emplace(std::move(original));
        layout.swap(memory);
        required = total;
        finished = complete;
        prepared->publish();
    }
    void tick(std::int32_t) override {
        if (!snapshot || finished) return;
        auto presentation = currentView();
        const auto done = completed + 1;
        const auto capacity = static_cast<std::int32_t>(layout.size());
        const std::array<ScriptValue, 3> args{std::int64_t(capacity), std::int64_t(done), std::int64_t(required)};
        const auto scan = std::get<std::int64_t>(rule->invoke("scan", args));
        if (scan < scanned || scan > capacity)
            throw std::runtime_error("Invalid gateway compaction scan");
        const bool complete = shouldFinish(done, required);
        while (scanned < scan) {
            ++scanned;
            if (scanned < capacity) scanSlot();
        }
        auto prepared = presentation->prepareDefrag(complete ? required : done, required, complete);
        if (complete)
            publish(*presentation);
        completed = done;
        finished = complete;
        prepared->publish();
    }
    void close(TaskRegistry &registry, TaskHandle task) {
        const auto retire = [&] {
            if (!registry.remove(task, TaskRetirement::Closed))
                throw std::logic_error("Gateway compaction task was retired");
        };
        if (snapshot && !finished) {
            auto presentation = currentView();
            publish(*presentation, retire);
        } else retire();
    }
private:
    static constexpr std::string_view finalPlacementTarget = "hacker-elite:files.defrag-final-placement";

    bool shouldFinish(std::int32_t done, std::int32_t total) {
        const std::array<ScriptValue, 2> args{std::int64_t(done), std::int64_t(total)};
        bool complete;
        try {
            complete = std::get<bool>(completionRule->invoke("finished", args));
        } catch (...) {
            throw std::runtime_error("Gateway compaction completion failed: " + completionRule->provider());
        }
        if ((done == total && !complete) || (!done && total && complete))
            throw std::runtime_error("Invalid gateway compaction completion");
        return complete;
    }
    std::shared_ptr<FileToolPresentation> currentView() const {
        auto presentation = view.lock();
        if (stopped || revision != session.revision() || !session.state() || !presentation || !presentation->active())
            throw std::logic_error("Gateway compaction is no longer active");
        return presentation;
    }
    void scanSlot() {
        const auto &memory = snapshot->memory();
        const auto file = memory[scanned];
        if (file >= 0 && (!scanned || memory[scanned - 1] != file)) {
            std::fill_n(layout.begin() + scanned, snapshot->at(file)->data.size, -1);
            transit.push_back(file);
        }
        if (transit.empty()) return;

        const auto next = transit.front();
        const auto size = snapshot->at(next)->data.size;
        const auto available = scanned + 1 - placed;
        const std::array<ScriptValue, 2> args{std::int64_t(size), std::int64_t(available)};
        bool place;
        try {
            place = std::get<bool>(placementRule->invoke("place", args));
        } catch (...) {
            throw std::runtime_error("Gateway compaction placement failed: " + placementRule->provider());
        }
        if (!place) return;
        if (size > available ||
            !std::all_of(layout.begin() + placed, layout.begin() + placed + size, [](auto slot) { return slot == -1; }))
            throw std::runtime_error("Invalid gateway compaction placement");
        std::fill_n(layout.begin() + placed, size, next);
        placed += size;
        transit.pop_front();
    }
    void placePending(std::vector<std::int32_t> &memory) const {
        if (transit.empty()) return;

        struct FreeRange {
            std::int32_t start, size;
        };
        std::vector<FreeRange> free;
        const auto end = memory.end();
        auto next = memory.begin();
        while (next != end) {
            const auto start = std::find(next, end, -1);
            if (start == end) break;
            next = std::find_if(start, end, [](auto slot) { return slot != -1; });
            free.push_back({static_cast<std::int32_t>(start - memory.begin()), static_cast<std::int32_t>(next - start)});
        }

        using enum ScriptKind;
        bool choosing = false;
        auto selection = content.activate(finalPlacementTarget, {
            {"free_size", {Integer}, Integer, [&](std::span<const ScriptValue> args) -> ScriptValue {
                const auto index = std::get<std::int64_t>(args[0]);
                if (!choosing || index < 1 || index > static_cast<std::int64_t>(free.size()))
                    throw std::runtime_error("Invalid gateway compaction free range");
                return std::int64_t(free[static_cast<std::size_t>(index - 1)].size);
            }},
        });
        for (const auto file : transit) {
            const auto size = snapshot->at(file)->data.size;
            const std::array<ScriptValue, 2> args{std::int64_t(size), std::int64_t(free.size())};
            choosing = true;
            std::int64_t index;
            try {
                index = std::get<std::int64_t>(selection->invoke("choose", args));
            } catch (...) {
                throw std::runtime_error("Gateway compaction final placement failed: " + selection->provider());
            }
            choosing = false;
            if (index < 1 || index > static_cast<std::int64_t>(free.size()))
                throw std::runtime_error("Invalid gateway compaction final placement");
            const auto range = free.begin() + (index - 1);
            if (size > range->size)
                throw std::runtime_error("Invalid gateway compaction final placement");
            std::fill_n(memory.begin() + range->start, size, file);
            range->start += size;
            range->size -= size;
            if (!range->size)
                free.erase(range);
        }
    }
    void publish(FileToolPresentation &presentation, const std::function<void()> &beforeSwap = {}) {
        if (session.state()->gateway.files != *snapshot)
            throw std::logic_error("Gateway file bank changed during compaction");
        auto memory = layout;
        placePending(memory);
        auto candidate = FileBank::restore(snapshot->entries(), std::move(memory), snapshot->formatted(), snapshot->nextId());
        bool published = false;
        presentation.publishFileBank({}, candidate, [&] {
            if (published || currentView().get() != &presentation || session.state()->gateway.files != *snapshot)
                throw std::logic_error("Gateway file bank changed during compaction");
            if (beforeSwap) beforeSwap();
            static_assert(std::is_nothrow_swappable_v<FileBank>);
            std::swap(session.state()->gateway.files, candidate);
            published = true;
        });
        if (!published) throw std::logic_error("Gateway compaction publisher did not publish");
    }

    GameSession &session;
    const ContentSet &content;
    std::uint64_t revision;
    bool stopped = false, finished = false;
    std::weak_ptr<FileToolPresentation> view;
    std::unique_ptr<BehaviorInstance> rule, completionRule, placementRule;
    std::optional<FileBank> snapshot;
    std::vector<std::int32_t> layout;
    std::deque<std::int32_t> transit;
    std::int32_t completed = 0, required = 0, scanned = -1, placed = 0;
};

TaskHandle GameSession::addDefragTask(const ContentSet &content, const FileData &program) {
    if (!usesGameplay(content)) throw std::logic_error("Gateway compaction requires the active content selection");
    return _tasks->add(program.title, program.version, std::make_unique<DefragTask>(*this, content));
}
bool GameSession::hasDefragTask(TaskHandle task) const {
    const auto entry = _tasks ? _tasks->find(task) : nullptr;
    return entry && dynamic_cast<const DefragTask *>(entry->task.get());
}
void GameSession::attachDefrag(TaskHandle task, std::shared_ptr<FileToolPresentation> view) {
    if (!hasDefragTask(task)) throw std::logic_error("Gateway compaction task is no longer active");
    static_cast<DefragTask &>(*_tasks->find(task)->task).attach(view);
}
void GameSession::startDefrag(TaskHandle task) {
    const auto entry = _tasks ? _tasks->find(task) : nullptr;
    if (!entry || !hasDefragTask(task) || !state()->speed)
        throw std::logic_error("Gateway compaction cannot start now");
    static_cast<DefragTask &>(*entry->task).start();
}
void GameSession::closeDefrag(TaskHandle task) {
    const auto entry = _tasks ? _tasks->find(task) : nullptr;
    if (!entry || !hasDefragTask(task)) throw std::logic_error("Gateway compaction is no longer active");
    static_cast<DefragTask &>(*entry->task).close(*_tasks, task);
}

std::optional<FileToolState> sessionFileTool(GameSession &session, TaskHandle task) {
    const auto *registry = activeTaskRegistry(session);
    if (!registry)
        return {};
    const auto record = registry->record(task);
    if (!record)
        return {};
    const auto kind = fileToolKind(record->window);
    if (!kind)
        return {};
    std::optional<LogModifierState> modifier;
    if (*kind == FileToolKind::LogModifier) {
        const auto *state = session.logModifier(task);
        if (!state)
            return {};
        modifier = *state;
    }
    return FileToolState{interaction(session, *registry, task), *kind, record->version,
                         std::move(modifier)};
}

std::optional<FileToolInteraction> sessionFileToolInteraction(GameSession &session, TaskHandle task) {
    const auto *registry = activeTaskRegistry(session);
    if (!registry || !registry->contains(task))
        return {};
    return interaction(session, *registry, task);
}

void attachFileToolPresentation(GameSession &session, const FileToolState &state,
                                const std::shared_ptr<FileToolPresentation> &presentation) {
    const auto [task, revision] = state.interaction.identity;
    if (revision != session.revision())
        throw std::logic_error("File tool presentation belongs to a stale session");
    switch (state.kind) {
    case FileToolKind::Defrag: return session.attachDefrag(task, presentation);
    case FileToolKind::Copier: return session.attachFileCopier(task, presentation);
    case FileToolKind::Deleter: return session.attachFileDeleter(task, presentation);
    case FileToolKind::Decrypter: return session.attachDecrypter(task, presentation);
    case FileToolKind::LogDeleter: return session.attachLogDeleter(task, presentation);
    case FileToolKind::LogUndeleter: return session.attachLogUndeleter(task, presentation);
    case FileToolKind::LogModifier: return session.attachLogModifier(task, presentation);
    }
    throw std::logic_error("Unknown file tool");
}

void applyFileToolCommand(GameSession &session, FileToolCommand command) {
    const auto [task, revision] = command.identity;
    auto *registry = session.tasks();
    const auto record = registry ? registry->record(task) : std::nullopt;
    if (session.revision() != revision || !session.state() || !session.state()->bootComplete ||
        !record || !fileToolKind(record->window))
        throw std::logic_error("File tool command targets a stale task");
    if (auto *edit = std::get_if<SubmitLogModification>(&command.action)) {
        session.commitLogModification(task, std::move(edit->draft));
        return;
    }
    switch (std::get<FileToolAction>(command.action)) {
    case FileToolAction::Select:
        registry->select(task);
        break;
    case FileToolAction::Start:
        session.startDefrag(task);
        break;
    case FileToolAction::Close:
        if (session.hasDefragTask(task)) session.closeDefrag(task);
        else registry->remove(task, TaskRetirement::Closed);
        break;
    case FileToolAction::Fail:
        try {
            if (registry->active()) registry->remove(task, TaskRetirement::Failed);
            else registry->cancel();
        } catch (...) {
            registry->cancel();
        }
        break;
    }
}
} // namespace HackerElite
