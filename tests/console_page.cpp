// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/console_page.h"
#include "app/desktop.h"
#include "financial_world_fixture.h"
#include "game/player_financial.h"
#include "game/session_creation.h"
#include "game/session_mail.h"
#include "game/session_record.h"
#include "game/access_codes.h"
#include "game/computer_activity.h"
#include "game/plot.h"
#include "game/company_world.h"
#include "game/file_copier_task.h"
#include "i18n/utf8.h"
#include "profiles/onboarding_identity.h"
#include <SDL3/SDL_main.h>
#include <algorithm>
#include <array>
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>
#include <ranges>

namespace {
using namespace HackerElite;
namespace fs=std::filesystem;
using Json=nlohmann::json;
std::string phase;
void require(bool value,std::string_view reason) { if(!value)throw std::runtime_error(phase+": "+std::string(reason)); }
double faithDrawFraction(SessionRandom &random) {
    return double(random.draw(0, INT32_MAX)) / 0x1p31;
}
struct FixtureOptions {
    bool custom=false, proxy=false, sparse=false, bad=false, test=false, programs=false;
    std::string_view extraPack{};
    bool financial = false;
    bool faithAtReset = false;
};
struct Fixture {
    std::unique_ptr<CatalogLoginData> shared;
    GameSession game;
    fs::path home;
    std::uint32_t now=0;
    Fixture(const fs::path &root,const fs::path &data,const fs::path &base,const fs::path &font,
            std::string name,FixtureOptions options={}) :home(root/name) {
        fs::create_directory(home);
        std::vector<std::string> args{"test","--login","macos",(root/"ui").string(),data.string(),base.string(),"--profiles",home.string(),"--fallback",font.string()};
        if (name == "desktop-test") args.insert(args.end(), {"--pack", (root / "terminal").string(), "--dev-pack", base.string()});
        if(options.custom||options.bad)args.insert(args.end(),{"--pack",(root/(options.bad?"bad-console":"selected")).string()});
        if (!options.extraPack.empty()) args.insert(args.end(), {"--pack", (root / options.extraPack).string()});
        std::vector<char*> argv;for(auto &a:args)argv.push_back(a.data());
        shared=loadCatalogLogin(argv.size(),argv.data(),1);
        OnboardingProfile profile{{"Agent","console-owner"},{3,true},OnboardingProfile::Stage::GatewaySelected,captureOnboardingIdentity(*shared->content)};
        require(shared->onboarding->create(profile).succeeded()&&shared->onboarding->complete(profile).succeeded(),"Cannot create console profile");
        profile.stage=OnboardingProfile::Stage::GatewayConnected;
        auto make=[&](ScriptCancellation) {
            auto state=createSession(*shared->content,profile,{594,315,std::vector<std::uint8_t>(594*315*4,255)},SessionRandom(12345));
            if (options.financial) Test::addFinancialWorld(state);
            else Test::addCompanyWorld(state);
            auto &target=state.companyWorld->computers[1];
            if (!options.financial) target.security={2,15,0,{{1,1,options.proxy,false},{2,1,false,false}}};
            target.revelationVersion=0.0f;
            if(options.test) {
                constexpr auto address="128.185.0.4";
                auto test=target;test.address=address;test.name="Uplink Test Machine";test.security={0,30,1,{{4,1,true,false}}};
                test.records=Test::accountRecords({{"admin","rosebud",1}});
                state.companyWorld->computers.push_back(std::move(test));
                auto host=std::ranges::find(state.hosts,address,&SessionHost::address);
                if(host==state.hosts.end()) {auto value=*state.findHost(Test::companyInternal);value.address=address;state.hosts.push_back(std::move(value));}
                else host->files=FileBank(20);
                if(!state.initializedWorld)state.initializedWorld.emplace();
                state.initializedWorld->roles.emplace(InitializedComputerRole::UplinkTest,address);
                if(std::ranges::find(state.links,address)==state.links.end())state.links.push_back(address);
            }
            state.news.emplace();state.links.push_back(Test::companyInternal);
            state.codes.push_back({Test::companyInternal,userIdAccessCode("admin","ordinary-private-key")});
            state.worldSchedule.emplace();state.worldSchedule->missionDueEnabled=false;
            for(const auto kind:{WorldEventKind::SecurityReset,WorldEventKind::MissionGeneration,WorldEventKind::OfferExpiry,WorldEventKind::LoanInterest})
                state.worldSchedule->insert(kind,state.date+(kind==WorldEventKind::SecurityReset?100000:10000000));
            state.loanInterestNext=state.date+10000000;
            if(options.sparse) {
                target.logs=AccessLogBank::restore({{{},AccessLog{state.date,"retained","PLAYER",2,0,{}}}});
                auto &bank=*std::ranges::find(state.hosts,Test::companyInternal,&SessionHost::address)->files;
                const auto first=bank.entries()[0]->id;require(bank.insert({"Zoë's {file}%s",1,2}).has_value()&&bank.erase(first),"Cannot prepare sparse files");
            }
            if (options.programs) {
                state.setCampaignProgramVersion("revelation", 0.2f);
                auto &bank = *std::ranges::find(state.hosts, Test::companyInternal, &SessionHost::address)->files;
                for (const auto name : {"Calibration Probe", "Broken Sensor"})
                    require(bank.insert({name, 2, 2, 0, 0, 1.25f}).has_value(), "Cannot add a fixture program");
                require(bank.insert({"Faith", 2, 2, 0, 0, 0.5f}).has_value(), "Cannot add the cleanup fixture program");
                require(bank.insert({"RevelationTracer", 2, 2}).has_value(), "Cannot add the tracer fixture program");
                require(bank.insert({"Revelation", 2, 2, 0, 0, 0.5f}).has_value(), "Cannot add the infection fixture program");
            }
            if (options.financial) return preparePlayerFinancial(*shared->content, state, true);
            return state;
        };
        auto captured=make({});shared->sessions->save(captured,*shared->content);
        auto opening=prepareSession(*shared->sessions,*shared->content,profile,{}, {},nullptr,shared->resources->reader());
        game.publish(opening,*shared->content);game.state()->bootComplete=true;game.state()->speed=0;
    }
    const FileBank &files()const {return *game.state()->findHost(Test::companyInternal)->files;}
    void connect() {
        constexpr auto target = Test::companyInternal;
        auto route = game.prepareConnection({"127.0.0.1", target}, true, *shared->content);
        require(route.connected(), "The fixture computer was unavailable to the Console");
        game.commitConnection(route);
        const auto accounts = game.state()->findComputer(target)->accounts();
        const auto admin = std::ranges::find(accounts, "admin", &SessionComputerAccount::name);
        require(admin != accounts.end(), "The fixture computer lost its administrator");
        auto login = game.prepareAuthentication(admin->name, admin->password);
        require(login.has_value(), "The fixture administrator could not open the Console");
        game.commitAuthentication(*login);
    }
};
struct CopierView final : FileCopierPresentation {
    struct Commit final : FileToolPresentationCommit { void publish() noexcept override {} };
    bool active() const noexcept override { return true; }
    std::unique_ptr<FileToolPresentationCommit> prepare(const FileCopierChange &) override {
        return std::make_unique<Commit>();
    }
};
void waitForCopier(Fixture &fixture, TaskHandle copier, FileCopierPhase expected) {
    for (unsigned ticks = 0;; ++ticks) {
        const auto *work = fixture.game.fileCopier(copier);
        require(work, "Program transfer lost its File Copier task");
        if (work->phase == expected) return;
        require(ticks < 512, "File Copier did not reach the expected phase");
        fixture.now += 100;
        fixture.game.updateTasks([&] { return fixture.now; });
    }
}
struct Page {
    Fixture &f;
    SDL_Renderer &renderer;
    ButtonManager buttons;
    MessageBox messages;
    std::unique_ptr<ConsolePage> view;
    Page(Fixture &fixture,SDL_Renderer &r):f(fixture),renderer(r),messages(f.shared->data,buttons,f.shared->assets->fonts,f.shared->content->catalogs(),"en",1024,768) {
        f.connect();view=std::make_unique<ConsolePage>(r,*f.shared,buttons,messages,f.game,f.now);view->start();drain();
    }
    void update(unsigned delta=201) {
        view->update(f.now+=delta);
        if(auto error=view->takeError())throw std::runtime_error(*error);
    }
    void drain() { for(unsigned i=0;view->animating();++i){require(i<10000,"Console queue did not drain");update();} }
    std::vector<std::string> rows()const {
        std::vector<std::string> result;
        for(unsigned i=0;i<21;++i) {const auto value=buttons.get("console_text "+std::to_string(i))->caption;if(!value.empty()&&value!=" ")result.push_back(value);}
        return result;
    }
    void post(std::string text,bool raw=false) {
        auto field=buttons.get("console_typehere");field->caption=raw?text:field->caption+text;
        SDL_Event event{};event.type=SDL_EVENT_KEY_DOWN;event.key.windowID=SDL_GetWindowID(SDL_GetRenderWindow(&renderer));event.key.key=SDLK_RETURN;
        require(view->event(event,++f.now),"Console Return was not consumed");
    }
    void command(std::string text) {post(std::move(text));drain();}
    void suffix(const std::vector<std::string> &expected)const {
        const auto actual=rows();require(actual.size()>=expected.size()&&std::equal(expected.rbegin(),expected.rend(),actual.rbegin()),"Console rows differ from native fixture");
    }
};
void pageChecks(SDL_Renderer &renderer,const fs::path &root,const fs::path &data,const fs::path &base,const fs::path &font,const Json &native) {
    {
    phase="parser/listing";Fixture f(root,data,base,font,"parser",{.sparse=true});Page page(f,renderer);
    page.suffix({"Console session started","User 'admin' logged on"});
    page.command("irrelevantHELPdir");page.suffix(native.at("help").get<std::vector<std::string>>());
    page.command("worddir");page.suffix(native.at("root").get<std::vector<std::string>>());
    page.command("x cd usr");require(page.buttons.get("console_typehere")->caption=="/:>","CD incorrectly trimmed the substring offset");
    page.suffix({"Unrecognised directory"});
    page.command("CD SYS");page.command("dir");page.suffix(native.at("sys").get<std::vector<std::string>>());
    page.command("cd ..");page.post("cd usr");page.post("dir");page.drain();page.suffix({"usr:>dir","Directory listing for USR:","Zoë's {file}%s    2Gq"});
    page.command("literal without marker");page.post("literal without marker",true);page.drain();page.suffix({"literal without marker","Unrecognised text"});
    phase="UTF-8/reveal";page.post("dir");bool sawUnicode=false;
    while(page.view->animating()) {
        page.update(1);
        for(const auto &row:page.rows())require(validUtf8(row),"Caption exposed partial UTF-8");
        sawUnicode=sawUnicode||page.rows().back().starts_with("Zoë");
    }
    require(sawUnicode,"UTF-8 file caption did not reveal");
    require(SDL_SetRenderClipRect(&renderer,nullptr)&&SDL_SetRenderDrawColor(&renderer,0,0,0,255)&&SDL_RenderClear(&renderer),"Cannot clear console pixel frame");
    page.view->draw();
    std::unique_ptr<SDL_Surface,decltype(&SDL_DestroySurface)> pixels(SDL_RenderReadPixels(&renderer,nullptr),SDL_DestroySurface);
    require(bool(pixels),"Console pixel read failed");
    unsigned textPixels=0;const auto color=f.shared->assets->theme.color("DefaultText").rgb();
    for(int y=50;y<365;++y)for(int x=22;x<412;++x) {
        Uint8 r,g,b,a;require(SDL_ReadSurfacePixel(pixels.get(),x,y,&r,&g,&b,&a),"Pixel read failed");
        if(r==color.r&&g==color.g&&b==color.b)++textPixels;
    }
    require(textPixels>0,"Console output did not draw DefaultText pixels");
    phase="sparse deletion";page.command("delete");require(f.files().formatted()&&std::ranges::none_of(f.files().entries(),[](const auto &v){return v.has_value();}),"USR callback did not format sparse bank");
    const auto shown=page.rows();require(std::ranges::find(shown,"Deleting Zoë's {file}%s...")==shown.end(),"USR display loop used extent instead of native populated bound");
    phase="LOG callback";const auto oldLogs=*f.game.state()->findComputer(Test::companyInternal)->logs;
    page.command("cd log");page.command("dir");page.command("delete");
    const auto &newLogs=f.game.state()->findComputer(Test::companyInternal)->logs->entries();
    require(newLogs.size()==oldLogs.entries().size(),"Console LOG changed sparse extent");
    for(std::size_t i=0;i<newLogs.size();++i) {
        require(newLogs[i].original==oldLogs.entries()[i].original,"Console LOG destroyed original evidence");
        if(oldLogs.entries()[i].visible)require(newLogs[i].visible==AccessLog{f.game.state()->date,"Unknown"," ",-1,0,{}},"Console LOG did not publish native sentinel");
        else require(!newLogs[i].visible,"Console LOG filled a visible hole");
    }
    page.command("run missing");page.suffix({"Invalid directory"});
    page.buttons.highlight(page.buttons.get("console_typehere"));
    SDL_Event composition{};composition.type=SDL_EVENT_TEXT_EDITING;composition.edit.windowID=SDL_GetWindowID(SDL_GetRenderWindow(&renderer));composition.edit.text="ime";
    require(page.view->event(composition,++f.now),"Console did not retain composition input");
    const auto prompt=page.buttons.get("console_typehere")->caption;
    SDL_Event enter{};enter.type=SDL_EVENT_KEY_DOWN;enter.key.windowID=composition.edit.windowID;enter.key.key=SDLK_RETURN;
    require(page.view->event(enter,++f.now)&&!page.view->animating()&&page.buttons.get("console_typehere")->caption==prompt,
        "Console Return bypassed active IME composition");
    composition.edit.text="";page.view->event(composition,++f.now);
    page.command("exit");require(page.view->takeRequest()==ConsoleNavigation::Menu,"Exit did not request the menu");

    }
    {
    phase="strict SYS delay";Fixture timed(root,data,base,font,"timed");Page clock(timed,renderer);clock.command("cd sys");clock.post("delete");
    while(clock.rows().back()!="Deleting boot.sys...")clock.update(1);
    clock.update(1);const auto deadline=timed.now+5000;
    clock.view->update(deadline);require(clock.rows().back()=="Deleting boot.sys...","Delay fired at equal deadline");
    clock.view->update(deadline+1);timed.now=deadline+1;clock.update(200);require(clock.rows().back()=="Deleting kernel.sys...","Kernel delay/reveal order changed");
    clock.drain();require(!timed.files().formatted(),"SYS deletion formatted a populated bank");
    clock.post("shutdown");while(timed.game.state()->findComputer(Test::companyInternal)->running)clock.update(1);
    require(clock.rows().back()!="Shutting down system...","Shutdown state waited for display messages");
    clock.drain();require(clock.view->takeRequest()==ConsoleNavigation::Disconnect,"Failed boot did not request disconnect");

    }
    {
    phase = "rejected shutdown";
    Fixture rejected(root, data, base, font, "rejected");
    Page console(rejected, renderer);
    console.command("cd sys");
    console.command("delete");
    console.post("shutdown");
    console.update();
    console.update();
    const auto before = *rejected.game.state();
    const auto pack = root / "terminal";
    fs::copy_file(pack / "replacement.json", pack / "manifest.json", fs::copy_options::overwrite_existing);
    const auto replacement = ContentSet::load({base, pack}, &rejected.shared->data);
    fs::copy_file(pack / "original.json", pack / "manifest.json", fs::copy_options::overwrite_existing);
    console.view->reload(replacement, rejected.now);
    console.view->update(++rejected.now);
    require(console.view->takeError().value_or("").find("rejected shutdown") != std::string::npos &&
                rejected.game.state()->sameWorld(before) && !console.view->animating(),
            "Failed view published a staged shutdown or retained the command");
    console.view.reset();
    }
    {
    phase="cancellation";Fixture cancel(root,data,base,font,"cancel");Page abandoned(cancel,renderer);abandoned.command("cd usr");abandoned.post("delete");
    while(abandoned.rows().back()!="Deleting all files in USR...")abandoned.update(1);
    const auto files=cancel.files();abandoned.view.reset();require(!abandoned.buttons.get("console_typehere")&&cancel.files()==files,"Closing console published pending deletion");
    }
    {
    phase="stale authority";Fixture stale(root,data,base,font,"stale");Page retired(stale,renderer);retired.command("cd usr");retired.post("delete");
    while(retired.rows().back()!="Deleting all files in USR...")retired.update(1);
    const auto before=stale.files();auto login=stale.game.prepareAuthentication("admin","ordinary-private-key");
    require(bool(login),"Cannot replace console grant");stale.game.commitAuthentication(*login);
    retired.view->update(stale.now+100000);require(stale.files()==before&&!retired.view->animating(),"Stale console authority published queued format");
    }
    {
    phase="Proxy refusal";Fixture proxy(root,data,base,font,"proxy",{.proxy=true});Page denied(proxy,renderer);denied.command("cd sys");denied.command("delete");denied.suffix({"Denied access by Proxy Server"});
    denied.post("shutdown");for(unsigned i=0;i<20&&!denied.messages.visible();++i)denied.update();
    denied.messages.update(proxy.now+5000);
    require(denied.messages.visible()&&denied.messages.text()=="Denied access by Proxy Server"&&proxy.game.state()->findComputer(Test::companyInternal)->running,"Shutdown Proxy refusal lost modal or changed running state");
    }
}
void programChecks(SDL_Renderer &renderer, const fs::path &root, const fs::path &data,
                   const fs::path &base, const fs::path &font) {
    phase = "console program";
    const auto queueProgram = [](Page &page) {
        page.post("RUN CALIBRATION PROBE");
        for (unsigned steps = 0; page.rows().back() != "Program started."; ++steps) {
            require(steps < 2000, "Program launch captions did not finish");
            page.update(1);
        }
        page.update(1);
        return page.f.now + 1000;
    };
    {
        Fixture f(root, data, base, font, "program", {.custom = true, .programs = true});
        Page page(f, renderer);
        page.command("cd usr");
        page.command("run absent");
        page.suffix({"Program file not found."});
        page.command("run fixture data");
        page.suffix({"This file is not executable."});

        auto &state = *f.game.state();
        const auto before = state;
        const auto deadline = queueProgram(page);
        page.suffix({"Launching Calibration Probe.", "Program started."});
        const auto field = page.buttons.get("console_typehere");
        field->caption += "unfinished";
        page.view->reload(*f.shared->content, f.now + 500);
        require(!page.buttons.contains(field) && page.buttons.get("console_typehere")->caption == "usr:>unfinished" &&
                    state.sameWorld(before), "Reload consumed input or executed the scheduled program");
        page.buttons.get("console_typehere")->caption = "usr:>";
        page.view->update(deadline);
        require(state.sameWorld(before), "Program changed the world before its strict deadline");
        f.now = deadline;
        page.update(1);
        SessionRandom random(before.randomSeed);
        const auto kind = random.draw(100, 999);
        require(state.randomSeed == random.state() && state.news->size() == 1 && state.news->front().type == kind &&
                    state.worldSchedule->pendingPlots == std::vector{PlotSceneEvent{state.date + 10, before.worldSchedule->nextSequence, 8, 1}},
                "Delayed program lost its news, RNG or queued scene");
        page.view->reload(*f.shared->content, f.now);
        page.drain();
        require(state.news->size() == 1 && state.randomSeed == random.state() && state.worldSchedule->pendingPlots.size() == 1,
                "Reload replayed the scheduled program");

        const auto accepted = state;
        bool rejected = false;
        try { page.command("run broken sensor"); }
        catch (const std::runtime_error &) { rejected = true; }
        require(rejected && state.sameWorld(accepted), "Failed program published staged effects");
        f.game.save(*f.shared->sessions, *f.shared->content);
        const auto saved = f.shared->sessions->load(state.profile, *f.shared->content);
        require(saved && saved->state.sameWorld(state), "Saved program news or scene changed on reopen");
    }

    Fixture cancelled(root, data, base, font, "program-cancelled", {.custom = true, .programs = true});
    Page abandoned(cancelled, renderer);
    abandoned.command("cd usr");
    (void)queueProgram(abandoned);
    auto &bank = *std::ranges::find(cancelled.game.state()->hosts, Test::companyInternal, &SessionHost::address)->files;
    const auto *pending = findConsoleFile(bank, "calibration probe");
    require(pending, "Cannot find the queued fixture program");
    const auto file = *pending;
    require(bank.erase(file.id), "Cannot remove the queued program");
    const auto missing = *cancelled.game.state();
    abandoned.drain();
    require(cancelled.game.state()->sameWorld(missing), "Removed program executed after the delay");
    require(bank.insert(file.data).has_value(), "Cannot restore the fixture program");
    (void)queueProgram(abandoned);
    const auto beforeClose = *cancelled.game.state();
    abandoned.view.reset();
    require(cancelled.game.state()->sameWorld(beforeClose) && cancelled.game.state()->news->empty(),
            "Closing the console published an unexecuted program");
}
void cleanupChecks(SDL_Renderer &renderer, const fs::path &root, const fs::path &data,
                   const fs::path &base, const fs::path &font) {
    phase = "console cleanup";
    constexpr auto target = Test::companyInternal;
    constexpr std::uint32_t roll68 = 94, roll69 = 171, roll33 = 60, roll34 = 124, roll99 = 90;
    const auto stage = [target](SessionState &state, std::optional<float> version, std::uint32_t seed) {
        auto &computers = state.companyWorld->computers;
        auto &computer = *std::ranges::find(computers, target, &SessionComputer::address);
        computer.revelationVersion = version;
        computer.revelationDate = version > 0.0f ? std::optional{state.date - 7} : std::nullopt;
        state.plotInfections = version > 0.0f ? std::vector<std::string>{target} : std::vector<std::string>{};
        state.plotInfectionAttempts = 9;
        state.randomSeed = seed;
    };
    constexpr ConsoleRequest launch{.action = ConsoleAction::Run, .directory = ConsoleDirectory::User, .program = "faith"};
    {
        Fixture f(root, data, base, font, "cleanup", {.programs = true});
        Page page(f, renderer);
        page.command("cd usr");
        auto &state = *f.game.state();
        const auto check = [&](std::optional<float> version, std::optional<std::uint32_t> seed, bool cleaned,
                               bool knownList = true) {
            stage(state, version, seed.value_or(210));
            if (!knownList) state.plotInfections.reset();
            auto expected = state;
            if (seed) {
                SessionRandom random(*seed);
                (void)random.draw(0, INT32_MAX);
                expected.randomSeed = random.state();
            }
            if (cleaned) {
                auto &computer = *std::ranges::find(expected.companyWorld->computers, target, &SessionComputer::address);
                computer.revelationVersion = 0.0f;
                if (expected.plotInfections) expected.plotInfections->clear();
            }
            page.command("RUN FAITH");
            if (!version) {
                page.suffix({"Launching Faith.", "Program started."});
            } else if (cleaned || *version == 0.0f) {
                page.suffix({"Program started.", "Cleanup succeeded.", "This computer is clear of Revelation."});
            } else {
                page.suffix({"Program started.", "Cleanup failed.", "Revelation remains active."});
            }
            require(state.sameWorld(expected), "Cleanup changed the wrong fields, membership or RNG");
        };
        check(0.5f, {}, true);
        check(1.125f, roll68, true);
        check(1.125f, roll69, false);
        check(3.0f, roll33, true);
        check(3.0f, roll34, false);
        check(0.0f, roll99, false);
        check({}, {}, false, false);
        check(0.25f, {}, true, false);
    }
    for (const std::string_view name : {"cleanup-notice", "cleanup-encoded", "cleanup-error"}) {
        Fixture f(root, data, base, font, std::string(name), {.programs = true, .extraPack = name});
        auto &state = *f.game.state();
        state.progress = SessionProgress{};
        if (name == "cleanup-encoded") state.winningCodeMask = 0x78563412u;
        state.campaignState.set(baseCampaignOwner, campaignFactionKey, 1);
        const auto originalMissions = state.missions;
        state.worldSchedule->insertPlotScene(state.date - 1, {8, 1});
        state.worldNextUpdate = state.date - 1;
        auto armed = f.game.prepareWorldUpdate();
        f.game.commitSecurity(armed);
        require(state.plotRecoveryGate == true && state.missions.back().specialMission == 23,
                "The scene did not arm and assign the cleanup objective");
        f.connect();
        stage(state, 1.125f, roll68);
        const auto before = state;
        if (name.ends_with("error")) {
            bool rejected = false;
            try { (void)f.game.prepareConsole(launch); }
            catch (const ScriptError &) { rejected = true; }
            require(rejected && state.sameWorld(before), "Late recovery error published cleanup, news or RNG");
            continue;
        }
        auto change = f.game.prepareConsole(launch);
        require(state.sameWorld(before), "Cleanup published before commit");
        f.game.commitConsole(change);
        SessionRandom expected(before.randomSeed);
        expected.draw(0, INT32_MAX);
        const auto newsType = expected.draw(100, 999);
        const auto *computer = state.findComputer(target);
        const auto due = std::ranges::find(state.worldSchedule->events, WorldEventKind::PlotScene, &WorldEvent::kind);
        require(state.randomSeed == expected.state() && state.news->size() == 1 && state.news->front().type == newsType &&
                    due != state.worldSchedule->events.end() && due->date == state.date + 7 &&
                    due->plot == PlotScene{8, 2} && due->sequence == before.worldSchedule->nextSequence &&
                    computer->running && computer->revelationVersion == 0.0f &&
                    computer->revelationDate == before.findComputer(target)->revelationDate &&
                    state.plotInfections->empty() && state.plotInfectionAttempts == 9,
                "Selected cleanup callback lost its phase, RNG, world or schedule effects");
        require(state.account.balance == before.account.balance + 175 && state.missions == originalMissions &&
                    state.progress->legacySpecialMask() == (1 << 23) &&
                    state.mail->uplinkScore == before.mail->uplinkScore + 3 &&
                    state.mail->neuromancerScore == before.mail->neuromancerScore + 3,
                "Cleanup lost or repeated the assigned objective reward");
        const auto code = name == "cleanup-encoded" ? "EHGEBKDBBCDGAHAE" : "FIELD-7";
        require(state.plotVictory && state.plotVictory->code == code,
                std::string(name) + " expected " + code + ", got " +
                    (state.plotVictory ? state.plotVictory->code.value_or("(absent)") : "(no victory)"));
        require(state.connected && !state.obituary &&
                    formatSessionText(*f.shared->content, "en", state.plotVictory->description) == "All field stations are clean." &&
                    std::ranges::count(state.messages, "Field Office", &SessionMessage::sender) ==
                        std::ranges::count(before.messages, "Field Office", &SessionMessage::sender) + 1 &&
                    formatSessionText(*f.shared->content, "en", state.messages.back().body) == "Clearance code FIELD-7",
                "Cleanup did not retain the victory or its message in a live session");
        const auto dueDate = due->date;
        f.game.save(*f.shared->sessions, *f.shared->content);
        const auto saved = f.shared->sessions->load(state.profile, *f.shared->content);
        require(saved && saved->state.sameWorld(state), "Cleaned computer or victory changed on reopen");
        auto opening = prepareSession(*f.shared->sessions, *f.shared->content, state.profile, {}, {}, nullptr,
                                      f.shared->resources->reader());
        f.game.publish(opening, *f.shared->content);
        auto &restored = *f.game.state();
        restored.bootComplete = true;
        restored.date = dueDate + 1;
        restored.worldNextUpdate = dueDate;
        auto followUp = f.game.prepareWorldUpdate();
        f.game.commitSecurity(followUp);
        require(restored.plotVictory == saved->state.plotVictory && !restored.obituary &&
                    restored.plotPhase == PlotScene{8, 2} &&
                    formatSessionText(*f.shared->content, "en", restored.messages.back().subject) == "Routine monitoring resumed",
                "The reopened victory did not continue to its scheduled scene");
    }
}
void missingCounterAttack(Fixture &fixture) {
    auto &game = fixture.game;
    const auto &content = *fixture.shared->content;
    const auto &storage = *fixture.shared->sessions;
    auto staged = *game.state();
    staged.progress.emplace();
    staged.setCampaignProgramVersion("revelation", 1.0f);
    staged.setCampaignProgramVersion("faith", 2.0f);
    staged.campaignState.set(baseCampaignOwner, campaignFactionKey, 1);
    staged.speed = 3;
    staged.companyWorld->companies.push_back({"Arunmor", "internal@Arunmor.net", {}, 2});
    require(std::ranges::none_of(staged.companyWorld->computers, [](const auto &computer) {
                return computer.name == "Arunmor File Server";
            }), "The missing CounterAttack fixture already has a delivery server");

    const auto retained = staged.missions;
    for (const auto objective : {1u, 2u, 3u, 6u, 7u, 8u, 8u}) {
        SessionMission mission;
        mission.id = staged.missionBoard->nextMissionId++;
        mission.specialMission = objective;
        mission.employer = retained.front().employer;
        mission.description = retained.front().description;
        mission.details = retained.front().details;
        mission.contact = "internal@Arunmor.net";
        mission.details.arguments["contact"] = mission.contact;
        mission.payment = objective * 1000;
        staged.missions.push_back(std::move(mission));
    }
    const auto duplicate = staged.missions.back();
    const auto deadline = staged.date;
    for (auto &event : staged.worldSchedule->events) {
        event.date = deadline + 86400;
        if (event.kind == WorldEventKind::LoanInterest)
            staged.loanInterestNext = event.date;
    }
    std::ranges::sort(staged.worldSchedule->events, {}, &WorldEvent::sequence);
    staged.worldSchedule->insertPlotScene(deadline, {5, 2});
    staged.worldSchedule->insertPlotScene(deadline + 1, {5, 2});
    const auto reopen = [&] {
        auto opening = prepareSession(storage, content, staged.profile, {}, {}, nullptr, fixture.shared->resources->reader());
        game.publish(opening, content);
    };
    storage.save(staged, content);
    reopen();
    const auto initial = *game.state();
    const auto dispatch = [&](std::uint32_t date) {
        auto &state = *game.state();
        state.date = date;
        state.worldNextUpdate = date - 1;
        auto change = game.prepareWorldUpdate();
        game.commitSecurity(change);
    };
    dispatch(deadline);
    require(game.state()->worldSchedule == initial.worldSchedule && game.state()->missions == initial.missions &&
                game.state()->messages == initial.messages,
            "The missing-server launch ran at deadline equality");
    auto expectedQueue = *initial.worldSchedule;
    auto expectedMissions = retained;
    expectedMissions.push_back(duplicate);
    for (const auto date : {deadline + 1, deadline + 2}) {
        const auto before = game.state()->messages;
        (void)expectedQueue.detachDue(date);
        dispatch(date);
        const auto &after = *game.state();
        require(after.plotPhase == PlotScene{5, 2} && after.missions == expectedMissions &&
                    after.worldSchedule == expectedQueue && after.speed == initial.speed && after.randomSeed == initial.randomSeed,
                "The missing-server launch changed the wrong assignments, phase, clock, RNG or deadlines");
        require(after.hosts == initial.hosts && after.companyWorld == initial.companyWorld && after.links == initial.links &&
                    after.codes == initial.codes && after.news == initial.news && after.plotInfections == initial.plotInfections &&
                    after.plotRecoveryGate == initial.plotRecoveryGate && after.missionBoard == initial.missionBoard &&
                    after.progress == initial.progress && after.account == initial.account &&
                    after.mail->uplinkScore == initial.mail->uplinkScore && after.mail->neuromancerScore == initial.mail->neuromancerScore,
                "The missing-server launch changed delivery, infection, ratings or settlement state");
        require(after.messages.size() == before.size() + 2 &&
                    std::equal(before.begin(), before.end(), after.messages.begin()),
                "The missing-server launch did not append exactly two notices");
        for (const auto &notice : std::span(after.messages).last(2))
            require(notice.subject.key == "hacker-elite:plot.inquiry.unavailable" && notice.date == date,
                    "A compatibility notice lost its subject or dispatch time");
        game.save(storage, content);
        const auto saved = *game.state();
        reopen();
        require(game.state()->sameWorld(saved), "The missing-server launch changed on reload");
        expectedMissions = retained;
    }
}

void transferCounterAttackFaith(Fixture &fixture, const SessionMission &mission, const FileData &faith) {
    auto &game = fixture.game;
    const auto &content = *fixture.shared->content;
    auto &state = *game.state();
    constexpr auto address = Test::companyInternal;
    require(mission.links.size() == 1 && mission.codes.size() == 1, "CounterAttack needs one delivery site and login");
    const auto &deliveryAddress = mission.links.front();
    const auto *server = state.findHost(deliveryAddress);
    require(server && server->files, "CounterAttack needs a saved delivery bank");
    const auto *program = server->files->atMemory(3);
    const auto access = parseAccessCode(mission.codes.front().value);
    require(program && program->data == faith && access &&
                std::ranges::find(state.codes, mission.codes.front()) != state.codes.end(),
            "CounterAttack did not deliver its saved Faith version and login grant");
    const auto sourceId = program->id;
    auto fileServer = game.prepareConnection({"127.0.0.1", deliveryAddress}, true, content);
    require(fileServer.connected(), "The mission's File Server did not accept the connection");
    game.commitConnection(fileServer);
    auto login = game.prepareAuthentication(access->key, access->code);
    require(login.has_value(), "The mission's saved login did not authenticate");
    game.commitAuthentication(*login);
    require(game.permitsRemote(RemoteOperation::ListFiles), "The mission's login did not open its file bank");

    GatewayDefinitions definitions;
    definitions.load(*fixture.shared->resources);
    const auto copier = game.runInstalledSoftware("File_Copier", 1, content, "en", &definitions);
    require(copier.has_value(), "Could not launch File Copier for the Faith transfer");
    auto view = std::make_shared<CopierView>();
    game.attachFileCopier(*copier, view);
    game.tasks()->select(*copier);
    auto download = game.prepareRemoteFileTarget(FileSelection{sourceId, 3, FileTargetPosition{15, 140}});
    game.commitFileTarget(download);
    waitForCopier(fixture, *copier, FileCopierPhase::Destination);
    const auto gatewaySlot = state.gateway.files.findPlacement(faith);
    require(gatewaySlot.has_value(), "The gateway could not fit the delivered Faith");
    auto store = game.prepareGatewayFileTarget({{}, *gatewaySlot});
    game.commitFileTarget(store);
    const auto *downloaded = state.gateway.files.atMemory(*gatewaySlot);
    require(downloaded && downloaded->data == faith && state.findHost(deliveryAddress)->files->find(sourceId),
            "Downloading Faith changed the program or removed the File Server copy");
    const auto downloadedId = downloaded->id;
    waitForCopier(fixture, *copier, FileCopierPhase::Source);

    fixture.connect();
    game.tasks()->select(*copier);
    auto upload = game.prepareGatewayFileTarget({downloadedId, *gatewaySlot});
    game.commitFileTarget(upload);
    waitForCopier(fixture, *copier, FileCopierPhase::Destination);
    const auto *targetBank = &*state.findHost(address)->files;
    const auto remoteSlot = targetBank->findPlacement(faith);
    require(remoteSlot.has_value(), "The infected target could not fit the delivered Faith");
    auto install = game.prepareRemoteFileTarget(FileSelection{{}, *remoteSlot});
    game.commitFileTarget(install);
    const auto *installed = state.findHost(address)->files->atMemory(*remoteSlot);
    require(installed && installed->data == faith && state.gateway.files.find(downloadedId),
            "Uploading Faith lost the downloaded program or its version");
}

void outbreakDeadlineChecks(SDL_Renderer &renderer, const fs::path &root, const fs::path &data,
                            const fs::path &base, const fs::path &font) {
    {
        phase = "CounterAttack with no delivery server";
        Fixture missing(root, data, base, font, "counterattack-missing-server");
        missingCounterAttack(missing);
    }
    phase = "paired CounterAttack deadlines";
    constexpr auto address = Test::companyInternal;
    constexpr auto sender = "internal@Arunmor.net";
    const std::string prefix = "hacker-elite:plot.revelation-deadline.";
    const auto prepare = [](SessionState &state, int faction) {
        state.progress.emplace();
        state.highSecurityHacks = 0;
        state.setCampaignProgramVersion("revelation", 2.5f);
        state.setCampaignProgramVersion("faith", 2.0f);
        state.plotRecoveryGate = false;
        state.campaignState.set(baseCampaignOwner, campaignFactionKey, faction);
        state.worldSchedule->insertPlotScene(state.date, {5, 6});
        state.worldNextUpdate = state.date - 1;
    };
    {
        phase = "CounterAttack with Faith 0.0";
        Fixture fixture(root, data, base, font, "counterattack-zero-faith");
        auto &game = fixture.game;
        const auto &content = *fixture.shared->content;
        const auto &storage = *fixture.shared->sessions;
        auto &world = *game.state();
        world.companyWorld->companies.push_back({"Arunmor", sender, {}, 2});
        const CompanyWorldSource source{
            [] { return Image{594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)}; }, {}};
        auto delivery = prepareFileServer(content, world, "Arunmor", source);
        const auto serverAddress = delivery.address;
        world = std::move(delivery.state);
        world.progress.emplace();
        world.highSecurityHacks = 0;
        world.setCampaignProgramVersion("revelation", 3.0f);
        world.setCampaignProgramVersion("faith", 0.0f);
        world.plotInfections.emplace();
        world.campaignState.set(baseCampaignOwner, campaignFactionKey, 1);
        world.worldSchedule->insertPlotScene(world.date - 1, {5, 2});
        world.worldNextUpdate = world.date - 1;
        game.save(storage, content);
        const auto profile = world.profile;
        const auto reopen = [&] {
            return prepareSession(storage, content, profile, {}, {}, nullptr, fixture.shared->resources->reader());
        };
        auto launchSave = reopen();
        game.publish(launchSave, content);
        auto launch = game.prepareWorldUpdate();
        game.commitSecurity(launch);

        const auto &launched = *game.state();
        const auto mission = std::ranges::find(launched.missions, std::optional{4u}, &SessionMission::specialMission);
        const auto *server = launched.findHost(serverAddress);
        require(mission != launched.missions.end() && mission->links == std::vector{serverAddress} &&
                    mission->codes.size() == 1 && launched.plotInfections == std::vector<std::string>{Test::companyInternal} &&
                    server && server->files && server->files->formatted(),
                "The zero-Faith launch lost its assignment, initial infection or delivery bank");
        const auto *tracker = server->files->atMemory(0);
        const auto *faith = server->files->atMemory(3);
        require(tracker && tracker->data == FileData{"Revelation_Tracker", 2, 3, 0, 0, 1.0f, 10} &&
                    faith && faith->data == FileData{"Faith", 2, 3, 0, 0, 0.0f, 10},
                "CounterAttack did not publish the zero-version Faith program");
        std::vector<std::pair<unsigned, std::uint32_t>> scenes;
        for (const auto &event : launched.worldSchedule->events)
            if (event.plot && event.plot->act == 5) scenes.emplace_back(event.plot->scene, event.date);
        require(scenes == std::vector<std::pair<unsigned, std::uint32_t>>{{5, launched.date}, {6, launched.date + 600}},
                "The zero-Faith launch shifted the first outbreak or the final deadline");

        game.save(storage, content);
        auto saved = reopen();
        require(saved.state()->sameWorld(launched), "The zero-Faith launch changed on reopen");

        const auto assignment = *mission;
        game.publish(saved, content);
        transferCounterAttackFaith(fixture, assignment, {"Faith", 2, 3, 0, 0, 0.0f, 10});
        Page page(fixture, renderer);
        page.command("cd usr");
        const auto check = [&](std::uint32_t seed, bool cleared) {
            auto &state = *game.state();
            state.randomSeed = seed;
            auto expected = state;
            SessionRandom random(seed);
            const auto roll = (static_cast<std::uint64_t>(random.draw(0, INT32_MAX)) * 100) >> 31;
            require(roll == (cleared ? 33 : 34), "The zero-Faith fixture did not select the intended roll");
            expected.randomSeed = random.state();
            if (cleared) {
                auto target = std::ranges::find(expected.companyWorld->computers, Test::companyInternal, &SessionComputer::address);
                target->revelationVersion = 0.0f;
                expected.plotInfections->clear();
            }
            page.command("run faith");
            if (cleared) page.suffix({"Program started.", "Cleanup succeeded.", "This computer is clear of Revelation."});
            else page.suffix({"Program started.", "Cleanup failed.", "Revelation remains active."});
            require(state.sameWorld(expected), "The issued zero-version Faith changed the wrong state");
            game.save(storage, content);
            expected.connected = false;
            expected.route = {"127.0.0.1"};
            require(reopen().state()->sameWorld(expected), "The zero-Faith Console result changed on reopen");
        };
        check(124, false);
        check(60, true);
    }
    {
        phase = "paired CounterAttack deadlines";
        Fixture fixture(root, data, base, font, "counterattack");
        auto &game = fixture.game;
        const auto &content = *fixture.shared->content;
        const auto &storage = *fixture.shared->sessions;
        auto &world = *game.state();
        world.companyWorld->companies.push_back({"Arunmor", sender, {}, 2});
        const CompanyWorldSource source{
            [] { return Image{594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)}; }, {}};
        auto delivery = prepareFileServer(content, world, "Arunmor", source);
        const auto deliveryAddress = delivery.address;
        world = std::move(delivery.state);
        world.progress.emplace();
        world.highSecurityHacks = 0;
        world.setCampaignProgramVersion("revelation", 2.5f);
        world.setCampaignProgramVersion("faith", 2.5f);
        world.plotRecoveryGate = false;
        world.plotInfections.emplace();
        world.campaignState.set(baseCampaignOwner, campaignFactionKey, 1);
        world.winningCodeMask = 0x78563412u;
        world.uplinkRating = 1;
        world.mail->uplinkScore = 1;
        const auto repeatLaunchDate = world.date + 29;
        world.worldSchedule->insertPlotScene(world.date - 1, {5, 2});
        world.worldSchedule->insertPlotScene(repeatLaunchDate, {5, 2});
        world.worldNextUpdate = world.date - 1;
        game.save(storage, content);
        auto launchSave = prepareSession(storage, content, world.profile, {}, {}, nullptr, fixture.shared->resources->reader());
        game.publish(launchSave, content);
        auto launching = game.prepareWorldUpdate();
        game.commitSecurity(launching);
        game.save(storage, content);
        auto grantSave = prepareSession(storage, content, game.state()->profile, {}, {}, nullptr, fixture.shared->resources->reader());
        require(grantSave.state()->sameWorld(*game.state()), "The CounterAttack grant changed on reopen");
        game.publish(grantSave, content);
        auto &launched = *game.state();
        const auto assignment = std::ranges::find(launched.missions, std::optional{4u}, &SessionMission::specialMission);
        require(assignment != launched.missions.end() && assignment->links == std::vector{deliveryAddress} &&
                    assignment->codes.size() == 1 && launched.plotInfections == std::vector<std::string>{address},
                "The CounterAttack launch lost its grant or initial infection");
        const auto mission = *assignment;
        const FileData faith{"Faith", 2, 3, 0, 0, 2.5f, 10};
        transferCounterAttackFaith(fixture, mission, faith);

