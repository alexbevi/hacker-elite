// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/frontend.h"
#include "inspection_scenario.h"
#include "debug/session_encoding.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include "ui/file_tool_window.h"
#include <SDL3/SDL_main.h>
#include <algorithm>
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>

namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
void require(bool ok, const char *why) {
    if (!ok) throw std::runtime_error(why);
}
void check(bool ok) {
    if (!ok) throw std::runtime_error(SDL_GetError());
}
template <class F> void rejects(F operation) {
    try {
        operation();
    } catch (const std::exception &why) {
        require(std::string_view(why.what()).find("copier-private-key") == std::string_view::npos,
                "Private data leaked");
        return;
    }
    throw std::runtime_error("Expected File Copier rejection");
}
std::string utf8(const fs::path &p) {
    const auto s = p.u8string();
    return {s.begin(), s.end()};
}
struct Commit final : FileToolPresentationCommit {
    std::function<void()> apply;
    explicit Commit(std::function<void()> value) : apply(std::move(value)) {}
    void publish() noexcept override { apply(); }
};
struct View final : FileCopierPresentation {
    bool visible = true;
    unsigned publications = 0;
    FileCopierChange last{};
    std::function<void()> preflight;
    bool active() const noexcept override { return visible; }
    std::unique_ptr<FileToolPresentationCommit> prepare(const FileCopierChange &change) override {
        if (preflight) preflight();
        return std::make_unique<Commit>([this, change] {
            last = change;
            ++publications;
        });
    }
};
struct Fixture {
    std::unique_ptr<CatalogLoginData> shared;
    GameSession session;
    GatewayDefinitions definitions;
    std::uint32_t now = 0;
    Fixture(const fs::path &root, const fs::path &data, const fs::path &base, const fs::path &resources,
            std::string variant, const fs::path &font, const fs::path &extra = {}, std::string locale = "en") {
        fs::create_directory(root);
        std::vector<std::string> args{"test",       "--login",  std::move(variant), utf8(resources),
                                      utf8(data),   utf8(base), "--profiles",       utf8(root),
                                      "--fallback", utf8(font), "--locale",         std::move(locale)};
        if (!extra.empty()) args.insert(args.end(), {"--pack", utf8(extra)});
        std::vector<char *> argv;
        for (auto &arg : args)
            argv.push_back(arg.data());
        shared = loadCatalogLogin(int(argv.size()), argv.data(), 1);
        OnboardingProfile profile{{"Agent", "copier-private-key"},
                                  {3, true},
                                  OnboardingProfile::Stage::GatewaySelected,
                                  captureOnboardingIdentity(*shared->content)};
        require(shared->onboarding->create(profile).succeeded() && shared->onboarding->complete(profile).succeeded(),
                "Profile setup failed");
        profile.stage = OnboardingProfile::Stage::GatewayConnected;
        auto state =
            createSession(*shared->content, profile, Image{594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)},
                          SessionRandom(12345));
        state.bootComplete = true;
        state.speed = 1;
        shared->sessions->save(state, *shared->content);
        auto opening = prepareSession(*shared->sessions, *shared->content, profile, {});
        session.publish(opening, *shared->content);
        definitions.load(*shared->resources);
        const auto *found = definitions.find(session.state()->gateway.definition);
        require(found, "Current gateway definition is missing");
        connect("128.185.0.4");
        auto login = session.prepareAuthentication("admin", "rosebud");
        require(bool(login), "Test-machine authentication failed");
        session.commitAuthentication(*login);
    }
    void connect(std::string address) {
        const bool connected = !address.empty();
        auto change = session.prepareConnection(!connected ? std::vector<std::string>{"127.0.0.1"}
                                                           : std::vector<std::string>{"127.0.0.1", std::move(address)},
                                                connected, *shared->content);
        session.commitConnection(change);
    }
    FileBank &bank() {
        return *std::ranges::find_if(session.state()->hosts, [](const auto &h) {
                    return h.address == "128.185.0.4";
                })->files;
    }
    TaskHandle launch() {
        const auto result = session.runInstalledSoftware("File_Copier", 1, *shared->content, "en", &definitions);
        require(bool(result), "Installed File Copier was rejected");
        return *result;
    }
    void bind(TaskHandle handle) {
        session.tasks()->select(handle);
        const auto *file = bank().atMemory(0);
        require(file, "Source fixture is missing");
        auto pending = session.prepareRemoteFileTarget(FileSelection{file->id, 0, FileTargetPosition{15, 140}});
        require(pending.outcome() == FileTargetOutcome::Copier, "Copier target was ignored");
        session.commitFileTarget(pending);
    }
    void step() {
        now += 100;
        session.updateTasks([&] { return now; });
    }
    void limit(std::int32_t value) {
        const auto text =
            "Header\nnumgateways 1\n" + session.state()->gateway.definition + "\n0 4 4 0 2 " + std::to_string(value) +
            " 200 200 Synthetic\ncpu 1 2 3 4 5 6 7 8\nmem 1 2 3 4 5 6 7 8\nsec 1 2 3 4\nmodem 1 2\npower 3 4\n";
        definitions.load({reinterpret_cast<const std::uint8_t *>(text.data()), text.size()});
    }
    auto world() { return encodeSessionRecord(*session.state(), *shared->content); }
};
void runLifecycle(Fixture &fixture, const std::string &source, const std::string &entry) {
    using enum ScriptKind;
    using Test::Scenario::Args;
    using Test::Scenario::number;
    using Test::Scenario::Snapshots;
    using Test::Scenario::text;
    auto &session = fixture.session;
    std::shared_ptr<View> view;
    TaskHandle task{};
    const auto state = [&]() -> const FileCopierState & {
        const auto *live = session.fileCopier(task);
        if (!live) throw std::runtime_error("File Copier task has retired");
        return *live;
    };
    const auto *original = fixture.bank().atMemory(0);
    require(original, "Missing lifecycle source fixture");
    const auto originalData = original->data;
    Snapshots<decltype(fixture.world())> worlds;
    Snapshots<FileBank> banks;
    std::optional<SessionFileTarget> gatewayTarget;
    ScriptProgram suite(source, "file_copier_lifecycle.lua", {
        {"launch", {}, Nil, [&](Args) {
            task = fixture.launch();
            view = std::make_shared<View>();
            session.attachFileCopier(task, view);
            return std::monostate{};
        }},
        {"bind_source", {}, Nil, [&](Args) {
            fixture.bind(task);
            return std::monostate{};
        }},
        {"tick", {}, Nil, [&](Args) {
            fixture.step();
            return std::monostate{};
        }},
        {"visible", {Boolean}, Nil, [&](Args args) {
            view->visible = std::get<bool>(args[0]);
            return std::monostate{};
        }},
        {"connect", {String}, Nil, [&](Args args) {
            fixture.connect(text(args[0]));
            return std::monostate{};
        }},
        {"disconnect", {}, Nil, [&](Args) {
            fixture.connect("");
            return std::monostate{};
        }},
        {"authenticate_source", {}, Nil, [&](Args) {
            auto authentication = session.prepareAuthentication("admin", "rosebud");
            require(bool(authentication), "Cannot restore source fixture authority");
            session.commitAuthentication(*authentication);
            return std::monostate{};
        }},
        {"phase", {}, String, [&](Args) {
            constexpr std::array phases{"source", "downloading", "destination", "stored"};
            const auto *live = session.fileCopier(task);
            return live ? std::string(phases.at(static_cast<std::size_t>(live->phase))) : std::string("absent");
        }},
        {"required", {}, Integer, [&](Args) { return std::int64_t(state().required); }},
        {"completed", {}, Integer, [&](Args) { return std::int64_t(state().completed); }},
        {"target_x", {}, Integer, [&](Args) { return std::int64_t(view->last.sourcePosition.value().x); }},
        {"last_target", {}, Boolean, [&](Args) { return session.tasks()->isLastTarget(task); }},
        {"selected", {}, Boolean, [&](Args) { return session.tasks()->selected() == task; }},
        {"select_task", {}, Nil, [&](Args) {
            session.tasks()->select(task);
            return std::monostate{};
        }},
        {"pickup", {}, Boolean, [&](Args) { return view->last.pickup; }},
        {"retired", {}, Boolean, [&](Args) { return view->last.retired; }},
        {"target_remote", {Integer}, String, [&](Args args) {
            const auto slot = static_cast<std::int32_t>(number(args[0]));
            const auto *file = fixture.bank().atMemory(slot);
            const auto id = file ? std::optional(file->id) : std::nullopt;
            auto prepared = session.prepareRemoteFileTarget(FileSelection{id, slot});
            const auto outcome = prepared.bankAfter() ? "write" :
                (prepared.outcome() == FileTargetOutcome::Copier ? "handled" : "ignored");
            session.commitFileTarget(prepared);
            return std::string(outcome);
        }},
        {"erase_source", {}, Nil, [&](Args) {
            auto &bank = fixture.bank();
            const auto *file = bank.atMemory(0);
            require(file && bank.erase(file->id), "Cannot remove lifecycle source");
            return std::monostate{};
        }},
        {"restore_source", {}, Nil, [&](Args) {
            require(fixture.bank().insert(originalData, 0).has_value(), "Cannot restore lifecycle source");
            return std::monostate{};
        }},
        {"prepare_gateway_target", {}, Boolean, [&](Args) {
            gatewayTarget.emplace(session.prepareGatewayFileTarget({{}, -1}));
            return gatewayTarget->bankAfter() != nullptr;
        }},
        {"prepared_gateway_bank", {}, Integer, [&](Args) {
            const auto *bank = gatewayTarget.value().bankAfter();
            require(bank, "Missing prepared gateway bank");
            return banks.capture(*bank);
        }},
        {"commit_gateway_target", {}, Nil, [&](Args) {
            session.commitFileTarget(gatewayTarget.value());
            gatewayTarget.reset();
            return std::monostate{};
        }},
        {"matches_source", {Integer}, Boolean, [&](Args args) {
            const auto *stored = session.state()->gateway.files.atMemory(static_cast<std::int32_t>(number(args[0])));
            return stored && stored->data == originalData;
        }},
        {"world", {}, Integer, [&](Args) { return worlds.capture(fixture.world()); }},
        {"gateway_bank", {}, Integer, [&](Args) { return banks.capture(session.state()->gateway.files); }},
        {"save_and_restore", {}, Nil, [&](Args) {
            const auto &shared = *fixture.shared;
            shared.sessions->save(*session.state(), *shared.content);
            const auto profile = session.state()->profile;
            auto restored = prepareSession(*shared.sessions, *shared.content, profile, {});
            session.publish(restored, *shared.content);
            return std::monostate{};
        }},
        {"tasks_empty", {}, Boolean, [&](Args) { return session.tasks()->snapshot().empty(); }},
    }, {.hostCalls = 1024});
    require(std::holds_alternative<std::monostate>(suite.invoke(entry)), "Lifecycle replay must return nil");
}

