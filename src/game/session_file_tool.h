// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "game/decrypter_task.h"
#include "game/file_copier_task.h"
#include "game/file_deleter_task.h"
#include "game/log_tool_task.h"
#include "game/task_registry.h"
#include <variant>

namespace HackerElite {
class GameSession;

enum class FileToolKind { Copier, Deleter, Decrypter, LogDeleter, LogUndeleter, LogModifier, Defrag };

struct FileToolIdentity {
    TaskHandle task;
    std::uint64_t revision;
    bool operator==(const FileToolIdentity &) const = default;
};

struct FileToolInteraction {
    FileToolIdentity identity;
    bool running, selected;
};

struct FileToolState {
    FileToolInteraction interaction;
    FileToolKind kind;
    float version;
    std::optional<LogModifierState> modifier;
};

enum class FileToolAction { Select, Close, Fail, Start };
struct SubmitLogModification { LogModificationDraft draft; };
struct FileToolCommand {
    FileToolIdentity identity;
    std::variant<FileToolAction, SubmitLogModification> action;
};

// The Desktop attaches its synchronously preflighted presentation to the live task.
class FileToolPresentation : public FileCopierPresentation, public FileDeleterPresentation,
                             public DecrypterPresentation, public LogDeleterPresentation,
                             public LogUndeleterPresentation, public LogModifierPresentation {
public:
    bool active() const noexcept override = 0;
    virtual std::unique_ptr<FileToolPresentationCommit> prepareDefrag(std::int32_t done, std::int32_t total,
                                                                      bool finished) = 0;
};

std::optional<FileToolKind> fileToolKind(TaskWindowKind window);
std::optional<FileToolState> sessionFileTool(GameSession &session, TaskHandle task);
// Refresh input state without copying task progress or a Log Modifier draft.
std::optional<FileToolInteraction> sessionFileToolInteraction(GameSession &session, TaskHandle task);
void attachFileToolPresentation(GameSession &session, const FileToolState &state,
                                const std::shared_ptr<FileToolPresentation> &presentation);
void applyFileToolCommand(GameSession &session, FileToolCommand command);
} // namespace HackerElite
