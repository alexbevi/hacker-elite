// SPDX-License-Identifier: GPL-3.0-or-later
#include "log_task_fixture.h"
#include "lua_json_scenario.h"
#include "resources/detail.h"
#include "content/sha256.h"
#include "debug/log.h"
#include <fstream>
#include <iostream>
#include <map>

namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
std::string scenario;
void require(bool value, const char *why) {
    if (!value)
        throw std::runtime_error(why);
}
template <class F> void rejects(F action) {
    try {
        action();
    } catch (const std::exception &why) {
        require(std::string_view(why.what()).find("ip-lookup-private-marker") == std::string_view::npos,
                "Lookup leaked private input");
        return;
    }
    throw std::runtime_error("Expected lookup rejection");
}
struct Commit final : IpLookupPresentationCommit {
    std::function<bool()> valid;
    std::function<void()> apply;
    bool current() const noexcept override { return valid(); }
    void publish() noexcept override { apply(); }
};
struct View final : IpLookupPresentation {
    const ContentSet &content;
    std::string value;
    bool visible = true;
    std::function<void()> preflight, world;
    explicit View(const ContentSet &c, std::string text) : content(c), value(std::move(text)) {}
    bool active() const noexcept override { return visible; }
    std::string text() const override { return value; }
    std::unique_ptr<IpLookupPresentationCommit> prepare(const IpLookupChange &change) override {
        if (preflight)
            preflight();
        auto next = change.outcome == IpLookupOutcome::Located ? formatSessionText(content, "en", *change.name)
                    : change.outcome == IpLookupOutcome::Reset ? "Enter IP"
                    : change.outcome == IpLookupOutcome::Reported ? value
                                                                 : "IP Not found";
        auto result = std::make_unique<Commit>();
        result->valid = [this] { return visible; };
        result->apply = [this, next = std::move(next)]() mutable { value.swap(next); };
        return result;
    }
    void publishWorld(const SessionState &, const std::function<void()> &publish) override {
        if (world)
            world();
        publish();
    }
};
auto files(const fs::path &home) {
    std::map<fs::path, std::pair<std::vector<std::uint8_t>, fs::file_time_type>> result;
    for (const auto &f : fs::recursive_directory_iterator(home))
        if (f.is_regular_file())
            result.emplace(f.path(), std::pair{Detail::readFile(f.path(), maxSessionRecordBytes),
                                               fs::last_write_time(f.path())});
    return result;
}
void probeCases(const ContentSet &content, const fs::path &root) {
    for (const auto name : {"probe-v1", "probe-v2", "probe-v3", "probe-empty", "probe-unknown",
                            "probe-no-computer", "probe-cancel", "probe-hidden", "probe-closed", "probe-stale", "probe-blocked"}) {
        scenario = name;
        Test::LogTaskFixture f(content, root / name, Test::LogTaskDomain::Computer, "IP_Probe");
        auto &session = f.session;
        auto &state = *session.state();
        const auto before = state;
        const auto disk = files(f.home);
        const int version = scenario == "probe-v2" ? 2 : scenario == "probe-v3" ? 3 : 1;
        const auto task = f.launch(static_cast<float>(version));
        require(session.ipProbe(task), "Installed probe launched a lookup instead");
        auto view = std::make_shared<View>(content, "initial");
        session.attachIpLookup(task, view);
        const auto installed = state;
        const auto tick = [&](std::uint32_t millisecond) {
            session.updateTasks([&] { return millisecond; });
        };
        session.goIpLookup(task, 0);
        view->value = scenario == "probe-unknown" ? std::string(Test::companyInternal) + "\r" :
                      scenario == "probe-no-computer" ? "458.615.48.651" :
                      scenario == "probe-empty" ? Test::companyPublic : std::string(Test::companyInternal) + "\nignored";
        const auto addressInput = view->value;
        if (scenario == "probe-cancel") session.goIpLookup(task, 100);
        if (scenario == "probe-closed") session.tasks()->remove(task);
        if (scenario == "probe-hidden") view->visible = false;
        tick(899);
        require(state.sameWorld(installed), "Probe ran before deadline");
        if (scenario == "probe-stale") view->world = [&] { view->value = "new input"; };
        if (scenario == "probe-blocked") view->world = [] { throw std::runtime_error("ip-lookup-private-marker"); };
        if (scenario == "probe-stale" || scenario == "probe-blocked") {
            rejects([&] { tick(1000); });
            require(state.sameWorld(installed) && !session.ipLookup(task), "Failed probe published a partial report");
            continue;
        }
        tick(1000);
        if (scenario == "probe-cancel" || scenario == "probe-hidden" || scenario == "probe-closed") {
            require(state.sameWorld(installed), "Invisible, closed or cancelled probe delivered mail");
            continue;
        }
        require(session.ipLookup(task)->phase == IpLookupPhase::Result, "Probe missed its exact deadline");
        if (scenario == "probe-unknown" || scenario == "probe-no-computer") {
            require(state.sameWorld(installed) && view->value == "IP Not found", "Unknown probe changed inbox or skipped feedback");
            continue;
        }
        require(view->value == addressInput && state.messages.size() == before.messages.size() + 1 &&
                    state.mail->nextMessageId == before.mail->nextMessageId + 1,
                "Successful probe changed input or produced the wrong number of messages");
        auto expected = installed;
        expected.messages = state.messages;
        expected.mail->nextMessageId = state.mail->nextMessageId;
        require(state.sameWorld(expected) && files(f.home) == disk, "Probe changed links, trace facts, RNG or disk");
        const auto &message = state.messages.back();
        const auto body = formatSessionText(content, "en", message.body);
        const auto expectedBody = scenario == "probe-empty" ? "Fixture Public (10.20.30.40)\n\nNo security devices recorded." :
            version == 1 ? "Fixture Internal (10.20.30.41)\n\nMonitor" :
            version == 2 ? "Fixture Internal (10.20.30.41)\n\nMonitor, level 1" :
                           "Fixture Internal (10.20.30.41)\n\nMonitor, level 1 · Enabled";
        require(message.id == before.mail->nextMessageId && message.date == before.date &&
                    message.to == "PLAYER" && message.links.empty() && body == expectedBody,
                "Probe report lost canonical facts or disclosed the wrong version fields");
        tick(6999);
        require(session.ipLookup(task)->phase == IpLookupPhase::Result &&
                    state.messages.size() == before.messages.size() + 1, "Probe repeated a report or reset before cooldown");
        tick(7100);
        require(session.ipLookup(task)->phase == IpLookupPhase::Input && view->value == "Enter IP",
                "Probe did not reset after the strict cooldown boundary");
        if (version == 3) {
            session.save(SessionStorage(f.home), content);
            auto opened = prepareSession(SessionStorage(f.home), content, f.profile, {});
            require(opened.state()->messages.back() == state.messages.back(),
                    "Reopening lost the saved Probe mail");
        }
    }
}
void customProbe(const ContentSet &content, const fs::path &root) {
    scenario = "probe-custom-provider";
    Test::LogTaskFixture fixture(content, root / scenario, Test::LogTaskDomain::Computer, "IP_Probe");
    auto &session = fixture.session;
    const auto task = fixture.launch(3);
    auto view = std::make_shared<View>(content, Test::companyInternal);
    session.attachIpLookup(task, view);
    const auto before = session.state()->messages.size();
    session.goIpLookup(task, 0);
    session.updateTasks([] { return 1899U; });
    require(session.state()->messages.size() == before && session.ipLookup(task)->phase == IpLookupPhase::Pending,
            "Selected probe delay fell back to default");
    session.updateTasks([] { return 2000U; });
    require(session.state()->messages.size() == before + 1 && session.ipLookup(task)->phase == IpLookupPhase::Result &&
                formatSessionText(content, "en", session.state()->messages.back().body) ==
                    "Fixture Internal (10.20.30.41)\n\nMonitor",
            "Installed v3 probe ignored selected type-only disclosure");
    session.updateTasks([] { return 3100U; });
    require(session.ipLookup(task)->phase == IpLookupPhase::Input, "Selected probe cooldown fell back to default");
}
void customProbeReport(const ContentSet &content, const fs::path &root, bool failReport) {
    scenario = failReport ? "probe-report-failure" : "probe-report-custom-provider";
    Test::LogTaskFixture fixture(content, root / scenario, Test::LogTaskDomain::Computer, "IP_Probe");
    auto &session = fixture.session;
    const auto task = fixture.launch(failReport ? 3 : 2);
    auto view = std::make_shared<View>(content, Test::companyInternal);
    session.attachIpLookup(task, view);
    const auto before = *session.state();
    session.goIpLookup(task, 0);
    const auto resolve = [&] { session.updateTasks([] { return 1000U; }); };
    if (failReport) {
        rejects(resolve);
        require(!session.ipLookup(task) && session.state()->sameWorld(before) && view->value == Test::companyInternal,
                "Failed report provider published a draft or changed the field");
        return;
    }
    resolve();
    require(session.state()->messages.size() == before.messages.size() + 1,
            "Selected report provider did not publish exactly one message");
    const auto &report = session.state()->messages.back();
    require(formatSessionText(content, "en", report.subject) == "Original text" &&
                formatSessionText(content, "en", report.body) == "Fixture Internal (10.20.30.41)\n\nMonitor",
            "Selected report provider did not own catalog selection and composition");
}
void customLookup(const ContentSet &content, const fs::path &root, bool failCompletion) {
    scenario = failCompletion ? "lookup-completion-failure" : "lookup-custom-provider";
    Test::LogTaskFixture fixture(content, root / scenario, Test::LogTaskDomain::Computer, "IP_Lookup");
    auto &session = fixture.session;
    auto &state = *session.state();
    std::erase(state.links, Test::companyInternal);
    const auto before = state;
    const auto task = fixture.launch();
    auto view = std::make_shared<View>(content, Test::companyInternal);
    session.attachIpLookup(task, view);
    bool prepared = false;
    view->preflight = [&] { prepared = true; };
    const std::uint32_t start = failCompletion ? 10000U : 0U;
    session.goIpLookup(task, start);
    session.updateTasks([&] { return start + 1900; });
    require(session.ipLookup(task)->phase == IpLookupPhase::Pending && !prepared && state.sameWorld(before),
            "Selected lookup deadline fell back to immediate resolution");

    const auto resolve = [&] { session.updateTasks([&] { return start + 2000; }); };
    if (failCompletion) {
        rejects(resolve);
        require(prepared && !session.ipLookup(task) && view->value == Test::companyInternal && state.sameWorld(before),
                "Failed phase proposal published a caption or world change");
        return;
    }
    resolve();
    require(prepared && session.ipLookup(task)->phase == IpLookupPhase::Result,
            "Selected lookup flow did not enter its result phase");
    require(!state.links.empty() && state.links.front() == Test::companyInternal,
            "Selected lookup flow did not publish the discovered link");
    require(view->value == formatSessionText(content, "en", before.findHost(Test::companyInternal)->name),
            "Selected lookup flow did not publish the discovered host name");
    session.updateTasks([&] { return start + 3100; });
    require(session.ipLookup(task)->phase == IpLookupPhase::Input && view->value == "Enter IP",
            "Selected lookup reset fell back to the default lifetime");
}
void queryCases(const fs::path &base, const fs::path &root, const IcuData &icu) {
    nlohmann::json results;
    constexpr auto entered = "ip-lookup-private-marker";
    for (const std::string_view label : {"visibility", "probe", "duplicate", "incomplete", "script-error"}) {
        const bool probe = label == "probe";
        scenario = "query-" + std::string(label);
        const auto pack = root / (probe ? "query-visibility" : scenario);
        const auto content = ContentSet::load({base, root / "no-offers", pack}, &icu);
        Test::LogTaskFixture fixture(content, root / (scenario + "-session"), Test::LogTaskDomain::Computer,
                                     probe ? "IP_Probe" : "IP_Lookup");
        auto &session = fixture.session;
        auto &state = *session.state();
        std::erase(state.links, Test::companyInternal);
        std::ranges::find(state.hosts, Test::companyInternal, &SessionHost::address)->display = 0;
        const auto task = fixture.launch();
        auto view = std::make_shared<View>(content, entered);
        session.attachIpLookup(task, view);
        session.goIpLookup(task, 0);
        const auto before = state;
        const auto disk = files(fixture.home);
        bool failed = false;
        try {
            session.updateTasks([] { return 1000U; });
        } catch (const std::exception &error) {
            require(!probe && std::string_view(error.what()) == "IP Lookup work failed", "Unexpected query failure");
            failed = true;
        }
        const auto &host = *state.findHost(Test::companyInternal);
        auto visibilityOnly = before;
        std::ranges::find(visibilityOnly.hosts, Test::companyInternal, &SessionHost::address)->display = 2;
        const auto phase = session.ipLookup(task);
        results[std::string(label)] = {
            {"failed", failed},
            {"display", host.display},
            {"showed_name", view->value == formatSessionText(content, "en", host.name)},
            {"kept_input", view->value == entered},
            {"links_unchanged", state.links == before.links},
            {"reported_match", state.messages.size() == before.messages.size() + 1 &&
                formatSessionText(content, "en", state.messages.back().body) == "Fixture Internal (10.20.30.41)\n\nMonitor"},
            {"result_phase", phase && phase->phase == IpLookupPhase::Result},
            {"task_active", bool(phase)},
            {"visibility_only", state.sameWorld(visibilityOnly)},
            {"world_unchanged", state.sameWorld(before)},
            {"save_unchanged", files(fixture.home) == disk},
        };
    }
    scenario = "query-results";
    Test::checkJsonScenario(root / "ip_addressing_query.lua", results);
}
void run(const fs::path &data, const fs::path &base, const fs::path &root, bool logging, bool resume) {
    const IcuData icu(data);
    const auto content = ContentSet::load({base, root / "no-offers"}, &icu);
    if (logging)
        Debug::configure({3, std::uint64_t{1} << static_cast<unsigned>(Debug::Component::Connections)});
    if (resume) {
        const auto home = root / "saved";
        OnboardingProfile profile;
        require(OnboardingProfiles(home).load("Agent", profile).succeeded(), "Cannot reload lookup profile");
        const auto disk = files(home);
        auto opening = prepareSession(SessionStorage(home), content, profile, {});
        GameSession session;
        session.publish(opening, content);
        require(session.state()->links.front() == Test::companyInternal &&
                    session.state()->findHost(Test::companyInternal)->display == 1 &&
                    session.tasks()->snapshot().empty() && !session.remotePrincipal() && files(home) == disk,
                "Reload lost discovery or resurrected a task/grant");
        return;
    }
    probeCases(content, root);
    const auto selected = ContentSet::load({base, root / "no-offers", root / "probe-custom"}, &icu);
    customProbe(selected, root);
    const auto reports = ContentSet::load({base, root / "no-offers", root / "probe-report-custom"}, &icu);
    customProbeReport(reports, root, false);
    customProbeReport(reports, root, true);
    const auto lookup = ContentSet::load({base, root / "no-offers", root / "lookup-custom"}, &icu);
    customLookup(lookup, root, false);
    customLookup(lookup, root, true);
    queryCases(base, root, icu);
    for (const auto name :
         {"found", "missing", "suffix", "space", "line-feed", "carriage-return", "duplicate", "colour",
          "edited-pending", "cancel-pending", "cancel-result", "hidden", "recreated", "caption-error",
          "world-error", "stale-world", "stale-input", "closed", "saved"}) {
        scenario = name;
        Test::LogTaskFixture f(content, root / name, Test::LogTaskDomain::Computer, "IP_Lookup");
        auto &s = f.session;
        auto &state = *s.state();
        const auto host = std::ranges::find(state.hosts, Test::companyInternal, &SessionHost::address);
        std::erase(state.links, Test::companyInternal);
        host->display = 0;
        host->targetable = false;
        if (scenario == "duplicate" || scenario == "colour") {
            state.links.insert(state.links.begin(), Test::companyInternal);
            host->display = scenario == "colour" ? 2 : 0;
        }
        const auto before = state;
        const auto disk = files(f.home);
        const auto task = f.launch();
        auto view = std::make_shared<View>(content, Test::companyInternal);
        s.attachIpLookup(task, view);
        if (scenario == "missing")
            view->value = "ip-lookup-private-marker";
        if (scenario == "suffix")
            view->value = "10.20.30.41X";
        if (scenario == "space")
            view->value = " " + std::string(Test::companyInternal);
        if (scenario == "line-feed")
            view->value = std::string(Test::companyInternal) + "\nignored";
        if (scenario == "carriage-return")
            view->value = std::string(Test::companyInternal) + "\r";
        if (scenario == "edited-pending")
            view->value = "missing";
        s.goIpLookup(task);
        require(s.ipLookup(task)->phase == IpLookupPhase::Pending && state.sameWorld(before),
                "Go published before a visible task tick");
        if (scenario == "edited-pending")
            view->value = Test::companyInternal;
        if (scenario == "cancel-pending") {
            s.goIpLookup(task);
            f.step();
            f.step();
            require(state.sameWorld(before) && s.ipLookup(task)->phase == IpLookupPhase::Input,
                    "Go did not cancel pending lookup");
            continue;
        }
        if (scenario == "closed") {
            s.tasks()->remove(task);
            f.step();
            f.step();
            require(state.sameWorld(before) && !s.ipLookup(task), "Closed lookup published a link");
            continue;
        }
        if (scenario == "hidden") {
            view->visible = false;
            f.step();
            f.step();
            require(state.sameWorld(before) && s.ipLookup(task)->phase == IpLookupPhase::Pending,
                    "Hidden lookup ran");
            view->visible = true;
        }
        if (scenario == "recreated") {
            view->visible = false;
            view = std::make_shared<View>(content, "Enter IP");
            s.attachIpLookup(task, view);
        }
        if (scenario == "caption-error")
            view->preflight = [] { throw std::runtime_error("ip-lookup-private-marker"); };
        if (scenario == "world-error")
            view->world = [] { throw std::runtime_error("ip-lookup-private-marker"); };
        if (scenario == "stale-world")
            view->world = [&] { ++state.account.balance; };
        if (scenario == "stale-input")
            view->world = [&] { view->value = "changed"; };
        if (scenario == "caption-error" || scenario == "world-error" || scenario == "stale-world" ||
            scenario == "stale-input") {
            rejects([&] {
                f.step();
                f.step();
            });
            require(!s.ipLookup(task) && state.links == before.links &&
                        state.findHost(Test::companyInternal)->display == 0,
                    "Failed/stale lookup published discovery");
            continue;
        }
        f.step();
        f.step();
        require(s.ipLookup(task)->phase == IpLookupPhase::Result, "Lookup did not enter result phase");
        const bool found = scenario != "missing" && scenario != "suffix" && scenario != "space" &&
                           scenario != "carriage-return" && scenario != "recreated";
        auto expected = before;
        if (found) {
            if (std::ranges::find(expected.links, Test::companyInternal) == expected.links.end())
                expected.links.insert(expected.links.begin(), Test::companyInternal);
            auto target = std::ranges::find(expected.hosts, Test::companyInternal, &SessionHost::address);
            if (!target->display)
                target->display = 1;
        }
        require(state.sameWorld(expected) && files(f.home) == disk,
                "Lookup changed more than link order and visibility, or wrote storage");
        require(view->value == (found ? formatSessionText(content, "en", host->name) : "IP Not found"),
                "Lookup lost exact matching, LF handling or host display name");
        if (scenario == "saved") {
            s.save(SessionStorage(f.home), content);
            auto opened = prepareSession(SessionStorage(f.home), content, f.profile, {});
            require(opened.state()->links == state.links &&
                        opened.state()->findHost(Test::companyInternal)->display == 1,
                    "First reload lost lookup discovery");
        }
        if (scenario == "cancel-result") {
            const auto caption = view->value;
            s.goIpLookup(task);
            f.now = 10000;
            s.updateTasks([&] { return f.now; });
            require(s.ipLookup(task)->phase == IpLookupPhase::Input && view->value == caption,
                    "Go did not cancel result timeout");
        } else {
            f.now = 5900;
            s.updateTasks([&] { return f.now; });
            require(s.ipLookup(task)->phase == IpLookupPhase::Result,
                    "Lookup reset before strict native whole-second boundary");
            f.now = 6000;
            s.updateTasks([&] { return f.now; });
            require(s.ipLookup(task)->phase == IpLookupPhase::Input && view->value == "Enter IP",
                    "Lookup missed its strict five-second result reset");
        }
        const auto bytes = f.record();
        std::cout << name << " "
                  << ContentDetail::sha256({reinterpret_cast<const char *>(bytes.data()), bytes.size()})
                  << '\n';
    }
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
        const auto mode = argc == 5 ? fs::path(argv[4]).string() : std::string{};
        run(fs::path(argv[1]), fs::path(argv[2]), fs::path(argv[3]), mode == "--logging", mode == "--resume");
        return 0;
    } catch (const std::exception &e) {
        std::cerr << scenario << ": " << e.what() << '\n';
        return 1;
    }
}
