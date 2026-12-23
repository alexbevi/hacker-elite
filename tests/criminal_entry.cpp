// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/desktop.h"
#include "company_world_fixture.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include <SDL3/SDL_main.h>
#include <algorithm>
#include <iostream>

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
std::string utf8(const fs::path &p) {
    const auto s = p.u8string();
    return {s.begin(), s.end()};
}
struct Tour {
    SDL_Renderer &renderer;
    SDL_Window &window;
    Desktop &desktop;
    std::uint32_t now = 1000;
    std::shared_ptr<Button> button(std::string_view id) {
        auto b = desktop.buttons().get(id);
        if (!b)
            throw std::runtime_error("Missing control " + std::string(id) + ": " +
                                     desktop.takeError().value_or("no error"));
        return b;
    }
    void click(std::string_view id) {
        const auto b = button(id);
        float x, y;
        check(
            SDL_RenderCoordinatesToWindow(&renderer, float(b->bounds.x + 1), float(b->bounds.y + 1), &x, &y));
        SDL_Event e{};
        e.type = SDL_EVENT_MOUSE_MOTION;
        e.motion.windowID = SDL_GetWindowID(&window);
        e.motion.x = x;
        e.motion.y = y;
        desktop.event(e, ++now);
        e = {};
        e.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
        e.button.windowID = SDL_GetWindowID(&window);
        e.button.button = SDL_BUTTON_LEFT;
        e.button.x = x;
        e.button.y = y;
        desktop.event(e, ++now);
        e.type = SDL_EVENT_MOUSE_BUTTON_UP;
        desktop.event(e, ++now);
        (void)desktop.takeSoundCommands();
    }
    void reload(const fs::path &preview, const char *manifest) {
        fs::copy_file(preview / manifest, preview / "manifest.json", fs::copy_options::overwrite_existing);
        SDL_Event key{};
        key.type = SDL_EVENT_KEY_DOWN;
        key.key.windowID = SDL_GetWindowID(&window);
        key.key.key = SDLK_F5;
        desktop.event(key, ++now);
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
    void advance(std::uint32_t delta) {
        desktop.update(now += delta);
        desktop.draw();
        check(SDL_RenderPresent(&renderer));
        (void)desktop.takeSoundCommands();
    }
    void capture(const fs::path &p) {
        desktop.draw();
        auto image = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>(
            SDL_RenderReadPixels(&renderer, nullptr), SDL_DestroySurface);
        check(bool(image));
        check(SDL_SaveBMP(image.get(), utf8(p).c_str()));
    }
};
void gridDrawing(SDL_Renderer &renderer, const CatalogLoginData &shared, GameSession &session) {
    ButtonManager buttons;
    MessageBox messages(shared.data, buttons, shared.assets->fonts, shared.content->catalogs(), "en", 1024,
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
void run(const fs::path &root, const fs::path &data, const fs::path &base, const fs::path &font, bool restart,
         const fs::path &retail) {
    check(SDL_Init(SDL_INIT_VIDEO));
    struct Quit {
        ~Quit() { SDL_Quit(); }
    } quit;
    auto window = std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)>(
        SDL_CreateWindow("Criminal entry", 1024, 768, 0), SDL_DestroyWindow);
    check(bool(window));
    auto renderer = std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)>(
        SDL_CreateRenderer(window.get(), nullptr), SDL_DestroyRenderer);
    check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(), 1024, 768, SDL_LOGICAL_PRESENTATION_LETTERBOX));
    for (const auto &name : (restart || !retail.empty())
                                ? std::vector<std::string>{"default", "custom"}
                                : std::vector<std::string>{"default", "custom", "bad-status", "bad-menu", "empty", "voice", "adjust", "bad-adjust"}) {
        const bool custom = name == "custom";
        const bool preview = !restart && retail.empty() && name == "default";
        const auto checklist = root / "checklist";
        const auto home = root / (name + "-profiles");
        if (!restart)
            fs::create_directory(home);
        std::vector<std::string> args{"test",
                                      "--login",
                                      retail.empty() ? "macos" : "windows-linux",
                                      utf8(retail.empty() ? root : retail),
                                      utf8(data),
                                      utf8(base),
                                      "--profiles",
                                      utf8(home),
                                      "--fallback",
                                      utf8(font)};
        if (name != "default")
            args.insert(args.end(), {"--pack", utf8(root / name)});
        if (preview) args.insert(args.end(), {"--pack", utf8(checklist), "--dev-pack", utf8(base)});
        std::vector<char *> argv;
        for (auto &a : args)
            argv.push_back(a.data());
        auto shared = loadCatalogLogin(int(argv.size()), argv.data(), 1);
        OnboardingProfile profile;
        if (restart)
            require(shared->onboarding->load("Agent", profile).succeeded(), "Cannot restore entry profile");
        else {
            profile = {{"Agent", "entry-key-private"},
                       {3, true},
                       OnboardingProfile::Stage::GatewaySelected,
                       captureOnboardingIdentity(*shared->content)};
            require(shared->onboarding->create(profile).succeeded() &&
                        shared->onboarding->complete(profile).succeeded(),
                    "Cannot create entry profile");
            profile.stage = OnboardingProfile::Stage::GatewayConnected;
        }
        GameSession session;
        auto opening = prepareSession(
            *shared->sessions, *shared->content, profile,
            [&](ScriptCancellation token) {
                auto s = createSession(*shared->content, profile,
                                       Image{594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)},
                                       SessionRandom(12345), token);
                Test::addCompanyWorld(s);
                auto &c = s.companyWorld->computers[1];
                c.name = custom ? "Lua Criminal Store" : "Global Criminal Database";
                c.security = {0, 10, 9, {{1, name == "empty" ? 3 : 1, true}, {4, name == "empty" ? 7 : 1, true}}};
                c.loginDifficulty = 180;
                c.cypherDifficulty = 180;
                c.records = Test::accountRecords(
                    {{"admin", "admin-code", 1}, {"readwrite", "rw", 2}, {"readonly", "ro", 4}});
                c.records.append({{"Name", "Agent"}, {"Convictions", "None"}});
                s.criminal = SessionCriminalDatabase{Test::companyInternal};
                s.links.push_back(Test::companyInternal);
                s.account.balance = 50000;
                return s;
            },
            {}, nullptr, shared->resources->reader());
        session.publish(opening, *shared->content);
        session.state()->bootComplete = true;
        session.state()->speed = 1;
        if (!restart && name == "default") {
            auto route = session.prepareConnection({"127.0.0.1", "128.185.0.8"}, true, *shared->content);
            session.commitConnection(route);
            auto auth = session.prepareAuthentication("Agent", "entry-key-private");
            require(bool(auth), "Cannot enter the native software market");
            session.commitAuthentication(*auth);
            auto purchase = session.prepareSoftwarePurchase("password-breaker", 1, *shared->content);
            require(purchase.outcome() == SoftwarePurchaseOutcome::Purchased,
                    "Cannot buy the task-reveal fixture");
            session.commitSoftwarePurchase(purchase, *shared->content);
            auto back = session.prepareConnection({"127.0.0.1"}, false, *shared->content);
            session.commitConnection(back);
        }
        auto desktop = std::make_unique<Desktop>(*renderer, *shared, session, *session.state(), 0,
                                                 Desktop::Entry::Restored);
        desktop->start(0);
        Tour t{*renderer, *window, *desktop};
        if (restart)
            require(
                !session.remoteIdentity() && !session.state()->connected &&
                    session.state()->highSecurityHacks == 1 &&
                    session.state()->findComputer(Test::companyInternal)->highSecurity->front().security ==
                        10,
                "Restore recreated a grant or lost final reset/score");
        t.click("okbutton 0 0 127.0.0.1");
        t.advance(1100);
        const auto link = std::ranges::find(session.state()->links, Test::companyInternal);
        t.click("linksscreen_link " + std::to_string(link - session.state()->links.begin()));
        for (unsigned i = 0; i < 18 && desktop->buttons().get("dialler.number"); ++i)
            t.advance(110);
        require(t.button("messagescreen_maintitle")->caption ==
                    (custom ? "Lua Criminal Store" : "Global Criminal Database"),
                "Criminal connection inferred another server kind/title");
        if (!restart) {
            t.advance(2000);
            t.capture(root / (name + "-welcome.bmp"));
        }
        const auto beforeParent = *session.state();
        const auto beforeParentSecurity = session.security()->progress;
        t.click(std::string("messagescreen_click 1 ") + Test::companyInternal);
        if (name == "voice") {
            require(desktop->messages().visible() && !desktop->buttons().get("highsecurity_systemtitle 0") &&
                        desktop->buttons().get("messagescreen_maintitle") && !session.remoteIdentity() &&
                        session.state()->sameWorld(beforeParent) && session.security()->progress == beforeParentSecurity,
                    "Unsupported voice navigation fabricated cypher controls or published parent effects");
            continue;
        }
        if (name == "empty") {
            require(!desktop->buttons().get("highsecurity_systemtitle 0") && !session.remotePrincipal(),
                    "Known-empty requirements fabricated a row or grant");
            t.click("highsecurity_proceed");
            require(session.remotePrincipal() && session.remotePrincipal()->security == 1 &&
                        session.state()->highSecurityHacks == 1 && desktop->buttons().get("menuscreen_maintitle"),
                    "Empty custom parent cannot publish its selected final outcome");
            t.advance(1200);
            const auto security = std::string("menuscreentext 2 9 ") + Test::companyInternal;
            const auto before = *session.state();
            const auto epoch = session.remoteAccessEpoch();
            t.click(security);
            require(t.button("securityscreen_systemtitle 0")->caption == "Proxy" &&
                        t.button("securityscreen_systemlevel 0")->caption == "level 3" &&
                        t.button("securityscreen_systemtitle 1")->caption == "Monitor" &&
                        t.button("securityscreen_systemlevel 1")->caption == "level 7" &&
                        session.state()->sameWorld(before) && session.remoteAccessEpoch() == epoch,
                    "Criminal Security opened with the wrong rows or changed world/authority");
            t.capture(root / "security-settings.bmp");
            t.click("securityscreen_close");
            require(desktop->buttons().get(security) && !desktop->buttons().get("securityscreen_close"),
                    "Criminal Security did not return to its parent menu");
            continue;
        }
        require(t.button("highsecurity_systemtitle 0")->caption == "UserID / password verification" &&
                    t.button("highsecurity_systemtitle 1")->caption == "Elliptic-Curve Encryption Cypher",
                "Parent lost required order/captions");
        require(t.button("highsecurity_systemstatus 0")->caption == (custom ? "Ready é" : "Access denied"),
                "Parent did not use selected satisfaction/catalog facts");
        require(!desktop->buttons().get("highsecurity_back") &&
                    !desktop->buttons().get("cypherscreen_bypass"),
                "Entry added an unsupported Back/bypass control");
        if (restart)
            continue;
        const auto before = *session.state();
        const auto prior = t.button("highsecurity_proceed");
        t.click("highsecurity_proceed");
        if (name == "bad-adjust") {
            require(desktop->messages().visible() && desktop->buttons().contains(prior) &&
                        session.state()->sameWorld(before) && !session.remoteIdentity(),
                    "Failed status redraw published a custom denial");
            continue;
        }
        if (name == "adjust") {
            require(!desktop->buttons().contains(prior) && !session.remoteIdentity() &&
                        session.state()->highSecurityHacks == before.highSecurityHacks &&
                        session.state()->findComputer(Test::companyInternal)->highSecurity->front().security == 7 &&
                        t.button("highsecurity_systemstatus 0")->caption == "Access granted" &&
                        t.button("highsecurity_systemstatus 1")->caption == "Access denied",
                    "Custom denial did not publish its changed row and level together");
            continue;
        }
        require(desktop->buttons().contains(prior) && session.state()->sameWorld(before) && !session.remotePrincipal(),
                "Incomplete parent granted access or changed requirements");
        if (preview) {
            const auto epoch = session.remoteAccessEpoch();
            const auto row = t.button("highsecurity_systemtitle 0");
            const auto status = t.button("highsecurity_systemstatus 0");
            require(row->bounds.x == 30 && row->bounds.y == 140 && row->bounds.w == 300 &&
                        row->bounds.h == 25 && !row->tooltip.empty() && row->tooltip == status->tooltip,
                    "Challenge text moved its hit area or lost its tooltip");
            t.reload(checklist, "replacement.json");
            const auto review = t.button("review");
            require(!desktop->buttons().contains(row) && !desktop->buttons().contains(status) &&
                        review->caption == "Access denied", "Challenge replacement lost current status");
            t.click("missing");
            require(desktop->takeError().value_or("").find("Unavailable security challenge") != std::string::npos &&
                        desktop->buttons().contains(review), "Replacement opened an unavailable child");
            t.click("finish");
            const auto denied = t.button("review");
            require(denied->caption == "Access denied" && !session.remotePrincipal(),
                    "Custom Proceed bypassed a missing challenge");
            t.reload(checklist, "invalid.json");
            require(desktop->takeError().value_or("").find("Rejected layout") != std::string::npos &&
                        desktop->buttons().contains(denied) && !desktop->buttons().get("partial") &&
                        session.state()->sameWorld(before) && session.remoteAccessEpoch() == epoch,
                    "Invalid challenge reload disturbed the accepted page or authority");
            t.click("msgbox_close");
        }
        if (name == "default") {
            const auto launched = session.runInstalledSoftware("Password_Breaker", 1, *shared->content, "en");
            require(bool(launched), "Cannot launch purchased reveal task");
            const auto handle = *launched;
            t.advance(1);
            require(!desktop->buttons().get("passwordbreaker " + std::to_string(handle.instance)),
                    "Hidden task unexpectedly acquired a window before navigation");
            t.click(preview ? "review" : "highsecurity_systemtitle 0");
            require(bool(desktop->buttons().get("passwordbreaker " + std::to_string(handle.instance))),
                    "Remote transition did not reveal hidden tasks before dispatch");
            session.tasks()->remove(handle);
            t.advance(1);
        } else
            t.click("highsecurity_systemtitle 0");
        t.capture(root / (name + "-userid.bmp"));
        t.text("useridscreen_name", "readonly");
        t.text("useridscreen_code", "wrong");
        t.click("useridscreen_proceed");
        require(bool(desktop->buttons().get("useridscreen_name")) && !session.remoteIdentity(),
                "Bad password left the child or granted identity");
        t.text("useridscreen_code", "ro");
        const auto preReturn = *session.state();
        t.click("useridscreen_proceed");
        if (name == "bad-status") {
            require(desktop->messages().visible() && desktop->buttons().get("useridscreen_name") &&
                        !desktop->buttons().get("highsecurity_maintitle") &&
                        session.state()->sameWorld(preReturn) && !session.remoteIdentity(),
                    "Failed parent view leaked child identity, trace or controls");
            continue;
        }
        require(session.remoteIdentity() && !session.remotePrincipal() &&
                    session.state()->findComputer(Test::companyInternal)->highSecurity->front().security == 4,
                "UserID return bypassed the parent or lost its partial identity");
        if (preview) {
            const auto accepted = t.button("review");
            const auto returned = *session.state();
            const auto epoch = session.remoteAccessEpoch();
            require(accepted->caption == "Access granted", "Child return lost the replacement or satisfied row");
            t.reload(checklist, "original.json");
            require(!desktop->buttons().contains(accepted) && session.state()->sameWorld(returned) &&
                        session.remoteAccessEpoch() == epoch && session.remoteIdentity() && !session.remotePrincipal() &&
                        t.button("highsecurity_systemstatus 0")->caption == "Access granted",
                    "Restoring the default page altered the partial identity");
        }
        t.click("highsecurity_systemstatus 1");
        auto *cypher = desktop->currentCypher();
        require(cypher && cypher->unlocked() == 420, "New cypher inherited cells or no view was installed");
        t.capture(root / (name + "-cypher-unlocked.bmp"));
        t.click("cypherscreen_cypher");
        require(cypher->unlocked() == 420, "Clicking an untargeted grid locked cells");
        t.click("cypherscreen_proceed");
        require(desktop->currentCypher() && !session.remotePrincipal(), "Unfinished cypher left its child");
        if (name == "default" && retail.empty())
            gridDrawing(*renderer, *shared, session);
        auto source = cypher->presentation();
        auto oldGrid = t.button("cypherscreen_cypher");
        cypher->lockCypher(420);
        t.capture(root / (name + "-cypher.bmp"));
        t.click("cypherscreen_proceed");
        require(!source->active() && !desktop->buttons().contains(oldGrid),
                "Old cypher scope/controls survived return");
        if (name == "default") {
            t.click("highsecurity_systemtitle 1");
            cypher = desktop->currentCypher();
            require(cypher && cypher->unlocked() == 420 && t.button("cypherscreen_cypher") != oldGrid &&
                        !source->active(),
                    "Reopened cypher reused the old grid or scope");
            require(session.state()->findComputer(Test::companyInternal)->highSecurity->back().security == 1,
                    "Fresh grid reset captured challenge progress");
            cypher->lockCypher(420);
            t.click("cypherscreen_proceed");
        }
        const auto preFinal = *session.state();
        t.capture(root / (name + "-parent.bmp"));
        t.click("highsecurity_proceed");
        if (name == "bad-menu") {
            require(desktop->messages().visible() && desktop->buttons().get("highsecurity_proceed") &&
                        !desktop->buttons().get("menuscreen_maintitle") &&
                        session.state()->sameWorld(preFinal) && !session.remotePrincipal(),
                    "Failed menu preflight published a grant, reset or score");
            continue;
        }
        t.advance(1200);
        require(session.remotePrincipal() && session.remotePrincipal()->security == (custom ? 2 : 4) &&
                    session.state()->highSecurityHacks == 1,
                "Final Proceed lost selected aggregate/count");
        t.click(std::string("menuscreentext 2 9 ") + Test::companyInternal);
        require(!desktop->buttons().get("securityscreen_close") && !desktop->messages().visible(),
                "Criminal Security opened without administrator access");
        const auto logs = std::string("menuscreentext 1 6 ") + Test::companyInternal;
        t.click(logs);
        require(!desktop->messages().visible() && bool(desktop->buttons().get("logscreen_close")) == custom,
                "Menu ignored selected operation permissions or failed to open supported Logs");
        if (custom) { t.click("logscreen_close"); t.advance(1200); }
        t.capture(root / (name + "-menu.bmp"));
        t.click(std::string("menuscreentext 0 7 ") + Test::companyInternal);
        require(bool(desktop->buttons().get("name 0 0")) && !desktop->messages().visible(),
                "Search Records did not open the criminal query dialog");
        t.click("Cancel 4 -1");
        t.click("worldmap_connect");
        require(!session.state()->connected, "Cannot disconnect after criminal entry");
        session.save(*shared->sessions, *shared->content);
        require(!desktop->takeError(), "Entry workflow left a controller error");
    }
    std::cout
        << (restart
                ? "Fresh entry views restore disconnected without writes\n"
                : "Criminal entry controls, selected policy, rollback, grid pixels and task reveal passed\n");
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
        run(argv[1], argv[2], argv[3], argv[4], fs::path(argv[5]) == "restart",
            argc == 7 ? fs::path(argv[6]) : fs::path{});
        return 0;
    } catch (const std::exception &e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
