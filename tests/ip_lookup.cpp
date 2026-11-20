// SPDX-License-Identifier: GPL-3.0-or-later
#include "log_task_fixture.h"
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
        auto next = change.caption == IpLookupCaption::Host ? formatSessionText(content, "en", *change.name)
                    : change.caption == IpLookupCaption::Enter ? "Enter IP"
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
