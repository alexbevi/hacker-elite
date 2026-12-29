// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/lan_pursuit.h"
#include "game/session_state.h"
#include <stdexcept>
#include <string>
#include <string_view>

namespace HackerElite {
inline std::string lanNodeScriptKind(LanNodeKind kind) {
    switch (kind) {
    case LanNodeKind::Router: return "router";
    case LanNodeKind::Hub: return "hub";
    case LanNodeKind::MainServer: return "main-server";
    case LanNodeKind::Modem: return "modem";
    case LanNodeKind::Terminal: return "terminal";
    case LanNodeKind::Authentication: return "authentication";
    case LanNodeKind::Lock: return "lock";
    case LanNodeKind::IsolationBridge: return "bridge";
    case LanNodeKind::RadioTransmitter: return "transmitter";
    case LanNodeKind::RadioReceiver: return "receiver";
    case LanNodeKind::LogServer: return "log-server";
    case LanNodeKind::FaxPrinter: return "fax-printer";
    case LanNodeKind::SessionKeyServer: return "session-key-server";
    case LanNodeKind::FileServer: return "file-server";
    }
    throw std::logic_error("Unknown LAN node");
}
inline std::string_view lanPursuitPhaseName(LanPursuitPhase phase) {
    switch (phase) {
    case LanPursuitPhase::Dormant: return "dormant";
    case LanPursuitPhase::Alert: return "alert";
    case LanPursuitPhase::Following: return "following";
    case LanPursuitPhase::Caught: return "caught";
    }
    throw std::logic_error("Unknown LAN pursuit phase");
}
} // namespace HackerElite
