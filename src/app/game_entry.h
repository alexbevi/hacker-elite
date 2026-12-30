// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/view_action.h"
#include "content/view_route.h"
#include "engine/view.h"
#include "game/tutorial_progression.h"
#include <functional>

namespace HackerElite::GameEntry {
inline constexpr std::string_view target = "hacker-elite:entry";

inline ViewRoute lookup(const ContentSet &content, std::string_view operation) {
    return lookupView(content, target, operation);
}

inline std::string formTarget(ViewRoute route, std::string_view collection,
                              std::string_view label, std::string_view snapshot = {}) {
    if (route.target.empty()) throw std::runtime_error("The requested view is no longer registered");
    if (route.collection != collection || route.snapshot != snapshot || !route.parent.empty()) {
        if (!snapshot.empty()) throw std::runtime_error(std::string(label) + " requires the " + std::string(snapshot) + " snapshot");
        if (collection.empty()) throw std::runtime_error(std::string(label) + " cannot request a data source or parent");
        throw std::runtime_error(std::string(label) + " requires the " + std::string(collection) + " collection");
    }
    return std::move(route.target);
}

inline std::string formTarget(const ContentSet &content, std::string_view operation, std::string_view collection,
                              std::string_view label, std::string_view snapshot = {}) {
    return formTarget(lookup(content, operation), collection, label, snapshot);
}

inline std::string handle(const ContentSet &content, std::string_view operation, const Engine::Input &input,
                          bool repeated) {
    const std::array<ScriptValue, 6> args{std::string(operation), input.kind, input.key, input.x, input.y, repeated};
    return content.invokeView(target, "handle", args, {});
}

inline TutorialRemotePage observe(const ContentSet &content, std::string_view operation, const std::string &role) {
    const std::array<ScriptValue, 2> args{std::string(operation), role};
    return tutorialRemotePage(content.invokeView(target, "compose", args, {}));
}

using SelectView = std::function<const ContentSet *(std::string_view)>;

struct Form {
    enum class Direct { Desktop };
    const ContentSet &content;
    std::string operation, target, page;
    TutorialRemotePage observation;

    Form(const ContentSet &fallback, const SelectView &select, std::string_view name, std::string_view collection,
         std::string_view label)
        : Form(source(fallback, select, name), name, collection, label) {}

    Form(const ContentSet &views, std::string_view name, std::string_view collection, std::string_view label,
         const std::string &role = "form", std::string_view snapshot = {},
         std::vector<ScriptHostFunction> openBindings = {}, std::string_view initialPage = {})
        : content(views), operation(name), target(formTarget(content, operation, collection, label, snapshot)),
          page(initialPage.empty() ? content.invokeView(target, "open", {}, std::move(openBindings))
                                   : std::string(initialPage)) {
        if (page.empty() || page.size() > 256) throw std::runtime_error("Invalid form state");
        observation = observe(content, operation, role);
    }

    Form(const ContentSet &views, std::string_view name, Direct, std::string_view snapshot)
        : content(views), operation(name), target(name), observation(TutorialRemotePage::None) {
        const auto declared = views.desktopForm(target);
        if (!declared || *declared != snapshot)
            throw std::runtime_error("The requested desktop form is not registered for this snapshot");
        page = content.invokeView(target, "open", {}, {});
        if (page.empty() || page.size() > 256) throw std::runtime_error("Invalid form state");
    }

    ViewAction submit(std::span<const ScriptValue> args, std::vector<ScriptHostFunction> bindings = {}) const {
        auto result = handleView(content, target, args, std::move(bindings));
        if (!result.state.empty() && result.state != page) throw std::runtime_error("Unexpected form state");
        return result;
    }

    template<class... Extra>
    ViewAction dispatch(const Engine::Input &input, bool flag, bool repeated = false, const Extra &...extra) const {
        const auto action = handle(content, operation, input, repeated);
        if (action.empty()) return {};
        const std::array<ScriptValue, 3 + sizeof...(Extra)> args{page, action, flag, extra...};
        return submit(args);
    }

  private:
    static const ContentSet &source(const ContentSet &fallback, const SelectView &select, std::string_view name) {
        const auto *views = select ? select(name) : nullptr;
        return views ? *views : fallback;
    }
};
} // namespace HackerElite::GameEntry