        constexpr ConsoleRequest launch{.action = ConsoleAction::Run, .directory = ConsoleDirectory::User, .program = "faith"};
        const auto sceneDates = [&](unsigned scene) {
            std::vector<std::uint32_t> dates;
            for (const auto &event : game.state()->worldSchedule->events)
                if (event.plot == PlotScene{5, scene}) dates.push_back(event.date);
            return dates;
        };
        const auto nextScene = [&](unsigned scene) {
            const auto dates = sceneDates(scene);
            require(!dates.empty(), "CounterAttack lost a scheduled scene");
            return dates.front();
        };
        const auto sweepAt = [&](std::uint32_t date) {
            auto &state = *game.state();
            state.date = date;
            state.worldNextUpdate = date - 1;
            auto tick = game.prepareWorldUpdate();
            game.commitSecurity(tick);
        };
        const auto cutoff = nextScene(6);
        require(cutoff == launched.date + 10 * 60, "CounterAttack lost its separate ten-minute deadline");
        auto beforeRepeat = game.prepareConnection({"127.0.0.1"}, false, content);
        game.commitConnection(beforeRepeat);
        sweepAt(repeatLaunchDate + 1);
        const auto repeat = std::ranges::find_if(launched.missions, [&](const auto &row) {
            return row.specialMission == 4 && row.id != mission.id;
        });
        require(repeat != launched.missions.end() && repeat->codes != mission.codes &&
                    launched.plotInfections == std::vector<std::string>{address} &&
                    sceneDates(6) == std::vector{cutoff, cutoff + 30},
                "The second launch lost its assignment or ten-minute deadline");
        const auto retainedMission = *repeat;
        for (auto next = nextScene(5); next < cutoff; next = nextScene(5)) {
            if (!launched.connected) fixture.connect();
            auto purge = game.prepareConsole(launch);
            game.commitConsole(purge);
            require(launched.plotInfections->empty() && !launched.plotVictory &&
                        !launched.progress->completedObjectives.contains(4),
                    "CounterAttack settled before recovery was armed");
            auto disconnect = game.prepareConnection({"127.0.0.1"}, false, content);
            game.commitConnection(disconnect);
            launched.date = next + 1;
            launched.worldNextUpdate = next;
            auto tick = game.prepareWorldUpdate();
            game.commitSecurity(tick);
            require(launched.plotInfections == std::vector<std::string>{address} && nextScene(5) > next,
                    "CounterAttack did not seed the next live outbreak");
        }
        const auto outbreakDates = sceneDates(5);
        require(outbreakDates.size() == 2 && outbreakDates.front() > cutoff + 30,
                "The fixture must reach both raids before either remaining outbreak");
        launched.date = cutoff;
        launched.worldNextUpdate = cutoff - 1;
        auto equal = game.prepareWorldUpdate();
        game.commitSecurity(equal);
        require(launched.plotRecoveryGate == false, "The deadline ran at an equal-date tick");

