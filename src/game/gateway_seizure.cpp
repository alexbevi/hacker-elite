// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/gateway_seizure.h"
#include "engine/pack_rule.h"
#include "game/game_date.h"
#include "game/game_date_text.h"
#include "game/obituary.h"
#include "game/session_mail.h"
#include "game/session_state.h"
#include "game/world_schedule.h"
#include <algorithm>
#include <array>
#include <iterator>
#include <memory>
#include <tuple>
#include <utility>

namespace HackerElite {
namespace {
void require(bool value) {
    if (!value) throw std::runtime_error("Invalid gateway-seizure contract or candidate");
}
std::int32_t integer(const ScriptValue &value) {
    const auto n = std::get<std::int64_t>(value);
    require(n >= INT32_MIN && n <= INT32_MAX); return std::int32_t(n);
}
}
std::int32_t applyGatewayWarningProximity(const ContentSet &content, std::string_view target, std::int32_t proximity,
                                         std::int32_t increment,
                                         ScriptCancellation cancellation) {
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    const auto apply = exports.find("apply");
    using enum ScriptKind;
    require(selected.requirements.contains("gateway-warning-proximity-v1") && !selected.declaration.stateSchema &&
            exports.size() == 1 && apply != exports.end() &&
            apply->second.arguments == std::vector{Integer, Integer} && apply->second.result == Integer);
    const std::array<ScriptValue, 2> args{std::int64_t(proximity), std::int64_t(increment)};
    auto rule = content.activate(target, {}, cancellation);
    return integer(rule->invoke("apply", args, std::move(cancellation)));
}

GatewaySeizureRule::GatewaySeizureRule(const ContentSet &content, std::string_view target, ScriptCancellation cancellation)
    : _content(&content), _target(target), _cancellation(std::move(cancellation)) {
    const auto selected = content.behavior(_target);
    _provider = selected.provider;
    require(selected.requirements.contains("gateway-seizure-v2") && !selected.declaration.stateSchema &&
        selected.declaration.exports.size() == 2);
    for (const auto &[name, args, kind] : std::array{
        std::tuple{"warning", std::vector{ScriptKind::Integer}, ScriptKind::Integer},
        std::tuple{"resolve", std::vector<ScriptKind>{}, ScriptKind::Nil}}) {
        const auto entry = selected.declaration.exports.find(name);
        require(entry != selected.declaration.exports.end() && entry->second.arguments == args && entry->second.result == kind);
    }
}
bool GatewaySeizureRule::checkActive() {
    if (_cancellation && _cancellation->load()) _failed = true;
    return !_failed;
}
void GatewaySeizureRule::active() { require(_running && checkActive()); }
void GatewaySeizureRule::result(bool valid) {
    if (valid) return;
    _failed = true; throw std::runtime_error("Gateway seizure policy returned an invalid result: " + _provider);
}
std::vector<ScriptHostFunction> GatewaySeizureRule::observations(const GatewaySeizureFacts &facts) {
    return {
        {"is_player", {}, ScriptKind::Boolean, [this, &facts](std::span<const ScriptValue>) -> ScriptValue {
            active(); return facts.player;
        }},
        {"captured_id", {}, ScriptKind::Integer, [this, &facts](std::span<const ScriptValue>) -> ScriptValue {
            active(); return std::int64_t(facts.capturedId);
        }},
        {"current_id_known", {}, ScriptKind::Boolean, [this, &facts](std::span<const ScriptValue>) -> ScriptValue {
            active(); return facts.currentId.has_value();
        }},
        {"current_id", {}, ScriptKind::Integer, [this, &facts](std::span<const ScriptValue>) -> ScriptValue {
            active(); require(facts.currentId.has_value()); return std::int64_t(*facts.currentId);
        }}
    };
}
ScriptValue GatewaySeizureRule::invoke(std::string_view operation, std::span<const ScriptValue> arguments,
                                     std::vector<ScriptHostFunction> hosts) {
    require(!_running && checkActive());
    try {
        auto instance = _content->activate(_target, std::move(hosts), _cancellation);
        _running = true;
        auto value = instance->invoke(operation, arguments, _cancellation);
        _running = false; require(checkActive()); return value;
    } catch (const ScriptError &error) {
        _running = false; _failed = true;
        throw ScriptError(error.reason, "Gateway seizure policy failed: " + _provider);
    } catch (...) {
        _running = false; _failed = true;
        throw std::runtime_error("Gateway seizure policy failed: " + _provider);
    }
}
std::int32_t GatewaySeizureRule::warning(const GatewaySeizureFacts &facts, std::int32_t proximity) {
    const std::array<ScriptValue, 1> args{std::int64_t(proximity)};
    const auto value = std::get<std::int64_t>(invoke("warning", args, observations(facts)));
    result(value >= INT32_MIN && value <= INT32_MAX); return std::int32_t(value);
}
GatewaySeizureOutcome GatewaySeizureRule::resolve(const GatewaySeizureFacts &facts) {
    auto hosts = observations(facts);
    std::optional<GatewaySeizureOutcome> outcome;
    hosts.push_back({"outcome", {ScriptKind::String, ScriptKind::Integer, ScriptKind::Integer}, ScriptKind::Nil,
        [&](std::span<const ScriptValue> args) -> ScriptValue {
            active(); require(!outcome);
            const auto &name = std::get<std::string>(args[0]);
            const auto uplink = integer(args[1]), neuro = integer(args[2]);
            require(name == "none" || name == "escape" || name == "disavow");
            require(name != "none" || (uplink == 0 && neuro == 0));
            require(facts.player || name == "none");
            outcome = {name == "none" ? GatewaySeizureKind::None :
                name == "escape" ? GatewaySeizureKind::Escaped : GatewaySeizureKind::Disavowed, uplink, neuro};
            return {};
        }});
    (void)invoke("resolve", {}, std::move(hosts)); result(outcome.has_value()); return *outcome;
}

namespace {
class GatewaySeizureDispatch {
public:
    GatewaySeizureDispatch(const ContentSet &content, SessionState &candidate, SessionMail &mail,
                           const WorldEvent &event, ScriptCancellation cancellation)
        : _content(content), _candidate(candidate), _mail(mail), _payload(savedCapture(event)),
          _warning(isGatewaySeizureWarningEvent(event)), _cancellation(std::move(cancellation)) {}

