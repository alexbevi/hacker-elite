// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/desktop.h"
#include "debug/session_encoding.h"
#include "game/session_creation.h"
#include "i18n/text_buffer.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include <SDL3/SDL_main.h>
#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <map>

using namespace HackerElite;
namespace fs=std::filesystem;
namespace {
void require(bool value,const std::string &why) {if (!value) throw std::runtime_error(why);}
void check(bool value) {require(value,SDL_GetError());}
std::string path(const fs::path &p) {const auto v=p.u8string();return {v.begin(),v.end()};}
auto files(const fs::path &root) {
    std::map<fs::path,std::pair<std::vector<std::uint8_t>,fs::file_time_type>> result;
    for (const auto &e:fs::directory_iterator(root)) if (e.is_regular_file())
        result[e.path().filename()]={Detail::readFile(e.path(),maxSessionRecordBytes),e.last_write_time()};
    return result;
}
void write(const fs::path &file,const std::vector<std::uint8_t> &bytes) {
    std::ofstream out(file,std::ios::binary);out.write(reinterpret_cast<const char *>(bytes.data()),bytes.size());out.close();require(!out.fail(),"Cannot write expected Contact record");
}
void run(const fs::path &root,const fs::path &icu,const fs::path &base,const fs::path &font,std::string resume) {
    check(SDL_Init(SDL_INIT_VIDEO));struct Quit {~Quit(){SDL_Quit();}} quit;
    std::unique_ptr<SDL_Window,decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("Contact",1024,768,0),SDL_DestroyWindow);check(bool(window));
    std::unique_ptr<SDL_Renderer,decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(),nullptr),SDL_DestroyRenderer);check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(),1024,768,SDL_LOGICAL_PRESENTATION_LETTERBOX));
    const std::vector<std::string> scenarios=resume.empty() ? std::vector<std::string>{"default","custom","criminal","entry-error","reply-error","provider-error","notification-error","removed","refusal","disconnect","transcript","insufficient-rating","denied","unsupported"} : std::vector<std::string>{resume};
    for (const auto &scenario:scenarios) {
        const auto home=root/(scenario+"-profiles");fs::create_directories(home);
        const auto *retail=std::getenv("HE_CONTACT_UI_RETAIL_ROOT");
        const auto *layout=std::getenv("HE_CONTACT_UI_RETAIL_LAYOUT");
        std::vector<std::string> args{"test","--login",layout ? layout : "macos",retail ? retail : path(root),
            path(icu),path(base),"--profiles",path(home),"--fallback",path(font)};
        if (scenario=="custom" || scenario=="reply-error" || scenario=="provider-error" || scenario=="entry-error" ||
            scenario=="insufficient-rating" || scenario=="denied" || scenario=="unsupported")
            args.insert(args.end(),{"--pack",path(root/scenario)});
        const bool reload = !retail && scenario == "refusal";
        if (reload) args.insert(args.end(), {"--pack", path(root / "negotiator"), "--dev-pack", path(base)});
        std::vector<char *> argv;for (auto &arg:args) argv.push_back(arg.data());
        auto shared=loadCatalogLogin(argv.size(),argv.data(),1);
        shared->assets->theme.load("NAME: Contact test\nAUTHOR: Tests\nCOMMENT: Visible label borders\nTextBorder 1 1 1\n");
        OnboardingProfile profile;
        if (resume.empty()) {
            profile={{"Agent","contact-ui-private-key"},{3,true},OnboardingProfile::Stage::GatewaySelected,captureOnboardingIdentity(*shared->content)};
            require(shared->onboarding->create(profile).succeeded() && shared->onboarding->complete(profile).succeeded(),"Cannot create Contact UI checkpoint");
            profile.stage=OnboardingProfile::Stage::GatewayConnected;
            auto state=createSession(*shared->content,profile,Image{594,315,std::vector<std::uint8_t>(594*315*4,255)},SessionRandom(12345));
            state.bootComplete=true;state.uplinkRating=scenario=="criminal" ? 1 : 10;
            if (scenario=="criminal") state.playerConvictions="Conviction\n";
            auto offer=SessionMissionOffer{state.missions.front(),state.date,state.missions.front().description,1,-1};
            offer.mission.id=2;offer.mission.payment=101;offer.mission.contactTerms=SessionMissionContact{111,{},{},{}};
            offer.mission.description={"hacker-elite:missions.generate","hacker-elite:missions.theft.description.rival",{}};
            if (scenario=="transcript") {
                offer.mission.difficulty=6;
                for (unsigned n = 0; n < 160; ++n) {
                    auto host = state.hosts.front();
                    host.address = "222.111.98." + std::to_string(n + 1);
                    host.files.emplace(64);
                    for (unsigned i = 0; i < 8; ++i)
                        require(host.files->insert({"Synthetic file " + std::to_string(i), 1, 2}).has_value(),
                                "Could not populate unrelated Contact fixture files");
                    state.hosts.push_back(std::move(host));
                }
            }
            auto other=offer;other.mission.id=3;
            state.missionBoard->offers = {offer, other};
            if (scenario == "removed")
                std::swap(state.missionBoard->offers[0], state.missionBoard->offers[1]);
            state.missionBoard->nextMissionId = 4;
            shared->sessions->save(state,*shared->content);
        } else require(shared->onboarding->load("Agent",profile).succeeded(),"Cannot load Contact UI checkpoint");
        GameSession session;auto opening=prepareSession(*shared->sessions,*shared->content,profile,{});session.publish(opening,*shared->content);
        if (!resume.empty()) require(encodeSessionRecord(*session.state(),*shared->content)==Detail::readFile(root/(scenario+".expected"),maxSessionRecordBytes) &&
                                     !session.missionContactId(),"Fresh Contact world changed or resumed its chat");
        const auto disk=files(home);
        std::uint32_t now=1000;
        {
            Desktop desktop(*renderer,*shared,session,*session.state(),0,Desktop::Entry::Restored);desktop.start(0);
            const auto button=[&](std::string_view id) {
                auto b=desktop.buttons().get(id);require(bool(b),scenario+": missing "+std::string(id)+": "+desktop.takeError().value_or("none"));return b;
            };
            const auto click=[&](std::string_view id) {
                auto b=button(id);SDL_Event e{};e.type=SDL_EVENT_MOUSE_BUTTON_UP;e.button.windowID=SDL_GetWindowID(window.get());e.button.button=SDL_BUTTON_LEFT;
                check(SDL_RenderCoordinatesToWindow(renderer.get(),b->bounds.x+1.f,b->bounds.y+1.f,&e.button.x,&e.button.y));desktop.event(e,++now);
            };
            const auto advance=[&](unsigned milliseconds) {desktop.update(now+=milliseconds);desktop.draw();check(SDL_RenderPresent(renderer.get()));};
            const auto record=[&] {return encodeSessionRecord(*session.state(),*shared->content);};
            const auto transcript=[&] {std::string text;for (int i=0;i<14;++i) if (auto b=desktop.buttons().get("contact_text "+std::to_string(i))) text+=b->caption+'\n';return text;};
            const auto flush=[&] {for (unsigned i=0;i<(scenario=="custom" ? 1000U : 100U);++i) {
                advance(scenario=="custom" ? 5 : 1000);(void)TextBuffer(shared->data,transcript());
            }};
            click("okbutton 0 0 127.0.0.1");advance(1000);
            if (!resume.empty()) {
                const auto speed=session.state()->speed;session.state()->speed=1;
                click("hud_finance");advance(6000);
                require(button("finance_balance")->caption==(scenario=="custom" ? "Balance : 3017 credits" : "Balance : 3055 credits"),"Fresh Finance lost Contact payment ["+button("finance_balance")->caption+"]");
                click("hud_mission 1");advance(6000);
                require(button("mission_payment")->caption.find(scenario=="custom" ? "108" : "111")!=std::string::npos && !desktop.messages().visible(),"Fresh mission pane lost negotiated terms");
                session.state()->speed=speed;
                require(record()==Detail::readFile(root/(scenario+".expected"),maxSessionRecordBytes) && files(home)==disk,"Fresh Contact presentation wrote or changed the world");
                std::cout<<scenario<<" paid Contact world and UI survived a fresh process\n";continue;
            }
            const auto link=std::ranges::find(session.state()->links,"128.185.0.8");
            click("linksscreen_link "+std::to_string(link-session.state()->links.begin()));
            for (unsigned i=0;i<15 && desktop.buttons().get("dialler.number");++i) advance(110);
            click("useridscreen_code 0");advance(5000);click("useridscreen_proceed");advance(1500);
            click("menuscreentext 1 4 128.185.0.8");
            const auto offerRow = scenario == "removed" ? "BBmessage 1" : "BBmessage 0";
            click(offerRow);
            advance(2000);
            session.state()->speed = 0;
            const auto before = record();
            const auto row = button(offerRow);
            const auto openEncodes = Debug::sessionRecordEncodes();
            click("bbs_contact");
            require(Debug::sessionRecordEncodes() == openEncodes, "Opening Contact encoded the session");
            if (scenario=="insufficient-rating" || scenario=="denied" || scenario=="unsupported") {
                require(desktop.buttons().contains(row) && !session.missionContactId() && record()==before,
                        "Rejected start published a conversation or replaced the board");
                if (scenario=="unsupported") require(desktop.messages().visible(),"Unsupported start omitted its notice");
                else {
                    require(!desktop.messages().visible(),"Rejected start used a modal instead of board details");
                    advance(10000);
                    require(button("bbs_details")->caption.find(scenario=="denied" ? "specific instructions" : "sufficient Uplink Rating")!=std::string::npos,
                            "Rejected start omitted its selected details response");
                }
                continue;
            }
            if (scenario=="entry-error") {
                require(desktop.messages().visible() && desktop.buttons().contains(row) && !session.missionContactId() &&
                            !desktop.buttons().get("contact_title") && record()==before,"Failed Contact preflight replaced board or published a chat");continue;
            }
            require(!desktop.messages().visible() && button("contact_title")->caption=="Secure Communication Channel open" &&
                        session.missionContactId()==2 && !desktop.buttons().get("bbs_details"),"Contact did not replace board atomically");
            require(button("contact_text 13")->caption.empty(),"Contact text bypassed its queue");
            advance(0);advance(5);
            require(button("contact_text 13")->caption=="S","Contact reveal did not use five milliseconds per byte");
            SDL_Event escape{};escape.type=SDL_EVENT_KEY_DOWN;escape.key.windowID=SDL_GetWindowID(window.get());escape.key.key=SDLK_ESCAPE;desktop.event(escape,++now);
            require(session.missionContactId()==2 && desktop.buttons().get("contact_title"),"Escape invented refusal/navigation");
            escape.key.key=SDLK_RETURN;desktop.event(escape,++now);
            require(session.missionContactId()==2 && desktop.buttons().get("contact_title"),"Return invented a text submission/navigation");
            if (scenario=="criminal") {
                require(!desktop.buttons().get("contact_question 0") && button("contact_question 7")->caption=="OK, Fine","Criminal refusal exposed normal choices");
                flush();require(transcript().find("cleaner criminal history")!=std::string::npos,"Criminal refusal omitted its transcript");
                click("contact_question 7");require(!session.missionContactId() && desktop.buttons().get("bbs_date") && record()==before,"Criminal refusal changed terms or failed to return");continue;
            }
            require(button("contact_question 5")->bounds.x==245 && button("contact_question 5")->bounds.y==300,"Native choice columns differ");
            if (scenario=="default" && !retail) {
                const auto pixels=[&](int activeIcon=-1,Rgb activeColor={},int activeLabel=-1) {
                    desktop.draw();
                    auto surface=std::unique_ptr<SDL_Surface,decltype(&SDL_DestroySurface)>(SDL_RenderReadPixels(renderer.get(),nullptr),SDL_DestroySurface);
                    check(bool(surface));
                    const auto pixel=[&](int x,int y,Rgb color) {
                        Uint8 r,g,b,a;check(SDL_ReadSurfacePixel(surface.get(),x,y,&r,&g,&b,&a));
                        require(r==color.r && g==color.g && b==color.b,"Contact icon or label border was clipped or used the wrong draw state");
                    };
                    for (int i=0;i<8;++i) {
                        const auto icon=button("contact_questionb "+std::to_string(i))->bounds;
                        pixel(icon.x+1,icon.y+1,i==activeIcon ? activeColor : Rgb{40,60,80});
                        const auto label=button("contact_question "+std::to_string(i))->bounds;
                        require(button("contact_questionb " + std::to_string(i))->caption ==
                                    button("contact_question " + std::to_string(i))->caption,
                                "Question icon lost its matching label");
                        const auto color=shared->assets->theme.color(i==activeLabel ? "TextBorder" : "Background").rgb();
                        pixel(label.x+4,label.y,color);pixel(label.x+4,label.y+label.h-1,color);
                    }
                };
                desktop.buttons().resetInteraction();pixels();
                for (const auto i:{0,7}) {
                    const auto icon=button("contact_questionb "+std::to_string(i));
                    desktop.buttons().highlight(icon);pixels(i,{80,120,160});
                    desktop.buttons().press(icon);pixels(i,{160,60,40});
                    desktop.buttons().resetInteraction();
                    const auto label=button("contact_question "+std::to_string(i));
                    desktop.buttons().highlight(label);pixels(-1,{},i);
                    desktop.buttons().press(label);pixels(-1,{},i);
                    desktop.buttons().resetInteraction();
                }
            }
            click("contact_question 3");
            if (scenario=="provider-error") {
                require(desktop.messages().visible() && !session.missionContactId() && desktop.buttons().get("bbs_date") && record()==before,"Provider failure published terms or retained failed UI");continue;
            }
            if (scenario=="reply-error") {
                require(desktop.messages().visible() && record()==before && session.missionContactId()==2,"Reply preflight consumed terms/RNG or retired retryable chat");
                session.state()->missionBoard->offers[0].mission.contactTerms->maximumPayment=0;
                click("msgbox_close");click("contact_question 3");flush();
                require(session.state()->missionBoard->offers[0].mission.payment==101 && transcript().find("can't offer you any more")!=std::string::npos,
                        "Explicit repair/retry consumed a failed attempt or retried a default rule");continue;
            }
            const auto negotiated=scenario=="custom" ? 108 : 111;
            require(session.state()->missionBoard->offers[scenario=="removed" ? 1 : 0].mission.payment==negotiated,"A choice during greeting failed to publish selected terms");
            if (scenario=="transcript") {
                const auto encodes = Debug::sessionRecordEncodes();
                click("contact_question 0");click("contact_question 1");click("contact_question 2");flush();
                require(Debug::sessionRecordEncodes() == encodes, "Reading Contact replies encoded the session");
                const auto text=transcript();
                require(text.find("Secure online communication")==std::string::npos && text.find("User 'Agent'")==std::string::npos &&
                            text.find("Who is the target?")<text.find("How secure is the target?") &&
                            text.find("Anonymous : We expect security to be high.")!=std::string::npos &&
                            text.find("You may encounter Proxy servers or Firewalls.")!=std::string::npos &&
                            !desktop.buttons().get("contact_text 14"),"Transcript FIFO, fourteen-row eviction or continuation prefix differs");
                click("contact_question 7");require(record()==before,"Information transcript changed RNG or refusal terms");continue;
            }
            if (scenario=="refusal") {
                click("contact_question 4");
                if (reload) {
                    const auto replace = [&](const char *manifest) {
                        fs::copy_file(root / manifest, root / "negotiator/manifest.json", fs::copy_options::overwrite_existing);
                        SDL_Event event{};
                        event.type = SDL_EVENT_KEY_DOWN;
                        event.key.windowID = SDL_GetWindowID(window.get());
                        event.key.key = SDLK_F5;
                        desktop.event(event, ++now);
                    };
                    const auto original = button("contact_question 6");
                    const auto conversation = session.missionContactEpoch();
                    const auto staged = record();
                    replace("replacement.json");
                    require(!desktop.buttons().contains(original) && session.missionContactEpoch() == conversation &&
                                session.missionContactId() == 2 && record() == staged, "Reload restarted negotiation");
                    click("retry");
                    require(button("terms")->caption == "We've already agreed on the amount." && record() == staged,
                            "Reload lost the prior negotiation attempt");
                    const auto sign = button("sign");
                    const auto epoch = session.missionContactEpoch();
                    click("sign");
                    const auto error = desktop.takeError().value_or("no diagnostic");
                    if (error.find("rejected agreement preview") == error.npos)
                        throw std::runtime_error("Unexpected agreement failure: " + error);
                    require(desktop.messages().visible() && desktop.buttons().contains(sign) &&
                                !desktop.buttons().get("hud_mission 1") && record() == staged &&
                                session.missionContactEpoch() == epoch, "Rejected agreement changed the live conversation");
                    click("msgbox_close");
                    replace("original.json");
                    require(!desktop.buttons().contains(sign) && session.missionContactId() == 2 &&
                                session.missionContactEpoch() == epoch && files(home) == disk,
                            "Restoring the original view changed the conversation or profile");
                }
                click("contact_question 7");
                advance(2000);
                require(!session.missionContactId() && !desktop.buttons().get("contact_text 13") && desktop.buttons().get("bbs_date") && record()==before,
                        "Refusal with a queued transcript did not restore opening terms or retire callbacks");continue;
            }
            if (scenario=="disconnect") {
                click("contact_question 4");click("worldmap_connect");advance(5000);
                require(!session.missionContactId() && !session.state()->connected && !desktop.buttons().get("contact_title") &&
                            session.state()->missionBoard->offers[0].mission.payment==111 &&
                            session.state()->missionBoard->offers[0].mission.paymentStatus==1,
                        "Disconnect retained queued Contact controls or rolled back negotiated terms");continue;
            }
            flush();
            require(transcript().find("Agent : I want more money")!=std::string::npos &&
                        transcript().find("User 'Agent' has entered")!=std::string::npos &&
                        transcript().find(scenario=="custom" ? "Renégocié" : "because of your reputation")!=std::string::npos,
                    "Player/reply prefix, queue order or custom Unicode response differs");
            desktop.draw();
            auto surface=std::unique_ptr<SDL_Surface,decltype(&SDL_DestroySurface)>(SDL_RenderReadPixels(renderer.get(),nullptr),SDL_DestroySurface);check(bool(surface));
            if (scenario=="default" || scenario=="custom") check(SDL_SaveBMP(surface.get(),path(fs::temp_directory_path()/("hacker-elite-contact-"+scenario+".bmp")).c_str()));
            if (scenario=="removed") {
                auto &world=*session.state();
                const auto other=world.missionBoard->offers[0];
                const auto missions=world.missions;
                const auto balance=world.account.balance;
                constexpr auto maxOfferAge = 30 * 86400;
                world.missionBoard->offers[1].date = world.date - maxOfferAge - 1;
                auto &schedule=*world.worldSchedule;
                std::erase_if(schedule.events,[](const auto &event) {return event.kind==WorldEventKind::OfferExpiry;});
                for (const auto &event:schedule.events)
                    require(event.date>=world.date,"Unexpected due event in expiry fixture");
                schedule.insert(WorldEventKind::OfferExpiry,world.date-1);
                world.worldNextUpdate=world.date-1;
                world.speed=1;
                auto update=session.prepareWorldUpdate();
                session.commitSecurity(update);
                world.speed=0;
                require(session.missionContactId()==2 && world.missionBoard->offers.size()==1 &&
                            world.missionBoard->offers[0]==other && world.missions==missions && world.account.balance==balance,
                        "Scheduled expiry changed another offer, assignment or balance");
                const auto removed = record();
                click("contact_question 0");
                flush();
                require(transcript().find("not available anymore") != std::string::npos && record() == removed,
                        "Removed offer changed RNG or omitted unavailable response");
                click("contact_question 6");
                flush();
                require(session.missionContactId() == 2 && record() == removed, "Agreement admitted an expired offer");
                click("contact_question 7");
                require(!session.missionContactId() && desktop.buttons().get("bbs_date") && record() == removed,
                        "Removed-offer refusal affected another mission");
                require(files(home) == disk, "Expiry or refusal saved the world");
                continue;
            }
            click("contact_question 4");require(session.state()->missionBoard->offers[0].mission.paymentStatus==1,"Half-upfront UI choice failed");
            if (scenario=="notification-error") {
                const auto old=button("contact_question 6");const auto staged=record();desktop.buttons().add("hud_mission 1",{0,0,1,1});
                click("contact_question 6");require(desktop.messages().visible() && record()==staged && desktop.buttons().contains(old),"Failed notification preflight paid or lost Contact");
                desktop.buttons().remove("hud_mission 1");click("msgbox_close");
            }
            click("contact_question 6");
            require(!session.missionContactId() && desktop.buttons().get("bbs_date") && desktop.buttons().get("hud_mission 1") &&
                        session.state()->missionBoard->offers.size()==1 && session.state()->missions.back().id==2 &&
                        session.state()->account.balance==(scenario=="custom" ? 3017 : 3055),"Agreement lost identity, board/HUD or upfront payment");
            const auto agreed=record();click("bbs_accept");require(record()==agreed,"Return board retained a stale selected offer");
            require(files(home)==disk,"Contact implicitly saved the world");
        }
        if (scenario=="default" || scenario=="custom") {
            auto disconnect=session.prepareConnection({"127.0.0.1"},false,*shared->content);session.commitConnection(disconnect);
            session.save(*shared->sessions,*shared->content);write(root/(scenario+".expected"),encodeSessionRecord(*session.state(),*shared->content));
        }
    }
}
}
int main(int argc,char **argv) {
    try {require(argc==5 || argc==6,"Expected root, ICU, base, font and optional resume");run(argv[1],argv[2],argv[3],argv[4],argc==6 ? argv[5] : "");
        std::cout<<"Contact choices, transcript, reveal, preflight and retirement passed\n";return 0;}
    catch (const std::exception &error) {std::cerr<<error.what()<<'\n';return 1;}
}