        ++launched.date;
        launched.worldNextUpdate = cutoff;
        const auto prior = launched;
        auto deadline = game.prepareWorldUpdate();
        require(launched.sameWorld(prior), "The deadline changed the campaign before commit");
        game.commitSecurity(deadline);
        require(launched.plotRecoveryGate == true && launched.plotPhase == PlotScene{5, 6} && !launched.obituary &&
                    launched.campaignState.get(baseCampaignOwner, "skip-outbreak-tick") == 1 &&
                    launched.messages.back().sender == sender && launched.messages.back().subject.key == prefix + "raid" &&
                    !launched.plotVictory && launched.account == prior.account && launched.missions == prior.missions,
                "The CounterAttack deadline did not arm recovery and send the raid notice");

        game.save(storage, content);
        auto reopened = prepareSession(storage, content, launched.profile, {}, {}, nullptr, fixture.shared->resources->reader());
        require(reopened.state()->sameWorld(launched), "The recovery gate or last infection changed on reopen");

        auto timed = *reopened.state();
        const auto timedAssignment = std::ranges::find(timed.missions, mission.id, &SessionMission::id);
        require(timedAssignment != timed.missions.end(), "The timed recovery assignment is missing");
        timedAssignment->contact = "internal@ARC.net";
        timedAssignment->details.arguments.at("contact") = timedAssignment->contact;
        const auto infected = std::ranges::find(timed.companyWorld->computers, address, &SessionComputer::address);
        require(infected != timed.companyWorld->computers.end() && infected->running && infected->revelationVersion > 1.0f,
                "Timed recovery requires a running Revelation infection");
        const auto infectionVersion = infected->revelationVersion;
        const auto infectionDate = timed.date - 180;
        infected->revelationDate = infectionDate;
        applyComputerActivity(content, timed, {}, &source);
        require(timed.findComputer(address)->running && timed.plotInfections == std::vector<std::string>{address} &&
                    !timed.plotVictory && timed.account.balance == launched.account.balance,
                "Timed recovery settled at the equal-date boundary");
        ++timed.date;
        applyComputerActivity(content, timed, {}, &source);
        const auto *offline = timed.findComputer(address);
        const auto timedReport = std::ranges::find(timed.worldSchedule->events, std::optional{PlotScene{5, 3}}, &WorldEvent::plot);
        require(!offline->running && offline->revelationVersion == infectionVersion && offline->revelationDate == infectionDate &&
                    timed.plotInfections->empty() && timed.plotVictory && timed.progress->completedObjectives.contains(4) &&
                    timed.account.balance == launched.account.balance + mission.payment &&
                    timed.mail->neuromancerScore == launched.mail->neuromancerScore - 20 &&
                    std::ranges::find(timed.missions, retainedMission) != timed.missions.end() &&
                    timedReport != timed.worldSchedule->events.end() && timedReport->date == timed.date + 3 * 3600,
                "Timed shutdown lost the reward or deferred it to offline recovery");

