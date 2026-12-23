// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/desktop.h"
#include "company_world_fixture.h"
#include "game/session_creation.h"
#include "game/session_record.h"
#include "profiles/onboarding_identity.h"
#include <SDL3/SDL_main.h>
#include <algorithm>
#include <atomic>
#include <cstdlib>
#include <iostream>

namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
void require(bool value, const char *why) {
    if (!value)
        throw std::runtime_error(why);
}
void check(bool value) {
    if (!value)
        throw std::runtime_error(SDL_GetError());
}
void clear(SDL_Renderer &renderer, const Theme &theme) {
    check(SDL_SetRenderClipRect(&renderer, nullptr));
    const auto background = theme.color("Background").rgb();
    check(SDL_SetRenderDrawColor(&renderer, background.r, background.g, background.b, 255));
    check(SDL_SetRenderDrawBlendMode(&renderer, SDL_BLENDMODE_NONE));
    check(SDL_FlushRenderer(&renderer));
    check(SDL_RenderClear(&renderer));
}
void headings(SDL_Surface &pixels, const Theme &theme) {
    for (const SDL_Rect bounds : {SDL_Rect{80, 60, 350, 25}, SDL_Rect{80, 80, 350, 20}}) {
        const auto color = theme.color(bounds.y == 60 ? "MenuText" : "DefaultText").rgb();
        bool ink = false;
        for (int y = bounds.y; y < bounds.y + bounds.h && !ink; ++y)
            for (int x = bounds.x; x < bounds.x + bounds.w; ++x) {
                Uint8 r, g, b, a;
                check(SDL_ReadSurfacePixel(&pixels, x, y, &r, &g, &b, &a));
                if (std::abs(int(r) - color.r) + std::abs(int(g) - color.g) + std::abs(int(b) - color.b) <
                    6) {
                    ink = true;
                    break;
                }
            }
        require(ink, "Phone heading has no visible pixels");
    }
}
std::string utf8(const fs::path &path) {
    const auto s = path.u8string();
    return {s.begin(), s.end()};
}
template <class F> void rejects(F operation) {
    try {
        operation();
    } catch (const std::exception &e) {
        require(std::string_view(e.what()).find("phone-private-marker") == std::string_view::npos,
                "Phone failure exposed private provider data");
        return;
    }
    throw std::runtime_error("Expected phone failure");
}
void phoneFacts(SessionState &s) {
    Test::addCompanyWorld(s);
    s.companyWorld->computers[1].security = {32, 0, 1, {}};
    // Native resolution uses computer.company; person.phone deliberately names another host.
    s.population = SessionPopulation{
        2, {{1, "Fixture Company", "127.0.0.1", "127.0.0.1", Test::companyPublic, 30, 0, 2, true, {}}}, {}};
    s.npcWorld = SessionNpcWorld{0, {{1, 0, {}, {}, {}}}};
    s.companyWorld->companies[0].administrator = "Fixture Company";
    for (auto &host : s.hosts) {
        if (host.address == Test::companyPublic)
            host.location = {100, 100};
        if (host.address == Test::companyInternal)
            host.location = {200, 100};
    }
    s.links.push_back(Test::companyPublic);
    s.links.push_back(Test::companyInternal);
}
struct Tour {
    SDL_Renderer &renderer;
    SDL_Window &window;
    Desktop &desktop;
    const Theme &theme;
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
        headings(*image, theme);
        check(SDL_SaveBMP(image.get(), utf8(p).c_str()));
    }
};

