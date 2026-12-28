// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/task_target_rule.h"

namespace HackerElite {
TaskTargetResponse selectTaskTargetResponse(const ContentSet &content, const ScriptCancellation &cancellation,
                                           std::string_view policy, const std::string &feature,
                                           const std::array<ScriptValue, 3> &args) {
    const auto selected = content.behavior(policy);
    const auto &exports = selected.declaration.exports;
    const auto choose = exports.find("choose");
    using enum ScriptKind;
    if (!selected.requirements.contains(feature) || selected.declaration.stateSchema ||
        exports.size() != 1 || choose == exports.end() ||
        choose->second.arguments != std::vector{String, Boolean, Boolean} || choose->second.result != String)
        throw std::runtime_error("Invalid task target rule: " + selected.provider);

    auto rule = content.activate(policy, {}, cancellation);
    const auto response = std::get<std::string>(rule->invoke("choose", args, cancellation));
    using enum TaskTargetResponse;
    if (response == "keep") return Keep;
    if (response == "complete") return Complete;
    if (response == "reject") return Reject;
    if (response == "deliver") return Deliver;
    if (response == "deliver-and-trace") return DeliverAndTrace;
    throw std::runtime_error("Invalid task target rule response: " + selected.provider);
}
} // namespace HackerElite
