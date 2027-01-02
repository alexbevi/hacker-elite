// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/gateway_exchange.h"
#include "engine/pack_rule.h"
#include "game/game_session.h"
#include "game/gateway_catalogue.h"
#include "game/incoming_mail.h"
#include "game/player_balance_change.h"
#include "game/player_financial.h"
#include "game/session_random.h"
#include "game/session_record_codec.h"
#include "debug/log.h"
#include "i18n/utf8.h"
#include <algorithm>
#include <array>
#include <bit>
#include <exception>
#include <type_traits>

namespace HackerElite {
namespace {
using Kind = ScriptKind;
constexpr char deliveryFeature[] = "gateway-exchange-v2";
std::string gatewayExchangeSender(const ContentSet &content, const ScriptCancellation &cancellation,
                                 std::string_view target = "hacker-elite:gateway.exchange-sender");
void require(bool valid, const char *reason) {
    if (!valid) throw std::runtime_error(reason);
}
void stopped(const ScriptCancellation &cancellation) {
    if (cancellation && cancellation->load())
        throw ScriptError(ScriptFailure::Cancelled, "Gateway exchange cancelled");
}
std::unique_ptr<BehaviorInstance> activate(const ContentSet &content, std::vector<ScriptHostFunction> hosts,
                                           const ScriptCancellation &cancellation) {
    const auto selected = content.behavior(gatewayExchangeTarget);
    const auto matches = [&](std::string_view name, std::vector<Kind> arguments, Kind result) {
        const auto found = selected.declaration.exports.find(name);
        return found != selected.declaration.exports.end() && found->second.arguments == arguments &&
               found->second.result == result;
    };
    const bool scriptedDelivery = selected.requirements.contains(deliveryFeature);
    require((scriptedDelivery || selected.requirements.contains("gateway-exchange-v1")) &&
                !selected.declaration.stateSchema && selected.declaration.exports.size() == (scriptedDelivery ? 3 : 2) &&
                matches("order", {Kind::Integer, Kind::Integer, Kind::Integer, Kind::Boolean}, Kind::Integer) &&
                matches("install", std::vector<Kind>(6, Kind::Integer), Kind::Nil) &&
                (!scriptedDelivery || matches("deliver", {Kind::Integer, Kind::Integer}, Kind::Boolean)),
            "Gateway exchange provider has an invalid contract");
    return content.activate(gatewayExchangeTarget, std::move(hosts), cancellation);
}
SessionText exchangeText(std::string_view key, MessageArguments arguments = {}) {
    return {std::string(gatewayExchangeTarget), "hacker-elite:gateway.exchange." + std::string(key),
            std::move(arguments)};
}
MailResponse authoredExchangeNotice(const ContentSet &content, const ScriptCancellation &cancellation,
                                    std::string_view producer, std::span<const ScriptValue> args,
                                    MessageArguments bodyArguments = {}) {
    const auto field = [producer](const ScriptValue &key, MessageArguments arguments = {}) {
        return SessionText{std::string(producer), std::get<std::string>(key), std::move(arguments)};
    };
    return {gatewayExchangeSender(content, cancellation), field(args[0]), field(args[1]),
            field(args[2], std::move(bodyArguments))};
}

MailResponse legacyExchangeNotice(const ContentSet &content, std::string_view stage,
                                  const ScriptCancellation &cancellation, MessageArguments arguments = {}) {
    constexpr std::string_view target = "hacker-elite:gateway.exchange-legacy-notice";
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    const auto describe = exports.find("describe");
    require(selected.requirements.contains("gateway-legacy-notice-v1") && !selected.declaration.stateSchema &&
                exports.size() == 1 && describe != exports.end() &&
                describe->second.arguments == std::vector{Kind::String} && describe->second.result == Kind::Nil,
            "Gateway legacy notice provider has an invalid contract");

    std::optional<MailResponse> notice;
    bool running = false;
    auto rule = content.activate(target, {
        {"notice", {Kind::String, Kind::String, Kind::String}, Kind::Nil, [&](auto args) -> ScriptValue {
            require(running && !notice, "Gateway exchange requires one legacy notice");
            notice = authoredExchangeNotice(content, cancellation, gatewayExchangeTarget, args, std::move(arguments));
            return {};
        }},
    }, cancellation);
    const std::array<ScriptValue, 1> args{std::string(stage)};
    running = true;
    (void)rule->invoke("describe", args, cancellation);
    running = false;
    require(notice.has_value(), "Gateway exchange legacy notice is missing");
    return std::move(*notice);
}

std::optional<MailResponse> legacyRemovalNotice(const ContentSet &content, std::string items,
                                                const ScriptCancellation &cancellation) {
    constexpr auto target = "hacker-elite:gateway.exchange-removal-admission";
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    const auto admits = exports.find("admits");
    require(selected.requirements.contains("gateway-removal-admission-v1") && !selected.declaration.stateSchema &&
                exports.size() == 1 && admits != exports.end() &&
                admits->second.arguments == std::vector{Kind::String} && admits->second.result == Kind::Boolean,
            "Gateway legacy removal admission policy has an invalid contract");

    auto rule = content.activate(target, {}, cancellation);
    const std::array<ScriptValue, 1> args{items};
    if (!std::get<bool>(rule->invoke("admits", args, cancellation))) return std::nullopt;
    return legacyExchangeNotice(content, "removed", cancellation, {{"items", std::move(items)}});
}

std::size_t index(const ScriptValue &value, std::size_t size) {
    const auto ordinal = std::get<std::int64_t>(value);
    require(ordinal > 0 && std::uint64_t(ordinal) <= size, "Gateway exchange device ordinal is out of range");
    return std::size_t(ordinal - 1);
}
constexpr std::string_view legacyRemovalNoticeTarget = "hacker-elite:gateway.exchange-removals";

struct RemovedHardware {
    std::string_view kind;
    MessageArguments arguments;
};

std::optional<MailResponse> composeRemovalNotice(const ContentSet &content, std::span<const RemovedHardware> removed,
                                                std::string_view target, const ScriptCancellation &cancellation) {
    if (removed.empty()) return std::nullopt;

    const auto selected = content.behavior(target);
    const bool authoredNotice = selected.requirements.contains("gateway-removal-notice-v1");
    const auto &exports = selected.declaration.exports;
    const auto compose = exports.find(authoredNotice ? "compose_notice" : "compose");
    require(selected.requirements.contains("gateway-exchange-v1") && !selected.declaration.stateSchema &&
                compose != exports.end() &&
                compose->second.arguments == std::vector{Kind::Integer} && compose->second.result == (authoredNotice ? Kind::Nil : Kind::String),
            "Gateway removal notice provider has an invalid contract");

    bool composing = false;
    const auto item = [&](auto args) -> const RemovedHardware & {
        require(composing, "Gateway removal notice host requires an active composition");
        return removed[index(args[0], removed.size())];
    };
    std::vector<ScriptHostFunction> hosts{
        {"item_kind", {Kind::Integer}, Kind::String, [&](auto args) -> ScriptValue {
            return std::string(item(args).kind);
        }},
        {"item_label", {Kind::Integer, Kind::String}, Kind::String, [&](auto args) -> ScriptValue {
            const auto &entry = item(args);
            const auto &key = std::get<std::string>(args[1]);
            if (key.empty()) {
                require(entry.kind == "security", "Only a security device can be named directly");
                return std::get<std::string>(entry.arguments.at("name"));
            }
            return content.format(target, "en", key, entry.arguments).message.text;
        }},
    };
    std::optional<MailResponse> notice;
    if (authoredNotice) {
        hosts.push_back({"removal_notice", std::vector(4, Kind::String), Kind::Nil, [&](auto args) -> ScriptValue {
            require(composing && !notice, "Gateway exchange can stage one removal notice");
            notice = authoredExchangeNotice(content, cancellation, target, args,
                                            {{"items", std::get<std::string>(args[3])}});
            return {};
        }});
    }
    auto rule = content.activate(target, std::move(hosts), cancellation);
    const std::array<ScriptValue, 1> args{std::int64_t(removed.size())};
    composing = true;
    auto result = rule->invoke(compose->first, args, cancellation);
    if (authoredNotice) return notice;

    return legacyRemovalNotice(content, std::get<std::string>(std::move(result)), cancellation);
}

std::int32_t negate(std::int32_t value) { return std::bit_cast<std::int32_t>(0u - std::uint32_t(value)); }
} // namespace

std::optional<GatewayExchange> pendingGatewayExchange(const SessionState &state) {
    if (!state.worldSchedule) return std::nullopt;
    const auto &events = state.worldSchedule->events;
    const auto order = std::ranges::find_if(events, isGatewayExchangeEvent);
    if (order == events.end()) return std::nullopt;
    return gatewayExchangeOrder(*order);
}

void queueGatewayExchange(WorldSchedule &schedule, std::uint32_t date, const GatewayExchange &order) {
    require(std::ranges::none_of(schedule.events, isGatewayExchangeEvent), "Gateway exchange already queued");
    schedule.insertPack(date, {"hacker-elite", std::string(gatewayExchangeEventName),
                              SessionRecordCodec::exchangeJson(order).dump(), true});
}

namespace {
void stageGatewayExchange(const ContentSet &content, SessionState &candidate, const GatewayExchange &order,
                          std::uint32_t deadline, std::string_view target, ScriptCancellation cancellation) {
    stopped(cancellation);
    const auto selected = content.behavior(target);
    std::unique_ptr<BehaviorInstance> rule;
    if (target == gatewayExchangeTarget) {
        if (selected.requirements.contains(deliveryFeature))
            rule = activate(content, {}, cancellation);
        else
            require(selected.requirements.contains("gateway-exchange-v1"), "Invalid legacy gateway exchange provider");
    } else {
        const auto &exports = selected.declaration.exports;
        const auto deliver = exports.find("deliver");
        require(selected.requirements.contains("gateway-delivery-v1") && !selected.declaration.stateSchema &&
                    exports.size() == 1 && deliver != exports.end() &&
                    deliver->second.arguments == std::vector{Kind::Integer, Kind::Integer} &&
                    deliver->second.result == Kind::Boolean && !deliver->second.optional,
                "Invalid gateway delivery rule");
        rule = content.activate(target, {}, cancellation);
    }
    if (rule) {
        const std::array<ScriptValue, 2> args{std::int64_t(candidate.date), std::int64_t(deadline)};
        require(std::get<bool>(rule->invoke("deliver", args, cancellation)), "Selected gateway exchange rejected delivery");
    }
    candidate.gateway.readyExchange = order;
}

void sendLegacyGatewayReadyNotice(const ContentSet &content, SessionState &candidate, ScriptCancellation cancellation) {
    auto notice = legacyExchangeNotice(content, "ready", cancellation);
    candidate = prepareActorNotice(content, candidate, PlayerActor{}, std::move(notice), cancellation);
}

std::string gatewayExchangeSender(const ContentSet &content, const ScriptCancellation &cancellation,
                                 std::string_view target) {
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    const auto sender = exports.find("sender");
    require(selected.requirements.contains("gateway-exchange-sender-v1") && !selected.declaration.stateSchema &&
                exports.size() == 1 && sender != exports.end() && sender->second.arguments.empty() &&
                sender->second.result == Kind::String && !sender->second.optional,
            "Invalid Gateway exchange sender policy");
    return std::get<std::string>(content.activate(target, {}, cancellation)->invoke("sender", {}, cancellation));
}

class GatewayDeliveryEvent {
public:
    GatewayDeliveryEvent(const ContentSet &content, SessionState &candidate, const WorldEvent &event,
                         std::string_view target, ScriptCancellation cancellation)
        : _content(content), _candidate(candidate), _event(event), _target(target),
          _order(gatewayExchangeOrder(event)), _cancellation(std::move(cancellation)) {}

