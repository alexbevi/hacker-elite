// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"
#include "game/file_bank.h"
#include "game/world_schedule.h"
#include "resources/resources.h"

namespace HackerElite {
struct SessionState;
inline constexpr std::string_view hardwareMarketTarget = "hacker-elite:hardware.market";
inline constexpr char defaultHardwareNoticeFeature[] = "hardware-default-notice-v1";
inline constexpr std::size_t maxHardwareOffersPerCategory = 16;
enum class HardwarePurchaseOutcome { Ordered, Credits, Capacity, Denied, SecuritySlot, DriverSpace };
enum class HardwareDeliveryOutcome { Warning, Installed, Refunded };
struct HardwareDeliveryText {
    std::string from;
    std::string subject;
    std::string body;
    std::string item;
    static HardwareDeliveryText fromScript(std::span<const ScriptValue> args);
};
std::vector<HardwareOrder> hardwareOffers(const ContentSet &content, ScriptCancellation cancellation = {});
HardwarePurchaseOutcome prepareHardwareOrder(const ContentSet &content, SessionState &candidate,
    const HardwareOrder &order, const Resources::Reader &resources, ScriptCancellation cancellation);
class PreparedHardwareDelivery {
public:
    PreparedHardwareDelivery(const ContentSet &content, const SessionState &state, const WorldEvent &event,
                             const Resources::Reader &resources, ScriptCancellation cancellation,
                             std::string_view target = hardwareMarketTarget);
    HardwareDeliveryOutcome outcome() const { return _outcome; }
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
    std::optional<SessionText> _refund;
    std::optional<FileData> _driver;
};

HardwareDeliveryOutcome deliverHardware(const ContentSet &content, SessionState &candidate, const WorldEvent &event,
    const Resources::Reader &resources, ScriptCancellation cancellation);
void appendHardwareDeliveryNotice(SessionState &candidate, const HardwareOrder &order,
    std::string_view producer, const HardwareDeliveryText &text);
HardwareDeliveryText defaultHardwareDeliveryNotice(const ContentSet &content, HardwareKind kind,
    HardwareDeliveryOutcome outcome, const ScriptCancellation &cancellation);
} // namespace HackerElite
