// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/bank_transfer.h"
#include <memory>

namespace HackerElite {
enum class BankTransferAccess { Allowed, AccessDenied, ProxyDenied };
struct BankTransferAccessFacts {
    std::int32_t security;
    bool sourcePlayer = false, proxyRunning = false;
};
BankTransferAccess bankTransferAccess(const ContentSet &content, BankTransferAccessFacts facts,
                                     ScriptCancellation cancellation = {});
// Owned read snapshot. Requery authority in the current remote scope before use.
struct RemoteBankAccount {
    FinancialAccountReference reference;
    std::string owner, company;
    std::int32_t balance, loan;
    bool operator==(const RemoteBankAccount &) const = default;
};

enum class LoanOperation { Repay, Borrow };
enum class SessionBankTransferOutcome { Transferred, Refused, Unsupported, AccessDenied, ProxyDenied, Repaid, Borrowed };
class GameSession;
// The session outlives this command. Publication never reruns either selected rule.
class SessionBankTransfer {
  public:
    SessionBankTransfer(SessionBankTransfer &&) noexcept;
    SessionBankTransfer &operator=(SessionBankTransfer &&) noexcept;
    ~SessionBankTransfer();
    SessionBankTransfer(const SessionBankTransfer &) = delete;
    SessionBankTransfer &operator=(const SessionBankTransfer &) = delete;
    SessionBankTransferOutcome outcome() const;
    const SessionState *state() const;

  private:
    friend class GameSession;
    struct Data;
    explicit SessionBankTransfer(std::unique_ptr<Data> data);
    std::unique_ptr<Data> _data;
};
} // namespace HackerElite