    void bind(std::vector<ScriptHostFunction> &actions, const ResolvedBehavior &handler, std::string_view target,
              std::string_view owner) {
        using enum ScriptKind;
        const bool scriptedEffects = handler.requirements.contains("gateway-seizure-effects-v1");
        const bool selectsRule = handler.requirements.contains("pack-gateway-seizure-selector-v1");
        actions.push_back({"seizure_warning", {}, Boolean, [this](auto) { return _warning; }});
        actions.push_back({"seizure_subject", {}, String, [this](auto) { return _payload.name; }});
        actions.push_back({"seizure_gateway_id", {}, Integer,
            [this](auto) { return std::int64_t(_payload.gatewayId); }});
        if (selectsRule) {
            actions.push_back(packRuleOperation("select_gateway_seizure_subject", Nil, owner, handler,
                "Unavailable Gateway seizure subject rule", [this](std::string_view rule) -> ScriptValue {
                    if (_subjectRule || _preparedWarning || _prepared || _applied)
                        throw std::runtime_error("Gateway seizure subject must be selected once before preparation");
                    _subjectRule.emplace(rule);
                    return {};
                }));
        }
        if (_warning && handler.requirements.contains("pack-gateway-warning-effects-v1")) {
            actions.push_back(packRuleOperation("prepare_gateway_warning", Nil, owner, handler,
                "Unavailable Gateway warning selector", [this](std::string_view selector) { return stageWarning(selector); }));
            actions.push_back(warningProjectionBinding(owner, handler));
        }
        if (_warning && selectsRule) {
            actions.push_back(packRuleOperation("select_gateway_warning", Nil, owner, handler,
                "Unavailable Gateway warning selector", [this](std::string_view selector) { return warn(selector); }));
            return;
        }
        if (_warning) {
            actions.push_back({"warn_gateway_seizure", {String, Integer}, Nil, [this](auto args) {
                checkIdentity(args);
                return warn();
            }});
            if (!scriptedEffects)
                actions.push_back({"apply", {}, Nil, [this](auto) { return warn(); }});
            return;
        }

        if (scriptedEffects) {
            auto effects = completionBindings(target);
            if (selectsRule) {
                actions.push_back(packRuleOperation("select_gateway_seizure", String, owner, handler,
                    "Unavailable Gateway seizure selector", [this](std::string_view selector) { return prepare(selector); }));
            } else {
                actions.push_back({"prepare_gateway_seizure", {String, Integer}, String, [this](auto args) {
                    checkIdentity(args);
                    return prepare();
                }});
            }
            actions.insert(actions.end(), std::make_move_iterator(effects.begin()), std::make_move_iterator(effects.end()));
            return;
        }

        actions.push_back({"resolve_gateway_seizure", {String, Integer}, Nil, [this](auto args) {
            checkIdentity(args);
            return applyLegacy();
        }});
        actions.push_back({"apply", {}, Nil, [this](auto) { return applyLegacy(); }});
    }

