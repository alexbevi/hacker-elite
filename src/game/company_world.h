// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "game/session_state.h"
#include "resources/image.h"
#include "resources/resources.h"
#include <functional>

namespace HackerElite {
inline constexpr std::string_view companyWorldTarget = "org.hackerelite.base:world.companies";
inline constexpr auto companyFactoryFeature = "company-factory-v1";
inline constexpr std::string_view fileServerFactoryTarget = "org.hackerelite.base:world.file-server";
inline constexpr std::string_view centralMainframeFactoryTarget = "org.hackerelite.base:world.central-mainframe";
inline constexpr std::string_view internalServicesFactoryTarget = "org.hackerelite.base:world.internal-services";
inline constexpr std::string_view lanFactoryTarget = "org.hackerelite.base:world.lan";
inline constexpr std::string_view publicBankFactoryTarget = "org.hackerelite.base:world.public-bank";
// Borrowed callbacks run synchronously during world/computer creation. The caller
// chooses the mounted dataset; Lua chooses keys within its data/ resources.
struct CompanyWorldSource {
    std::function<Image()> mask;
    std::function<std::vector<std::uint8_t>(std::string_view)> read;
};
// Stages the whole population and RNG together. Known facts, including a known
// empty world, never activate generation or read its source again.
SessionState prepareCompanyWorld(const ContentSet &content, const SessionState &state,
                                const CompanyWorldSource &source, ScriptCancellation cancellation = {});
struct CompanyBirth {
    std::string_view name;
    std::int32_t type, size, growth, alignment;
};
SessionState prepareCompanyBirth(const ContentSet &content, const SessionState &state, const CompanyBirth &birth,
                                 const CompanyWorldSource &source, ScriptCancellation cancellation = {});
struct ComputerCreation {
    SessionState state;
    std::string address;
};
// The source and content outlive synchronous preparation. Reuse preserves the
// existing computer; creation and RNG remain private until the parent publishes.
// Contract: docs/content/world.md#selected-empty-file-servers.
ComputerCreation prepareFileServer(const ContentSet &content, const SessionState &state,
                                    std::string_view company, const CompanyWorldSource &source,
                                    ScriptCancellation cancellation = {});
// Creates one fresh ordinary type-2 computer, including its private files/logs
// and accounts. Captured computers are never reused or changed.
ComputerCreation prepareInternalServices(const ContentSet &content, const SessionState &state,
                                        std::string_view company, const CompanyWorldSource &source,
                                        ScriptCancellation cancellation = {});
// One new native type-4 computer, including its captured parent requirements.
ComputerCreation prepareCentralMainframe(const ContentSet &content, const SessionState &state,
                                        std::string_view company, const CompanyWorldSource &source,
                                        ScriptCancellation cancellation = {});
// An empty address marks an unsupported layout. Its candidate retains the observed RNG prefix.
ComputerCreation prepareLanComputer(const ContentSet &content, const SessionState &state,
                                   std::string_view company, const CompanyWorldSource &source,
                                   ScriptCancellation cancellation = {});
ComputerCreation preparePublicBank(const ContentSet &content, const SessionState &state,
                                   std::string_view company, const CompanyWorldSource &source,
                                   ScriptCancellation cancellation = {});
SessionState prepareAuthoredLans(const ContentSet &content, const SessionState &state,
                                 const CompanyWorldSource &source, const Resources::Reader &resources,
                                 ScriptCancellation cancellation = {});
SessionState preparePlotCompanies(const ContentSet &content, const SessionState &state,
                                  const CompanyWorldSource &source, ScriptCancellation cancellation = {});
} // namespace HackerElite
