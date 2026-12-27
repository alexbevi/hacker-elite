// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "audio/sound_command.h"
#include "game/session_state.h"
#include "ui/mail_prefill.h"
#include "ui/pane_presentation.h"
#include <optional>
#include <string_view>
#include <variant>

namespace HackerElite {
struct FinanceAccountAction {
    enum class Kind { Select, Dial };
    Kind kind;
    FinancialAccountReference account;
};

class LocalPane : public PanePresentation {
public:
    struct Close {};
    struct ShowGatewayLayout {};
    struct AbandonMission { NotificationIdentity entry; };
    struct DeleteMessage { NotificationIdentity entry; std::uint64_t revision; };
    struct PackAction { std::string provider, name; };
    using Command = std::variant<Close, ShowGatewayLayout, FinanceAccountAction, SessionDraft,
                                 MailReplyRequest, AbandonMission, DeleteMessage, PackAction>;
    enum class Phase { Shell, BeforeLayout, AfterLayout };
    virtual Phase commandPhase() const { return Phase::AfterLayout; }
    virtual std::optional<Command> takeCommand() = 0;
    virtual std::optional<std::string> takeError() = 0;
    virtual std::string_view diagnosticSource() const = 0;
    virtual const std::optional<PlaySound> &closeSound() const = 0;
};
} // namespace HackerElite