    void bind(std::vector<ScriptHostFunction> &actions, const ResolvedBehavior &handler) {
        using enum ScriptKind;
        actions.push_back({"exchange_definition", {}, String, [this](auto) { return _order.definition; }});
        actions.push_back({"exchange_cpu_limit", {}, Integer, [this](auto) { return std::int64_t(_order.maxCpus); }});
        actions.push_back({"exchange_memory_limit", {}, Integer, [this](auto) { return std::int64_t(_order.maxMemory); }});
        actions.push_back({"exchange_security_limit", {}, Integer, [this](auto) { return std::int64_t(_order.maxSecurity); }});
        actions.push_back({"exchange_value", {}, Integer, [this](auto) { return std::int64_t(_order.value); }});
        if (handler.requirements.contains("gateway-ready-effects-v1")) {
            if (handler.requirements.contains("pack-gateway-delivery-rule-v1")) {
                actions.push_back(packRuleOperation("select_gateway_delivery", Nil, _event.pack.owner, handler,
                    "Unavailable gateway delivery rule", [this](std::string_view rule) { return stage(rule); }));
            } else {
                actions.push_back({"stage_gateway_exchange", {String}, Nil, [this](auto args) {
                    checkDefinition(args[0]);
                    return stage(legacyRule());
                }});
            }
            const bool senderIdentity = handler.requirements.contains("gateway-ready-sender-v1");
            if (handler.requirements.contains("gateway-exchange-sender-v1")) {
                actions.push_back({"gateway_exchange_sender", {}, String, [this](auto) -> ScriptValue {
                    return gatewayExchangeSender(_content, _cancellation);
                }});
                actions.push_back(packRuleOperation("select_gateway_ready_sender", String, _event.pack.owner, handler,
                    "Unavailable Gateway Ready sender rule", [this](std::string_view target) -> ScriptValue {
                        return gatewayExchangeSender(_content, _cancellation, target);
                    }));
            }
            actions.push_back({"send_gateway_ready_notice", std::vector(senderIdentity ? 4 : 3, String), Nil,
                [this, senderIdentity](auto args) {
                    if (senderIdentity) return complete(args.subspan(1), std::get<std::string>(args[0]));
                    return complete(args);
                }});
            return;
        }

        const bool authoredNotice = handler.requirements.contains("gateway-ready-notice-v1");
        const auto deliveryArgs = authoredNotice ? std::vector(4, String) : std::vector{String};
        actions.push_back({"deliver_gateway_exchange", deliveryArgs, Nil, [this](auto args) {
            checkDefinition(args[0]);
            return deliverLegacy(args.subspan(1));
        }});
        if (!authoredNotice)
            actions.push_back({"apply", {}, Nil, [this](auto) { return deliverLegacy({}); }});
    }