        SessionMail mail(content);
        auto unassigned = mail.prepareAbandonment(*reopened.state(), mission.id).state;
        unassigned = mail.prepareAbandonment(unassigned, retainedMission.id).state;
        const auto abandonedAccount = unassigned.account;
        const auto abandonedRatings = std::pair{unassigned.mail->uplinkScore, unassigned.mail->neuromancerScore};
        const auto recoveredNotices = [&](const SessionState &state) {
            return std::ranges::count_if(state.messages, [&](const auto &row) {
                return row.subject.key == prefix + "recovered";
            });
        };
        const auto reports = [](const SessionState &state) {
            std::vector<std::uint32_t> dates;
            for (const auto &event : state.worldSchedule->events)
                if (event.plot == PlotScene{5, 3}) dates.push_back(event.date);
            return dates;
        };
        for (const bool raidFirst : {false, true}) {
            auto candidate = prior;
            candidate.date = cutoff;
            candidate.worldNextUpdate = cutoff - 1;
            auto &schedule = *candidate.worldSchedule;
            std::erase_if(schedule.events, [](const auto &event) {
                return event.plot || event.kind == WorldEventKind::SecurityReset;
            });
            if (raidFirst) schedule.insertPlotScene(cutoff, {5, 6});
            schedule.insert(WorldEventKind::SecurityReset, cutoff);
            if (!raidFirst) schedule.insertPlotScene(cutoff, {5, 6});

            auto host = std::ranges::find(candidate.hosts, address, &SessionHost::address);
            auto computer = std::ranges::find(candidate.companyWorld->computers, address, &SessionComputer::address);
            require(computer->revelationVersion > 0.0f && computer->revelationDate &&
                        candidate.plotInfections == std::vector<std::string>{address},
                    "The tied deadlines require one infected computer");
            const auto originalDate = computer->revelationDate;
            computer->running = false;
            host->files->format();

            const auto dir = root / (raidFirst ? "counterattack-raid-first" : "counterattack-restart-first");
            fs::copy(fixture.home, dir, fs::copy_options::recursive);
            const SessionStorage tiedStorage(dir);
            candidate.generation = reopened.state()->generation;
            tiedStorage.save(candidate, content);
            auto opening = prepareSession(tiedStorage, content, candidate.profile, {}, {}, nullptr,
                                          fixture.shared->resources->reader());
            require(opening.state()->sameWorld(candidate), "The tied raid and security sweep changed on reopen");
            GameSession tied;
            tied.publish(opening, content);
            auto &state = *tied.state();
            auto atDeadline = tied.prepareWorldUpdate();
            tied.commitSecurity(atDeadline);
            require(state.worldSchedule == candidate.worldSchedule && !state.findComputer(address)->running &&
                        state.messages == candidate.messages && state.plotRecoveryGate == false,
                    "The raid or restart fired at deadline equality");

            ++state.date;
            state.worldNextUpdate = cutoff;
            auto due = tied.prepareWorldUpdate();
            tied.commitSecurity(due);
            const auto *restarted = state.findComputer(address);
            require(state.plotRecoveryGate == true && state.plotPhase == PlotScene{5, 6} && restarted->running &&
                        restarted->revelationVersion == 0.0f && restarted->revelationDate == originalDate &&
                        state.plotInfections->empty() && !state.findHost(address)->files->formatted(),
                    "The tied raid and restart did not both publish or preserve the infection date");
            const auto reset = std::ranges::find(state.worldSchedule->events, WorldEventKind::SecurityReset, &WorldEvent::kind);
            require(reset != state.worldSchedule->events.end() && reset->date == cutoff + 8 * 3600,
                    "The security successor lost the tied event's original deadline");
            const auto expectedReports = raidFirst ? std::vector{state.date + 3 * 3600} : std::vector<std::uint32_t>{};
            require(state.progress->completedObjectives.contains(4) == raidFirst && state.plotVictory.has_value() == raidFirst &&
                        state.account.balance == candidate.account.balance + (raidFirst ? mission.payment : 0) &&
                        (std::ranges::find(state.missions, mission) != state.missions.end()) == !raidFirst &&
                        std::ranges::find(state.missions, retainedMission) != state.missions.end() &&
                        recoveredNotices(state) == recoveredNotices(candidate) + (raidFirst ? 1 : 0) &&
                        reports(state) == expectedReports,
                    "Recovery used the wrong raid gate or settled the wrong assignment at a tied deadline");
            require(state.messages.at(candidate.messages.size()).subject.key == prefix + "raid" &&
                        (!raidFirst || state.messages.at(candidate.messages.size() + 1).subject.key == prefix + "recovered"),
                    "The tied deadlines published their mail out of order");
            tied.save(tiedStorage, content);
            auto result = prepareSession(tiedStorage, content, state.profile, {}, {}, nullptr, fixture.shared->resources->reader());
            require(result.state()->sameWorld(state), "The tied raid and restart result changed on reopen");
        }
        const auto checkRestart = [&](SessionState shutdown, bool completed) {
            require(!shutdown.findComputer(address)->running && shutdown.plotInfections->empty() &&
                        shutdown.findComputer(address)->revelationVersion == infectionVersion &&
                        shutdown.findHost(address)->files->formatted() &&
                        reports(shutdown) == std::vector{shutdown.date + 3 * 3600} &&
                        shutdown.progress->completedObjectives.contains(4) == completed,
                    "Timed shutdown did not retain an offline infection and its first report");
            shutdown.date += 10;
            const auto dir = root / (completed ? "counterattack-restart-paid" : "counterattack-restart-unassigned");
            fs::copy(fixture.home, dir, fs::copy_options::recursive);
            const SessionStorage restartStorage(dir);
            restartStorage.save(shutdown, content);
            auto opening = prepareSession(restartStorage, content, shutdown.profile, {}, {}, nullptr,
                                          fixture.shared->resources->reader());
            GameSession restart;
            restart.publish(opening, content);
            auto sweep = restart.prepareSecurityReset();
            restart.commitSecurity(sweep);
            restart.save(restartStorage, content);
            const auto saved = restartStorage.load(shutdown.profile, content);
            require(saved.has_value(), "CounterAttack offline sweep lost its save");
            const auto &recovered = saved->state;
            const auto *host = recovered.findComputer(address);
            auto expectedReports = reports(shutdown);
            if (!completed) expectedReports.push_back(shutdown.date + 3 * 3600);
            require(host->running && host->revelationVersion == 0.0f && host->revelationDate == infectionDate &&
                        !recovered.findHost(address)->files->formatted() && recovered.plotInfections->empty() &&
                        recovered.plotVictory == shutdown.plotVictory && recovered.account == shutdown.account &&
                        recovered.mail->uplinkScore == shutdown.mail->uplinkScore &&
                        recovered.mail->neuromancerScore == shutdown.mail->neuromancerScore &&
                        recovered.progress->completedObjectives.contains(4) == completed &&
                        recoveredNotices(recovered) == recoveredNotices(shutdown) + (completed ? 0 : 1) &&
                        reports(recovered) == expectedReports,
                    "Restarting the timed shutdown host changed the award or mishandled the containment report");
        };
        checkRestart(timed, true);
        auto unassignedShutdown = unassigned;
        std::ranges::find(unassignedShutdown.companyWorld->computers, address, &SessionComputer::address)->revelationDate = infectionDate;
        unassignedShutdown.date = timed.date;
        applyComputerActivity(content, unassignedShutdown, {}, &source);
        require(unassignedShutdown.account == abandonedAccount &&
                    recoveredNotices(unassignedShutdown) == recoveredNotices(unassigned) + 1,
                "Unassigned timed shutdown lost its first notice or paid a reward");
        checkRestart(std::move(unassignedShutdown), false);
        const auto beforeNotices = recoveredNotices(unassigned);
        const auto reopenUnassigned = [&] {
            unassigned = decodeSessionRecord(encodeSessionRecord(unassigned, content), unassigned.profile, content);
        };
        std::vector<std::uint32_t> containmentDates;
        const auto clearWithoutAssignment = [&] {
            require(unassigned.plotInfections == std::vector<std::string>{address},
                    "The unassigned recovery fixture lost its running infection");
            (void)runPlotProgram(content, unassigned, address, faith, {PlotTrace::Idle, nullptr});
            containmentDates.push_back(unassigned.date + 3 * 3600);
            reopenUnassigned();
            require(unassigned.plotInfections->empty() && unassigned.plotVictory &&
                        unassigned.plotVictory->code == "ARUEHGEBKDBFEDBACAC" &&
                        unassigned.account == abandonedAccount &&
                        std::pair{unassigned.mail->uplinkScore, unassigned.mail->neuromancerScore} == abandonedRatings &&
                        !unassigned.progress->completedObjectives.contains(4) &&
                        recoveredNotices(unassigned) == beforeNotices + static_cast<std::ptrdiff_t>(containmentDates.size()) &&
                        reports(unassigned) == containmentDates,
                    "Recovery without an assignment lost its notice, victory or deadline, or paid an award");
        };
        const auto dispatchUnassigned = [&](std::uint32_t due, PlotScene scene) {
            unassigned.date = due + 1;
            auto queue = std::move(*unassigned.worldSchedule);
            unassigned.worldSchedule.reset();
            const auto ready = queue.detachDue(unassigned.date);
            require(std::ranges::any_of(ready, [&](const auto &event) { return event.plot == scene && event.date == due; }),
                    "The unassigned recovery fixture lost a saved deadline");
            (void)runPlotScene(content, unassigned, queue, scene, source);
            unassigned.worldSchedule = std::move(queue);
        };
        clearWithoutAssignment();
        dispatchUnassigned(cutoff + 30, {5, 6});
        dispatchUnassigned(outbreakDates.front(), {5, 5});
        dispatchUnassigned(outbreakDates.back(), {5, 5});
        clearWithoutAssignment();

        game.publish(reopened, content);
        fixture.connect();
        auto &resumed = *game.state();
        const auto before = resumed;
        auto cleared = game.prepareConsole(launch);
        require(resumed.sameWorld(before), "Faith settled CounterAttack before commit");
        game.commitConsole(cleared);
        const auto message = std::ranges::find_if(resumed.messages, [&](const auto &row) {
            return row.subject.key == prefix + "recovered";
        });
        const auto promotion = std::ranges::find_if(resumed.messages, [&](const auto &row) {
            return row.subject.key == "hacker-elite:mail.uplink.subject" && row.id >= before.mail->nextMessageId;
        });
        require(resumed.connected && !resumed.obituary && resumed.plotInfections->empty() &&
                    resumed.findComputer(address)->revelationVersion == 0.0f && resumed.plotVictory &&
                    resumed.plotVictory->description.key == prefix + "victory" &&
                    resumed.plotVictory->code == "ARUEHGEBKDBFEDBACAC" &&
                    resumed.account.balance == before.account.balance + mission.payment &&
                    resumed.mail->uplinkScore == before.mail->uplinkScore + 20 &&
                    resumed.mail->neuromancerScore == before.mail->neuromancerScore + 20 &&
                    resumed.progress->completedObjectives.contains(4) &&
                    std::ranges::find(resumed.missions, mission.id, &SessionMission::id) == resumed.missions.end() &&
                    std::ranges::find(resumed.missions, retainedMission) != resumed.missions.end() &&
                    message != resumed.messages.end() && promotion != resumed.messages.end() && message->id < promotion->id,
                "Last-infection cleanup lost the ordered mail, objective reward or playable victory");
        const auto due = std::ranges::find(resumed.worldSchedule->events, std::optional{PlotScene{5, 3}}, &WorldEvent::plot);
        require(due != resumed.worldSchedule->events.end() && due->date == resumed.date + 3 * 3600,
                "CounterAttack did not queue the containment report");
        const auto dueDate = due->date;
        auto disconnect = game.prepareConnection({"127.0.0.1"}, false, content);
        game.commitConnection(disconnect);
        const auto paid = resumed;
        const auto raids = std::ranges::count_if(resumed.messages, [&](const auto &row) {
            return row.subject.key == prefix + "raid";
        });
        const auto reopenOutbreak = [&](const char *reason) {
            game.save(storage, content);
            auto opening = prepareSession(storage, content, game.state()->profile, {}, {}, nullptr,
                                          fixture.shared->resources->reader());
            require(opening.state()->sameWorld(*game.state()), reason);
            game.publish(opening, content);
        };
        sweepAt(cutoff + 31);
        require(resumed.campaignState.get(baseCampaignOwner, "skip-outbreak-tick") == 1 &&
                    resumed.plotVictory == paid.plotVictory && resumed.missions == paid.missions &&
                    std::ranges::count_if(resumed.messages, [&](const auto &row) {
                        return row.subject.key == prefix + "raid";
                    }) == raids + 1,
                "The second raid lost its notice or changed the settled result");
        reopenOutbreak("The armed outbreak stop changed on reopen");

        const auto skipsOutbreak = [&] { return game.state()->campaignState.get(baseCampaignOwner, "skip-outbreak-tick"); };
        sweepAt(outbreakDates.front());
        require(skipsOutbreak() == 1 && sceneDates(5) == outbreakDates,
                "The first saved outbreak consumed its stop flag at deadline equality");
        sweepAt(outbreakDates.front() + 1);
        require(skipsOutbreak() == 0 && game.state()->plotInfections->empty() &&
                    sceneDates(5) == std::vector{outbreakDates.back()},
                "The shared stop flag did not cancel exactly one outbreak");
        reopenOutbreak("The consumed outbreak stop changed on reopen");

        sweepAt(outbreakDates.back());
        require(skipsOutbreak() == 0 && game.state()->plotInfections->empty() &&
                    sceneDates(5) == std::vector{outbreakDates.back()},
                "The second saved outbreak ran at deadline equality");
        sweepAt(outbreakDates.back() + 1);
        auto &renewed = *game.state();
        require(renewed.plotInfections == std::vector<std::string>{address} &&
                    sceneDates(5) == std::vector{outbreakDates.back() + 181},
                "The surviving outbreak did not start another infection after victory");
        fixture.connect();
        const auto mailBeforePurge = renewed.mail;
        const auto noticesBeforePurge = renewed.messages;
        auto purge = game.prepareConsole(launch);
        game.commitConsole(purge);
        require(renewed.plotInfections->empty() && renewed.plotVictory == paid.plotVictory &&
                    renewed.missions == paid.missions && renewed.account == paid.account &&
                    renewed.mail == mailBeforePurge && renewed.messages == noticesBeforePurge &&
                    renewed.mail->uplinkScore == paid.mail->uplinkScore &&
                    renewed.mail->neuromancerScore == paid.mail->neuromancerScore &&
                    sceneDates(3) == std::vector{dueDate},
                "Clearing the renewed infection changed the award or queued another report");
        auto close = game.prepareConnection({"127.0.0.1"}, false, content);
        game.commitConnection(close);

        auto legacy = before;
        legacy.winningCodeMask.reset();
        legacy.plotInfections->clear();
        auto oldQueue = std::move(*legacy.worldSchedule);
        legacy.worldSchedule.reset();
        runPlotRecovery(content, legacy, oldQueue, address, faith.version, PlotRecoveryPhase::OfflineSweep);
        require(legacy.plotVictory && !legacy.plotVictory->code && legacy.progress->completedObjectives.contains(4),
                "A recovery on a legacy save invented a code or withheld the victory");

        game.save(storage, content);
        const auto saved = storage.load(renewed.profile, content);
        require(saved && saved->state.sameWorld(renewed), "CounterAttack victory or its successor changed in storage");
        auto won = prepareSession(storage, content, renewed.profile, {}, {}, nullptr, fixture.shared->resources->reader());
        require(won.state()->plotVictory == renewed.plotVictory && won.state()->worldSchedule == renewed.worldSchedule,
                "CounterAttack victory or its successor changed on reopen");
        game.publish(won, content);
        auto &continuing = *game.state();
        continuing.date = dueDate + 1;
        continuing.worldNextUpdate = dueDate;
        auto report = game.prepareWorldUpdate();
        game.commitSecurity(report);
        require(continuing.plotPhase == PlotScene{5, 3} &&
                    std::ranges::any_of(continuing.worldSchedule->events, [](const auto &event) {
                        return event.plot == PlotScene{6, 1};
                    }), "The saved victory did not continue to the investigation reports");
    }
    {
        phase = "ARC defeat deadline";
        Fixture fixture(root, data, base, font, "arc-defeat", {.financial = true});
        auto &game = fixture.game;
        const auto &content = *fixture.shared->content;
        const auto &storage = *fixture.shared->sessions;
        auto &world = *game.state();
        prepare(world, -1);
        world.gateway.definitionValue = 15000;
        ++world.date;
        world.worldNextUpdate = world.date - 1;
        const auto before = world;
        auto deadline = game.prepareWorldUpdate();
        require(world.sameWorld(before), "ARC defeat published before the checked save");
        (void)game.completeTerminal(deadline, storage, content);
        require(world.plotRecoveryGate == true && world.plotPhase == PlotScene{5, 6} && world.obituary &&
                    world.obituary->reason.key == prefix + "arc-defeat" && world.speed == 0 && !world.plotVictory,
                "ARC defeat did not publish its terminal report");
        const auto saved = storage.load(world.profile, content);
        require(saved && saved->state.sameWorld(world), "The frozen defeat report changed on reload");
    }
}