void policy(const CatalogLoginData &shared, const fs::path &base, const fs::path &root) {
    const auto &content = *shared.content;
    const OnboardingProfile profile{{"Agent", "phone-private-marker"},
                                    {3, true},
                                    OnboardingProfile::Stage::GatewayConnected,
                                    captureOnboardingIdentity(content)};
    auto state = createSession(
        content, profile, Image{594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)}, SessionRandom(42));
    phoneFacts(state);
    state.generation = 1;
    const auto selected = [&](std::string_view name) {
        return ContentSet::load({base, root / name}, &shared.data);
    };
    for (const auto status : {INT32_MIN, -1, 0, 1, 2, 3, 4, INT32_MAX}) {
        state.npcWorld->people[0].status = status;
        const auto before = encodeSessionRecord(state, content);
        const auto facts = prepareVoicePhone(content, state, Test::companyInternal);
        require(facts.answered == (status == 0) && facts.name == "Fixture Company" && facts.voice == 2 &&
                    facts.address == Test::companyInternal,
                "Default phone policy or exact owner/voice capture differs");
        const auto custom = selected("custom");
        require(prepareVoicePhone(custom, state, Test::companyInternal).answered == (status != 0),
                "Phone answer policy bypassed the selected provider");
        const auto restored = decodeSessionRecord(before, profile, content);
        require(prepareVoicePhone(content, restored, Test::companyInternal).answered == facts.answered,
                "Saved status changed the answer query");
        require(encodeSessionRecord(state, content) == before,
                "Phone query changed complete state or gameplay RNG");
    }
    const auto fresh = selected("fresh");
    require(prepareVoicePhone(fresh, state, Test::companyInternal).answered &&
                prepareVoicePhone(fresh, state, Test::companyInternal).answered,
            "Phone calls reused provider VM locals");
    const auto before = encodeSessionRecord(state, content);
    for (const auto name : {"feature", "schema", "arguments", "signature", "extra", "no-gameplay", "error",
                            "result", "host", "budget"}) {
        rejects([&] {
            const auto custom = selected(name);
            prepareVoicePhone(custom, state, Test::companyInternal);
        });
        require(encodeSessionRecord(state, content) == before, "Failed phone query published state");
    }
    auto cancellation = std::make_shared<std::atomic_bool>(true);
    rejects([&] { prepareVoicePhone(content, state, Test::companyInternal, cancellation); });
    for (const auto address : {"", "missing", Test::companyPublic, "123456789012345678901234"})
        rejects([&] { prepareVoicePhone(content, state, address); });
    auto missing = state;
    missing.npcWorld.reset();
    rejects([&] { prepareVoicePhone(content, missing, Test::companyInternal); });
    missing = state;
    missing.population->people[0].name = "Other person";
    rejects([&] { prepareVoicePhone(content, missing, Test::companyInternal); });
    missing = state;
    missing.population.reset();
    missing.npcWorld.reset();
    rejects([&] { prepareVoicePhone(content, missing, Test::companyInternal); });
}
void presentation(SDL_Renderer &renderer, const CatalogLoginData &shared, GameSession &session,
                  const fs::path &root, const fs::path &base) {
    auto connection = session.prepareConnection({"127.0.0.1", Test::companyPublic, Test::companyInternal},
                                                true, *shared.content);
    session.commitConnection(connection);
    using Phase = VoicePhonePage::Phase;
    struct Case {
        unsigned seed;
        int rings, speech;
    };
    for (bool answered : {true, false})
        for (const auto c :
             {Case{1, 2, 4}, Case{3, 4, 3}, Case{5, 3, 4}, Case{7, 2, 3}, Case{9, 4, 4}, Case{11, 3, 3}}) {
            session.state()->npcWorld->people[0].status = answered ? 0 : 3;
            const auto accepted = *session.state();
            ButtonManager buttons;
            MessageBox messages(shared.data, buttons, shared.assets->fonts, shared.content->catalogs(), "en",
                                1024, 768);
            double now = 0.75;
            auto page = std::make_unique<VoicePhonePage>(renderer, shared, buttons, messages, session,
                                                         *session.state(), c.seed, [&] { return now; });
            require(buttons.get("voicescreen_maintitle")->caption == "Fixture Company" &&
                        buttons.get("voicescreen_subtitle")->caption == Test::companyInternal,
                    "Phone headings or native resolution changed");
            const std::array<SDL_Rect, 3> bounds{{{80, 60, 350, 25}, {80, 80, 350, 20}, {40, 140, 300, 250}}};
            require(page->registrations().size() == bounds.size(), "Phone added a non-native control");
            for (std::size_t n = 0; n < bounds.size(); ++n) {
                const auto actual = page->registrations()[n]->bounds;
                require(actual.x == bounds[n].x && actual.y == bounds[n].y && actual.w == bounds[n].w &&
                            actual.h == bounds[n].h,
                        "Phone control bounds differ from native");
            }
            const SDL_Rect clip{12, 13, 20, 30};
            check(SDL_SetRenderClipRect(&renderer, &clip));
            page->draw();
            SDL_Rect retainedClip{};
            check(SDL_GetRenderClipRect(&renderer, &retainedClip));
            require(SDL_RenderClipEnabled(&renderer) && retainedClip.x == clip.x &&
                        retainedClip.y == clip.y && retainedClip.w == clip.w && retainedClip.h == clip.h,
                    "Phone draw changed its caller's clip");
            check(SDL_SetRenderClipRect(&renderer, nullptr));
            page->update();
            require(page->takeSoundCommands().empty(), "Unpublished phone advanced");
            page->start();
            now = 1000;
            page->update();
            require(page->takeSoundCommands().empty(), "Phone deadline comparison is not strict/truncated");
            const auto advance = [&](double delta, const std::string &sound) {
                now += delta;
                page->update();
                auto sounds = page->takeSoundCommands();
                require(sounds.size() == 1 && std::get<PlaySound>(sounds[0]).resource == sound &&
                            std::get<PlaySound>(sounds[0]).gain == 1,
                        "Phone sound/order/count differs");
                page->update();
                require(page->takeSoundCommands().empty(),
                        "Phone drained multiple updates at one clock observation");
            };
            const int rings = c.rings + (answered ? 0 : 4);
            for (int n = 0; n < rings; ++n) {
                advance(n ? 2501 : 0.25, "sounds/ringout.wav");
                require(page->phase() == (n + 1 < rings ? Phase::Ringing
                                          : answered    ? Phase::Connecting
                                                        : Phase::HungUp),
                        "Phone ring state/order differs");
            }
            if (answered) {
                advance(2501, "sounds/phonepickup.wav");
                require(page->phase() == Phase::Speaking, "Connected phone did not open the voice channel");
                for (int n = c.speech - 1; n >= 0; --n) {
                    advance(n == c.speech - 1 ? 1501 : 2501,
                            "sounds/analyser/hello2_" + std::to_string(n > 2 ? n - 3 : n) + ".wav");
                    require(page->phase() == (n ? Phase::Speaking : Phase::HungUp),
                            "Last speech did not expose native hangup before audio");
                }
            }
            advance(2501, "sounds/phonepickup.wav");
            require(page->phase() == Phase::Complete && !page->animating(),
                    "Phone call did not stop its deadline");
            const auto caption = buttons.get("voicescreen_text")->caption;
            require(caption.find(answered ? "Connection lost\n(Receiver hung up)" : "No answer") !=
                        caption.npos,
                    "Phone terminal transcript missing");
            std::string expected = " ";
            for (int n = 0; n < rings; ++n)
                expected += "\nRinging...";
            expected += answered
                            ? "\n\nConnected\nVoice channel open\n\n\nConnection lost\n(Receiver hung up)"
                            : "\n\nNo answer";
            require(caption == expected, "Phone transcript differs from recovered native strings/order");
            now += 100000;
            page->update();
            require(page->takeSoundCommands().empty(), "Terminal phone repeated audio");
            clear(renderer, shared.assets->theme);
            page->draw();
            auto pixels = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>(
                SDL_RenderReadPixels(&renderer, nullptr), SDL_DestroySurface);
            check(bool(pixels));
            headings(*pixels, shared.assets->theme);
            if (c.seed == 3) {
                check(SDL_SaveBMP(pixels.get(),
                                  utf8(root / (answered ? "answered.bmp" : "unanswered.bmp")).c_str()));
            }
            check(SDL_RenderPresent(&renderer));
            auto retained = buttons.get("voicescreen_text");
            page.reset();
            require(!buttons.contains(retained), "Retained phone control survived its page");
            require(session.state()->sameWorld(accepted),
                    "Phone presentation changed world/date/RNG/access logs");
        }
    // Hidden controls pause observation, retaining the absolute deadline; large jumps run one step.
    session.state()->npcWorld->people[0].status = 0;
    ButtonManager buttons;
    MessageBox messages(shared.data, buttons, shared.assets->fonts, shared.content->catalogs(), "en", 1024,
                        768);
    double now = 0;
    VoicePhonePage page(renderer, shared, buttons, messages, session, *session.state(), 1,
                        [&] { return now; });
    page.start();
    {
        ButtonManager::Replacement hidden(buttons, page.registrations());
        now = 100000;
        page.update();
        require(page.takeSoundCommands().empty(), "Hidden phone advanced");
    }
    page.update();
    require(page.takeSoundCommands().size() == 1 && page.phase() == Phase::Ringing,
            "Resumed phone drained overdue phases");
    const auto translated = ContentSet::load({base, root / "text"}, &shared.data);
    const auto broken = ContentSet::load({base, root / "bad-text"}, &shared.data);
    const auto ringing = buttons.get("voicescreen_text");
    now += 2000;
    page.reload(translated, 1);
    require(!buttons.contains(ringing) && buttons.get("voicescreen_text")->caption == " \nCalling é..." &&
                page.takeSoundCommands().empty(), "Reload replayed a ring or lost transcript position");
    now += 500;
    page.update();
    require(page.phase() == Phase::Ringing, "Reload moved the strict ring deadline");
    now += .5;
    page.update();
    require(page.phase() == Phase::Connecting, "Reload restarted ringing or rerolled the call");
    now += 2501;
    page.update();
    const auto speaking = page.observation();
    const auto retained = buttons.get("voicescreen_text");
    rejects([&] { page.reload(broken, 2); });
    require(buttons.contains(retained) && retained->caption.ends_with("Answered\nVoice channel open\n"),
            "Invalid terminal caption replaced the speaking call");
    page.reload(*shared.content, 3);
    auto pending = page.takeSoundCommands();
    require(speaking && speaking->stage == VoicePhoneObservation::Stage::Speaking &&
                page.observation() == speaking && pending.size() == 2 &&
                std::get<PlaySound>(pending[0]).resource == "sounds/ringout.wav" &&
                std::get<PlaySound>(pending[1]).resource == "sounds/phonepickup.wav" &&
                page.takeSoundCommands().empty(), "Reload changed recording or lost pending cues");
    now += 1500;
    page.update();
    auto speech = page.takeSoundCommands();
    require(speech.size() == 1 && std::get<PlaySound>(speech.front()).resource == "sounds/analyser/hello2_0.wav",
            "Reload reset the speech countdown or changed the first sample");
    auto disconnect = session.prepareConnection({"127.0.0.1"}, false, *shared.content);
    session.commitConnection(disconnect);
    now += 100000;
    page.update();
    require(page.takeSoundCommands().empty() && !page.animating(), "Disconnected phone remained active");
    auto reconnect = session.prepareConnection({"127.0.0.1", Test::companyPublic, Test::companyInternal},
                                               true, *shared.content);
    session.commitConnection(reconnect);
    now += 100000;
    page.update();
    require(page.takeSoundCommands().empty() && !page.animating(),
            "An old phone revived on same-route reconnect");
    auto back = session.prepareConnection({"127.0.0.1"}, false, *shared.content);
    session.commitConnection(back);
}
void run(const fs::path &root, const fs::path &data, const fs::path &base, const fs::path &font) {
    check(SDL_Init(SDL_INIT_VIDEO));
    struct Quit {
        ~Quit() { SDL_Quit(); }
    } quit;
    auto window = std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)>(
        SDL_CreateWindow("Voice phone", 1024, 768, 0), SDL_DestroyWindow);
    check(bool(window));
    auto renderer = std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)>(
        SDL_CreateRenderer(window.get(), std::getenv("HE_PHONE_RENDERER")), SDL_DestroyRenderer);
    check(bool(renderer));
    std::cout << "Renderer: " << SDL_GetRendererName(renderer.get()) << std::endl;
    check(SDL_SetRenderLogicalPresentation(renderer.get(), 1024, 768, SDL_LOGICAL_PRESENTATION_LETTERBOX));
    for (const auto name : {"default", "custom", "text", "bad-text", "error"}) {
        const auto home = root / (std::string(name) + "-profiles");
        fs::create_directory(home);
        std::vector<std::string> args{"test",     "--login",    "macos",    utf8(root),   utf8(data),
                                      utf8(base), "--profiles", utf8(home), "--fallback", utf8(font)};
        if (std::string_view(name) != "default")
            args.insert(args.end(), {"--pack", utf8(root / name)});
        else
            args.insert(args.end(), {"--pack", utf8(root / "ringback"), "--dev-pack", utf8(base)});
        std::vector<char *> argv;
        for (auto &arg : args)
            argv.push_back(arg.data());
        auto shared = loadCatalogLogin(int(argv.size()), argv.data(), 1);
        if (std::string_view(name) == "default")
            policy(*shared, base, root);
        OnboardingProfile profile{{"Agent", "phone-private-marker"},
                                  {3, true},
                                  OnboardingProfile::Stage::GatewaySelected,
                                  captureOnboardingIdentity(*shared->content)};
        require(shared->onboarding->create(profile).succeeded() &&
                    shared->onboarding->complete(profile).succeeded(),
                "Cannot create phone profile");
        profile.stage = OnboardingProfile::Stage::GatewayConnected;
        GameSession session;
        auto opening = prepareSession(
            *shared->sessions, *shared->content, profile,
            [&](ScriptCancellation token) {
                auto s = createSession(*shared->content, profile,
                                       Image{594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)},
                                       SessionRandom(42), token);
                phoneFacts(s);
                return s;
            },
            {}, nullptr, shared->resources->reader());
        session.publish(opening, *shared->content);
        session.state()->bootComplete = true;
        if (std::string_view(name) == "default")
            presentation(*renderer, *shared, session, root, base);
        if (std::string_view(name) == "custom" || std::string_view(name) == "text") {
            auto connection =
                session.prepareConnection({"127.0.0.1", Test::companyInternal}, true, *shared->content);
            session.commitConnection(connection);
            ButtonManager buttons;
            MessageBox messages(shared->data, buttons, shared->assets->fonts, shared->content->catalogs(),
                                "en", 1024, 768);
            double now = 0;
            VoicePhonePage page(*renderer, *shared, buttons, messages, session, *session.state(), 1,
                                [&] { return now; });
            page.draw();
            page.start();
            require(page.facts().answered == (std::string_view(name) == "text"),
                    "Custom phone decision was not presented");
            now = 1001;
            page.update();
            require(buttons.get("voicescreen_text")->caption ==
                        (std::string_view(name) == "text" ? " \nCalling é..." : " \nRinging..."),
                    "Phone did not present selected catalog/availability");
            clear(*renderer, shared->assets->theme);
            page.draw();
            auto pixels = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>(
                SDL_RenderReadPixels(renderer.get(), nullptr), SDL_DestroySurface);
            check(bool(pixels));
            headings(*pixels, shared->assets->theme);
            check(SDL_SaveBMP(pixels.get(), utf8(root / (std::string(name) + "-ringing.bmp")).c_str()));
            check(SDL_RenderPresent(renderer.get()));
            auto back = session.prepareConnection({"127.0.0.1"}, false, *shared->content);
            session.commitConnection(back);
        }
        session.state()->speed = 1;
        auto desktop = std::make_unique<Desktop>(*renderer, *shared, session, *session.state(), 0,
                                                 Desktop::Entry::Restored);
        desktop->start(0);
        Tour t{*renderer, *window, *desktop, shared->assets->theme};
        t.click("okbutton 0 0 127.0.0.1");
        t.advance(1100);
        const auto before = *session.state();
        const auto link = std::ranges::find(session.state()->links, Test::companyInternal);
        t.click("linksscreen_link " + std::to_string(link - session.state()->links.begin()));
        for (unsigned n = 0; n < 18 && desktop->buttons().get("dialler.number"); ++n)
            t.advance(110);
        if (std::string_view(name) == "bad-text" || std::string_view(name) == "error") {
            require(desktop->messages().visible() && !session.state()->connected &&
                        !desktop->buttons().get("voicescreen_maintitle") &&
                        session.state()->findComputer(Test::companyInternal)->logs ==
                            before.findComputer(Test::companyInternal)->logs,
                    "Failed phone preflight published connection/logs or replaced controls");
            continue;
        }
        require(session.state()->connected &&
                    t.button("voicescreen_maintitle")->caption == "Fixture Company" &&
                    t.button("voicescreen_text")->caption == " " && !session.remotePrincipal(),
                "Saved phone link did not publish its normal unauthenticated phone page");
        const auto *logs = session.state()->findComputer(Test::companyInternal)->logs
                               ? &*session.state()->findComputer(Test::companyInternal)->logs
                               : nullptr;
        require(logs && !logs->entries().empty(), "Phone connection bypassed canonical access logging");
        t.capture(root / (std::string(name) + "-desktop.bmp"));
        if (std::string_view(name) == "default") {
            const auto reload = [&](const char *manifest) {
                const auto pack = root / "ringback";
                fs::copy_file(pack / manifest, pack / "manifest.json", fs::copy_options::overwrite_existing);
                SDL_Event event{};
                event.type = SDL_EVENT_KEY_DOWN;
                event.key.windowID = SDL_GetWindowID(window.get());
                event.key.key = SDLK_F5;
                desktop->event(event, ++t.now);
            };
            const auto call = t.button("voicescreen_text");
            const auto world = *session.state();
            reload("replacement.json");
            require(desktop->takeError().value_or("").find("Changed phone timing") != std::string::npos &&
                        desktop->messages().visible() && desktop->buttons().contains(call) &&
                        !desktop->buttons().get("short_call"), "F5 accepted incompatible phone timing");
            desktop->buttons().activate("msgbox_close");
            {
                const auto alternate = ContentSet::load({base, root / "ringback"}, &shared->data);
                ButtonManager buttons;
                MessageBox messages(shared->data, buttons, shared->assets->fonts, alternate.catalogs(), "en", 1024, 768);
                double now = 0;
                VoicePhonePage fresh(*renderer, *shared, buttons, messages, session, *session.state(), 1,
                                     [&] { return now; }, &alternate);
                fresh.start();
                fresh.reload(alternate, 1000);
                require(buttons.get("marker")->bounds.x == 10, "New phone animation did not start");
                now = 101;
                fresh.update(1200);
                require(buttons.get("marker")->bounds.x == 60 &&
                            buttons.get("short_call")->caption == " \nRinging..." &&
                            fresh.phase() == VoicePhonePage::Phase::Connecting,
                        "Fresh call ignored replacement layout, animation or timing");
            }
            reload("original.json");
            require(!desktop->messages().visible() && !desktop->buttons().contains(call) &&
                        t.button("voicescreen_text")->caption == call->caption && session.state()->sameWorld(world),
                    "F5 failed to rebuild the live call in place");
        }
        t.click("worldmap_connect");
        require(!session.state()->connected && !desktop->buttons().get("voicescreen_maintitle"),
                "Global disconnect retained phone controls");
        if (std::string_view(name) == "default") {
            t.click("worldmap_smallmap");
            t.advance(1000);
            t.click(std::string("worldmap ") + Test::companyPublic);
            t.click(std::string("worldmap ") + Test::companyInternal);
            t.click("worldmap_connect");
            for (unsigned n = 0; n < 18 && desktop->buttons().get("dialler.number"); ++n)
                t.advance(110);
            require(session.state()->connected &&
                        session.state()->route == std::vector<std::string>{"127.0.0.1", Test::companyPublic,
                                                                           Test::companyInternal} &&
                        desktop->buttons().get("voicescreen_maintitle"),
                    "Map phone connection lost its bounce route/page");
            const auto &relay = session.state()->findComputer(Test::companyPublic)->logs->entries().back();
            const auto &terminal =
                session.state()->findComputer(Test::companyInternal)->logs->entries().back();
            require(relay.visible && relay.original == relay.visible && relay.visible->type == 5 &&
                        relay.visible->data[0] == Test::companyInternal && terminal.visible &&
                        terminal.original == terminal.visible && terminal.visible->type == 2 &&
                        terminal.visible->source == Test::companyPublic,
                    "Bounced phone connection did not retain paired relay/endpoint log evidence");
            t.capture(root / "default-map-desktop.bmp");
        }
    }
    std::cout << "Phone answer policies, native timing/audio order, cancellation, drawing and Desktop logs "
                 "passed\n";
}
} // namespace
#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
#else
int main(int argc, char *argv[]) {
#endif
    try {
        if (argc != 5)
            throw std::runtime_error("Expected fixture/data/base/font");
        run(argv[1], argv[2], argv[3], argv[4]);
        return 0;
    } catch (const std::exception &e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
