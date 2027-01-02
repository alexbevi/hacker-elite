// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/hardware_market.h"
#include "engine/pack_rule.h"
#include "game/game_session.h"
#include "game/gateway_device.h"
#include "game/incoming_mail.h"
#include "game/player_balance_change.h"
#include "game/player_financial.h"
#include "game/session_record_codec.h"
#include "game/session_state.h"
#include "resources/gateway_definitions.h"
#include <algorithm>
#include <array>
#include <exception>
#include <iterator>
#include <memory>
#include "debug/log.h"

namespace HackerElite {
namespace {
using Kind = ScriptKind;
void require(bool valid) {
    if (!valid) throw std::runtime_error("Invalid hardware market contract or candidate");
}
void checkCancellation(const ScriptCancellation &cancellation) {
    if (cancellation && cancellation->load()) throw ScriptError(ScriptFailure::Cancelled, "Hardware market cancelled");
}
ScriptValue invoke(const ContentSet &content, std::string_view operation, std::span<const ScriptValue> args,
                   const ScriptCancellation &cancellation, bool &running, std::vector<ScriptHostFunction> hosts,
                   std::vector<ScriptHostFunction> securityHosts = {}, std::string_view target = hardwareMarketTarget) {
    checkCancellation(cancellation);
    const auto selected = content.behavior(target);
    const bool dedicated = target != hardwareMarketTarget;
    const bool security = selected.requirements.contains("hardware-market-v2");
    const auto exportIs = [&](std::string_view name, std::vector<Kind> arguments, Kind result) {
        const auto found = selected.declaration.exports.find(name);
        return found != selected.declaration.exports.end() && found->second.arguments == arguments &&
            found->second.result == result;
    };
    require(!selected.declaration.stateSchema && exportIs("deliver", {Kind::String, Kind::Integer, Kind::Integer,
        Kind::Integer, Kind::Integer, Kind::Integer, Kind::Boolean, Kind::Integer}, Kind::Nil));
    if (dedicated) {
        require(operation == "deliver" && selected.requirements.contains("hardware-delivery-v1") &&
                selected.declaration.exports.size() == 1 && !selected.declaration.exports.at("deliver").optional);
    } else {
        require((security || selected.requirements.contains("hardware-market-v1")) &&
                selected.declaration.exports.size() == 3 && exportIs("catalogue", {}, Kind::Nil) &&
                exportIs("order", {Kind::String, Kind::Integer, Kind::Integer, Kind::Integer,
                    Kind::Integer, Kind::Integer, Kind::Integer, Kind::Integer}, Kind::String));
    }
    if (dedicated || security)
        hosts.insert(hosts.end(), std::make_move_iterator(securityHosts.begin()),
                     std::make_move_iterator(securityHosts.end()));
    auto instance = content.activate(target, std::move(hosts), cancellation);
    running = true;
    auto value = instance->invoke(operation, args, cancellation);
    running = false;
    checkCancellation(cancellation);
    return value;
}
std::uint32_t natural(const ScriptValue &value) {
    const auto n = std::get<std::int64_t>(value);
    require(n >= 0 && n <= UINT32_MAX);
    return static_cast<std::uint32_t>(n);
}
struct Capacity {
    std::size_t cpus, memory, security;
    int bandwidth;
};
Capacity capacity(const Resources::Reader &resources, const SessionGateway &gateway) {
    GatewayDefinitions definitions;
    if (!gateway.snapshot) definitions.load(resources);
    const auto *definition = gateway.resolveDefinition(definitions);
    if (!definition || definition->cpus.empty() || definition->cpus.size() > 32 ||
        definition->memory.size() > FileBank::maxCapacity / 8 || definition->bandwidth < 0)
        throw std::runtime_error("Current gateway has no usable hardware limits");
    return {definition->cpus.size(), definition->memory.size() * 8, definition->security.size(),
            definition->bandwidth};
}
bool hasSecuritySlot(const SessionGateway &gateway, const Capacity &limits) {
    return gateway.security.size() < limits.security && gateway.security.size() < 256;
}
SessionText marketText(std::string_view key) {
    return {std::string(hardwareMarketTarget), "hacker-elite:hardware.market." + std::string(key), {}};
}

FileData securityDriver(std::string title, std::int64_t size, double version) {
    require(size > 0 && size <= std::int64_t(FileBank::maxCapacity) && version > 0 && version <= 1000);
    FileData driver{std::move(title), 2, static_cast<std::int32_t>(size), 0, 0, static_cast<float>(version), 2};
    driver.validate();
    return driver;
}

constexpr std::string_view defaultDriverSlotRule = "hacker-elite:hardware.driver-slot";

std::optional<std::int32_t> selectDriverSlot(const ContentSet &content, std::string_view target, const FileBank &files,
                                            const FileData &driver, const ScriptCancellation &cancellation) {
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    const auto select = exports.find("select");
    require(selected.requirements.contains("hardware-driver-slot-v1") && !selected.declaration.stateSchema &&
            exports.size() == 1 && select != exports.end() && !select->second.optional &&
            select->second.arguments == std::vector{Kind::Integer, Kind::String} && select->second.result == Kind::Integer);

    const auto &memory = files.memory();
    std::string layout;
    layout.reserve(memory.size());
    std::ranges::transform(memory, std::back_inserter(layout), [](auto entry) { return entry == -1 ? '.' : '#'; });
    const std::array<ScriptValue, 2> args{std::int64_t(driver.size), std::move(layout)};
    auto rule = content.activate(target, {}, cancellation);
    const auto result = std::get<std::int64_t>(rule->invoke("select", args, cancellation));
    checkCancellation(cancellation);
    if (result == -1) return {};
    require(result >= 0 && std::uint64_t(result) < memory.size());
    const auto slot = static_cast<std::int32_t>(result);
    require(files.placement(driver, slot) == FileBank::Placement::Free);
    return slot;
}

constexpr char defaultSecurityDriverFeature[] = "hardware-default-driver-v1";
constexpr char defaultRefundFeature[] = "hardware-default-refund-v1";
constexpr std::string_view defaultRefundTarget = "hacker-elite:hardware.delivery-refund";

constexpr std::string_view defaultSecurityDriverRule = "hacker-elite:hardware.security-driver";

FileData describeSecurityDriver(const ContentSet &content, std::string_view target, GatewaySecurityDevice device,
                                const ScriptCancellation &cancellation) {
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    const auto describe = exports.find("describe");
    require(selected.requirements.contains(defaultSecurityDriverFeature) && !selected.declaration.stateSchema &&
            exports.size() == 1 && describe != exports.end() &&
            describe->second.arguments == std::vector{Kind::Integer} && describe->second.result == Kind::Nil);

    std::optional<FileData> driver;
    const std::array<ScriptValue, 1> args{std::int64_t(device)};
    invokeCheckedPackFlow(content, target, "describe", {
        {"driver", {Kind::String, Kind::Integer, Kind::Number}, Kind::Nil, [&](auto args) -> ScriptValue {
            require(!driver);
            driver = securityDriver(std::get<std::string>(args[0]), std::get<std::int64_t>(args[1]),
                                    std::get<double>(args[2]));
            return {};
        }},
    }, cancellation, args);
    require(driver.has_value());
    return std::move(*driver);
}
} // namespace

std::vector<HardwareOrder> hardwareOffers(const ContentSet &content, ScriptCancellation cancellation) {
    std::vector<HardwareOrder> offers;
    bool running = false;
    std::vector<ScriptHostFunction> hosts{
        {"offer", {Kind::String, Kind::Integer, Kind::Integer}, Kind::Nil, [&](auto args) -> ScriptValue {
            require(running);
            const auto kind = parseHardwareKind(std::get<std::string>(args[0]));
            const auto price = natural(args[2]);
            require(price <= INT32_MAX);
            HardwareOrder offer{kind, natural(args[1]), static_cast<std::int32_t>(price)};
            offer.validate();
            require(std::size_t(std::ranges::count(offers, kind, &HardwareOrder::kind)) < maxHardwareOffersPerCategory);
            require(std::ranges::none_of(offers, [&](const auto &existing) {
                return existing.kind == kind && existing.amount == offer.amount;
            }));
            offers.push_back(offer);
            return {};
        }}
    };
    (void)invoke(content, "catalogue", {}, cancellation, running, std::move(hosts));
    return offers;
}

HardwarePurchaseOutcome prepareHardwareOrder(const ContentSet &content, SessionState &candidate,
    const HardwareOrder &order, const Resources::Reader &resources, ScriptCancellation cancellation) {
    order.validate();
    require(candidate.worldSchedule && candidate.mail);
    const auto limits = capacity(resources, candidate.gateway);
    const auto balance = candidate.financial ? playerBalance(content, candidate, cancellation) : candidate.account.balance;
    const auto selected = content.behavior(hardwareMarketTarget);
    constexpr char schedulingFeature[] = "hardware-order-scheduling-v1";
    const bool scriptedEffects = selected.requirements.contains("hardware-order-effects-v1");
    const bool scriptedScheduling = selected.requirements.contains(schedulingFeature);
    bool running = false, charged = false;
    std::optional<std::pair<std::uint32_t, std::uint32_t>> legacyDates;
    std::uint32_t lastDeadline = candidate.date;
    unsigned queuedEvents = 0;
    std::exception_ptr effectFailure;
    const auto apply = [&](auto effect) -> ScriptValue {
        require(!effectFailure);
        try {
            effect();
        } catch (...) {
            effectFailure = std::current_exception();
            throw;
        }
        return {};
    };
    const auto charge = [&](const SessionText &description) {
        candidate = preparePlayerBalanceChange(content, candidate, -order.price, description, cancellation);
        charged = true;
    };
    const auto queueEvent = [&](std::span<const ScriptValue> args) -> ScriptValue {
        const auto &event = std::get<std::string>(args[0]);
        const auto deadline = natural(args[1]);
        require(charged && deadline > lastDeadline);
        require((queuedEvents == 0 && event == hardwareWarningEventName) ||
                (queuedEvents == 1 && event == hardwareInstallEventName));
        candidate.worldSchedule->insertPack(deadline,
            {"hacker-elite", event, SessionRecordCodec::hardwareJson(order).dump(), true});
        lastDeadline = deadline;
        ++queuedEvents;
        return {};
    };
    const auto queueLegacyDelivery = [&] {
        const std::array<ScriptValue, 2> arguments{std::int64_t(legacyDates->first), std::int64_t(legacyDates->second)};
        invokeCheckedPackEffect(content, "hacker-elite:hardware.order-legacy-scheduling", schedulingFeature,
            {{"queue_hardware_event", {Kind::String, Kind::Integer}, Kind::Nil, queueEvent}},
            cancellation, arguments);
        require(queuedEvents == 2);
    };
    std::vector<ScriptHostFunction> hosts;
    if (scriptedScheduling) {
        hosts.push_back({"queue_hardware_event", {Kind::String, Kind::Integer}, Kind::Nil, [&](auto args) {
            require(running);
            return apply([&] { queueEvent(args); });
        }});
    } else {
        hosts.push_back({"schedule", {Kind::Integer, Kind::Integer}, Kind::Nil, [&](auto args) -> ScriptValue {
            require(running && !legacyDates && (!scriptedEffects || charged));
            const auto warning = natural(args[0]);
            const auto install = natural(args[1]);
            require(candidate.date < warning && warning < install);
            legacyDates.emplace(warning, install);
            return scriptedEffects ? apply(queueLegacyDelivery) : ScriptValue{};
        }});
    }
    if (scriptedEffects) {
        hosts.push_back({"charge_hardware_order", {Kind::String}, Kind::Nil, [&](auto args) {
            require(running && !charged);
            return apply([&] {
                charge({std::string(hardwareMarketTarget), std::get<std::string>(args[0]), {}});
            });
        }});
    }
    const std::vector<ScriptHostFunction> securityHosts{
        {"has_security_slot", {}, Kind::Boolean, [&](auto) -> ScriptValue {
            require(running);
            return hasSecuritySlot(candidate.gateway, limits);
        }},
        {"has_driver_space", {}, Kind::Boolean, [&](auto) -> ScriptValue {
            require(running);
            return std::ranges::find(candidate.gateway.files.memory(), -1) != candidate.gateway.files.memory().end();
        }}
    };
    const std::array<ScriptValue, 8> args{std::string(hardwareKindName(order.kind)), std::int64_t(order.amount),
        std::int64_t(order.price), std::int64_t(balance), std::int64_t(candidate.gateway.memory),
        std::int64_t(limits.memory), std::int64_t(limits.bandwidth), std::int64_t(candidate.date)};
    std::string outcome;
    try {
        outcome = std::get<std::string>(invoke(content, "order", args, cancellation, running,
            std::move(hosts), securityHosts));
    } catch (...) {
        if (effectFailure) std::rethrow_exception(effectFailure);
        throw;
    }
    if (effectFailure) std::rethrow_exception(effectFailure);
    const bool ordered = outcome == "ordered";
    require(queuedEvents == (ordered && scriptedEffects ? 2u : 0u));
    if (!scriptedScheduling) require(legacyDates.has_value() == ordered);
    if (scriptedEffects) require(charged == ordered);
    if (outcome == "credits") return HardwarePurchaseOutcome::Credits;
    if (outcome == "capacity") return HardwarePurchaseOutcome::Capacity;
    if (outcome == "security-slot") return HardwarePurchaseOutcome::SecuritySlot;
    if (outcome == "driver-space") return HardwarePurchaseOutcome::DriverSpace;
    if (outcome == "denied") return HardwarePurchaseOutcome::Denied;
    require(ordered);
    if (!scriptedEffects) {
        charge(marketText("charge"));
        queueLegacyDelivery();
    }
    candidate.validate(content);
    return HardwarePurchaseOutcome::Ordered;
}

namespace {
constexpr char defaultHardwareNoticeFeature[] = "hardware-default-notice-v1";
enum class HardwareDeliveryOutcome { Warning, Installed, Refunded };
struct HardwareDeliveryText {
    std::string sender;
    std::string from;
    std::string subject;
    std::string body;
    std::string item;
    static HardwareDeliveryText fromScript(std::span<const ScriptValue> args);
};

class PreparedHardwareDelivery {
public:
    PreparedHardwareDelivery(const ContentSet &content, const SessionState &state, const WorldEvent &event,
                             const Resources::Reader &resources, ScriptCancellation cancellation,
                             std::string_view target);
    HardwareDeliveryOutcome outcome() const { return _outcome; }
    bool partialRefund() const { return _refund && _refund->amount < _order.price; }
    void apply(const ContentSet &content, SessionState &candidate, ScriptCancellation cancellation) const;

private:
    HardwareOrder _order;
    HardwareDeliveryOutcome _outcome;
    std::string _definition;
    std::optional<std::int32_t> _instance;
    std::optional<std::int32_t> _observedProximity;
    std::vector<std::uint32_t> _cpus;
    std::uint32_t _memory;
    std::size_t _securityCount;
    std::uint32_t _slot;
    std::int32_t _proximity;
    struct Refund {
        std::int32_t amount;
        SessionText description;
    };
    std::optional<Refund> _refund;
    std::optional<FileData> _driver;
    std::string _driverSlotRule{defaultDriverSlotRule};
    bool _requiresDriverPlacement = false;
};

PreparedHardwareDelivery::PreparedHardwareDelivery(const ContentSet &content, const SessionState &state,
    const WorldEvent &event, const Resources::Reader &resources, ScriptCancellation cancellation, std::string_view target)
    : _order(hardwareEventOrder(event)), _definition(state.gateway.definition), _instance(state.gateway.instanceId),
      _observedProximity(state.gateway.proximity), _cpus(state.gateway.cpus), _memory(state.gateway.memory),
      _securityCount(state.gateway.security.size()) {
    const bool warning = isHardwareWarningEvent(event);
    const auto limits = warning ? Capacity{} : capacity(resources, state.gateway);
    const auto selected = content.behavior(target);
    const auto owner = target.substr(0, target.find(':'));
    const bool scriptedRefund = selected.requirements.contains("hardware-delivery-refund-v1");
    const bool scriptedDriver = selected.requirements.contains("hardware-delivery-driver-v1");
    const bool scriptedPlacement = selected.requirements.contains("hardware-driver-placement-v1");
    const bool partialRefunds = selected.requirements.contains("hardware-delivery-refund-v2");
    const auto &order = _order;
    bool running = false;
    struct Delivery {
        std::string action;
        std::uint32_t index;
        std::int32_t proximity;
    };
    std::optional<Delivery> delivery;
    std::optional<bool> requireDriverPlacement;
    const auto refund = [&](std::span<const ScriptValue> args, std::string_view producer, bool partial) {
        const auto amount = std::get<std::int64_t>(args[0]);
        require(amount == order.price || (partial && amount > 0 && amount < order.price));
        return Refund{static_cast<std::int32_t>(amount),
                      {std::string(producer), std::get<std::string>(args[1]), {}}};
    };
    const auto describeRefund = [&](std::string_view rule) {
        const auto policy = content.behavior(rule);
        const auto &exports = policy.declaration.exports;
        const auto describe = exports.find("describe");
        require(policy.requirements.contains(defaultRefundFeature) && !policy.declaration.stateSchema &&
                exports.size() == 1 && describe != exports.end() &&
                describe->second.arguments == std::vector{Kind::Integer} && describe->second.result == Kind::Nil &&
                !describe->second.optional);
        std::optional<Refund> described;
        const std::array<ScriptValue, 1> args{std::int64_t(order.price)};
        invokeCheckedPackFlow(content, rule, "describe", {
            {"refund_hardware_order", {Kind::Integer, Kind::String}, Kind::Nil, [&](auto args) -> ScriptValue {
                require(!described);
                described = refund(args, rule, true);
                return {};
            }},
        }, cancellation, args);
        require(described.has_value());
        return std::move(*described);
    };
    std::vector<ScriptHostFunction> hosts{
        {"cpu_speed", {Kind::Integer}, Kind::Integer, [&](auto args) -> ScriptValue {
            require(running && !warning && order.kind == HardwareKind::Cpu);
            const auto index = natural(args[0]);
            require(index > 0 && index <= state.gateway.cpus.size());
            return std::int64_t(state.gateway.cpus[index - 1]);
        }},
        {"complete", {Kind::String, Kind::Integer, Kind::Integer}, Kind::Nil, [&](auto args) -> ScriptValue {
            require(running && !delivery);
            const auto proximity = std::get<std::int64_t>(args[2]);
            require(proximity >= INT32_MIN && proximity <= INT32_MAX);
            delivery = Delivery{std::get<std::string>(args[0]), natural(args[1]), static_cast<std::int32_t>(proximity)};
            return {};
        }}
    };
    if (scriptedRefund && !warning) {
        hosts.push_back({"order_price", {}, Kind::Integer, [&](auto) -> ScriptValue {
            require(running);
            return std::int64_t(order.price);
        }});
        hosts.push_back({"refund_hardware_order", {Kind::Integer, Kind::String}, Kind::Nil, [&](auto args) -> ScriptValue {
            require(running && delivery && delivery->action == "refund" && !_refund);
            _refund = refund(args, target, partialRefunds);
            return {};
        }});
    }
    if (!warning) {
        const auto selectRefund = [&](std::string_view rule) -> ScriptValue {
            require(running && delivery && delivery->action == "refund" && !_refund);
            _refund = describeRefund(rule);
            return {};
        };
        if (selected.requirements.contains("hardware-refund-select-v1")) {
            hosts.push_back(packRuleOperation("select_hardware_refund", Kind::Nil, owner, selected,
                "Unavailable hardware refund rule", selectRefund));
        } else if (selected.requirements.contains(defaultRefundFeature)) {
            hosts.push_back({"default_hardware_refund", {}, Kind::Nil, [selectRefund](auto) {
                return selectRefund(defaultRefundTarget);
            }});
        }
    }
    if (scriptedDriver && !warning && order.kind == HardwareKind::Security) {
        hosts.push_back({"security_driver", {Kind::String, Kind::Integer, Kind::Number}, Kind::Nil, [&](auto args) -> ScriptValue {
            require(running && delivery && delivery->action == "security" && !_driver);
            _driver = securityDriver(std::get<std::string>(args[0]), std::get<std::int64_t>(args[1]),
                                     std::get<double>(args[2]));
            return {};
        }});
        const auto requirePlacement = [&](bool required) {
            require(running && _driver && !requireDriverPlacement.has_value());
            requireDriverPlacement = required;
        };
        if (selected.requirements.contains("hardware-slot-select-v1")) {
            hosts.push_back({"select_driver_placement", {Kind::String, Kind::Boolean}, Kind::Nil,
                [&, owner, requirePlacement](auto args) -> ScriptValue {
                    auto rule = requirePackBehavior(std::get<std::string>(args[0]), owner, selected.provider,
                                                    "Unavailable hardware driver placement rule");
                    requirePlacement(std::get<bool>(args[1]));
                    _driverSlotRule = std::move(rule);
                    return {};
                }});
        } else if (scriptedPlacement) {
            hosts.push_back({"require_driver_placement", {Kind::Boolean}, Kind::Nil, [requirePlacement](auto args) -> ScriptValue {
                requirePlacement(std::get<bool>(args[0]));
                return {};
            }});
        }
        const auto selectDriver = [&](std::string_view rule) -> ScriptValue {
            require(running && delivery && delivery->action == "security" && !_driver);
            _driver = describeSecurityDriver(content, rule, static_cast<GatewaySecurityDevice>(order.amount), cancellation);
            return {};
        };
        if (selected.requirements.contains("hardware-driver-select-v1")) {
            hosts.push_back(packRuleOperation("select_security_driver", Kind::Nil, owner, selected,
                "Unavailable hardware driver descriptor", selectDriver));
        } else if (selected.requirements.contains(defaultSecurityDriverFeature)) {
            hosts.push_back({"default_security_driver", {}, Kind::Nil, [selectDriver](auto) {
                return selectDriver(defaultSecurityDriverRule);
            }});
        }
    }
    const std::array<ScriptValue, 8> args{std::string(hardwareKindName(order.kind)), std::int64_t(order.amount),
        std::int64_t(state.gateway.cpus.size()), std::int64_t(limits.cpus), std::int64_t(state.gateway.memory),
        std::int64_t(limits.memory), warning, std::int64_t(state.gateway.proximity.value_or(0))};
    (void)invoke(content, "deliver", args, cancellation, running, std::move(hosts), {
        {"has_security_slot", {}, Kind::Boolean, [&](auto) -> ScriptValue {
            require(running && !warning);
            return hasSecuritySlot(state.gateway, limits);
        }}
    }, target);
    require(delivery.has_value());
    const auto &[action, index, proximity] = *delivery;
    const auto &gateway = state.gateway;
    require((action == "warning") == warning && (action == "cpu" || index == 0));
    if (action == "cpu") {
        require(order.kind == HardwareKind::Cpu && index > 0 && index <= gateway.cpus.size() + 1);
        require(index <= gateway.cpus.size() || gateway.cpus.size() < limits.cpus);
    } else if (action == "memory") {
        require(order.kind == HardwareKind::Memory && std::uint64_t(gateway.memory) + order.amount <= limits.memory);
    } else if (action == "modem") {
        require(order.kind == HardwareKind::Modem);
    } else if (action == "security") {
        require(order.kind == HardwareKind::Security && hasSecuritySlot(gateway, limits));
        if (!scriptedDriver) {
            _driver = describeSecurityDriver(content, defaultSecurityDriverRule,
                                             static_cast<GatewaySecurityDevice>(order.amount), cancellation);
        }
        require(_driver.has_value() && (!scriptedPlacement || requireDriverPlacement.has_value()));
        _requiresDriverPlacement = requireDriverPlacement.value_or(false);
    } else {
        require(warning || action == "refund");
    }
    _slot = index;
    _proximity = proximity;
    _outcome = action == "refund" ? HardwareDeliveryOutcome::Refunded
        : warning ? HardwareDeliveryOutcome::Warning : HardwareDeliveryOutcome::Installed;
    if (_outcome == HardwareDeliveryOutcome::Refunded && !scriptedRefund && !_refund)
        _refund = describeRefund(defaultRefundTarget);
    require(_refund.has_value() == (_outcome == HardwareDeliveryOutcome::Refunded));
}

void PreparedHardwareDelivery::apply(const ContentSet &content, SessionState &candidate,
                                     ScriptCancellation cancellation) const {
    checkCancellation(cancellation);
    auto &gateway = candidate.gateway;
    require(gateway.definition == _definition && gateway.instanceId == _instance &&
            gateway.proximity == _observedProximity && gateway.cpus == _cpus &&
            gateway.memory == _memory && gateway.security.size() == _securityCount);
    if (_outcome == HardwareDeliveryOutcome::Installed) {
        switch (_order.kind) {
        case HardwareKind::Cpu:
            if (_slot <= gateway.cpus.size()) gateway.cpus[_slot - 1] = _order.amount;
            else gateway.cpus.push_back(_order.amount);
            break;
        case HardwareKind::Memory:
            gateway.files.grow(gateway.memory + _order.amount);
            gateway.memory += _order.amount;
            break;
        case HardwareKind::Modem:
            gateway.modem = _order.amount;
            break;
        case HardwareKind::Security: {
            const auto slot = selectDriverSlot(content, _driverSlotRule, gateway.files, *_driver, cancellation);
            const auto device = static_cast<GatewaySecurityDevice>(_order.amount);
            gateway.security.push_back(gatewayDeviceName(content, device, cancellation));
            const bool installed = slot && gateway.files.insert(*_driver, *slot).has_value();
            if (_requiresDriverPlacement && !installed)
                throw std::runtime_error("Required hardware driver could not be placed");
            break;
        }
        }
    }
    if (gateway.proximity) gateway.proximity = _proximity;
    if (_refund)
        candidate = preparePlayerBalanceChange(content, candidate, _refund->amount, _refund->description, cancellation);
}

void appendHardwareDeliveryNotice(SessionState &candidate, const HardwareOrder &order,
    std::string_view producer, const HardwareDeliveryText &text) {
    const auto field = [producer](const std::string &key) {
        return SessionText{std::string(producer), key, {}};
    };
    auto body = field(text.body);
    auto item = field(text.item);
    item.arguments.emplace("amount", std::int64_t(order.amount));
    body.references.emplace("item", std::move(item));
    appendActorNotice(candidate, PlayerActor{},
                      {text.sender, field(text.from), field(text.subject), std::move(body)});
}

HardwareDeliveryText HardwareDeliveryText::fromScript(std::span<const ScriptValue> args) {
    auto sender = args.size() == 5 ? std::get<std::string>(args.front()) : "Uplink Corporation";
    const auto keys = args.last(4);
    return {std::move(sender), std::get<std::string>(keys[0]), std::get<std::string>(keys[1]),
            std::get<std::string>(keys[2]), std::get<std::string>(keys[3])};
}

HardwareDeliveryText prepareHardwareDeliveryNotice(const ContentSet &content, std::string_view target, HardwareKind kind,
    HardwareDeliveryOutcome outcome, bool partialRefund, const ScriptCancellation &cancellation) {
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    const auto describe = exports.find("describe");
    require(selected.requirements.contains(defaultHardwareNoticeFeature) && !selected.declaration.stateSchema &&
            exports.size() == 1 && describe != exports.end() &&
            describe->second.arguments == std::vector{Kind::String, Kind::Boolean, Kind::Boolean} &&
            describe->second.result == Kind::Nil);

    const bool supportsPartial = selected.requirements.contains("hardware-delivery-refund-v2");
    require(!partialRefund || supportsPartial);
    std::optional<HardwareDeliveryText> notice;
    bool running = false;
    const auto argumentCount = selected.requirements.contains("hardware-notice-sender-v1") ? 5 : 4;
    std::vector<ScriptHostFunction> hosts{
        {"notice", std::vector(argumentCount, Kind::String), Kind::Nil, [&](auto args) -> ScriptValue {
            require(running && !notice);
            notice = HardwareDeliveryText::fromScript(args);
            return {};
        }},
    };
    if (supportsPartial) {
        hosts.push_back({"partial_refund", {}, Kind::Boolean, [&](auto) {
            require(running);
            return partialRefund;
        }});
    }
    auto rule = content.activate(target, std::move(hosts));
    const std::array<ScriptValue, 3> args{std::string(hardwareKindName(kind)),
        outcome == HardwareDeliveryOutcome::Warning, outcome == HardwareDeliveryOutcome::Refunded};
    running = true;
    (void)rule->invoke("describe", args, cancellation);
    running = false;
    require(notice.has_value());
    return std::move(*notice);
}

} // namespace

bool GameSession::hasHardwareMarketAccess(const ContentSet &content) {
    return _state && _state->bootComplete && _state->connected && _state->route.size() >= 2 && _security &&
        usesGameplay(content) && _state->isInternalServices(_state->route.back()) &&
        permitsRemote(RemoteOperation::PurchaseHardware);
}

SessionHardwarePurchase GameSession::prepareHardwarePurchase(HardwareKind category, std::uint32_t amount,
    const ContentSet &content, ScriptCancellation cancellation) {
    if (!hasHardwareMarketAccess(content)) throw std::logic_error("Hardware order requires current Internal Services access");
    const auto offers = hardwareOffers(content, cancellation);
    const auto selected = std::ranges::find_if(offers, [&](const auto &offer) {
        return offer.kind == category && offer.amount == amount;
    });
    if (selected == offers.end()) throw std::invalid_argument("Hardware offer is unavailable");
    auto before = std::make_unique<SessionState>(*_state);
    auto after = std::make_unique<SessionState>(*before);
    const auto outcome = prepareHardwareOrder(content, *after, *selected, _security->_resources, cancellation);
    checkCancellation(cancellation);
    return {this, _revision, _accessEpoch, std::move(before), std::move(after), outcome};
}

void GameSession::commitHardwarePurchase(SessionHardwarePurchase &purchase, const ContentSet &content,
                                        ScriptCancellation cancellation) {
    const auto owner = std::exchange(purchase._owner, nullptr);
    checkCancellation(cancellation);
    if (owner != this || purchase._revision != _revision || purchase._epoch != _accessEpoch ||
        !hasHardwareMarketAccess(content) || !purchase._before || !purchase._after ||
        !purchase._before->sameWorld(*_state))
        throw std::runtime_error("Hardware order preparation is stale, consumed or unauthorized");
    if (purchase._outcome != HardwarePurchaseOutcome::Ordered) return;
    purchase._after->validate(content);
    checkCancellation(cancellation);
    auto &after = *purchase._after;
    using std::swap;
    static_assert(std::is_nothrow_swappable_v<SessionAccount> && std::is_nothrow_swappable_v<WorldSchedule>);
    swap(_state->account, after.account);
    _state->missions.swap(after.missions);
    _state->missionBoard.swap(after.missionBoard);
    _state->worldSchedule.swap(after.worldSchedule);
    _state->randomSeed = after.randomSeed;
    HE_DEBUG(1, Debug::Component::World, "Hardware order published previous-balance=%d balance=%d",
             after.account.balance, _state->account.balance);
}

namespace {
class HardwareDeliveryEvent {
public:
    HardwareDeliveryEvent(const ContentSet &content, SessionState &candidate, const WorldEvent &event,
                          const Resources::Reader &resources, ScriptCancellation cancellation, std::string_view target)
        : _content(content), _candidate(candidate), _event(event), _resources(resources),
          _cancellation(std::move(cancellation)), _target(target), _order(hardwareEventOrder(event)),
          _warning(isHardwareWarningEvent(event)) {}