    bool applied() const { return _applied; }

private:
    static const GatewaySeizureEventData &savedCapture(const WorldEvent &event) {
        if (!isGatewaySeizureEvent(event) || !event.seizure)
            throw std::runtime_error("Gateway seizure effect requires a saved seizure capture");
        return *event.seizure;
    }

    void checkIdentity(std::span<const ScriptValue> args) const {
        if (std::get<std::string>(args[0]) != _payload.name || std::get<std::int64_t>(args[1]) != _payload.gatewayId)
            throw std::runtime_error("Gateway seizure requires the saved subject and gateway");
    }

    static constexpr std::string_view legacySelector = "hacker-elite:world.gateway-seizure-selector";

    std::string selectRule(std::string_view selector) const {
        const std::array<ScriptValue, 1> args{_warning};
        std::array<std::string, 1> selection;
        selectPackPolicyTargets(_content, selector, "gateway-seizure-selector-v1", selection, _cancellation, args);
        return std::move(selection.front());
    }

    ScriptHostFunction warningProjectionBinding(std::string_view owner, const ResolvedBehavior &handler) {
        return packRuleOperation("apply_gateway_warning", ScriptKind::Nil, owner, handler,
            "Unavailable Gateway warning proximity rule", [this](std::string_view rule) { return applyWarning(rule); });
    }

    ScriptValue warn(std::string_view selector = legacySelector) {
        constexpr auto flow = "hacker-elite:world.gateway-warning-legacy-effects";
        invokeCheckedPackEffect(_content, flow, "pack-gateway-warning-effects-v1", {
            {"prepare_gateway_warning", {}, ScriptKind::Nil, [this, selector](auto) { return stageWarning(selector); }},
            warningProjectionBinding("hacker-elite", _content.behavior(flow)),
        }, _cancellation);
        if (!_applied) throw std::runtime_error("Legacy Gateway warning omitted its effect");
        return {};
    }

    ScriptValue prepare(std::string_view selector = legacySelector) {
        if (_prepared) throw std::runtime_error("Duplicate Gateway seizure preparation");
        _prepared = resolve(selectRule(selector));
        switch (_prepared->kind) {
        case GatewaySeizureKind::None: return std::string("none");
        case GatewaySeizureKind::Escaped: return std::string("escape");
        case GatewaySeizureKind::Disavowed: return std::string("disavow");
        }
        throw std::logic_error("Unknown Gateway seizure outcome");
    }

    const GatewaySeizureOutcome &requireOutcome(GatewaySeizureKind kind) const {
        if (_applied || !_prepared || _prepared->kind != kind)
            throw std::runtime_error("Gateway seizure effect must match its prepared outcome");
        return *_prepared;
    }

    std::vector<ScriptHostFunction> completionBindings(std::string_view producer) {
        using enum ScriptKind;
        return {
            {"finish_gateway_seizure", {}, Nil, [this](auto) -> ScriptValue {
                requireOutcome(GatewaySeizureKind::None);
                _applied = true;
                return {};
            }},
            {"apply_gateway_escape", {}, Nil, [this](auto) -> ScriptValue {
                applyEscape(requireOutcome(GatewaySeizureKind::Escaped));
                _applied = true;
                return {};
            }},
            {"capture_gateway_disavowal", {String}, Nil, [this, producer = std::string(producer)](auto args) -> ScriptValue {
                requireOutcome(GatewaySeizureKind::Disavowed);
                captureDisavowal(producer, std::get<std::string>(args[0]));
                _applied = true;
                return {};
            }},
        };
    }

    ScriptValue applyLegacy() {
        if (_applied) throw std::runtime_error("Duplicate pack event effect");
        auto effects = completionBindings(gatewaySeizureTarget);
        effects.push_back({"prepare_gateway_seizure", {}, ScriptKind::String, [this](auto) { return prepare(); }});
        invokeCheckedPackEffect(_content, "hacker-elite:world.gateway-seizure-legacy-effects",
                                "legacy-seizure-effects-v1", std::move(effects), _cancellation);
        if (!_applied) throw std::runtime_error("Legacy Gateway seizure omitted its effect");
        return {};
    }

