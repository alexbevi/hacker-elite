// SPDX-License-Identifier: GPL-3.0-or-later

#include "app/frontend.h"
#include "initial_loading_fixture.h"
#include "resources/detail.h"
#include "scripts/program.h"
#include <SDL3/SDL_main.h>
#include <array>
#include <cstdlib>
#include <iostream>

namespace {
using namespace HackerElite;
namespace fs=std::filesystem;
void require(bool value,const char *why) { if(!value)throw std::runtime_error(why); }
void check(bool value) { if(!value)throw std::runtime_error(SDL_GetError()); }
struct SdlLifetime { ~SdlLifetime(){SDL_Quit();} };
std::string utf8(const fs::path &p) { const auto value=p.u8string();return {value.begin(),value.end()}; }
void run(const fs::path &root,const fs::path &data,const fs::path &base,const fs::path &fallback) {
    std::vector<std::string> args{"test","--login","macos",utf8(root),utf8(data),utf8(base),"--profiles",utf8(root/"active"),"--fallback",utf8(fallback)};
    std::vector<char*> argv;for(auto &arg:args)argv.push_back(arg.data());
    auto shared=loadCatalogLogin(static_cast<int>(argv.size()),argv.data(),1);
    const auto original=Detail::readFile(root/"active/Agent.usr",1024);
    const SdlLifetime sdl;check(SDL_Init(SDL_INIT_VIDEO));
    std::unique_ptr<SDL_Window,decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("Hacker Elite gateway explanation",1024,768,0),SDL_DestroyWindow);check(bool(window));
    std::unique_ptr<SDL_Renderer,decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(),nullptr),SDL_DestroyRenderer);check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(),1024,768,SDL_LOGICAL_PRESENTATION_LETTERBOX));
    const auto page = [&](const ContentSet &content, std::string locale) {
        shared->locale = std::move(locale);
        return std::make_unique<PublicServerForm>(*renderer, *shared, content, 100,
                                                   PublicServerPageHost{}, PublicServerForm::selected);
    };
    const auto key = [&](PublicServerForm &screen, SDL_Keycode code, SDL_WindowID id = 0) {
        SDL_Event event{};
        event.type = SDL_EVENT_KEY_DOWN;
        event.key.windowID = id ? id : SDL_GetWindowID(window.get());
        event.key.key = code;
        screen.event(event);
        return screen.takeRequest(true, 101);
    };
    const auto connects = [&](PublicServerForm &screen, SDL_Keycode code) {
        auto request = key(screen, code);
        return request && std::holds_alternative<PublicServerForm::Connect>(*request);
    };
    const auto &defaults=*shared->content;
    {
        auto screen=page(defaults,"en");
        const auto title=screen->buttons.get("gateway_maintitle"),subtitle=screen->buttons.get("gateway_subtitle"),body=screen->buttons.get("gateway_explanation"),done=screen->buttons.get("gateway_done");
        require(body && body->caption.size() == 601 && !screen->animating(),
                "Native explanation was not immediate and complete");
        require(title && title->caption=="Uplink Registration" && title->bounds.x==80 && title->bounds.y==60 && title->bounds.w==350 && title->bounds.h==25,"Explanation title changed");
        require(subtitle && subtitle->caption=="Your Gateway computer" && subtitle->bounds.y==80 && subtitle->bounds.h==20,"Explanation subtitle changed");
        require(body->bounds.x==100 && body->bounds.y==130 && body->bounds.w==380 && body->bounds.h==270,"Explanation body rectangle changed");
        require(done && done->caption=="Done" && done->tooltip=="Click here when finished" && done->bounds.x==270 && done->bounds.y==380 && done->bounds.w==100 && done->bounds.h==20,"Done presentation changed");
        const auto server=screen->buttons.get("start_target");require(server && server->bounds.x==490 && server->bounds.y==320 && server->bounds.w==100 && server->bounds.h==100,"Retained server geometry changed");
        screen->draw();
        std::unique_ptr<SDL_Surface,decltype(&SDL_DestroySurface)> pixels(SDL_RenderReadPixels(renderer.get(),nullptr),SDL_DestroySurface);check(bool(pixels));
        if (const auto directory = std::getenv("HACKER_ELITE_CAPTURE_DIR"))
            check(SDL_SaveBMP(pixels.get(), (fs::path(directory) / "explanation.bmp").string().c_str()));
        Uint8 r,g,b,a;check(SDL_ReadSurfacePixel(pixels.get(),500,330,&r,&g,&b,&a));
        // NONE copies source alpha into RGBA targets; RGB-only windows report 255.
        const Uint8 expectedAlpha=SDL_ISPIXELFORMAT_ALPHA(pixels->format)?216:255;
        if(std::array{r,g,b,a}!=std::array<Uint8,4>{180,90,30,expectedAlpha})throw std::runtime_error("Server pixel RGBA="+std::to_string(r)+","+std::to_string(g)+","+std::to_string(b)+","+std::to_string(a)
            +"; surface="+std::to_string(pixels->w)+"x"+std::to_string(pixels->h)+"; format="+SDL_GetPixelFormatName(pixels->format));
        const auto background=shared->assets->theme.color("Background").rgb();unsigned ink=0;
        for(int y=140;y<370;++y)for(int x=110;x<470;++x){check(SDL_ReadSurfacePixel(pixels.get(),x,y,&r,&g,&b,&a));if(r!=background.r || g!=background.g || b!=background.b)++ink;}
        require(ink>0,"Explanation text disappeared under the server scissor");check(SDL_RenderPresent(renderer.get()));
        screen->buttons.pointer(PointerAction::Move, 110, 140);
        screen->buttons.pointer(PointerAction::Up, 110, 140);
        require(!screen->buttons.highlighted() && !screen->takeRequest(true, 101), "Passive body handled input");
        require(!key(*screen, SDLK_RETURN, SDL_GetWindowID(window.get()) + 1), "Foreign-window Enter navigated");
        require(connects(*screen, SDLK_KP_ENTER) && !screen->takeRequest(true, 101),
                "Keypad Enter did not publish exactly one connection request");
        unsigned invoked = 0;
        done->on(PointerAction::Up, [&](Button &) { ++invoked; });
        require(!key(*screen, SDLK_RETURN) && invoked == 1, "Enter bypassed the retained Done callback");
        // Accepted CPU/image uploads survive removal of their loose source file.
        const auto image=root/"graphics/start/publicaccessserver.tif",parked=root/"parked-server.tif";fs::rename(image,parked);screen->draw();check(SDL_RenderPresent(renderer.get()));fs::rename(parked,image);
    }
    {
        const auto content=ContentSet::load({base,root/"explanation-translation"},&shared->data);
        require(content.sha256()==defaults.sha256(),"Explanation translation changed gameplay identity");
        auto screen=page(content,"fr");
        require(!screen->takeError() && screen->buttons.get("gateway_maintitle")->caption=="Page FR"
            && screen->buttons.get("gateway_explanation")->caption=="A\u0301V" && screen->buttons.get("gateway_done")->caption=="Continuer"
            && screen->buttons.get("gateway_done")->tooltip=="Connexion" && screen->buttons.get("start_target") && !screen->animating(),
            "Translation bypassed immediate presentation or removed server art");
        require(connects(*screen, SDLK_RETURN), "Translation changed Done intent");
        screen->draw();check(SDL_RenderPresent(renderer.get()));
    }
    for(const auto variant:{"layout","glyph","tooltip-glyph","missing-base"}) {
        const auto path=root/(std::string("explanation-")+variant);
        const auto content=ContentSet::load(std::string_view(variant)=="missing-base"
            ? std::vector<fs::path>{path} : std::vector<fs::path>{base,path},&shared->data);
        auto screen = page(defaults, "fr");
        const auto done = screen->buttons.get("gateway_done");
        bool rejected = false;
        try {
            screen->reload(content, 101);
        } catch (const std::exception &) {
            rejected = true;
        }
        require(rejected && screen->buttons.contains(done) && connects(*screen, SDLK_RETURN),
                "Invalid catalog displaced a usable explanation");
    }
    for(const auto variant:{"feature","target"}) {
        bool rejected=false;
        try{ContentSet::load({base,root/(std::string("explanation-retired-")+variant)},&shared->data);}catch(const std::exception &failure){
            rejected=std::string_view(failure.what()).find(std::string_view(variant)=="feature"?"gateway-explanation-v1":"onboarding.gateway-explanation")!=std::string_view::npos;
        }
        require(rejected,"Retired gateway explanation API was accepted");
    }
    shared->locale = "en";
    const auto click=[&](Frontend &frontend,SDL_Rect bounds,std::uint32_t now) {
        SDL_Event event{};event.type=SDL_EVENT_MOUSE_BUTTON_UP;event.button.windowID=SDL_GetWindowID(window.get());event.button.button=SDL_BUTTON_LEFT;
        check(SDL_RenderCoordinatesToWindow(renderer.get(),bounds.x+bounds.w/2.f,bounds.y+bounds.h/2.f,&event.button.x,&event.button.y));check(SDL_PushEvent(&event));
        while(SDL_PollEvent(&event))if(event.type==SDL_EVENT_MOUSE_BUTTON_UP)frontend.event(event,now);
    };
    const auto reachMap=[&](Frontend &frontend) {
        click(frontend,frontend.login()->controls.buttons.get("newgame")->bounds,Test::initialTime(100));Test::finishInitialLoading(frontend,Test::initialTime(100));
        require(frontend.about()!=nullptr,"Loading did not reach About");click(frontend,frontend.about()->buttons.get("publicserver_ok")->bounds,102);frontend.update(1102);
        click(frontend,frontend.publicMenu()->buttons.get("publicserver_option1")->bounds,1103);click(frontend,frontend.membership()->buttons.get("publicserver_continue")->bounds,1104);
        auto input=frontend.registration()->input();require(input->replace("registration_name","Draft") && input->replace("registration_password","pw") && input->replace("registration_password2","pw"),"Could not fill registration");
        click(frontend,frontend.registration()->buttons.get("registration_done")->bounds,1105);require(frontend.gateway()!=nullptr,"Registration did not prepare map");
    };
    shared->content=std::make_unique<const ContentSet>(ContentSet::load({base},&shared->data));
    {
        Frontend frontend(*window,*renderer,*shared,Test::initialTime(0));reachMap(frontend);
        const auto image=root/"graphics/start/publicaccessserver.tif",parked=root/"parked-server.tif";fs::rename(image,parked);
        click(frontend,frontend.gateway()->buttons.get("nearestgateway_location 3")->bounds,1106);
        require(frontend.gateway() && !frontend.explanation() && frontend.onboardingProfile() && frontend.failed() && frontend.gateway()->messages.visible(),"Failed destination discarded the published choice or map");
        const auto bytes=Detail::readFile(root/"active/Draft.usr",256*1024);fs::rename(parked,image);
        std::weak_ptr<Button> oldMap=frontend.gateway()->buttons.get("nearestgateway_largemap");
        click(frontend,frontend.gateway()->buttons.get("msgbox_yes")->bounds,1107);
        require(frontend.explanation() && !frontend.gateway() && oldMap.expired() && Detail::readFile(root/"active/Draft.usr",256*1024)==bytes,"Retry rewrote the checkpoint or failed to replace map ownership");
        const auto done=frontend.explanation()->buttons.get("gateway_done");
        const auto gateway=root/"graphics/start/gateway.tif",parkedGateway=root/"parked-gateway.tif";fs::rename(gateway,parkedGateway);
        click(frontend,done->bounds,1108);
        require(frontend.explanation() && !frontend.connection() && frontend.explanation()->buttons.get("gateway_done")==done
            && frontend.explanation()->messages.visible() && Detail::readFile(root/"active/Draft.usr",256*1024)==bytes,
            "Failed connection preparation discarded explanation or changed the checkpoint");
        fs::rename(parkedGateway,gateway);click(frontend,frontend.explanation()->buttons.get("msgbox_close")->bounds,1109);
        const auto pack = root / "allocation";
        shared->developmentPacks = {base, pack};
        auto &screen = *frontend.explanation();
        const auto reload = [&](const char *manifest) {
            fs::copy_file(pack / manifest, pack / "manifest.json", fs::copy_options::overwrite_existing);
            SDL_Event event{};
            event.type = SDL_EVENT_KEY_DOWN;
            event.key.key = SDLK_F5;
            event.key.windowID = SDL_GetWindowID(window.get());
            frontend.event(event, 1110);
            require(frontend.explanation() == &screen && !frontend.connection() &&
                    Detail::readFile(root / "active/Draft.usr", 256 * 1024) == bytes,
                    "Reload advanced the saved choice");
        };
        reload("invalid.json");
        require(screen.messages.visible() && screen.buttons.contains(done) && !screen.buttons.get("partial"),
                "Failed reload leaked controls or dropped Done");
        screen.messages.close();
        screen.buttons.activate("gateway_done");
        reload("replacement.json");
        frontend.update(1110);
        require(frontend.explanation() == &screen && !screen.buttons.contains(done) &&
                !screen.buttons.get("start_target") && screen.buttons.get("continue"),
                "Replacement retained artwork, controls or a queued connection");
        click(frontend, screen.buttons.get("change")->bounds, 1111);
        require(screen.messages.visible() && !frontend.connection() &&
                Detail::readFile(root / "active/Draft.usr", 256 * 1024) == bytes,
                "Replacement could repeat gateway selection");
        screen.messages.close();
        click(frontend, screen.buttons.get("continue")->bounds, 1111);
        shared->developmentPacks.clear();
        require(frontend.connection() && !frontend.explanation() && frontend.connection()->buttons.get("gatewayconnecting_text")
            && frontend.connection()->buttons.get("gatewayconnecting_text")->caption.empty()
            && frontend.onboardingProfile()->stage==OnboardingProfile::Stage::GatewaySelected && !fs::exists(root/"active/Draft.tmp"),"Connection handoff fabricated completion or initial status");
        click(frontend,frontend.connection()->buttons.get("onboarding_return")->bounds,1112);
        require(frontend.login() && !frontend.explanation() && !frontend.onboardingProfile() && !frontend.registrationDraft() && Detail::readFile(root/"active/Draft.usr",256*1024)==bytes,"Return lost the record or retained live onboarding");fs::remove(root/"active/Draft.usr");
    }
    {
        shared->content=std::make_unique<const ContentSet>(ContentSet::load({base,root/"explanation-failed-start"},&shared->data));
        Frontend frontend(*window,*renderer,*shared,Test::initialTime(0));reachMap(frontend);click(frontend,frontend.gateway()->buttons.get("nearestgateway_location 0")->bounds,1106);
        require(frontend.gateway() && !frontend.explanation() && frontend.onboardingProfile(),"Invalid page discarded checkpoint or replaced map");
        click(frontend,frontend.gateway()->buttons.get("msgbox_no")->bounds,1107);require(frontend.login() && !frontend.onboardingProfile(),"Declining destination retry did not return to login");fs::remove(root/"active/Draft.usr");
    }
    {
        shared->content = std::make_unique<const ContentSet>(ContentSet::load({base, root / "controlled-gateway"}, &shared->data));
        Frontend frontend(*window, *renderer, *shared, Test::initialTime(0));
        reachMap(frontend);
        auto *map = frontend.gateway();
        const auto location = map->buttons.get("nearestgateway_location 2");
        const auto checkpoint = root / "active/Draft.usr";
        click(frontend, location->bounds, 1106);
        require(frontend.gateway() == map && !frontend.failed() && !frontend.onboardingProfile() && !fs::exists(checkpoint),
                "A held gateway choice wrote a checkpoint or replaced the map");
        click(frontend, location->bounds, 1107);
        require(frontend.gateway() == map && frontend.failed() && map->messages.visible() &&
                    !frontend.connection() && !frontend.onboardingProfile() && !fs::exists(checkpoint),
                "A gateway choice ran an unrelated operation before its checkpoint");
        map->messages.close();
        click(frontend, location->bounds, 1108);
        require(frontend.explanation() && frontend.onboardingProfile() && frontend.onboardingProfile()->gateway.index == 2 &&
                    fs::exists(checkpoint), "Retry lost the selected gateway or did not publish its checkpoint");
        fs::remove(checkpoint);
    }
    {
        shared->content = std::make_unique<const ContentSet>(ContentSet::load({base, root / "gateway-destination"}, &shared->data));
        const auto checkpoint = root / "active/Draft.usr";
        std::vector<std::uint8_t> published;
        {
            Frontend frontend(*window, *renderer, *shared, Test::initialTime(0));
            reachMap(frontend);
            click(frontend, frontend.gateway()->buttons.get("nearestgateway_location 2")->bounds, 1106);
            require(frontend.gateway() && frontend.gateway()->messages.visible() && frontend.failed() &&
                        frontend.onboardingProfile() &&
                        frontend.onboardingProfile()->stage == OnboardingProfile::Stage::GatewaySelected &&
                        !frontend.session() && !frontend.connection(),
                    "A selected checkpoint bypassed the connection or lost its retry");
            published = Detail::readFile(checkpoint, 256 * 1024);
            click(frontend, frontend.gateway()->buttons.get("msgbox_yes")->bounds, 1107);
            require(frontend.connection() && !frontend.gateway() && !frontend.explanation() &&
                        frontend.connection()->operation() == "fixture.connect" &&
                        frontend.onboardingProfile()->stage == OnboardingProfile::Stage::GatewaySelected &&
                        Detail::readFile(checkpoint, 256 * 1024) == published,
                    "Retry did not follow the selected connection route or rewrote the checkpoint");
        }
        {
            Frontend frontend(*window, *renderer, *shared, 0);
            require(frontend.login() && frontend.login()->input.replace("userid_name", "Draft") &&
                        frontend.login()->input.replace("userid_code", "pw"), "Could not enter the selected profile");
            SDL_Event submit{};
            submit.type = SDL_EVENT_KEY_DOWN;
            submit.key.windowID = SDL_GetWindowID(window.get());
            submit.key.key = SDLK_RETURN;
            frontend.event(submit, 100);
            const auto source = Detail::readFile(root / "gateway_explanation_route.lua", maxScriptSourceBytes);
            using enum ScriptKind;
            ScriptProgram scenario(std::string(source.begin(), source.end()), "gateway_explanation_route.lua", {
                {"screen", {}, String, [&](auto) {
                    if (frontend.explanation()) return std::string(frontend.explanation()->routeName());
                    if (frontend.connection()) return std::string(frontend.connection()->operation());
                    return std::string{};
                }},
                {"checkpoint_unchanged", {}, Boolean, [&](auto) {
                    return frontend.onboardingProfile() &&
                        frontend.onboardingProfile()->stage == OnboardingProfile::Stage::GatewaySelected &&
                        Detail::readFile(checkpoint, 256 * 1024) == published;
                }},
                {"done", {}, Nil, [&](auto) -> ScriptValue {
                    click(frontend, frontend.explanation()->buttons.get("gateway_done")->bounds, 101);
                    return {};
                }},
            });
            scenario.invoke("run");
        }
        fs::remove(checkpoint);
    }
    require(Detail::readFile(root/"active/Agent.usr",1024)==original && shared->profiles->list().entries.size()==1,"Explanation changed unrelated profile bytes");
    std::cout<<"Video: "<<SDL_GetCurrentVideoDriver()<<"; renderer: "<<SDL_GetRendererName(renderer.get())<<'\n';
    std::cout<<"Pack explanation, rendering, reload and checkpoint ownership passed\n";
}
}
int main(int argc,char **argv) {
    try { if(argc!=5)throw std::invalid_argument("Expected ROOT DATA BASE FALLBACK");const auto path=[](const char *value){const std::string_view s(value);return fs::path(std::u8string(s.begin(),s.end()));};run(path(argv[1]),path(argv[2]),path(argv[3]),path(argv[4]));return 0; }
    catch(const std::exception &failure){std::cerr<<failure.what()<<'\n';return 1;}
}