    void bind(std::vector<ScriptHostFunction> &actions, const ResolvedBehavior &handler) {
        using enum ScriptKind;
        const bool selectsDelivery = handler.requirements.contains("pack-hardware-delivery-rule-v1");
        const bool authoredWarning = _warning && handler.requirements.contains("hardware-warning-notice-v1");
        const bool authoredInstall = !_warning && handler.requirements.contains("hardware-install-notice-v1");
        if (authoredWarning) {
            actions.push_back({"warning_notice", {String, String, String, String}, Nil, [this](auto args) -> ScriptValue {
                if (_text || _applied) throw std::runtime_error("Hardware warning requires one notice before delivery");
                _text = HardwareDeliveryText::fromScript(args);
                return {};
            }});
        }
        if (authoredInstall) {
            actions.push_back({"installation_notice", {String, String, String, String}, Nil,
                [this](auto args) -> ScriptValue {
                    if (_applied || _text || (!_installStaged && !_prepared))
                        throw std::runtime_error("Installation requires one notice after its effect");
                    auto text = HardwareDeliveryText::fromScript(args);
                    if (_installStaged) {
                        appendHardwareDeliveryNotice(_candidate, _order, _target, text);
                        _applied = true;
                    } else {
                        _text = std::move(text);
                    }
                    return {};
                }});
        }
        actions.push_back({"hardware_warning", {}, Boolean, [this](auto) { return _warning; }});
        actions.push_back({"order_kind", {}, String, [this](auto) { return std::string(hardwareKindName(_order.kind)); }});
        actions.push_back({"order_amount", {}, Integer, [this](auto) { return std::int64_t(_order.amount); }});
        actions.push_back({"order_price", {}, Integer, [this](auto) { return std::int64_t(_order.price); }});
        if (!selectsDelivery) {
            actions.push_back({_warning ? "warn_hardware_order" : "install_hardware_order",
                {String, Integer, Integer}, authoredInstall ? Boolean : Nil,
                [this, authoredWarning, authoredInstall](auto args) {
                    checkOrder(args);
                    return deliverLegacy(authoredWarning, authoredInstall);
                }});
            if (!authoredInstall)
                actions.push_back({"apply", {}, Nil, [this, authoredWarning](auto) {
                    return deliverLegacy(authoredWarning, false);
                }});
        }
        if (!handler.requirements.contains("hardware-delivery-effects-v1")) return;
        if (selectsDelivery) {
            actions.push_back(packRuleOperation("select_hardware_delivery", Boolean, _event.pack.owner, handler,
                "Unavailable hardware delivery rule", [this](std::string_view rule) { return prepare(rule); }));
        } else {
            actions.push_back({"prepare_hardware_delivery", {String, Integer, Integer}, Boolean, [this](auto args) {
                checkOrder(args);
                return prepare(legacyRule());
            }});
        }
        if (handler.requirements.contains("pack-hardware-delivery-notice-v1")) {
            actions.push_back(packRuleOperation("select_hardware_notice", Nil, _event.pack.owner, handler,
                "Unavailable hardware delivery notice rule", [this](std::string_view rule) { return describe(rule); }));
        } else if (handler.requirements.contains(defaultHardwareNoticeFeature)) {
            actions.push_back({"default_hardware_notice", {}, Nil, [this](auto) { return describe(); }});
        }
        actions.push_back({"complete_hardware_delivery", {}, Nil, [this](auto) { return complete(_target); }});
    }

