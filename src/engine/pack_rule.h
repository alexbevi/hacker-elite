// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "scripts/program.h"
#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

namespace HackerElite {

class ContentSet;
struct ResolvedBehavior;

struct PackBehaviorId {
    std::string_view owner, name;
    std::string qualified() const { return std::string(owner) + ":" + std::string(name); }
};
std::optional<PackBehaviorId> resolvePackBehavior(std::string_view id, std::string_view defaultOwner,
                                                 std::string_view provider);
std::string requirePackBehavior(std::string_view id, std::string_view owner, std::string_view provider,
                                const char *unavailable);
void selectPackPolicyTargets(const ContentSet &content, std::string_view selector, std::string_view feature,
                             std::span<std::string> targets, ScriptCancellation cancellation = {},
                             std::span<const ScriptValue> arguments = {});
// The caller validates the selected export and owns the candidate used by the hosts.
void invokeCheckedPackFlow(const ContentSet &content, std::string_view target, std::string_view entry,
                          std::vector<ScriptHostFunction> hosts, const ScriptCancellation &cancellation,
                          std::span<const ScriptValue> arguments = {}, std::string_view scriptError = {});
void invokeCheckedPackEffect(const ContentSet &content, std::string_view target, std::string_view feature,
                             std::vector<ScriptHostFunction> effects, const ScriptCancellation &cancellation,
                             std::span<const ScriptValue> arguments = {}, std::string_view scriptError = {});
struct PackNameOrder {
    std::string_view target, feature, compare;
};
void visitPackNameOrder(const ContentSet &content, PackNameOrder policy, std::span<const std::string_view> names,
                       const ScriptCancellation &cancellation, const std::function<void(std::size_t)> &visit);
std::vector<std::size_t> selectPackNameOrder(const ContentSet &content, PackNameOrder policy,
                                          std::span<const std::string_view> names, const ScriptCancellation &cancellation);
template<class Row, class NameOf>
std::vector<std::size_t> selectPackNameOrder(const ContentSet &content, PackNameOrder policy,
                                          const std::vector<Row> &rows, NameOf nameOf, const ScriptCancellation &cancellation) {
    using Name = std::invoke_result_t<NameOf, const Row &>;
    static_assert(std::is_lvalue_reference_v<Name> || std::is_same_v<Name, std::string_view>,
                  "Name projection must borrow from the captured rows");
    std::vector<std::string_view> names;
    names.reserve(rows.size());
    for (const auto &row : rows) names.push_back(std::invoke(nameOf, row));
    return selectPackNameOrder(content, policy, names, cancellation);
}
ScriptHostFunction packRuleOperation(std::string name, ScriptKind result, std::string_view owner,
                                     const ResolvedBehavior &handler, const char *unavailable,
                                     std::function<ScriptValue(std::string_view)> apply);

}
