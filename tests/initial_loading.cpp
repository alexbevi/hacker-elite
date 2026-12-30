// SPDX-License-Identifier: GPL-3.0-or-later

#include "app/frontend.h"
#include "initial_loading_fixture.h"
#include "resources/detail.h"

#include <SDL3/SDL_main.h>
#include <cstdlib>
#include <fstream>
#include <iostream>

namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
void require(bool value, const char *why) { if (!value) throw std::runtime_error(why); }
void check(bool value) { if (!value) throw std::runtime_error(SDL_GetError()); }
struct SdlLifetime { ~SdlLifetime() { SDL_Quit(); } };
std::string utf8(const fs::path &path) { const auto bytes = path.u8string(); return {bytes.begin(), bytes.end()}; }
std::unique_ptr<CatalogLoginData> shared(const fs::path &root, const fs::path &data, const fs::path &base, const fs::path &fallback, const fs::path &retail) {
    std::vector<std::string> args{"test", "--login", retail.empty() ? "macos" : "windows-linux", utf8(retail.empty() ? root : retail), utf8(data), utf8(base), "--profiles", utf8(root / "active"),
        "--retired-profiles", utf8(root / "retired"), "--fallback", utf8(fallback)};
    std::vector<char *> argv; for (auto &arg : args) argv.push_back(arg.data());
    return loadCatalogLogin(static_cast<int>(argv.size()), argv.data(), 1);
}
const std::string &statusText(const LoadingSequence &screen) {
    const auto label = screen.buttons.get("firsttimeloading_text");
    require(bool(label), "Initial loading lost its status label");
    return label->caption;
}