    bool applied() const { return _applied; }

private:
    void checkOrder(std::span<const ScriptValue> args) const {
        if (std::get<std::string>(args[0]) != hardwareKindName(_order.kind) ||
            std::get<std::int64_t>(args[1]) != _order.amount || std::get<std::int64_t>(args[2]) != _order.price)
            throw std::runtime_error("Hardware delivery requires the saved order");
    }

    std::string legacyRule() const {
        std::array<std::string, 1> selection;
        const std::array<ScriptValue, 1> args{_warning};
        selectPackPolicyTargets(_content, "hacker-elite:hardware.delivery-compatibility",
                                "hardware-delivery-selector-v1", selection, _cancellation, args);
        return std::move(selection.front());
    }

    ScriptValue prepare(std::string_view rule) {
        if (_applied || _prepared) throw std::runtime_error("Duplicate pack event effect");
        _prepared.emplace(_content, _candidate, _event, _resources, _cancellation, rule);
        return _prepared->outcome() == HardwareDeliveryOutcome::Refunded;
    }

    ScriptValue describe(std::string_view rule = "hacker-elite:hardware.delivery-notice") {
        if (_applied || _installStaged || !_prepared || _text)
            throw std::runtime_error("Hardware notice requires a prepared delivery");
        _text = prepareHardwareDeliveryNotice(_content, rule, _order.kind, _prepared->outcome(),
                                              _prepared->partialRefund(), _cancellation);
        return {};
    }

