// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "content/content_set.h"
#include <algorithm>
#include <exception>
#include <initializer_list>
#include <stdexcept>

namespace HackerElite {

inline void checkOpeningCancellation(const ScriptCancellation &cancellation) {
    if (cancellation && cancellation->load()) throw std::runtime_error("Session opening cancelled");
}

class OpeningSteps {
public:
    static void validateProvider(const ResolvedBehavior &selected, const char *feature, std::string_view entry,
                                 std::initializer_list<ScriptKind> arguments, const char *error) {
        const auto &declaration = selected.declaration;
        const auto &exports = declaration.exports;
        const auto operation = exports.find(entry);
        if ((feature && !selected.requirements.contains(feature)) || declaration.stateSchema ||
            exports.size() != 1 || operation == exports.end() || operation->second.result != ScriptKind::Nil ||
            !std::ranges::equal(operation->second.arguments, arguments))
            throw std::runtime_error(error);
    }

    OpeningSteps(std::string_view name, unsigned required, const ScriptCancellation &cancellation)
        : _name(name), _required(required), _cancellation(cancellation) {}

    ScriptHostFunction bind(std::string name, unsigned operation, unsigned prerequisites, auto apply) {
        return bind(std::move(name), operation, prerequisites, {}, [apply](auto) { apply(); });
    }

    ScriptHostFunction bind(std::string name, unsigned operation, unsigned prerequisites,
                            std::vector<ScriptKind> arguments, auto apply) {
        return {std::move(name), std::move(arguments), ScriptKind::Nil,
            [this, operation, prerequisites, apply](auto args) -> ScriptValue {
                if (_failure) std::rethrow_exception(_failure);
                try {
                    checkOpeningCancellation(_cancellation);
                    if (!_invoking || !(_required & operation) || (_completed & operation) ||
                        (_completed & prerequisites) != prerequisites)
                        throw std::runtime_error(std::string(_name) + " step is unavailable");
                    apply(args);
                    _completed |= operation;
                    return {};
                } catch (...) {
                    _failure = std::current_exception();
                    throw;
                }
            }};
    }

    void invoke(BehaviorInstance &rule, std::string_view entry, std::span<const ScriptValue> args = {}) {
        _invoking = true;
        try {
            rule.invoke(entry, args, _cancellation);
        } catch (...) {
            _invoking = false;
            if (_failure) std::rethrow_exception(_failure);
            throw;
        }
        _invoking = false;
        if (_failure) std::rethrow_exception(_failure);
        checkOpeningCancellation(_cancellation);
        if (_completed != _required) throw std::runtime_error(std::string(_name) + " flow omitted required steps");
    }

private:
    std::string_view _name;
    unsigned _required;
    const ScriptCancellation &_cancellation;
    unsigned _completed = 0;
    bool _invoking = false;
    std::exception_ptr _failure;
};

} // namespace HackerElite
