// SPDX-License-Identifier: GPL-3.0-or-later

#include "game/gateway_device.h"
#include "game/game_session.h"
#include "game/session_command.h"

#include "i18n/utf8.h"
#include <array>

namespace HackerElite {
std::string gatewayDeviceName(const ContentSet &content, GatewaySecurityDevice device,
                              const ScriptCancellation &cancellation) {
    using enum ScriptKind;
    constexpr std::string_view target = "hacker-elite:gateway.device-identity";
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    const auto name = exports.find("name");
    if (!selected.requirements.contains("gateway-device-identity-v1") || selected.declaration.stateSchema ||
        exports.size() != 1 || name == exports.end() || name->second.arguments != std::vector{String} ||
        name->second.result != String)
        throw std::runtime_error("Gateway device identity requires a stateless name(kind) rule");

    auto rule = content.activate(target, {});
    const auto lookup = [&](const char *kind) {
        const std::array<ScriptValue, 1> args{std::string(kind)};
        auto identity = std::get<std::string>(rule->invoke("name", args, cancellation));
        if (identity.empty() || identity.size() > 127 || identity.find(char{0}) != identity.npos || !validUtf8(identity))
            throw std::runtime_error("Invalid saved gateway device name");
        return identity;
    };
    auto destruct = lookup("self-destruct");
    auto motion = lookup("motion-sensor");
    if (motion == destruct) throw std::runtime_error("Gateway device names must be distinct");
    return device == GatewaySecurityDevice::SelfDestruct ? destruct : motion;
}
namespace {
std::optional<unsigned> motionSpeed(const ContentSet &content, std::int32_t before, std::int32_t after) {
    const auto selected = content.behavior(gatewayDeviceTarget);
    if (!selected.requirements.contains("gateway-devices-v1") || selected.declaration.stateSchema)
        throw std::runtime_error("Motion Sensor requires a stateless gateway-devices-v1 provider");
    auto rule = content.activate(gatewayDeviceTarget, {});
    const std::array<ScriptValue, 2> inputs{std::int64_t(before), std::int64_t(after)};
    const auto speed = std::get<std::int64_t>(rule->invoke("motion", inputs));
    if (speed == -1) return {};
    if (speed < 0 || speed > 4) throw std::runtime_error("Motion Sensor returned an unsupported game speed");
    return static_cast<unsigned>(speed);
}
}

class GameSession::GatewayDeviceTask final : public Task {
public:
    TaskWindowKind windowKind() const noexcept override {
        return state.kind == GatewaySecurityDevice::MotionSensor
            ? TaskWindowKind::MotionSensor : TaskWindowKind::SelfDestruct;
    }
    GatewayDeviceTask(GameSession &session, const ContentSet &content, GatewaySecurityDevice kind)
        : state{kind}, _session(session), _content(content) {}

    void tick(std::int32_t) override {
        if (state.kind != GatewaySecurityDevice::MotionSensor || !_visible) return;
        const auto proximity = _session.state()->gateway.proximity;
        if (!proximity || *proximity == state.proximity) return;
        if (const auto speed = motionSpeed(_content, state.proximity, *proximity))
            prepareSessionCommand(_session, SetSessionSpeed{*speed}).commit(_session);
        state.proximity = *proximity;
    }

    void cancel() noexcept override { _visible = false; }

    GatewayDeviceState state;
    bool _visible = false;

private:
    GameSession &_session;
    const ContentSet &_content;
};

TaskHandle GameSession::addGatewayDeviceTask(GatewaySecurityDevice device, const ContentSet &content,
                                             const FileData &program) {
    return _tasks->add(program.title, program.version, std::make_unique<GatewayDeviceTask>(*this, content, device));
}

const GatewayDeviceState *GameSession::gatewayDevice(TaskHandle handle) const {
    const auto entry = _tasks ? _tasks->find(handle) : nullptr;
    const auto *task = entry ? dynamic_cast<const GatewayDeviceTask *>(entry->task.get()) : nullptr;
    return task ? &task->state : nullptr;
}

void GameSession::setGatewayDeviceVisible(TaskHandle handle, bool visible) {
    const auto entry = _tasks ? _tasks->find(handle) : nullptr;
    if (auto *task = entry ? dynamic_cast<GatewayDeviceTask *>(entry->task.get()) : nullptr)
        task->_visible = visible;
}
} // namespace HackerElite