    ScriptValue complete(std::string_view producer) {
        if (_applied || _installStaged || !_prepared || !_text)
            throw std::runtime_error("Hardware delivery completion requires a prepared outcome and notice");
        _prepared->apply(_content, _candidate, _cancellation);
        appendHardwareDeliveryNotice(_candidate, _order, producer, *_text);
        _applied = true;
        return {};
    }

    ScriptValue deliverLegacy(bool authoredWarning, bool authoredInstall) {
        using enum ScriptKind;
        if (authoredWarning && !_text) throw std::runtime_error("Missing hardware warning notice");
        if (_applied || _prepared) throw std::runtime_error("Duplicate pack event effect");
        std::vector<ScriptHostFunction> effects{
            {"prepare_hardware_delivery", {}, Boolean, [this](auto) { return prepare(legacyRule()); }},
        };
        if (authoredInstall) {
            effects.push_back({"stage_hardware_installation", {}, Nil, [this](auto) -> ScriptValue {
                if (_installStaged || !_prepared)
                    throw std::runtime_error("Installation requires one prepared hardware delivery");
                _prepared->apply(_content, _candidate, _cancellation);
                _installStaged = true;
                return {};
            }});
        } else {
            if (!authoredWarning)
                effects.push_back({"default_hardware_notice", {}, Nil, [this](auto) { return describe(); }});
            effects.push_back({"complete_hardware_delivery", {}, Nil, [this, authoredWarning](auto) {
                return complete(authoredWarning ? std::string_view(_target) : hardwareMarketTarget);
            }});
        }
        const std::array<ScriptValue, 2> args{authoredWarning, authoredInstall};
        invokeCheckedPackEffect(_content, "hacker-elite:hardware.delivery-legacy-effects",
                                "legacy-hardware-delivery-v1", std::move(effects), _cancellation, args);
        if (authoredInstall && _installStaged) return _prepared->outcome() == HardwareDeliveryOutcome::Refunded;
        if (!_applied) throw std::runtime_error("Legacy hardware delivery omitted its effect");
        return {};
    }

    const ContentSet &_content;
    SessionState &_candidate;
    const WorldEvent &_event;
    const Resources::Reader &_resources;
    ScriptCancellation _cancellation;
    std::string _target;
    HardwareOrder _order;
    std::optional<HardwareDeliveryText> _text;
    std::optional<PreparedHardwareDelivery> _prepared;
    bool _warning;
    bool _installStaged = false;
    bool _applied = false;
};

} // namespace

std::function<bool()> bindHardwareDeliveryEvent(std::vector<ScriptHostFunction> &actions, const ContentSet &content,
    SessionState &candidate, const WorldEvent &event, const Resources::Reader &resources, ScriptCancellation cancellation,
    const ResolvedBehavior &handler, std::string_view target) {
    auto delivery = std::make_shared<HardwareDeliveryEvent>(content, candidate, event, resources,
                                                            std::move(cancellation), target);
    delivery->bind(actions, handler);
    return [delivery = std::move(delivery)] { return delivery->applied(); };
}
} // namespace HackerElite