void unalignedAftermathChecks(const fs::path &root, const fs::path &data, const fs::path &base, const fs::path &font) {
    phase = "unaligned campaign aftermath";
    Fixture fixture(root, data, base, font, "unaligned-aftermath");
    auto &game = fixture.game;
    const auto &content = *fixture.shared->content;
    const auto &storage = *fixture.shared->sessions;
    auto &world = *game.state();
    world.setCampaignProgramVersion("revelation", 0.2f);
    world.setCampaignProgramVersion("faith", 0.0f);
    world.campaignState.set(baseCampaignOwner, campaignFactionKey, 0);
    world.plotInfections.emplace();
    const auto quietThrough = world.date + 20 * 86400;
    for (auto &event : world.worldSchedule->events) {
        event.date = std::max(event.date, quietThrough);
        if (event.kind == WorldEventKind::LoanInterest) world.loanInterestNext = event.date;
    }
    std::ranges::sort(world.worldSchedule->events, {}, [](const WorldEvent &event) {
        return std::pair{event.date, event.sequence};
    });
    world.worldSchedule->insertPlotScene(world.date - 1, {5, 2});
    world.worldNextUpdate = world.date - 1;
    auto launch = game.prepareWorldUpdate();
    game.commitSecurity(launch);
    require(world.plotPhase == PlotScene{5, 2} && !world.obituary && !world.plotVictory && world.news->empty(),
            "The unaligned launch published an unrelated outcome");
    const auto balance = world.account.balance;
    const auto missions = world.missions;

    const auto reopen = [&] {
        const auto &saved = *game.state();
        game.save(storage, content);
        auto opening = prepareSession(storage, content, saved.profile, {}, {}, nullptr, fixture.shared->resources->reader());
        require(opening.state()->sameWorld(saved), "The report or campaign queue changed on reopen");
        game.publish(opening, content);
    };
    struct Report {
        PlotScene scene;
        std::string_view key;
        unsigned waitDays;
        unsigned latestHour;
    };
    constexpr Report reports[]{
        {{5, 4}, "revelation-launch.outbreak", 0, 1},
        {{6, 1}, "revelation-investigation.statement", 2, 11},
        {{6, 2}, "revelation-investigation.verdict", 7, 11},
        {{6, 3}, "revelation-investigation.retrospective", 4, 11},
    };
    for (const auto &report : reports) {
        reopen();
        auto &live = *game.state();
        const auto event = std::ranges::find(live.worldSchedule->events, std::optional{report.scene}, &WorldEvent::plot);
        require(event != live.worldSchedule->events.end(), "An unaligned campaign report was not scheduled");
        const auto deadline = event->date;
        const auto earliest = live.date + report.waitDays * 86400;
        require(deadline >= earliest && deadline <= earliest + report.latestHour * 3600 && (deadline - earliest) % 3600 == 0,
                "The unaligned report lost its day and hour delay");
        const auto previousPhase = live.plotPhase;
        const auto previousNews = live.news->size();
        live.date = deadline;
        live.worldNextUpdate = deadline - 1;
        auto equal = game.prepareWorldUpdate();
        game.commitSecurity(equal);
        require(live.plotPhase == previousPhase && live.news->size() == previousNews,
                "The unaligned report ran at its equal-date tick");

        ++live.date;
        live.worldNextUpdate = deadline;
        auto publish = game.prepareWorldUpdate();
        game.commitSecurity(publish);
        require(live.plotPhase == report.scene && live.news->size() == previousNews + 1,
                "The unaligned campaign did not publish one report for its saved scene");
        const auto &news = live.news->front();
        const std::string key = "hacker-elite:plot." + std::string(report.key);
        require(news.date == live.date && news.type == 0 &&
                    std::get<SessionText>(news.headline).key == key + "-headline" && news.details &&
                    std::get<SessionText>(*news.details).key == key + "-details",
                "An unaligned report published the wrong dated article");
    }
    reopen();
    const auto &finished = *game.state();
    require(finished.plotPhase == PlotScene{6, 3} && finished.plotInfections->empty() &&
                finished.account.balance == balance && finished.missions == missions && !finished.obituary &&
                !finished.plotVictory && finished.worldSchedule->pendingPlots.empty() &&
                std::ranges::none_of(finished.worldSchedule->events, [](const auto &event) { return event.plot.has_value(); }),
            "The final report added a new scene or changed the unaligned player's outcome");
}

void outbreakVictoryChecks(SDL_Renderer &renderer, const fs::path &root, const fs::path &data,
                           const fs::path &base, const fs::path &font) {
    phase = "GrandTour outbreak";
    Fixture fixture(root, data, base, font, "arc-victory", {.financial = true});
    auto &game = fixture.game;
    const auto &content = *fixture.shared->content;
    const auto &storage = *fixture.shared->sessions;
    auto &world = *game.state();
    world.gateway.definitionValue = 15000;
    world.winningCodeMask = 0x78563412u;
    world.progress.emplace();
    world.setCampaignProgramVersion("revelation", 2.5f);
    world.setCampaignProgramVersion("faith", 0.2f);
    world.campaignState.set(baseCampaignOwner, campaignFactionKey, -1);
    world.plotInfectionAttempts = 0;
    world.plotInfections.emplace();

    const auto computer = *world.findComputer(Test::companyPublic);
    const auto location = *world.findHost(Test::companyPublic);
    for (int i = 1; i <= 21; ++i) {
        auto site = computer;
        site.address = "30.50.60." + std::to_string(i);
        site.name = "Outbreak fixture " + std::to_string(i);
        site.security = {2, 10, 0, {}};
        site.revelationVersion = 0.0f;
        site.records = Test::accountRecords({{"admin", "outbreak-fixture", 1}});
        site.logs.emplace();
        auto host = location;
        host.address = site.address;
        host.targetable = false;
        host.files.emplace(20);
        world.hosts.push_back(std::move(host));
        world.companyWorld->computers.push_back(std::move(site));
    }
    world.worldSchedule->insertPlotScene(world.date - 1, {5, 2});
    world.worldNextUpdate = world.date - 1;
    game.save(storage, content);
    auto opening = prepareSession(storage, content, world.profile, {}, {}, nullptr, fixture.shared->resources->reader());
    game.publish(opening, content);
    auto &launched = *game.state();
    auto launch = game.prepareWorldUpdate();
    game.commitSecurity(launch);
    const auto assignment = std::ranges::find(launched.missions, std::optional{9u}, &SessionMission::specialMission);
    require(assignment != launched.missions.end() && assignment->contact == "internal@ARC.net" && launched.plotInfections->empty(),
            "GrandTour did not start with the issued assignment and a clean infection list");
    const auto mission = *assignment;
    const FileData payload{"Revelation", 2, 3, 0, 0, 2.5f, 10};
    const auto program = std::ranges::find_if(launched.gateway.files.entries(), [&](const auto &slot) {
        return slot && slot->data == payload;
    });
    require(program != launched.gateway.files.entries().end(), "The GrandTour launch did not deliver its executable");
    const auto issued = (*program)->data;
    launched.speed = 0;
    const auto firstSequence = launched.worldSchedule->nextSequence;
    const auto deadline = launched.date + 10;
    const auto victoryEvent = [](const WorldEvent &event) { return event.plot == PlotScene{5, 7}; };
    const auto releaseCues = [](Desktop &desktop) {
        return std::ranges::count_if(desktop.takeSoundCommands(), [](const SoundCommand &command) {
            const auto *sound = std::get_if<PlaySound>(&command);
            return sound && sound->resource == "sounds/revelation.wav";
        });
    };
    const auto releaseTasks = [&] {
        return game.tasks()->snapshot() | std::views::filter(
            [](const TaskRecord &task) { return task.title == "Revelation"; });
    };
    std::uint32_t now = 1000;
    Desktop desktop(renderer, *fixture.shared, game, launched, now, Desktop::Entry::Restored);
    desktop.start(now);
    constexpr ConsoleRequest execute{.action = ConsoleAction::Run, .directory = ConsoleDirectory::User, .program = "revelation"};
    const auto prepareInfection = [&](GameSession &active, const std::string &target, const ContentSet &selection) {
        auto &bank = *std::ranges::find(active.state()->hosts, target, &SessionHost::address)->files;
        require(bank.insert(issued).has_value(), "Cannot stage the issued GrandTour executable at the target");
        auto route = active.prepareConnection({"127.0.0.1", target}, true, selection);
        require(route.connected(), "Could not connect to the GrandTour target");
        active.commitConnection(route);
        auto login = active.prepareAuthentication("admin", "outbreak-fixture");
        require(login.has_value(), "Could not authenticate at the GrandTour target");
        active.commitAuthentication(*login);
        return active.prepareConsole(execute);
    };
    const std::string victory = "hacker-elite:plot.revelation-victory.";
    for (int count = 1; count <= 21; ++count) {
        const auto target = "30.50.60." + std::to_string(count);
        if (count == 20) {
            auto originalSelection = std::move(fixture.shared->content);
            for (const auto name : {"outbreak-release", "outbreak-silent"}) {
                const bool emits = std::string_view(name) == "outbreak-release";
                fixture.shared->content = std::make_unique<const ContentSet>(
                    ContentSet::load({base, root / name}, &fixture.shared->data));
                const auto &selected = *fixture.shared->content;
                const auto dir = root / (std::string(name) + "-profile");
                fs::copy(fixture.home, dir, fs::copy_options::recursive);
                const SessionStorage selectedStorage(dir);
                auto checkpoint = launched;
                selectedStorage.save(checkpoint, selected);
                auto candidate = prepareSession(selectedStorage, selected, checkpoint.profile, {}, {}, nullptr,
                                                fixture.shared->resources->reader());
                GameSession custom;
                custom.publish(candidate, selected);
                Desktop view(renderer, *fixture.shared, custom, *custom.state(), now, Desktop::Entry::Restored);
                view.start(now);
                view.takeSoundCommands();
                auto command = prepareInfection(custom, target, selected);
                custom.commitConsole(command);
                view.update(now + 1);
                require(!view.takeError() && releaseCues(view) == (emits ? 1 : 0) &&
                            bool(custom.tasks()->first("Revelation")) == emits &&
                            std::ranges::any_of(custom.state()->worldSchedule->events, [&](const auto &event) {
                                return event.plot == PlotScene{5, emits ? 5u : 7u} && event.date == deadline;
                            }),
                        "The Desktop inferred a release from a scene or ignored an explicit custom outcome");
            }
            fixture.shared->content = std::move(originalSelection);

            SessionMail mail(content);
            auto unaligned = mail.prepareAbandonment(launched, mission.id).state;
            unaligned.campaignState.set(baseCampaignOwner, campaignFactionKey, 0);
            const auto dir = root / "unaligned-release";
            fs::copy(fixture.home, dir, fs::copy_options::recursive);
            const SessionStorage unalignedStorage(dir);
            unalignedStorage.save(unaligned, content);
            auto unalignedOpening = prepareSession(unalignedStorage, content, unaligned.profile, {}, {}, nullptr,
                                                   fixture.shared->resources->reader());
            require(unalignedOpening.state()->sameWorld(unaligned), "The unaligned outbreak checkpoint changed on reopen");
            GameSession outbreak;
            outbreak.publish(unalignedOpening, content);
            {
                auto rejected = prepareInfection(outbreak, target, content);
                require(rejected.outcome() == ConsoleOutcome::Disconnected && outbreak.takeRevelationReleases() == 0,
                        "An unpublished outbreak exposed a release outcome");
            }
            auto next = outbreak.prepareConsole(execute);
            outbreak.commitConsole(next);
            auto &pending = *outbreak.state();
            const auto &events = pending.worldSchedule->events;
            const auto end = std::ranges::find_if(events, victoryEvent);
            require(pending.plotInfections->size() == 20 && end != events.end() && end->date == deadline &&
                        std::ranges::count_if(events, victoryEvent) == 1 && !pending.obituary &&
                        pending.campaignState.get(baseCampaignOwner, "revelation-released") == 1,
                    "The release required an ARC affiliation or a GrandTour assignment");
            auto second = prepareInfection(outbreak, "30.50.60.21", content);
            outbreak.commitConsole(second);
            require(outbreak.takeRevelationReleases() == 2 && outbreak.takeRevelationReleases() == 0 &&
                        std::ranges::count_if(pending.worldSchedule->events, [&](const auto &event) {
                            return victoryEvent(event) && event.date == deadline;
                        }) == 2,
                    "Two committed releases at the same deadline collapsed or replayed");
            outbreak.save(unalignedStorage, content);
            auto savedRelease = prepareSession(unalignedStorage, content, pending.profile, {}, {}, nullptr,
                                               fixture.shared->resources->reader());
            require(savedRelease.state()->sameWorld(pending), "The unaligned release deadline changed on reopen");
            outbreak.publish(savedRelease, content);
            require(outbreak.takeRevelationReleases() == 0, "Restore emitted a release outcome");
            auto &resumed = *outbreak.state();
            resumed.date = deadline + 1;
            resumed.worldNextUpdate = deadline;
            auto ending = outbreak.prepareWorldUpdate();
            (void)outbreak.completeTerminal(ending, unalignedStorage, content);
            require(resumed.plotPhase == PlotScene{5, 7} && resumed.obituary && resumed.obituary->reason.key == victory + "ending" &&
                        resumed.plotVictory && resumed.plotVictory->code == "ARCEHGEBKDBFEDKAHAC" &&
                        resumed.campaignState.get(baseCampaignOwner, campaignFactionKey) == 0 &&
                        resumed.account == unaligned.account && resumed.missions == unaligned.missions &&
                        resumed.progress == unaligned.progress && resumed.mail->uplinkScore == unaligned.mail->uplinkScore &&
                        resumed.mail->neuromancerScore == unaligned.mail->neuromancerScore &&
                        (resumed.obituary->specialMissions & (1 << 9)) == 0,
                    "The unassigned release lost its ending or awarded an unearned objective");
            const auto terminal = unalignedStorage.load(resumed.profile, content);
            require(terminal && terminal->state.sameWorld(resumed), "The unaligned release ending changed on reopen");
        }
        auto command = prepareInfection(game, target, content);
        require(command.outcome() == ConsoleOutcome::Disconnected &&
                    launched.plotInfections->size() == static_cast<std::size_t>(count - 1),
                "The prepared GrandTour launch changed the live infection list");
        if (count == 20) {
            desktop.update(++now);
            require(releaseCues(desktop) == 0 && releaseTasks().empty(),
                    "An unpublished outbreak started the effect");
        }
        game.commitConsole(command);
        desktop.update(++now);
        require(!desktop.takeError() && releaseCues(desktop) == (count >= 20 ? 1 : 0),
                "A published infection raised the wrong number of release cues");
        auto tasks = releaseTasks();
        require(std::ranges::distance(tasks) == std::max(0, count - 19),
                "A published infection registered the wrong number of release tasks");
        if (count >= 20) {
            const auto selected = game.tasks()->record(game.tasks()->selected());
            require(selected && selected->title == "Revelation" && selected->version == 2.5f,
                    "A release did not select Revelation at the saved campaign version");
            const auto row = desktop.buttons().get("svb_priority " + std::to_string(count - 20));
            require(row && row->caption == "Revelation", "The running Revelation task did not reach the CPU panel");
            desktop.update(++now);
            require(!releaseCues(desktop) && std::ranges::distance(releaseTasks()) == count - 19,
                    "An unchanged queue replayed a release");
        }
        require(launched.plotInfections->size() == static_cast<std::size_t>(count) &&
                    launched.plotInfections->back() == target && !launched.connected &&
                    launched.plotInfectionAttempts == static_cast<unsigned>(count) &&
                    std::ranges::count_if(launched.worldSchedule->events, victoryEvent) == std::max(0, count - 19) &&
                    launched.campaignState.get(baseCampaignOwner, "revelation-released").value_or(0) == (count >= 20) &&
                    !launched.plotVictory && !launched.obituary,
                "GrandTour applied the wrong threshold, attempt count or release order");
    }
    for (const auto &event : launched.worldSchedule->events | std::views::filter(victoryEvent))
        require(event.date == deadline && event.sequence >= firstSequence && event.sequence < firstSequence + 2,
                "The victory deadline lost its ten-second delay or insertion order");
    const auto finalAssignment = std::ranges::find(launched.missions, mission.id, &SessionMission::id);
    require(finalAssignment != launched.missions.end(), "The pending GrandTour assignment is missing");
    finalAssignment->contact = "internal@arc.net";
    finalAssignment->details.arguments.at("contact") = finalAssignment->contact;
    const auto cleanup = deadline - 5;
    launched.setCampaignProgramVersion("faith", 3.0f);
    launched.worldSchedule->insertPlotScene(cleanup, {5, 5});
    launched.worldSchedule->insertPlotScene(cleanup, {5, 5});
    game.save(storage, content);
    const auto reader = fixture.shared->resources->reader();
    auto saved = prepareSession(storage, content, launched.profile, {}, {}, nullptr, reader);
    require(saved.state()->sameWorld(launched), "The queued victory changed on reopen");
    game.publish(saved, content);
    auto &pendingVictory = *game.state();
    {
        Desktop restored(renderer, *fixture.shared, game, pendingVictory, now, Desktop::Entry::Restored);
        restored.start(now);
        restored.update(now + 100);
        require(releaseCues(restored) == 0 && releaseTasks().empty(),
                "Saved queue entries replayed a live release");
    }

    auto victoryEvents = pendingVictory.worldSchedule->events | std::views::filter(victoryEvent);
    const std::vector<WorldEvent> queued(victoryEvents.begin(), victoryEvents.end());
    auto targets = *pendingVictory.plotInfections;
    SessionRandom random(pendingVictory.randomSeed);
    for (int tick = 0; tick < 2; ++tick) {
        const auto position = static_cast<std::size_t>(faithDrawFraction(random) * targets.size());
        targets.erase(targets.begin() + position);
    }
    const auto beforeCleanup = pendingVictory;
    pendingVictory.date = cleanup + 1;
    pendingVictory.worldNextUpdate = cleanup;
    auto faith = game.prepareWorldUpdate();
    game.commitSecurity(faith);
    require(targets.size() == 19 && pendingVictory.plotInfections == targets &&
                pendingVictory.randomSeed == random.state() && pendingVictory.plotPhase == PlotScene{5, 5} &&
                pendingVictory.missions == beforeCleanup.missions && pendingVictory.account == beforeCleanup.account &&
                !pendingVictory.obituary && pendingVictory.campaignState.get(baseCampaignOwner, "revelation-released") == 1 &&
                std::ranges::equal(pendingVictory.worldSchedule->events | std::views::filter(victoryEvent), queued),
            "Cleanup below the release threshold changed the queued victory or award");

    game.save(storage, content);
    auto afterCleanup = prepareSession(storage, content, pendingVictory.profile, {}, {}, nullptr, reader);
    require(afterCleanup.state()->sameWorld(pendingVictory), "The victory changed on reopen after cleanup");
    game.publish(afterCleanup, content);
    auto &resumed = *game.state();
    resumed.date = deadline;
    resumed.worldNextUpdate = deadline - 1;
    auto equal = game.prepareWorldUpdate();
    game.commitSecurity(equal);
    require(!resumed.obituary && std::ranges::count_if(resumed.worldSchedule->events, victoryEvent) == 2,
            "ARC victory ran at the equal-date tick");
    ++resumed.date;
    resumed.worldNextUpdate = deadline;
    const auto before = resumed;
    auto ending = game.prepareWorldUpdate();
    require(resumed.sameWorld(before), "ARC victory published before the checked save");
    (void)game.completeTerminal(ending, storage, content);
    require(resumed.plotPhase == PlotScene{5, 7} && resumed.plotVictory && resumed.plotVictory->code == "ARCEHGEBKDBFEDKAHAC" &&
                resumed.plotVictory->description.key == victory + "description" &&
                resumed.obituary && resumed.obituary->reason.key == victory + "ending" &&
                (resumed.obituary->specialMissions & (1 << 9)) != 0 && resumed.speed == 0 &&
                resumed.account.balance == before.account.balance + mission.payment &&
                resumed.mail->uplinkScore == before.mail->uplinkScore + 20 &&
                resumed.mail->neuromancerScore == before.mail->neuromancerScore + 20 &&
                resumed.progress->completedObjectives.contains(9) && resumed.plotInfections == targets &&
                std::ranges::find(resumed.missions, mission.id, &SessionMission::id) == resumed.missions.end(),
            "GrandTour lost its one-time award, saved victory or terminal report");
    const auto terminal = storage.load(resumed.profile, content);
    require(terminal && terminal->state.sameWorld(resumed), "The frozen GrandTour result changed on reload");
}

