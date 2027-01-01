// SPDX-License-Identifier: GPL-3.0-or-later
#include "scheduled_event_fixture.h"
#include "session_record_frame.h"
#include "desktop_input.h"
#include "app/frontend.h"
#include "game/bank_robbery_admission.h"
#include "game/session_creation.h"
#include "game/company_world.h"
#include "game/plot.h"
#include "game/terminal_session.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include "financial_world_fixture.h"
#include <SDL3/SDL_main.h>
#include <algorithm>
#include <bit>
#include <ranges>
#include <fstream>
#include <iostream>
#include <map>

namespace {
using namespace HackerElite;
namespace fs=std::filesystem;
std::string stage="initialization";
void require(bool value,const char *why) { if (!value) throw std::runtime_error(why); }
template<class F> void rejects(F operation) {
    try { operation(); } catch (const std::exception &e) {
        require(std::string_view(e.what()).find("private-seizure-error")==std::string_view::npos,"Private seizure error escaped");
        return;
    }
    throw std::runtime_error("Expected seizure publication rejection");
}
auto files(const fs::path &home) {
    std::map<fs::path,std::vector<std::uint8_t>> result;
    for (const auto &p:fs::directory_iterator(home)) if(p.is_regular_file())
        result[p.path().filename()]=Detail::readFile(p.path(),4*1024*1024);
    return result;
}
void checkpoint(const fs::path &home,OnboardingProfile &profile) {
    fs::create_directory(home); profile.stage=OnboardingProfile::Stage::GatewaySelected;
    OnboardingProfiles saved(home);
    require(saved.create(profile).succeeded() && saved.complete(profile).succeeded(),"Checkpoint setup failed");
    profile.stage=OnboardingProfile::Stage::GatewayConnected;
}
void kernel(const fs::path &root,const IcuData &icu,const fs::path &base) {
    const auto content=ContentSet::load({base},&icu);
    const auto selected=[&](std::string_view key){return ContentSet::load({base,root/key},&icu);};
    const auto script = Detail::readFile(root / "ending.lua", maxScriptSourceBytes);
    ScriptProgram clock(std::string(script.begin(), script.end()), "ending.lua", {});
    const auto checkSpeed = [&](const fs::path &home, const SessionState &state) {
        const std::array<ScriptValue, 3> args{home.filename().string(), std::int64_t(state.speed),
                                              state.obituary.has_value()};
        clock.invoke("check_speed", args);
    };
    enum class Scenario { Default, Declined, Failure, Forced };
    const auto exercise=[&](const ContentSet &rules,const fs::path &home,Scenario scenario) {
        const bool declined=scenario==Scenario::Declined, failed=scenario==Scenario::Failure;
        stage=home.filename().string();
        OnboardingProfile profile{{"Agent","ending-private-key"},{3,true},
            OnboardingProfile::Stage::GatewayConnected,captureOnboardingIdentity(rules)};
        checkpoint(home,profile);
        auto seed=createSession(rules,profile,{594,315,std::vector<std::uint8_t>(594*315*4,255)},SessionRandom(12345));
        Test::addFinancialWorld(seed);
        seed.companyWorld->companies.front().administrator="";
        seed.gateway.instanceId=7; seed.gateway.proximity=INT32_MAX; seed.gateway.definitionValue=15000;
        seed.progress=SessionProgress{3,4,5}; seed.bootComplete=true; seed.speed=1;
        seed.worldSchedule.emplace();
        seed.worldSchedule->missionDueEnabled = false;
        seed.loanInterestNext = seed.date + 1000;
        seed.worldSchedule->insertPack(*seed.loanInterestNext, Test::basePackEvent("loan-interest"));
        const auto payload=[&](std::string name,std::int32_t id) {
            return GatewaySeizureEventData{std::move(name),id,seed.missions.front().description};
        };
        auto warning=payload("Unresolved warning target",INT32_MIN); warning.wrappedDate=seed.date+1;
        seed.worldSchedule->insertSeizure(WorldEventKind::GatewaySeizureWarning,seed.date-2,warning);
        seed.worldSchedule->insertSeizure(WorldEventKind::GatewaySeizure,seed.date-2,payload(seed.population->people.front().name,7));
        const auto id=scenario==Scenario::Forced?8:7;
        seed.worldSchedule->insertSeizure(WorldEventKind::GatewaySeizure,seed.date-1,payload("PLAYER",id));
        seed.worldSchedule->insertSeizure(WorldEventKind::GatewaySeizureWarning,seed.date-1,warning);
        auto last=payload("PLAYER",id);
        last.reason={"hacker-elite:session.initialize","hacker-elite:session.mail.welcome.from",{}};
        seed.worldSchedule->insertSeizure(WorldEventKind::GatewaySeizure,seed.date-1,last);
        warning.wrappedDate = seed.date + 60;
        seed.worldSchedule->insertSeizure(WorldEventKind::GatewaySeizureWarning, seed.date, warning);
        seed.worldSchedule->insertSeizure(WorldEventKind::GatewaySeizure, *warning.wrappedDate, last);
        seed.worldNextUpdate = 0;
        const auto seizureEvents = [](const WorldSchedule &queue) {
            auto events = queue.events;
            std::erase_if(events, [](const auto &event) { return !event.seizure; });
            return events;
        };
        const auto savedEvents = seizureEvents(*seed.worldSchedule);
        SessionStorage storage(home);
        storage.save(seed, rules);
        if (failed) {
            const auto saved = storage.load(profile, rules);
            require(saved.has_value(), "Could not write the historical seizure fixture");
            Test::writeLegacyAttachedRows(home / ("Agent.state" + std::to_string(saved->slot)), saved->record, "seizure");
        }
        const auto disk = files(home);
        auto opening = prepareSession(storage, rules, profile, {});
        require(seizureEvents(*opening.state()->worldSchedule) == savedEvents && files(home) == disk,
                "Restore changed the seizure queue or wrote the profile");
        GameSession game;
        game.publish(opening, rules);
        auto &state = *game.state();
        auto keptEvents = savedEvents;
        std::erase_if(keptEvents, [&](const auto &event) { return event.date < state.date; });
        const auto before=encodeSessionRecord(state,rules);
        if (failed) {
            rejects([&]{game.prepareWorldUpdate();});
            require(encodeSessionRecord(state,rules)==before && files(home)==disk,"Late rule failure published earlier warning or ending");
            auto restored = prepareSession(storage, content, profile, {});
            require(seizureEvents(*restored.state()->worldSchedule) == savedEvents,
                    "Rejected resolution lost its saved warning or seizure");
            GameSession retry;
            retry.publish(restored, content);
            auto terminal = retry.prepareWorldUpdate();
            retry.completeTerminal(terminal, storage, content);
            const auto saved = storage.load(profile, content);
            const auto proximity = std::bit_cast<std::int32_t>(std::uint32_t(INT32_MAX) + 4u);
            require(saved && saved->state.obituary && saved->state.gateway.proximity == proximity &&
                        seizureEvents(*saved->state.worldSchedule) == keptEvents,
                    "Retried resolution did not save the due effects and retained events together");
            return;
        }
        if (!declined) {
            const auto originalQueue = *state.worldSchedule;
            state.worldSchedule->insertPack(state.date-1, Test::basePackEvent("npc-dispatch"));
            const auto blocked=encodeSessionRecord(state,rules);
            rejects([&]{game.prepareWorldUpdate();});
            require(encodeSessionRecord(state,rules)==blocked && files(home)==disk,
                    "Later unsupported event published an earlier fatal result");
            state.worldSchedule = originalQueue;
        }
        auto change=game.prepareWorldUpdate();
        require(encodeSessionRecord(state,rules)==before && files(home)==disk,"Seizure preparation published early");
        if (scenario == Scenario::Default) {
            for (const std::string_view handler : {"seizure-handler-legacy", "seizure-handler-explicit"}) {
                const auto replacement = selected(handler);
                auto restored = prepareSession(storage, replacement, profile, {});
                GameSession replay;
                replay.publish(restored, replacement);
                auto pending = replay.prepareWorldUpdate();
                auto comparable = pending.state();
                require(comparable.obituary && change.state().obituary &&
                        formatSessionText(replacement, "en", comparable.obituary->reason) ==
                            formatSessionText(rules, "en", change.state().obituary->reason),
                        "Legacy seizure handler rendered a different disavowal reason");
                comparable.obituary->reason.behavior = change.state().obituary->reason.behavior;
                require(comparable.sameWorld(change.state()), "Legacy seizure handlers diverged on the saved tie");
                require(files(home) == disk, "Replacement seizure handler wrote the checkpoint");
            }

            const auto source = Detail::readFile(root / "gateway_seizure_dispatch.lua", maxScriptSourceBytes);
            bool worldUnchanged = false, saveUnchanged = false;
            using enum ScriptKind;
            std::optional<SessionState> replayed;
            ScriptProgram scenario(std::string(source.begin(), source.end()), "gateway_seizure_dispatch.lua", {
                {"replay", {String}, Nil, [&](auto args) -> ScriptValue {
                    const auto replacement = selected(std::get<std::string>(args[0]));
                    auto restored = prepareSession(storage, replacement, profile, {});
                    GameSession replay;
                    replay.publish(restored, replacement);
                    auto pending = replay.prepareWorldUpdate();
                    replay.commitSecurity(pending);
                    replayed = *replay.state();
                    saveUnchanged = files(home) == disk;
                    return {};
                }},
                {"proximity", {}, Integer, [&](auto) { return std::int64_t(replayed.value().gateway.proximity.value()); }},
                {"speed", {}, Integer, [&](auto) { return std::int64_t(replayed.value().speed); }},
                {"terminal", {}, Boolean, [&](auto) { return replayed.value().obituary.has_value(); }},
                {"pending_unchanged", {}, Boolean, [&](auto) {
                    return seizureEvents(replayed.value().worldSchedule.value()) == keptEvents;
                }},
                {"mail_unchanged", {}, Boolean, [&](auto) { return replayed.value().mail == state.mail; }},
                {"random_unchanged", {}, Boolean, [&](auto) { return replayed.value().randomSeed == state.randomSeed; }},
                {"prepare", {String, String}, String, [&](auto args) -> ScriptValue {
                    const auto &handler = std::get<std::string>(args[0]);
                    const auto &fault = std::get<std::string>(args[1]);
                    const auto replacement = selected(handler);
                    auto restored = prepareSession(storage, replacement, profile, {});
                    GameSession replay;
                    replay.publish(restored, replacement);
                    auto &live = *replay.state();
                    if (!fault.empty()) {
                        auto events = live.worldSchedule->events | std::views::reverse;
                        const auto warning = fault == "warning";
                        const auto entry = std::ranges::find_if(events, [&](const WorldEvent &event) {
                            return event.date < live.date && isGatewaySeizureEvent(event) &&
                                   isGatewaySeizureWarningEvent(event) == warning;
                        });
                        require(entry != events.end() && entry->pack && entry->seizure, "Missing due seizure event");
                        if (fault == "missing-subject") {
                            entry->seizure->name = "Unresolved terminal target";
                        } else {
                            entry->pack->owner = "org.example.flow";
                            entry->pack->name = "copied-seizure";
                            entry->seizure.reset();
                        }
                    }
                    const auto snapshot = encodeSessionRecord(live, replacement);
                    std::string result;
                    try {
                        (void)replay.prepareWorldUpdate();
                    } catch (const std::runtime_error &error) {
                        if (handler == "clock-invalid") {
                            const std::array<ScriptValue, 1> details{std::string(error.what())};
                            clock.invoke("reject_speed", details);
                        }
                        result = dynamic_cast<const ScriptError *>(&error) ? "script-error" : "host-error";
                    }
                    worldUnchanged = encodeSessionRecord(live, replacement) == snapshot;
                    saveUnchanged = files(home) == disk;
                    return result;
                }},
                {"world_unchanged", {}, Boolean, [&](auto) { return worldUnchanged; }},
                {"save_unchanged", {}, Boolean, [&](auto) { return saveUnchanged; }},
            });
            scenario.invoke("run");
        }
        const auto expected=std::bit_cast<std::int32_t>(std::uint32_t(INT32_MAX)+std::uint32_t(declined?-6:4));
        require(change.state().gateway.proximity==expected,"Warning lookup, ID guard, order or wrapping differs");
        require(seizureEvents(*change.state().worldSchedule) == keptEvents,
                "Dispatch consumed exact-date or future seizure events");
        checkSpeed(home, change.state());
        if (declined) {
            game.commitSecurity(change);
            checkSpeed(home, state);
            require(state.gateway.proximity == expected && files(home) == disk,
                    "Nonterminal update lost its effects or wrote the profile");
            return;
        }
        require(change.state().obituary->highSecurityHacks==0,
                "Due same-ID seizure omitted canonical ending or stopped before later due warning");
        const auto captured=*change.state().obituary;
        require(captured.reason.key=="hacker-elite:seizure.disavowed.reason" && captured.date==state.date &&
                    std::get<std::string>(captured.reason.arguments.at("reason"))=="Uplink public access system",
                "Repeated seizure reason or processing date differs");
        rejects([&]{game.commitSecurity(change);});
        state.account.balance+=1;
        rejects([&]{game.completeTerminal(change,storage,rules);});
        state.account.balance-=1;
        require(files(home)==disk,"Stale terminal command touched storage");
        fs::create_directory(home/"Agent.state1");
        rejects([&]{game.completeTerminal(change,storage,rules);});
        fs::remove(home/"Agent.state1");
        require(encodeSessionRecord(state,rules)==before && files(home)==disk,"Failed terminal save changed live world or saved ending");
        const auto revision=game.revision();
        game.completeTerminal(change,storage,rules);
        checkSpeed(home, state);
        require(game.revision()!=revision && state.obituary==captured && state.gateway.proximity==expected &&
                    encodeSessionRecord(state,rules)==storage.load(profile,rules)->record,"Terminal save and accepted candidate differ");
        const auto frozen=encodeSessionRecord(state,rules);
        game.updateClock(900000); game.updateTasks([]{return 900000u;},{});
        require(encodeSessionRecord(state,rules)==frozen,"Terminal state advanced clock or tasks");
        rejects([&]{game.prepareWorldUpdate();});
        rejects([&]{game.completeTerminal(change,storage,rules);});
        require(prepareTerminalSession(storage,rules,profile)->obituary()==captured,"Saved terminal route reevaluated result");
        game.reset();
    };
    exercise(content,root/"kernel-default",Scenario::Default);
    const auto declined=selected("declined"); exercise(declined,root/"kernel-custom",Scenario::Declined);
    const auto customClock = ContentSet::load({base, root / "declined", root / "clock-custom"}, &icu);
    exercise(customClock, root / "kernel-custom-clock", Scenario::Declined);
    const auto failed=selected("failure"); exercise(failed,root/"kernel-failure",Scenario::Failure);
    const auto forced=selected("forced"); exercise(forced,root/"kernel-forced",Scenario::Forced);
    struct EscapeScenario { bool terminal=false, custom=false, failure=false; };
    const auto escape=[&](const ContentSet &rules,const fs::path &home,EscapeScenario scenario) {
        const auto [terminal,custom,failure]=scenario;
        stage=home.filename().string();
        OnboardingProfile profile{{"Agent","ending-private-key"},{3,true},
            OnboardingProfile::Stage::GatewayConnected,captureOnboardingIdentity(rules)};
        checkpoint(home,profile);
        auto seed=createSession(rules,profile,{594,315,std::vector<std::uint8_t>(594*315*4,255)},SessionRandom(12345));
        Test::addFinancialWorld(seed);seed.companyWorld->companies.front().administrator="";
        seed.gateway.instanceId=7;seed.gateway.proximity=0;seed.gateway.definitionValue=15000;
        seed.progress=SessionProgress{3,4,5};seed.bootComplete=true;seed.speed=1;
        SessionStorage storage(home);storage.save(seed,rules);
        auto opening=prepareSession(storage,rules,profile,{});GameSession game;game.publish(opening,rules);
        auto &state=*game.state();
        state.uplinkRating=5;state.neuromancerRating=5;state.creditRating=9;
        state.mail->uplinkScore=35;state.mail->neuromancerScore=0;
        state.worldSchedule->events.clear();state.worldSchedule->missionDueEnabled=false;state.loanInterestNext=state.date+1000;
        state.worldSchedule->insertPack(*state.loanInterestNext, Test::basePackEvent("loan-interest"));
        GatewaySeizureEventData fatal{"PLAYER",7,state.missions.front().description};
        auto escaped=fatal;escaped.gatewayId=6;
        if(terminal) state.worldSchedule->insertSeizure(WorldEventKind::GatewaySeizure,state.date-2,fatal);
        state.worldSchedule->insertSeizure(WorldEventKind::GatewaySeizure,state.date-1,escaped);
        state.worldNextUpdate=0;
        const auto before=encodeSessionRecord(state,rules);const auto disk=files(home);
        if(failure) {
            rejects([&]{game.prepareWorldUpdate();});
            require(encodeSessionRecord(state,rules)==before && files(home)==disk,"Failed escape published scores, mail, ending or removed event");
            return;
        }
        auto change=game.prepareWorldUpdate();const auto &after=change.state();
        require(encodeSessionRecord(state,rules)==before && files(home)==disk,"Escape preparation published early");
        require(after.mail->uplinkScore==(custom?77:5) && after.mail->neuromancerScore==(custom?-9:150) &&
            after.uplinkRating==(custom?6u:2u) && after.neuromancerRating==(custom?4u:7u) &&
            after.creditRating==(custom?11u:9u),"Escape ignored selected mail policy or score order");
        require(after.messages.size()==state.messages.size()+(custom?0u:3u) && after.account==state.account &&
            after.missions==state.missions && after.gateway==state.gateway && after.randomSeed==state.randomSeed,
            "Escape changed unrelated world state or omitted notices");
        if(terminal) {
            require(after.obituary && after.obituary->uplink==5 && after.obituary->neuromancer==5,
                "Escape reevaluated an already frozen obituary");
            auto repeated=fatal;repeated.reason={"hacker-elite:session.initialize","hacker-elite:session.mail.welcome.from",{}};
            state.worldSchedule->insertSeizure(WorldEventKind::GatewaySeizure,state.date-1,repeated);
            auto final=game.prepareWorldUpdate();
            require(final.state().obituary && final.state().obituary->uplink==2 && final.state().obituary->neuromancer==7,
                "Later explicit fatal call did not recapture escaped scores");
            game.completeTerminal(final,storage,rules);
        } else {
            state.account.balance+=1;rejects([&]{game.commitSecurity(change);});state.account.balance-=1;
            game.commitSecurity(change);storage.save(state,rules);
        }
        const auto saved=storage.load(profile,rules);
        require(saved && saved->state.mail->uplinkScore==(custom?77:5) &&
            saved->state.mail->neuromancerScore==(custom?-9:150) && saved->state.messages==state.messages,
            "Escape ratings or ordered notices were not saved");
    };
    escape(content,root/"escape-live",{});
    const auto legacyEscape = selected("seizure-handler-explicit");
    escape(legacyEscape, root / "escape-legacy", {});
    escape(content,root/"escape-terminal",{.terminal=true});
    const auto customMail=selected("escape-mail-custom");escape(customMail,root/"escape-custom-live",{.custom=true});
    const auto failedMail=selected("escape-mail-error");escape(failedMail,root/"escape-failed-live",{.terminal=true,.failure=true});
    const auto oldMail=selected("escape-mail-v8");escape(oldMail,root/"escape-old-live",{.failure=true});

}
void run(const fs::path &root,const fs::path &data,const fs::path &base,const fs::path &fallback) {
    require(SDL_Init(SDL_INIT_VIDEO),"SDL startup failed");
    struct Sdl { ~Sdl(){SDL_Quit();} } sdl;
    std::unique_ptr<SDL_Window,decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("Seizure ending",1024,768,0),SDL_DestroyWindow);
    std::unique_ptr<SDL_Renderer,decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(),nullptr),SDL_DestroyRenderer);
    require(window && renderer,"SDL renderer failed");
    std::vector<std::string> args{"test","--login","macos",root.string(),data.string(),base.string(),"--profiles",(root/"active").string(),"--fallback",fallback.string()};
    std::vector<char *> argv; for(auto &s:args) argv.push_back(s.data());
    auto shared=loadCatalogLogin(int(argv.size()),argv.data(),1);
    kernel(root,shared->data,base);
    stage = "interstitial";
    const auto script = Detail::readFile(root / "ending.lua", 65536);
    const auto brief = ContentSet::load({base, root / "brief-ending"}, &shared->data);
    const auto timing = [&](std::string variant, ViewForm::Model model) {
        const auto kind = variant == "loss" ? TerminalScreen::Kind::GatewayLoss : TerminalScreen::Kind::FatalEnding;
        TerminalScreen screen(*renderer, *shared, kind, std::move(model));
        screen.form.startTimers(1750);
        screen.draw();
        using enum ScriptKind;
        using Args = std::span<const ScriptValue>;
        const auto number = [](const ScriptValue &value) { return std::get<std::int64_t>(value); };
        const auto control = [&](Args a) { return screen.buttons.get(std::get<std::string>(a[0])); };
        ScriptProgram suite(std::string(script.begin(), script.end()), "ending.lua", {
            {"animating", {}, Boolean, [&](Args) { return screen.animating(); }},
            {"exists", {String}, Boolean, [&](Args a) { return bool(control(a)); }},
            {"slots", {Boolean}, Nil, [&](Args a) -> ScriptValue {
                QuicksaveSlots slots;
                slots[1] = QuicksaveInfo{};
                if (std::get<bool>(a[0])) slots[0] = QuicksaveInfo{86400, 946684800};
                screen.setQuicksaves(slots);
                return {};
            }},
            {"tooltip", {String}, String, [&](Args a) {
                const auto button = control(a);
                require(bool(button), "Missing recovery control");
                return button->tooltip;
            }},
            {"select", {String}, Integer, [&](Args a) {
                screen.buttons.activate(std::get<std::string>(a[0]));
                const auto request = screen.takeQuicksaveRequest();
                return std::int64_t(request ? request->slot + 1 : 0);
            }},
            {"caption", {String}, String, [&](Args a) {
                const auto button = control(a);
                require(bool(button), "Missing ending caption");
                return button->caption;
            }},
            {"at", {String, Integer, Integer, Integer, Integer}, Boolean, [&](Args a) {
                const auto button = control(a);
                return button && button->bounds.x == number(a[1]) && button->bounds.y == number(a[2]) &&
                       button->bounds.w == number(a[3]) && button->bounds.h == number(a[4]);
            }},
            {"update", {Integer}, Nil, [&](Args a) -> ScriptValue {
                screen.update(number(a[0]));
                require(!screen.messages.visible(), "Ending update failed");
                return {};
            }},
            {"reload", {Integer}, Nil, [&](Args a) -> ScriptValue {
                screen.reload(brief, number(a[0]));
                return {};
            }}
        });
        const std::array<ScriptValue, 1> args{variant};
        std::get<std::monostate>(suite.invoke("run", args));
        if (variant != "ordinary") return;
        screen.draw();
        std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> picture(
            SDL_RenderReadPixels(renderer.get(), nullptr), SDL_DestroySurface);
        require(picture && SDL_SaveBMP(picture.get(), (root / "disavowed-ready.bmp").string().c_str()),
                "Interstitial capture failed");
    };
    const SessionText ordinary{"hacker-elite:world.gateway-seizure", "hacker-elite:seizure.disavowed.reason", {}};
    for (const auto variant : {"ordinary", "late", "reload", "slots"})
        timing(variant, TerminalScreen::liveEnding(*shared, "ending", &ordinary, false, 100));
    timing("loss", TerminalScreen::liveEnding(*shared, "gateway.loss", nullptr, false, 100));
    for (const auto key : {"hacker-elite:plot.revelation-victory.ending", "hacker-elite:plot.revelation-deadline.arc-defeat"}) {
        const SessionText reason{std::string(plotSceneTarget), key, {}};
        timing("campaign", TerminalScreen::liveEnding(*shared, "ending", &reason, false, 100));
    }
    enum class LiveEnding {
        Seizure, Robbery, CustomCampaign, ArcDefeat, GrandTour, ReleaseBeforeDeadline,
        DefeatThenVictory, VictoryThenDefeat, PairedVictory
    };
    struct EndingCase { LiveEnding ending; const char *agent; };
    constexpr EndingCase endings[]{
        {LiveEnding::Seizure, "EndingAgent"},
        {LiveEnding::Robbery, "RobberyAgent"},
        {LiveEnding::CustomCampaign, "CampaignAgent"},
        {LiveEnding::ArcDefeat, "ArcDefeatAgent"},
        {LiveEnding::GrandTour, "GrandTourAgent"},
        {LiveEnding::ReleaseBeforeDeadline, "ReleaseAgent"},
        {LiveEnding::DefeatThenVictory, "DefeatThenVictory"},
        {LiveEnding::VictoryThenDefeat, "VictoryThenDefeat"},
        {LiveEnding::PairedVictory, "PairedVictory"},
    };
    for (const auto &[ending, agent] : endings) {
        const bool robbery = ending == LiveEnding::Robbery;
        const bool custom = ending == LiveEnding::CustomCampaign;
        const bool releaseBeforeDeadline = ending == LiveEnding::ReleaseBeforeDeadline;
        const bool arcDefeat = ending == LiveEnding::ArcDefeat || releaseBeforeDeadline;
        const bool tied = ending == LiveEnding::DefeatThenVictory || ending == LiveEnding::VictoryThenDefeat;
        const bool paired = ending == LiveEnding::PairedVictory;
        const bool victoryLast = ending == LiveEnding::GrandTour || ending == LiveEnding::DefeatThenVictory || paired;
        const bool settlesGrandTour = victoryLast || ending == LiveEnding::VictoryThenDefeat;
        const bool campaign = custom || arcDefeat || settlesGrandTour;
        const auto select = [&](std::vector<fs::path> packs) {
            shared->content = std::make_unique<const ContentSet>(ContentSet::load(std::move(packs), &shared->data));
        };
        if (custom) select({base, root / "campaign-ending"});
        else select({base});
        stage = std::string("live ending for ") + agent;
        OnboardingProfile profile{{agent,"ending-private-key"},{3,true},
            OnboardingProfile::Stage::GatewayConnected,captureOnboardingIdentity(*shared->content)};
        auto temporary=profile; temporary.stage=OnboardingProfile::Stage::GatewaySelected;
        require(shared->onboarding->create(temporary).succeeded() && shared->onboarding->complete(temporary).succeeded(),"Live ending checkpoint failed");
        const auto read=shared->resources->reader();
        const CompanyWorldSource source{[&]{return loadSessionMask(*shared->content, *shared->resources,true);},[&](std::string_view key){return read.read(key);}};
        auto opening=prepareSession(*shared->sessions,*shared->content,profile,[&](auto cancellation){
            return createSession(*shared->content,profile,source.mask(),SessionRandom(12345),cancellation,SessionCreationFacts::PendingWorld);
        },{},&source,read);
        GameSession seed; seed.publish(opening,*shared->content);
        seed.state()->bootComplete=true; seed.state()->speed=1; seed.state()->worldNextUpdate=0;
        std::optional<SessionState> recoverySnapshot;
        std::optional<SessionState> pendingSeizure;
        if (ending == LiveEnding::Seizure) recoverySnapshot.emplace(*seed.state());
        const auto legalPerson = seed.state()->population->people.front().id;
        seed.state()->worldSchedule->insertLegal(shootingEventName,seed.state()->date-2,
            {seed.state()->population->people.front().name,seed.state()->missions.front().description,{},{}});
        std::optional<PlotScene> terminalScene;
        std::optional<std::uint32_t> releaseDeadline;
        std::int64_t grandTourAward = 0;
        std::int32_t grandTourDifficulty = 0;
        if (robbery) {
            auto &state=*seed.state();
            bool found=false;
            for (auto &bank:state.financial->banks) {
                for (const auto &account:bank.accounts.entries()) if(std::holds_alternative<OwnedFinancialAccount>(account.value)) {
                    const BankTransferSubmission request{{bank.host,std::to_string(account.number)},
                        {state.account.bank,std::to_string(state.account.number)},500};
                    bank.accounts.appendLog(account.number,{state.date-100,"unknown","Captured actor",6,0,
                        {request.destination.bank+" "+request.destination.account,"500",{}}});
                    queueBankRobberyAttempt(*state.worldSchedule, state.date - 1, {request, state.date - 120});
                    found=true; break;
                }
                if(found) break;
            }
            require(found,"Live robbery fixture has no source account");
        } else if (campaign) {
            auto &state = *seed.state();
            auto &schedule = *state.worldSchedule;
            if (!custom) {
                state.campaignState.set(baseCampaignOwner, campaignFactionKey, -1);
                (void)runPlotScene(*shared->content, state, schedule, {5, 2}, source);
                if (paired) (void)runPlotScene(*shared->content, state, schedule, {5, 2}, source);
                unsigned assignments = 0;
                for (const auto &mission : state.missions) {
                    if (mission.specialMission != 9) continue;
                    ++assignments;
                    grandTourAward += mission.payment;
                    grandTourDifficulty += mission.difficulty;
                }
                require(assignments == (paired ? 2u : 1u), "ARC launch did not issue expected GrandTour assignments");
                if (paired) state.mail->neuromancerScore = 100;
                if (ending == LiveEnding::GrandTour) {
                    const auto created = createOpeningSession(*shared->content, profile, source.mask(), SessionRandom(99), {});
                    require(created.state.winningCodeMask == 0x524ce84bu, "New game produced the wrong GrandTour mask");
                    state.winningCodeMask = created.state.winningCodeMask;
                } else {
                    state.winningCodeMask = 0x78563412u;
                }
            }
            terminalScene = custom ? PlotScene{7, 2} : PlotScene{5, victoryLast ? 7u : 6u};
            std::erase_if(schedule.events, [](const auto &event) { return isPlotSceneEvent(event); });
            if (tied)
                schedule.insertPlotScene(state.date - 1, {5, victoryLast ? 6u : 7u});
            schedule.insertPlotScene(state.date - 1, *terminalScene);
            if (paired) {
                schedule.insertPlotScene(state.date - 1, *terminalScene);
                schedule.insertPlotScene(state.date - 1, *terminalScene);
            }
            if (tied || releaseBeforeDeadline || paired)
                state.campaignState.set(baseCampaignOwner, "revelation-released", 1);
            if (releaseBeforeDeadline) {
                releaseDeadline = state.date + 9;
                schedule.insertPlotScene(*releaseDeadline, {5, 7});
            }
        } else {
            seed.state()->worldSchedule->insertSeizure(WorldEventKind::GatewaySeizure,seed.state()->date-1,
                {"PLAYER",*seed.state()->gateway.instanceId,seed.state()->missions.front().description});
            pendingSeizure.emplace(*seed.state());
        }
        const auto initialBalance = seed.state()->account.balance;
        const auto initialAwards = seed.state()->progress->legacySpecialMask();
        const auto initialUplink = seed.state()->mail->uplinkScore;
        seed.save(*shared->sessions,*shared->content); seed.reset();
        const auto login=[&](Frontend &front) {
            require(front.login()->input.replace("userid_name",profile.registration.name) && front.login()->input.replace("userid_code","irrelevant"),"Login fields failed");
            SDL_Event event{}; event.type=SDL_EVENT_KEY_DOWN; event.key.key=SDLK_RETURN; event.key.windowID=SDL_GetWindowID(window.get()); front.event(event,100);
        };
        if (custom) {
            select({base, root / "campaign-ending-error"});
            {
                Frontend front(*window, *renderer, *shared, 0);
                login(front);
                require(front.desktop() && front.session(), "Campaign failure fixture did not restore Desktop");
                const auto before = *front.session();
                const auto saved = files(root / "active");
                front.update(100);
                require(front.desktop() && front.session()->sameWorld(before) && files(root / "active") == saved,
                        "A failing scene published the campaign ending or reward");
            }
            select({base, root / "campaign-ending", root / "bad-ending-route"});
            {
                Frontend front(*window, *renderer, *shared, 0);
                login(front);
                require(front.desktop() && front.session(), "Invalid ending route fixture did not restore Desktop");
                const auto before = *front.session();
                const auto saved = files(root / "active");
                front.update(100);
                require(front.desktop() && front.session()->sameWorld(before) && files(root / "active") == saved,
                        "An unregistered ending route changed the live world or saved the ending");
            }
            select({base, root / "campaign-ending"});
        }
        {
            Frontend front(*window,*renderer,*shared,0); login(front);
            require(front.desktop() && front.session(),"Ending fixture did not restore Desktop");
            const auto old=files(root/"active");
            const auto npcBefore=front.session()->npcWorld;
            const auto pendingBefore=front.session()->worldSchedule;
            const auto icon=root/"graphics/mainmenu/exitgame_c.tif", heldIcon=root/"exitgame_c.held";
            fs::rename(icon,heldIcon);
            front.update(100);
            require(front.desktop() && front.session() && !front.session()->obituary && front.session()->npcWorld==npcBefore &&
                    front.session()->worldSchedule==pendingBefore && files(root/"active")==old,
                    "Failed ending presentation retired Desktop or changed slots");
            fs::rename(heldIcon,icon);
            const auto slot=root/("active/"+profile.registration.name+".state0"), held=root/("active/"+profile.registration.name+".held");
            fs::rename(slot,held); fs::create_directory(slot);
            const auto blocked=files(root/"active");
            front.update(100);
            require(front.desktop() && front.session() && !front.session()->obituary && front.session()->npcWorld==npcBefore &&
                    front.session()->worldSchedule==pendingBefore && files(root/"active")==blocked,
                    "Failed ending save retired Desktop or changed slots");
            fs::remove(slot); fs::rename(held,slot);
            require(files(root/"active")==old,"Terminal save failure altered protected slots");
        }
        const auto old=files(root/"active");
        SessionObituary captured{};
        {
            Frontend front(*window,*renderer,*shared,0); login(front); front.update(100);
            require(front.disavowed() && !front.desktop() && !front.session() && !front.obituary(),"Live ending did not retire to its interstitial");
            require(front.disavowed()->buttons.get("disavowed")->caption == " " &&
                        !front.disavowed()->buttons.get("disavowed_mainmenu"),
                    "Live interstitial did not start blank");
            const auto stored=shared->sessions->load(profile,*shared->content);
            require(stored && stored->state.obituary && files(root/"active")!=old,"Live ending was not saved before presentation");
            require(stored->state.actorFacts(PersonActor{legalPerson})->status==2,
                    "Terminal publication omitted the earlier legal status");
            captured=*stored->state.obituary;
            if(robbery) require(captured.reason.key=="hacker-elite:bank.robbery.disavowed.reason",
                    "Live robbery used another terminal reason");
            const auto saved=files(root/"active");
            front.update(100000); front.update(104000);
            SDL_Rect endingBounds{};
            if (campaign) {
                const bool showsVictory = victoryLast || releaseBeforeDeadline || tied;
                endingBounds = custom ? SDL_Rect{248, 210, 528, 300}
                    : showsVictory ? SDL_Rect{180, 130, 450, 350} : SDL_Rect{120, 130, 450, 200};
                const auto body = front.disavowed()->buttons.get("disavowed");
                require(body && SDL_RectsEqual(&body->bounds, &endingBounds),
                        "Campaign outcome selected the wrong presentation or narrative bounds");
                const auto reason = custom ? "org.example.flow:ending"
                    : victoryLast ? "hacker-elite:plot.revelation-victory.ending"
                                : "hacker-elite:plot.revelation-deadline.arc-defeat";
                const auto finalAwards = initialAwards | (custom ? 1 << 10 : settlesGrandTour ? 1 << 9 : 0);
                const auto finalBalance = initialBalance + (custom ? 250 : settlesGrandTour ? grandTourAward : 0);
                require(captured.reason.key == reason && captured.specialMissions == finalAwards &&
                            stored->state.account.balance == finalBalance && stored->state.plotPhase == terminalScene &&
                            stored->state.speed == 0,
                        "Campaign ending lost its settlement, phase or captured report");
                const auto &victory = stored->state.plotVictory;
                if (custom)
                    require(victory && !victory->code && victory->description.key == "org.example.flow:award",
                            "Custom victory lost its saved award");
                if (settlesGrandTour) {
                    const auto expected = ending == LiveEnding::GrandTour
                        ? "ARCBOLIAABLANFEBHBH" : "ARCEHGEBKDBFEDKAHAC";
                    require(victory && victory->code == expected &&
                                victory->description.key == "hacker-elite:plot.revelation-victory.description",
                            "GrandTour presentation lost its saved victory");
                }
                if (arcDefeat)
                    require(!victory && stored->state.campaignState.get(baseCampaignOwner, campaignRecoveryGateKey) == 1,
                            "ARC defeat persisted the wrong outcome");
                if (releaseBeforeDeadline) {
                    const auto &state = stored->state;
                    require(state.worldSchedule &&
                            std::ranges::any_of(state.worldSchedule->events, [&](const auto &event) {
                                return event.date == *releaseDeadline && event.plotScene() == PlotScene{5, 7};
                            }) && std::ranges::any_of(state.missions, [](const auto &mission) {
                                return mission.specialMission == 9;
                            }), "The ARC defeat ran or removed the pending victory");
                }
                if (tied) {
                    const auto &state = stored->state;
                    require(state.campaignState.get(baseCampaignOwner, campaignRecoveryGateKey) == 1 && state.worldSchedule &&
                            std::ranges::none_of(state.worldSchedule->events, [](const auto &event) {
                                return event.plotScene() == PlotScene{5, 6} || event.plotScene() == PlotScene{5, 7};
                            }) && std::ranges::none_of(state.missions, [](const auto &mission) {
                                return mission.specialMission == 9;
                            }), "The tied endings left a pending callback or assignment, or skipped the recovery gate");
                }
                if (paired) {
                    const auto &state = stored->state;
                    require(state.mail->uplinkScore == initialUplink + grandTourDifficulty &&
                            state.mail->neuromancerScore == 100 - grandTourDifficulty &&
                            std::ranges::none_of(state.missions, [](const auto &mission) { return mission.specialMission == 9; }) &&
                            state.worldSchedule && std::ranges::none_of(state.worldSchedule->events, [](const auto &event) {
                                return event.plotScene() == PlotScene{5, 7};
                            }),
                            "Paired victories lost an award, assigned contact or due event");
                }
                const auto narrativeKey = (releaseBeforeDeadline || tied)
                    ? "hacker-elite:plot.revelation-victory.ending" : reason;
                const auto narrative = shared->content->catalogs().lookup(shared->locale, narrativeKey).message.text;
                require(front.disavowed()->buttons.get("disavowed")->caption == narrative &&
                            !front.disavowed()->buttons.get("disavowed_mainmenu"),
                        "Campaign ending lost its authored message or exact Return boundary");
            }
            front.update(105000); front.draw(0);
            if (campaign) {
                const SDL_Rect textArea{endingBounds.x, endingBounds.y, endingBounds.w, 50};
                std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> pixels(
                    SDL_RenderReadPixels(renderer.get(), &textArea), SDL_DestroySurface);
                const auto foreground = shared->assets->theme.color("DefaultText").rgb();
                bool drawn = false;
                require(bool(pixels), "Campaign ending pixel read failed");
                for (int y = 0; y < pixels->h && !drawn; ++y)
                    for (int x = 0; x < pixels->w && !drawn; ++x) {
                        Uint8 r, g, b, a;
                        require(SDL_ReadSurfacePixel(pixels.get(), x, y, &r, &g, &b, &a), "Campaign ending pixel inspection failed");
                        drawn = r == foreground.r && g == foreground.g && b == foreground.b && a == 255;
                    }
                require(drawn, "Campaign ending did not draw its narrative");
            }
            auto button=front.disavowed()->buttons.get("disavowed_mainmenu"); require(bool(button),"Live Return is missing");
            float x,y; SDL_RenderCoordinatesToWindow(renderer.get(),float(button->bounds.x+2),float(button->bounds.y+2),&x,&y);
            for(auto type:{SDL_EVENT_MOUSE_BUTTON_DOWN,SDL_EVENT_MOUSE_BUTTON_UP}) {
                SDL_Event event{};event.type=type;event.button.windowID=SDL_GetWindowID(window.get());event.button.button=SDL_BUTTON_LEFT;event.button.x=x;event.button.y=y;front.event(event,105001);
            }
            require(front.login() && !front.disavowed() && !front.session() && files(root/"active")==saved,"Return opened report automatically or rewrote the terminal slot");
        }
        select({base, root / "failed-rules"});
        {
            const auto saved=files(root/"active");
            Frontend front(*window,*renderer,*shared,0); login(front);
            require(front.obituary() && !front.session() && !front.disavowed() && files(root/"active")==saved,"Reloaded ending activated gameplay or entered the live interstitial");
            require(!front.obituary()->buttons.get("recovery_quicksave 0"), "Report without quicksaves showed recovery controls");
            require(prepareTerminalSession(*shared->sessions,*shared->content,profile)->obituary()==captured,"Saved statistics changed under failing providers");
        }
        if (recoverySnapshot) {
            stage = "terminal quicksave recovery";
            select({base, root / "deferred-report"});
            auto &storage = *shared->sessions;
            const auto &content = *shared->content;
            storage.saveQuicksave(0, {}, *recoverySnapshot, content);
            storage.saveQuicksave(4, {}, *recoverySnapshot, content);
            const auto click = [&](Frontend &front, ButtonManager &buttons, std::string_view id) {
                const auto control = buttons.get(id);
                require(bool(control), "Missing terminal recovery control");
                SDL_Event event{};
                event.type = SDL_EVENT_MOUSE_BUTTON_UP;
                event.button.windowID = SDL_GetWindowID(window.get());
                event.button.button = SDL_BUTTON_LEFT;
                require(SDL_RenderCoordinatesToWindow(renderer.get(), control->bounds.x + 7, control->bounds.y + 7,
                    &event.button.x, &event.button.y), "Could not map terminal recovery control");
                front.event(event, 101);
            };
            const auto reload = [&](Frontend &front, std::string_view pack, std::string_view extra = {}) {
                shared->developmentPacks = {base, root / pack};
                if (!extra.empty()) shared->developmentPacks.push_back(root / extra);
                SDL_Event event{};
                event.type = SDL_EVENT_KEY_DOWN;
                event.key.windowID = SDL_GetWindowID(window.get());
                event.key.key = SDLK_F5;
                front.event(event, 100);
                shared->developmentPacks.clear();
            };
            const auto checkRecovered = [&](const Frontend &front, std::uint32_t generation) {
                require(front.desktop() && !front.obituary() && !front.disavowed() && front.session() &&
                            !front.session()->obituary && front.session()->date == recoverySnapshot->date &&
                            !front.session()->connected && front.session()->generation == generation &&
                            front.session()->profile == profile,
                        "Terminal quickload did not recover the same agent at the saved date");
            };
            {
                Frontend front(*window, *renderer, *shared, 0);
                const auto before = files(root / "active");
                login(front);
                require(front.login() && front.login()->controls.messages.visible() && !front.obituary() &&
                            !front.session() && files(root / "active") == before,
                        "A deferred report replaced Login or wrote the terminal record");
                login(front);
                require(front.obituary() && front.obituary()->buttons.get("recovery_quicksave 0") &&
                            !front.session() && files(root / "active") == before,
                        "Report retry did not open the saved score and recovery controls intact");
                const auto terminal = storage.load(profile, content)->state.generation;
                const auto primary = files(root / "active");
                auto &report = *front.obituary();
                reload(front, "short-report");
                require(report.buttons.get("footer") && !report.buttons.get("obituary_mainmenu"),
                        "Replacement report did not cover the footer");
                click(front, report.buttons, "recovery_quicksave 1");
                require(front.obituary() && !front.session() && !report.messages.visible(), "An empty slot acted on the report");
                const auto slots = storage.quicksaves(profile);
                storage.deleteQuicksave(4, slots[4].value(), profile, content);
                click(front, report.buttons, "recovery_quicksave 4");
                require(front.obituary() && !front.session() && !report.messages.errorReference().empty() &&
                            files(root / "active") == primary,
                        "A stale slot retired the report or changed the primary save");
                click(front, report.buttons, "msgbox_close");
                reload(front, "broken-slots");
                require(report.messages.visible() && report.buttons.get("footer") &&
                            report.buttons.get("recovery_quicksave 0") && !report.buttons.get("restore"),
                        "Failed slot reload replaced the report or its recovery controls");
                click(front, report.buttons, "msgbox_close");
                reload(front, "moved-slots");
                require(report.buttons.get("restore") && !report.buttons.get("recovery_quicksave 0"),
                        "Reload kept the old slot layout");
                click(front, report.buttons, "unavailable");
                require(front.obituary() && !front.session() && !report.messages.visible(),
                        "Replacement recovered an empty slot");
                click(front, report.buttons, "invalid");
                require(front.obituary() && report.messages.visible() && files(root / "active") == primary,
                        "Out-of-range slot bypassed recovery validation");
                click(front, report.buttons, "msgbox_close");
                click(front, report.buttons, "restore");
                checkRecovered(front, terminal);
                require(files(root / "active") == primary, "Recovery rewrote the retired report before a normal save");
                click(front, front.desktop()->buttons(), "hud_mainmenu");
                auto resumed = storage.load(profile, content);
                require(front.login() && resumed && !resumed->state.obituary && resumed->state.generation == terminal + 1,
                        "Normal logoff could not save the recovered agent");
                pendingSeizure->generation = resumed->state.generation;
                storage.save(*pendingSeizure, content);
            }
            std::optional<StoredSession> defaultEnding;
            storage.saveQuicksave(4, {}, *recoverySnapshot, content);
            {
                Frontend front(*window, *renderer, *shared, 0);
                login(front);
                front.update(100);
                require(front.disavowed() && !front.session(), "Live terminal fixture did not retire the agent");
                defaultEnding = storage.load(profile, content);
                require(defaultEnding.has_value(), "Missing reference live ending");
                const auto terminal = defaultEnding->state.generation;
                const auto current = storage.quicksaves(profile);
                using enum ScriptKind;
                using Args = std::span<const ScriptValue>;
                Test::Scenario::Snapshots<std::shared_ptr<Button>> controls;
                auto &terminalScreen = *front.disavowed();
                ScriptProgram suite(std::string(script.begin(), script.end()), "ending.lua", {
                    {"control", {String}, Integer, [&](Args a) {
                        const auto button = terminalScreen.buttons.get(std::get<std::string>(a[0]));
                        return button ? controls.capture(button) : std::int64_t(0);
                    }},
                    {"reload", {String, String}, Nil, [&](Args a) -> ScriptValue {
                        reload(front, std::get<std::string>(a[0]), std::get<std::string>(a[1]));
                        return {};
                    }},
                    {"caption", {String}, String, [&](Args a) {
                        const auto button = terminalScreen.buttons.get(std::get<std::string>(a[0]));
                        return button ? button->caption : std::string{};
                    }},
                    {"click", {String}, Nil, [&](Args a) -> ScriptValue {
                        click(front, terminalScreen.buttons, std::get<std::string>(a[0]));
                        return {};
                    }},
                    {"update", {Integer}, Nil, [&](Args a) -> ScriptValue {
                        front.update(std::uint32_t(std::get<std::int64_t>(a[0])));
                        return {};
                    }},
                    {"activate_retired", {Integer}, Nil, [&](Args a) -> ScriptValue {
                        const std::array selected{controls.at(std::get<std::int64_t>(a[0]))};
                        require(!terminalScreen.buttons.contains(selected.front()), "Recovery control is still registered");
                        ButtonManager detached;
                        ButtonManager::Replacement attachment(detached, {});
                        attachment.attach(selected);
                        attachment.commit();
                        detached.activate(selected.front()->id());
                        return {};
                    }},
                    {"modal", {}, Boolean, [&](Args) { return terminalScreen.messages.visible(); }},
                    {"recovery_error", {}, Boolean, [&](Args) {
                        return !terminalScreen.messages.errorReference().empty();
                    }},
                    {"ended", {}, Boolean, [&](Args) { return front.disavowed() && !front.session(); }},
                    {"delete_quicksave", {Integer}, Nil, [&](Args a) -> ScriptValue {
                        const auto slot = std::uint32_t(std::get<std::int64_t>(a[0]));
                        storage.deleteQuicksave(slot, current.at(slot).value(), profile, content);
                        return {};
                    }},
                    {"same_primary", {}, Boolean, [&](Args) {
                        const auto saved = storage.load(profile, content);
                        return saved && saved->record == defaultEnding->record;
                    }},
                });
                suite.invoke("reload_recovery", {});
                checkRecovered(front, terminal);
            }
            pendingSeizure->generation = defaultEnding->state.generation;
            storage.save(*pendingSeizure, content);
            const auto generation = pendingSeizure->generation;
            const auto slots = storage.quicksaves(profile);
            select({base, root / "hidden-ending-recovery"});
            {
                Frontend front(*window, *renderer, *shared, 0);
                login(front);
                front.update(100);
                const auto saved = storage.load(profile, *shared->content);
                using enum ScriptKind;
                using Args = std::span<const ScriptValue>;
                ScriptProgram suite(std::string(script.begin(), script.end()), "ending.lua", {
                    {"ended", {}, Boolean, [&](Args) {
                        return front.disavowed() && !front.desktop() && !front.session();
                    }},
                    {"exists", {String}, Boolean, [&](Args a) {
                        return front.disavowed() && bool(front.disavowed()->buttons.get(std::get<std::string>(a[0])));
                    }},
                    {"same_outcome", {}, Boolean, [&](Args) {
                        return saved && saved->state.generation == generation + 1 &&
                               saved->state.sameWorld(defaultEnding->state);
                    }},
                    {"same_slots", {}, Boolean, [&](Args) { return storage.quicksaves(profile) == slots; }},
                    {"update", {Integer}, Nil, [&](Args a) -> ScriptValue {
                        front.update(std::uint32_t(std::get<std::int64_t>(a[0])));
                        return {};
                    }},
                });
                suite.invoke("hidden_recovery", {});
                require(saved.has_value(), "Missing hidden live ending");
                reload(front, "brief-ending");
                click(front, front.disavowed()->buttons, "recovery_quicksave 0");
                checkRecovered(front, saved->state.generation);
            }
        }
    }
    std::cout<<"Seizure, robbery and campaign endings, save rollback, timed Return and frozen reload passed\n";
}
}
int main(int argc,char **argv) {
    try {require(argc==5,"Expected ROOT DATA BASE FALLBACK");run(argv[1],argv[2],argv[3],argv[4]);return 0;}
    catch(const std::exception &error){std::cerr<<stage<<": "<<error.what()<<'\n';return 1;}
}
