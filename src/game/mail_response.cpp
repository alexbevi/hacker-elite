// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/mail_response.h"
#include <algorithm>
#include <nlohmann/json.hpp>

namespace HackerElite {
namespace {
void require(bool value) { if (!value) throw std::runtime_error("Invalid mail reply candidate"); }
const std::string &string(const ScriptValue &value) { return std::get<std::string>(value); }
void text(std::string_view value, std::size_t maximum) {
    require(value.size() <= maximum && value.find('\0') == value.npos);
    (void)nlohmann::json(value).dump();
}
}
bool mailReplyArgument(std::string_view name) {
    return !name.empty() && name.size() <= 64 && std::ranges::all_of(name, [](char c) {
        return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_';
    });
}
MailText &mailTextField(MailResponse &message, std::string_view slot) {
    if (slot == "from") return message.from;
    if (slot == "subject") return message.subject;
    require(slot == "body"); return message.body;
}
void addMailTextArgument(MailText &target, const std::string &name, MessageArgument value) {
    if (const auto *valueText = std::get_if<std::string>(&value)) text(*valueText, 32768);
    require(mailReplyArgument(name) && target.arguments.size() + target.references.size() < 32 &&
            !target.references.contains(name) && target.arguments.emplace(name, std::move(value)).second);
}
std::string formatMailText(const ContentSet &content, std::string_view locale, const MailText &value) {
    require(value.arguments.size() + value.references.size() <= 32);
    return formatSessionText(content, locale, value);
}
std::vector<ScriptHostFunction> mailReplyHosts(MailReplyContext context) {
    const auto field = [context](std::string_view slot) -> MailText & {
        context.active();
        auto &responses = context.responses();
        require(!responses.empty());
        return mailTextField(responses.back(), slot);
    };
    const auto add = [field](std::string_view slot, const std::string &name, MessageArgument value) {
        addMailTextArgument(field(slot), name, std::move(value));
    };
    return {
        {"reply", std::vector(4, ScriptKind::String), ScriptKind::Nil,
            [context](std::span<const ScriptValue> args) -> ScriptValue {
                context.active(); auto &responses = context.responses();
                require(context.occupied() + responses.size() < 256);
                text(string(args[0]), 127); require(!string(args[0]).empty());
                for (unsigned i = 1; i < 4; ++i) text(string(args[i]), 255);
                responses.push_back({string(args[0]), {context.producer, string(args[1]), {}},
                    {context.producer, string(args[2]), {}}, {context.producer, string(args[3]), {}}});
                return {};
            }},
        {"text", std::vector(3, ScriptKind::String), ScriptKind::Nil,
            [add](std::span<const ScriptValue> args) -> ScriptValue {
                add(string(args[0]), string(args[1]), string(args[2])); return {};
            }},
        {"integer", {ScriptKind::String, ScriptKind::String, ScriptKind::Integer}, ScriptKind::Nil,
            [add](std::span<const ScriptValue> args) -> ScriptValue {
                add(string(args[0]), string(args[1]), std::get<std::int64_t>(args[2])); return {};
            }},
        {"reference", std::vector(3, ScriptKind::String), ScriptKind::Nil,
            [context, field](std::span<const ScriptValue> args) -> ScriptValue {
                auto &target = field(string(args[0])); const auto &name = string(args[1]);
                require(mailReplyArgument(name) && target.references.size() + target.arguments.size() < 32 &&
                        !target.arguments.contains(name));
                MailText ref{context.producer, string(args[2]), {}};
                text(ref.behavior, 255); text(ref.key, 255);
                require(!ref.behavior.empty() && !ref.key.empty());
                (void)formatSessionText(*context.content, "en", ref);
                require(target.references.emplace(name, std::move(ref)).second); return {};
            }}
    };
}
}