void run(const fs::path &root, const fs::path &data, const fs::path &base, const fs::path &fallback, const fs::path &retail) {
    auto startup = shared(root, data, base, fallback, retail);
    const auto &defaults = *startup->content;
    const auto original = Detail::readFile(root / "active/Agent.usr", 1024);
    const std::string native = "Establishing connection to UPLINK public access server...";
    const SdlLifetime sdl; check(SDL_SetHint(SDL_HINT_IME_IMPLEMENTED_UI, "composition")); check(SDL_Init(SDL_INIT_VIDEO));
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("Hacker Elite initial loading", 1024, 768, 0), SDL_DestroyWindow); check(bool(window));
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(), nullptr), SDL_DestroyRenderer); check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(), 1024, 768, SDL_LOGICAL_PRESENTATION_LETTERBOX));
    const auto focusName = [&](Frontend &menu) {
        SDL_Event focus{}; focus.type = SDL_EVENT_WINDOW_FOCUS_GAINED; focus.window.windowID = SDL_GetWindowID(window.get()); menu.event(focus, 0);
        SDL_Event tab{}; tab.type = SDL_EVENT_KEY_DOWN; tab.key.windowID = SDL_GetWindowID(window.get()); tab.key.key = SDLK_TAB; menu.event(tab, 0);
        require(SDL_TextInputActive(window.get()), "Fixture did not activate SDL text input");
    };
    const auto draw = [&](Frontend &menu, const char *capture = nullptr) {
        menu.draw(0);
        if (const auto directory = std::getenv("HACKER_ELITE_CAPTURE_DIR"); directory && capture) {
            std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> image(SDL_RenderReadPixels(renderer.get(), nullptr), SDL_DestroySurface);
            check(bool(image)); check(SDL_SaveBMP(image.get(), (fs::path(directory) / (std::string(capture) + ".bmp")).string().c_str()));
        }
        check(SDL_RenderPresent(renderer.get()));
    };
    const auto queueRelease = [&](SDL_Rect bounds) {
        SDL_Event event{}; event.type = SDL_EVENT_MOUSE_BUTTON_UP; event.button.windowID = SDL_GetWindowID(window.get()); event.button.button = SDL_BUTTON_LEFT;
        check(SDL_RenderCoordinatesToWindow(renderer.get(), bounds.x + bounds.w / 2.f, bounds.y + bounds.h / 2.f, &event.button.x, &event.button.y));
        check(SDL_PushEvent(&event));
    };
    const auto release = [&](Frontend &menu, SDL_Rect bounds, std::uint32_t now) {
        queueRelease(bounds);
        SDL_Event event{};
        bool delivered = false;
        while (SDL_PollEvent(&event)) if (event.type == SDL_EVENT_MOUSE_BUTTON_UP) { menu.event(event, now); delivered = true; }
        require(delivered, "Queued release did not reach the frontend");
    };
    {
        Frontend menu(*window, *renderer, *startup, 0);
        focusName(menu);
        auto oldName = menu.login()->controls.buttons.get("userid_name");
        auto fields = menu.login()->input.animateFields("Agent", "Private", 100, 0);
        release(menu, menu.login()->controls.buttons.get("newgame")->bounds, 1000);
        require(!menu.login() && menu.loading() && !fields->active() && !SDL_TextInputActive(window.get()), "New User retained old login work/input");
        const auto status = menu.loading()->buttons.get("firsttimeloading_text");
        require(status && status->bounds.x == 654 && status->bounds.y == 738 && status->bounds.w == 370 && status->bounds.h == 20, "Native status geometry changed");
        require(status->caption.empty() && menu.animating(), "Entry was not blank and waiting"); draw(menu, "blank");
        menu.update(3000); require(status->caption.empty(), "Equality dispatched the strict 2000-ms timer");
        menu.update(3001); require(status->caption.empty(), "Caption was backdated instead of starting at dispatch");
        menu.update(3751); require(!status->caption.empty() && native.starts_with(status->caption) && status->caption != native, "Caption did not reveal an intermediate prefix"); draw(menu, "partial");
        menu.update(4501); require(status->caption == native && menu.animating() && !menu.failed(), "1500-ms caption or continuation timer failed"); draw(menu, "complete");
        require(!menu.loading()->buttons.get("loading.start_localhost"), "Local diagram ignored strict caption timer equality");
        menu.update(4502);
        require(menu.loading()->buttons.get("loading.start_localhost") && menu.loading()->buttons.get("loading.start_keylink")
            && !menu.loading()->buttons.get("loading.start_target"), "Local diagram was skipped or later phase caught up"); draw(menu,"local");
        menu.update(5302); require(!menu.loading()->buttons.get("loading.start_target"), "Server arrived at timer equality");
        menu.update(5303); auto server = menu.loading()->buttons.get("loading.start_target");
        require(server && server->bounds.x == 690 && server->bounds.y == 320 && server->bounds.w == 100 && server->bounds.h == 100, "Server arrival geometry changed"); draw(menu,"arrival");
        menu.update(5304); require(server->bounds.x == 690, "Movement rounded a negative fractional displacement");
        menu.update(5553); require(server->bounds.x == 590 && menu.loading()->buttons.get("loading.start_lock")->bounds.x == 550
            && menu.loading()->buttons.get("loading.start_locklink")->bounds.x == 582, "Movement lost native offsets/rates"); draw(menu,"moving");
        menu.update(5803); require(server->bounds.x == 490 && menu.loading()->buttons.get("loading.start_lock")->bounds.x == 450
            && menu.loading()->buttons.get("loading.start_locklink")->bounds.x == 482 && menu.animating(), "Movement did not finish at its exact deadline"); draw(menu,"settled");
        menu.update(6103); require(!menu.loading()->buttons.get("dialler.bg"), "Dialler appeared at strict timer equality");
        menu.update(6104); auto number = menu.loading()->buttons.get("dialler.number");
        require(number && number->caption == "2" && number->bounds.x==400 && number->bounds.y==278 && number->bounds.w==101 && number->bounds.h==15,
            "Dialler did not consume its first digit on creation at native geometry");
        const auto panel=menu.loading()->buttons.get("dialler.bg");
        require(panel && panel->bounds.x==390 && panel->bounds.y==160 && panel->bounds.w==120 && panel->bounds.h==140, "Dialler panel geometry changed");
        draw(menu,"dialler");
        {
            menu.draw(0);
            std::unique_ptr<SDL_Surface,decltype(&SDL_DestroySurface)> pixels(SDL_RenderReadPixels(renderer.get(),nullptr),SDL_DestroySurface);check(bool(pixels));
            Uint8 r,g,b,a;check(SDL_ReadSurfacePixel(pixels.get(),436,170,&r,&g,&b,&a));
            require(r==210 && g==30 && b==40,"Programmatic digit highlight did not draw its bitmap");
            check(SDL_ReadSurfacePixel(pixels.get(),288,235,&r,&g,&b,&a));
            require(r==77 && g==128 && b==255,"Horizontal connection coverage/colour changed");
            check(SDL_ReadSurfacePixel(pixels.get(),287,235,&r,&g,&b,&a));require(r!=77 || g!=128 || b!=255,"Horizontal link included its excluded first column");
            check(SDL_ReadSurfacePixel(pixels.get(),288,237,&r,&g,&b,&a));require(r!=77 || g!=128 || b!=255,"Horizontal link exceeded two covered rows");
            menu.loading()->buttons.pointer(PointerAction::Up,400,170);require(number->caption=="2","Manual keypad release edited the fixed prefix");
        }
        for (std::uint32_t now = 6214; now <= 6984; now += 110) {
            const auto before = number->caption;
            menu.update(now - 1);
            require(number->caption == before, "Digit advanced at 109-ms equality");
            menu.update(now);
            require(number->caption != before && menu.loading()->buttons.highlighted(),
                    "Timed digit did not update the keypad");
        }
        require(menu.loading()->buttons.highlighted() == menu.loading()->buttons.get("dialler.six"),
                "Repeated digit lost its key highlight");
        menu.update(7093); require(menu.loading()->buttons.get("dialler.number")==number, "Dialler completed without its extra eligible pass");
        menu.update(7094); require(!menu.loading()->buttons.get("dialler.number") && menu.loading()->buttons.get("loading.start_link")
            && status->caption.empty(), "Completion failed to publish acknowledgement and remove dialler"); draw(menu,"ack-start");
        menu.update(7494); require(!status->caption.empty() && status->caption!="Awaiting connection acknowledgment from UPLINK...", "Acknowledgement did not reveal");
        menu.update(7894); require(status->caption=="Awaiting connection acknowledgment from UPLINK..." && menu.animating(), "Acknowledgement missed 800-ms completion or its 900-ms timer"); draw(menu,"acknowledged");
        menu.update(7994); require(menu.animating(), "Continuation timer dispatched at 900-ms equality");
        menu.update(7995); require(menu.about() && !menu.loading() && menu.animating() && !menu.failed(), "Acknowledgement did not hand off to About after update"); draw(menu,"about-empty");
        const auto body=startup->content->catalogs().lookup("en","hacker-elite:public-server.about.body").message.text;
        const auto &caption = menu.about()->buttons.get("publicserver_message")->caption;
        require(caption.empty() && !menu.about()->buttons.get("firsttimeloading_text"),"Handoff retained old status controls/text");
        menu.update(8995);require(!caption.empty() && body.starts_with(caption) && caption!=body,"About caption did not reveal a native prefix");draw(menu,"about-partial");
        menu.update(9995);require(caption==body && !menu.animating(),"About caption missed its 2000-ms completion");draw(menu,"about-complete");
        release(menu,menu.about()->buttons.get("publicserver_ok")->bounds,9996);require(menu.publicMenu() && !menu.about(),"About OK did not enter the public-server menu");draw(menu,"menu-empty");
        menu.update(10246);draw(menu,"menu-moving");
        menu.update(10996);require(menu.publicMenu() && !menu.animating() && !menu.failed(),"Menu did not settle after both movements");draw(menu,"menu-complete");
        release(menu,menu.publicMenu()->buttons.get("publicserver_icon0")->bounds,10997);require(menu.about(),"Menu icon did not return to About");
        SDL_Event enter{};enter.type=SDL_EVENT_KEY_DOWN;enter.key.windowID=SDL_GetWindowID(window.get());enter.key.key=SDLK_RETURN;
        menu.event(enter,10998);require(menu.publicMenu() && !menu.about(),"Enter did not replace About during reveal");
        menu.update(11998);release(menu,menu.publicMenu()->buttons.get("publicserver_option1")->bounds,11999);
        require(menu.membership() && !menu.publicMenu() && !menu.animating(),"Membership did not present its immediate description");draw(menu,"membership");
        release(menu,menu.membership()->buttons.get("publicserver_cancel")->bounds,12000);require(menu.publicMenu() && menu.animating(),"Cancel did not restart menu movement");
        menu.update(13000);release(menu,menu.publicMenu()->buttons.get("publicserver_icon1")->bounds,13001);
        require(menu.membership() && !menu.failed(),"Menu icon did not reenter membership");
        menu.event(enter,13002);require(menu.registration() && !menu.membership(),"Membership Enter did not publish registration");draw(menu,"registration");
        menu.event(enter,13003);require(menu.registration()->messages.visible(),"Registration Enter did not validate the initial name");
        release(menu,menu.registration()->buttons.get("msgbox_close")->bounds,13004);
        { std::ofstream added(root / "active/Second.usr"); added << "second opaque profile"; }
        release(menu, menu.registration()->buttons.get("onboarding_return")->bounds, 100001);
        require(menu.login() && !menu.loading() && menu.login()->controls.buttons.get("userid_name") != oldName, "Return did not create fresh login controls");
        require(menu.login()->controls.buttons.get("userid_name")->caption.empty() && menu.login()->controls.buttons.get("userid_code")->caption.empty()
            && menu.login()->controls.buttons.get("username 1") && menu.login()->help.active(), "Return restored stale fields/roster/help"); draw(menu);
        release(menu, menu.login()->controls.buttons.get("newgame_text")->bounds, 100002);
        require(bool(menu.loading()), "New User label did not use the same route");
        release(menu, menu.loading()->buttons.get("onboarding_return")->bounds, 100003);
        menu.update(200000); require(menu.login() && !menu.loading(), "Discarded loading timer followed a new screen");
        release(menu,menu.login()->controls.buttons.get("newgame")->bounds,200001);
        for (const auto now : {202002U,203503U,204304U,205105U}) menu.update(now);
        require(menu.loading() && menu.loading()->buttons.get("dialler.number"),"Reentry did not reach a fresh dialler");
        release(menu,menu.loading()->buttons.get("onboarding_return")->bounds,205106);
        menu.update(300000); require(menu.login() && !menu.loading(),"Return during dialling retained a pending tick");
        const auto newBounds = menu.login()->controls.buttons.get("newgame")->bounds;
        release(menu, menu.login()->controls.buttons.get("exitgame")->bounds, 300001);
        require(menu.closeRequested(), "Exit lost its close request");
        release(menu, newBounds, 300002); require(menu.login() && !menu.loading(), "A later queued release escaped Exit termination");
    }
    if (!retail.empty()) {
        require(Detail::readFile(root / "active/Agent.usr", 1024) == original && fs::is_empty(root / "retired"), "Retail resource check changed disposable profiles");
        std::cout << "Video: " << SDL_GetCurrentVideoDriver() << "; renderer: " << SDL_GetRendererName(renderer.get()) << '\n';
        std::cout << "Read-only retail-resource entry, caption, Return and Exit passed with disposable storage\n";
        return;
    }
    auto originalContent = std::move(startup->content);
    const auto routed = [&](const char *pack) {
        startup->content = std::make_unique<const ContentSet>(ContentSet::load({base, root / pack}, &startup->data));
        require(startup->content->sha256() == defaults.sha256(), "Loading routes changed gameplay identity");
        return Frontend(*window, *renderer, *startup, 0);
    };
    {
        auto menu = routed("membership");
        release(menu, menu.login()->controls.buttons.get("newgame")->bounds, 100);
        Test::finishInitialLoading(menu, 100);
        require(menu.membership() && menu.membership()->buttons.get("review_benefits") && !menu.failed(),
                "Completion ignored the entry's replacement destination");
    }
    {
        auto menu = routed("membership");
        release(menu, menu.login()->controls.buttons.get("newgame")->bounds, 100);
        queueRelease(menu.loading()->buttons.get("onboarding_return")->bounds);
        SDL_Event enter{};
        enter.type = SDL_EVENT_KEY_DOWN;
        enter.key.windowID = SDL_GetWindowID(window.get());
        enter.key.key = SDLK_RETURN;
        check(SDL_PushEvent(&enter));
        SDL_Event event{};
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_MOUSE_BUTTON_UP || event.type == SDL_EVENT_KEY_DOWN)
                menu.event(event, 101);
        }
        menu.update(10000);
        require(menu.publicMenu() && !menu.loading() && !menu.failed(),
                "Queued Enter missed the new About screen or the retired timer ran");
    }
    {
        auto menu = routed("detour");
        release(menu, menu.login()->controls.buttons.get("newgame")->bounds, 100);
        const auto back = menu.loading()->buttons.get("onboarding_return");
        release(menu, back->bounds, 101);
        require(menu.failed() && menu.loading() && menu.loading()->messages.visible() &&
                    menu.loading()->buttons.contains(back) && !menu.registration() && !menu.session(),
                "Return bypassed Membership or destroyed the source after rejection");
        menu.loading()->messages.close();
        Test::finishInitialLoading(menu, 100);
        require(menu.about(), "Rejected Return consumed the pending completion");
    }
    {
        auto menu = routed("startup-form");
        std::shared_ptr<Button> retained;
        const auto publicPage = [&]() -> const PublicServerForm * {
            if (menu.about()) return menu.about();
            if (menu.publicMenu()) return menu.publicMenu();
            if (menu.membership()) return menu.membership();
            return menu.registration();
        };
        const auto controls = [&]() -> const ButtonManager & {
            if (menu.loading()) return menu.loading()->buttons;
            if (menu.menu()) return menu.menu()->buttons;
            if (const auto *page = publicPage()) return page->buttons;
            require(menu.login(), "No loading scenario controls");
            return menu.login()->controls.buttons;
        };
        const auto bytes = Detail::readFile(root / "initial_loading.lua", 65536);
        using enum ScriptKind;
        using Args = std::span<const ScriptValue>;
        ScriptProgram suite(std::string(bytes.begin(), bytes.end()), "initial_loading.lua", {
            {"screen", {}, String, [&](Args) -> std::string {
                if (menu.loading()) return std::string(menu.loading()->operation());
                if (menu.menu()) return std::string(menu.menu()->form.operation());
                if (const auto *page = publicPage()) return std::string(page->routeName());
                return menu.login() ? "login" : "";
            }},
            {"click", {String, Integer}, Nil, [&](Args args) -> ScriptValue {
                const auto button = controls().get(std::get<std::string>(args[0]));
                require(bool(button), "Missing loading scenario control");
                release(menu, button->bounds, static_cast<std::uint32_t>(std::get<std::int64_t>(args[1])));
                return {};
            }},
            {"remember", {String}, Nil, [&](Args args) -> ScriptValue {
                retained = controls().get(std::get<std::string>(args[0]));
                require(bool(retained), "Missing retained loading control");
                return {};
            }},
            {"retained", {}, Boolean, [&](Args) { return controls().contains(retained); }},
            {"finish_loading", {Integer}, Nil, [&](Args args) -> ScriptValue {
                Test::finishInitialLoading(menu, static_cast<std::uint32_t>(std::get<std::int64_t>(args[0])));
                return {};
            }},
            {"update", {Integer}, Nil, [&](Args args) -> ScriptValue {
                menu.update(static_cast<std::uint32_t>(std::get<std::int64_t>(args[0])));
                return {};
            }},
            {"failed", {}, Boolean, [&](Args) { return menu.failed(); }},
            {"session", {}, Boolean, [&](Args) { return bool(menu.session()); }},
            {"pixel", {Integer, Integer}, Integer, [&](Args args) -> std::int64_t {
                const SDL_Rect point{static_cast<int>(std::get<std::int64_t>(args[0])),
                                     static_cast<int>(std::get<std::int64_t>(args[1])), 1, 1};
                std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> pixels(
                    SDL_RenderReadPixels(renderer.get(), &point), SDL_DestroySurface);
                check(bool(pixels));
                Uint8 red, green, blue, alpha;
                check(SDL_ReadSurfacePixel(pixels.get(), 0, 0, &red, &green, &blue, &alpha));
                return (red << 16) | (green << 8) | blue;
            }},
        });
        std::get<std::monostate>(suite.invoke("standalone"));
    }
    startup->content = std::move(originalContent);
    for (const auto start : {std::uint32_t{0}, std::uint32_t{0xfffffff0}}) {
        LoadingSequence screen(startup->data, defaults, "en", startup->assets->fonts, false, start, "onboarding.connect", {}, startup->resources.get(), startup->resourceVariant);
        screen.update(start + 2000); require(statusText(screen).empty(), "Timer equality or wrap fired early");
        screen.update(start + 10000); require(statusText(screen).empty(), "Late frame skipped/backdated initial reveal");
        screen.update(start + 11500); require(statusText(screen) == native, "Late/wrapped reveal failed");
        screen.update(start + 11501); require(screen.buttons.get("loading.start_localhost") && !screen.buttons.get("loading.start_target"), "Late clock caught up past local diagram");
        screen.update(start + 50000); require(screen.buttons.get("loading.start_target")->bounds.x == 690, "Late arrival backdated movement");
        screen.update(start + 50250); require(screen.buttons.get("loading.start_target")->bounds.x == 590, "Wrapped movement failed");
        screen.cancel(); screen.update(start + 51000); require(!screen.animating() && !screen.buttons.get("onboarding_return"), "Cancelled loading owner retained callbacks");
    }
    {
        const std::uint32_t start=0U-5104U;
        LoadingSequence screen(startup->data,defaults,"en",startup->assets->fonts,false,start, "onboarding.connect",{},startup->resources.get(),startup->resourceVariant);
        for (const auto offset : {2001U,3502U,4303U,5104U}) screen.update(start+offset);
        auto number=screen.buttons.get("dialler.number"); require(number && number->caption.empty(),"Dialler ignored zero-origin first-interval gating after wrap");
        screen.update(109); require(number->caption.empty(),"First digit advanced at uptime equality");
        screen.update(110); require(number->caption=="2","First digit did not advance after startup-origin interval");
        screen.update(10000); require(number->caption=="23","Late frame caught up through multiple digits");
        screen.cancel(); screen.update(20000); require(!screen.buttons.get("dialler.number") && !screen.animating(),"Cancellation retained dialler work");
    }
    for (const auto variant : {ResourceVariant::MacOS, ResourceVariant::WindowsLinux}) {
        LoadingSequence screen(startup->data, defaults, "en", startup->assets->fonts, false, 0, "onboarding.connect", {}, startup->resources.get(), variant);
        screen.update(2001); screen.update(3502);
        LoadingSequenceView view(*renderer, startup->assets->fonts, startup->assets->theme); view.draw(screen);
        std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> pixels(SDL_RenderReadPixels(renderer.get(),nullptr),SDL_DestroySurface); check(bool(pixels));
        Uint8 r,g,b,a; check(SDL_ReadSurfacePixel(pixels.get(),230,200,&r,&g,&b,&a));
        require(r==(variant==ResourceVariant::MacOS?180:80) && g==90 && b==30, "Local computer art followed the host instead of the resource variant");
    }
    for (const auto phase : {"connecting", "acknowledging"}) {
        const auto content = ContentSet::load({base,root/(std::string("failed-")+phase)},&startup->data);
        LoadingSequence screen(startup->data,content,"en",startup->assets->fonts,false,0, "onboarding.connect",{},startup->resources.get(),startup->resourceVariant);
        screen.takeSoundCommands();
        if (std::string_view(phase)=="acknowledging") {
            for (const auto now : {2001U,3502U,4303U,5104U,5214U,5324U,5434U,5544U,5654U,5764U,5874U,5984U}) {
                screen.update(now); screen.takeSoundCommands();
            }
        }
        const auto number=screen.buttons.get("dialler.number");
        const auto accepted=statusText(screen);
        screen.update(std::string_view(phase)=="connecting"?2001:6094);
        require(screen.takeError().has_value() && screen.messages.visible() && screen.takeSoundCommands().empty()
            && statusText(screen)==accepted && screen.buttons.get("dialler.number")==number && !screen.buttons.get("loading.start_link"),
            "Failed caption published partial scene/cue/dialler effects");
        screen.update(100000); require(!screen.takeCompletionRequest() && screen.takeSoundCommands().empty(),"Failed controller continued or replayed cues");
        screen.messages.close();screen.buttons.activate("onboarding_return");require(screen.takeReturnRequest(),"Failed controller disabled Return");
    }
    for (const auto prefix : {"graphics/analyser/nonsecure", "graphics/dialler/one_h"}) {
        const bool dialler=std::string_view(prefix).find("dialler")!=std::string_view::npos;
        const auto image=root/(std::string(prefix)+".tif"), hidden=root/(std::string(prefix)+"-hidden.tif");
        fs::rename(image,hidden);
        for (const auto corrupt : {false,true}) {
            if (corrupt) { std::ofstream file(image); file<<"invalid TIFF"; }
            LoadingSequence screen(startup->data,defaults,"en",startup->assets->fonts,false,0, "onboarding.connect",{},startup->resources.get(),startup->resourceVariant);
            screen.takeSoundCommands(); screen.update(2001);
            if (dialler) { screen.update(3502);screen.update(4303);screen.takeSoundCommands();screen.update(5104); }
            else screen.update(3502);
            require(screen.takeError().has_value() && !screen.buttons.get(dialler?"dialler.bg":"loading.start_localhost")
                && screen.takeSoundCommands().empty(),"Unavailable resource published partial controls/cues");
            screen.buttons.activate("onboarding_return");require(screen.takeReturnRequest(),"Resource failure disabled Return");
        }
        fs::remove(image);fs::rename(hidden,image);
    }
    {
        const auto content = ContentSet::load({base, root / "headline", root / "translation"}, &startup->data);
        require(content.sha256() == defaults.sha256(), "A replacement layout changed gameplay identity");
        for (const auto &locale : {std::string("en"), std::string("fr")}) {
            LoadingSequence screen(startup->data, content, locale, startup->assets->fonts, false, 0, "onboarding.connect");
            const auto label = screen.buttons.get("headline");
            require(label && !screen.buttons.get("firsttimeloading_text") && label->caption.empty(),
                    "A replacement inherited the default status");
            screen.update(100);
            const auto expected = locale == "en" ? native : "A\u0301V";
            require(!screen.takeError() && label->caption == expected && label->bounds.x == 40 &&
                    label->bounds.y == (locale == "en" ? 100 : 160) && label->bounds.w == 600,
                    "Caption did not use the selected message, layout or deadline");
            LoadingSequenceView view(*renderer, startup->assets->fonts, startup->assets->theme);
            view.draw(screen);
            check(SDL_RenderPresent(renderer.get()));
            screen.update(101);
            const auto failure = screen.takeError();
            require(failure && failure->find("Region exceeds the canvas") != std::string::npos &&
                    screen.buttons.contains(label) && label->caption == expected && !screen.buttons.get("loading.unexpected") &&
                    !screen.takeCompletionRequest(), "Invalid caption bounds published a partial frame");
        }
    }
    {
        const auto content=ContentSet::load({base,root/"translation"},&startup->data);
        const auto identity=content.sha256();
        require(identity==defaults.sha256(),"Translation changed gameplay identity");
        LoadingSequence screen(startup->data,content,"fr",startup->assets->fonts,false,0, "onboarding.connect",{},startup->resources.get(),startup->resourceVariant);
        fs::remove_all(root/"translation");
        // Native binary32 rate rounds the exact half-duration below one grapheme.
        screen.update(2001);
        screen.update(2752);
        const auto bounds = screen.buttons.get("firsttimeloading_text")->bounds;
        require(statusText(screen) == "A\u0301" && bounds.x == 10 && bounds.y == 738 && bounds.w == 1004 && bounds.h == 20,
                "French reveal split a grapheme or lost the translated footer");
        screen.update(3501);require(statusText(screen)=="A\u0301V","French caption did not finish at native duration");
        for (const auto now : {3502U,4303U,5104U,5214U,5324U,5434U,5544U,5654U,5764U,5874U,5984U,6094U,6894U})screen.update(now);
        require(statusText(screen)=="Reprise" && !screen.takeError(),"French acknowledgement changed native flow");
        LoadingSequenceView view(*renderer,startup->assets->fonts,startup->assets->theme);view.draw(screen);check(SDL_RenderPresent(renderer.get()));
        screen.update(6995);require(screen.takeCompletionRequest(),"Translated flow lost handoff");
    }
    // Candidate preparation must retain the active Login/input owner on failure.
    {
        Resources resources;resources.load(root,ResourceVariant::MacOS);
        auto assets=std::make_unique<LoginAssets>(resources,std::vector<std::vector<std::uint8_t>>{Detail::readFile(fallback,Detail::maxResourceBytes)});
        CatalogLoginData candidate{startup->data,std::make_unique<const ContentSet>(ContentSet::load({base,root/"failed-entry"},&startup->data)),std::move(assets),"en",false,{},{},{},{}};
        candidate.resources=std::make_unique<Resources>();candidate.resources->load(root,ResourceVariant::MacOS);
        candidate.resourceVariant=ResourceVariant::MacOS;
        Frontend menu(*window,*renderer,candidate,0);auto originalName=menu.login()->controls.buttons.get("userid_name");
        focusName(menu);require(menu.login()->input.replace("userid_name","Retained"),"Could not prepare failed-entry field");
        release(menu,menu.login()->controls.buttons.get("newgame")->bounds,100);
        require(menu.login() && !menu.loading() && menu.failed() && originalName->caption=="Retained" && SDL_TextInputActive(window.get()),"Failed entry discarded login/input");
    }
    {
        LoadingSequence screen(startup->data, defaults, "fr", startup->assets->fonts, false, 0, "onboarding.connect", {}, startup->resources.get(), startup->resourceVariant);
        LoadingSequenceView view(*renderer, startup->assets->fonts, startup->assets->theme);
        screen.update(2001); screen.update(3501); require(!screen.takeError() && !statusText(screen).empty(), "Fallback status failed Unicode/layout validation");
        view.draw(screen); check(SDL_RenderPresent(renderer.get()));
        for (const auto now : {3502U,4303U,5104U,5214U,5324U,5434U,5544U,5654U,5764U,5874U,5984U,6094U,6894U}) screen.update(now);
        require(!screen.takeError() && !statusText(screen).empty() && statusText(screen).find("acknowledgment")!=std::string::npos,
            "Fallback acknowledgement failed its catalog/reveal/layout route");
        view.draw(screen); check(SDL_RenderPresent(renderer.get()));
    }
    {
        auto cancellation = std::make_shared<std::atomic_bool>(false);
        LoadingSequence screen(startup->data, defaults, "en", startup->assets->fonts, false, 0, "onboarding.connect", cancellation);
        cancellation->store(true); screen.update(10000);
        require(statusText(screen).empty() && !screen.takeError() && !screen.animating(), "Owner cancellation ran pending work or showed failure");
    }
    require(Detail::readFile(root / "active/Agent.usr", 1024) == original && fs::is_empty(root / "retired"), "Onboarding entry/return changed profiles");
    std::cout << "Video: " << SDL_GetCurrentVideoDriver() << "; renderer: " << SDL_GetRendererName(renderer.get()) << '\n';
    std::cout << "Pack initial loading, strict/wrapped clocks, translations, scoped Return, failure isolation and rendering passed\n";
}
}
int main(int argc, char *argv[]) {
    try {
        if (argc != 5 && argc != 6) return 2;
        const auto path = [](const char *v) { const std::string_view s(v); return fs::path(std::u8string(s.begin(), s.end())); };
        run(path(argv[1]), path(argv[2]), path(argv[3]), path(argv[4]), argc == 6 ? path(argv[5]) : fs::path{}); return 0;
    } catch (const std::exception &error) { std::cerr << "Initial loading: " << error.what() << '\n'; return 1; }
}
