// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/desktop.h"
#include "company_world_fixture.h"
#include "inspection_scenario.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include "app/decypher_panel.h"
#include "sdl_wide_main.h"
#include "ui/panel_motion.h"
#include <algorithm>
#include <cmath>
#include <iostream>
#include <source_location>

namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
void require(bool v, const char *s) {
    if (!v)
        throw std::runtime_error(s);
}
void check(bool v) {
    if (!v)
        throw std::runtime_error(SDL_GetError());
}
template <class F> void rejects(F action, std::source_location at = std::source_location::current()) {
    try {
        action();
    } catch (const std::exception &why) {
        require(std::string_view(why.what()).find("decypher-task-private-marker") == std::string_view::npos,
                "Private provider payload escaped");
        return;
    }
    throw std::runtime_error("Expected rejection at line " + std::to_string(at.line()));
}
std::string path(const fs::path &p) {
    const auto s = p.u8string();
    return {s.begin(), s.end()};
}
struct Fixture {
    std::unique_ptr<CatalogLoginData> shared;
    OnboardingProfile profile;
    GameSession session;
    std::uint32_t now = 0;
    Fixture(const fs::path &root, const fs::path &data, const fs::path &base, const fs::path &font,
            std::string name, std::string pack = {}, const fs::path &retail = {}, bool restart = false) {
        const auto home = root / (name + "-saved");
        fs::create_directories(home);
        std::vector<std::string> args{"test",
                                      "--login",
                                      retail.empty() ? "macos" : "windows-linux",
                                      path(retail.empty() ? root : retail),
                                      path(data),
                                      path(base),
                                      "--profiles",
                                      path(home),
                                      "--fallback",
                                      path(font)};
        if (!pack.empty())
            args.insert(args.end(), {"--pack", path(root / pack)});
        if (!restart && retail.empty() && name == "ui-custom")
            args.insert(args.end(), {"--pack", path(root / "matrix"), "--pack", path(root / "decypher-panel"),
                                     "--dev-pack", path(base)});
        std::vector<char *> argv;
        for (auto &a : args)
            argv.push_back(a.data());
        shared = loadCatalogLogin(int(argv.size()), argv.data(), 1);
        if (restart)
            require(shared->onboarding->load("Agent", profile).succeeded(), "Missing saved Decypher profile");
        else {
            profile = {{"Agent", "decypher-identity-private-key"},
                       {3, true},
                       OnboardingProfile::Stage::GatewaySelected,
                       captureOnboardingIdentity(*shared->content)};
            require(shared->onboarding->create(profile).succeeded() &&
                        shared->onboarding->complete(profile).succeeded(),
                    "Cannot create Decypher profile");
            profile.stage = OnboardingProfile::Stage::GatewayConnected;
        }
        auto opening = prepareSession(
            *shared->sessions, *shared->content, profile,
            [&](ScriptCancellation token) {
                require(!restart, "Restore attempted to regenerate Decypher world");
                auto state = createSession(*shared->content, profile,
                                           Image{594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)},
                                           SessionRandom(12345), token);
                Test::addCompanyWorld(state);
                auto &computers = state.companyWorld->computers;
                for (auto &c : computers) {
                    c.cypherDifficulty = 3;
                    c.highSecurity = std::vector<SessionSecurityChallenge>{
                        {SecurityChallengeKind::Password, 10}, {SecurityChallengeKind::Cypher, 10}};
                }
                auto &c = computers[1];
                c.name = "Global Criminal Database";
                c.security = {0, 10, 9, {{1, 1, true}, {4, 1, true}}};
                c.loginDifficulty = 180;
                c.records = Test::accountRecords({{"admin", "admin-code", 1}, {"readonly", "ro", 4}});
                c.records.append({{"Name", "Agent"}, {"Convictions", "None"}});
                state.criminal = SessionCriminalDatabase{Test::companyInternal};
                state.links.push_back(Test::companyInternal);
                state.account.balance = 50000;
                return state;
            },
            {}, nullptr, shared->resources->reader());
        session.publish(opening, *shared->content);
        session.state()->bootComplete = true;
        session.state()->speed = 1;
    }
    void connect(std::string address = Test::companyInternal) {
        auto c = session.prepareConnection({"127.0.0.1", std::move(address)}, true, *shared->content);
        session.commitConnection(c);
    }
    void home() {
        auto c = session.prepareConnection({"127.0.0.1"}, false, *shared->content);
        session.commitConnection(c);
    }
    void buy() {
        connect("128.185.0.8");
        auto auth = session.prepareAuthentication("Agent", "decypher-identity-private-key");
        require(bool(auth), "Market login failed");
        session.commitAuthentication(*auth);
        auto purchase = session.prepareSoftwarePurchase("decypher", 1, *shared->content);
        require(purchase.outcome() == SoftwarePurchaseOutcome::Purchased, "Cannot buy Decypher");
        session.commitSoftwarePurchase(purchase, *shared->content);
        home();
    }
    TaskHandle launch() {
        const auto h = session.runInstalledSoftware("Decypher", 1, *shared->content, "en");
        require(bool(h), "Purchased Decypher was not admitted");
        return *h;
    }
    void step(unsigned delta = 100) {
        now += delta;
        session.updateTasks([&] { return now; });
    }
    auto record() { return encodeSessionRecord(*session.state(), *shared->content); }
};
struct Grid final : DecypherGrid, std::enable_shared_from_this<Grid> {
    bool alive = true;
    CypherGrid model{42};
    bool active() const noexcept override { return alive; }
    unsigned unlocked() const noexcept override { return model.unlocked(); }
    DecypherPosition anchor() const override { return {130, 380}; }
    struct Cells final : DecypherCells {
        std::weak_ptr<Grid> owner;
        CypherGrid::Locks locks;
        Cells(std::weak_ptr<Grid> g, CypherGrid::Locks l) : owner(std::move(g)), locks(std::move(l)) {}
        bool current() const noexcept override {
            const auto g = owner.lock();
            return g && g->alive && locks.current();
        }
        void publish() noexcept override { owner.lock()->model.commit(locks); }
    };
    std::unique_ptr<DecypherCells> prepareLocks(unsigned n) override {
        return std::make_unique<Cells>(shared_from_this(), model.prepareLocks(n));
    }
};
struct View final : DecypherPresentation, std::enable_shared_from_this<View> {
    bool visible = true;
    unsigned published = 0;
    std::shared_ptr<Grid> target = std::make_shared<Grid>();
    DecypherChange last{};
    std::function<void(const DecypherChange &)> preflight;
    bool active() const noexcept override { return visible; }
    std::shared_ptr<DecypherGrid> grid() const override { return target; }
    struct Frame final : DecypherPresentationCommit {
        std::shared_ptr<View> owner;
        DecypherChange change;
        Frame(std::shared_ptr<View> v, DecypherChange c) : owner(std::move(v)), change(c) {}
        bool current() const noexcept override { return owner->visible; }
        void publish() noexcept override {
            owner->last = change;
            ++owner->published;
            if (change.retired)
                owner->visible = false;
        }
    };
    std::unique_ptr<DecypherPresentationCommit> prepare(const DecypherChange &c) override {
        if (preflight)
            preflight(c);
        return std::make_unique<Frame>(shared_from_this(), c);
    }
};
void kernel(const fs::path &root, const fs::path &data, const fs::path &base, const fs::path &font) {
    {
        Fixture f(root, data, base, font, "kernel-default");
        require(!f.session.runInstalledSoftware("Decypher", 1, *f.shared->content, "en"),
                "Uninstalled tool was admitted");
        f.buy();
        require(!f.session.runInstalledSoftware("Decypher", 2, *f.shared->content, "en"),
                "Uninstalled version was admitted");
        f.connect();
        const auto h = f.launch();
        auto view = std::make_shared<View>();
        f.session.attachDecypher(h, view);
        const auto before = f.record();
        f.step(99);
        require(f.session.decypher(h)->phase == DecypherPhase::Idle && view->published == 0,
                "Idle task did work");
        f.session.tasks()->select(h);
        SessionRandom expected(f.session.state()->randomSeed);
        for (unsigned i = 0; i < 12; ++i)
            expected.draw(0, INT32_MAX);
        f.session.targetDecypher(h);
        require(f.session.decypher(h)->phase == DecypherPhase::Work &&
                    f.session.decypher(h)->completed == 0 && !f.session.tasks()->selected() &&
                    f.session.state()->randomSeed == expected.state() &&
                    f.session.security()->progress.tracing,
                "Native target variance/trace/selection differs");
        const auto targeted = *f.session.decypher(h);
        view->visible = false;
        const auto hidden = f.record();
        f.step();
        require(*f.session.decypher(h) == targeted && f.record() == hidden && view->target->unlocked() == 420,
                "Hidden task advanced work/cells/world");
        view->visible = true;
        f.step();
        require(f.session.decypher(h)->completed > 0 && view->target->unlocked() < 420,
                "Visible work did not reach the grid");
        const auto work = *f.session.decypher(h);
        const auto rng = f.session.state()->randomSeed;
        f.session.tasks()->select(h);
        f.session.targetDecypher(h);
        require(*f.session.decypher(h) == work && f.session.state()->randomSeed == rng &&
                    !f.session.tasks()->selected(),
                "Running retarget restarted work or retained selection");
        const auto old = view->target;
        const auto oldCells =
            std::vector<CypherGrid::Cell>(old->model.cells().begin(), old->model.cells().end());
        view->target = std::make_shared<Grid>();
        f.step();
        require(f.session.decypher(h)->completed > work.completed && view->target->unlocked() < 420 &&
                    std::ranges::equal(old->model.cells(), oldCells),
                "Same-class replacement retained the old grid or reset work");
        f.connect(Test::companyPublic);
        const auto prior = f.session.decypher(h)->completed;
        view->target = std::make_shared<Grid>();
        f.step();
        require(f.session.decypher(h) && f.session.decypher(h)->completed > prior &&
                    view->target->unlocked() < 420,
                "Same-class endpoint change retired or restarted work");
        for (unsigned i = 0; i < 100 && f.session.decypher(h)->phase != DecypherPhase::Finished; ++i)
            f.step();
        require(f.session.decypher(h)->phase == DecypherPhase::Finished && view->target->unlocked() == 0 &&
                    !f.session.remotePrincipal(),
                "Completion failed or granted authority");
        view->visible = false;
        f.step();
        require(f.session.decypher(h), "Hidden terminal task retired");
        view->visible = true;
        f.step();
        require(!f.session.decypher(h) && view->last.retired, "Visible terminal tick did not remove task");
        require(f.record() != before, "Target did not publish selected session RNG");
    }
    {
        Fixture f(root, data, base, font, "kernel-order", "trace-order");
        f.buy();
        f.connect();
        const auto h = f.launch();
        auto view = std::make_shared<View>();
        f.session.attachDecypher(h, view);
        f.session.tasks()->select(h);
        SessionRandom expected(f.session.state()->randomSeed);
        expected.draw(0, INT32_MAX);
        expected.draw(0, INT32_MAX);
        f.session.targetDecypher(h);
        require(f.session.state()->randomSeed == expected.state() && f.session.decypher(h)->required == 20,
                "Target and selected trace draws were not ordered");
    }
    for (const auto name : {"target-error", "late-error", "early"}) {
        Fixture f(root, data, base, font, std::string("kernel-") + name, name);
        f.buy();
        f.connect();
        const auto h = f.launch();
        auto view = std::make_shared<View>();
        f.session.attachDecypher(h, view);
        f.session.tasks()->select(h);
        const auto before = f.record();
        if (std::string_view(name) == "target-error") {
            rejects([&] { f.session.targetDecypher(h); });
            require(!f.session.decypher(h) && f.record() == before && view->target->unlocked() == 420,
                    "Failed target accepted RNG/trace/cells");
            continue;
        }
        f.session.targetDecypher(h);
        const auto after = f.record();
        if (std::string_view(name) == "late-error") {
            rejects([&] { f.step(); });
            require(!f.session.decypher(h) && f.record() == after && view->target->unlocked() == 420,
                    "Failed work accepted cell or world changes");
        } else {
            f.step();
            require(f.session.decypher(h)->phase == DecypherPhase::Finished &&
                        view->target->unlocked() == 420,
                    "C++ inferred cells from custom completion");
            auto scope = f.session.openCypherTarget(view->target);
            require(!f.session.prepareCypherAuthentication(scope), "Incomplete custom grid authenticated");
        }
    }
    for (const auto name :
         {"throw-target", "close-target", "replace-target", "reset-target", "throw-work", "close-work",
          "replace-work", "mutate-cells", "reset-work", "wrong-page", "hidden-wrong-page"}) {
        Fixture f(root, data, base, font, std::string("kernel-") + name);
        f.buy();
        f.connect();
        const auto h = f.launch();
        auto view = std::make_shared<View>();
        f.session.attachDecypher(h, view);
        f.session.tasks()->select(h);
        const bool targeting = std::string_view(name).ends_with("target");
        if (!targeting)
            f.session.targetDecypher(h);
        const auto before = f.record();
        const auto grid = view->target;
        const auto cells = grid->unlocked();
        if (std::string_view(name) == "wrong-page" || std::string_view(name) == "hidden-wrong-page") {
            view->target.reset();
            view->visible = std::string_view(name) != "hidden-wrong-page";
            f.step();
            if (std::string_view(name) == "hidden-wrong-page") {
                require(f.session.decypher(h), "Hidden wrong-page task retired");
                view->visible = true;
                f.step();
            }
            require(!f.session.decypher(h) && f.record() == before,
                    "Wrong-page retirement changed world or retained task");
            continue;
        }
        view->preflight = [&, name](const auto &) {
            const std::string_view key(name);
            if (key.starts_with("throw"))
                throw std::runtime_error("Synthetic frame failure");
            if (key.starts_with("close"))
                view->visible = false;
            if (key.starts_with("replace"))
                view->target = std::make_shared<Grid>();
            if (key == "mutate-cells")
                grid->model.lockRandom();
            if (key.starts_with("reset"))
                f.session.reset();
        };
        if (targeting)
            rejects([&] { f.session.targetDecypher(h); });
        else
            rejects([&] { f.step(); });
        if (std::string_view(name).starts_with("reset")) {
            require(!f.session.state() && !f.session.tasks(), "Reset session resumed old task work");
            continue;
        }
        require(!f.session.decypher(h) && f.record() == before &&
                    grid->unlocked() == cells - (std::string_view(name) == "mutate-cells" ? 1 : 0),
                "Failed preflight accepted task world/cells");
    }
    {
        Fixture f(root, data, base, font, "kernel-wait-for-grid", "wait-for-grid");
        f.buy();
        f.connect();
        const auto task = f.launch();
        auto view = std::make_shared<View>();
        const auto grid = std::move(view->target);
        f.session.attachDecypher(task, view);
        f.session.tasks()->select(task);
        const auto before = f.record();
        f.session.targetDecypher(task);
        require(f.session.decypher(task) && f.session.decypher(task)->phase == DecypherPhase::Idle &&
                    f.session.tasks()->selected() == task && view->published == 0 && f.record() == before,
                "Replacement did not defer attachment");
        view->target = grid;
        f.session.targetDecypher(task);
        require(f.session.decypher(task) && f.session.decypher(task)->phase == DecypherPhase::Work && view->published == 1,
                "Replacement did not attach when the grid returned");
        const auto attached = f.record();
        view->target.reset();
        f.step();
        require(f.session.decypher(task) && f.session.decypher(task)->phase == DecypherPhase::Work && view->published == 1 &&
                    f.record() == attached,
                "Replacement did not keep the window idle while its grid was absent");
    }
    {
        Fixture f(root, data, base, font, "kernel-idle-update", "idle-update");
        f.buy();
        f.connect();
        const auto task = f.launch();
        auto view = std::make_shared<View>();
        f.session.attachDecypher(task, view);
        const auto before = f.record();
        rejects([&] { f.step(); });
        require(!f.session.decypher(task) && view->published == 0 && f.record() == before,
                "Invalid window update published before attachment");
    }
    {
        Fixture f(root, data, base, font, "kernel-memory");
        f.buy();
        const auto h = f.launch();
        auto view = std::make_shared<View>();
        f.session.attachDecypher(h, view);
        f.session.tasks()->select(h);
        const auto *file = f.session.state()->gateway.files.atMemory(0);
        auto click = f.session.prepareGatewayFileTarget({file->id, 0});
        require(click.outcome() == FileTargetOutcome::Ignored, "Decypher did not ignore a file target");
        f.session.commitFileTarget(click);
        require(!f.session.tasks()->selected() && f.session.decypher(h)->phase == DecypherPhase::Idle,
                "Wrong target selected or started Decypher");
    }
    std::cout << "Purchased Decypher lifecycle, current-page/RNG/cell "
                 "publication and rollback passed\n";
}
struct Tour {
    SDL_Renderer &renderer;
    SDL_Window &window;
    Desktop &desktop;
    std::uint32_t now = 1000;
    std::shared_ptr<Button> button(std::string_view id) {
        auto b = desktop.buttons().get(id);
        if (!b)
            throw std::runtime_error("Missing " + std::string(id) + ": " +
                                     desktop.takeError().value_or("no error"));
        return b;
    }
    void advance(unsigned ms) {
        desktop.update(now += ms);
        desktop.draw();
        check(SDL_RenderPresent(&renderer));
        (void)desktop.takeSoundCommands();
    }
    void click(std::string_view id) {
        const auto b = button(id);
        float x, y;
        check(SDL_RenderCoordinatesToWindow(&renderer, b->bounds.x + 1.f, b->bounds.y + 1.f, &x, &y));
        SDL_Event e{};
        e.type = SDL_EVENT_MOUSE_MOTION;
        e.motion.windowID = SDL_GetWindowID(&window);
        e.motion.x = x;
        e.motion.y = y;
        desktop.event(e, ++now);
        e = {};
        e.type = SDL_EVENT_MOUSE_BUTTON_UP;
        e.button.windowID = SDL_GetWindowID(&window);
        e.button.button = SDL_BUTTON_LEFT;
        e.button.x = x;
        e.button.y = y;
        desktop.event(e, ++now);
        (void)desktop.takeSoundCommands();
    }
    void text(const char *id, const char *value) {
        click(id);
        SDL_Event e{};
        e.type = SDL_EVENT_KEY_DOWN;
        e.key.windowID = SDL_GetWindowID(&window);
        e.key.key = SDLK_ESCAPE;
        desktop.event(e, ++now);
        e = {};
        e.type = SDL_EVENT_TEXT_INPUT;
        e.text.windowID = SDL_GetWindowID(&window);
        e.text.text = value;
        desktop.event(e, ++now);
    }
    void reload(const fs::path &pack, const char *manifest) {
        fs::copy_file(pack / manifest, pack / "manifest.json", fs::copy_options::overwrite_existing);
        SDL_Event event{};
        event.type = SDL_EVENT_KEY_DOWN;
        event.key.key = SDLK_F5;
        event.key.windowID = SDL_GetWindowID(&window);
        desktop.event(event, ++now);
    }
    void capture(const fs::path &file) {
        desktop.draw();
        auto pixels = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>(
            SDL_RenderReadPixels(&renderer, nullptr), SDL_DestroySurface);
        check(bool(pixels));
        check(SDL_SaveBMP(pixels.get(), path(file).c_str()));
    }
    void connect(GameSession &session, std::string_view address) {
        const auto &links = session.state()->links;
        const auto link = std::ranges::find(links, address);
        require(link != links.end(), "Missing service link");
        click("linksscreen_link " + std::to_string(link - links.begin()));
        for (unsigned i = 0; i < 18 && desktop.buttons().get("dialler.number"); ++i)
            advance(110);
    }
    void disconnect() {
        click("worldmap_connect");
        click("disconnectedscreen_click 0 127.0.0.1");
        advance(1100);
    }
    void hide(TaskHandle task) {
        // Exercise native RemoveInterface's registration boundary without adding
        // a player-facing hide control that the retail Decypher does not have.
        const auto suffix = " " + std::to_string(task.instance);
        for (const auto *name : {"title", "border", "progress", "close"})
            desktop.buttons().remove("decypher_" + std::string(name) + suffix);
        advance(0);
    }
    void buy(GameSession &session) {
        connect(session, "128.185.0.8");
        click("useridscreen_code 0");
        advance(5000);
        click("useridscreen_proceed");
        advance(1500);
        require(session.permitsRemote(RemoteOperation::PurchaseSoftware), "Market login was denied");
        click("menuscreentext 2 6 128.185.0.8");
        advance(1100);
        std::string row;
        for (const auto &item : desktop.buttons().drawing())
            if (item.button->id().starts_with("SWsale ") && item.button->caption.starts_with("Decypher"))
                row = item.button->id();
        require(!row.empty(), "Market lost Decypher");
        const auto balance = session.state()->account.balance;
        click(row);
        click("swsales_accept");
        advance(1100);
        require(session.state()->account.balance == balance - 3000 &&
                    std::ranges::any_of(session.state()->gateway.files.entries(),
                                        [](const auto &f) {
                                            return f && f->data.title == "Decypher" && f->data.version == 1;
                                        }),
                "Actual market did not purchase Decypher v1");
        disconnect();
    }
    TaskHandle launch(GameSession &session) {
        click("hud_software");
        advance(600);
        click("hud_swmenu 4");
        advance(500);
        std::string id;
        for (const auto &row : desktop.buttons().drawing())
            if (row.button->id().starts_with("hud_software ") && row.button->caption.starts_with("Decypher"))
                id = row.button->id();
        require(!id.empty(), "Purchased Decypher is absent from launcher");
        click(id);
        const auto h = session.tasks()->first("Decypher");
        require(bool(h), "Desktop did not launch Decypher");
        return h;
    }
};
void reloadWorkingGrid(Tour &tour, Fixture &f, TaskHandle task, const fs::path &pack) {
    auto &desktop = tour.desktop;
    auto &session = f.session;
    const auto work = *session.decypher(task);
    const auto record = f.record();
    const auto epoch = session.remoteAccessEpoch();
    const auto old = desktop.currentCypher()->decypherGrid();
    const auto cells = old->unlocked();
    const auto previous = tour.button("cypherscreen_cypher");
    const auto pending = old->prepareLocks(CypherGrid::cellCount);
    require(work.phase == DecypherPhase::Work && cells && cells < CypherGrid::cellCount && pending->current(),
            "Expected a partly locked live grid");
    tour.reload(pack, "replacement.json");
    const auto grid = desktop.currentCypher()->decypherGrid();
    const auto control = tour.button("matrix_grid");
    require(!old->active() && !pending->current() && !desktop.buttons().contains(previous) &&
                grid->active() && grid->anchor() == DecypherPosition{160, 370} && grid->unlocked() == cells,
            "Cypher reload lost progress, retained old controls or missed the new anchor");
    const auto reject = [&](const char *manifest, const char *reason) {
        tour.reload(pack, manifest);
        require(desktop.takeError().value_or("").find(reason) != std::string::npos && desktop.messages().visible() &&
                    !desktop.buttons().get("trial") && !desktop.buttons().get("extra") &&
                    desktop.buttons().contains(control) && grid->active(),
                "Invalid surface retired the working grid or leaked controls");
        tour.click("msgbox_close");
    };
    reject("missing.json", "Missing drawing surface");
    reject("duplicate.json", "Duplicate drawing surface");
    reject("outside.json", "Region exceeds");
    reject("slide.json", "Slide requires");
    tour.click("matrix_skip");
    require(desktop.takeError().value_or("").find("Invalid cypher command") != std::string::npos,
            "Cypher accepted a sibling challenge command");
    tour.click("matrix_check");
    tour.click("decypher_progress " + std::to_string(task.instance));
    require(session.tasks()->selected() == task, "Could not select the active task after reload");
    tour.click("matrix_grid");
    require(grid->active() && grid->unlocked() == cells && !session.tasks()->selected() &&
                session.decypher(task) && *session.decypher(task) == work && session.remoteAccessEpoch() == epoch &&
                !session.remotePrincipal() && f.record() == record,
            "Reload or early Proceed changed work, cells, access, world or RNG");
}