void prepareScheduledFaithFixture(SessionState &state) {
    const auto strong = Test::companyInternal;
    const auto weak = Test::companyPublic;
    state.setCampaignProgramVersion("revelation", 3.0f);
    state.setCampaignProgramVersion("faith", 2.2f);
    state.campaignState.set(baseCampaignOwner, campaignFactionKey, -1);
    state.plotPhase = PlotScene{5, 2};
    state.plotInfections = std::vector<std::string>{strong, weak};
    for (auto &computer : state.companyWorld->computers) computer.running = false;
    for (const auto &[address, version] : {std::pair{strong, 3.0f}, std::pair{weak, 2.0f}}) {
        const auto computer = std::ranges::find(state.companyWorld->computers, address, &SessionComputer::address);
        require(computer != state.companyWorld->computers.end(), "The scheduled Faith fixture is missing a target");
        computer->revelationVersion = version;
        computer->revelationDate = state.date;
    }
    // Scaling the first draw selects the strong infection. Modulo would select the weak one.
    // Both later rolls bracket the strong infection's inclusive cutoff of 60.
    state.randomSeed = 40578;
}

void verifyScheduledFaithTicks(Fixture &fixture) {
    auto &game = fixture.game;
    const auto &content = *fixture.shared->content;
    const auto &storage = *fixture.shared->sessions;
    auto &state = *game.state();
    constexpr auto strong = Test::companyInternal;
    constexpr auto weak = Test::companyPublic;
    prepareScheduledFaithFixture(state);
    auto deadline = state.date + 60;
    state.worldSchedule->insertPlotScene(deadline, {5, 5});
    state.worldSchedule->insertPlotScene(state.date + 900, {5, 6});
    const auto defeat = *std::ranges::find(state.worldSchedule->events, std::optional{PlotScene{5, 6}}, &WorldEvent::plot);
    const std::vector<std::string> remaining[]{{strong, weak}, {weak}, {}};
    const std::uint32_t randomAfter[] = {3639025601, 113232360, 2221896681};
    const auto reopen = [&] {
        auto &live = *game.state();
        game.save(storage, content);
        auto reopened = prepareSession(storage, content, live.profile, {}, {}, nullptr, fixture.shared->resources->reader());
        require(reopened.state()->sameWorld(live), "The scheduled Faith state changed on reopen");
        game.publish(reopened, content);
    };
    reopen();
    for (std::size_t tick = 0; tick < std::size(remaining); ++tick) {
        auto &live = *game.state();
        live.date = deadline;
        live.worldNextUpdate = deadline - 1;
        const auto before = live;
        auto equal = game.prepareWorldUpdate();
        game.commitSecurity(equal);
        require(live.worldSchedule == before.worldSchedule && live.plotInfections == before.plotInfections &&
                    live.randomSeed == before.randomSeed,
                "The scheduled Faith tick fired at deadline equality");

        ++live.date;
        live.worldNextUpdate = deadline;
        auto due = game.prepareWorldUpdate();
        game.commitSecurity(due);
        const auto &events = live.worldSchedule->events;
        const auto next = std::ranges::find(events, std::optional{PlotScene{5, 5}}, &WorldEvent::plot);
        require(live.plotPhase == PlotScene{5, 5} && live.plotInfections == remaining[tick] &&
                    live.randomSeed == randomAfter[tick] && next != events.end() && next->date == live.date + 180 &&
                    std::ranges::find(events, defeat) != events.end() &&
                    live.findComputer(strong)->revelationVersion == (tick == 0 ? 3.0f : 0.0f) &&
                    live.findComputer(weak)->revelationVersion == (tick < 2 ? 2.0f : 0.0f) &&
                    !live.findComputer(strong)->running && !live.findComputer(weak)->running,
                "A scheduled Faith tick changed the wrong infection, RNG state or deadline");
        deadline = next->date;
        reopen();
    }
}

void verifyFaithTiedWithNpcDispatch(const fs::path &root, const fs::path &data,
                                  const fs::path &base, const fs::path &font) {
    constexpr auto dispatch = WorldEventKind::NpcMissionDispatch;
    constexpr auto attempt = WorldEventKind::NpcMissionAttempt;
    constexpr PlotScene faithTick{5, 5};
    constexpr PlotScene defeatScene{5, 6};
    for (const bool faithFirst : {true, false}) {
        Fixture fixture(root, data, base, font, faithFirst ? "faith-before-npc" : "npc-before-faith", {.financial = true});
        auto &game = fixture.game;
        const auto &content = *fixture.shared->content;
        const auto &storage = *fixture.shared->sessions;
        const auto reader = fixture.shared->resources->reader();
        auto &state = *game.state();
        prepareScheduledFaithFixture(state);
        state.missionBoard->offers.clear();
        require(state.population && state.npcWorld && !state.population->people.empty(),
                "The tie fixture needs an existing investigator");
        const auto investigator = state.population->people.front().id;
        for (auto &person : state.population->people)
            person.targetable = person.id == investigator;
        state.findPerson(investigator)->ratings.uplink = 1;
        for (auto &owner : state.npcWorld->people) owner.status = 0;

        const auto due = state.date + 60;
        auto &schedule = *state.worldSchedule;
        std::erase_if(schedule.events, [](const auto &event) { return event.kind == dispatch; });
        for (auto &event : schedule.events) {
            event.date = std::max(event.date, due + 3600);
            if (event.kind == WorldEventKind::LoanInterest) state.loanInterestNext = event.date;
        }
        std::ranges::sort(schedule.events, {}, [](const auto &event) { return std::pair{event.date, event.sequence}; });
        if (faithFirst) schedule.insertPlotScene(due, faithTick);
        schedule.insert(dispatch, due);
        if (!faithFirst) schedule.insertPlotScene(due, faithTick);
        schedule.insertPlotScene(due + 900, defeatScene);
        auto expected = schedule;

        const auto reopen = [&] {
            auto &live = *game.state();
            game.save(storage, content);
            auto opening = prepareSession(storage, content, live.profile, {}, {}, nullptr, reader);
            require(opening.state()->sameWorld(live), "The tied Faith and NPC callbacks changed on reopen");
            game.publish(opening, content);
        };
        const auto sweepAt = [&](std::uint32_t date) {
            auto &live = *game.state();
            live.date = date;
            live.worldNextUpdate = date - 1;
            auto prepared = game.prepareWorldUpdate();
            game.commitSecurity(prepared);
        };
        reopen();
        sweepAt(due);
        require(game.state()->worldSchedule == expected && game.state()->randomSeed == 40578u,
                "Faith or NPC dispatch consumed the tied callback at equality");
        sweepAt(due + 1);

        (void)expected.detachDue(due + 1);
        if (faithFirst) expected.insertPlotScene(due + 181, faithTick);
        expected.insert(dispatch, due + 28800);
        if (!faithFirst) expected.insertPlotScene(due + 181, faithTick);
        const auto &after = *game.state();
        const std::vector<std::string> remaining = faithFirst ?
            std::vector<std::string>{Test::companyInternal, Test::companyPublic} :
            std::vector<std::string>{Test::companyInternal};
        require(after.plotPhase == faithTick && after.plotInfections == remaining &&
                    after.findComputer(Test::companyPublic)->revelationVersion == (faithFirst ? 2.0f : 0.0f) &&
                    after.randomSeed == (faithFirst ? 3352895682u : 3639025601u),
                "The tied callbacks did not share the RNG in saved order");
        require(after.worldSchedule == expected && after.missionBoard->offers.empty() &&
                    !after.worldSchedule->firstDeadline(attempt),
                "The tied callbacks changed the defeat, successor order or empty NPC board");
        reopen();
    }
}

void outbreakTickChecks(const fs::path &root, const fs::path &data, const fs::path &base, const fs::path &font) {
    phase = "campaign Faith";
    const auto run = [](Fixture &fixture, std::int64_t faction, float infection, bool skip, bool custom) {
        const auto &content = *fixture.shared->content;
        auto state = *fixture.game.state();
        auto schedule = std::move(*state.worldSchedule);
        state.worldSchedule.reset();
        state.setCampaignProgramVersion("revelation", 1.0f);
        state.setCampaignProgramVersion("faith", 4.25f);
        state.campaignState.set(baseCampaignOwner, campaignFactionKey, faction);
        if (skip) state.campaignState.set(baseCampaignOwner, "skip-outbreak-tick", 1);
        state.plotInfections.emplace();
        if (infection > 0) {
            auto &computers = state.companyWorld->computers;
            auto &computer = *std::ranges::find(computers, Test::companyInternal, &SessionComputer::address);
            computer.running = false;
            computer.revelationVersion = infection;
            computer.revelationDate = state.date - 1;
            state.plotInfections->push_back(computer.address);
        }

        auto expected = state;
        auto next = schedule;
        expected.plotPhase = PlotScene{5, 5};
        if (skip) {
            expected.campaignState.set(baseCampaignOwner, "skip-outbreak-tick", 0);
        } else if (faction == -1) {
            next.insertPlotScene(state.date + 60, {5, 5});
            if (infection > 0) {
                SessionRandom random(state.randomSeed);
                (void)random.draw(0, INT32_MAX);
                const bool cleaned = custom ? random.draw(0, 99) == 0
                    : infection <= 4.25f || faithDrawFraction(random) < 0.34;
                if (cleaned) {
                    auto &computers = expected.companyWorld->computers;
                    auto &computer = *std::ranges::find(computers, Test::companyInternal, &SessionComputer::address);
                    computer.revelationVersion = 0.0f;
                    expected.plotInfections->clear();
                }
                expected.randomSeed = random.state();
            }
        }
        (void)runPlotScene(content, state, schedule, {5, 5}, {});
        require(state.sameWorld(expected) && schedule == next,
                "Outbreak tick changed the wrong infection, gate, schedule or RNG");
        state.worldSchedule = std::move(schedule);
        const auto saved = decodeSessionRecord(encodeSessionRecord(state, content), state.profile, content);
        require(saved.sameWorld(state), "Outbreak tick did not survive reopening");
    };
    {
        Fixture defaults(root, data, base, font, "outbreak-default");
        run(defaults, -1, 1.0f, false, false);
        run(defaults, -1, 6.0f, false, false);
        run(defaults, -1, 0.0f, false, false);
        run(defaults, -1, 1.0f, true, false);
        run(defaults, 0, 1.0f, false, false);
        phase = "scheduled campaign Faith";
        verifyScheduledFaithTicks(defaults);
    }
    phase = "scheduled Faith and NPC dispatch tie";
    verifyFaithTiedWithNpcDispatch(root, data, base, font);
    phase = "replacement campaign Faith";
    Fixture replacement(root, data, base, font, "outbreak-replacement", {.extraPack = "scene-faith"});
    run(replacement, -1, 1.0f, false, true);
}

