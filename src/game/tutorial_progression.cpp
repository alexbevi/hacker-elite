// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/tutorial_progression.h"
#include "game/game_session.h"
#include "profiles/onboarding_identity.h"
#include <algorithm>
#include <array>
#include <limits>
#include <stdexcept>

namespace HackerElite {
namespace {
constexpr std::string_view target = "org.hackerelite.base:tutorial.progression";
constexpr std::array<std::string_view, 8> panes{"none", "hardware", "memory", "status", "finance", "mail", "mission", "other"};
constexpr std::array<std::string_view, 3> maps{"hidden", "compact", "expanded"};
constexpr std::array<std::string_view, 5> events{"tick", "continue", "skip", "select-desktop", "recreate"};
constexpr std::array<std::string_view, 19> hints{
    "tutorial-body", "hardware", "memory", "status", "finance", "compose", "software", "date", "location",
    "pause", "normal-speed", "fast-speed", "fastest-speed", "first-task-priority", "open-map", "close-map",
    "first-mail", "first-mission", "close-mission"};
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
}
TutorialProgression::TutorialProgression(const ContentSet &content, const GameSession &session, std::string locale,
                                       TutorialObservation observation, ScriptCancellation cancellation)
    : _content(content), _session(session), _locale(std::move(locale)), _identity(content.sha256()),
      _sessionRevision(session.revision()), _cancellation(std::move(cancellation)) {
    if (!session.state() || !session.state()->bootComplete ||
        onboardingCompatibility(session.state()->profile, captureOnboardingIdentity(content)) != OnboardingCompatibility::Compatible)
        throw std::invalid_argument("Tutorial requires a booted session with the selected gameplay identity");
    const auto selected = content.behavior(target);
    const auto operation = selected.declaration.exports.find("advance");
    const std::vector signature{ScriptKind::Integer, ScriptKind::String, ScriptKind::String,
                                ScriptKind::String, ScriptKind::String, ScriptKind::String};
    if (!selected.requirements.contains("tutorial-progression-v2") || selected.declaration.stateSchema ||
        selected.declaration.exports.size() != 1 || operation == selected.declaration.exports.end() ||
        operation->second.arguments != signature || operation->second.result != ScriptKind::Integer)
        throw std::runtime_error("Tutorial requires tutorial-progression-v2 and advance(integer,string,string,string,string,string) -> integer");
    std::vector<ScriptHostFunction> hosts;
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
            const auto found = std::ranges::find(hints, std::get<std::string>(values[0]));
            if (found == hints.end()) throw std::runtime_error("Unknown tutorial hint target");
            const auto hint = static_cast<TutorialHint>(found - hints.begin());
            auto &targets = _pending->hints;
            if (targets.size() == maxTutorialHints || std::ranges::find(targets, hint) != targets.end())
                throw std::runtime_error("Tutorial lesson has too many or duplicate hints");
            targets.push_back(hint);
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
        !state || !state->bootComplete || _content.sha256() != _identity ||
        !state->profile.identity || state->profile.identity->sha256 != _identity)) {
        _failed = true;
        _instance->cancel();
    }
    return !_failed;
}
void TutorialProgression::update(TutorialEvent event, TutorialObservation observation) {
    advance(name(event, events), observation);
}
void TutorialProgression::advance(std::string_view event, TutorialObservation observation, bool starting) {
    const auto pane = name(observation.pane, panes), map = name(observation.map, maps);
    if (!checkActive())
        throw std::runtime_error("Tutorial provider '" + provider() + "' is inactive");
    try {
        const auto &state = *_session.state();
        const std::array<ScriptValue, 6> arguments{_snapshot.state, std::string(event), std::string(pane), std::string(map),
            state.messages.empty() ? std::string{} : state.messages.front().subject.key,
            state.missions.empty() ? std::string{} : state.missions.front().employer.key};
        _pending.reset();
        _emitted = false;
        _invoking = true;
        const auto next = std::get<std::int64_t>(_instance->invoke("advance", arguments, _cancellation));
        _invoking = false;
        if (next < 0 || (starting && !_emitted) || !checkActive() ||
            (_emitted && _snapshot.revision == std::numeric_limits<std::uint64_t>::max()))
            throw std::runtime_error("Invalid tutorial state or cancelled publication");
        if (_emitted) {
            _snapshot.lesson.swap(_pending);
            ++_snapshot.revision;
        }
        _snapshot.state = next;
        _pending.reset();
    } catch (const std::exception &error) {
        _invoking = false;
        _pending.reset();
        _failed = true;
        _instance->cancel();
        throw std::runtime_error("Tutorial provider '" + provider() + "' advance failed: " + error.what());
    }
}
} // namespace HackerElite
