// SPDX-License-Identifier: GPL-3.0-or-later
#include "log_task_fixture.h"
#include "content/sha256.h"
#include "resources/detail.h"
#include "debug/log.h"
#include <fstream>
#include <iostream>
#include <map>

namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
using Domain = Test::LogTaskDomain;
std::string scenario;
void require(bool value, const char *why) {
    if (!value)
        throw std::runtime_error(why);
}
template <class F> void rejects(F action) {
    try {
        action();
    } catch (const std::exception &why) {
        require(std::string_view(why.what()).find("recovery-private-marker") == std::string_view::npos,
                "Recovery error leaked a payload");
        return;
    }
    throw std::runtime_error("Expected recovery rejection");
}
auto files(const fs::path &root) {
    std::map<fs::path, std::pair<std::vector<std::uint8_t>, fs::file_time_type>> result;
    for (const auto &file : fs::recursive_directory_iterator(root))
        if (file.is_regular_file())
            result.emplace(file.path(), std::pair{Detail::readFile(file.path(), maxSessionRecordBytes),
                                                  fs::last_write_time(file.path())});
    return result;
}
struct Commit final : FileToolPresentationCommit {
    std::function<void()> operation;
    explicit Commit(std::function<void()> callback) : operation(std::move(callback)) {}
    void publish() noexcept override { operation(); }
};
struct View final : LogUndeleterPresentation {
    bool visible = true;
    LogRecoveryWork last;
    std::optional<LogTargetPosition> target;
    std::vector<LogRecoverySample> samples;
    std::function<void()> preflight, world;
    bool active() const noexcept override { return visible; }
    std::unique_ptr<FileToolPresentationCommit> prepare(const LogUndeleterChange &change) override {
        if (preflight)
            preflight();
        auto observations = std::vector<LogRecoverySample>(change.samples.begin(), change.samples.end());
        return std::make_unique<Commit>(
            [this, state = change.after, position = change.target, observations = std::move(observations)] {
                last = state;
                target = position;
                samples.insert(samples.end(), observations.begin(), observations.end());
            });
    }
    void publishWorld(const SessionState &, const std::function<void()> &publish) override {
        if (world)
            world();
        publish();
    }
};
void corrupt(AccessLogBank &bank) {
    auto pairs = bank.entries();
    pairs[0].visible = AccessLog{pairs[0].visible->date, "Unknown", " ", -1, 0, {}};
    bank = AccessLogBank::restore(std::move(pairs));
}
void finish(Test::LogTaskFixture &f, TaskHandle handle) {
    for (unsigned i = 0;
         i < 100 && f.session.logUndeleter(handle) && f.session.logUndeleter(handle)->slot != -1; ++i)
        f.step();
}
void checkpoint(Test::LogTaskFixture &f, const fs::path &root, const LogBankReference &reference) {
    f.session.save(SessionStorage(f.home), f.content);
    const auto disk = files(f.home);
    auto reopened = prepareSession(SessionStorage(f.home), f.content, f.profile, {});
    require(captureLogBank(*reopened.state(), reference) == captureLogBank(*f.session.state(), reference),
            "First reopening changed the accepted recovered bank");
    if (const auto *account = findAccountLogBank(*f.session.state(), reference)) {
        const auto *restored = findAccountLogBank(*reopened.state(), reference);
        require(restored && *restored == *account,
                "First reopening changed recovered catalog/raw representations");
    }
    require(files(f.home) == disk, "Recovery reopening wrote storage");
    const auto bytes = encodeSessionRecord(*reopened.state(), f.content);
    std::ofstream out(root / (scenario + ".expected"), std::ios::binary);
    out.write(reinterpret_cast<const char *>(bytes.data()), bytes.size());
    const auto live = f.record();
    std::cout << scenario << " "
              << ContentDetail::sha256({reinterpret_cast<const char *>(live.data()), live.size()}) << '\n';
}
void run(const fs::path &data, const fs::path &base, const fs::path &root, bool logging,
         std::string_view resume) {
    const IcuData icu(data);
    const auto content = ContentSet::load({base, root / "no-offers"}, &icu);
    const auto custom = ContentSet::load({base, root / "no-offers", root / "custom", root / "reselection"}, &icu);
    if (logging)
        Debug::configure({3, std::uint64_t{1} << static_cast<unsigned>(Debug::Component::Tracing)});
    if (!resume.empty()) {
        const auto home = root / resume;
        OnboardingProfile profile;
        require(OnboardingProfiles(home).load("Agent", profile).succeeded(),
                "Cannot reopen recovery profile");
        const auto disk = files(home);
        auto opening = prepareSession(SessionStorage(home), content, profile, {});
        GameSession session;
        session.publish(opening, content);
        require(encodeSessionRecord(*session.state(), content) ==
                        Detail::readFile(root / (std::string(resume) + ".expected"), maxSessionRecordBytes) &&
                    session.tasks()->snapshot().empty() && !session.remotePrincipal() &&
                    !session.state()->connected && files(home) == disk,
                "Fresh opening changed recovery, resurrected a task/grant or wrote storage");
        return;
    }
    for (const auto name : {"computer", "bank", "custom", "current"}) {
        scenario = name;
        const auto &selected = scenario == "custom" ? custom : content;
        Test::LogTaskFixture f(selected, root / scenario,
                               scenario == "bank" || scenario == "current" ? Domain::Financial
                                                                           : Domain::Computer,
                               "Log_UnDeleter");
        auto &s = f.session;
        auto reference = f.reference();
        if (scenario == "current") {
            f.disconnect();
            reference = FinancialAccountReference{s.state()->account.bank, s.state()->account.number};
            auto connection = s.prepareConnection({"127.0.0.1", s.state()->account.bank}, true, selected);
            s.commitConnection(connection);
            auto login = s.prepareAuthentication(std::to_string(s.state()->account.number),
                                                 f.profile.registration.password);
            require(bool(login), "Current recovery login rejected");
            s.commitAuthentication(*login);
            if (s.security()->progress.tracing) {
                auto stop = s.prepareSecurity(SecurityEvent::EndTrace);
                s.commitSecurity(stop);
            }
            const auto date = s.state()->date;
            SessionAccountLogBank logs;
            logs.append({date,
                         "unknown",
                         "Agent",
                         1,
                         0,
                         {"hacker-elite:session.initialize",
                          "hacker-elite:session.mail.welcome.subject",
                          {}}});
            logs.appendRaw({date, "192.0.2.8", "Agent", 7, -1, {"receipt", std::nullopt, ""}});
            auto pairs = logs.entries();
            pairs[0].visible = AccessLog{date, "Unknown", " ", -1, 0, {}};
            s.state()->account.logs = SessionAccountLogBank::restore(std::move(pairs));
        } else
            corrupt(f.bank());
        const auto before = *s.state();
        const auto disk = files(f.home);
        const auto task = f.launch();
        auto view = std::make_shared<View>();
        s.attachLogUndeleter(task, view);
        auto target = s.prepareRemoteLogTarget(reference, {0, LogTargetPosition{15, 140}});
        require(target.outcome() == LogTargetOutcome::Undeleter && s.logUndeleter(task)->slot == -1 &&
                    !s.security()->progress.tracing && s.state()->sameWorld(before),
                "Recovery preparation published before commit");
        s.commitLogTarget(target);
        require(s.security()->progress.tracing && !s.tasks()->selected() &&
                    s.logUndeleter(task)->required == (scenario == "custom" ? 2 : 60) && view->target &&
                    view->target->x == 15 && view->target->y == 140,
                "Recovery target lost row, selected cost or Monitor event");
        view->visible = false;
        f.step();
        require(s.logUndeleter(task)->completed == 0, "Hidden recovery advanced");
        view->visible = true;
        finish(f, task);
        require(s.tasks()->selected() == (scenario == "custom" ? TaskHandle{} : task),
                "Recovery did not apply the selected reselection policy");
        require(s.logUndeleter(task) && s.logUndeleter(task)->slot == -1 &&
                    std::ranges::any_of(
                        view->samples,
                        [](const auto &sample) { return sample.outcome == LogRecoveryOutcome::Restored; }),
                "Recovery lost reset, pickup or completed observation");
        auto expected = before;
        if (scenario == "current") {
            auto pairs = before.account.logs.entries();
            pairs[0].visible = pairs[0].original;
            expected.account.logs = SessionAccountLogBank::restore(std::move(pairs));
            require(std::holds_alternative<SessionAccountLog>(*s.state()->account.logs.entries()[0].visible),
                    "Recovery materialized a catalog original");
        } else {
            auto *bank = findLogBank(expected, reference);
            auto pairs = bank->entries();
            pairs[0].visible = pairs[0].original;
            *bank = AccessLogBank::restore(std::move(pairs));
        }
        require(s.state()->sameWorld(expected) && files(f.home) == disk,
                "Recovery changed another pair, money, credentials, queue, RNG or storage");
        checkpoint(f, root, reference);
    }
    for (const auto name :
         {"proxy", "no-monitor", "dropped", "stale", "target-error", "world-error", "changed-world",
          "disconnect", "other-selected", "closed", "lost-slot", "source-captured", "rule-error", "ineligible-pickup"}) {
        scenario = name;
        const auto selected = scenario == "rule-error" || scenario == "ineligible-pickup"
                                  ? ContentSet::load({base, root / "no-offers", root / scenario}, &icu)
                                  : content;
        Test::LogTaskFixture f(selected, root / scenario,
                               scenario == "proxy"        ? Domain::Proxy
                               : scenario == "no-monitor" ? Domain::NoMonitor
                                                          : Domain::Computer,
                               "Log_UnDeleter");
        auto &s = f.session;
        corrupt(f.bank());
        const auto original = f.bank();
        const auto before = f.record();
        const auto task = f.launch();
        auto view = std::make_shared<View>();
        s.attachLogUndeleter(task, view);
        if (scenario == "target-error") {
            view->preflight = [] { throw std::runtime_error("recovery-private-marker"); };
            rejects([&] { auto target = f.target(); });
            require(!s.logUndeleter(task) && f.record() == before && !s.security()->progress.tracing,
                    "Failed target published recovery or tracing");
            continue;
        }
        auto target = f.target();
        if (scenario == "proxy") {
            require(target.outcome() == LogTargetOutcome::ProxyDenied, "Proxy allowed recovery target");
            s.commitLogTarget(target);
            require(f.record() == before && !s.security()->progress.tracing && s.tasks()->selected() == task,
                    "Proxy denial consumed selection or published");
            continue;
        }
        if (scenario == "dropped") {
            {
                auto abandoned = std::move(target);
            }
            require(f.record() == before && !s.security()->progress.tracing, "Dropped recovery published");
            continue;
        }
        if (scenario == "stale") {
            f.disconnect();
            const auto disconnected = f.record();
            rejects([&] { s.commitLogTarget(target); });
            require(f.record() == disconnected && s.logUndeleter(task)->slot == -1,
                    "Stale recovery published");
            continue;
        }
        s.commitLogTarget(target);
        if (scenario == "no-monitor")
            require(!s.security()->progress.tracing, "Recovery without Monitor began trace");
        TaskHandle laterSelection;
        if (scenario == "other-selected" || scenario == "ineligible-pickup")
            laterSelection = f.launch();
        if (scenario == "closed") {
            s.tasks()->remove(task);
            f.step();
            require(!s.logUndeleter(task) && f.bank() == original, "Closed recovery edited evidence");
            continue;
        }
        if (scenario == "disconnect") {
            f.disconnect();
            const auto disconnected = f.record();
            f.step();
            f.step();
            require(!s.logUndeleter(task) && f.record() == disconnected,
                    "Disconnected recovery edited evidence");
            continue;
        }
        if (scenario == "world-error")
            view->world = [] { throw std::runtime_error("recovery-private-marker"); };
        if (scenario == "changed-world")
            view->world = [&] { ++s.state()->account.balance; };
        if (scenario == "world-error" || scenario == "changed-world" ||
            scenario == "rule-error" || scenario == "ineligible-pickup") {
            rejects([&] { finish(f, task); });
            require(!s.logUndeleter(task) && f.bank() == original,
                    "Failed recovery published private restoration");
            if (scenario != "changed-world")
                require(f.record() == before, "Failed recovery changed world or RNG");
            if (scenario == "ineligible-pickup")
                require(s.tasks()->selected() == laterSelection, "Invalid pickup displaced another task");
            continue;
        }
        if (scenario == "lost-slot") {
            auto pairs = f.bank().entries();
            pairs[0].visible.reset();
            f.bank() = AccessLogBank::restore(std::move(pairs));
            const auto lost = f.bank();
            finish(f, task);
            require(f.bank() == lost, "Lost visible slot was resurrected");
            continue;
        }
        if (scenario == "source-captured") {
            auto route = s.prepareConnection({"127.0.0.1", Test::companyPublic}, true, selected);
            s.commitConnection(route);
        }
        finish(f, task);
        require(f.bank().entries()[0].visible == original.entries()[0].original &&
                    f.bank().entries()[0].original == original.entries()[0].original,
                "Recovery lost captured source/original");
        if (scenario == "other-selected")
            require(s.tasks()->selected() == laterSelection, "Recovery stole later selection");
    }
    std::cout << "Recovery live publication, scoped banks and rollback passed\n";
}
} // namespace
#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
#else
int main(int argc, char *argv[]) {
#endif
    try {
        if (argc < 4 || argc > 5)
            return 2;
        const bool logging = argc == 5 && fs::path(argv[4]) == "--logging";
        const auto resume = argc == 5 && !logging ? fs::path(argv[4]).string() : std::string{};
        run(fs::path(argv[1]), fs::path(argv[2]), fs::path(argv[3]), logging, resume);
        return 0;
    } catch (const std::exception &why) {
        std::cerr << scenario << ": " << why.what() << '\n';
        return 1;
    }
}