    bool applied() const { return _applied; }

private:
    void checkDefinition(const ScriptValue &definition) const {
        if (std::get<std::string>(definition) != _order.definition)
            throw std::runtime_error("Gateway exchange requires the saved definition");
    }

    std::string legacyRule() const {
        std::array<std::string, 1> selection;
        selectPackPolicyTargets(_content, "hacker-elite:gateway.delivery-compatibility",
                                "gateway-delivery-selector-v1", selection, _cancellation);
        return std::move(selection.front());
    }

    ScriptValue stage(std::string_view rule) {
        if (_staged) throw std::runtime_error("Duplicate pack event effect");
        stageGatewayExchange(_content, _candidate, _order, _event.date, rule, _cancellation);
        _staged = true;
        return {};
    }

    ScriptValue complete(std::span<const ScriptValue> notice, std::optional<std::string> sender = {}) {
        if (_applied || !_staged)
            throw std::runtime_error("A Gateway Ready notice requires one staged exchange");
        if (notice.empty()) {
            sendLegacyGatewayReadyNotice(_content, _candidate, _cancellation);
        } else {
            if (!sender) sender = gatewayExchangeSender(_content, _cancellation);
            const auto field = [this](const ScriptValue &key) {
                return SessionText{_target, std::get<std::string>(key), {}};
            };
            appendActorNotice(_candidate, PlayerActor{},
                {std::move(*sender), field(notice[0]), field(notice[1]), field(notice[2])});
        }
        _applied = true;
        return {};
    }

