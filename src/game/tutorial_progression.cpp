// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/tutorial_progression.h"
#include "debug/log.h"
#include "game/game_session.h"
#include <algorithm>
#include <array>
#include <limits>
#include <nlohmann/json.hpp>
#include <stdexcept>

namespace HackerElite {
namespace {
constexpr std::string_view target = "hacker-elite:tutorial.progression";
constexpr std::array<std::string_view, 9> panes{"none", "hardware", "memory", "status",  "finance",
                                                "mail", "mission",  "other",  "composer"};
constexpr std::array<std::string_view, 3> maps{"hidden", "compact", "expanded"};
constexpr std::array<std::string_view, 12> pages{"none",           "welcome",     "user-id",       "main-menu",
                                                 "software-sales", "file-server", "other",         "mission-board",
                                                 "help-root",      "help-menu",   "help-document", "gateway-catalogue"};
constexpr std::array<std::string_view, 4> copierPhases{"source", "downloading", "destination", "stored"};
constexpr std::array<std::string_view, 7> events{"tick",     "continue",    "skip",         "select-desktop",
                                                 "recreate", "select-hack", "select-future"};
constexpr std::array<std::string_view, 25> hints{"tutorial-body",    "hardware",
                                                 "memory",           "status",
                                                 "finance",          "compose",
                                                 "software",         "date",
                                                 "location",         "pause",
                                                 "normal-speed",     "fast-speed",
                                                 "fastest-speed",    "first-task-priority",
                                                 "open-map",         "close-map",
                                                 "first-mail",       "first-mission",
                                                 "close-mission",    "disconnect",
                                                 "welcome-continue", "third-task-increase",
                                                 "mission-reply",    "attach-file",
                                                 "send-mail"};
template <class E, std::size_t N> std::string_view name(E value, const std::array<std::string_view, N> &names) {
    const auto index = static_cast<std::size_t>(value);
    if (index >= N)
        throw std::invalid_argument("Invalid tutorial event or observation");
    return names[index];
}
bool qualifiedId(std::string_view id) {
    const auto colon = id.find(':');
    if (colon == id.npos || colon == 0 || colon + 1 == id.size() || id.size() > 257)
        return false;
    for (std::size_t i = 0; i < id.size(); ++i) {
        const auto c = id[i];
        if (i != colon && !(c >= 'a' && c <= 'z') && !(c >= '0' && c <= '9') && c != '.' && c != '-' && c != '_')
            return false;
    }
    return true;
}
template <class T> const T &indexed(const std::vector<T> &values, std::span<const ScriptValue> arguments) {
    const auto index = std::get<std::int64_t>(arguments[0]);
    if (index <= 0 || static_cast<std::uint64_t>(index) > values.size())
        throw std::runtime_error("Tutorial observation index is outside its snapshot");
    return values[static_cast<std::size_t>(index - 1)];
}
bool text(std::string_view value, std::size_t limit) {
    if (value.size() > limit || value.find('\0') != value.npos) return false;
    try {
        (void)nlohmann::json(value).dump();
        return true;
    } catch (const nlohmann::json::exception &) {
        return false;
    }
}
} // namespace

TutorialPane tutorialPane(std::string_view tag) {
    const auto pane = std::ranges::find(panes, tag);
    if (pane == panes.end()) throw std::invalid_argument("Unknown tutorial pane observation");
    return static_cast<TutorialPane>(pane - panes.begin());
}
TutorialRemotePage tutorialRemotePage(std::string_view tag) {
    const auto page = std::ranges::find(pages, tag);
    if (page == pages.end()) throw std::invalid_argument("Unknown tutorial page observation");
    return static_cast<TutorialRemotePage>(page - pages.begin());
}
std::string_view tutorialRemotePageTag(TutorialRemotePage page) {
    return name(page, pages);
}
std::optional<TutorialHint> tutorialHint(std::string_view tag) {
    const auto found = std::ranges::find(hints, tag);
    if (found == hints.end()) return {};
    return static_cast<TutorialHint>(found - hints.begin());
}
void validateTutorialObservation(const TutorialObservation &observation) {
    (void)name(observation.pane, panes);
    (void)name(observation.map, maps);
    (void)tutorialRemotePageTag(observation.remotePage);
    if (!observation.attachmentTitle.empty()) {
        if (observation.pane != TutorialPane::Composer)
            throw std::invalid_argument("Tutorial attachment requires an open composer");
        if (!text(observation.attachmentTitle, 63)) throw std::invalid_argument("Invalid tutorial attachment title");
    }
}
struct TutorialProgression::Facts {
    struct File {
        std::string title;
        double version;
    };
    struct Task {
        std::string title, phase;
    };
    TutorialObservation display;
    bool connected;
    std::string remoteHost;
    std::vector<std::string> route;
    std::vector<File> files;
    std::vector<Task> tasks;
    std::int64_t selected = 0;
};
TutorialProgression::Facts TutorialProgression::capture(const TutorialObservation &observation) const {
    const auto &state = *_session.state();
    if (state.route.empty() || state.route.size() > 256 || state.route.front() != "127.0.0.1" ||
        (state.connected && state.route.size() < 2) || state.gateway.files.entries().size() > FileBank::maxFiles)
        throw std::runtime_error("Invalid tutorial world observation");
    Facts facts{
        observation, state.connected, state.connected ? state.route.back() : state.route.front(), state.route, {}, {}};
    for (const auto &address : facts.route) {
        if (address.empty() || !text(address, 23) || !state.findHost(address))
            throw std::runtime_error("Tutorial route has an invalid host");
    }
    for (const auto &file : state.gateway.files.entries())
        if (file) {
            file->data.validate();
            facts.files.push_back({file->data.title, file->data.version});
        }
    if (const auto *registry = _session.tasks()) {
        const auto records = registry->snapshot();
        if (records.size() > TaskCpuPolicy::maxTasks) throw std::runtime_error("Too many observed tutorial tasks");
        for (const auto &task : records) {
            const auto *copier = _session.fileCopier(task.handle);
            facts.tasks.push_back({task.title, copier ? std::string(name(copier->phase, copierPhases)) : ""});
            if (task.handle == registry->selected()) facts.selected = static_cast<std::int64_t>(facts.tasks.size());
        }
    }
    return facts;
}
TutorialProgression::TutorialProgression(const ContentSet &content, const GameSession &session, std::string locale,
                                       TutorialObservation observation, ScriptCancellation cancellation)
    : _content(content), _session(session), _locale(std::move(locale)),
      _sessionRevision(session.revision()), _cancellation(std::move(cancellation)) {
    if (!session.usesGameplay(content) || !session.state()->bootComplete)
        throw std::invalid_argument("Tutorial requires a booted session with the selected gameplay identity");
    const auto selected = content.behavior(target);
    const auto operation = selected.declaration.exports.find("advance");
    const std::vector signature{ScriptKind::Integer, ScriptKind::String, ScriptKind::String,
                                ScriptKind::String, ScriptKind::String, ScriptKind::String};
    if (!selected.requirements.contains("tutorial-progression-v6") || selected.declaration.stateSchema ||
        selected.declaration.exports.size() != 1 || operation == selected.declaration.exports.end() ||
        operation->second.arguments != signature || operation->second.result != ScriptKind::Integer)
        throw std::runtime_error("Tutorial requires tutorial-progression-v6 and "
                                 "advance(integer,string,string,string,string,string) -> integer");
    std::vector<ScriptHostFunction> hosts;
    const auto query = [&](std::string key, std::vector<ScriptKind> arguments, ScriptKind result, auto read) {
        hosts.push_back({std::move(key), std::move(arguments), result,
                         [this, read](std::span<const ScriptValue> values) -> ScriptValue {
                             if (!_invoking || !_facts)
                                 throw std::runtime_error("Tutorial observations require an active invocation");
                             return read(*_facts, values);
                         }});
    };
    query("is_connected", {}, ScriptKind::Boolean, [](const Facts &f, auto) -> ScriptValue { return f.connected; });
    query("remote_host", {}, ScriptKind::String, [](const Facts &f, auto) -> ScriptValue { return f.remoteHost; });
    query("remote_page", {}, ScriptKind::String,
          [](const Facts &f, auto) -> ScriptValue { return std::string(tutorialRemotePageTag(f.display.remotePage)); });
    query("software_menu_open", {}, ScriptKind::Boolean,
          [](const Facts &f, auto) -> ScriptValue { return f.display.softwareMenuOpen; });
    query("attachment_title", {}, ScriptKind::String,
          [](const Facts &f, auto) -> ScriptValue { return f.display.attachmentTitle; });
    query("route_count", {}, ScriptKind::Integer,
          [](const Facts &f, auto) -> ScriptValue { return static_cast<std::int64_t>(f.route.size()); });
    query("route_host", {ScriptKind::Integer}, ScriptKind::String,
          [](const Facts &f, auto a) -> ScriptValue { return indexed(f.route, a); });
    query("file_count", {}, ScriptKind::Integer,
          [](const Facts &f, auto) -> ScriptValue { return static_cast<std::int64_t>(f.files.size()); });
    query("file_title", {ScriptKind::Integer}, ScriptKind::String,
          [](const Facts &f, auto a) -> ScriptValue { return indexed(f.files, a).title; });
    query("file_version", {ScriptKind::Integer}, ScriptKind::Number,
          [](const Facts &f, auto a) -> ScriptValue { return indexed(f.files, a).version; });
    query("task_count", {}, ScriptKind::Integer,
          [](const Facts &f, auto) -> ScriptValue { return static_cast<std::int64_t>(f.tasks.size()); });
    query("task_title", {ScriptKind::Integer}, ScriptKind::String,
          [](const Facts &f, auto a) -> ScriptValue { return indexed(f.tasks, a).title; });
    query("task_phase", {ScriptKind::Integer}, ScriptKind::String,
          [](const Facts &f, auto a) -> ScriptValue { return indexed(f.tasks, a).phase; });
    query("selected_task", {}, ScriptKind::Integer, [](const Facts &f, auto) -> ScriptValue { return f.selected; });
    hosts.push_back({"lesson", {ScriptKind::String, ScriptKind::String, ScriptKind::Boolean}, ScriptKind::Nil,
        [this](std::span<const ScriptValue> values) -> ScriptValue {
            const auto &id = std::get<std::string>(values[0]);
            const auto &narrative = std::get<std::string>(values[1]);
            if (!qualifiedId(id) || !qualifiedId(narrative))
                throw std::runtime_error("Tutorial lesson requires bounded qualified IDs");
            stage(TutorialLesson{id, narrative, _content.lookup(target, _locale, narrative), std::get<bool>(values[2]), {}});
            return {};
        }});
    hosts.push_back({"hint", {ScriptKind::String}, ScriptKind::Nil,
        [this](std::span<const ScriptValue> values) -> ScriptValue {
            if (!_invoking || !_pending)
                throw std::runtime_error("Tutorial hint requires a lesson in this invocation");
            const auto hint = tutorialHint(std::get<std::string>(values[0]));
            if (!hint) throw std::runtime_error("Unknown tutorial hint target");
            auto &targets = _pending->hints;
            if (targets.size() == maxTutorialHints || std::ranges::find(targets, *hint) != targets.end())
                throw std::runtime_error("Tutorial lesson has too many or duplicate hints");
            targets.push_back(*hint);
            return {};
        }});
    hosts.push_back({"suspend", {}, ScriptKind::Nil, [this](std::span<const ScriptValue>) -> ScriptValue {
        stage(std::nullopt);
        return {};
    }});
    _instance = content.activate(target, std::move(hosts), _cancellation);
    advance("start", observation, true);
}
void TutorialProgression::stage(std::optional<TutorialLesson> lesson) {
    if (!_invoking || _emitted)
        throw std::runtime_error("Tutorial permits one semantic outcome per invocation");
    _pending = std::move(lesson);
    _emitted = true;
}
bool TutorialProgression::checkActive() {
    const auto *state = _session.state();
    if (!_failed && ((_cancellation && _cancellation->load()) || _session.revision() != _sessionRevision ||
        !state || !state->bootComplete || !_session.usesGameplay(_content))) {
        _failed = true;
        _instance->cancel();
    }
    return !_failed;
}
void TutorialProgression::update(TutorialEvent event, TutorialObservation observation) {
    advance(name(event, events), observation);
}
void TutorialProgression::advance(std::string_view event, TutorialObservation observation, bool starting) {
    validateTutorialObservation(observation);
    const auto pane = name(observation.pane, panes), map = name(observation.map, maps);
    if (!checkActive())
        throw std::runtime_error("Tutorial provider '" + provider() + "' is inactive");
    try {
        const auto &state = *_session.state();
        const auto facts = capture(observation);
        const std::array<ScriptValue, 6> arguments{_snapshot.state, std::string(event), std::string(pane), std::string(map),
            state.messages.empty() ? std::string{} : state.messages.front().from.key,
            state.missions.empty() ? std::string{} : state.missions.front().employer.key};
        _pending.reset();
        _emitted = false;
        _invoking = true;
        _facts = &facts;
        const auto next = std::get<std::int64_t>(_instance->invoke("advance", arguments, _cancellation));
        _invoking = false;
        _facts = nullptr;
        if (next < 0 || (starting && !_emitted) || !checkActive() ||
            (_emitted && _snapshot.revision == std::numeric_limits<std::uint64_t>::max()))
            throw std::runtime_error("Invalid tutorial state or cancelled publication");
        if (_emitted) {
            _snapshot.lesson.swap(_pending);
            ++_snapshot.revision;
        }
        const bool changed = _snapshot.state != next;
        _snapshot.state = next;
        if (_emitted || changed)
            HE_DEBUG(1, Debug::Component::Tutorial, "Tutorial outcome published provider=%s event=%.*s revision=%llu lesson=%s continue=%u hints=%zu",
                     provider().c_str(), static_cast<int>(event.size()), event.data(),
                     static_cast<unsigned long long>(_snapshot.revision), _snapshot.lesson ? _snapshot.lesson->id.c_str() : "suspended",
                     static_cast<unsigned>(_snapshot.lesson && _snapshot.lesson->canContinue),
                     _snapshot.lesson ? _snapshot.lesson->hints.size() : std::size_t{0});
        else if (event != "tick")
            HE_DEBUG(2, Debug::Component::Tutorial, "Tutorial action retained current objective event=%.*s pane=%.*s map=%.*s",
                     static_cast<int>(event.size()), event.data(), static_cast<int>(pane.size()), pane.data(),
                     static_cast<int>(map.size()), map.data());
        _pending.reset();
    } catch (const std::exception &error) {
        _invoking = false;
        _facts = nullptr;
        _pending.reset();
        _failed = true;
        _instance->cancel();
        throw std::runtime_error("Tutorial provider '" + provider() + "' advance failed: " + error.what());
    }
}
} // namespace HackerElite
