// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/session_file_tool.h"
#include "game/game_session.h"
#include <utility>

namespace HackerElite {
namespace {
std::optional<FileToolKind> kindOf(const GameSession &session, TaskHandle task) {
    if (session.fileCopier(task)) return FileToolKind::Copier;
    if (session.fileDeleter(task)) return FileToolKind::Deleter;
    if (session.decrypter(task)) return FileToolKind::Decrypter;
    if (session.logDeleter(task)) return FileToolKind::LogDeleter;
    if (session.logUndeleter(task)) return FileToolKind::LogUndeleter;
    if (session.logModifier(task)) return FileToolKind::LogModifier;
    return {};
}

TaskRegistry *activeTaskRegistry(GameSession &session) {
    auto *registry = session.tasks();
    const auto *world = session.state();
    return world && world->bootComplete && registry && registry->active() ? registry : nullptr;
}

FileToolInteraction interaction(const GameSession &session, const TaskRegistry &registry, TaskHandle task) {
    return {{task, session.revision()}, session.state()->speed != 0, registry.selected() == task};
}
} // namespace

std::optional<FileToolState> sessionFileTool(GameSession &session, TaskHandle task) {
    const auto *registry = activeTaskRegistry(session);
    if (!registry)
        return {};
    const auto kind = kindOf(session, task);
    if (!kind)
        return {};
    std::optional<LogModifierState> modifier;
    if (*kind == FileToolKind::LogModifier)
        modifier = *session.logModifier(task);
    return FileToolState{interaction(session, *registry, task), *kind, registry->record(task)->version,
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
    if (session.revision() != revision || !session.state() || !session.state()->bootComplete ||
        !registry || !kindOf(session, task))
        throw std::logic_error("File tool command targets a stale task");
    if (auto *edit = std::get_if<SubmitLogModification>(&command.action)) {
        session.commitLogModification(task, std::move(edit->draft));
        return;
    }
    switch (std::get<FileToolAction>(command.action)) {
    case FileToolAction::Select:
        registry->select(task);
        break;
    case FileToolAction::Close:
        registry->remove(task, TaskRetirement::Closed);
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