    ScriptValue deliverLegacy(std::span<const ScriptValue> notice) {
        using enum ScriptKind;
        if (_applied) throw std::runtime_error("Duplicate pack event effect");
        const bool authored = !notice.empty();
        const std::array<ScriptValue, 1> args{authored};
        invokeCheckedPackEffect(_content, "hacker-elite:gateway.delivery-legacy-effects",
            "legacy-gateway-ready-effects-v1", {
                {"stage_gateway_exchange", {}, Nil, [this](auto) { return stage(legacyRule()); }},
                {"send_gateway_ready_notice", {}, Nil, [this, notice](auto) {
                    if (notice.empty()) throw std::runtime_error("Gateway Ready notice keys are unavailable");
                    return complete(notice);
                }},
                {"send_legacy_gateway_ready_notice", {}, Nil, [this, authored](auto) {
                    if (authored) throw std::runtime_error("Gateway Ready notice requires the supplied keys");
                    return complete({});
                }},
            }, _cancellation, args);
        if (!_applied) throw std::runtime_error("Legacy gateway delivery omitted its Ready notice");
        return {};
    }

    const ContentSet &_content;
    SessionState &_candidate;
    const WorldEvent &_event;
    std::string _target;
    GatewayExchange _order;
    ScriptCancellation _cancellation;
    bool _staged = false;
    bool _applied = false;
};

} // namespace

std::function<bool()> bindGatewayDeliveryEvent(std::string_view effect, std::vector<ScriptHostFunction> &actions,
    const ContentSet &content, SessionState &candidate, const WorldEvent &event, const ResolvedBehavior &handler,
    std::string_view target, ScriptCancellation cancellation) {
    if (effect != "gateway-exchange") return {};
    auto delivery = std::make_shared<GatewayDeliveryEvent>(content, candidate, event, target, std::move(cancellation));
    delivery->bind(actions, handler);
    return [delivery = std::move(delivery)] { return delivery->applied(); };
}

void installGatewayExchange(const ContentSet &content, SessionState &candidate, ScriptCancellation cancellation) {
    if (!candidate.gateway.readyExchange) return;
    const auto order = *candidate.gateway.readyExchange;
    auto &gateway = candidate.gateway;
    const auto selected = content.behavior(gatewayExchangeTarget);
    const bool scriptedInstall = selected.requirements.contains("gateway-install-effects-v1");
    const bool scriptedNotice = selected.requirements.contains("gateway-install-notice-v1");
    const bool scriptedProximity = selected.requirements.contains("gateway-install-proximity-v1");
    std::vector<RemovedHardware> removed;
    std::optional<MailResponse> removalNotice;
    std::exception_ptr removalFailure;
    bool running = false;
    bool prepared = false;
    bool completed = false;
    bool noticeRequested = false;
    const auto requireFitting = [&] {
        require(running && !prepared && !removalFailure, "Gateway exchange hardware changes require an active fit");
    };
    const auto cpu = [&](auto args) {
        requireFitting();
        return index(args[0], gateway.cpus.size());
    };
    std::vector<ScriptHostFunction> hosts{
        {"cpu_speed", {Kind::Integer}, Kind::Integer, [&](auto args) -> ScriptValue {
            return std::int64_t(gateway.cpus[cpu(args)]);
        }},
        {"remove_cpu", {Kind::Integer}, Kind::Nil, [&](auto args) -> ScriptValue {
            require(gateway.cpus.size() > order.maxCpus, "Gateway exchange cannot remove a CPU that fits");
            const auto slot = cpu(args);
            removed.push_back({"cpu", {{"speed", std::int64_t(gateway.cpus[slot])}}});
            gateway.cpus.erase(gateway.cpus.begin() + slot);
            return {};
        }},
        {"trim_memory", {}, Kind::Nil, [&](auto) -> ScriptValue {
            requireFitting();
            require(gateway.memory > order.maxMemory, "Gateway exchange cannot remove memory that fits");
            removed.push_back({"memory", {{"amount", std::int64_t(gateway.memory - order.maxMemory)}}});
            gateway.files.shrink(order.maxMemory);
            gateway.memory = order.maxMemory;
            return {};
        }},
        {"remove_security", {Kind::Integer}, Kind::Nil, [&](auto args) -> ScriptValue {
            requireFitting();
            const auto slot = index(args[0], gateway.security.size());
            removed.push_back({"security", {{"name", gateway.security[slot]}}});
            gateway.security.erase(gateway.security.begin() + slot);
            return {};
        }}
    };
    const auto complete = [&](std::int32_t proximity) {
        require(running && prepared && !completed, "Gateway installation requires one prepared completion");
        gateway.definition = order.definition;
        gateway.definitionValue = order.value;
        gateway.snapshot = order.snapshot;
        gateway.selfDestructed = false;
        gateway.proximity = proximity;
        if (gateway.instanceId)
            gateway.instanceId = std::bit_cast<std::int32_t>(std::uint32_t(*gateway.instanceId) + 1u);
        gateway.readyExchange.reset();
        completed = true;
    };
    const auto sendNotice = [&] {
        if (removalNotice)
            candidate = prepareActorNotice(content, candidate, PlayerActor{}, std::move(*removalNotice), cancellation);
    };
    const auto prepareRemoval = [&](std::string_view rule) -> ScriptValue {
        requireFitting();
        try {
            require(gateway.cpus.size() <= order.maxCpus && gateway.memory <= order.maxMemory &&
                        gateway.security.size() <= order.maxSecurity,
                    "Gateway exchange provider left hardware outside capacity");
            removalNotice = composeRemovalNotice(content, removed, rule, cancellation);
            prepared = true;
        } catch (...) {
            removalFailure = std::current_exception();
            throw;
        }
        return {};
    };
    const ScriptHostFunction prepareLegacyRemoval{"prepare_gateway_removal_notice", {}, Kind::Nil, [&](auto) {
        return prepareRemoval(legacyRemovalNoticeTarget);
    }};
    const ScriptHostFunction completeInstall{"complete_gateway_install", {}, Kind::Nil, [&](auto) -> ScriptValue {
        complete(0);
        return {};
    }};
    const ScriptHostFunction sendRemoval{"send_gateway_removal_notice", {}, Kind::Nil, [&](auto) -> ScriptValue {
        require(running && completed && !noticeRequested, "Gateway removal notice requires one completed installation");
        noticeRequested = true;
        try {
            sendNotice();
        } catch (...) {
            removalFailure = std::current_exception();
            throw;
        }
        return {};
    }};
    if (scriptedInstall) {
        if (selected.requirements.contains("gateway-install-removal-rule-v1")) {
            hosts.push_back(packRuleOperation("prepare_gateway_removal_notice", Kind::Nil, "hacker-elite", selected,
                                              "Unavailable gateway removal notice provider", prepareRemoval));
        } else {
            hosts.push_back(prepareLegacyRemoval);
        }
        if (scriptedProximity) {
            hosts.push_back({"gateway_proximity_known", {}, Kind::Boolean, [&](auto) -> ScriptValue {
                require(running && !completed, "Gateway proximity requires an active installation");
                return gateway.proximity.has_value();
            }});
            hosts.push_back({"gateway_proximity", {}, Kind::Integer, [&](auto) -> ScriptValue {
                require(running && !completed && gateway.proximity.has_value(), "Gateway proximity is unavailable");
                return std::int64_t(*gateway.proximity);
            }});
            hosts.push_back({"complete_gateway_install_with_proximity", {Kind::Integer}, Kind::Nil, [&](auto args) -> ScriptValue {
                const auto proximity = std::get<std::int64_t>(args[0]);
                require(proximity >= INT32_MIN && proximity <= INT32_MAX, "Gateway proximity must fit signed int32");
                complete(static_cast<std::int32_t>(proximity));
                return {};
            }});
        } else {
            hosts.push_back(completeInstall);
        }
    }
    if (scriptedNotice) hosts.push_back(sendRemoval);
    auto rule = activate(content, std::move(hosts), cancellation);
    const std::array<ScriptValue, 6> args{std::int64_t(gateway.cpus.size()), std::int64_t(gateway.memory),
        std::int64_t(gateway.security.size()), std::int64_t(order.maxCpus), std::int64_t(order.maxMemory),
        std::int64_t(order.maxSecurity)};
    running = true;
    try {
        rule->invoke("install", args, cancellation);
    } catch (...) {
        if (removalFailure) std::rethrow_exception(removalFailure);
        throw;
    }
    running = false;
    if (removalFailure) std::rethrow_exception(removalFailure);
    stopped(cancellation);
    if (scriptedInstall)
        require(completed, "Gateway install returned without completing the exchange");
    if (!scriptedNotice) {
        std::vector<ScriptHostFunction> compatibility{sendRemoval};
        if (!scriptedInstall) {
            compatibility.push_back(prepareLegacyRemoval);
            compatibility.push_back(completeInstall);
        }
        const std::array<ScriptValue, 1> facts{completed};
        running = true;
        invokeCheckedPackEffect(content, "hacker-elite:gateway.install-legacy-effects", "gateway-install-legacy-v1",
                                std::move(compatibility), cancellation, facts);
        running = false;
        stopped(cancellation);
        require(completed && noticeRequested, "Gateway legacy install flow omitted required steps");
    }
}

bool GameSession::hasGatewayExchangeAccess(const ContentSet &content) {
    return _state && _state->bootComplete && _state->connected && _state->route.size() >= 2 && _security &&
        usesGameplay(content) && _state->isInternalServices(_state->route.back()) &&
        permitsRemote(RemoteOperation::ExchangeGateway);
}

SessionGatewayPurchase GameSession::prepareGatewayPurchase(std::string_view definition, std::int32_t acceptedQuote,
    const ContentSet &content, ScriptCancellation cancellation) {
    stopped(cancellation);
    require(hasGatewayExchangeAccess(content), "Gateway purchase requires current Internal Services access");
    GatewayDefinitions definitions;
    definitions.load(_security->_resources);
    GatewayCatalogue catalogue(content, definitions, cancellation);
    const auto &offers = catalogue.offers();
    const auto offer = std::ranges::find_if(offers, [&](const auto &entry) {
        return catalogue.definition(entry.definitionIndex).name == definition;
    });
    require(offer != offers.end(), "The selected gateway is no longer offered");
    const auto &target = catalogue.definition(offer->definitionIndex);
    GatewayExchange order{target.name, std::uint32_t(target.cpus.size()), std::uint32_t(target.memory.size() * 8),
                          std::uint32_t(target.security.size()), target.cost, target};
    order.validate();
    auto before = std::make_unique<SessionState>(*_state);
    auto after = std::make_unique<SessionState>(*before);
    require(after->worldSchedule && after->mail, "Gateway purchase requires a world schedule and inbox");
    const auto quote = catalogue.quote(std::size_t(offer - offers.begin()), before->gateway.definition,
                                       before->gateway.snapshot ? &*before->gateway.snapshot : nullptr);
    auto outcome = GatewayPurchaseOutcome::QuoteChanged;
    if (quote == acceptedQuote) {
        const auto selected = content.behavior(gatewayExchangeTarget);
        const bool authoredNotice = selected.requirements.contains("gateway-order-notice-v1");
        const bool scriptedEffects = selected.requirements.contains("gateway-order-effects-v1");
        SessionRandom random(after->randomSeed);
        bool running = false, drawn = false;
        enum class Stage { Offer, Charged, Queued, Confirmed };
        Stage stage = Stage::Offer;
        std::int64_t scheduledDate = 0;
        std::optional<MailResponse> orderNotice;
        std::exception_ptr effectFailure;

        const auto sendNotice = [&](MailResponse notice) {
            *after = prepareActorNotice(content, *after, PlayerActor{}, std::move(notice), cancellation);
        };
        const auto apply = [&](Stage expected, Stage next, auto effect) -> ScriptValue {
            require(running && !effectFailure && stage == expected, "Gateway purchase effect is out of order");
            try {
                effect();
            } catch (...) {
                effectFailure = std::current_exception();
                throw;
            }
            stage = next;
            return {};
        };

        using enum ScriptKind;
        const ScriptHostFunction charge{"charge_gateway", {}, Nil, [&](auto) {
            return apply(Stage::Offer, Stage::Charged, [&] {
                after->randomSeed = random.state();
                *after = preparePlayerBalanceChange(content, *after, negate(quote), exchangeText("charge"), cancellation);
            });
        }};
        const ScriptHostFunction queue{"queue_gateway_exchange", {Integer}, Nil, [&](auto args) {
            return apply(Stage::Charged, Stage::Queued, [&] {
                const auto deadline = std::get<std::int64_t>(args[0]);
                require(deadline > after->date && deadline <= UINT32_MAX, "Invalid gateway exchange deadline");
                queueGatewayExchange(*after->worldSchedule, std::uint32_t(deadline), order);
                scheduledDate = deadline;
            });
        }};
        std::vector<ScriptHostFunction> hosts{{"random_minute", {}, Integer, [&](auto) -> ScriptValue {
            require(running && stage == Stage::Offer && !drawn, "Gateway exchange requires at most one preparation draw");
            drawn = true;
            return std::int64_t(random.draw(0, 59));
        }}};
        if (scriptedEffects) {
            hosts.push_back(charge);
            hosts.push_back(queue);
            hosts.push_back({"order_notice", {String, String, String}, Nil, [&](auto args) {
                return apply(Stage::Queued, Stage::Confirmed, [&] {
                    sendNotice(authoredExchangeNotice(content, cancellation, gatewayExchangeTarget, args));
                });
            }});
        } else if (authoredNotice) {
            hosts.push_back({"order_notice", {String, String, String}, Nil, [&](auto args) -> ScriptValue {
                require(running && !orderNotice, "Gateway purchase requires one confirmation notice");
                orderNotice = authoredExchangeNotice(content, cancellation, gatewayExchangeTarget, args);
                return {};
            }});
        }
        auto rule = activate(content, std::move(hosts), cancellation);
        const auto balance = after->financial && after->financial->playerAccounts ?
            playerBalance(content, *after, cancellation) : after->account.balance;
        const bool pending = std::ranges::any_of(after->worldSchedule->events, isGatewayExchangeEvent);
        const std::array<ScriptValue, 4> args{std::int64_t(quote), std::int64_t(balance),
            std::int64_t(after->date), pending};
        running = true;
        std::int64_t date;
        try {
            date = std::get<std::int64_t>(rule->invoke("order", args, cancellation));
        } catch (...) {
            if (effectFailure) std::rethrow_exception(effectFailure);
            throw;
        }
        running = false;
        if (effectFailure) std::rethrow_exception(effectFailure);
        require(date >= -2 && date <= UINT32_MAX, "Gateway exchange provider returned an invalid order result");
        if (scriptedEffects) {
            require(date > 0 ? stage == Stage::Confirmed && scheduledDate == date : stage == Stage::Offer,
                    "Gateway purchase effects must match the order result");
        } else if (authoredNotice) {
            require(orderNotice.has_value() == (date > 0), "Gateway confirmation notice must match an accepted order");
        }

        if (date == -2) outcome = GatewayPurchaseOutcome::Denied;
        else if (date == -1) outcome = GatewayPurchaseOutcome::Pending;
        else if (!date) outcome = GatewayPurchaseOutcome::Credits;
        else {
            if (!scriptedEffects) {
                require(date > after->date, "Gateway exchange deadline must follow the order");
                std::vector<ScriptHostFunction> compatibility{charge, queue,
                    {"send_gateway_order_notice", {}, Nil, [&](auto) {
                        return apply(Stage::Queued, Stage::Confirmed, [&] {
                            sendNotice(orderNotice ? std::move(*orderNotice) :
                                legacyExchangeNotice(content, "ordered", cancellation));
                        });
                    }}};
                const std::array<ScriptValue, 1> facts{date};
                running = true;
                invokeCheckedPackEffect(content, "hacker-elite:gateway.order-legacy-effects", "gateway-order-legacy-v1",
                                        std::move(compatibility), cancellation, facts);
                running = false;
                require(stage == Stage::Confirmed && scheduledDate == date,
                        "Gateway legacy purchase effects must match the order result");
            }
            outcome = GatewayPurchaseOutcome::Ordered;
        }
    }
    stopped(cancellation);
    return {this, _revision, _accessEpoch, std::move(before), std::move(after), outcome};
}

void GameSession::commitGatewayPurchase(SessionGatewayPurchase &purchase, const ContentSet &content) {
    const auto owner = std::exchange(purchase._owner, nullptr);
    require(owner == this && _revision == purchase._revision && _accessEpoch == purchase._epoch &&
                hasGatewayExchangeAccess(content) && purchase._before && purchase._after &&
                purchase._before->sameWorld(*_state), "Gateway purchase is stale, consumed or unauthorized");
    if (purchase.outcome() != GatewayPurchaseOutcome::Ordered) return;
    auto &after = *purchase._after;
    after.validate(content);
    const auto order = pendingGatewayExchange(after);
    require(order.has_value(), "Gateway purchase is missing its pending order");
    using std::swap;
    static_assert(std::is_nothrow_swappable_v<SessionAccount> &&
                  std::is_nothrow_swappable_v<WorldSchedule> && std::is_nothrow_swappable_v<SessionMailState>);
    swap(_state->account, after.account);
    _state->missions.swap(after.missions);
    _state->missionBoard.swap(after.missionBoard);
    _state->worldSchedule.swap(after.worldSchedule);
    _state->messages.swap(after.messages);
    _state->mail.swap(after.mail);
    _state->randomSeed = after.randomSeed;
    HE_DEBUG(1, Debug::Component::World, "Gateway order accepted definition=%s previous-balance=%d balance=%d",
             legacyResourceText(order->definition).c_str(), after.account.balance, _state->account.balance);
}
}
