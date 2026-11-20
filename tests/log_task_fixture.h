// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "company_world_fixture.h"
#include "financial_world_fixture.h"
#include "game/game_session.h"
#include "game/session_creation.h"
#include "game/session_files.h"
#include "profiles/onboarding_identity.h"
#include <algorithm>

namespace HackerElite::Test {
namespace fs = std::filesystem;
inline void requireLogTask(bool value, const char *why) {
    if (!value)
        throw std::runtime_error(why);
}
enum class LogTaskDomain { Computer, Financial, CurrentProxy, Proxy, NoMonitor };
struct LogTaskFixture {
    const ContentSet &content;
    fs::path home;
    OnboardingProfile profile;
    GameSession session;
    std::uint32_t now = 0;
    LogTaskDomain domain;
    std::string program;
    LogTaskFixture(const ContentSet &selected, const fs::path &path,
                   LogTaskDomain scope = LogTaskDomain::Computer, std::string tool = "Log_Deleter")
        : content(selected), home(path), profile{{"Agent", "log-task-private-marker"},
                                                 {3, true},
                                                 OnboardingProfile::Stage::GatewaySelected,
                                                 captureOnboardingIdentity(content)},
          domain(scope), program(std::move(tool)) {
        fs::create_directories(home);
        OnboardingProfiles profiles(home);
        requireLogTask(profiles.create(profile).succeeded() && profiles.complete(profile).succeeded(),
                       "Cannot create task profile");
        profile.stage = OnboardingProfile::Stage::GatewayConnected;
        auto opening = prepareSession(SessionStorage(home), content, profile, [&](ScriptCancellation token) {
            auto state = createSession(content, profile,
                                       Image{594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)},
                                       SessionRandom(12345), token);
            if (scope == LogTaskDomain::Financial || scope == LogTaskDomain::CurrentProxy) {
                Test::addFinancialWorld(state);
                auto current = std::ranges::find(state.companyWorld->computers, state.account.bank,
                                                 &SessionComputer::address);
                current->security.systems = {{4, 1, true, false}};
                current->security.action = 1;
                if (scope == LogTaskDomain::CurrentProxy)
                    current->security.systems.push_back({1, 1, true, false});
            } else
                Test::addCompanyWorld(state);
            auto &computer = state.companyWorld->computers[1];
            computer.security.action = 1;
            if (scope == LogTaskDomain::Proxy)
                computer.security.systems.push_back({1, 1, true, false});
            if (scope == LogTaskDomain::NoMonitor)
                computer.security.systems.clear();
            state.companyWorld->computers.push_back(
                {"127.0.0.1", "Fixture Gateway", "Fixture Company", {16, 0, 0, {}}, 0, true, true, {}});
            if (!state.initializedWorld)
                state.initializedWorld.emplace();
            state.initializedWorld->roles[InitializedComputerRole::Gateway] = "127.0.0.1";
            std::ranges::find(state.hosts, "127.0.0.1", &SessionHost::address)->targetable = true;
            requireLogTask(bool(state.gateway.files.insert({program, 2, 1, 0, 0, 1, 3})),
                           "Cannot install task software");
            return prepareRemoteFiles(content, state, token);
        });
        session.publish(opening, content);
        session.state()->bootComplete = true;
        session.state()->speed = 1;
        const bool financial = scope == LogTaskDomain::Financial || scope == LogTaskDomain::CurrentProxy;
        connect(financial ? "50" : "admin", financial ? "private-bank-password-50" : "ordinary-private-key");
        if (session.security()->progress.tracing) {
            auto stop = session.prepareSecurity(SecurityEvent::EndTrace);
            session.commitSecurity(stop);
        }
        auto &logs = *findLogBank(*session.state(), reference());
        logs = {};
        for (int i = 0; i < 3; ++i)
            logs.append({session.state()->date - 100 - std::uint32_t(i),
                         "192.0.2." + std::to_string(i + 1),
                         "evidence-private-marker",
                         1,
                         1,
                         {"payload-private-marker", std::nullopt, "third-private-marker"}});
    }
    LogBankReference reference() const {
        return domain == LogTaskDomain::Financial || domain == LogTaskDomain::CurrentProxy
                   ? LogBankReference(FinancialAccountReference{Test::companyInternal, 50})
                   : LogBankReference(ComputerLogReference{Test::companyInternal});
    }
    void connect(std::string_view name, std::string_view code) {
        auto connection = session.prepareConnection({"127.0.0.1", Test::companyPublic, Test::companyInternal},
                                                    true, content);
        session.commitConnection(connection);
        auto login = session.prepareAuthentication(name, code);
        requireLogTask(bool(login), "Task fixture login rejected");
        session.commitAuthentication(*login);
    }
    void disconnect() {
        auto change = session.prepareConnection({"127.0.0.1"}, false, content);
        session.commitConnection(change);
    }
    AccessLogBank &bank() { return *findLogBank(*session.state(), reference()); }
    TaskHandle launch(float version = 1) {
        if (version != 1)
            requireLogTask(bool(session.state()->gateway.files.insert({program, 2, 1, 0, 0, version, 3})),
                           "Cannot install another version");
        auto task = session.runInstalledSoftware(program, version, content, "en");
        requireLogTask(bool(task), "Installed task did not launch");
        return *task;
    }
    SessionLogTarget target(std::int32_t slot = 0) {
        return session.prepareRemoteLogTarget(reference(), {slot, LogTargetPosition{15, 140}});
    }
    auto record() const { return encodeSessionRecord(*session.state(), content); }
    void step() {
        session.updateTasks([&] { return now += 100; });
    }
};
} // namespace HackerElite::Test