void gridDrawing(SDL_Renderer &renderer, const CatalogLoginData &shared, GameSession &session) {
    ButtonManager buttons;
    MessageBox messages(shared.data, buttons, shared.assets->fonts, *shared.content, "en", 1024,
                        768);
    double time = 0;
    auto page =
        std::make_unique<HighSecurityPage>(renderer, shared, buttons, messages, session, *session.state(),
                                           HighSecurityPage::Kind::Cypher, 0, 42, [&] { return time; });
    page->start();
    const auto before = *session.state();
    page->lockCypher(420);
    const SDL_Rect clip{5, 6, 700, 600};
    check(SDL_SetRenderClipRect(&renderer, &clip));
    page->draw();
    SDL_Rect after{};
    check(SDL_GetRenderClipRect(&renderer, &after));
    require(after.x == clip.x && after.y == clip.y && after.w == clip.w && after.h == clip.h,
            "Cypher drawing leaked clip state");
    const auto pixel = [&](int x, int y) {
        auto surface = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>(
            SDL_RenderReadPixels(&renderer, nullptr), SDL_DestroySurface);
        check(bool(surface));
        std::uint8_t r, g, b, a;
        check(SDL_ReadSurfacePixel(surface.get(), x, y, &r, &g, &b, &a));
        return Rgb{r, g, b};
    };
    auto p = pixel(62, 134);
    require(p.r == 255 && p.g == 255 && p.b == 255, "Fresh locked cells lost their bright quad");
    for (unsigned i = 1; i <= 9; ++i) {
        time = i * 100.;
        page->update(static_cast<std::uint32_t>(time));
        if (i == 5) {
            page->draw();
            const auto shade = pixel(62, 134).r;
            const auto retired = page->presentation();
            page->reload(*shared.content, 501);
            time = 575.;
            page->update(575);
            page->draw();
            require(!retired->active() && page->unlocked() == 0 && pixel(62, 134).r == shade,
                    "Reload reset the grid, kept the old proof or admitted a cycle at 75 ms");
        }
    }
    page->draw();
    p = pixel(62, 134);
    require(p.r == 51 && p.g == 51 && p.b == 51,
            "Locked-cell countdown did not reach native dark brightness");
    require(session.state()->sameWorld(before), "Cypher UI draws/locks consumed saved gameplay state");
    auto proof = page->presentation();
    auto old = buttons.get("cypherscreen_cypher");
    page.reset();
    require(!proof->active() && !buttons.contains(old), "Retained page proof kept retired controls active");
    check(SDL_SetRenderClipRect(&renderer, nullptr));
}

