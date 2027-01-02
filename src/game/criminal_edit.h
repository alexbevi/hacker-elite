// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/record_edit_access.h"
#include <cstdint>
#include <optional>

namespace HackerElite {
enum class CriminalEditAction { Add, Clear };
struct CriminalEditCandidate {
    RecordEditAccess outcome;
    std::optional<std::string> history;
};
// Content outlives this rule. Candidates contain no bank, credentials, UI or RNG.
class CriminalEditRule {
  public:
    explicit CriminalEditRule(const ContentSet &content, ScriptCancellation cancellation = {});
    CriminalEditRule(const CriminalEditRule &) = delete;
    CriminalEditRule &operator=(const CriminalEditRule &) = delete;
    bool canEdit(std::int32_t security);
    CriminalEditCandidate change(CriminalEditAction action, std::int32_t security, bool proxyRunning,
                                 const std::optional<std::string> &history, const std::string &conviction);
    bool checkActive();

  private:
    const ContentSet *_content;
    std::string _provider;
    ScriptCancellation _cancellation;
    bool _failed = false;
};
class GameSession;
struct SessionState;
// The session outlives this move-only prepared command. No publication reruns Lua.
class SessionCriminalEdit {
  public:
    SessionCriminalEdit(SessionCriminalEdit &&) noexcept;
    SessionCriminalEdit &operator=(SessionCriminalEdit &&) noexcept;
    ~SessionCriminalEdit();
    SessionCriminalEdit(const SessionCriminalEdit &) = delete;
    SessionCriminalEdit &operator=(const SessionCriminalEdit &) = delete;
    RecordEditAccess outcome() const;
    const SessionState *state() const;
    std::optional<std::uint32_t> arrestDeadline() const;

  private:
    friend class GameSession;
    struct Data;
    explicit SessionCriminalEdit(std::unique_ptr<Data> data);
    std::unique_ptr<Data> _data;
};
} // namespace HackerElite
