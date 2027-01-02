// SPDX-License-Identifier: GPL-3.0-or-later

#include "app/frontend.h"
#include "initial_loading_fixture.h"
#include "resources/detail.h"
#include "scripts/program.h"
#include <SDL3/SDL_main.h>
#include <array>
#include <cstdlib>
#include <fstream>
#include <iostream>

namespace {
using namespace HackerElite;
namespace fs=std::filesystem;
void require(bool condition,const char *message) { if (!condition) throw std::runtime_error(message); }
void check(bool success) { if (!success) throw std::runtime_error(SDL_GetError()); }
struct SdlLifetime { ~SdlLifetime() { SDL_Quit(); } };
std::string utf8(const fs::path &path) { const auto value=path.u8string(); return {value.begin(),value.end()}; }
std::unique_ptr<CatalogLoginData> load(const fs::path &root,const fs::path &data,const fs::path &base,const fs::path &fallback,
    const fs::path &retail, const std::vector<std::string> &options={}) {
    std::vector<std::string> args{"test","--login",retail.empty()?"macos":"windows-linux",utf8(retail.empty()?root:retail),utf8(data),utf8(base),
        "--profiles",utf8(root/"active"),"--fallback",utf8(fallback)};
    args.insert(args.end(),options.begin(),options.end());std::vector<char*> argv;for(auto &arg:args)argv.push_back(arg.data());
    return loadCatalogLogin(static_cast<int>(argv.size()),argv.data(),1);
}
void run(const fs::path &root,const fs::path &data,const fs::path &base,const fs::path &fallback,const fs::path &retail,ResourceVariant retailVariant) {
    auto shared=load(root,data,base,fallback,{});
    const auto original=Detail::readFile(root/"active/Agent.usr",1024);
    const SdlLifetime sdl;check(SDL_Init(SDL_INIT_VIDEO));
    std::unique_ptr<SDL_Window,decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("Hacker Elite gateway selection",1024,768,0),SDL_DestroyWindow);check(bool(window));
    std::unique_ptr<SDL_Renderer,decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(),nullptr),SDL_DestroyRenderer);check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(),1024,768,SDL_LOGICAL_PRESENTATION_LETTERBOX));
    require(shared->defconMap,"Default map variant changed");
    const auto page = [&](bool defcon = true) {
        shared->defconMap = defcon;
        return std::make_unique<PublicServerForm>(*renderer, *shared, *shared->content, 100,
                                                   PublicServerPageHost{}, PublicServerForm::gateway);
    };
    const auto caption = [](PublicServerForm &screen) -> const std::string & {
        return screen.buttons.get("nearestgateway_helptext")->caption;
    };
    const auto choice = [](PublicServerForm &screen) -> std::optional<GatewaySelection> {
        auto request = screen.takeRequest(true, 101);
        if (!request) return {};
        return std::get<GatewaySelection>(*request);
    };
    const auto color=[&](SDL_Surface &image,int x,int y,std::array<Uint8,3> expected,const char *message) {
        Uint8 r,g,b,a;check(SDL_ReadSurfacePixel(&image,x,y,&r,&g,&b,&a));require(std::array{r,g,b}==expected && a==255,message);
    };
    const auto draw = [&](PublicServerForm &screen) {
        screen.draw();
        std::unique_ptr<SDL_Surface,decltype(&SDL_DestroySurface)> image(SDL_RenderReadPixels(renderer.get(),nullptr),SDL_DestroySurface);
        check(bool(image));check(SDL_RenderPresent(renderer.get()));return image;
    };
    {
        const Image source{2,2,{0,0,0,255,200,0,0,255,0,200,0,255,200,200,0,255}};
        ImageTexture linear(*renderer,source,ImageSampling::Linear), nearest(*renderer,source);
        check(SDL_SetRenderClipRect(renderer.get(),nullptr));
        linear.draw(0,0,6,6,ImageDrawMode::Opaque);nearest.draw(10,0,6,6,ImageDrawMode::Opaque);
        std::unique_ptr<SDL_Surface,decltype(&SDL_DestroySurface)> image(SDL_RenderReadPixels(renderer.get(),nullptr),SDL_DestroySurface);check(bool(image));
        Uint8 r,g,b,a;check(SDL_ReadSurfacePixel(image.get(),2,2,&r,&g,&b,&a));
        require(r>20 && r<180 && g>20 && g<180 && b==0 && a==255,"Linear texture scaling did not interpolate interior colors");
        color(*image,12,2,{0,0,0},"Default nearest sampling changed");check(SDL_RenderPresent(renderer.get()));
    }
    const std::array<std::array<SDL_Point,8>,2> points{{
        {{{508,173},{890,219},{186,224},{311,204},{271,199},{609,157},{818,257},{920,422}}},
        {{{487,163},{869,221},{172,255},{304,211},{250,194},{567,165},{821,269},{923,452}}}
    }};
    const std::array names{"London","Tokyo","Los Angeles","New York","Chicago","Moscow","Hong Kong","Sydney"};
    for(unsigned variant=0;variant<2;++variant) {
        auto theme = shared->assets->theme;
        shared->assets->theme.load("NAME: Gateway\nAUTHOR: Original test\nCOMMENT: Marker white is independent of theme text\nDefaultText 0 1 0\nMenuText 1 0 0\n");
        auto screen = page(variant == 0);
        require(!screen->takeError() && caption(*screen)==" " && screen->animating(),"Gateway did not start with a single-space help caption");
        require(screen->buttons.get("nearestgateway_maintitle")->caption=="Local gateway selection","Gateway title changed");
        const auto map=screen->buttons.get("nearestgateway_largemap");require(map && map->bounds.x==23 && map->bounds.y==50 && map->bounds.w==978 && map->bounds.h==519,"Native map rectangle changed");
        for(unsigned i=0;i<8;++i) {
            const auto button=screen->buttons.get("nearestgateway_location "+std::to_string(i));
            require(button && button->bounds.x==points[variant][i].x && button->bounds.y==points[variant][i].y && button->bounds.w==7 && button->bounds.h==7,"Native projected marker position changed");
            require(button->caption==names[i] && button->tooltip=="Select "+std::string(names[i])+" as your local Gateway","City caption/tooltip lost native wording");
        }
        auto image=draw(*screen);color(*image,24,51,variant?std::array<Uint8,3>{80,90,100}:std::array<Uint8,3>{20,40,60},"Map variant image did not draw opaquely");
        color(*image,23,50,{81,138,215},"Map frame RGB changed");color(*image,1000,568,{81,138,215},"Map frame excluded its final pixel");
        const auto capture = [&](SDL_Surface *frame, const std::string &stage) {
            if (const auto directory = std::getenv("HACKER_ELITE_CAPTURE_DIR")) {
                const auto name = std::string(variant ? "original-" : "defcon-") + stage + ".bmp";
                check(SDL_SaveBMP(frame, (fs::path(directory) / name).string().c_str()));
            }
        };
        capture(image.get(), "start");
        const auto point=points[variant][0];color(*image,point.x,point.y,{255,255,255},"Location marker was not white");
        bool labelInk=false;
        for(int y=point.y+8;y<point.y+23;++y)for(int x=point.x-10;x<point.x+60;++x) {
            Uint8 r,g,b,a;check(SDL_ReadSurfacePixel(image.get(),x,y,&r,&g,&b,&a));labelInk=labelInk || (r==255 && g==255 && b==255);
        }
        require(labelInk,"Location label was clipped to its 7x7 marker");
        screen->buttons.pointer(PointerAction::Move,point.x,point.y);screen->buttons.pointer(PointerAction::Down,point.x,point.y);
        image=draw(*screen);color(*image,point.x,point.y,{255,255,255},"Hover/press changed white marker drawing");
        screen->buttons.pointer(PointerAction::Up,point.x+7,point.y+7);
        require(choice(*screen)==GatewaySelection{0,variant==0},"Inclusive release-position marker hit was lost");
        screen->buttons.pointer(PointerAction::Up,point.x-9,point.y+19);require(!screen->takeRequest(true, 101),"Visible label expanded the marker hit region");
        screen->buttons.pointer(PointerAction::Move,40,80);require(screen->buttons.highlighted()==screen->buttons.get("nearestgateway_location 0"),"Passive map changed hover state");
        for(const auto key:{SDLK_RETURN,SDLK_KP_ENTER,SDLK_ESCAPE}) {
            SDL_Event event{};event.type=SDL_EVENT_KEY_DOWN;event.key.key=key;event.key.windowID=SDL_GetWindowID(window.get());screen->event(event);
            require(!screen->takeRequest(true, 101),"Unbound map key triggered navigation");
        }
        screen->buttons.pointer(PointerAction::Move,-1,-1);
        screen->update(1100);const auto help=shared->content->catalogs().lookup("en","hacker-elite:gateway.help").message.text;
        require(!caption(*screen).empty() && help.starts_with(caption(*screen)) && caption(*screen)!=help,"Help did not reveal a native prefix");
        capture(draw(*screen).get(), "partial");
        screen->update(2100);
        capture(draw(*screen).get(), "complete");
        require(caption(*screen)==help && !screen->animating(),"Help did not complete its 2000-ms reveal");
        screen->buttons.activate("onboarding_return");
        const auto back = screen->takeRequest(true, 2101);
        require(back && std::holds_alternative<PublicServerForm::Login>(*back), "Missing login exit");
        shared->assets->theme = std::move(theme);
    }
    shared->content=std::make_unique<const ContentSet>(ContentSet::load({base,root/"gateway-shared"},&shared->data));
    {
        auto screen=page(); require(!screen->takeError(),"Shared gateway provider failed");
        const auto marker=screen->buttons.get("nearestgateway_location 3");
        require(marker && marker->bounds.x==192 && marker->bounds.y==236,"Map ignored the shared selected world coordinates");
        auto originalMap=page(false);
        const auto originalMarker=originalMap->buttons.get("nearestgateway_location 3");
        require(!originalMap->takeError() && originalMarker && originalMarker->bounds.x==110 && originalMarker->bounds.y==153,
            "Original map did not pass its variant to the selected coordinate rule");
        originalMap->buttons.activate(originalMarker->id());
        require(choice(*originalMap) == GatewaySelection{3, false}, "Original map chose the wrong variant");
        originalMap.reset();
        screen->buttons.activate(marker->id());
        require(choice(*screen) == GatewaySelection{3, true}, "Another form changed the first map's variant");
    }
    {
        shared->content = std::make_unique<const ContentSet>(
            ContentSet::load({base, root / "gateway-initial"}, &shared->data));
        auto screen = page();
        require(caption(*screen) == "A\u0301", "The localized initial caption was lost");
        draw(*screen);
        screen->update(2100);
        require(caption(*screen) == shared->content->catalogs().lookup("en", "hacker-elite:gateway.help").message.text,
                "Localized initial caption replaced the final help");
    }
    {
        const auto digest=ContentSet::load({base},&shared->data).sha256();
        shared->content=std::make_unique<const ContentSet>(ContentSet::load({base,root/"gateway-translation"},&shared->data));shared->locale="fr";
        auto screen=page();require(!screen->takeError(),"Translated map did not prepare");
        const auto city=screen->buttons.get("nearestgateway_location 3");
        require(shared->content->sha256()==digest && city && city->caption=="Nouvelle York" && city->tooltip=="Choisir Nouvelle York",
            "Map bypassed catalog contributions or changed gameplay identity");
        screen->buttons.activate(city->id());require(choice(*screen)==GatewaySelection{3,true},"Translation changed the selected slot");
        screen->update(1100);require(caption(*screen)!="Choisissez votre ville.","Translation bypassed reveal timing");
        screen->update(2100);require(caption(*screen)=="Choisissez votre ville.","Translated help failed reveal");
        draw(*screen);
    }
    for(const auto variant:{"negative","overflow","late","wrong-type","failed-rule","loop","layout","glyph","tooltip-glyph","missing-base"}) {
        const auto path=root/(std::string("gateway-")+variant);
        shared->content=std::make_unique<const ContentSet>(ContentSet::load(std::string_view(variant)=="missing-base"
            ? std::vector<fs::path>{path} : std::vector<fs::path>{base,path},&shared->data));shared->locale="fr";
        bool rejected = false;
        try {
            auto screen = page();
        } catch (const std::exception &) {
            rejected = true;
        }
        require(rejected, "Invalid coordinates or catalog published a map");
    }
    for(const auto variant:{"feature","target"}) {
        bool rejected=false;
        try{ContentSet::load({base,root/(std::string("gateway-retired-")+variant)},&shared->data);}catch(const std::exception &failure){
            rejected=std::string_view(failure.what()).find(std::string_view(variant)=="feature"?"gateway-selection-v1":"onboarding.gateway-selection")!=std::string_view::npos;
        }
        require(rejected,"Retired gateway-selection API was accepted");
    }
    shared->content=std::make_unique<const ContentSet>(ContentSet::load({base},&shared->data));shared->locale="fr";
    {auto screen=page();screen->update(2100);require(!caption(*screen).empty() && !screen->takeError(),"Fallback gateway help failed layout");draw(*screen);}
    shared->locale="en";
    for(const auto &options:std::vector<std::vector<std::string>>{{"--world-map","unknown"},{"--world-map","defcon","--world-map","original"}}) {
        bool rejected=false;try{auto bad=load(root,data,base,fallback,{},options);}catch(const std::invalid_argument &){rejected=true;}require(rejected,"Invalid/duplicate map option was accepted");
    }
    const auto click=[&](Frontend &frontend,SDL_Rect bounds,std::uint32_t now) {
        SDL_Event event{};event.type=SDL_EVENT_MOUSE_BUTTON_UP;event.button.windowID=SDL_GetWindowID(window.get());event.button.button=SDL_BUTTON_LEFT;
        check(SDL_RenderCoordinatesToWindow(renderer.get(),bounds.x+bounds.w/2.f,bounds.y+bounds.h/2.f,&event.button.x,&event.button.y));check(SDL_PushEvent(&event));
        while(SDL_PollEvent(&event))if(event.type==SDL_EVENT_MOUSE_BUTTON_UP)frontend.event(event,now);
    };
    const auto registration=[&](Frontend &frontend) {
        click(frontend,frontend.login()->controls.buttons.get("newgame")->bounds,Test::initialTime(100));Test::finishInitialLoading(frontend,Test::initialTime(100));
        require(frontend.about()!=nullptr,"Handoff fixture did not reach About");click(frontend,frontend.about()->buttons.get("publicserver_ok")->bounds,102);frontend.update(1102);
        click(frontend,frontend.publicMenu()->buttons.get("publicserver_option1")->bounds,1103);click(frontend,frontend.membership()->buttons.get("publicserver_continue")->bounds,1104);
        require(frontend.registration()!=nullptr,"Membership did not open registration");
        auto input=frontend.registration()->input();require(input->replace("registration_name","Draft") && input->replace("registration_password","pw") && input->replace("registration_password2","pw"),"Could not set disposable registration");
    };
    shared->content=std::make_unique<const ContentSet>(ContentSet::load({base,root/"gateway-shared",root/"explanation-failed-start"},&shared->data));
    {
        Frontend frontend(*window,*renderer,*shared,Test::initialTime(0));registration(frontend);
        const auto map=root/"graphics/worldmaplarge_defcon.tif",parked=root/"parked-map.tif";fs::rename(map,parked);
        click(frontend,frontend.registration()->buttons.get("registration_done")->bounds,1105);
        require(frontend.registration() && !frontend.gateway() && frontend.registrationDraft()==AgentRegistration{"Draft","pw"} && frontend.failed() && frontend.registration()->messages.visible(),"Missing map discarded registration or published a candidate");
        fs::rename(parked,map);click(frontend,frontend.registration()->buttons.get("msgbox_close")->bounds,1106);
        require(frontend.gateway() && !frontend.registration(),"Dismissing the resource error did not retry the owned destination");
        // A fresh conflict after registration must not replace the entry or lock
        // the choice. Removing it permits the same accepted draft to retry.
        fs::create_directory(root/"active/DRAFT.state0");
        click(frontend,frontend.gateway()->buttons.get("nearestgateway_location 7")->bounds,1107);
        require(frontend.gateway()->messages.visible() && !frontend.onboardingProfile() && !fs::exists(root/"active/Draft.usr"),"Fresh reservation did not block publication");
        frontend.gateway()->messages.update(100000);
        require(frontend.gateway()->messages.text()==shared->content->catalogs().lookup("en","hacker-elite:gateway.save.duplicate").message.text,"Late duplicate used the wrong storage feedback");
        fs::remove(root/"active/DRAFT.state0");click(frontend,frontend.gateway()->buttons.get("msgbox_close")->bounds,1108);
        auto storage=std::move(shared->onboarding);shared->onboarding.reset();
        click(frontend,frontend.gateway()->buttons.get("nearestgateway_location 7")->bounds,1108);
        frontend.gateway()->messages.update(100000);
        require(!frontend.onboardingProfile() && frontend.gateway()->messages.text()==shared->content->catalogs().lookup("en","hacker-elite:gateway.save.unavailable").message.text,"Missing storage inferred a directory or hid configuration feedback");
        shared->onboarding=std::move(storage);click(frontend,frontend.gateway()->buttons.get("msgbox_close")->bounds,1108);
        const auto active=root/"active", parkedActive=root/"parked-active";fs::rename(active,parkedActive);
        click(frontend,frontend.gateway()->buttons.get("nearestgateway_location 7")->bounds,1109);
        require(!frontend.onboardingProfile() && frontend.gateway()->messages.visible() && !fs::exists(active),"Write error committed choice or created a missing directory");
        frontend.gateway()->messages.update(100000);
        require(frontend.gateway()->messages.text()==shared->content->catalogs().lookup("en","hacker-elite:gateway.save.failed").message.text,"Write error used the wrong storage feedback");
        fs::rename(parkedActive,active);click(frontend,frontend.gateway()->buttons.get("msgbox_close")->bounds,1110);
        click(frontend,frontend.gateway()->buttons.get("nearestgateway_location 7")->bounds,1111);
        require(frontend.onboardingProfile() && frontend.onboardingProfile()->gateway==GatewaySelection{7,true} && frontend.registrationDraft()==AgentRegistration{"Draft","pw"},"Successful retry did not commit the owned checkpoint");
        OnboardingProfile saved;require(shared->onboarding->load("Draft",saved).succeeded() && saved==*frontend.onboardingProfile(),"Live choice differs from the published record");
        require(saved.identity && saved.identity->canonical==shared->content->canonical() && saved.identity->sha256==shared->content->sha256(),"Saved checkpoint lost the resolved custom gameplay identity");
        const auto published=Detail::readFile(active/"Draft.usr",256*1024);
        frontend.gateway()->buttons.activate("nearestgateway_location 0");frontend.update(1113);
        require(frontend.onboardingProfile()->gateway.index==7 && Detail::readFile(active/"Draft.usr",256*1024)==published,"Repeated marker activation changed the committed choice");
        click(frontend,frontend.gateway()->buttons.get("msgbox_no")->bounds,1114);
        require(frontend.login() && !frontend.gateway() && !frontend.registrationDraft() && !frontend.onboardingProfile(),"Return retained map or draft ownership");
        require(shared->onboarding->load("Draft",saved).succeeded() && saved.gateway.index==7,"Return erased the published checkpoint");
        fs::remove(active/"Draft.usr");
    }
    for(const auto variant:{"failed-rule","late","glyph","tooltip-glyph"}) {
        shared->content=std::make_unique<const ContentSet>(ContentSet::load({base,root/(std::string("gateway-")+variant)},&shared->data));
        shared->locale="fr";
        Frontend frontend(*window,*renderer,*shared,Test::initialTime(0));registration(frontend);click(frontend,frontend.registration()->buttons.get("registration_done")->bounds,1105);
        require(frontend.registration() && !frontend.gateway() && frontend.registrationDraft() && frontend.failed(),"Rejected selected map replaced registration or called default");
        frontend.registration()->buttons.activate("onboarding_return");frontend.update(1106);require(frontend.login() && !frontend.registrationDraft(),"Rejected map trapped the player");
    }
    shared->locale="en";
    {
        const auto route = root / "gateway-map-route";
        shared->content=std::make_unique<const ContentSet>(ContentSet::load({base,root/"gateway-publication",route},&shared->data));
        Frontend frontend(*window,*renderer,*shared,Test::initialTime(0));registration(frontend);
        const auto registrationRoute = std::string(frontend.registration()->routeName());
        click(frontend,frontend.registration()->buttons.get("registration_done")->bounds,1105);
        const auto marker=frontend.gateway()->buttons.get("nearestgateway_location 3");
        const auto selectedProvider=shared->content->behavior("hacker-elite:world.gateway-locations").provider;
        require(marker && marker->bounds.x==286 && marker->bounds.y==330,"Custom coordinates did not reach the pack map");
        const auto pack = root / "locator";
        shared->developmentPacks = {base, root / "gateway-publication", route, pack};
        auto &map = *frontend.gateway();
        const auto reload = [&](const char *manifest) {
            fs::copy_file(pack / manifest, pack / "manifest.json", fs::copy_options::overwrite_existing);
            SDL_Event event{};
            event.type = SDL_EVENT_KEY_DOWN;
            event.key.key = SDLK_F5;
            event.key.windowID = SDL_GetWindowID(window.get());
            frontend.event(event, 2105);
            require(frontend.gateway() == &map && !frontend.onboardingProfile(), "Reload chose a gateway");
        };
        frontend.update(2105);
        const auto partial = caption(map);
        reload("invalid.json");
        require(map.messages.visible() && !map.buttons.get("partial") && map.buttons.contains(marker) &&
                caption(map) == partial, "Failed reload replaced the map or restarted help");
        map.messages.close();
        map.buttons.activate(marker->id());
        reload("replacement.json");
        frontend.update(2105);
        require(frontend.gateway() == &map && !map.buttons.contains(marker) && !map.messages.visible(),
                "Reload delivered a retired click");
        const auto preview = map.buttons.get("preview_city");
        require(preview && preview->bounds.x == 160 && preview->bounds.y == 170, "Reload lost world coordinates");
        reload("original.json");
        require(caption(map) == partial && !map.buttons.contains(preview), "Reload reset the reveal clock");
        reload("replacement.json");
        click(frontend, map.buttons.get("bad_choice")->bounds, 2106);
        require(map.messages.visible() && !frontend.onboardingProfile() && !fs::exists(root / "active/Draft.usr"),
                "Out-of-range gateway index reached storage");
        map.messages.close();
        const auto script = Detail::readFile(root / "gateway_map_route.lua", maxScriptSourceBytes);
        using enum ScriptKind;
        ScriptProgram scenario(std::string(script.begin(), script.end()), "gateway_map_route.lua", {
            {"registration_route", {}, String, [&](auto) { return registrationRoute; }},
            {"screen", {}, String, [&](auto) {
                if (frontend.gateway()) return std::string(frontend.gateway()->routeName());
                if (frontend.explanation()) return std::string(frontend.explanation()->routeName());
                return std::string{};
            }},
            {"choose", {}, Nil, [&](auto) -> ScriptValue {
                click(frontend, map.buttons.get("preview_city")->bounds, 2107);
                return {};
            }},
            {"saved_slot", {}, Integer, [&](auto) {
                OnboardingProfile saved;
                if (!shared->onboarding->load("Draft", saved).succeeded() || !frontend.onboardingProfile() ||
                    saved != *frontend.onboardingProfile()) return std::int64_t{-1};
                return std::int64_t(saved.gateway.index);
            }},
            {"saved_coordinate_schema", {}, Integer, [&](auto) {
                return std::int64_t(frontend.onboardingProfile()->identity->stateSchemas.at(selectedProvider));
            }},
        });
        scenario.invoke("run");
        shared->developmentPacks.clear();
        click(frontend, frontend.explanation()->buttons.get("onboarding_return")->bounds, 2108);
        fs::remove(root / "active/Draft.usr");
    }
    {
        shared->content=std::make_unique<const ContentSet>(ContentSet::load({base},&shared->data));
        shared->locale="fr";shared->localized=true;
        Frontend frontend(*window,*renderer,*shared,Test::initialTime(0));registration(frontend);
        click(frontend,frontend.registration()->buttons.get("registration_done")->bounds,1105);
        require(frontend.gateway()!=nullptr,"Fallback-locale flow did not prepare the gateway");
        click(frontend,frontend.gateway()->buttons.get("nearestgateway_location 0")->bounds,1106);frontend.update(100000);frontend.draw(0);
        require(frontend.onboardingProfile() && !frontend.failed() && frontend.explanation(),
                "Fallback locale failed to open the explanation");
        const auto body = frontend.explanation()->buttons.get("gateway_explanation");
        require(body && body->caption.starts_with("Registration is now taking place.") &&
                body->caption.ends_with("cost 300 credits a month."), "Fallback explanation was incomplete");
        click(frontend,frontend.explanation()->buttons.get("onboarding_return")->bounds,100002);fs::remove(root/"active/Draft.usr");
        shared->locale="en";shared->localized=false;
    }
    if(!retail.empty()) {
        auto resources=std::make_unique<Resources>();resources->load(retail,retailVariant);
        auto assets=std::make_unique<LoginAssets>(*resources,std::vector<std::vector<std::uint8_t>>{Detail::readFile(fallback,Detail::maxResourceBytes)});
        CatalogLoginData actual{shared->data,std::make_unique<const ContentSet>(ContentSet::load({base},&shared->data)),
            std::move(assets),"en",false,{},{},{},std::move(resources),retailVariant};
        actual.defconMap=retailVariant==ResourceVariant::WindowsLinux;actual.profiles.emplace(root/"active");actual.onboarding.emplace(root/"active");
        Frontend frontend(*window,*renderer,actual,Test::initialTime(0));registration(frontend);
        click(frontend,frontend.registration()->buttons.get("registration_done")->bounds,1105);require(frontend.gateway() && !frontend.failed(),"Retail map did not load");frontend.update(3105);frontend.draw(0);
        if(const auto directory=std::getenv("HACKER_ELITE_CAPTURE_DIR")) {std::unique_ptr<SDL_Surface,decltype(&SDL_DestroySurface)> image(SDL_RenderReadPixels(renderer.get(),nullptr),SDL_DestroySurface);check(bool(image));check(SDL_SaveBMP(image.get(),(fs::path(directory)/"gateway.bmp").string().c_str()));}
        check(SDL_RenderPresent(renderer.get()));click(frontend,frontend.gateway()->buttons.get("nearestgateway_location 2")->bounds,3106);
        require(frontend.onboardingProfile() && frontend.onboardingProfile()->gateway==GatewaySelection{2,actual.defconMap},"Retail route did not publish its selected map variant");
        OnboardingProfile saved;require(actual.onboarding->load("Draft",saved).succeeded() && saved==*frontend.onboardingProfile(),"Retail publication did not match live checkpoint");
        frontend.update(20000);frontend.draw(0);
        if(const auto directory=std::getenv("HACKER_ELITE_CAPTURE_DIR")) {std::unique_ptr<SDL_Surface,decltype(&SDL_DestroySurface)> image(SDL_RenderReadPixels(renderer.get(),nullptr),SDL_DestroySurface);check(bool(image));check(SDL_SaveBMP(image.get(),(fs::path(directory)/"gateway-explanation.bmp").string().c_str()));}
        require(frontend.explanation() && !frontend.gateway(),"Retail choice did not open explanation");
        check(SDL_RenderPresent(renderer.get()));
        click(frontend,frontend.explanation()->buttons.get("gateway_done")->bounds,20002);
        require(frontend.connection() && !frontend.explanation(),"Retail Done did not prepare gateway connection");
        const auto capture=[&](const char *name){
            frontend.draw(0);
            if(const auto directory=std::getenv("HACKER_ELITE_CAPTURE_DIR")){std::unique_ptr<SDL_Surface,decltype(&SDL_DestroySurface)> image(SDL_RenderReadPixels(renderer.get(),nullptr),SDL_DestroySurface);check(bool(image));check(SDL_SaveBMP(image.get(),(fs::path(directory)/name).string().c_str()));}
            check(SDL_RenderPresent(renderer.get()));
        };
        capture("gateway-disconnect.bmp");
        frontend.update(20803);frontend.update(21404);frontend.update(21654);capture("gateway-departure.bmp");
        frontend.update(21904);frontend.update(22405);frontend.update(22655);capture("gateway-arrival.bmp");
        frontend.update(22905);frontend.update(23406);capture("gateway-dialling.bmp");
        for(const auto t:{23516u,23626u,23736u,23846u})frontend.update(t);
        frontend.update(24546);capture("gateway-acknowledgement.bmp");
        fs::create_directory(root/"active/Draft.tmp");frontend.update(27347);frontend.update(37347);capture("gateway-completion-retry.bmp");
        require(frontend.onboardingProfile()->stage==OnboardingProfile::Stage::GatewaySelected && frontend.connection()->buttons.get("gateway_retry") && fs::is_directory(root/"active/Draft.tmp"),"Retail completion failure advanced state or deleted the blocker");
        fs::remove(root/"active/Draft.tmp");click(frontend,frontend.connection()->buttons.get("msgbox_close")->bounds,37348);click(frontend,frontend.connection()->buttons.get("gateway_retry")->bounds,37349);
        frontend.update(43406);capture("gateway-completed.bmp");
        require(frontend.connection()->messages.visible() && !frontend.failed() && actual.onboarding->load("Draft",saved).succeeded() && saved==*frontend.onboardingProfile() && saved.stage==OnboardingProfile::Stage::GatewayConnected && fs::is_regular_file(root/"active/Draft.tmp") && !frontend.connection()->buttons.get("loading.start_target2"),"Retail completion did not publish before advancing live state");
        click(frontend,frontend.connection()->buttons.get("msgbox_close")->bounds,43407);
        click(frontend,frontend.connection()->buttons.get("onboarding_return")->bounds,43408);require(frontend.login(),"Retail connection Return failed");
        fs::remove(root/"active/Draft.usr");fs::remove(root/"active/Draft.tmp");
    }
    require(Detail::readFile(root/"active/Agent.usr",1024)==original && shared->profiles->list().entries.size()==1,"Gateway page changed profile storage");
    shared.reset();
    auto ordinary=load(root,data,base,fallback,{}, {"--world-map","original"});require(!ordinary->defconMap,"Explicit original map option was ignored");
    std::cout<<"Video: "<<SDL_GetCurrentVideoDriver()<<"; renderer: "<<SDL_GetRendererName(renderer.get())<<'\n';std::cout<<"Pack map, coordinate provider and checked publication contracts passed\n";
}
}
int main(int argc,char **argv) {
    try {if(argc!=5 && argc!=7)throw std::invalid_argument("Expected ROOT DATA BASE FALLBACK [RETAIL windows-linux|macos]");const auto path=[](const char *value){const std::string_view s(value);return fs::path(std::u8string(s.begin(),s.end()));};run(path(argv[1]),path(argv[2]),path(argv[3]),path(argv[4]),argc==7?path(argv[5]):fs::path{},argc==7 && std::string_view(argv[6])=="macos"?ResourceVariant::MacOS:ResourceVariant::WindowsLinux);return 0;}
    catch(const std::exception &error){std::cerr<<error.what()<<'\n';return 1;}
}
