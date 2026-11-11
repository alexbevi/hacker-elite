// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/access_codes.h"
#include "app/desktop.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include <SDL3/SDL_main.h>
#include <algorithm>
#include <iostream>
#include <map>

namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
constexpr std::string_view secret = "userid-private-key";
std::string_view currentScenario;
void require(bool value, const char *why) {
    if (!value) throw std::runtime_error(std::string(why) + " [" + std::string(currentScenario) + "]");
}
void check(bool value) {
    if (!value) throw std::runtime_error(SDL_GetError());
}
std::string utf8(const fs::path &path) {
    const auto value = path.u8string();
    return {value.begin(), value.end()};
}
using Files = std::map<fs::path, std::pair<std::vector<std::uint8_t>, fs::file_time_type>>;
Files files(const fs::path &root) {
    Files result;
    for (const auto &entry : fs::directory_iterator(root))
        if (entry.is_regular_file())
            result.emplace(entry.path().filename(),
                           std::pair{Detail::readFile(entry.path(), maxSessionRecordBytes), entry.last_write_time()});
    return result;
}
void run(const fs::path &root, const fs::path &data, const fs::path &base, const fs::path &font,
         const fs::path &examples, std::string variant, const fs::path &retail, bool testMachine) {
    const std::string address = testMachine ? "128.185.0.4" : "128.185.0.8";
    check(SDL_Init(SDL_INIT_VIDEO));
    struct Quit {
        ~Quit() { SDL_Quit(); }
    } quit;
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(
        SDL_CreateWindow("Internal Services", 1024, 768, 0), SDL_DestroyWindow);
    check(bool(window));
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(), nullptr),
                                                                           SDL_DestroyRenderer);
    check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(), 1024, 768, SDL_LOGICAL_PRESENTATION_LETTERBOX));
    for (const auto scenario :
         {"default", "custom", "pseudo", "translated", "menu-failure", "permission-error", "malformed-code",
          "admin-code", "multiple-codes", "no-known-code", "form-failure", "map", "welcome-failure"}) {
        currentScenario = scenario;
        if (std::string_view(scenario) == "welcome-failure" && !testMachine) continue;
        if (std::string_view(scenario) == "form-failure" && !retail.empty()) continue;
        const auto home = root / (std::string(scenario) + "-profiles");
        fs::create_directory(home);
        const bool pseudo = std::string_view(scenario) == "pseudo", custom = std::string_view(scenario) == "custom";
        std::vector<std::string> args{"test",       "--login",  variant,      utf8(retail.empty() ? root : retail),
                                      utf8(data),   utf8(base), "--profiles", utf8(home),
                                      "--fallback", utf8(font), "--locale",   pseudo ? "en-xa" : "en"};
        if (custom) args.insert(args.end(), {"--pack", utf8(examples / "org.example.authentication")});
        if (std::string_view(scenario) == "translated" || std::string_view(scenario) == "menu-failure" ||
            std::string_view(scenario) == "permission-error" || std::string_view(scenario) == "welcome-failure")
            args.insert(args.end(), {"--pack", utf8(root / scenario)});
        std::vector<char *> argv;
        for (auto &arg : args)
            argv.push_back(arg.data());
        auto shared = loadCatalogLogin(static_cast<int>(argv.size()), argv.data(), 1, true);
        OnboardingProfile profile{{"Agent", std::string(secret)},
                                  {3, true},
                                  OnboardingProfile::Stage::GatewaySelected,
                                  captureOnboardingIdentity(*shared->content)};
        require(shared->onboarding->create(profile).succeeded() && shared->onboarding->complete(profile).succeeded(),
                "Cannot prepare UserID profile");
        profile.stage = OnboardingProfile::Stage::GatewayConnected;
        auto state =
            createSession(*shared->content, profile, Image{594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)},
                          SessionRandom(12345));
        state.bootComplete = true;
        state.speed = 1;
        if (testMachine &&
            (std::string_view(scenario) == "translated" || std::string_view(scenario) == "malformed-code" ||
             std::string_view(scenario) == "admin-code" || std::string_view(scenario) == "multiple-codes"))
            state.codes.push_back({address, "CODE:'rosebud'"});
        for (auto &code : state.codes)
            if (code.address == address) {
                if (std::string_view(scenario) == "malformed-code") code.value = "unparseable 'one' quote'";
                if (std::string_view(scenario) == "admin-code" && !testMachine) code.value = "CODE:'administrator'";
            }
        if (std::string_view(scenario) == "no-known-code")
            std::erase_if(state.codes, [&](const auto &code) { return code.address == address; });
        if (std::string_view(scenario) == "multiple-codes")
            state.rememberCode({address,userIdAccessCode("other-account","wrong-code")});
        const bool hasKnownCode =
            std::ranges::any_of(state.codes, [&](const auto &code) { return code.address == address; });
        shared->sessions->save(state, *shared->content);
        GameSession session;
        auto opening = prepareSession(*shared->sessions, *shared->content, profile, {});
        session.publish(opening, *shared->content);
        const auto saved = files(home);
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        desktop.start(0);
        std::uint32_t now = 1000;
        const auto click = [&](std::string_view id) {
            const auto button = desktop.buttons().get(id);
            if (!button) throw std::runtime_error("Missing UserID control: " + std::string(id));
            float x, y;
            check(
                SDL_RenderCoordinatesToWindow(renderer.get(), button->bounds.x + 1.f, button->bounds.y + 1.f, &x, &y));
            SDL_Event event{};
            event.type = SDL_EVENT_MOUSE_MOTION;
            event.motion.windowID = SDL_GetWindowID(window.get());
            event.motion.x = x;
            event.motion.y = y;
            desktop.event(event, ++now);
            event = {};
            event.type = SDL_EVENT_MOUSE_BUTTON_DOWN;
            event.button.windowID = SDL_GetWindowID(window.get());
            event.button.button = SDL_BUTTON_LEFT;
            event.button.x = x;
            event.button.y = y;
            desktop.event(event, ++now);
            event.type = SDL_EVENT_MOUSE_BUTTON_UP;
            desktop.event(event, ++now);
        };
        const auto key = [&](SDL_Keycode value) {
            SDL_Event event{};
            event.type = SDL_EVENT_KEY_DOWN;
            event.key.windowID = SDL_GetWindowID(window.get());
            event.key.key = value;
            desktop.event(event, ++now);
        };
        const auto type = [&](std::string_view value) {
            const std::string text(value);
            SDL_Event event{};
            event.type = SDL_EVENT_TEXT_INPUT;
            event.text.windowID = SDL_GetWindowID(window.get());
            event.text.text = text.c_str();
            desktop.event(event, ++now);
        };
        const auto frame = [&] {
            desktop.draw();
            check(SDL_RenderPresent(renderer.get()));
        };
        click("okbutton 0 0 127.0.0.1");
        desktop.update(now += 1000);
        const auto link = std::ranges::find(session.state()->links, address);
        require(link != session.state()->links.end(), "Internal Services is not a real saved link");
        const auto userIdImage = root / "graphics/userid.tif", parkedImage = root / "parked-userid.tif";
        if (std::string_view(scenario) == "form-failure") fs::rename(userIdImage, parkedImage);
        if (std::string_view(scenario) == "map") {
            click("worldmap_smallmap");
            desktop.update(now += 1000);
            if (testMachine) click("worldmap 128.185.0.8");
            click("worldmap " + address);
            click("worldmap_connect");
        } else click("linksscreen_link " + std::to_string(link - session.state()->links.begin()));
        for (unsigned i = 0; i < 15 && desktop.buttons().get("dialler.number"); ++i) {
            desktop.update(now += 110);
            (void)desktop.takeSoundCommands();
        }
        if (std::string_view(scenario) == "form-failure" && !testMachine) {
            fs::rename(parkedImage, userIdImage);
            require(!session.state()->connected && !session.remotePrincipal() && desktop.messages().visible() &&
                        desktop.buttons().get("linksscreen_link 0") && !desktop.buttons().get("useridscreen_name") &&
                        files(home) == saved,
                    "Missing UserID art published a connection or replaced the old page");
            continue;
        }
        if (std::string_view(scenario) == "welcome-failure") {
            require(!session.state()->connected && !session.remotePrincipal() && desktop.messages().visible() &&
                        desktop.buttons().get("linksscreen_link 0") && !desktop.buttons().get("messagescreen_message"),
                    "Failed welcome preparation published the connection or a "
                    "partial page");
            require(files(home) == saved, "Failed welcome preparation wrote a profile");
            continue;
        }
        if (testMachine) {
            require(session.state()->connected && session.state()->route.back() == address &&
                        !session.remotePrincipal() && desktop.buttons().get("messagescreen_click 1 128.185.0.4") &&
                        !desktop.buttons().get("useridscreen_name"),
                    "Test connection bypassed its native welcome page");
            if (std::string_view(scenario) == "map")
                require(session.state()->route == std::vector<std::string>{"127.0.0.1", "128.185.0.8", address},
                        "Test-machine connection discarded the chosen bounce route");
            desktop.update(now += 1000);
            const auto prefix = desktop.buttons().get("messagescreen_message")->caption;
            require(!prefix.empty(), "Test welcome did not reveal a caption");
            frame();
            if (std::string_view(scenario) == "no-known-code") key(SDLK_RETURN);
            else {
                desktop.update(now += 1000);
                require(desktop.buttons().get("messagescreen_message")->caption.size() > prefix.size(),
                        "Test welcome reveal did not complete over two seconds");
                click("messagescreen_click 1 128.185.0.4");
            }
            if (std::string_view(scenario) == "form-failure") {
                fs::rename(parkedImage, userIdImage);
                require(session.state()->connected && !session.remotePrincipal() && desktop.messages().visible() &&
                            desktop.buttons().get("messagescreen_message") &&
                            !desktop.buttons().get("useridscreen_name"),
                        "Failed test form preparation replaced the welcome page or "
                        "published access");
                click("msgbox_close");
                (void)desktop.takeError();
                click("messagescreen_click 1 128.185.0.4");
            }
        }
        require(session.state()->connected && session.state()->route.back() == address && !session.remotePrincipal() &&
                    desktop.buttons().get("useridscreen_name") && desktop.buttons().get("useridscreen_code") &&
                    !desktop.messages().visible(),
                "Real connection did not reach the unauthenticated UserID gate");
        require(desktop.buttons().get("useridscreen_name")->caption.empty() &&
                    desktop.buttons().get("useridscreen_code")->caption.empty(),
                "UserID fields were not initially empty");
        const auto world = encodeSessionRecord(*session.state(), *shared->content);
        frame();
        if (std::string_view(scenario) == "default") {
            click("useridscreen_name");
            type(std::string(128, 'a'));
            key(SDLK_TAB);
            type(std::string(64, 'b'));
            key(SDLK_RETURN);
            require(!session.remotePrincipal() && desktop.buttons().get("useridscreen_name")->caption.size() == 127 &&
                        desktop.buttons().get("useridscreen_code")->caption.size() == 63,
                    "Proceed did not apply the native visible field bounds");
            click("useridscreen_name");
            key(SDLK_ESCAPE);
            key(SDLK_TAB);
            key(SDLK_ESCAPE);
        }
        // Wrong case fails through Return; no accepted cue or grant is published.
        click("useridscreen_name");
        type("agent");
        key(SDLK_TAB);
        type(secret);
        key(SDLK_RETURN);
        desktop.update(now += 1500);
        frame();
        require(!session.remotePrincipal() && !desktop.buttons().get("useridscreen_message")->caption.empty(),
                "Wrong credentials bypassed the real gate");
        for (const auto &command : desktop.takeSoundCommands())
            if (const auto *sound = std::get_if<PlaySound>(&command))
                require(sound->resource != "sounds/login.wav", "Denied authentication played the accepted cue");
        if (std::string_view(scenario) == "multiple-codes") {
            require(desktop.buttons().get("useridscreen_code 1") && !desktop.buttons().get("useridscreen_code 2"),
                    "Restored same-host codes did not produce distinct rows");
            click("useridscreen_code 1");
            desktop.update(now += 5000);
            require(!session.remotePrincipal() && desktop.buttons().get("useridscreen_name")->caption == "other-account" &&
                        desktop.buttons().get("useridscreen_code")->caption == "wrong-code",
                    "Second remembered account did not prefill without granting access");
        }
        if (!hasKnownCode)
            require(!desktop.buttons().get("useridscreen_codestitle"), "Unknown credentials fabricated a prefill list");
        else {
            click("useridscreen_code 0");
            if (std::string_view(scenario) == "default") {
                key(SDLK_RETURN);
                require(!session.remotePrincipal(), "Early Return completed the known-code animation before "
                                                    "authentication");
                session.state()->speed = 0;
            }
            desktop.update(now += 5000);
            session.state()->speed = 1;
            require(!session.remotePrincipal(), "Known-code prefill authenticated without Proceed");
            if (std::string_view(scenario) == "malformed-code")
                require(desktop.buttons().get("useridscreen_name")->caption == "agent",
                        "Malformed quote count changed the fields");
            else if (std::string_view(scenario) == "admin-code")
                require(desktop.buttons().get("useridscreen_name")->caption == "admin",
                        "Two-quote code did not prefill admin");
            else if (testMachine)
                require(desktop.buttons().get("useridscreen_name")->caption == "admin" &&
                            desktop.buttons().get("useridscreen_code")->caption == "rosebud",
                        "Test known code parsed translated captions or lost native "
                        "prefill");
            else
                require(desktop.buttons().get("useridscreen_name")->caption == "Agent" &&
                            desktop.buttons().get("useridscreen_code")->caption == secret,
                        "Known code parsed translated display text or lost native prefill");
        }
        if (!hasKnownCode || std::string_view(scenario) == "malformed-code" ||
            std::string_view(scenario) == "admin-code") {
            click("useridscreen_name");
            key(SDLK_ESCAPE);
            type(testMachine ? (custom ? "tester" : "admin") : "Agent");
            key(SDLK_TAB);
            key(SDLK_ESCAPE);
            type(testMachine ? (custom ? "practice" : "rosebud") : secret);
        }
        click("useridscreen_proceed");
        if (std::string_view(scenario) == "menu-failure" || std::string_view(scenario) == "permission-error") {
            require(!session.remotePrincipal() && desktop.buttons().get("useridscreen_name") &&
                        !desktop.buttons().get("menuscreen_subtitle") && desktop.messages().visible(),
                    "Failed menu preflight published access or replaced the form");
            for (const auto &command : desktop.takeSoundCommands())
                if (const auto *sound = std::get_if<PlaySound>(&command))
                    require(sound->resource != "sounds/login.wav", "Failed menu publication leaked a login cue");
            require(encodeSessionRecord(*session.state(), *shared->content) == world && files(home) == saved,
                    "Failed login changed world or storage");
            continue;
        }
        require(session.remotePrincipal() &&
                    session.remotePrincipal()->security == (testMachine ? (custom ? 7 : 1) : (custom ? 8 : 5)) &&
                    desktop.buttons().get("menuscreen_subtitle") && !desktop.buttons().get("useridscreen_name"),
                "Accepted credentials did not publish the real grant and menu "
                "together");
        auto sounds = desktop.takeSoundCommands();
        require(std::ranges::count_if(sounds,
                                      [](const auto &command) {
                                          const auto *sound = std::get_if<PlaySound>(&command);
                                          return sound && sound->resource == "sounds/login.wav" && sound->gain == .25f;
                                      }) == 1,
                "Successful login did not publish exactly one native-gain cue");
        const auto firstMenuId = "menuscreentext 0 " + std::string(testMachine ? "4 " : "11 ") + address;
        if (testMachine && std::string_view(scenario) == "default") {
            const auto started = now;
            const std::array rowIds{firstMenuId, std::string("menuscreentext 1 3 128.185.0.4"),
                                    std::string("menuscreentext 2 5 128.185.0.4")};
            for (unsigned i = 0; i < rowIds.size(); ++i) {
                const auto arrival = (i + 1) * 333;
                desktop.update(now = started + arrival - 1);
                require(desktop.buttons().get(rowIds[i])->bounds.x < 140,
                        "Test menu row arrived before its native boundary");
                desktop.update(now = started + arrival);
                require(desktop.buttons().get(rowIds[i])->bounds.x == 140,
                        "Test menu row missed its 333/666/999-ms arrival");
            }
        } else desktop.update(now += 1000);
        frame();
        const auto menuRow = desktop.buttons().get(firstMenuId);
        require(menuRow && menuRow->bounds.x == 140 && menuRow->bounds.y == 125,
                "Menu did not reach the native first-row position");
        if (!testMachine) {
            click("menuscreentext 7 13 128.185.0.8");
            require(!desktop.messages().visible(), "Forbidden Admin row retained input callbacks");
        }
        if (custom) {
            click(testMachine ? "menuscreentext 1 3 128.185.0.4" : "menuscreentext 3 7 128.185.0.8");
            require(!desktop.messages().visible(), "Custom denied hardware row remained active");
        }
        click(firstMenuId);
        require(desktop.messages().visible() && session.remotePrincipal(),
                "Unsupported permitted page fabricated navigation or lost "
                "authentication");
        click("msgbox_close");
        require(!desktop.takeError() && encodeSessionRecord(*session.state(), *shared->content) == world &&
                    files(home) == saved,
                "UserID/menu mutated unrelated world/storage or reported a failure");
        auto old = desktop.buttons().get(firstMenuId);
        click("worldmap_connect");
        require(!session.state()->connected && !session.remotePrincipal() && !desktop.buttons().contains(old),
                "Disconnect retained the grant or remote controls");
        require(files(home) == saved, "Disconnect unexpectedly wrote profile files");
    }
    std::cout << (testMachine ? "Test-machine" : "Internal Services")
              << " connection, UserID, native prefill, default/custom "
                 "permissions, publication and "
                 "localization passed ("
              << variant << " resources, " << SDL_GetRendererName(renderer.get()) << ")\n";
}
} // namespace
int main(int argc, char *argv[]) {
    try {
        const bool testMachine = argc > 1 && std::string_view(argv[argc - 1]) == "--test-machine";
        if (testMachine) --argc;
        if (argc != 6 && argc != 8) return 2;
        const auto path = [](const char *text) {
            const std::string_view value(text);
            return fs::path(std::u8string(value.begin(), value.end()));
        };
        run(path(argv[1]), path(argv[2]), path(argv[3]), path(argv[4]), path(argv[5]), argc == 8 ? argv[6] : "macos",
            argc == 8 ? path(argv[7]) : fs::path{}, testMachine);
        return 0;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
