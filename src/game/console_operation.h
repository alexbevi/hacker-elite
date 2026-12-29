// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"
#include "game/access_log.h"
#include "game/file_bank.h"
#include "game/world_security.h"
#include <span>

namespace HackerElite {
enum class ConsoleDirectory { Root, Public, User, Logs, Records, System };
std::string_view consoleDirectoryName(ConsoleDirectory directory);
bool consoleFileNameMatches(std::string_view title, std::string_view lowerName);
const FileInstance *findConsoleFile(const FileBank &files, std::string_view lowerName);
enum class ConsoleAction { Enter, Delete, Erase, Shutdown, Run };
enum class ConsoleOutcome {
    Opened, Ready, ReadyFormat, Applied, Declined, Proxy, Firewall, Inaccessible,
    Reboot, KernelMissing, Disconnected
};
std::string consoleProgramFeedback(const ContentSet &content, std::string_view program,
                                   bool tracerInstalled, std::optional<float> infectionVersion,
                                   const ScriptCancellation &cancellation);
struct ConsoleRequest {
    ConsoleAction action;
    ConsoleDirectory directory = ConsoleDirectory::Root;
    bool systemFilesDeleted = false;
    std::string_view program{};
    std::optional<FileId> programFile{};
};
struct ConsoleInput {
    // Borrowed for one synchronous rule invocation.
    std::span<const SecuritySystemState> systems;
    const FileBank *files;
    const AccessLogBank *logs;
    std::uint32_t date;
    bool stoppable = true;
};
struct ConsoleResult {
    ConsoleOutcome outcome;
    std::optional<FileBank> files{};
    std::optional<AccessLogBank> logs{};
    bool stopped = false;
};
class ConsoleRule {
  public:
    explicit ConsoleRule(const ContentSet &content, ScriptCancellation cancellation = {});
    ConsoleResult prepare(const ConsoleInput &input, ConsoleRequest request);
    bool checkActive();
    void cancel() noexcept { _failed = true; }
    const std::string &provider() const { return _provider; }
  private:
    const ContentSet *_content;
    ScriptCancellation _cancellation;
    std::string _provider;
    bool _failed = false;
};
} // namespace HackerElite
