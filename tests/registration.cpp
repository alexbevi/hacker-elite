// SPDX-License-Identifier: GPL-3.0-or-later

#include "app/frontend.h"
#include "initial_loading_fixture.h"
#include "resources/detail.h"
#include <SDL3/SDL_main.h>
#include <fstream>
#include <cstdlib>
#include <iostream>

namespace {
using namespace HackerElite;
namespace fs=std::filesystem;
void require(bool value,const char *why){if(!value)throw std::runtime_error(why);}
void check(bool value){if(!value)throw std::runtime_error(SDL_GetError());}
struct SdlLifetime{~SdlLifetime(){SDL_Quit();}};
std::string utf8(const fs::path &path){const auto value=path.u8string();return {value.begin(),value.end()};}
void run(const fs::path &root,const fs::path &data,const fs::path &base,const fs::path &fallback){
    std::vector<std::string> args{"test","--login","macos",utf8(root),utf8(data),utf8(base),"--profiles",utf8(root/"active"),"--fallback",utf8(fallback)};
    std::vector<char*> argv;for(auto &arg:args)argv.push_back(arg.data());
    auto shared=loadCatalogLogin(static_cast<int>(argv.size()),argv.data(),1);
    const auto original=Detail::readFile(root/"active/Agent.usr",1024);
    const SdlLifetime sdl;check(SDL_Init(SDL_INIT_VIDEO));
    std::unique_ptr<SDL_Window,decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("Hacker Elite registration",1024,768,0),SDL_DestroyWindow);check(bool(window));
    std::unique_ptr<SDL_Renderer,decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(),nullptr),SDL_DestroyRenderer);check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(),1024,768,SDL_LOGICAL_PRESENTATION_LETTERBOX));
    const auto restore=[&]{shared->content=std::make_unique<const ContentSet>(ContentSet::load({base},&shared->data));};restore();
    const auto page = [&] {
        return std::make_unique<PublicServerForm>(*renderer, *shared, *shared->content, 100,
                                                   PublicServerPageHost{}, PublicServerForm::registration);
    };
    const auto fill=[&](PublicServerForm &screen,std::string name,std::string password,std::string confirm){
        require(screen.input() && screen.input()->replace("registration_name",std::move(name))
            && screen.input()->replace("registration_password",std::move(password)) && screen.input()->replace("registration_password2",std::move(confirm)),"Could not set registration fields");
    };
    const auto submit = [&](PublicServerForm &screen, SDL_Keycode code = SDLK_RETURN, SDL_WindowID id = 0,
                            bool registered = false) -> std::optional<AgentRegistration> {
        SDL_Event event{};
        event.type = SDL_EVENT_KEY_DOWN;
        event.key.windowID = id ? id : SDL_GetWindowID(window.get());
        event.key.key = code;
        screen.event(event);
        auto result = screen.takeRequest(true, 101, registered);
        if (!result) return {};
        require(!screen.messages.visible(), "Rejected input committed a draft");
        return std::get<AgentRegistration>(std::move(*result));
    };
    const auto leave = [](PublicServerForm &screen) {
        screen.buttons.activate("onboarding_return");
        auto result = screen.takeRequest(true, 102);
        require(result && std::holds_alternative<PublicServerForm::Login>(*result), "Return stopped working");
    };
    const auto message=[&](PublicServerForm &screen,const char *id){
        screen.update(100000);
        if (!screen.messages.visible() || screen.messages.text()!=shared->content->catalogs().lookup(shared->locale,std::string("hacker-elite:registration.error.")+id).message.text)
            throw std::runtime_error(std::string("Wrong validation message: ")+id+"; received: "+std::string(screen.messages.text()));
        require(!screen.takeError(),"Rejected input committed a draft or failed the form");screen.messages.close();
    };
    {
        auto screen=page();require(!screen->takeError() && screen->input() && !screen->buttons.highlighted(),"Registration failed start or assigned focus");
        require(screen->buttons.get("registration_name")->caption=="Fill this in" && screen->buttons.get("registration_password")->caption.empty(),"Initial field values changed");
        require(screen->buttons.get("registration_done")->bounds.y==400 && screen->buttons.get("registration_done")->tooltip=="Click here when finished","Done geometry/tooltip changed");
        require(screen->buttons.get("registration_password2")->bounds.y==200 && screen->buttons.get("registration_password_label")->caption=="Enter your password","Field presentation changed");
        screen->draw();
        {
            std::unique_ptr<SDL_Surface,decltype(&SDL_DestroySurface)> image(SDL_RenderReadPixels(renderer.get(),nullptr),SDL_DestroySurface);check(bool(image));
            const auto background=shared->assets->theme.color("Background").rgb();bool ink=false;
            for(int y=140;y<160;++y)for(int x=270;x<440;++x) {
                Uint8 r,g,b,a;check(SDL_ReadSurfacePixel(image.get(),x,y,&r,&g,&b,&a));
                ink=ink || r!=background.r || g!=background.g || b!=background.b;
            }
            require(ink,"Registration placeholder was clipped out of its field");
        }
        if (const auto directory=std::getenv("HACKER_ELITE_CAPTURE_DIR")) {
            std::unique_ptr<SDL_Surface,decltype(&SDL_DestroySurface)> image(SDL_RenderReadPixels(renderer.get(),nullptr),SDL_DestroySurface);
            check(bool(image));check(SDL_SaveBMP(image.get(),(fs::path(directory)/"registration.bmp").string().c_str()));
        }
        check(SDL_RenderPresent(renderer.get()));
        submit(*screen,SDLK_RETURN,SDL_GetWindowID(window.get())+1);require(!screen->messages.visible(),"Foreign-window Enter submitted");
        submit(*screen);message(*screen,"username");
        for(const auto name:{"","NUL","COM1","End "}) {fill(*screen,name,"pw","pw");submit(*screen);message(*screen,"invalid-name");}
        fill(*screen,"aGeNt","pw","pw");submit(*screen);message(*screen,"duplicate");
        const std::string name(63,'N'),password(32,'p');fill(*screen,name+":ignored",password+"a",password+"b");
        require(submit(*screen,SDLK_KP_ENTER)==AgentRegistration{name,password},"Submission did not bound before validation/comparison");
        require(screen->buttons.get("registration_name")->caption==name+":ignored","Submission rewrote displayed name");
        fill(*screen,"Fill this in","","");submit(*screen, SDLK_RETURN, 0, true);message(*screen,"registered");
        leave(*screen);
    }
    {
        auto screen=page();fill(*screen,std::string(62,'a')+"e\u0301","pw","pw");
        require(submit(*screen)==AgentRegistration{std::string(62,'a'),"pw"},"UTF-8 submission split a grapheme");
    }
    {
        auto screen=page();fill(*screen,"NEWAGENT","pw","pw");
        require(submit(*screen)==AgentRegistration{"NEWAGENT","pw"},"NEWAGENT was not accepted as a name");
        submit(*screen, SDLK_RETURN, 0, true);message(*screen,"registered");
    }
    {
        auto screen = page();
        const auto script = Detail::readFile(root / "onboarding_draft.lua", maxScriptSourceBytes);
        using enum ScriptKind;
        ScriptProgram suite(std::string(script.begin(), script.end()), "onboarding draft", {
            {"submit", {String, String, String}, Boolean, [&](auto args) -> ScriptValue {
                fill(*screen, std::get<std::string>(args[0]), std::get<std::string>(args[1]),
                     std::get<std::string>(args[2]));
                return submit(*screen).has_value();
            }},
            {"feedback", {String}, Boolean, [&](auto args) -> ScriptValue {
                screen->update(100000);
                const auto key = "hacker-elite:registration.error." + std::get<std::string>(args[0]);
                const auto expected = shared->content->catalogs().lookup(shared->locale, key).message.text;
                return screen->messages.visible() && screen->messages.text() == expected && !screen->takeError();
            }},
            {"dismiss", {}, Nil, [&](auto) -> ScriptValue {
                screen->messages.close();
                return {};
            }},
            {"select_replacement", {}, Nil, [&](auto) -> ScriptValue {
                screen.reset();
                shared->content = std::make_unique<const ContentSet>(
                    ContentSet::load({base, root / "registration-policy"}, &shared->data));
                screen = page();
                return {};
            }},
            {"failed", {}, Boolean, [&](auto) -> ScriptValue { return screen->takeError().has_value(); }},
        });
        suite.invoke("run");
    }
    restore();
    for(const auto suffix:{".usr.backup",".tmp",".state0",".state1"}) {
        const auto path=root/"active"/(std::string("Reserved")+suffix);std::ofstream(path)<<"reserved";
        require(shared->profiles->checkNewAgent("RESERVED")==NewAgentStatus::Duplicate,"Sidecar or roster prefix did not reserve a name");fs::remove(path);
    }
    {
        const auto existing=root/"active"/fs::path(u8"Éclair.tmp"), alias=root/"active"/fs::path(u8"éclair.tmp");
        std::ofstream(existing)<<"reserved";
        const auto expected=fs::exists(alias)?NewAgentStatus::Duplicate:NewAgentStatus::Available;
        require(shared->profiles->checkNewAgent("éclair")==expected,"Preflight ignored the host filesystem's Unicode aliases");fs::remove(existing);
    }
    fs::create_directory(root/"active/Directory.usr");require(shared->profiles->checkNewAgent("directory")==NewAgentStatus::Duplicate,"Directory reservation was ignored");fs::remove(root/"active/Directory.usr");
    {
        fs::rename(root/"active",root/"hidden");auto screen=page();fill(*screen,"Fresh","pw","pw");submit(*screen);message(*screen,"io");fs::rename(root/"hidden",root/"active");
        auto directory=std::move(shared->profiles);shared->profiles.reset();auto missing=page();fill(*missing,"Fresh","pw","pw");submit(*missing);message(*missing,"io");shared->profiles=std::move(directory);
    }
    {
        auto screen=page();submit(*screen, SDLK_RETURN, 0, true);message(*screen,"registered");
    }
    {
        const auto digest=shared->content->sha256();
        shared->content=std::make_unique<const ContentSet>(ContentSet::load({base,root/"registration-translation"},&shared->data));
        shared->locale="fr";
        require(shared->content->sha256()==digest,"Registration translation changed gameplay identity");
        auto screen=page();
        if(const auto error=screen->takeError())throw std::runtime_error("Translated registration: "+*error);
        require(screen->input() && screen->buttons.get("registration_name")->caption=="Votre nom"
            && screen->buttons.get("registration_done")->caption=="Valider","Registration catalog contributions were bypassed");
        submit(*screen);message(*screen,"username");
        fill(*screen,"Local","pw","pw");
        require(submit(*screen)==AgentRegistration{"Local","pw"},"Translation changed C++ validation/acceptance");
        screen->draw();check(SDL_RenderPresent(renderer.get()));
    }
    {
        shared->content=std::make_unique<const ContentSet>(ContentSet::load({base,root/"registration-placeholder"},&shared->data));
        auto screen=page();
        require(screen->input() && screen->buttons.get("registration_name")->caption.size()==65,"Long localized placeholder did not initialize");
        submit(*screen);message(*screen,"username");
    }
    restore();shared->locale="en";
    {
        shared->content=std::make_unique<const ContentSet>(ContentSet::load({base,root/"registration-feedback-glyph"},&shared->data));
        auto screen=page();const auto field=screen->buttons.get("registration_name");
        submit(*screen);
        require(screen->takeError() && screen->input() && screen->messages.visible()
            && screen->buttons.get("registration_name")==field && field->caption=="Fill this in","Feedback failure published a draft or changed live fields");
        screen->messages.close();fill(*screen,"Discard","secret","secret");
        require(!submit(*screen),"Failed registration owner accepted a later submit");
        leave(*screen);
    }
    restore();
    for(const auto variant:{"retired-feature","retired-target"}) {
        bool rejected=false;
        try{ContentSet::load({base,root/(std::string("registration-")+variant)},&shared->data);}catch(const std::exception &failure){
            rejected=std::string_view(failure.what()).find(std::string_view(variant)=="retired-feature"?"registration-v1":"onboarding.registration")!=std::string_view::npos;
        }
        require(rejected,"Retired registration API was accepted");
    }
    {
        auto screen = page();
        fill(*screen, "Cancel", "pw", "pw");
        auto done = screen->buttons.get("registration_done");
        screen->buttons.activate(done->id());
        screen.reset();
        auto fresh = page();
        require(!fresh->takeRequest(true, 110) && fresh->form.field("password")->caption.empty(),
                "Retired form delivered a pending registration");
    }
    shared->locale="fr";{auto screen=page();require(!screen->takeError() && screen->input(),"Fallback form did not fit");submit(*screen);message(*screen,"username");screen->draw();check(SDL_RenderPresent(renderer.get()));}shared->locale="en";
    const auto click=[&](Frontend &frontend,SDL_Rect bounds,std::uint32_t now){
        SDL_Event event{};event.type=SDL_EVENT_MOUSE_BUTTON_UP;event.button.windowID=SDL_GetWindowID(window.get());event.button.button=SDL_BUTTON_LEFT;check(SDL_RenderCoordinatesToWindow(renderer.get(),bounds.x+bounds.w/2.f,bounds.y+bounds.h/2.f,&event.button.x,&event.button.y));check(SDL_PushEvent(&event));
        while(SDL_PollEvent(&event))if(event.type==SDL_EVENT_MOUSE_BUTTON_UP)frontend.event(event,now);
    };
    const auto reach=[&](Frontend &frontend){
        click(frontend,frontend.login()->controls.buttons.get("newgame")->bounds,Test::initialTime(100));Test::finishInitialLoading(frontend,Test::initialTime(100));
    };
    // The dedicated loading fixture bypasses timed diagrams, preserving real page composition.
    shared->content=std::make_unique<const ContentSet>(ContentSet::load({base},&shared->data));
    {
        Frontend frontend(*window,*renderer,*shared,Test::initialTime(0));reach(frontend);
        require(frontend.about()!=nullptr,"Handoff fixture did not reach About");
        click(frontend,frontend.about()->buttons.get("publicserver_ok")->bounds,101);frontend.update(1101);
        click(frontend,frontend.publicMenu()->buttons.get("publicserver_option1")->bounds,102);
        click(frontend,frontend.membership()->buttons.get("publicserver_continue")->bounds,103);
        require(frontend.registration() && !frontend.membership(),"Membership did not publish registration");
        const auto pack = root / "signup";
        shared->developmentPacks = {base, pack};
        const auto key = [&](SDL_Keycode code) {
            SDL_Event event{};
            event.type = SDL_EVENT_KEY_DOWN;
            event.key.key = code;
            event.key.windowID = SDL_GetWindowID(window.get());
            frontend.event(event, 104);
        };
        const auto reload = [&](const char *manifest) {
            fs::copy_file(pack / manifest, pack / "manifest.json", fs::copy_options::overwrite_existing);
            key(SDLK_F5);
            require(frontend.registration(), "Reload lost registration");
        };
        auto &screen = *frontend.registration();
        fill(screen, "Draft", "private", "private");
        const auto old = screen.form.field("password");
        screen.buttons.highlight(old);
        reload("unmasked.json");
        require(screen.messages.visible() && !screen.buttons.get("unmasked") &&
                screen.form.field("password") == old && old->caption == "private",
                "Failed reload damaged the original editor");
        screen.messages.close();
        screen.buttons.highlight(old);
        screen.buttons.activate("onboarding_return");
        reload("replacement.json");
        frontend.update(104);
        require(frontend.registration() == &screen && screen.buttons.get("preview_done") && screen.form.field("name")->caption == "Draft" &&
                screen.buttons.highlighted() == screen.form.field("password") &&
                screen.form.field("password")->caption.empty() && screen.form.field("confirmation")->caption.empty(),
                "Reload lost focus or name, or retained credentials");
        key(SDLK_RETURN);
        require(screen.messages.visible() && !frontend.registrationDraft(), "Empty password reached the gateway");
        screen.messages.close();
        require(screen.input()->replace("preview_password", "pw") &&
                screen.input()->replace("preview_confirmation", "pw"), "Replacement editor failed");
        key(SDLK_KP_ENTER);
        shared->developmentPacks.clear();
        require(frontend.registrationDraft()==AgentRegistration{"Draft","pw"} && frontend.gateway() && !frontend.registration(),"Frontend did not transfer the accepted draft to gateway selection");
        click(frontend,frontend.gateway()->buttons.get("nearestgateway_location 0")->bounds,105);
        require(frontend.explanation() && frontend.onboardingProfile() && !frontend.gateway(),"Gateway publication did not open explanation");
        click(frontend,frontend.explanation()->buttons.get("onboarding_return")->bounds,107);require(frontend.login() && !frontend.registrationDraft(),"Return retained the registration draft");
        require(!frontend.failed(),"Default registration reported a form failure");
        OnboardingProfile saved;require(shared->onboarding->load("Draft",saved).succeeded(),"Registration/gateway flow did not publish a readable record");
        fs::remove(root/"active/Draft.usr");
    }
    for(const auto variant:{"long","glyph","tooltip-glyph","missing-base"}) {
        const auto path=root/(std::string("registration-")+variant);
        const std::vector<fs::path> paths=std::string_view(variant)=="missing-base"
            ? std::vector<fs::path>{path} : std::vector<fs::path>{base,path};
        shared->content=std::make_unique<const ContentSet>(ContentSet::load(paths,&shared->data));shared->locale="fr";
        Frontend frontend(*window,*renderer,*shared,Test::initialTime(0));reach(frontend);
        click(frontend,frontend.about()->buttons.get("publicserver_ok")->bounds,101);frontend.update(1101);
        click(frontend,frontend.publicMenu()->buttons.get("publicserver_option1")->bounds,102);
        const auto old=frontend.membership()->buttons.get("publicserver_continue");click(frontend,old->bounds,103);
        require(frontend.membership() && !frontend.registration() && frontend.failed() && frontend.membership()->buttons.get("publicserver_continue")==old && frontend.membership()->messages.visible(),"Rejected registration candidate replaced membership");
        click(frontend,frontend.membership()->buttons.get("msgbox_close")->bounds,104);
        click(frontend,frontend.membership()->buttons.get("onboarding_return")->bounds,105);require(frontend.login(),"Rejected candidate trapped the player");
    }
    require(Detail::readFile(root/"active/Agent.usr",1024)==original && shared->profiles->list().entries.size()==1,"Registration wrote or changed profiles");
    std::cout<<"Video: "<<SDL_GetCurrentVideoDriver()<<"; renderer: "<<SDL_GetRendererName(renderer.get())<<'\n';
    std::cout<<"Registration validation, catalogs, input, drafts and checked handoff contracts passed\n";
}
}
int main(int argc,char **argv){try{if(argc!=5)throw std::invalid_argument("Expected ROOT DATA BASE FALLBACK");const auto path=[](const char *value){const std::string_view s(value);return fs::path(std::u8string(s.begin(),s.end()));};run(path(argv[1]),path(argv[2]),path(argv[3]),path(argv[4]));return 0;}catch(const std::exception &failure){std::cerr<<failure.what()<<'\n';return 1;}}
