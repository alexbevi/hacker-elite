// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/dialog_form.h"
#include "game/game_session.h"

namespace HackerElite {
inline constexpr std::string_view bankPaymentOperation = "bank.payment";
constexpr std::string_view bankLoanOperation(LoanOperation loan) {
    return loan == LoanOperation::Borrow ? "bank.loan-borrowing" : "bank.loan-repayment";
}

std::unique_ptr<DialogForm> prepareBankPayment(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons,
    MessageBox &messages, GameSession &session, std::uint32_t now, std::optional<LoanOperation> loan = {},
    const ContentSet *views = nullptr, std::string_view operation = bankPaymentOperation);
} // namespace HackerElite