void ui(SDL_Renderer &renderer, SDL_Window &window, const fs::path &root, const fs::path &data,
        const fs::path &base, const fs::path &font, const fs::path &retail, bool restart) {
    if (!restart) {
        Fixture f(root, data, base, font, "ui-initial", {}, retail);
        f.buy();
        const auto h = f.launch();
        ButtonManager buttons;
        auto view = makeDecypherPanel(
            renderer, *f.shared, buttons, f.session, h, 0, "hacker-elite:decypher-window",
            [] { return std::shared_ptr<DecypherGrid>{}; },
            [&](const ContentSet &, TaskWindowAction action) {
                return action == TaskWindowAction::Close && f.session.tasks()->remove(h, TaskRetirement::Closed);
            }, [](std::string_view phase) { return phase == "decypher"; });
        const auto suffix = " " + std::to_string(h.instance);
        const auto title = buttons.get("decypher_title" + suffix),
                   progress = buttons.get("decypher_progress" + suffix);
        require(title->bounds.x == 265 && title->bounds.y == 450 && progress->bounds.y == 450 &&
                    progress->bounds.w == 120,
                "Native initial control geometry differs");
        buttons.activate("decypher_close" + suffix);
        view->update(1, false);
        require(!f.session.decypher(h) && !buttons.contains(title), "Close did not retire task and controls");
    }
    const auto names = restart ? std::vector<std::string>{"default", "custom", "partial"}
                               : std::vector<std::string>{"default", "custom",     "partial",
                                                          "early",   "fill-early", "bad-caption", "panel-reload"};
    for (const auto &name : names) {
        const bool reloadingPanel = name == "panel-reload";
        if (reloadingPanel && !retail.empty()) continue;
        const auto pack = (name == "default" || name == "partial" || reloadingPanel) ? "" : name;
        Fixture f(root, data, base, font, "ui-" + name, pack, retail, restart);
        if (reloadingPanel) f.shared->developmentPacks = {base, root / "decypher-panel-reload"};
        if (!restart)
            f.buy();
        Desktop desktop(renderer, *f.shared, f.session, *f.session.state(), 0, Desktop::Entry::Restored);
        desktop.start(0);
        Tour t{renderer, window, desktop};
        if (restart)
            require(!f.session.remoteIdentity() && !f.session.state()->connected &&
                        f.session.tasks()->snapshot().empty(),
                    "Restore recreated task or remote authority");
        t.click("okbutton 0 0 127.0.0.1");
        t.advance(1100);
        const auto link = std::ranges::find(f.session.state()->links, Test::companyInternal);
        t.click("linksscreen_link " + std::to_string(link - f.session.state()->links.begin()));
        for (unsigned i = 0; i < 18 && desktop.buttons().get("dialler.number"); ++i)
            t.advance(110);
        t.click(std::string("messagescreen_click 1 ") + Test::companyInternal);
        if (restart) {
            const auto &requirements = *f.session.state()->findComputer(Test::companyInternal)->highSecurity;
            require(requirements[0].security == (name == "partial" ? 4 : 10) &&
                        requirements[1].security == 10,
                    "Restore lost canonical partial/final levels");
            t.click("highsecurity_systemtitle 1");
            require(desktop.currentCypher()->unlocked() == 420 && f.session.tasks()->snapshot().empty(),
                    "Restore recreated transient cells or task");
            continue;
        }
        t.click("highsecurity_systemtitle 0");
        t.text("useridscreen_name", "readonly");
        t.text("useridscreen_code", "ro");
        t.click("useridscreen_proceed");
        t.click("highsecurity_systemtitle 1");
        if (name == "default" && retail.empty()) gridDrawing(renderer, *f.shared, f.session);
        auto h = t.launch(f.session);
        const auto suffix = " " + std::to_string(h.instance);
        const bool replacementPanel = name == "custom" && retail.empty();
        const auto progress = t.button("decypher_progress" + suffix);
        require(progress->bounds.w == 120 && progress->caption == (replacementPanel ? "Pick a panel" : "Select target"),
                "Initial selected Decypher controls differ");
        t.click("decypher_border" + suffix);
        require(f.session.tasks()->selected() == h, "Border did not select Decypher");
        std::optional<Test::InspectionScenario> panel;
        if (reloadingPanel) panel.emplace(renderer, window, root, "decypher_panel_reload.lua");
        const auto inspect = [&](const Test::InspectionScenario &scenario, const std::string &phase) {
            const auto before = *f.session.decypher(h);
            const auto selected = f.session.tasks()->selected();
            const auto grid = desktop.currentCypher()->decypherGrid();
            const auto cells = desktop.currentCypher()->unlocked();
            const auto record = f.record();
            t.now = scenario(phase, desktop, *f.shared, t.now, {
                {"instance", {}, ScriptKind::String, [&](auto) { return std::to_string(h.instance); }},
                {"selected", {}, ScriptKind::Boolean, [&](auto) { return f.session.tasks()->selected() == h; }},
                {"pause", {ScriptKind::Boolean}, ScriptKind::Nil, [&](auto args) -> ScriptValue {
                    f.session.state()->speed = std::get<bool>(args[0]) ? 0 : 1;
                    return {};
                }},
                {"same_work", {}, ScriptKind::Boolean, [&](auto) {
                    return f.session.decypher(h) && *f.session.decypher(h) == before &&
                           f.session.tasks()->selected() == selected && f.record() == record &&
                           desktop.currentCypher()->decypherGrid() == grid && desktop.currentCypher()->unlocked() == cells;
                }},
            });
        };
        if (panel) {
            inspect(*panel, "following");
            inspect(*panel, "replace_follow");
        }
        const auto before = f.record();
        t.click("cypherscreen_cypher");
        if (name == "bad-caption") {
            require(desktop.messages().visible() && !f.session.decypher(h) &&
                        desktop.currentCypher()->unlocked() == 420 && f.record() == before,
                    "Failed caption accepted target RNG/trace/cells");
            continue;
        }
        require(f.session.decypher(h)->phase == DecypherPhase::Work && !f.session.tasks()->selected() &&
                    f.session.security()->progress.tracing,
                "Desktop target did not publish work/trace/drop selection");
        const auto title = t.button("decypher_title" + suffix);
        const auto launch = title->bounds;
        const auto sample = replacementPanel ? 101u : 100u;
        t.advance(sample);
        if (replacementPanel) {
            const auto expected = [sample](int from, int to) {
                return static_cast<int>(std::lerp(double(from), double(to), sample / 1250.0));
            };
            const PanelMotion legacy({launch.x, launch.y}, {130, 380}, 0, 1250, PanelMotion::Sampling::FloatRate);
            const auto previous = legacy.position(sample);
            require(previous.x != expected(launch.x, 130) || previous.y != expected(launch.y, 380),
                    "Decypher fixture did not distinguish the replacement profile");
            require(title->bounds.x == expected(launch.x, 130) && title->bounds.y == expected(launch.y, 380),
                    "Decypher did not sample the replacement motion profile");
        }
        if (name == "early") {
            require(f.session.decypher(h)->phase == DecypherPhase::Finished &&
                        desktop.currentCypher()->unlocked() == 420,
                    "Custom completion inferred cells");
            t.click("cypherscreen_proceed");
            require(desktop.currentCypher() && !f.session.remotePrincipal(),
                    "Custom early completion bypassed authentication");
            continue;
        }
        require(f.session.decypher(h)->completed > 0 && desktop.currentCypher()->unlocked() < 420 &&
                    t.button("decypher_title" + suffix)->bounds.x != 130,
                "Work waited for movement or lost cells");
        if (panel) {
            inspect(*panel, "moving");
            inspect(*panel, "selection_reaction");
            t.advance(300);
            inspect(*panel, "approaching");
            t.advance(600);
            inspect(*panel, "landed");
            inspect(*panel, "rejected");
            f.session.state()->speed = 0;
            inspect(*panel, "dismissal");
            t.click("decypher_dismiss" + suffix);
            require(!f.session.decypher(h) && !desktop.buttons().get("svb_priority 0"),
                    "Reloaded Decypher did not close");
            f.session.state()->speed = 1;
            h = t.launch(f.session);
            const auto freshSuffix = " " + std::to_string(h.instance);
            t.click("decypher_border" + freshSuffix);
            t.advance(1);
            f.session.state()->speed = 0;
            t.click("cypherscreen_cypher");
            t.advance(25);
            inspect(*panel, "default_reselection");
            t.click("decypher_dismiss" + freshSuffix);
            require(!f.session.decypher(h), "Reselected Decypher did not close");
            continue;
        }
        t.capture(root / (name + "-work.bmp"));
        if (name == "fill-early") {
            require(f.session.decypher(h)->phase == DecypherPhase::Work &&
                        desktop.currentCypher()->unlocked() == 0,
                    "Custom early cells did not preserve ongoing work");
            const auto state = *f.session.decypher(h);
            const auto old = desktop.currentCypher()->decypherGrid();
            f.session.state()->speed = 0;
            t.click("cypherscreen_proceed");
            t.click("highsecurity_systemtitle 1");
            require(!old->active() && desktop.currentCypher()->unlocked() == 420,
                    "Same-class replacement retained old grid");
            f.session.state()->speed = 1;
            t.advance(100);
            require(f.session.decypher(h)->completed > state.completed &&
                        f.session.decypher(h)->required == state.required &&
                        desktop.currentCypher()->unlocked() == 0,
                    "Same-class UI replacement restarted or retired work");
        }
        t.advance(700);
        if (name != "fill-early") {
            t.advance(replacementPanel ? 448 : 199);
            require(t.button("decypher_title" + suffix)->bounds.x != 130 ||
                        t.button("decypher_title" + suffix)->bounds.y != 380,
                    "Target movement finished before its selected duration");
            t.advance(1);
        } else {
            t.advance(200);
        }
        require(t.button("decypher_title" + suffix)->bounds.x == 130 &&
                    t.button("decypher_title" + suffix)->bounds.y == 380 &&
                    progress->bounds.x == (replacementPanel ? 162 : 150) &&
                    progress->bounds.y == (replacementPanel ? 383 : 381),
                "Native target movement endpoint differs");
        require(t.button("decypher_progress" + suffix)->caption ==
                    (replacementPanel ? "Analyse vérifiée" : name == "custom" ? "Décodage" : "Decyphering..."),
                "Caption reveal lost selected text");
        const auto work = *f.session.decypher(h);
        const auto seed = f.session.state()->randomSeed;
        t.click("decypher_progress" + suffix);
        require(f.session.tasks()->selected() == h, "Progress did not reselect Decypher");
        t.click("cypherscreen_cypher");
        require(!f.session.tasks()->selected() && *f.session.decypher(h) == work &&
                    f.session.state()->randomSeed == seed,
                "Retargeting a working task changed work or RNG");
        if (name == "partial") {
            f.session.save(*f.shared->sessions, *f.shared->content);
            continue;
        }
        const bool reload = name == "custom" && retail.empty();
        if (reload) reloadWorkingGrid(t, f, h, root / "matrix");
        for (unsigned i = 0;
             i < 100 && f.session.decypher(h) && f.session.decypher(h)->phase != DecypherPhase::Finished; ++i)
            t.advance(100);
        require(f.session.decypher(h) && f.session.decypher(h)->phase == DecypherPhase::Finished &&
                    desktop.currentCypher()->unlocked() == 0 && !f.session.remotePrincipal(),
                "Decypher did not finish cells separately from authority");
        t.capture(root / (name + "-complete.bmp"));
        const auto proof = desktop.currentCypher()->presentation();
        t.click(reload ? "matrix_check" : "cypherscreen_proceed");
        require(!proof->active() && !desktop.currentCypher() && !f.session.remotePrincipal(),
                "Child return granted full authority");
        t.click("highsecurity_proceed");
        require(f.session.remotePrincipal() && f.session.remotePrincipal()->security == 4 &&
                    f.session.state()->highSecurityHacks == 1,
                "Final entry lost readonly aggregation/score");
        t.advance(100);
        require(!f.session.decypher(h) && !desktop.buttons().get("decypher_title" + suffix),
                "Terminal task or controls survived visible tick");
        t.click("worldmap_connect");
        require(!f.session.state()->connected, "Entry did not disconnect");
        if (name != "fill-early")
            f.session.save(*f.shared->sessions, *f.shared->content);
        require(!desktop.takeError(), "Desktop Decypher flow left an error");
    }
    std::cout << (restart ? "Fresh restore keeps canonical levels without "
                            "tasks/cells/grants or writes\n"
                          : "Desktop purchased Decypher, motion, custom policy, "
                            "preflight rollback and "
                            "two-part entry passed\n");
}
void acceptance(SDL_Renderer &renderer, SDL_Window &window, const fs::path &root, const fs::path &data,
                const fs::path &base, const fs::path &font, const fs::path &retail) {
    for (const auto &pack : {std::string{}, std::string{"fill-early"}}) {
        Fixture f(root, data, base, font, "acceptance-" + (pack.empty() ? "default" : pack), pack, retail);
        Desktop desktop(renderer, *f.shared, f.session, *f.session.state(), 0, Desktop::Entry::Restored);
        desktop.start(0);
        Tour t{renderer, window, desktop};
        t.click("okbutton 0 0 127.0.0.1");
        t.advance(1100);
        t.buy(f.session);
        t.connect(f.session, Test::companyInternal);
        t.click(std::string("messagescreen_click 1 ") + Test::companyInternal);
        t.click("highsecurity_systemtitle 0");
        t.text("useridscreen_name", "readonly");
        t.text("useridscreen_code", "ro");
        t.click("useridscreen_proceed");
        t.click("highsecurity_systemtitle 1");
        const auto h = t.launch(f.session);
        const auto suffix = " " + std::to_string(h.instance);
        t.click("cypherscreen_cypher");
        t.advance(100);
        const auto work = *f.session.decypher(h);
        const auto cells = desktop.currentCypher()->unlocked();
        const auto random = f.session.state()->randomSeed;
        const auto old = t.button("decypher_progress" + suffix);
        t.hide(h);
        t.advance(300);
        require(*f.session.decypher(h) == work && desktop.currentCypher()->unlocked() == cells &&
                    f.session.state()->randomSeed == random && !desktop.buttons().contains(old),
                "Hidden controls advanced work/cells/RNG or retained registrations");
        t.click("svb_priority 0");
        const auto shown = t.button("decypher_progress" + suffix);
        require(shown != old && shown->caption == "Select target" && shown->bounds.w == 120 &&
                    shown->bounds.x == 285 && shown->bounds.y == 450 && *f.session.decypher(h) == work &&
                    desktop.currentCypher()->unlocked() == cells,
                "CPU recreation lost native controls or retained task work");
        t.click("svb_priority 0");
        require(t.button("decypher_progress" + suffix) == shown, "CPU click recreated a visible window");
        t.advance(100);
        require(f.session.decypher(h)->completed > work.completed && shown->caption == "Select target",
                "Recreated window restarted work or invented a working caption");
        t.hide(h);
        if (pack.empty()) {
            const auto state = *f.session.decypher(h);
            t.disconnect();
            t.connect(f.session, Test::companyInternal);
            require(f.session.decypher(h) && *f.session.decypher(h) == state &&
                        !desktop.buttons().get("decypher_progress" + suffix),
                    "Normal connection revealed or retired hidden work");
            t.click(std::string("messagescreen_click 1 ") + Test::companyInternal);
            require(desktop.buttons().get("decypher_progress" + suffix) && f.session.decypher(h),
                    "Page transition did not reveal work before admitted dispatch");
            t.advance(100);
            require(!f.session.decypher(h) && !desktop.buttons().get("decypher_progress" + suffix),
                    "Revealed work survived a non-cypher page");
        } else {
            const auto state = *f.session.decypher(h);
            const auto oldGrid = desktop.currentCypher()->decypherGrid();
            t.click("cypherscreen_proceed");
            require(bool(desktop.buttons().get("decypher_progress" + suffix)), "Child return failed to show task");
            t.click("highsecurity_systemtitle 1");
            require(!oldGrid->active() && desktop.currentCypher()->unlocked() == 420 &&
                        *f.session.decypher(h) == state,
                    "Same-ID return retained cells or restarted work");
            t.advance(100);
            require(desktop.currentCypher()->unlocked() == 0 &&
                        f.session.decypher(h)->completed > state.completed,
                    "Retained work did not target the new current grid");
            for (unsigned i = 0; i < 30 && f.session.decypher(h)->phase != DecypherPhase::Finished; ++i)
                t.advance(100);
            require(f.session.decypher(h)->phase == DecypherPhase::Finished, "Custom work failed to finish");
            t.hide(h);
            t.advance(300);
            require(f.session.decypher(h), "Hidden finished task retired");
            t.click("svb_priority 0");
            require(f.session.decypher(h) && desktop.buttons().get("decypher_progress" + suffix),
                    "CPU recreation retired finished work before dispatch");
            t.advance(100);
            require(!f.session.decypher(h) && !desktop.buttons().get("decypher_progress" + suffix),
                    "Visible finished tick retained task or controls");
            t.click("cypherscreen_proceed");
            t.click("highsecurity_proceed");
            require(f.session.remotePrincipal() && f.session.remotePrincipal()->security == 4 &&
                        f.session.state()->highSecurityHacks == 1,
                    "Hidden/revealed entry lost final authority");
        }
        require(!desktop.takeError() && !desktop.messages().visible(), "Acceptance left a controller error");
    }
    std::cout
        << "Actual market, CPU recreation, hidden/finished work, navigation and same-ID acceptance passed\n";
}
void run(const fs::path &root, const fs::path &data, const fs::path &base, const fs::path &font,
         const fs::path &mode, const fs::path &retail) {
    check(SDL_Init(SDL_INIT_VIDEO));
    struct Quit {
        ~Quit() { SDL_Quit(); }
    } quit;
    if (mode == "kernel") {
        kernel(root, data, base, font);
        return;
    }
    auto window = std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)>(
        SDL_CreateWindow("Decypher task", 1024, 768, 0), SDL_DestroyWindow);
    check(bool(window));
    auto renderer = std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)>(
        SDL_CreateRenderer(window.get(), nullptr), SDL_DestroyRenderer);
    check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(), 1024, 768, SDL_LOGICAL_PRESENTATION_LETTERBOX));
    if (mode == "acceptance")
        acceptance(*renderer, *window, root, data, base, font, retail);
    else
        ui(*renderer, *window, root, data, base, font, retail, mode == "restart");
}
} // namespace
#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
    SDL_SetMainReady();
#else
int main(int argc, char *argv[]) {
#endif
    try {
        if (argc != 6 && argc != 7)
            return 2;
        run(argv[1], argv[2], argv[3], argv[4], argv[5], argc == 7 ? fs::path(argv[6]) : fs::path{});
        return 0;
    } catch (const std::exception &why) {
        std::cerr << why.what() << '\n';
        return 1;
    }
}
