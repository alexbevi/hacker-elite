// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/session_state.h"
#include "content/content_set.h"
#include <functional>

namespace HackerElite {
using MailText = SessionText;
struct MailResponse {
    std::string sender;
    MailText from, subject, body;
};
struct MailGrants {
    std::vector<std::string> links;
    std::vector<SessionCode> codes;
};
// Callbacks borrow their owner until the VM closes. responses/occupied are read
// only after active succeeds, so a retained VM cannot access an idle candidate.
struct MailReplyContext {
    const ContentSet *content;
    std::string producer;
    std::function<void()> active;
    std::function<std::vector<MailResponse> &()> responses;
    std::function<std::size_t()> occupied;
};
bool mailReplyArgument(std::string_view name);
MailText &mailTextField(MailResponse &message, std::string_view slot);
void bindMailArguments(std::vector<ScriptHostFunction> &hosts, std::string text, std::string integer,
                       const std::function<MailText &(std::string_view)> &field);
std::vector<ScriptHostFunction> mailReplyHosts(MailReplyContext context);
std::string formatMailText(const ContentSet &content, std::string_view locale, const MailText &text);
}