void tracerChecks(SDL_Renderer &renderer, const fs::path &root, const fs::path &data,
                  const fs::path &base, const fs::path &font) {
    enum class Installation { Dense, Sparse, LastFile, Legacy, Failing };
    for (const auto [mode, name] : {std::pair{Installation::Dense, "tracer"},
                                   std::pair{Installation::Sparse, "tracer-sparse"},
                                   std::pair{Installation::LastFile, "tracer-last-file"},
                                   std::pair{Installation::Legacy, "tracer-legacy"},
                                   std::pair{Installation::Failing, "tracer-error"}}) {
        phase = name;
        std::string_view pack;
        if (mode == Installation::Legacy || mode == Installation::Failing) pack = name;
        Fixture f(root, data, base, font, std::string(name) + "-profile", {.programs = true, .extraPack = pack});
        auto &state = *f.game.state();
        auto files = [](SessionState &world) -> FileBank & {
            return *std::ranges::find(world.hosts, Test::companyInternal, &SessionHost::address)->files;
        };
        if (mode == Installation::Sparse) {
            for (auto title : {"calibration probe", "broken sensor"}) {
                const auto *file = findConsoleFile(files(state), title);
                require(file && files(state).erase(file->id), "Could not leave holes before the tracer");
            }
        }
        const auto *copy = findConsoleFile(f.files(), "revelationtracer");
        require(copy, "The tracer executable is missing");
        auto tracerId = copy->id;
        if (mode == Installation::LastFile) {
            const auto data = copy->data;
            files(state).format();
            files(state).acknowledgeDeletion();
            const auto installed = files(state).insert(data);
            require(installed.has_value(), "Could not place the tracer in the first slot");
            tracerId = *installed;
        }
        Page page(f, renderer);
        state.plotTracerAddress = Test::companyPublic;
        auto expected = state;
        page.command("cd usr");
        bool rejected = false;
        if (mode == Installation::Dense) {
            page.post("run revelationtracer");
            for (unsigned tick = 0; state.plotTracerAddress == Test::companyPublic; ++tick) {
                require(tick < 3000, "The delayed tracer installation did not run");
                page.update(1);
            }
            page.update(1);
            page.update(1000);
            page.suffix({"Launching RevelationTracer.", "Program started."});
            page.update(1);
            page.update(201);
            page.suffix({"Program started.", "Concealing the tracer..."});
            page.drain();
        } else {
            try { page.command("run revelationtracer"); }
            catch (const std::runtime_error &) {
                if (mode != Installation::Failing) throw;
                rejected = true;
            }
        }
        require(rejected == (mode == Installation::Failing), "Tracer command had an unexpected outcome");
        if (mode != Installation::Failing) expected.plotTracerAddress = Test::companyInternal;
        if (mode == Installation::Dense || mode == Installation::LastFile)
            require(files(expected).erase(tracerId), "Cannot prepare expected tracer removal");
        require(state.sameWorld(expected), "Tracer changed the wrong address, file slots or world state");
        if (mode == Installation::LastFile)
            require(files(state).formatted() && !files(state).find(tracerId),
                    "Concealing the last file did not leave deletion pending");
        if (mode == Installation::Dense || mode == Installation::Sparse || mode == Installation::LastFile)
            page.suffix({"Concealing the tracer...", "Tracer installed.", "The tracer is hidden from other users.",
                         "Monitoring traffic on port 666."});
        if (mode == Installation::Legacy) page.suffix({"Launching RevelationTracer.", "Program started."});
        if (mode != Installation::Failing) {
            f.game.save(*f.shared->sessions, *f.shared->content);
            const auto saved = f.shared->sessions->load(state.profile, *f.shared->content);
            require(saved && saved->state.sameWorld(state), "The installed tracer's address or files changed on reopen");
        }
    }
}
void launchChecks(const fs::path &root, const fs::path &data, const fs::path &base, const fs::path &font) {
    phase = "console infection rules";
    constexpr std::array reportDetails{".blocked", ".protected", ".partial", ".unprotected"};
    constexpr std::array reportedDamage{"contained the infection", "wiped most of the files and logs",
                                        "spread to nearby systems", "damage across the"};
    Fixture f(root, data, base, font, "program-infection", {.programs = true});
    const auto &original = *f.game.state();
    for (const auto trace : {PlotTrace::Idle, PlotTrace::Tracing, PlotTrace::Traced}) {
        for (const std::size_t enabled : {0, 1, 2}) {
            for (const auto version : {0.5f, 1.0f, 1.5f}) {
                auto candidate = original;
                constexpr auto address = Test::companyInternal;
                auto &computers = candidate.companyWorld->computers;
                auto &target = *std::ranges::find(computers, address, &SessionComputer::address);
                for (std::size_t i = 0; i < target.security.systems.size(); ++i) target.security.systems[i].enabled = i < enabled;
                candidate.plotInfectionAttempts = 0;
                const auto file = FileData{"Revelation", 2, 2, 0, 0, version};
                const auto before = candidate;
                const auto result = runPlotProgram(*f.shared->content, candidate, address, file, {trace});
                const int exposure = trace == PlotTrace::Traced ? 0 : int(3 - enabled) - (trace == PlotTrace::Tracing ? 1 : 0);
                const bool infected = exposure > 0;
                const bool stopped = infected && version <= 1;
                const auto &files = *candidate.findHost(address)->files;
                require(result.ran && result.launchAttempted && candidate.plotInfectionAttempts == 1 &&
                            target.revelationVersion == (infected ? version : 0) &&
                            target.revelationDate == (infected ? std::optional{candidate.date} : std::nullopt) &&
                            target.running == !stopped && candidate.randomSeed == before.randomSeed &&
                            (infected ? candidate.plotInfections == std::optional{std::vector<std::string>{address}} : !candidate.plotInfections),
                        "Launch changed the wrong infection, attempt or RNG state");
                require(stopped ? files.formatted() && files.entries().empty() && target.logs->entries().empty()
                                : files == *before.findHost(address)->files && target.logs == before.findComputer(address)->logs,
                        "Launch cleared the wrong banks");
                if (version <= 1) {
                    require(candidate.news->size() == 1, "Immediate launch omitted its report");
                    const auto &report = candidate.news->front();
                    const auto &headline = std::get<SessionText>(report.headline);
                    require(report.type == 6 && report.data1 == address && report.details &&
                                headline.key == "hacker-elite:plot.launch.headline.company.first" &&
                                headline.arguments == MessageArguments{{"company", target.company}} &&
                                formatSessionText(*f.shared->content, "en", headline).ends_with(target.company),
                            "Immediate launch did not name the company in the first report");
                    const auto &details = std::get<SessionText>(*report.details);
                    const auto caption = formatSessionText(*f.shared->content, "en", details);
                    require(details.key.ends_with(reportDetails[std::size_t(exposure)]) &&
                                caption.find(reportedDamage[std::size_t(exposure)]) != caption.npos &&
                                caption.find(target.name) != caption.npos && caption.find(target.company) != caption.npos,
                            "Immediate launch report lost its exposure outcome or target identity");
                } else require(candidate.news->empty(), "Timed infection produced an immediate report");
                if (infected) {
                    const auto accepted = candidate;
                    require(!runPlotProgram(*f.shared->content, candidate, address, file, {trace}).launchAttempted && candidate.sameWorld(accepted),
                            "Already infected computer acquired a second launch attempt");
                }
            }
        }
    }
}
void desktopChecks(SDL_Renderer &renderer,const fs::path &root,const fs::path &data,const fs::path &base,const fs::path &font,FixtureOptions options={}) {
    const auto custom=options.custom;
    phase=options.test?"Uplink Test Desktop":options.bad?"rollback Desktop":custom?"selected Desktop":"default Desktop";
    const auto name = options.faithAtReset ? "desktop-faith-reset" :
        options.programs ? (options.extraPack.empty() ? "desktop-launch" : "desktop-launch-bad")
                                      : options.test ? "desktop-test" : options.bad ? "desktop-bad" : custom ? "desktop-custom" : "desktop";
    Fixture f(root,data,base,font,name,options);
    const auto address=options.test?f.game.state()->initializedWorld->roles.at(InitializedComputerRole::UplinkTest):std::string(Test::companyInternal);
    const auto *account=f.game.state()->findComputer(address)->records.first("Name","admin");
    require(account&&account->field("Password"),"Console account unavailable");const auto password=*account->field("Password");
    Desktop desktop(renderer,*f.shared,f.game,*f.game.state(),0,Desktop::Entry::Restored);desktop.start(0);
    const auto frame=[&](unsigned delta=201) {desktop.update(f.now+=delta);if(auto error=desktop.takeError())throw std::runtime_error(*error);};
    const auto click=[&](std::string id) {
        const auto button=desktop.buttons().get(id);require(bool(button),"Desktop control missing: "+id);
        SDL_Event event{};event.type=SDL_EVENT_MOUSE_BUTTON_UP;event.button.windowID=SDL_GetWindowID(SDL_GetRenderWindow(&renderer));event.button.button=SDL_BUTTON_LEFT;
        require(SDL_RenderCoordinatesToWindow(&renderer,button->bounds.x+1.f,button->bounds.y+1.f,&event.button.x,&event.button.y),"Pointer mapping failed");desktop.event(event,++f.now);
    };
    const auto frames=[&](unsigned count){while(count--)frame();};
    click("okbutton 0 0 127.0.0.1");frames(10);f.game.state()->speed=1;
    const auto &links=f.game.state()->links;click("linksscreen_link "+std::to_string(std::ranges::find(links,address)-links.begin()));frames(70);
    if(options.test) {click("messagescreen_click 1 "+address);frames(10);}
    require(f.game.state()->connected&&desktop.buttons().get("useridscreen_name"),"Desktop did not reach target UserID");f.game.state()->speed=0;
    desktop.buttons().get("useridscreen_name")->caption="admin";desktop.buttons().get("useridscreen_code")->caption=password;click("useridscreen_proceed");frames(10);
    if(!options.test) {click("menuscreentext 3 7 "+address);frames(10);}
    const auto consoleId="menuscreentext 2 "+std::string(options.test?"5 ":"8 ")+address;
    const auto beforeOpen=encodeSessionRecord(*f.game.state(),*f.shared->content);
    const auto oldMenu=desktop.buttons().get(consoleId);
    click(consoleId);
    if(options.bad) {
        require(desktop.takeError().has_value()&&desktop.buttons().contains(oldMenu)&&!desktop.buttons().get("console_title")&&
            encodeSessionRecord(*f.game.state(),*f.shared->content)==beforeOpen,"Failed Console open published entry evidence or replaced the menu");
        return;
    }
    frames(10);
    require(bool(desktop.buttons().get("console_typehere")),"Administration did not open Console");
    const auto &log=f.game.state()->findComputer(address)->logs->entries().back();
    require(log.visible==log.original&&log.visible->data[0]=="Accessed console","Console navigation did not publish entry log");
    const auto command=[&](const char *text,unsigned count=200) {
        auto field=desktop.buttons().get("console_typehere");require(bool(field),"Console field missing");field->caption+=text;click("console_post");frames(count);
    };
    if(options.test) {
        const auto reload = [&](const char *manifest) {
            fs::copy_file(root / "terminal" / manifest, root / "terminal/manifest.json",
                          fs::copy_options::overwrite_existing);
            SDL_Event event{};
            event.type = SDL_EVENT_KEY_DOWN;
            event.key.windowID = SDL_GetWindowID(SDL_GetRenderWindow(&renderer));
            event.key.key = SDLK_F5;
            desktop.event(event, ++f.now);
        };
        command("cd sys", 10);
        command("dir", 1);
        frame(90);
        const auto field = desktop.buttons().get("console_typehere");
        field->caption += "pending";
        const auto partial = desktop.buttons().get("console_text 20")->caption;
        const auto saved = encodeSessionRecord(*f.game.state(), *f.shared->content);
        reload("invalid.json");
        require(desktop.takeError() && desktop.messages().visible() && desktop.buttons().contains(field) &&
                    !desktop.buttons().get("partial"), "Failed Console preview replaced the live input");
        click("msgbox_close");
        reload("replacement.json");
        require(!desktop.buttons().contains(field) && desktop.buttons().get("draft") &&
                    desktop.buttons().get("draft")->caption == "sys:>pending" &&
                    desktop.buttons().get("line 20")->caption == partial && !partial.empty() && partial != "sys:>dir",
                "Console replacement lost the input or partial echo");
        reload("original.json");
        frame(110);
        require(desktop.buttons().get("console_text 20")->caption == "sys:>dir" &&
                    desktop.buttons().get("console_typehere")->caption == "sys:>pending",
                "Console reload restarted the reveal or reset the prompt");
        frames(16);
        require(desktop.buttons().get("console_text 19")->caption == "   boot.sys" &&
                    encodeSessionRecord(*f.game.state(), *f.shared->content) == saved,
                "Reload dropped pending output or repeated Console entry");
        desktop.buttons().get("console_typehere")->caption = "sys:>";
        command("exit",10);
        require(bool(desktop.buttons().get(consoleId)),"Uplink Test console did not return to its menu");
        click(consoleId);frames(10);command("disconnect",20);
        require(!f.game.state()->connected&&!desktop.buttons().get("console_typehere"),"Uplink Test console did not disconnect");return;
    }
    if (options.programs) {
        phase = "desktop infection launch";
        auto &state = *f.game.state();
        state.plotInfectionAttempts = 0;
        command("cd usr", 10);
        if (options.faithAtReset) {
            phase = "desktop Faith on a security sweep";
            auto shutdown = f.game.prepareConsole({ConsoleAction::Shutdown, ConsoleDirectory::System, true});
            require(shutdown.outcome() == ConsoleOutcome::KernelMissing, "Could not stage a stopped host");
            f.game.commitConsole(shutdown);
            auto &computer = *std::ranges::find(state.companyWorld->computers, address, &SessionComputer::address);
            computer.revelationVersion = 0.5f;
            computer.revelationDate = state.date - 7;
            state.plotInfections = std::vector{address};
            state.progress.emplace();
            state.plotRecoveryGate = true;
            state.campaignState.set(baseCampaignOwner, campaignFactionKey, 1);

            command("run faith", 0);
            const auto output = desktop.buttons().get("console_text 20");
            for (unsigned i = 0; i < 10 && output->caption != "Program started."; ++i) frame();
            require(output->caption == "Program started.", "Faith did not reach its delayed launch");
            frame();

            const auto due = state.date;
            auto &queue = *state.worldSchedule;
            std::erase_if(queue.events, [](const auto &event) { return event.kind == WorldEventKind::SecurityReset; });
            queue.insert(WorldEventKind::SecurityReset, due);
            state.worldNextUpdate = due - 1;
            state.speed = 1;
            frame(1000);
            require(!computer.running && computer.revelationVersion == 0.5f && !state.plotVictory &&
                        queue.firstDeadline(WorldEventKind::SecurityReset) == due,
                    "The sweep or the pending Console program ran at deadline equality");

            state.date = state.worldNextUpdate + 1;
            const auto infectedDate = computer.revelationDate;
            const auto expected = f.game.prepareWorldUpdate();
            SessionRandom random(expected.state().randomSeed);
            random.draw(0, INT32_MAX);
            frame(1);
            require(computer.running && computer.revelationVersion == 0.0f &&
                        computer.revelationDate == infectedDate && state.plotInfections->empty() && state.news->empty() &&
                        state.randomSeed == random.state() && state.connected && f.game.remotePrincipal(),
                    "Faith did not run on the clean host after the infected recovery sweep");
            require(state.plotVictory && std::ranges::count_if(queue.events, [&](const auto &event) {
                        return event.plot == PlotScene{5, 3} && event.date == state.date + 3 * 3600;
                    }) == 1, "The offline recovery did not retain one CounterAttack report deadline");
            frames(6);
            require(desktop.buttons().get("console_text 18")->caption == "Cleanup succeeded." &&
                        desktop.buttons().get("console_text 19")->caption == "This computer is clear of Revelation.",
                    "Queued Faith missed its success result");
            f.game.save(*f.shared->sessions, *f.shared->content);
            const auto saved = f.shared->sessions->load(state.profile, *f.shared->content);
            require(saved && saved->state.sameWorld(state), "Recovery or the report deadline changed on reopen");
            return;
        }
        const auto before = state;
        if (!options.extraPack.empty()) {
            bool rejected = false;
            try { command("run revelation", 40); }
            catch (const std::runtime_error &) { rejected = true; }
            require(rejected && state.sameWorld(before) && desktop.buttons().get("console_typehere"),
                    "Disconnected-page failure published an infection or retired the live console");
            return;
        }
        command("run revelation", 40);
        const auto *computer = state.findComputer(address);
        require(!state.connected && !desktop.buttons().get("console_typehere") && !computer->running &&
                    computer->revelationVersion == 0.5f && computer->revelationDate == state.date && f.files().formatted() &&
                    state.plotInfections == std::optional{std::vector{address}} && state.plotInfectionAttempts == 1 &&
                    state.news->size() == 1 && computer->logs->entries().size() == 1 &&
                    computer->logs->entries().front().visible &&
                    computer->logs->entries().front().visible->type == 3,
                "Console infection and disconnect did not publish the same candidate");
        f.game.save(*f.shared->sessions, *f.shared->content);
        const auto saved = f.shared->sessions->load(state.profile, *f.shared->content);
        require(saved && saved->state.sameWorld(state), "Saved launch changed on reopen");
        auto recovery = f.game.prepareSecurityReset();
        f.game.commitSecurity(recovery);
        computer = state.findComputer(address);
        require(computer->running && computer->revelationVersion == 0.0f && computer->revelationDate == state.date &&
                    !f.files().formatted() && state.plotInfections->empty() && state.news->size() == 1,
                "Default offline recovery failed to clear the launched infection");
        return;
    }
    command("cd usr",10);command("delete",30);
    require(f.files().formatted()!=custom,"Desktop ignored selected USR decision");
    command("cd sys",10);command("delete",100);command("exit",10);
    require(bool(desktop.buttons().get(consoleId)),"Console exit did not return to Administration");
    click(consoleId);frames(10);command("shutdown",130);
    require(f.game.state()->connected&&f.game.state()->findComputer(address)->running,"Reopened Console retained SYS deletion flag");
    command("cd sys",10);command("delete",100);command("shutdown",160);
    require(!f.game.state()->connected&&!desktop.buttons().get("console_typehere"),"Failed boot did not disconnect through Desktop");
    require(!f.game.state()->findComputer(address)->running&&f.game.state()->news->empty(),
        "Paused game clock did not retain pending offline recovery");
    f.game.save(*f.shared->sessions,*f.shared->content);
    OnboardingProfile pendingProfile;require(f.shared->onboarding->load("Agent",pendingProfile).succeeded(),"Pending profile missing");
    const auto pending=f.shared->sessions->load(pendingProfile,*f.shared->content);
    require(pending&&!pending->state.findComputer(address)->running&&pending->state.news->empty()&&
        pending->state.findHost(address)->files->formatted()!=custom,"Saved pending shutdown changed deletion or report facts");
    const auto sweep=std::ranges::find(f.game.state()->worldSchedule->events,WorldEventKind::SecurityReset,&WorldEvent::kind);
    require(sweep!=f.game.state()->worldSchedule->events.end(),"Security sweep missing");
    f.game.state()->date=sweep->date+1;f.game.state()->worldNextUpdate=0;f.game.state()->speed=1;frame();
    require(f.game.state()->news && !f.game.state()->news->empty()&&f.game.state()->news->front().type==(custom?5:6),"Player shutdown did not produce full/partial destruction news");
    f.game.save(*f.shared->sessions,*f.shared->content);
    OnboardingProfile profile;require(f.shared->onboarding->load("Agent",profile).succeeded(),"Saved profile missing");
    const auto saved=f.shared->sessions->load(profile,*f.shared->content);require(saved&&saved->state.sameWorld(*f.game.state()),"Console journey save/reload changed world facts");
}
void selectedLaunchChecks(const fs::path &root, const fs::path &data, const fs::path &base, const fs::path &font) {
    phase = "selected console infection";
    for (const std::string_view pack : {"launch-custom", "launch-legacy-news", "launch-error"}) {
        Fixture f(root, data, base, font, std::string(pack), {.programs = true, .extraPack = pack});
        f.connect();
        auto &state = *f.game.state();
        state.plotInfectionAttempts = 10;
        const auto before = state;
        constexpr ConsoleRequest request{.action = ConsoleAction::Run, .directory = ConsoleDirectory::User, .program = "revelation"};
        if (pack == "launch-error") {
            bool rejected = false;
            try { (void)f.game.prepareConsole(request); }
            catch (const ScriptError &) { rejected = true; }
            require(rejected && state.sameWorld(before), "Late launch failure published staged infection or disconnect");
            continue;
        }
        if (pack == "launch-legacy-news") {
            auto command = f.game.prepareConsole(request);
            f.game.commitConsole(command);
            require(state.news->size() == 1, "The legacy launch host lost its report");
            const auto &headline = std::get<SessionText>(state.news->front().headline);
            require(headline.key == "hacker-elite:plot.launch.headline.first" && headline.arguments.empty(),
                    "The legacy provider's headline acquired company arguments");
            f.game.save(*f.shared->sessions, *f.shared->content);
            const auto saved = f.shared->sessions->load(state.profile, *f.shared->content);
            require(saved && saved->state.sameWorld(state), "The legacy headline failed to reopen");
            continue;
        }
        auto stale = f.game.prepareConsole(request);
        state.plotInfectionAttempts = 20;
        const auto changed = state;
        bool rejected = false;
        try { f.game.commitConsole(stale); }
        catch (const std::logic_error &) { rejected = true; }
        require(rejected && state.sameWorld(changed), "Stale launch overwrote a newer attempt count or connection");
        state.plotInfectionAttempts = before.plotInfectionAttempts;
        auto command = f.game.prepareConsole(request);
        require(command.outcome() == ConsoleOutcome::Disconnected && state.sameWorld(before),
                "Selected launch published before the disconnect candidate was accepted");
        f.game.commitConsole(command);
        require(!state.connected && state.plotInfectionAttempts == 11 && !state.plotInfections && state.news->empty() &&
                    state.findComputer(Test::companyInternal)->revelationVersion == 0.0f &&
                    f.files() == *before.findHost(Test::companyInternal)->files,
                "Selected resistance acquired a built-in infection, news or file change");
    }
}
void deliveryChecks(const fs::path &root, const fs::path &data, const fs::path &base, const fs::path &font) {
    phase = "scheduled program delivery";
    Fixture f(root, data, base, font, "delivery", {.extraPack = "program-delivery"});
    auto &game = f.game;
    auto &content = *f.shared->content;
    const auto schedule = [&](std::uint32_t scene) {
        auto &state = *game.state();
        state.setCampaignProgramVersion("revelation", 0.2f);
        state.worldSchedule->insertPlotScene(state.date - 1, {7, scene});
        state.worldNextUpdate = state.date - 1;
    };
    schedule(3);
    const auto beforeFailure = *game.state();
    bool rejected = false;
    try { (void)game.prepareWorldUpdate(); }
    catch (const ScriptError &) { rejected = true; }
    require(rejected && game.state()->sameWorld(beforeFailure), "A full delivery bank published a partial scene");

    auto &initial = *game.state();
    std::erase_if(initial.worldSchedule->events, [](const WorldEvent &event) { return event.kind == WorldEventKind::PlotScene; });
    schedule(1);
    const auto before = initial;
    auto stale = game.prepareWorldUpdate();
    ++initial.worldNextUpdate;
    const auto newer = initial;
    rejected = false;
    try { game.commitSecurity(stale); }
    catch (const std::logic_error &) { rejected = true; }
    require(rejected && initial.sameWorld(newer), "Stale delivery overwrote a newer world cursor");
    initial.worldNextUpdate = before.worldNextUpdate;
    auto change = game.prepareWorldUpdate();
    require(initial.sameWorld(before), "Program delivery prepared a live host or notice");
    game.commitSecurity(change);
    require(initial.hosts.size() == before.hosts.size() + 1 && initial.messages.size() == before.messages.size() + 1,
            "Program delivery omitted its generated host or notice");
    const auto address = initial.hosts.back().address;
    const auto grant = SessionCode{address, userIdAccessCode("collector", "field-test")};
    require(initial.messages.back().links == std::vector{address} && initial.messages.back().codes == std::vector{grant} &&
                std::ranges::find(initial.links, address) != initial.links.end() && std::ranges::find(initial.codes, grant) != initial.codes.end(),
            "Program delivery omitted the saved link or login grant");

    game.save(*f.shared->sessions, content);
    auto reopened = prepareSession(*f.shared->sessions, content, initial.profile, {}, {}, nullptr, f.shared->resources->reader());
    require(reopened.state()->sameWorld(initial), "Program delivery changed on reopen");
    game.publish(reopened, content);
    auto &state = *game.state();
    state.speed = 1;
    auto route = game.prepareConnection({"127.0.0.1", address}, true, content);
    game.commitConnection(route);
    const auto access = parseAccessCode(grant.value);
    require(access.has_value(), "Saved delivery login could not be read");
    auto login = game.prepareAuthentication(access->key, access->code);
    require(login.has_value(), "Saved delivery login could not authenticate");
    game.commitAuthentication(*login);
    require(game.permitsRemote(RemoteOperation::ListFiles), "Delivered file server did not permit access");

    const FileData program{"Faith", 2, 3, 0, 0, 1.5f, 10};
    const auto *bank = &*state.findHost(address)->files;
    const auto *file = bank->atMemory(0);
    require(file && file->data == program, "Delivered program lost its executable metadata");
    const auto fileId = file->id;
    GatewayDefinitions definitions;
    definitions.load(*f.shared->resources);
    const auto copier = game.runInstalledSoftware("File_Copier", 1, content, "en", &definitions);
    require(copier.has_value(), "Could not launch the installed File Copier");
    auto view = std::make_shared<CopierView>();
    game.attachFileCopier(*copier, view);
    game.tasks()->select(*copier);
    auto source = game.prepareRemoteFileTarget(FileSelection{fileId, 0, FileTargetPosition{15, 140}});
    game.commitFileTarget(source);
    waitForCopier(f, *copier, FileCopierPhase::Destination);
    const auto slot = state.gateway.files.findPlacement(program);
    require(slot.has_value(), "Gateway could not fit a copied program");
    auto destination = game.prepareGatewayFileTarget({{}, *slot});
    game.commitFileTarget(destination);
    require(state.gateway.files.atMemory(*slot) && state.gateway.files.atMemory(*slot)->data == program && bank->find(fileId),
            "File Copier lost the delivered program or changed its source");

    const auto sequel = std::ranges::find(state.worldSchedule->events, WorldEventKind::PlotScene, &WorldEvent::kind);
    require(sequel != state.worldSchedule->events.end(), "Program delivery lost its successor scene");
    state.date = sequel->date + 1;
    state.worldNextUpdate = state.date - 1;
    const auto hostCount = state.hosts.size();
    const auto random = state.randomSeed;
    auto refresh = game.prepareWorldUpdate();
    require(bank->find(fileId), "Prepared replacement changed the live delivery bank");
    game.commitSecurity(refresh);
    const auto *replacement = bank->atMemory(0);
    require(state.hosts.size() == hostCount && state.randomSeed == random && &*state.findHost(address)->files == bank &&
                bank->formatted() && !bank->find(fileId) && replacement && replacement->data.version == 2.25f,
            "The successor failed to reuse and replace the existing delivery server");

    state.progress.emplace();
    schedule(4);
    const auto beforeOffers = state;
    auto offered = game.prepareWorldUpdate();
    game.commitSecurity(offered);
    const auto offer = std::ranges::find_if(state.missionBoard->offers, [](const auto &row) {
        return row.mission.specialMission == 16;
    });
    require(offer != state.missionBoard->offers.end() && offer->minimumRating == 2 && offer->acceptRating == -1 &&
                offer->mission.contactTerms && offer->mission.contactTerms->maximumPayment == 640 &&
                offer->mission.links == std::vector<std::string>{Test::companyInternal, address} &&
                offer->mission.codes == std::vector{grant} && state.hosts.size() == hostCount &&
                state.links == beforeOffers.links && state.codes == beforeOffers.codes,
            "The replacement scene lost its offer terms, existing server or deferred access grants");
    schedule(5);
    const auto beforeExpiry = state;
    auto expired = game.prepareWorldUpdate();
    game.commitSecurity(expired);
    require(std::ranges::none_of(state.missionBoard->offers, [](const auto &row) { return row.mission.specialMission == 16; }) &&
                state.missions == beforeExpiry.missions && state.progress == beforeExpiry.progress && state.account == beforeExpiry.account,
            "Selected board expiry changed assigned objectives, completion or payment");
    schedule(6);
    auto dataDelivery = game.prepareWorldUpdate();
    game.commitSecurity(dataDelivery);
    const auto dataAssignment = std::ranges::find(state.missions, std::optional<std::uint32_t>{20}, &SessionMission::specialMission);
    require(dataAssignment != state.missions.end() && dataAssignment->payment == 370 && dataAssignment->codes == std::vector{grant} &&
                dataAssignment->details.arguments.at("login") == MessageArgument{std::string("collector")} &&
                std::ranges::any_of(state.findHost(Test::companyInternal)->files->entries(), [](const auto &file) {
                    return file && file->data == FileData{"Fixture Company research", 1, 4, 7, 0, 1.0f, 0};
                }), "The replacement scene lost its authored data, credential or assignment");
    schedule(7);
    auto credentialedDelivery = game.prepareWorldUpdate();
    game.commitSecurity(credentialedDelivery);
    const auto credentialed = std::ranges::find_if(state.missionBoard->offers, [](const auto &row) { return row.mission.specialMission == 21; });
    require(credentialed != state.missionBoard->offers.end() && credentialed->mission.payment == 440 &&
                credentialed->mission.codes == std::vector{grant} &&
                credentialed->mission.details.arguments.at("login") == MessageArgument{std::string("collector")} &&
                std::ranges::any_of(state.findHost(address)->files->entries(), [](const auto &file) {
                    return file && file->data == FileData{"Second program", 2, 4, 0, 0, 1.0f, 0};
                }), "The replacement scene could not continue after an optional deposit failed");
    schedule(8);
    const auto beforeReport = state.missions;
    auto report = game.prepareWorldUpdate();
    game.commitSecurity(report);
    require(state.missions == beforeReport && state.news && std::ranges::any_of(*state.news, [](const auto &row) {
                const auto *headline = std::get_if<SessionText>(&row.headline);
                return headline && headline->key == "org.example.flow:subject";
            }), "The replacement scene could not query its own target and publish its own outcome");
    auto repeated = state;
    (void)runPlotScene(content, repeated, *repeated.worldSchedule, {7, 10}, {});
    require(repeated.missions.size() == state.missions.size() + 2,
            "The replacement scene did not issue both program assignments");
    const auto &first = repeated.missions[state.missions.size()];
    const auto &second = repeated.missions.back();
    require(first.specialMission == 16 && second.specialMission == 16 && first.id != second.id &&
                first.codes == std::vector{grant} && second.codes == std::vector{grant} &&
                first.details.arguments.at("login") == MessageArgument{std::string("collector")} &&
                second.details.arguments.at("password") == MessageArgument{std::string("field-test")} &&
                first.contactTerms && first.contactTerms->maximumPayment == 750 &&
                second.contactTerms && second.contactTerms->maximumPayment == 850,
            "Contact terms did not attach to their distinct program assignments");

    auto personalized = state;
    (void)runPlotScene(content, personalized, *personalized.worldSchedule, {7, 11}, {});
    require(personalized.missions.size() == state.missions.size() + 2,
            "The replacement scene did not append a second personalized assignment");
    const auto &original = personalized.missions[state.missions.size()];
    const auto &repeat = personalized.missions.back();
    const MessageArguments briefing{{"player", state.profile.registration.name}, {"contact", "internal@Fixture.net"}};
    require(original.specialMission == 17 && repeat.specialMission == 17 && original.id != repeat.id &&
                original.payment == 600 && repeat.payment == 750 &&
                original.details.arguments == briefing && repeat.details.arguments == briefing,
            "The repeated assignment did not preserve each briefing and payment");

    auto credentialedPair = state;
    (void)runPlotScene(content, credentialedPair, *credentialedPair.worldSchedule, {7, 12}, {});
    require(credentialedPair.missions.size() == state.missions.size() + 2,
            "The replacement scene did not append a second credentialed assignment");
    const auto &fileServerMission = credentialedPair.missions[state.missions.size()];
    const auto &fileServerRepeat = credentialedPair.missions.back();
    const SessionCode repairGrant{address, userIdAccessCode("collector", "repair-test")};
    require(fileServerMission.specialMission == 19 && fileServerRepeat.specialMission == 19 &&
                fileServerMission.id != fileServerRepeat.id &&
                fileServerMission.codes == std::vector{grant} && fileServerRepeat.codes == std::vector{repairGrant} &&
                fileServerRepeat.details.arguments.at("password") == MessageArgument{std::string("repair-test")} &&
                std::ranges::find(credentialedPair.codes, grant) == credentialedPair.codes.end() &&
                std::ranges::find(credentialedPair.codes, repairGrant) != credentialedPair.codes.end(),
            "The two assignments lost their own grants or the remembered code did not follow the last grant");

    auto personPair = state;
    const std::string personName = "Fixture resident";
    personPair.population = SessionPopulation{2,
        {{1, personName, Test::companyPublic, Test::companyInternal, Test::companyPublic, 33, 1, 2, true, {}}}, {}};
    std::ranges::find(personPair.companyWorld->computers, Test::companyPublic, &SessionComputer::address)->name =
        personName + "'s Personal Computer";
    (void)runPlotScene(content, personPair, *personPair.worldSchedule, {7, 13}, {});
    require(personPair.missions.size() == state.missions.size() + 2,
            "The replacement scene did not append a second person assignment");
    const auto &firstPerson = personPair.missions[state.missions.size()];
    const auto &secondPerson = personPair.missions.back();
    require(firstPerson.specialMission == 22 && secondPerson.specialMission == 22 && firstPerson.id != secondPerson.id &&
                firstPerson.links == std::vector<std::string>{Test::companyInternal, Test::companyPublic} &&
                secondPerson.links == std::vector<std::string>{address, Test::companyPublic} &&
                firstPerson.codes.empty() && secondPerson.codes.empty() &&
                firstPerson.details.arguments.at("target") == MessageArgument{std::string(Test::companyInternal)} &&
                secondPerson.details.arguments.at("target") == MessageArgument{address} &&
                secondPerson.details.arguments.at("person") == MessageArgument{personName},
            "The replacement scene lost a person assignment's destinations or briefing");

    auto followups = state;
    (void)runPlotScene(content, followups, *followups.worldSchedule, {7, 14}, {});
    require(followups.missions.size() == state.missions.size() + 2,
            "The replacement scene did not append both direct assignments");
    const auto &firstFollowup = followups.missions[state.missions.size()];
    const auto &secondFollowup = followups.missions.back();
    require(firstFollowup.specialMission == 23 && secondFollowup.specialMission == 23 &&
                firstFollowup.id != secondFollowup.id && firstFollowup.payment == 600 && secondFollowup.payment == 750 &&
                followups.links == state.links && followups.codes == state.codes,
            "Repeatable scene assignment lost its payment or granted access");

    auto captured = state;
    const auto offline = std::ranges::find(captured.companyWorld->computers, address, &SessionComputer::address);
    offline->running = false;
    (void)runPlotScene(content, captured, *captured.worldSchedule, {7, 9}, {});
    const auto *reused = captured.findComputer(address);
    require(reused && !reused->running && reused->records.first("Name", "offline") && captured.speed == 2 &&
                captured.findHost(address)->files->formatted() &&
                captured.findHost(address)->files->atMemory(0)->data == FileData{"Offline program", 2, 3, 0, 0, 1.0f, 10},
            "The replacement could not equip an offline File Server or set campaign speed");
}
} // namespace
#ifdef _WIN32
int wmain(int argc,wchar_t **argv) {
#else
int main(int argc,char **argv) {
#endif
    try {
        if(argc!=5)return 2;
        require(SDL_Init(SDL_INIT_VIDEO),"SDL initialization failed");struct Quit{~Quit(){SDL_Quit();}}quit;
        std::unique_ptr<SDL_Window,decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("Console",1024,768,SDL_WINDOW_HIDDEN),SDL_DestroyWindow);
        require(bool(window),"Window creation failed");std::unique_ptr<SDL_Renderer,decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(),nullptr),SDL_DestroyRenderer);
        require(bool(renderer),"Renderer creation failed");Json native;std::ifstream(fs::path(argv[3])/"console-native.json")>>native;
        pageChecks(*renderer,argv[3],argv[1],argv[2],argv[4],native);
        programChecks(*renderer,argv[3],argv[1],argv[2],argv[4]);
        cleanupChecks(*renderer,argv[3],argv[1],argv[2],argv[4]);
        outbreakTickChecks(argv[3],argv[1],argv[2],argv[4]);
        outbreakDeadlineChecks(*renderer, argv[3], argv[1], argv[2], argv[4]);
        outbreakVictoryChecks(*renderer,argv[3],argv[1],argv[2],argv[4]);
        unalignedAftermathChecks(argv[3],argv[1],argv[2],argv[4]);
        tracerChecks(*renderer,argv[3],argv[1],argv[2],argv[4]);
        launchChecks(argv[3],argv[1],argv[2],argv[4]);
        selectedLaunchChecks(argv[3],argv[1],argv[2],argv[4]);
        deliveryChecks(argv[3],argv[1],argv[2],argv[4]);
        desktopChecks(*renderer,argv[3],argv[1],argv[2],argv[4]);
        desktopChecks(*renderer,argv[3],argv[1],argv[2],argv[4],{.custom=true});
        desktopChecks(*renderer,argv[3],argv[1],argv[2],argv[4],{.bad=true});
        desktopChecks(*renderer,argv[3],argv[1],argv[2],argv[4],{.test=true});
        desktopChecks(*renderer,argv[3],argv[1],argv[2],argv[4],{.programs=true});
        desktopChecks(*renderer,argv[3],argv[1],argv[2],argv[4],{.programs=true,.extraPack="bad-disconnect"});
        desktopChecks(*renderer,argv[3],argv[1],argv[2],argv[4],{.programs=true,.faithAtReset=true});
        std::cout<<"Native console rows, timing, cancellation, selected effects, Desktop navigation, news and saves passed\n";return 0;
    }catch(const std::exception &why){std::cerr<<phase<<": "<<why.what()<<'\n';return 1;}
}