void run(const fs::path &root, const fs::path &data, const fs::path &base, const fs::path &resources,
         std::string variant, const fs::path &example, const fs::path &font) {
    unsigned count = 0;
    const auto fixture = [&](const fs::path &extra = fs::path{}, std::string locale = "en") {
        return std::make_unique<Fixture>(root / ("profiles-" + std::to_string(++count)), data, base, resources, variant,
                                         font, extra, std::move(locale));
    };
    {
        auto f = fixture(root / "bad-reselection");
        auto &session = f->session;
        const auto task = f->launch();
        auto view = std::make_shared<View>();
        session.attachFileCopier(task, view);
        f->bind(task);
        const auto other = f->launch();
        const auto before = f->world();
        f->step();
        require(session.tasks()->selected() == other && session.fileCopier(task) && !view->last.pickup,
                "An ineligible copier consulted reselection or displaced the selected task");
        f->bind(task);
        const auto publications = view->publications;
        rejects([&] { f->step(); });
        require(!session.fileCopier(task) && session.fileCopier(other) && view->publications == publications &&
                    f->world() == before,
                "Failed reselection published work or retired a different task");
    }
    {
        auto f = fixture(root / "ineligible-reselection");
        auto &session = f->session;
        const auto task = f->launch();
        auto view = std::make_shared<View>();
        session.attachFileCopier(task, view);
        f->bind(task);
        const auto other = f->launch();
        const auto publications = view->publications;
        const auto before = f->world();
        rejects([&] { f->step(); });
        require(!session.fileCopier(task) && session.tasks()->selected() == other &&
                    view->publications == publications && f->world() == before,
                "An invalid pickup request displaced selection or published work");
    }
    const auto script = Detail::readFile(root / "file_copier_lifecycle.lua", maxScriptSourceBytes);
    const std::string lifecycle(script.begin(), script.end());
    runLifecycle(*fixture(), lifecycle, "bundled");
    runLifecycle(*fixture(example), lifecycle, "replacement");
    runLifecycle(*fixture(root / "no-reselection"), lifecycle, "no_reselection");
    runLifecycle(*fixture(), lifecycle, "hidden_disconnect");
    for (const bool custom : {false, true}) {
        auto f = fixture(custom ? example : fs::path{});
        auto &s = f->session;
        const auto h = f->launch();
        auto view = std::make_shared<View>();
        s.attachFileCopier(h, view);
        f->bind(h);
        while (s.fileCopier(h)->phase != FileCopierPhase::Destination)
            f->step();
        const FileData replacement{"Replacement", 1, 2, 4, 3, 1.25f, 9};
        f->bank().erase(f->bank().atMemory(0)->id);
        require(f->bank().insert(replacement, 0).has_value(), "Cannot replace downloaded source");
        const auto before = f->world();
        auto outside = s.prepareGatewayFileTarget({{}, std::int32_t(s.state()->gateway.memory) - 1});
        require(!outside.bankAfter(), "Out-of-bank placement prepared a write");
        s.commitFileTarget(outside);
        f->step();
        require(f->world() == before && s.fileCopier(h)->phase == FileCopierPhase::Destination,
                "Rejected placement changed the bank or consumed the source");
        auto stale = s.prepareGatewayFileTarget({{}, 0});
        require(stale.bankAfter() && stale.bankAfter()->atMemory(0)->data == replacement && f->world() == before,
                "Placement did not clone current source metadata during preparation");
        auto &gateway = s.state()->gateway.files;
        auto sparse = gateway;
        gateway.format();
        require(gateway.insert({"Full", 0, std::int32_t(s.state()->gateway.memory)}, 0).has_value(),
                "Cannot fill destination bank");
        const auto full = f->world();
        auto noRoom = s.prepareGatewayFileTarget({{}, -1});
        require(!noRoom.bankAfter(), "Full automatic placement prepared a write");
        s.commitFileTarget(noRoom);
        require(f->world() == full && s.fileCopier(h)->phase == FileCopierPhase::Destination,
                "Full destination lost data or consumed the ready copy");
        f->step();
        gateway = std::move(sparse);
        stale = s.prepareGatewayFileTarget({{}, 0});
        const auto blocker = gateway.insert({"Blocker", 0, 1}, 0);
        require(blocker.has_value(), "Cannot occupy pending destination");
        const auto blocked = f->world();
        rejects([&] { s.commitFileTarget(stale); });
        require(f->world() == blocked && s.fileCopier(h)->phase == FileCopierPhase::Destination,
                "Stale destination published a copy or consumed the task");
        gateway.erase(*blocker);
        auto changedSource = s.prepareGatewayFileTarget({{}, -1});
        f->bank().erase(f->bank().atMemory(0)->id);
        require(f->bank().insert(replacement, 0).has_value(), "Cannot change prepared source identity");
        const auto changed = f->world();
        rejects([&] { s.commitFileTarget(changedSource); });
        require(f->world() == changed, "Changed source published stale metadata");
        auto pending = s.prepareGatewayFileTarget({{}, -1});
        const auto expected = *pending.bankAfter();
        auto competing = s.prepareGatewayFileTarget({{}, 2});
        f->connect("");
        s.commitFileTarget(pending);
        require(gateway == expected && gateway.atMemory(0)->data == replacement &&
                    s.fileCopier(h)->phase == FileCopierPhase::Stored && s.tasks()->isLastTarget(h),
                "Native first-fit store lost metadata, phase or target ownership");
        rejects([&] { s.commitFileTarget(competing); });
        require(gateway == expected, "Competing prepared target duplicated the stored file");
        rejects([&] { s.commitFileTarget(pending); });
    }
    {
        auto f = fixture();
        auto &s = f->session;
        const auto h = f->launch();
        auto view = std::make_shared<View>();
        s.attachFileCopier(h, view);
        const auto file = *s.state()->gateway.files.atMemory(17);
        auto local = s.prepareGatewayFileTarget({file.id, 18});
        s.commitFileTarget(local);
        while (s.fileCopier(h)->phase != FileCopierPhase::Destination)
            f->step();
        const auto gateway = s.state()->gateway.files;
        const auto start = f->bank().findPlacement(file.data);
        require(start.has_value(), "Cannot place remote copy");
        const auto encodes = Debug::sessionRecordEncodes();
        auto remote = s.prepareRemoteFileTarget(FileSelection{{}, *start});
        require(remote.bankAfter() && remote.bankAfter()->atMemory(*start)->data == file.data,
                "Remote destination did not prepare copied metadata");
        s.commitFileTarget(remote);
        require(Debug::sessionRecordEncodes() == encodes, "Bounded file copy encoded the session");
        require(f->bank().atMemory(*start)->data == file.data && s.state()->gateway.files == gateway &&
                    s.fileCopier(h)->phase == FileCopierPhase::Stored,
                "Remote store changed its source or lost copied metadata");
    }
    {
        auto f = fixture();
        auto &s = f->session;
        const auto h = f->launch();
        auto view = std::make_shared<View>();
        s.attachFileCopier(h, view);
        const auto &file = *s.state()->gateway.files.atMemory(17);
        auto local = s.prepareGatewayFileTarget({file.id, 18});
        s.commitFileTarget(local);
        f->connect("");
        while (s.fileCopier(h)->phase != FileCopierPhase::Destination)
            f->step();
        require(s.fileCopier(h), "Local source incorrectly required a remote connection");
        const auto before = f->world();
        view->preflight = [] { throw std::runtime_error("Store presentation failed"); };
        rejects([&] { s.prepareGatewayFileTarget({{}, 0}); });
        require(!s.fileCopier(h) && f->world() == before, "Failed store presentation wrote the destination");
    }
    for (const auto scenario : {"replacement", "stale", "preflight", "reset"}) {
        auto f = fixture();
        auto &s = f->session;
        const auto h = f->launch();
        auto view = std::make_shared<View>();
        s.attachFileCopier(h, view);
        if (std::string_view(scenario) == "stale") {
            const auto *file = f->bank().atMemory(0);
            auto pending = s.prepareRemoteFileTarget(FileSelection{file->id, 0});
            auto replacement = std::make_shared<View>();
            s.attachFileCopier(h, replacement);
            rejects([&] { s.commitFileTarget(pending); });
            require(*s.fileCopier(h) == FileCopierState{} && !replacement->publications,
                    "Stale target published into a replacement view");
            continue;
        }
        f->bind(h);
        f->step();
        if (std::string_view(scenario) == "replacement") {
            const auto old = f->bank().atMemory(0)->id;
            f->bank().erase(old);
            require(f->bank().insert({"Replacement", 0, 1, 0, 0, 1, 0}, 0).has_value(), "Cannot replace source slot");
            f->step();
            require(s.fileCopier(h) && s.fileCopier(h)->completed > 0 && s.fileCopier(h)->required == 270,
                    "Source reference became an early cloned file or recalculated work");
        } else {
            const auto publications = view->publications;
            const auto world = f->world();
            view->preflight = std::string_view(scenario) == "reset"
                                  ? std::function<void()>([&] { s.reset(); })
                                  : std::function<void()>([] { throw std::runtime_error("View preparation failed"); });
            rejects([&] { f->step(); });
            require(!s.fileCopier(h) && view->publications == publications,
                    "Failed presentation published candidate progress");
            if (s.state()) require(f->world() == world, "Failed progress changed saved world/RNG");
        }
    }
    for (const auto event : {"target", "tick"}) {
        auto f = fixture(root / ("bad-" + std::string(event)));
        auto &s = f->session;
        const auto before = f->world();
        const auto h = f->launch();
        auto view = std::make_shared<View>();
        s.attachFileCopier(h, view);
        if (std::string_view(event) == "target") rejects([&] { f->bind(h); });
        else {
            f->bind(h);
            rejects([&] { f->step(); });
        }
        require(!s.fileCopier(h) && f->world() == before &&
                    view->publications == (std::string_view(event) == "target" ? 0u : 1u),
                "Failed selected provider published work or fell back to default");
    }
    for (const bool throwing : {false, true}) {
        auto f = fixture();
        auto &s = f->session;
        const auto h = f->launch();
        auto view = std::make_shared<View>();
        s.attachFileCopier(h, view);
        view->preflight = [&] {
            s.reset();
            if (throwing) throw std::runtime_error("Target reset during preparation");
        };
        rejects([&] { f->bind(h); });
        require(!s.state() && !s.tasks() && !view->publications,
                "Target reset retained a task or published a prepared view");
    }
    auto f = fixture();
    const auto h = f->launch();
    f->session.tasks()->deselect();
    check(SDL_Init(SDL_INIT_VIDEO));
    struct Quit {
        ~Quit() { SDL_Quit(); }
    } quit;
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("File Copier", 1024, 768, 0),
                                                                     SDL_DestroyWindow);
    check(bool(window));
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(), nullptr),
                                                                           SDL_DestroyRenderer);
    check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(), 1024, 768, SDL_LOGICAL_PRESENTATION_LETTERBOX));
    std::ifstream vectors(root / "widths.json");
    for (const auto &v : nlohmann::json::parse(vectors))
        require(fileTaskProgressWidth(v.at("required").get<std::int32_t>(),
                                      v.at("completed").get<std::int32_t>()) == v.at("width").get<std::int32_t>(),
                "Native progress width differs from rational binary80 reference");
    auto desktop =
        std::make_unique<Desktop>(*renderer, *f->shared, f->session, *f->session.state(), 0, Desktop::Entry::Restored);
    desktop->start(0);
    desktop->update(0);
    const auto progress = [&] { return desktop->buttons().get("filecopier_progress " + std::to_string(h.instance)); };
    require(progress() && progress()->caption == "Select source" && progress()->bounds.w == 120,
            "Initial copier view differs");
    f->bind(h);
    desktop->update(100);
    desktop->update(101);
    require(progress()->caption == "Downloading..." && progress()->bounds.w == 120,
            "First phase did not preserve caption/width timing");
    desktop->update(1100);
    require(desktop->buttons().get("filecopier_title 1")->bounds.x == 15,
            "Source movement did not finish at native origin");
    const auto downloading = *f->session.fileCopier(h);
    desktop.reset();
    f->now = 1100;
    f->step();
    require(*f->session.fileCopier(h) == downloading, "Desktop destruction did not hide copier work");
    desktop = std::make_unique<Desktop>(*renderer, *f->shared, f->session, *f->session.state(), 1200,
                                        Desktop::Entry::Restored);
    desktop->start(1200);
    desktop->update(1200);
    require(progress()->caption == "Select source" && progress()->bounds.w == 120,
            "Recreation derived captions/width from game phase");
    desktop->update(1300);
    require(progress()->caption == "Select source" && progress()->bounds.w < 120,
            "Recreated copy lost native independent caption state");
    desktop->draw();
    check(SDL_RenderPresent(renderer.get()));
    auto staleSelection = prepareSessionCommand(f->session,
        FileToolCommand{{h, f->session.revision()}, FileToolAction::Select});
    desktop->buttons().activate("filecopier_close 1");
    SDL_Event event{};
    event.type = SDL_EVENT_USER;
    desktop->event(event, 1301);
    require(!f->session.fileCopier(h) && !progress(), "Close retained File Copier task or controls");
    rejects([&] { staleSelection.commit(f->session); });
    require(!f->session.tasks()->selected(), "A late selection resurrected the closed copier");
    f->session.state()->gateway.modem = 100000;
    f->limit(100000);
    const auto zero = f->launch();
    desktop->update(1302);
    desktop->buttons().activate("svb_priority 0");
    desktop->event(event, 1303);
    f->bind(zero);
    desktop->update(1403);
    desktop->update(1503);
    const auto zeroBar = desktop->buttons().get("filecopier_progress " + std::to_string(zero.instance));
    require(f->session.fileCopier(zero)->phase == FileCopierPhase::Destination &&
                f->session.fileCopier(zero)->completed == 1 && zeroBar && zeroBar->bounds.w == INT32_MIN,
            "Zero-work transfer changed native counters or integer-indefinite width");
    desktop->draw();
    std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> pixels(SDL_RenderReadPixels(renderer.get(), nullptr),
                                                                       SDL_DestroySurface);
    check(bool(pixels));
    Uint8 red, green, blue, alpha;
    check(SDL_ReadSurfacePixel(pixels.get(), 5, zeroBar->bounds.y + 1, &red, &green, &blue, &alpha));
    require(green > red + 80 && green > blue + 80,
            "Negative-width native quad was not normalized and clipped before drawing");
    check(SDL_RenderPresent(renderer.get()));
    f->shared->developmentPacks = {base, root / "copier-integer-width"};
    const Test::InspectionScenario arithmetic(*renderer, *window, root, "file_copier.lua");
    const auto zeroWork = [&]() -> const FileCopierState & {
        const auto *work = f->session.fileCopier(zero);
        require(work, "Zero-work copy disappeared during reload");
        return *work;
    };
    arithmetic("zero_width_reload", *desktop, *f->shared, 1503, {
        {"instance", {}, ScriptKind::String, [&](auto) { return std::to_string(zero.instance); }},
        {"required", {}, ScriptKind::Integer, [&](auto) { return std::int64_t(zeroWork().required); }},
        {"completed", {}, ScriptKind::Integer, [&](auto) { return std::int64_t(zeroWork().completed); }},
    });
    auto staleClose = prepareSessionCommand(f->session,
        FileToolCommand{{zero, f->session.revision()}, FileToolAction::Close});
    f->session.reset();
    rejects([&] { staleClose.commit(f->session); });
    desktop.reset();
    f.reset();
    {
        auto invalid = fixture();
        auto &s = invalid->session;
        invalid->bank().erase(invalid->bank().atMemory(0)->id);
        require(invalid->bank().insert({"\xf4\x8f\xbf\xbf", 0, 1}, 0).has_value(), "Cannot set unsupported title");
        const auto task = invalid->launch();
        s.tasks()->deselect();
        Desktop failing(*renderer, *invalid->shared, s, *s.state(), 0, Desktop::Entry::Restored);
        failing.start(0);
        failing.update(0);
        invalid->bind(task);
        while (s.fileCopier(task)->phase != FileCopierPhase::Destination)
            invalid->step();
        failing.update(1000);
        failing.buttons().activate("hud_memory");
        failing.event(event, 1000);
        require(bool(failing.buttons().get("memory_block 0")), "Cannot open Memory for store preflight");
        const auto before = invalid->world();
        failing.buttons().activate("memory_block 0");
        failing.event(event, 1001);
        require(failing.messages().visible() && failing.takeError() && invalid->world() == before &&
                    s.fileCopier(task)->phase == FileCopierPhase::Destination && s.tasks()->selected() == task,
                "Failed Memory caption preflight published the bank or consumed a ready copy");
    }
    for (const std::string_view name : {"replacement", "legacy_work", "reload"}) {
        const bool reload = name == "reload";
        const auto pack = name == "legacy_work" ? root / "copier-legacy-work" : root / "copier-layout";
        auto layout = fixture(reload ? fs::path{} : pack);
        if (reload) layout->shared->developmentPacks = {base, root / "copier-live-layout"};
        if (name == "legacy_work") layout->shared->developmentPacks = {base, pack};
        auto &session = layout->session;
        const auto task = layout->launch();
        session.tasks()->deselect();
        Desktop changed(*renderer, *layout->shared, session, *session.state(), 0, Desktop::Entry::Restored);
        changed.start(0);
        changed.update(0);
        const Test::InspectionScenario scenario(*renderer, *window, root, "file_copier.lua");
        using enum ScriptKind;
        const std::vector<ScriptHostFunction> bindings{
            {"progress", {}, Integer, [&](auto) -> ScriptValue {
                const auto *work = session.fileCopier(task);
                require(work && work->phase == FileCopierPhase::Downloading, "Copier lost its download phase");
                return std::int64_t(work->completed);
            }},
            {"progress_width", {Integer}, Integer, [&](auto args) -> ScriptValue {
                const auto *work = session.fileCopier(task);
                require(work && work->phase == FileCopierPhase::Downloading, "Copier lost its download phase");
                return std::int64_t(fileTaskProgressWidth(work->required, work->completed, int(std::get<std::int64_t>(args[0]))));
            }},
            {"selected", {}, Boolean, [&](auto) { return session.tasks()->selected() == task; }},
            {"bind_source", {}, Nil, [&](auto) -> ScriptValue {
                require(session.tasks()->selected() == task, "Layout did not select the copier");
                layout->bind(task);
                return {};
            }},
            {"complete_download", {}, Nil, [&](auto) -> ScriptValue {
                for (int i = 0; i < 1000 && session.fileCopier(task) &&
                     session.fileCopier(task)->phase == FileCopierPhase::Downloading; ++i)
                    layout->step();
                require(session.fileCopier(task) && session.fileCopier(task)->phase == FileCopierPhase::Destination,
                        "Replacement window lost download progression");
                return {};
            }},
            {"store", {}, Nil, [&](auto) -> ScriptValue {
                auto &gateway = session.state()->gateway.files;
                const auto &source = layout->bank().atMemory(0)->data;
                const auto slot = gateway.findPlacement(source);
                require(slot.has_value(), "No free slot for copied file");
                auto placement = session.prepareGatewayFileTarget(FileSelection{{}, *slot});
                require(placement.bankAfter(), "Ready task did not prepare the file");
                session.commitFileTarget(placement);
                require(gateway.atMemory(*slot) && gateway.atMemory(*slot)->data == source &&
                            session.fileCopier(task) && session.fileCopier(task)->phase == FileCopierPhase::Stored,
                        "Layout changed placement or the stored phase");
                return {};
            }},
        };
        auto time = scenario(std::string(name), changed, *layout->shared, 0, bindings);
        if (reload) time = scenario("authored_controls", changed, *layout->shared, time, bindings);
        require(!session.fileCopier(task) && !changed.takeError(), "Replacement close did not retire the task cleanly");
        if (reload) {
            const auto livePack = root / "copier-live-layout";
            fs::copy_file(livePack / "invalid.json", livePack / "manifest.json", fs::copy_options::overwrite_existing);
            const auto next = layout->launch();
            changed.update(time + 1);
            changed.buttons().activate("svb_priority 0");
            changed.event(event, time + 2);
            const auto bar = changed.buttons().get("filecopier_progress " + std::to_string(next.instance));
            const auto error = changed.takeError();
            if (error) throw std::runtime_error("Reopened copier: " + *error);
            require(bar && bar->bounds.w == 22 && bar->caption == "Choose a source",
                    "Reopened copier lost the accepted resting fill or initial caption");
        }
    }
    for (const std::string failure : {"initial", "fallback"}) {
        auto invalid = fixture(root / ("copier-bad-" + failure));
        auto &session = invalid->session;
        Desktop changed(*renderer, *invalid->shared, session, *session.state(), 0, Desktop::Entry::Restored);
        changed.start(0);
        changed.update(0);
        const Test::InspectionScenario scenario(*renderer, *window, root, "file_copier.lua");
        scenario("invalid_" + failure, changed, *invalid->shared, 0);
        require(!session.tasks()->first("File_Copier"), "Rejected opening caption left a live copier");
    }
    {
        auto invalid = fixture(root / "copier-bad-layout");
        const auto task = invalid->launch();
        invalid->session.tasks()->deselect();
        Desktop changed(*renderer, *invalid->shared, invalid->session, *invalid->session.state(), 0,
                        Desktop::Entry::Restored);
        changed.start(0);
        changed.update(0);
        const auto error = changed.takeError();
        require(error && error->find("missing-copier-close.tif") != std::string::npos &&
                    changed.buttons().get("hud_memory") && !changed.buttons().get("filecopier_title 1") &&
                    !changed.buttons().get("filecopier_border 1") && !changed.buttons().get("filecopier_progress 1") &&
                    !changed.buttons().get("filecopier_close 1") && invalid->session.fileCopier(task),
                "Failed layout published controls or retired the untouched task");
    }
    {
        auto translated = fixture(root / "source-translation");
        const auto task = translated->launch();
        translated->session.tasks()->deselect();
        Desktop changed(*renderer, *translated->shared, translated->session, *translated->session.state(), 0,
                        Desktop::Entry::Restored);
        changed.start(0);
        changed.update(0);
        require(changed.buttons().get("filecopier_progress 1")->caption == "Sélection é" && !changed.takeError(),
                "Source-only translation did not prepare its UTF-8 caption");
        translated->bind(task);
        changed.update(100);
        changed.update(101);
        require(changed.buttons().get("filecopier_progress 1")->caption == "Downloading..." && !changed.takeError(),
                "Translated source caption did not transition to the reference download caption");
        changed.draw();
        check(SDL_RenderPresent(renderer.get()));
    }
    {
        auto fallback = fixture({}, "fr");
        const auto task = fallback->launch();
        fallback->session.tasks()->deselect();
        Desktop translated(*renderer, *fallback->shared, fallback->session, *fallback->session.state(), 0,
                           Desktop::Entry::Restored);
        translated.start(0);
        translated.update(0);
        translated.draw();
        check(SDL_RenderPresent(renderer.get()));
        const auto label = translated.buttons().get("filecopier_progress 1");
        if (!label) throw std::runtime_error("Fallback copier: " + translated.takeError().value_or("missing view"));
        require(label->caption == "Select source" && fallback->session.tasks()->first("File_Copier") == task,
                "Localized caption changed the task protocol identity");
    }
    {
        auto invalid = fixture(root / "bad-caption");
        const auto task = invalid->launch();
        invalid->session.tasks()->deselect();
        Desktop failing(*renderer, *invalid->shared, invalid->session, *invalid->session.state(), 0,
                        Desktop::Entry::Restored);
        failing.start(0);
        failing.update(0);
        invalid->bind(task);
        const auto before = invalid->world();
        failing.update(100);
        require(!invalid->session.fileCopier(task) && !failing.buttons().get("filecopier_progress 1") &&
                    failing.takeError() && invalid->world() == before,
                "Failed caption preflight retained progress or changed world state");
    }
    {
        auto instant = fixture(root / "instant");
        const auto task = instant->launch();
        instant->session.tasks()->deselect();
        Desktop changed(*renderer, *instant->shared, instant->session, *instant->session.state(), 0,
                        Desktop::Entry::Restored);
        changed.start(0);
        changed.update(0);
        const auto before = instant->world();
        instant->bind(task);
        changed.update(1000);
        require(instant->session.fileCopier(task)->phase == FileCopierPhase::Destination &&
                    changed.buttons().get("filecopier_progress 1")->caption == "Select memory slot",
                "Custom immediate completion did not use the existing C++ ready presentation");
        instant->bind(task);
        changed.update(2000);
        require(*instant->session.fileCopier(task) == FileCopierState{} &&
                    changed.buttons().get("filecopier_progress 1")->caption == "Select source" &&
                    instant->world() == before,
                "Custom discard did not reset presentation without fabricating a file");
    }
    std::cout << "Selected File Copier task, source lifetime, hidden/disconnect/preflight handling, native widths and "
                 "Lua layout passed with "
              << variant << " resources, SDL " << SDL_GetCurrentVideoDriver() << '/'
              << SDL_GetRendererName(renderer.get()) << '\n';
}
} // namespace
int main(int argc, char **argv) {
    try {
        if (argc != 8) return 2;
        const auto path = [](const char *value) {
            const std::string_view text(value);
            return fs::path(std::u8string(text.begin(), text.end()));
        };
        run(path(argv[1]), path(argv[2]), path(argv[3]), path(argv[4]), argv[5], path(argv[6]), path(argv[7]));
        return 0;
    } catch (const std::exception &why) {
        std::cerr << why.what() << '\n';
        return 1;
    }
}