    bool playerSubject() const;
    ScriptValue stageWarning(std::string_view selector);
    ScriptValue applyWarning(std::string_view target);
    GatewaySeizureOutcome resolve(std::string_view target);
    void applyEscape(const GatewaySeizureOutcome &outcome);
    void captureDisavowal(std::string producer, std::string key);

    const ContentSet &_content;
    SessionState &_candidate;
    SessionMail &_mail;
    const GatewaySeizureEventData &_payload;
    const bool _warning;
    ScriptCancellation _cancellation;
    struct Warning {
        std::int32_t proximity, increment;
    };
    std::optional<Warning> _preparedWarning;
    std::optional<GatewaySeizureOutcome> _prepared;
    std::optional<std::string> _subjectRule;
    bool _applied = false;
};

bool GatewaySeizureDispatch::playerSubject() const {
    constexpr std::string_view defaultTarget = "hacker-elite:world.gateway-seizure-subject";
    const std::string_view target = _subjectRule ? std::string_view(*_subjectRule) : defaultTarget;
    if (_content.behavior(target).declaration.stateSchema)
        throw std::runtime_error("Gateway seizure subject policy must be stateless");
    const auto rule = _content.activate(target, {}, _cancellation);
    const std::array<ScriptValue, 1> args{_payload.name};
    return std::get<bool>(rule->invoke("classify", args, _cancellation));
}

ScriptValue GatewaySeizureDispatch::stageWarning(std::string_view selector) {
    if (_applied || _preparedWarning) throw std::runtime_error("Duplicate Gateway warning preparation");
    const auto &gateway = _candidate.gateway;
    if (!gateway.proximity) throw std::runtime_error("Gateway proximity history is unknown");
    const auto target = selectRule(selector);
    GatewaySeizureRule rule(_content, target, _cancellation);
    const auto delta = rule.warning({playerSubject(), _payload.gatewayId, gateway.instanceId}, *gateway.proximity);
    _preparedWarning = Warning{*gateway.proximity, delta};
    return {};
}

ScriptValue GatewaySeizureDispatch::applyWarning(std::string_view target) {
    auto &gateway = _candidate.gateway;
    if (_applied || !_preparedWarning || gateway.proximity != _preparedWarning->proximity)
        throw std::runtime_error("Gateway warning requires its prepared proximity");
    gateway.proximity = applyGatewayWarningProximity(_content, target, _preparedWarning->proximity,
                                                     _preparedWarning->increment, _cancellation);
    _preparedWarning.reset();
    _applied = true;
    return {};
}

GatewaySeizureOutcome GatewaySeizureDispatch::resolve(std::string_view target) {
    const bool player = playerSubject();
    if (!player && !_candidate.findActor(_payload.name))
        throw std::runtime_error("Seizure person is unavailable");
    GatewaySeizureRule rule(_content, target, _cancellation);
    const auto outcome = rule.resolve({player, _payload.gatewayId, _candidate.gateway.instanceId});
    if (outcome.kind != GatewaySeizureKind::Escaped && (outcome.uplinkDelta || outcome.neuromancerDelta))
        throw std::runtime_error("Non-escape seizure rating effects are unavailable");
    return outcome;
}

void GatewaySeizureDispatch::applyEscape(const GatewaySeizureOutcome &outcome) {
    _candidate = _mail.prepareGatewayEscape(_candidate, {outcome.uplinkDelta, outcome.neuromancerDelta});
}

void GatewaySeizureDispatch::captureDisavowal(std::string producer, std::string key) {
    SessionText reason{std::move(producer), std::move(key),
        {{"date", formatGameDate(_content.catalogs(), "en", GameDate(_candidate.date)).longText.message.text},
         {"reason", formatSessionText(_content, "en", _payload.reason)}}};
    _candidate.obituary = captureObituary(_content, _candidate, std::move(reason), _cancellation);
}

} // namespace

std::function<bool()> bindGatewaySeizureEvent(std::string_view effect, std::vector<ScriptHostFunction> &actions,
    const ContentSet &content, SessionState &candidate, SessionMail &mail, const WorldEvent &event,
    const ResolvedBehavior &handler, std::string_view target, ScriptCancellation cancellation) {
    if (effect != "gateway-seizure") return {};
    auto seizure = std::make_shared<GatewaySeizureDispatch>(content, candidate, mail, event, std::move(cancellation));
    seizure->bind(actions, handler, target, event.pack.owner);
    return [seizure = std::move(seizure)] { return seizure->applied(); };
}

} // namespace HackerElite
