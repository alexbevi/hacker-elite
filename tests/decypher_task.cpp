// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/desktop.h"
#include "company_world_fixture.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include "ui/decypher_window.h"
#include <SDL3/SDL_main.h>
#include <algorithm>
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
        std::vector<char *> argv;
        for (auto &a : args)
            argv.push_back(a.data());
        shared = loadCatalogLogin(int(argv.size()), argv.data(), 1, true);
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
    for (const auto &[required, completed, width] :
         std::array{std::array{100, 17, 20}, std::array{7, 10, 171}, std::array{0, 1, INT32_MIN},
                    std::array{1, INT32_MAX, INT32_MIN}, std::array{100, -1, -1}})
        require(decypherProgressWidth({DecypherPhase::Work, required, completed}) == width,
                "Native progress geometry conversion differs");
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
    void capture(const fs::path &file) {
        desktop.draw();
        auto pixels = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>(
            SDL_RenderReadPixels(&renderer, nullptr), SDL_DestroySurface);
        check(bool(pixels));
        check(SDL_SaveBMP(pixels.get(), path(file).c_str()));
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
void ui(SDL_Renderer &renderer, SDL_Window &window, const fs::path &root, const fs::path &data,
        const fs::path &base, const fs::path &font, const fs::path &retail, bool restart) {
    if (!restart) {
        Fixture f(root, data, base, font, "ui-initial", {}, retail);
        f.buy();
        const auto h = f.launch();
        ButtonManager buttons;
        auto view = std::make_unique<DecypherWindow>(
            renderer, f.shared->data, *f.shared->content, "en", f.shared->assets->fonts, *f.shared->resources,
            buttons, f.session, h, 0, false, [] { return std::shared_ptr<DecypherGrid>{}; });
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
                                                          "early",   "fill-early", "bad-caption"};
    for (const auto &name : names) {
        const auto pack = (name == "default" || name == "partial") ? "" : name;
        Fixture f(root, data, base, font, "ui-" + name, pack, retail, restart);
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
        const auto h = t.launch(f.session);
        const auto suffix = " " + std::to_string(h.instance);
        require(t.button("decypher_progress" + suffix)->bounds.w == 120 &&
                    t.button("decypher_progress" + suffix)->caption == "Select target",
                "Initial native Decypher controls differ");
        t.click("decypher_border" + suffix);
        require(f.session.tasks()->selected() == h, "Border did not select Decypher");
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
        t.advance(100);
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
            t.advance(199);
            require(t.button("decypher_title" + suffix)->bounds.x != 130 ||
                        t.button("decypher_title" + suffix)->bounds.y != 380,
                    "Target movement finished before 1000 ms");
            t.advance(1);
        } else {
            t.advance(200);
        }
        require(t.button("decypher_title" + suffix)->bounds.x == 130 &&
                    t.button("decypher_title" + suffix)->bounds.y == 380 &&
                    t.button("decypher_progress" + suffix)->bounds.y == 381,
                "Native target movement endpoint differs");
        require(t.button("decypher_progress" + suffix)->caption ==
                    (name == "custom" ? "Décodage" : "Decyphering..."),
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
        for (unsigned i = 0;
             i < 100 && f.session.decypher(h) && f.session.decypher(h)->phase != DecypherPhase::Finished; ++i)
            t.advance(100);
        require(f.session.decypher(h) && f.session.decypher(h)->phase == DecypherPhase::Finished &&
                    desktop.currentCypher()->unlocked() == 0 && !f.session.remotePrincipal(),
                "Decypher did not finish cells separately from authority");
        t.capture(root / (name + "-complete.bmp"));
        t.click("cypherscreen_proceed");
        require(!desktop.currentCypher() && !f.session.remotePrincipal(),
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
    ui(*renderer, *window, root, data, base, font, retail, mode == "restart");
}
} // namespace
#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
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
