// SPDX-License-Identifier: GPL-3.0-or-later
#include "content/mission_offer.h"

#include <array>

namespace HackerElite {
namespace {
using enum ScriptKind;

std::int32_t offerInteger(const ScriptValue &value, std::int32_t maximum) {
    const auto number = std::get<std::int64_t>(value);
    if (number < 0 || number > maximum) throw std::runtime_error("File mission number is out of range");
    return static_cast<std::int32_t>(number);
}
}

std::optional<AuthoredFileOffer> evaluateAuthoredOffer(const ContentSet &content, std::string_view behavior,
                                                      std::uint32_t date, ScriptCancellation cancellation) {
    const auto selected = content.behavior(behavior);
    const auto operation = selected.declaration.exports.find("offer");
    if (selected.declaration.stateSchema || operation == selected.declaration.exports.end() ||
        operation->second.arguments != std::vector{Integer} || operation->second.result != Nil)
        throw std::runtime_error("Invalid offer export");

    std::optional<AuthoredFileOffer> offer;
    auto instance = content.activate(behavior, {
        {"file_offer", {String, String, String, String, String, String, String, Integer, Integer, Integer}, Nil,
         [&](std::span<const ScriptValue> args) -> ScriptValue {
             if (offer) throw std::runtime_error("Mission already supplied an initial offer");
             const auto string = [&](std::size_t index) -> const std::string & {
                 return std::get<std::string>(args[index]);
             };
             if (string(0).empty() || string(1).empty() || string(1) == "ALL" || string(2).empty())
                 throw std::runtime_error("Invalid file mission target, file or contact");
             offer = AuthoredFileOffer{string(0), string(1), string(2), string(3), string(4), string(5), string(6),
                                       offerInteger(args[7], 65535), offerInteger(args[8], 65535),
                                       offerInteger(args[9], INT32_MAX)};
             return {};
         }},
    }, cancellation);
    const std::array<ScriptValue, 1> args{std::int64_t(date)};
    instance->invoke("offer", args, cancellation);
    if (offer) {
        for (const auto *key : {&offer->employer, &offer->title, &offer->publicDetails})
            (void)content.format(behavior, "en", *key, {});
        (void)content.format(behavior, "en", offer->briefing,
                             {{"contact", offer->contact}, {"target_file", offer->file}});
    }
    return offer;
}

std::string_view authoredClaimExport(const BehaviorDeclaration &declaration) {
    const bool stateful = declaration.exports.contains("evaluate_progress");
    const std::string_view name = stateful ? "evaluate_progress" : "evaluate";
    const auto operation = declaration.exports.find(name);
    const auto signature = stateful ? std::vector{String, String, Boolean, Integer}
                                    : std::vector{String, String, Boolean};
    if (declaration.stateSchema || operation == declaration.exports.end() ||
        operation->second.arguments != signature || operation->second.result != Boolean)
        throw std::runtime_error("Invalid evaluate export");
    return name;
}

bool hasAuthoredDeadline(const BehaviorDeclaration &declaration) {
    const auto deadline = declaration.exports.find("deadline");
    if (deadline == declaration.exports.end()) return false;
    if (declaration.stateSchema || deadline->second.arguments != std::vector{Integer} ||
        deadline->second.result != Integer)
        throw std::runtime_error("Invalid mission deadline export");
    return true;
}

} // namespace HackerElite
