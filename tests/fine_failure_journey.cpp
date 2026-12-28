// SPDX-License-Identifier: GPL-3.0-or-later
#include "scheduled_event_fixture.h"
#include "app/frontend.h"
#include "debug/log.h"
#include "game/terminal_session.h"
#include <SDL3/SDL_main.h>
#include <algorithm>
#include <fstream>
#include <iostream>
#include <map>
#include <nlohmann/json.hpp>

namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
using Json = nlohmann::json;
std::string stage = "setup";
void require(bool value, const char *why) { if (!value) throw std::runtime_error(why); }
Json facts(const SessionState &state, const ContentSet &content) {
    const auto bytes = encodeSessionRecord(state,content);
    auto result=Json::parse(bytes.begin()+8,bytes.end()-4).at("state");
    // Independently forked slots have their own publication counters.
    result["generation"]=0;
    return result;
}
Json read(const fs::path &file) { Json value; std::ifstream(file)>>value; return value; }
void write(const fs::path &file, const Json &value) { std::ofstream(file)<<value.dump(); }
auto files(const fs::path &home) {
    std::map<fs::path,std::pair<std::string,fs::file_time_type>> result;
    for(const auto &p:fs::directory_iterator(home)) if(p.is_regular_file()) {
        std::ifstream input(p.path(),std::ios::binary);
        result.emplace(p.path().filename(),std::pair{std::string(std::istreambuf_iterator<char>(input),{}),p.last_write_time()});
    }
    return result;
}
void checkpoint(const fs::path &home, const SessionState &state, const ContentSet &content) {
    fs::create_directories(home);
    auto profile = state.profile; profile.stage = OnboardingProfile::Stage::GatewaySelected;
    const OnboardingProfiles profiles(home);
    require(profiles.create(profile).succeeded() && profiles.complete(profile).succeeded(),"Cannot fork fine checkpoint");
    auto captured = state; captured.generation = 0;
    SessionStorage(home).save(captured,content);
}
struct Journey {
    SDL_Window &window;
    SDL_Renderer &renderer;
    CatalogLoginData &shared;
    Frontend front;
    std::uint32_t now = 1000;
    Journey(SDL_Window &w, SDL_Renderer &r, CatalogLoginData &shared)
        : window(w),renderer(r),shared(shared),front(w,r,shared,0) {
        require(front.login() && front.login()->input.replace("userid_name","Agent") &&
                front.login()->input.replace("userid_code","unused"),"Cannot enter restored fine login");
        SDL_Event e{};e.type=SDL_EVENT_KEY_DOWN;e.key.key=SDLK_RETURN;e.key.windowID=SDL_GetWindowID(&w);
        front.event(e,now);
        require(front.desktop() && front.session(),"Fine checkpoint did not restore Desktop");
    }
    ButtonManager &buttons() {
        if(front.desktop()) return front.desktop()->buttons();
        if(front.disavowed()) return front.disavowed()->buttons;
        if(front.obituary()) return front.obituary()->buttons;
        throw std::runtime_error("Fine journey has no active controls");
    }
    std::shared_ptr<Button> button(const std::string &id) {
        auto b=buttons().get(id);
        if (!b) throw std::runtime_error("Missing fine journey control: "+id);
        return b;
    }
    void click(const std::string &id) {
        front.draw(0);require(SDL_RenderPresent(&renderer),"Cannot present fine controls");
        auto b=button(id);float x,y;
        require(SDL_RenderCoordinatesToWindow(&renderer,b->bounds.x+2.f,b->bounds.y+2.f,&x,&y),"Cannot map fine input");
        for(auto type:{SDL_EVENT_MOUSE_MOTION,SDL_EVENT_MOUSE_BUTTON_DOWN,SDL_EVENT_MOUSE_BUTTON_UP}) {
            SDL_Event e{};e.type=type;
            if(type==SDL_EVENT_MOUSE_MOTION) {e.motion.windowID=SDL_GetWindowID(&window);e.motion.x=x;e.motion.y=y;}
            else {e.button.windowID=SDL_GetWindowID(&window);e.button.button=SDL_BUTTON_LEFT;e.button.x=x;e.button.y=y;}
            front.event(e,++now);
        }
    }
    void frame(std::uint32_t elapsed=200) {
        now+=elapsed;front.update(now);
        require(!front.failed(),"Fine Frontend failed");
        if(auto *desktop=front.desktop()) {
            if(auto error=desktop->takeError()) throw std::runtime_error(*error);
            if(desktop->messages().visible())
                throw std::runtime_error("Fine failure opened a dialog: "+std::string(desktop->messages().text()));
        }
    }
    void dismissPause() {
        if(front.desktop()->messages().visible()) {
            auto &box=front.desktop()->messages();box.update(now,false);
            require(front.session()->speed==0 && box.text()==shared.content->catalogs().lookup(shared.locale,
                    "hacker-elite:hud.pause.body").message.text,"Unexpected dialog before fine resume");
            click("msgbox_close");
        }
    }
    void fast() {
        dismissPause();
        click("hud_speed 3");
    }
    template<class F> void until(F done, const char *why, unsigned limit=1000) {
        for(unsigned i=0;i<limit && !done();++i) frame();
        require(done(),why);
    }
    void capture(const fs::path &file) {
        front.draw(0);
        std::unique_ptr<SDL_Surface,decltype(&SDL_DestroySurface)> image(SDL_RenderReadPixels(&renderer,nullptr),SDL_DestroySurface);
        require(image && SDL_SaveBMP(image.get(),file.string().c_str()),"Cannot capture fine UI");
    }
};
void run(const fs::path &root,const fs::path &data,const fs::path &base,const fs::path &font,
         const std::string &scenario,const std::string &phase,bool tracing) {
    require(SDL_Init(SDL_INIT_VIDEO),"Cannot initialize SDL");
    struct Quit {~Quit(){SDL_Quit();}} quit;
    const bool continuous=phase=="continuous",pending=phase=="pending"||phase=="changed";
    require(continuous||pending||phase=="warned","Unknown fine expiry phase");
    const bool custom=scenario.ends_with("custom");
    const bool reselected = scenario.find("-reselected-") != std::string::npos;
    const bool abandon =
        scenario.starts_with("fine-abandon-") || scenario.starts_with("fine-additional-abandon-");
    const bool additional = scenario.starts_with("fine-additional-");
    const auto suffix=tracing?"on":"off";
    const auto prefix=scenario+"-"+suffix;
    const auto home=root/(prefix+"-"+phase+"-profiles");
    const auto expected=read(root/(scenario+"-checkpoint.json"));
    std::vector<std::string> args{"test","--login","macos",root.string(),data.string(),base.string(),
        "--profiles",home.string(),"--fallback",font.string(),"--pack",(root/"fine-no-offers").string()};
    if (abandon) args.insert(args.end(), {"--pack", (root / "fine-presentation-clock").string()});
    if(custom) args.insert(args.end(),{"--pack",(root/"fine-custom").string()});
    if (custom && abandon && !reselected && phase != "changed")
        args.insert(args.end(), {"--pack", (root / "fine-abandon-custom").string()});
    if(phase=="changed") {
        args.insert(args.end(),{"--pack",(root/"fine-retired-expiry").string()});
        if (abandon || reselected)
            args.insert(args.end(), {"--pack", (root / "fine-retired-failure").string()});
    } else if (reselected) {
        args.insert(args.end(), {"--pack", (root / "fine-expiry-reselected").string(), "--pack",
                                 (root / "fine-failure-reselected").string()});
    } else if (custom)
        args.insert(args.end(), {"--pack", (root / "fine-expiry-custom").string()});
    std::vector<char*> argv;for(auto &a:args)argv.push_back(a.data());
    auto shared=loadCatalogLogin(int(argv.size()),argv.data(),1);
    Debug::configure(tracing?Debug::Configuration{3,std::uint64_t{1}<<static_cast<unsigned>(Debug::Component::Tracing)}:Debug::Configuration{});
    const auto &content=*shared->content;
    const auto checkpointFile=[&](std::string_view kind) {return root/(prefix+"-"+std::string(kind)+".json");};
    std::unique_ptr<SDL_Window,decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("Earned fine failure",1024,768,0),SDL_DestroyWindow);
    require(bool(window),"Cannot create fine window");
    std::unique_ptr<SDL_Renderer,decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(),nullptr),SDL_DestroyRenderer);
    require(bool(renderer),"Cannot create fine renderer");
    require(SDL_SetRenderLogicalPresentation(renderer.get(),1024,768,SDL_LOGICAL_PRESENTATION_LETTERBOX),"Cannot set logical fine canvas");
    const auto beforeOpening=files(home);
    Journey t(*window,*renderer,*shared);stage="restored "+phase;
    auto wanted=continuous?expected.at("state"):read(checkpointFile(pending?"pending":"warned"));
    wanted["generation"]=0;
    wanted["world_next_update"] = 0;
    const auto opened=facts(*t.front.session(),content);
    if(opened!=wanted) {
        std::string paths;
        for(const auto &change:Json::diff(wanted,opened)) paths+=" "+change.at("path").get<std::string>();
        throw std::runtime_error("Opening changed saved fine facts:"+paths);
    }
    require(files(home)==beforeOpening,"Fine opening rewrote its profile checkpoint");
    t.dismissPause();
    t.click("okbutton 0 0 127.0.0.1");for(unsigned i=0;i<12;++i)t.frame();
    Json result;
    if(continuous) {
        if (additional) {
            const auto &state = *t.front.session();
            require(state.financial && state.financial->playerAccounts &&
                        state.financial->playerAccounts->size() == 2 &&
                        state.account.bank == state.financial->playerAccounts->back().bank &&
                        state.account.number == -17 && state.account.balance == 17000,
                    "Failure journey did not restore its selected second-bank account");
            t.until([&] {
                const auto icon = t.button("hud_finance");
                return t.buttons().findAt({icon->bounds.x + 2, icon->bounds.y + 2}) == icon;
            }, "Restored Finance icon did not become clickable");
            t.fast();
            t.click("hud_speed 1");
            t.click("hud_finance");
            t.frame();
            require(t.button("finance_balance")->caption ==
                        "Balance : " + std::to_string(expected.at("total").get<int>()) + " credits",
                    "Failure journey Finance lost its combined balance");
            t.click("hud_finance");
        }
        const auto before=*t.front.session();
        require(before.missions.size()==1 && before.missions.front().id==expected.at("mission") && before.missions.front().fine,
                "Fine checkpoint did not retain the earned unpaid assignment");
        const auto fine=before.missions.front();
        auto failureDate=before.date;
        t.click("hud_mission 0");
        t.until([&]{return t.button("mission_description")->caption==formatSessionText(content,"en",fine.description) &&
            t.button("mission_details box")->caption.find(formatSessionText(content,"en",fine.details))!=std::string::npos;},
            "Earned fine terms did not reach Mission UI");
        t.capture(root/(prefix+"-assigned.bmp"));
        if(abandon) {
            stage="abandon confirmation";
            const auto shown=facts(*t.front.session(),content);
            t.click("mission_abandon");
            require(t.button("mission_abandon")->caption=="! ABANDON !" && facts(*t.front.session(),content)==shown,
                    "First Abandon release changed the fine or failed to arm confirmation");
            t.click("mission_close");t.click("hud_mission 0");
            require(t.button("mission_abandon")->caption=="Abandon" && facts(*t.front.session(),content)==shown,
                    "Reopened fine retained transient abandonment confirmation");
            failureDate=t.front.session()->date;
            t.click("mission_abandon");t.click("mission_abandon");t.frame();
            require(t.front.session()->missions.empty() && t.front.session()->date<fine.fine->dueDate &&
                    !t.buttons().get("mission_abandon"),"Confirmed fine abandonment did not publish before its deadline or retire its pane");
        } else {
            t.click("mission_close");t.fast();
            unsigned checks=0;
            while(!t.front.session()->missions.empty() && checks<400) {
                const auto &state=*t.front.session();
                const auto previous=std::ranges::find_if(state.worldSchedule->events, Test::matchesScheduledEvent(WorldEventKind::MissionDueCheck))->date;
                t.frame();++checks;
                if(t.front.session()->missions.empty()) break;
                const auto next=std::ranges::find_if(t.front.session()->worldSchedule->events, Test::matchesScheduledEvent(WorldEventKind::MissionDueCheck))->date;
                if(next!=previous) {
                    require(t.front.session()->date<=fine.fine->dueDate,"Fine survived a daily check after its due date");
                    require(next == previous +
                                        (reselected ? 21600
                                         : custom   ? 43200
                                                    : 86400) +
                                        1,
                            "Fine daily cursor lost previous-event cadence or native fast-clock head shift");
                    require(t.front.session()->missions == before.missions,
                            "Daily evaluation rewrote the captured fine before removal");
                    result["checks"].push_back(facts(*t.front.session(),content));
                }
            }
            require(t.front.session()->missions.empty(),"Earned unpaid fine did not expire");
            failureDate=t.front.session()->date;
            if (reselected) {
                require(result.contains("checks") && !result["checks"].empty() &&
                            failureDate <= fine.fine->dueDate && failureDate + 86400 > fine.fine->dueDate,
                        "Reloaded expiry policy did not remove the unchanged fine one day early");
            }
        }
        const auto &after=*t.front.session();
        require(after.account == before.account, "Fine failure changed the active account");
        require(after.financial == before.financial, "Fine failure changed the financial world");
        require(after.randomSeed == before.randomSeed, "Fine failure changed the RNG");
        require(after.uplinkRating == before.uplinkRating && after.neuromancerRating == before.neuromancerRating &&
                    after.creditRating == before.creditRating,
                "Fine failure changed ratings");
        if(abandon) {
            require(after.messages.size()==before.messages.size()+1 && after.mail->uplinkScore==before.mail->uplinkScore &&
                    after.mail->neuromancerScore==before.mail->neuromancerScore && after.mail->pending==before.mail->pending,
                    "Fine abandonment lost its sole failure message or changed rewards and pending mail");
            const auto &failure=after.messages.back();
            const auto employer=std::ranges::find(after.companyWorld->companies,fine.contact,&SessionCompany::mailbox);
            require(employer!=after.companyWorld->companies.end() && failure.sender==employer->name &&
                    formatSessionText(content,"en",failure.subject)=="Failure to pay fine" &&
                    failure.body.key=="hacker-elite:mail.fine.failed.body" && failure.body.arguments.empty(),
                    "Fine abandonment lost its raw employer, subject or fine-specific body");
        } else require(after.messages==before.messages && after.mail==before.mail,"Fine expiry added ordinary failure mail or rating effects");
        require(!t.buttons().get("hud_mission 0"),"Expired fine retained its HUD assignment");
        const auto warning=std::ranges::find(after.worldSchedule->events,WorldEventKind::GatewaySeizureWarning,worldEventKind);
        const auto terminal=std::ranges::find(after.worldSchedule->events,WorldEventKind::GatewaySeizure,worldEventKind);
        require(
            warning != after.worldSchedule->events.end() && terminal != after.worldSchedule->events.end() &&
                warning->date == failureDate + (reselected          ? 181
                                                : abandon && custom ? 179
                                                                    : 178) *
                                                   60 &&
                terminal->date == failureDate + (reselected          ? 183
                                                 : abandon && custom ? 181
                                                                     : 180) *
                                                    60 &&
                warning->seizure && terminal->seizure && warning->seizure->wrappedDate == terminal->date &&
                warning->seizure->reason == terminal->seizure->reason &&
                warning->seizure->gatewayId == after.gateway.instanceId &&
                warning->seizure->name == "PLAYER" &&
                formatSessionText(content, "en", terminal->seizure->reason) ==
                    "For refusing to pay a " + std::to_string(fine.fine->amount) + "c fine.\n",
            "Fine failure lost expected warning/terminal timing, copied gateway or captured reason");
        t.capture(root/(prefix+"-removed.bmp"));t.click("hud_speed 0");
        result["pending"]=facts(after,content);write(checkpointFile("pending"),result["pending"]);
        checkpoint(root/(prefix+"-pending-profiles"),after,content);
        if (abandon) {
            const auto body = formatSessionText(content, "en", after.messages.back().body);
            t.dismissPause();
            t.click("hud_message " + std::to_string(after.messages.size() - 1));
            t.until([&]{return t.button("email_subject")->caption == "Subject : Failure to pay fine" &&
                    t.button("email_body box")->caption == body;}, "Fine abandonment mail did not reach the UI");
            t.capture(root/(prefix+"-failure-mail.bmp"));t.click("email_close");
        }
    } else result["pending"]=read(checkpointFile("pending"));
    if(continuous||pending) {
        stage="warning "+phase;
        require(t.front.session()->gateway.proximity.has_value(),"Fine gateway proximity is unknown");
        const auto proximity=*t.front.session()->gateway.proximity;
        t.fast();
        t.until([&]{return t.front.session() && t.front.session()->gateway.proximity!=proximity;},"Fine warning never ran",10);
        t.click("hud_speed 0");
        require(t.front.session()->gateway.proximity==proximity+2 && !t.front.session()->obituary &&
                std::ranges::none_of(t.front.session()->worldSchedule->events,[](const auto &e){return worldEventKind(e)==WorldEventKind::GatewaySeizureWarning;}),
                "Fine warning repeated or reached terminal before its own event");
        result["warned"]=facts(*t.front.session(),content);
        if(continuous) {
            write(checkpointFile("warned"),result["warned"]);
            checkpoint(root/(prefix+"-warned-profiles"),*t.front.session(),content);
        }
    } else result["warned"]=read(checkpointFile("warned"));
    stage="terminal "+phase;t.fast();
    t.until([&]{return t.front.disavowed()!=nullptr;},"Earned fine did not enter Disavowed",10);
    require(!t.front.session() && !t.front.desktop() && !t.front.obituary(),"Fine terminal retained live gameplay");
    OnboardingProfile profile;require(shared->onboarding->load("Agent",profile).succeeded(),"Fine profile vanished");
    const auto saved=shared->sessions->load(profile,content);
    require(saved && saved->state.obituary &&
                saved->state.obituary->money == expected.value("total", expected.at("balance").get<int>()) &&
                saved->state.speed == 0 && saved->state.missions.empty() &&
                std::ranges::none_of(saved->state.worldSchedule->events,
                                     [](const auto &e) {
                                         return worldEventKind(e) == WorldEventKind::GatewaySeizureWarning ||
                                                worldEventKind(e) == WorldEventKind::GatewaySeizure;
                                     }),
            "Fine terminal was not saved with consumed assignment and legal requests");
    const auto terminalState=facts(saved->state,content);result["terminal"]=terminalState;
    const auto terminalFiles=files(home);
    const auto reason=formatSessionText(content,"en",saved->state.obituary->reason);
    require(reason.find("For refusing to pay a "+std::to_string(expected.at("amount").get<int>())+"c fine.")!=std::string::npos,
            "Fine obituary lost its earned fine amount");
    t.until([&]{return bool(t.buttons().get("disavowed_mainmenu"));}, "Fine Disavowed has no Return", 300);
    t.capture(root/(prefix+"-disavowed.bmp"));t.click("disavowed_mainmenu");
    require(t.front.login() && !t.front.disavowed(),"Fine Return did not reach Login");
    require(t.front.login()->input.replace("userid_name","Agent") && t.front.login()->input.replace("userid_code","unused"),"Fine report login failed");
    SDL_Event key{};key.type=SDL_EVENT_KEY_DOWN;key.key.key=SDLK_RETURN;key.key.windowID=SDL_GetWindowID(window.get());t.front.event(key,++t.now);
    require(t.front.obituary() && !t.front.session() && t.button("obituary_text")->caption==reason,"Fine saved report was not the frozen reason");
    require(facts(shared->sessions->load(profile,content)->state,content)==terminalState && files(home)==terminalFiles,
            "Fine report rewrote saved gameplay or touched profile files");
    t.capture(root/(prefix+"-report.bmp"));
    write(root/(prefix+"-"+phase+"-result.json"),result);
    std::cout<<scenario<<" "<<phase<<" tracing="<<suffix<<" earned "<<(abandon?"abandonment":"expiry")<<", warning, Disavowed and frozen report passed\n";
}
}
int main(int argc,char **argv) {
    try {require(argc==8,"Expected ROOT DATA BASE FONT SCENARIO PHASE TRACING");run(argv[1],argv[2],argv[3],argv[4],argv[5],argv[6],std::string_view(argv[7])=="on");return 0;}
    catch(const std::exception &e){std::cerr<<stage<<": "<<e.what()<<'\n';return 1;}
}
