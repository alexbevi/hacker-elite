// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "app/game_entry.h"

namespace HackerElite {
inline std::string composeViewText(const GameEntry::Form &form, std::string_view locale,
                                   std::span<const ScriptValue> args, std::vector<ScriptHostFunction> host,
                                   std::string_view composer = {}) {
    using enum ScriptKind;
    MessageArguments arguments;
    host.push_back({"string_arg", {String, String}, Nil, [&](auto values) -> ScriptValue {
        const auto &key = std::get<std::string>(values[0]);
        if (key.empty() || key.size() > 64 || arguments.size() >= 16 ||
            !arguments.emplace(key, std::get<std::string>(values[1])).second)
            throw std::runtime_error("Invalid or duplicate view text argument");
        return {};
    }});
    host.push_back({"format", {String}, String, [&](auto values) -> ScriptValue {
        auto text = form.content.viewText(form.target, locale, std::get<std::string>(values[0]), arguments).message.text;
        arguments.clear();
        return text;
    }});
    auto result = form.content.invokeView(composer.empty() ? std::string_view(form.target) : composer,
                                          "compose", args, std::move(host));
    if (!arguments.empty()) throw std::runtime_error("Unused view text arguments");
    return result;
}
} // namespace HackerElite
