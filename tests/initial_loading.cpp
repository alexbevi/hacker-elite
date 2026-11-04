// SPDX-License-Identifier: GPL-3.0-or-later

#include "app/frontend.h"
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
    return loadCatalogLogin(static_cast<int>(argv.size()), argv.data(), 1, true);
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
    const auto release = [&](Frontend &menu, SDL_Rect bounds, std::uint32_t now) {
        SDL_Event event{}; event.type = SDL_EVENT_MOUSE_BUTTON_UP; event.button.windowID = SDL_GetWindowID(window.get()); event.button.button = SDL_BUTTON_LEFT;
        check(SDL_RenderCoordinatesToWindow(renderer.get(), bounds.x + bounds.w / 2.f, bounds.y + bounds.h / 2.f, &event.button.x, &event.button.y));
        check(SDL_PushEvent(&event)); bool delivered = false;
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
        require(menu.loading()->text().empty() && menu.animating(), "Entry was not blank and waiting"); draw(menu, "blank");
        menu.update(3000); require(menu.loading()->text().empty(), "Equality dispatched the strict 2000-ms timer");
        menu.update(3001); require(menu.loading()->text().empty(), "Caption was backdated instead of starting at dispatch");
        menu.update(3751); require(!menu.loading()->text().empty() && native.starts_with(menu.loading()->text()) && menu.loading()->text() != native, "Caption did not reveal an intermediate prefix"); draw(menu, "partial");
        menu.update(4501); require(menu.loading()->text() == native && menu.animating() && !menu.failed(), "1500-ms caption or continuation timer failed"); draw(menu, "complete");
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
        const std::array<const char *,9> prefixes{"2","23","234","234.7","234.77","234.773","234.773.0.6","234.773.0.66","234.773.0.666"};
        const std::array<const char *,9> keys{"two","three","four","seven","seven","three","six","six","six"};
        for (std::size_t i=0;i<prefixes.size();++i) {
            const auto now=6104+static_cast<std::uint32_t>(i)*110;
            if (i) { menu.update(now-1); require(number->caption==prefixes[i-1],"Digit advanced at 109-ms equality"); menu.update(now); }
            require(number->caption==prefixes[i] && menu.loading()->buttons.highlighted()==menu.loading()->buttons.get(std::string("dialler.")+keys[i]),
                "Dialler lost digit, skipped punctuation/zero prefix or repeated-key highlight");
        }
        menu.update(7093); require(menu.loading()->buttons.get("dialler.number")==number, "Dialler completed without its extra eligible pass");
        menu.update(7094); require(!menu.loading()->buttons.get("dialler.number") && menu.loading()->buttons.get("loading.start_link")
            && menu.loading()->text().empty(), "Completion failed to publish acknowledgement and remove dialler"); draw(menu,"ack-start");
        menu.update(7494); require(!menu.loading()->text().empty() && menu.loading()->text()!="Awaiting connection acknowledgment from UPLINK...", "Acknowledgement did not reveal");
        menu.update(7894); require(menu.loading()->text()=="Awaiting connection acknowledgment from UPLINK..." && menu.animating(), "Acknowledgement missed 800-ms completion or its 900-ms timer"); draw(menu,"acknowledged");
        menu.update(7994); require(menu.animating(), "Continuation timer dispatched at 900-ms equality");
        menu.update(7995); require(menu.about() && !menu.loading() && menu.animating() && !menu.failed(), "Acknowledgement did not hand off to About after update"); draw(menu,"about-empty");
        const auto body=startup->content->catalogs().lookup("en","org.hackerelite.base:public-server.about.body").message.text;
        require(menu.about()->text().empty() && !menu.about()->buttons.get("firsttimeloading_text"),"Handoff retained old status controls/text");
        menu.update(8995);require(!menu.about()->text().empty() && body.starts_with(menu.about()->text()) && menu.about()->text()!=body,"About caption did not reveal a native prefix");draw(menu,"about-partial");
        menu.update(9995);require(menu.about()->text()==body && !menu.animating(),"About caption missed its 2000-ms completion");draw(menu,"about-complete");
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
    for (const auto start : {std::uint32_t{0}, std::uint32_t{0xfffffff0}}) {
        LoadingSequence screen(startup->data, defaults, "en", startup->assets->fonts, false, start, {}, startup->resources.get(), startup->resourceVariant);
        screen.update(start + 2000); require(screen.text().empty(), "Timer equality or wrap fired early");
        screen.update(start + 10000); require(screen.text().empty(), "Late frame skipped/backdated initial reveal");
        screen.update(start + 11500); require(screen.text() == native, "Late/wrapped reveal failed");
        screen.update(start + 11501); require(screen.buttons.get("loading.start_localhost") && !screen.buttons.get("loading.start_target"), "Late clock caught up past local diagram");
        screen.update(start + 50000); require(screen.buttons.get("loading.start_target")->bounds.x == 690, "Late arrival backdated movement");
        screen.update(start + 50250); require(screen.buttons.get("loading.start_target")->bounds.x == 590, "Wrapped movement failed");
        screen.cancel(); screen.update(start + 51000); require(!screen.animating() && !screen.buttons.get("onboarding_return"), "Cancelled loading owner retained callbacks");
    }
    for (const auto variant : {"silent", "unicode", "custom", "maximum", "replace-failure", "advance-failure", "after-wait", "after-caption", "wrong-result",
            "duplicate-wait", "duplicate-caption", "foreign", "negative", "ambiguous-wait", "loop", "no-navigation-api", "layout"}) {
        const auto content = ContentSet::load({base, root / variant}, &startup->data);
        if (std::string_view(variant) == "custom") fs::remove_all(root / variant / "scripts");
        LoadingSequence screen(startup->data, content, "fr", startup->assets->fonts, false, 0);
        LoadingSequenceView view(*renderer, startup->assets->fonts, startup->assets->theme);
        if (std::string_view(variant) == "silent") {
            screen.update(10000); require(screen.text().empty() && !screen.animating() && !screen.takeError(), "Suppression called the default rule");
        } else if (std::string_view(variant) == "unicode") {
            screen.update(1); require(screen.text() == "A\u0301", "Reveal split a combining grapheme");
            screen.update(2); require(screen.text() == "A\u0301V" && !screen.takeError(), "Unicode custom caption failed");
        } else if (std::string_view(variant) == "custom") {
            screen.update(0); require(screen.text().empty(), "Zero wait recursed at equality");
            screen.update(1); require(screen.text().empty(), "Advance/reveal was backdated");
            screen.update(2); require(screen.text().empty(), "More than one scheduled invocation ran per update");
            screen.update(3); require(screen.text() == "Rep", "Custom phase/state/localized caption did not advance once per pass");
            screen.update(4); require(screen.text() == "Reprise" && !screen.takeError(), "Custom French caption/retained source failed");
        } else if (std::string_view(variant) == "replace-failure") {
            screen.update(1); screen.update(3); require(screen.text() == "A\u0301V", "Initial accepted caption failed");
            screen.update(102); require(screen.takeError().has_value() && screen.text() == "A\u0301V", "Failed call published its replacement caption");
            screen.update(10000); require(screen.text() == "A\u0301V", "Failed replacement retained its next timer");
        } else if (std::string_view(variant) == "maximum") {
            screen.update(2147483646); require(screen.text().empty(), "Maximum wait fired at equality");
            screen.update(2147483647); screen.update(2147483648U);
            require(screen.text() == "A\u0301V" && !screen.takeError(), "Maximum supported wait/reveal failed");
        } else {
            screen.update(1); require(screen.takeError().has_value() && screen.messages.visible() && screen.text().empty(), "Bad script published effects or lacked explicit failure");
            screen.update(10000); require(screen.text().empty(), "Failed script continued its staged timer/caption");
            screen.buttons.activate("onboarding_return"); require(screen.takeReturnRequest(), "Custom failure trapped the player");
        }
        view.draw(screen); check(SDL_RenderPresent(renderer.get()));
    }
    for (const auto variant : {"scene-custom", "scene-later-failure", "scene-error", "scene-duplicate", "scene-missing", "scene-unknown-image", "scene-invalid-id",
            "scene-negative", "scene-zero", "scene-duration", "scene-duplicate-move", "scene-limit", "scene-without-feature"}) {
        const auto content = ContentSet::load({base, root / variant}, &startup->data);
        LoadingSequence screen(startup->data, content, "en", startup->assets->fonts, false, 0, {}, startup->resources.get(), startup->resourceVariant);
        if (std::string_view(variant) == "scene-custom") {
            auto art = screen.buttons.get("loading.art"); require(art && art->bounds.x == 10 && art->bounds.w == 1, "Custom scene did not publish");
            screen.update(1); require(art->bounds.x == 10 && art->bounds.y == 40, "Signed fractional movement did not truncate");
            screen.update(2); require(art->bounds.x == 9 && art->bounds.y == 41, "Custom movement did not interpolate");
            screen.update(4); require(art->bounds.x == 8 && art->bounds.y == 42 && !screen.animating(), "Custom movement completion failed");
            LoadingSequenceView view(*renderer, startup->assets->fonts, startup->assets->theme); view.draw(screen);
            std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> pixels(SDL_RenderReadPixels(renderer.get(),nullptr),SDL_DestroySurface); check(bool(pixels));
            Uint8 r,g,b,a; check(SDL_ReadSurfacePixel(pixels.get(),1023,50,&r,&g,&b,&a));
            require(r==77 && g==128 && b==255, "Horizontal connection coverage/colour/clipping changed");
            check(SDL_ReadSurfacePixel(pixels.get(),1020,50,&r,&g,&b,&a)); require(r!=77 || g!=128 || b!=255, "Connection included its excluded first column");
            check(SDL_ReadSurfacePixel(pixels.get(),1023,52,&r,&g,&b,&a)); require(r!=77 || g!=128 || b!=255, "Connection exceeded two rows");
            check(SDL_ReadSurfacePixel(pixels.get(),8,42,&r,&g,&b,&a)); require(r==180 && g==90 && b==30, "Image did not use native opaque RGB draw");
            screen.buttons.pointer(PointerAction::Move,8,42); require(screen.buttons.highlighted()==art, "Image lost default pointer callbacks");
            screen.buttons.pointer(PointerAction::Move,1023,50); require(screen.buttons.highlighted()==art, "Passive link changed hover state");
            screen.buttons.pointer(PointerAction::Up,939,20); require(screen.takeReturnRequest(), "Custom overlapping art intercepted engine Return");
        } else if (std::string_view(variant) == "scene-later-failure") {
            auto accepted = screen.buttons.get("loading.accepted"); require(accepted && screen.animating(), "Accepted scene failed");
            screen.update(1); require(screen.takeError().has_value() && !screen.buttons.get("loading.rejected") && accepted->bounds.x==10,
                "Failed exported call published scene changes or advanced cancelled movement");
            screen.update(1000); require(accepted->bounds.x==10, "Failed scene retained movement");
        } else {
            require(screen.takeError().has_value() && screen.messages.visible() && !screen.buttons.get("loading.staged")
                && !screen.buttons.get("loading.line") && !screen.buttons.get("loading.same"), "Rejected scene command published partial controls");
            screen.update(10000); require(!screen.buttons.get("loading.start_localhost"), "Scene failure called the default rule");
            screen.buttons.activate("onboarding_return"); require(screen.takeReturnRequest(), "Scene failure disabled Return");
        }
    }
    for (const auto variant : {"dialler-custom", "dialler-redial", "dialler-rollback", "dialler-later-failure", "dialler-missing", "dialler-bad-digit", "dialler-bad-prefix",
            "dialler-long-prefix", "dialler-duplicate", "dialler-origin", "dialler-without-feature", "dialler-small-diagonal"}) {
        const auto content=ContentSet::load({base,root/variant},&startup->data);
        LoadingSequence screen(startup->data,content,"en",startup->assets->fonts,false,0,{},startup->resources.get(),startup->resourceVariant);
        LoadingSequenceView view(*renderer,startup->assets->fonts,startup->assets->theme);
        if (std::string_view(variant)=="dialler-custom") {
            auto number=screen.buttons.get("dialler.number"); require(number && number->caption=="1.0.22" && screen.buttons.highlighted()==screen.buttons.get("dialler.two"), "Custom dialler policy did not publish");
            view.draw(screen);
            std::unique_ptr<SDL_Surface,decltype(&SDL_DestroySurface)> pixels(SDL_RenderReadPixels(renderer.get(),nullptr),SDL_DestroySurface); check(bool(pixels));
            Uint8 r,g,b,a; check(SDL_ReadSurfacePixel(pixels.get(),436,170,&r,&g,&b,&a));
            require(r==210 && g==30 && b==40,"Programmatic highlight did not draw the highlighted bitmap");
            screen.buttons.pointer(PointerAction::Down,400,170); view.draw(screen);
            screen.buttons.pointer(PointerAction::Up,400,170); require(number->caption=="1.0.22","Manual keypad release edited the scripted prefix");
            screen.update(0); require(screen.buttons.get("dialler.number")==number,"Zero wait advanced at equality");
            screen.update(1); require(!screen.buttons.get("dialler.bg") && !screen.buttons.get("dialler.number") && screen.buttons.get("loading.done"),"Custom completion did not remove widget");
            view.draw(screen); pixels.reset(SDL_RenderReadPixels(renderer.get(),nullptr)); check(bool(pixels));
            check(SDL_ReadSurfacePixel(pixels.get(),1011,761,&r,&g,&b,&a)); require(r==77 && g==128 && b==255,"Diagonal first covered pixel changed");
            check(SDL_ReadSurfacePixel(pixels.get(),1011,762,&r,&g,&b,&a)); require(r==77 && g==128 && b==255,"Diagonal lost its second covered row");
            check(SDL_ReadSurfacePixel(pixels.get(),1010,760,&r,&g,&b,&a)); require(r!=77 || g!=128 || b!=255,"Diagonal included its excluded origin");
        } else if (std::string_view(variant)=="dialler-redial") {
            auto number=screen.buttons.get("dialler.number"); screen.update(1);
            require(number && number->caption=="1" && number->bounds.x==400 && screen.buttons.get("dialler.number")==number,"Visible redial changed retained geometry/caption");
            screen.update(2); auto replacement=screen.buttons.get("dialler.number");
            require(replacement && replacement!=number && replacement->bounds.x==410 && replacement->bounds.y==288 && replacement->caption=="3","Hide/show did not recreate widget controls");
        } else if (std::string_view(variant)=="dialler-later-failure") {
            const auto number=screen.buttons.get("dialler.number"); require(number && number->caption=="1","Initial widget failed");
            screen.update(1); require(screen.takeError().has_value() && screen.buttons.get("dialler.number")==number && number->caption=="1"
                && !screen.buttons.get("loading.rejected"),"Failed call published widget removal or diagonal");
        } else require(screen.takeError().has_value() && !screen.buttons.get("dialler.bg") && !screen.buttons.get("loading.bad"),"Invalid dialler command published controls");
        screen.buttons.activate("onboarding_return"); require(screen.takeReturnRequest(),"Dialler failure disabled Return");
    }
    for (const auto variant : {"number-empty", "number-trailing", "number-invalid"}) {
        const auto content=ContentSet::load({base,root/variant},&startup->data);
        LoadingSequence screen(startup->data,content,"en",startup->assets->fonts,false,0,{},startup->resources.get(),startup->resourceVariant);
        for (const auto now : {2001U,3502U,4303U,5104U}) screen.update(now);
        if (std::string_view(variant)=="number-empty") require(screen.buttons.get("loading.start_link") && !screen.buttons.get("dialler.number"),"Empty number did not complete in its first eligible pass");
        else {
            auto number=screen.buttons.get("dialler.number"); require(bool(number),"Nonempty number failed to show widget");
            require(number->caption==(std::string_view(variant)=="number-trailing"?"1":""),"Invalid suffix changed the displayed prefix");
            screen.update(5213); require(screen.buttons.get("dialler.number")==number,"Skipped bytes ignored strict pacing");
            screen.update(5214);
            if (std::string_view(variant)=="number-trailing") {
                require(screen.buttons.get("dialler.number")==number && number->caption=="1","Trailing invalid bytes did not consume a pass");
                screen.update(5324);
            }
            require(!screen.buttons.get("dialler.number") && screen.buttons.get("loading.start_link"),"Skipped suffix failed to complete on its following pass");
        }
        require(!screen.takeError(),"Default number progression failed");
    }
    {
        const std::uint32_t start=0U-5104U;
        LoadingSequence screen(startup->data,defaults,"en",startup->assets->fonts,false,start,{},startup->resources.get(),startup->resourceVariant);
        for (const auto offset : {2001U,3502U,4303U,5104U}) screen.update(start+offset);
        auto number=screen.buttons.get("dialler.number"); require(number && number->caption.empty(),"Dialler ignored zero-origin first-interval gating after wrap");
        screen.update(109); require(number->caption.empty(),"First digit advanced at uptime equality");
        screen.update(110); require(number->caption=="2","First digit did not advance after startup-origin interval");
        screen.update(10000); require(number->caption=="23","Late frame caught up through multiple digits");
        screen.cancel(); screen.update(20000); require(!screen.buttons.get("dialler.number") && !screen.animating(),"Cancellation retained dialler work");
    }
    for (const auto variant : {ResourceVariant::MacOS, ResourceVariant::WindowsLinux}) {
        LoadingSequence screen(startup->data, defaults, "en", startup->assets->fonts, false, 0, {}, startup->resources.get(), variant);
        screen.update(2001); screen.update(3502);
        LoadingSequenceView view(*renderer, startup->assets->fonts, startup->assets->theme); view.draw(screen);
        std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> pixels(SDL_RenderReadPixels(renderer.get(),nullptr),SDL_DestroySurface); check(bool(pixels));
        Uint8 r,g,b,a; check(SDL_ReadSurfacePixel(pixels.get(),230,200,&r,&g,&b,&a));
        require(r==(variant==ResourceVariant::MacOS?180:80) && g==90 && b==30, "Local computer art followed the host instead of the resource variant");
    }
    for (const auto prefix : {"graphics/analyser/nonsecure", "graphics/dialler/one_h"}) {
        const bool dialler=std::string_view(prefix).find("dialler")!=std::string_view::npos;
        const auto content=ContentSet::load({base,root/(dialler?"dialler-custom":"scene-custom")},&startup->data);
        const auto control=dialler?"dialler.bg":"loading.art";
        const auto image=root/(std::string(prefix)+".tif"), hidden=root/(std::string(prefix)+"-hidden.tif");
        fs::rename(image,hidden);
        {
            LoadingSequence screen(startup->data,content,"en",startup->assets->fonts,false,0,{},startup->resources.get(),startup->resourceVariant);
            require(screen.takeError().has_value() && !screen.buttons.get(control), "Missing resource published presentation controls");
        }
        { std::ofstream corrupt(image); corrupt<<"invalid TIFF"; }
        {
            LoadingSequence screen(startup->data,content,"en",startup->assets->fonts,false,0,{},startup->resources.get(),startup->resourceVariant);
            require(screen.takeError().has_value() && !screen.buttons.get(control), "Corrupt resource published presentation controls");
        }
        fs::remove(image); fs::rename(hidden,image);
    }
    for (const auto variant : {"module", "missing-feature"}) {
        const auto content = ContentSet::load({base, root / variant}, &startup->data);
        bool rejected = false;
        try { LoadingSequence screen(startup->data, content, "en", startup->assets->fonts, false, 0); }
        catch (const std::exception &) { rejected = true; }
        require(rejected, "Invalid loading provider initialized");
    }
    // Share ICU while preparing candidate content/assets beside an active screen.
    for (const auto variant : {"module", "missing-feature", "after-wait", "skip", "failed-request"}) {
        Resources resources; resources.load(root, ResourceVariant::MacOS);
        auto assets = std::make_unique<LoginAssets>(resources, std::vector<std::vector<std::uint8_t>>{Detail::readFile(fallback, Detail::maxResourceBytes)});
        assets->loadPointerImages(resources);
        CatalogLoginData candidate{startup->data, std::make_unique<const ContentSet>(ContentSet::load({base, root / variant}, &startup->data)),
            std::move(assets), "en", false, {}, {}, {}, {}};
        candidate.resources = std::make_unique<Resources>();
        candidate.resources->load(root, ResourceVariant::MacOS);
        candidate.resourceVariant = ResourceVariant::MacOS;
        Frontend menu(*window, *renderer, candidate, 0); auto originalName = menu.login()->controls.buttons.get("userid_name");
        focusName(menu);
        require(menu.login()->input.replace("userid_name", "Retained"), "Could not set field before failed/suppressed entry");
        release(menu, menu.login()->controls.buttons.get("newgame")->bounds, 100);
        require(menu.login() && !menu.loading() && originalName->caption == "Retained" && SDL_TextInputActive(window.get()), "Failed/suppressed entry discarded login/input");
        require(std::string_view(variant) == "skip" ? !menu.failed() : menu.failed(), "Provider failure and intentional suppression were confused");
    }
    {
        LoadingSequence screen(startup->data, defaults, "en-xa", startup->assets->fonts, false, 0, {}, startup->resources.get(), startup->resourceVariant);
        LoadingSequenceView view(*renderer, startup->assets->fonts, startup->assets->theme);
        screen.update(2001); screen.update(3501); require(!screen.takeError() && screen.text().starts_with("⟦"), "Pseudo status failed Unicode/layout validation");
        view.draw(screen); check(SDL_RenderPresent(renderer.get()));
        for (const auto now : {3502U,4303U,5104U,5214U,5324U,5434U,5544U,5654U,5764U,5874U,5984U,6094U,6894U}) screen.update(now);
        require(!screen.takeError() && screen.text().starts_with("⟦") && screen.text().find("acknowledgment")!=std::string::npos,
            "Pseudo acknowledgement failed its catalog/reveal/layout route");
        view.draw(screen); check(SDL_RenderPresent(renderer.get()));
    }
    {
        auto cancellation = std::make_shared<std::atomic_bool>(false);
        LoadingSequence screen(startup->data, defaults, "en", startup->assets->fonts, false, 0, cancellation);
        cancellation->store(true); screen.update(10000);
        require(screen.text().empty() && !screen.takeError() && !screen.animating(), "Owner cancellation ran pending work or showed failure");
    }
    require(Detail::readFile(root / "active/Agent.usr", 1024) == original && fs::is_empty(root / "retired"), "Onboarding entry/return changed profiles");
    std::cout << "Video: " << SDL_GetCurrentVideoDriver() << "; renderer: " << SDL_GetRendererName(renderer.get()) << '\n';
    std::cout << "Selected initial loading, strict/wrapped clocks, scoped return, replacement/error isolation and rendering passed\n";
}
}
int main(int argc, char *argv[]) {
    try {
        if (argc != 5 && argc != 6) return 2;
        const auto path = [](const char *v) { const std::string_view s(v); return fs::path(std::u8string(s.begin(), s.end())); };
        run(path(argv[1]), path(argv[2]), path(argv[3]), path(argv[4]), argc == 6 ? path(argv[5]) : fs::path{}); return 0;
    } catch (const std::exception &error) { std::cerr << "Initial loading: " << error.what() << '\n'; return 1; }
}
