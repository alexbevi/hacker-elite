// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/phone_presentation.h"
#include "app/timed_form_session.h"
#include "app/desktop.h"
#include "app/voice_analysis_page.h"
#include "company_world_fixture.h"
#include "file_bank_fixture.h"
#include "debug/log.h"
#include "desktop_input.h"
#include "resources/detail.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include <SDL3/SDL_main.h>
#include <algorithm>
#include <iostream>

namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
constexpr auto phoneAddress = "10.20.30.42";
std::string stage;
void require(bool ok, const std::string &why) { if (!ok) throw std::runtime_error(stage + ": " + why); }
void check(bool ok) { if (!ok) throw std::runtime_error(SDL_GetError()); }
std::string path(const fs::path &p) { const auto s = p.u8string(); return {s.begin(), s.end()}; }
template<class F> void rejects(F action) {
    try { action(); } catch (const std::exception &why) {
        require(std::string_view(why.what()).find("analyser-private-marker") == std::string_view::npos, "Private error leaked");
        return;
    }
    throw std::runtime_error(stage + ": expected rejection");
}
struct Commit final : VoiceAnalyserCommit {
    std::function<void()> operation;
    explicit Commit(std::function<void()> f) : operation(std::move(f)) {}
    bool current() const noexcept override { return true; }
    void publish() noexcept override { operation(); }
};
struct View final : VoiceAnalyserPresentation {
    bool visible = true;
    double now = .75;
    std::optional<VoicePhoneObservation> input;
    std::optional<VoiceAnalyserChange> last;
    std::function<void()> preflight;
    bool active() const noexcept override { return visible; }
    double time() const override { return now; }
    std::optional<VoicePhoneObservation> phone() const override { return input; }
    std::unique_ptr<VoiceAnalyserCommit> prepare(const VoiceAnalyserChange &change) override {
        auto copy = change;
        if (preflight) preflight();
        return std::make_unique<Commit>([this, copy = std::move(copy)]() mutable { last = std::move(copy); });
    }
};
struct Fixture {
    std::unique_ptr<CatalogLoginData> shared;
    GameSession game;
    GatewayDefinitions definitions;
    std::string program;
    std::uint32_t cpu = 0;
    Fixture(const fs::path &root, const fs::path &data, const fs::path &base, const fs::path &font,
            std::string name, float version = 2, std::string extra = {}, bool restore = false)
        : program(extra == "voice-launch" ? "Voice_Studio" : "Voice_Analyser") {
        stage = name;
        const auto home = root / (name + "-profiles");
        fs::create_directory(home);
        std::vector<std::string> args{"test", "--login", "macos", path(root), path(data), path(base),
            "--profiles", path(home), "--fallback", path(font)};
        if (!extra.empty()) args.insert(args.end(), {"--pack", path(root / extra)});
        std::vector<char *> argv; for (auto &a : args) argv.push_back(a.data());
        shared = loadCatalogLogin(argv.size(), argv.data(), 1);
        OnboardingProfile profile{{"Agent", "analyser-private-marker"}, {3, true},
            OnboardingProfile::Stage::GatewaySelected, captureOnboardingIdentity(*shared->content)};
        if (restore) require(shared->onboarding->load("Agent", profile).succeeded(), "Cannot restore profile");
        else {
            require(shared->onboarding->create(profile).succeeded() && shared->onboarding->complete(profile).succeeded(), "Cannot create profile");
            profile.stage = OnboardingProfile::Stage::GatewayConnected;
        }
        auto opening = prepareSession(*shared->sessions, *shared->content, profile, [&](ScriptCancellation token) {
            auto s = createSession(*shared->content, profile, {594,315,std::vector<std::uint8_t>(594*315*4,255)}, SessionRandom(42), token);
            Test::addCompanyWorld(s);
            if(name.starts_with("child")) {
                s.companyWorld->computers[1].cypherDifficulty=300;
                s.companyWorld->computers[1].highSecurity=std::vector<SessionSecurityChallenge>{
                    {SecurityChallengeKind::Password,10},{SecurityChallengeKind::Voice,10},{SecurityChallengeKind::Cypher,10}};
            }
            s.gateway.memory = 128;
            Test::resizeBank(s.gateway.files, 128);
            s.companyWorld->companies[0].administrator = "Speaker";
            s.companyWorld->companies[0].managingDirector = "Speaker";
            s.companyWorld->companies.push_back({"Speaker", {}, {}, 0,0,0,0,false,"Unlisted","Unlisted"});
            s.companyWorld->computers.push_back({phoneAddress, "Phone", "Speaker", {32,0,1,{}},0,true,true,{}});
            auto host = *s.findHost(Test::companyPublic); host.address = phoneAddress; host.location = {300,100};
            s.hosts.push_back(std::move(host));
            s.population = SessionPopulation{8, {{7,"Speaker",Test::companyPublic,Test::companyInternal,phoneAddress,30,0,2,true,{}}}, {}};
            s.npcWorld = SessionNpcWorld{0, {{7,0,{},{},{}}}};
            s.links.push_back(phoneAddress);
            require(s.gateway.files.insert({program,2,version >= 2 ? 5 : 4,0,0,version,10}).has_value(), "Cannot install fixture software");
            return s;
        }, {}, nullptr, shared->resources->reader());
        game.publish(opening, *shared->content);
        game.state()->bootComplete = true; game.state()->speed = 1;
        definitions.load(*shared->resources);
    }
    auto record() const { return encodeSessionRecord(*game.state(), *shared->content); }
    TaskHandle launch(float version = 2) {
        const auto h = game.runInstalledSoftware(program, version, *shared->content, "en", &definitions);
        require(h.has_value(), "Installed analyser rejected"); return *h;
    }
    void connect(std::string address = phoneAddress) {
        const bool connected = !address.empty();
        auto change = game.prepareConnection(address.empty() ? std::vector<std::string>{"127.0.0.1"}
            : std::vector<std::string>{"127.0.0.1",std::move(address)}, connected, *shared->content);
        game.commitConnection(change);
    }
    void step() { cpu += 100; game.updateTasks([&] { return cpu; }); }
    void select(TaskHandle h) { game.tasks()->select(h); }
    SessionFileTarget gatewayTarget(TaskHandle h, std::int32_t memory) {
        select(h); const auto *file = game.state()->gateway.files.atMemory(memory);
        return game.prepareGatewayFileTarget({file ? std::optional(file->id) : std::nullopt,memory,{}});
    }
    std::int32_t addSample(std::string title = std::string(phoneAddress)+" ignored suffix", int type = 2) {
        auto &b = game.state()->gateway.files;
        const auto id = b.insert({std::move(title),type,5,9,8,17,0}); require(id.has_value(), "Cannot insert sample source");
        for (std::size_t i=0;i<b.entries().size();++i) if(b.entries()[i] && b.entries()[i]->id==id) return b.memoryIndex(i);
        throw std::runtime_error("Sample source is missing");
    }
};
void ready(Fixture &f, TaskHandle h, const std::shared_ptr<View> &view, double analysisDeadline = 6000) {
    f.connect(); view->input = VoicePhoneObservation{phoneAddress, VoicePhoneObservation::Stage::Speaking};
    f.step(); require(f.game.voiceAnalyser(h)->phase == VoiceAnalyserPhase::Recording, "Speaking did not start recording");
    view->now = 1000.75; view->input->stage = VoicePhoneObservation::Stage::HungUp;
    f.step(); require(f.game.voiceAnalyser(h)->deadline == analysisDeadline, "Analysis deadline differs");
    view->now = analysisDeadline; f.step(); require(f.game.voiceAnalyser(h)->phase == VoiceAnalyserPhase::Analysing, "Analysis comparison not strict");
    view->now = analysisDeadline + .25; f.step(); require(f.game.voiceAnalyser(h)->phase == VoiceAnalyserPhase::Ready, "Overdue analysis did not complete");
}
void phaseTiming(Fixture &f, std::string_view provider) {
    const auto task = f.launch();
    auto view = std::make_shared<View>();
    f.game.attachVoiceAnalyser(task, view);
    if (provider == "voice-invalid-analysis") {
        f.connect();
        view->input = VoicePhoneObservation{phoneAddress, VoicePhoneObservation::Stage::Speaking};
        f.step();
        const auto before = f.record();
        view->input->stage = VoicePhoneObservation::Stage::HungUp;
        view->now = 1000.75;
        bool prepared = false;
        view->preflight = [&] { prepared = true; };
        rejects([&] { f.step(); });
        require(!prepared && !f.game.voiceAnalyser(task) && view->last->state.phase == VoiceAnalyserPhase::Recording &&
                    f.record() == before, "Invalid analysis timing published its candidate");
        return;
    }

    const bool custom = provider == "voice-phase-timing";
    ready(f, task, view, custom ? 2200 : 6000);
    const auto before = f.record();
    const auto readyState = *f.game.voiceAnalyser(task);
    view->now = readyState.observedTime + .5;
    if (!custom) {
        bool prepared = false;
        view->preflight = [&] { prepared = true; };
        rejects([&] { f.game.playVoiceAnalyser(task); });
        require(!prepared && *f.game.voiceAnalyser(task) == readyState && f.record() == before,
                "Invalid playback timing published its candidate");
        return;
    }

    f.game.playVoiceAnalyser(task);
    const auto deadline = f.game.voiceAnalyser(task)->deadline;
    require(deadline == 5600 && view->last->playback == VoicePlaybackAction::Start,
            "Selected playback deadline was not used");
    view->now = deadline;
    f.step();
    require(f.game.voiceAnalyser(task)->phase == VoiceAnalyserPhase::Playing, "Selected playback ended at equality");
    view->now = deadline + .25;
    f.step();
    require(f.game.voiceAnalyser(task)->phase == VoiceAnalyserPhase::Ready &&
                view->last->playback == VoicePlaybackAction::Finish && f.record() == before,
            "Selected playback did not finish at its deadline");
}

void phaseCompletion(Fixture &f) {
    using enum VoiceAnalyserPhase;
    const auto task = f.launch();
    auto view = std::make_shared<View>();
    f.game.attachVoiceAnalyser(task, view);
    ready(f, task, view);

    f.game.playVoiceAnalyser(task);
    const auto deadline = f.game.voiceAnalyser(task)->deadline;
    view->now = deadline - .25;
    f.step();
    require(f.game.voiceAnalyser(task)->phase == Playing &&
                view->last->playback == VoicePlaybackAction::None,
            "Replacement completed playback early");
    view->now = deadline;
    f.step();
    require(f.game.voiceAnalyser(task)->phase == Ready && f.game.voiceAnalyser(task)->deadline == 0 &&
                view->last->playback == VoicePlaybackAction::Finish,
            "Replacement did not complete playback at equality");
    f.step();
    require(view->last->playback == VoicePlaybackAction::None, "Replacement finished playback twice");
}

void storedTickRoute(Fixture &f) {
    using enum VoiceAnalyserPhase;
    stage = "stored tick route";
    const auto task = f.launch();
    auto view = std::make_shared<View>();
    f.game.attachVoiceAnalyser(task, view);
    ready(f, task, view);
    auto store = f.gatewayTarget(task, -1);
    require(bool(store.bankAfter()), "Recording placement was not prepared");
    f.game.commitFileTarget(store);
    const auto sample = f.game.voiceAnalyser(task)->sample;
    const auto before = f.record();

    const auto checkTick = [&](double now, VoiceAnalyserPhase expected) {
        view->now = now;
        f.step();
        const auto *state = f.game.voiceAnalyser(task);
        require(state && state->phase == expected && state->sample == sample && f.record() == before,
                "Tick route changed the wrong facts");
        require(state->waveformTime == view->now &&
                    std::ranges::all_of(state->waveform, [](auto height) { return height == 0; }),
                "Waveform did not use the stored phase of the incoming observation");
    };
    checkTick(6100, Stored);
    checkTick(6200, Ready);
}

void recordingFlow(Fixture &f, bool invalid) {
    using enum VoiceAnalyserPhase;
    using Stage = VoicePhoneObservation::Stage;
    const auto task = f.launch();
    auto view = std::make_shared<View>();
    f.game.attachVoiceAnalyser(task, view);
    view->input = VoicePhoneObservation{phoneAddress, Stage::Speaking};
    if (invalid) {
        const auto before = f.record();
        bool prepared = false;
        view->preflight = [&] { prepared = true; };
        rejects([&] { f.step(); });
        require(!prepared && !f.game.voiceAnalyser(task) && f.record() == before,
                "Recording without a connected phone published a candidate");
        return;
    }

    f.connect();
    const auto before = f.record();
    f.step();
    require(f.game.voiceAnalyser(task)->phase == Awaiting, "Selected recording rule did not defer speech");
    view->input->stage = Stage::Other;
    f.step();
    auto state = f.game.voiceAnalyser(task);
    require(state->phase == Recording && state->sample == VoiceSample{"Speaker", phoneAddress},
            "Selected recording rule did not capture the checked phone");
    view->now = 20.75;
    view->input->stage = Stage::Speaking;
    f.step();
    state = f.game.voiceAnalyser(task);
    require(state->phase == Analysing && state->deadline == 5020 &&
                state->sample == VoiceSample{"Speaker", phoneAddress} && f.record() == before,
            "Selected recording rule did not start analysis with the captured sample");
}

void observers(Fixture &f) {
    stage = "observer";
    const auto h = f.launch(); auto view = std::make_shared<View>(); f.game.attachVoiceAnalyser(h, view);
    const auto before = f.record(); f.step();
    require(f.game.voiceAnalyser(h)->phase == VoiceAnalyserPhase::Awaiting &&
        f.game.voiceAnalyser(h)->waveform == std::array<int,25>{}, "Idle initial observation differs");
    view->now = 75; f.step(); require(f.game.voiceAnalyser(h)->waveformTime == 0, "Waveform comparison not strict");
    view->now = 75.5; f.step(); require(f.game.voiceAnalyser(h)->waveformTime == 75, "Waveform sample time not truncated");
    for(auto height:f.game.voiceAnalyser(h)->waveform) require(height>=0 && height<=10,"Idle waveform outside density");
    view->now = 76; ready(f,h,view);
    auto acquired = *f.game.voiceAnalyser(h);
    require(acquired.sample == VoiceSample{"Speaker",phoneAddress}, "Recording identity differs");
    const auto afterCall = f.record();
    view->visible = false; view->now=100000; f.step();
    require(*f.game.voiceAnalyser(h)==acquired, "Hidden observer advanced waveform or clock");
    view->visible = true; view->now=6001.75;
    f.game.playVoiceAnalyser(h);
    require(view->last->playVoice==2 && view->last->playback==VoicePlaybackAction::Start &&
        f.game.voiceAnalyser(h)->deadline==14001, "Playback identity/deadline differs");
    f.game.playVoiceAnalyser(h); require(f.game.voiceAnalyser(h)->deadline==14001, "Play restarted an active recording");
    view->now=14001; f.step(); require(f.game.voiceAnalyser(h)->phase==VoiceAnalyserPhase::Playing,"Playback comparison not strict");
    view->now=14001.25; f.step(); require(f.game.voiceAnalyser(h)->phase==VoiceAnalyserPhase::Ready &&
        view->last->playback==VoicePlaybackAction::Finish,"Playback did not finish");
    require(f.record()==afterCall,"Analysis/playback changed world or game RNG");
    auto next=std::make_shared<View>(); next->now=15000; f.game.attachVoiceAnalyser(h,next);
    require(f.game.voiceAnalyser(h)->phase==VoiceAnalyserPhase::Awaiting &&
        f.game.voiceAnalyser(h)->sample==acquired.sample,"Recreation lost raw sample or retained ready state");
    next->input=VoicePhoneObservation{phoneAddress,VoicePhoneObservation::Stage::Speaking}; f.step();
    next->input.reset(); f.step(); require(f.game.voiceAnalyser(h)->phase==VoiceAnalyserPhase::Awaiting,
        "Wrong-page recording did not safely return to awaiting input");
    next->input=VoicePhoneObservation{phoneAddress,VoicePhoneObservation::Stage::Speaking}; f.step();
    next->preflight=[&]{next->visible=false;};
    rejects([&]{f.step();}); require(!f.game.voiceAnalyser(h),"Stale preparation left a live observer");
    require(before!=afterCall,"Phone fixture did not exercise connection publication");
}
FileData defaultRecording() {
    return {std::string(phoneAddress) + " Speaker", 1, 1, 0, 0, 1, 0};
}
FileData customRecording() {
    return {std::string(phoneAddress) + " " + std::string(50, 'x'), 1, 2, 3, 4, 2.5f, 0};
}
void files(Fixture &f, bool custom, bool persist, float version = 2, const FileData &expected = defaultRecording()) {
    stage = custom ? "custom files" : "default files";
    const auto slot=f.addSample(); const auto h=f.launch(version); auto view=std::make_shared<View>();
    f.game.attachVoiceAnalyser(h,view); const auto before=f.record();
    auto pending=f.gatewayTarget(h,slot); require(pending.outcome()==FileTargetOutcome::VoiceAnalyser,"Wrong file-target dispatch");
    f.game.commitFileTarget(pending); rejects([&]{f.game.commitFileTarget(pending);});
    require(f.game.voiceAnalyser(h)->phase==VoiceAnalyserPhase::DownloadStart &&
        f.game.voiceAnalyser(h)->required==(custom?3:225) && f.record()==before,
        "Load work/title/type/flag policy or world changed");
    f.step(); require(f.game.voiceAnalyser(h)->phase==VoiceAnalyserPhase::Downloading &&
        f.game.voiceAnalyser(h)->completed==0,"First download Tick spent work");
    for(int i=0;i<100 && f.game.voiceAnalyser(h)->phase!=VoiceAnalyserPhase::Ready;++i) f.step();
    require(f.game.voiceAnalyser(h)->phase==VoiceAnalyserPhase::Ready,"Download did not complete");
    const auto *source=f.game.state()->gateway.files.atMemory(slot); require(source,"Source vanished");
    const auto sourceId=source->id;
    view->preflight=[&]{f.game.state()->gateway.files.erase(sourceId);};f.step();view->preflight={};
    require(f.game.voiceAnalyser(h),"Ready sample retained a source dependency during presentation");
    auto store=f.gatewayTarget(h,-1); const auto *after=store.bankAfter(); require(after,"No stored recording candidate");
    const auto found=std::ranges::find_if(after->entries(),[&](const auto &e){return e && e->data==expected;});
    require(found!=after->entries().end(),"Recording metadata differs from the selected proposal");
    f.game.commitFileTarget(store); require(f.game.voiceAnalyser(h)->phase==VoiceAnalyserPhase::Stored,"Store did not hold its phase");
    f.step(); require(f.game.voiceAnalyser(h)->phase==VoiceAnalyserPhase::Ready,"Store did not return to ready next Tick");
    f.game.playVoiceAnalyser(h); require(view->last->playVoice==2,"Stored sample cannot play");
    if(persist) {
        f.connect(""); f.game.save(*f.shared->sessions,*f.shared->content);
    }
}
void downloadFlow(Fixture &f, bool invalid) {
    using enum VoiceAnalyserPhase;
    const auto source = f.addSample();
    const auto task = f.launch();
    auto view = std::make_shared<View>();
    f.game.attachVoiceAnalyser(task, view);
    auto target = f.gatewayTarget(task, source);
    f.game.commitFileTarget(target);
    f.step();
    const auto before = f.record();
    if (invalid) {
        bool prepared = false;
        view->preflight = [&] { prepared = true; };
        rejects([&] { f.step(); });
        require(!prepared && !f.game.voiceAnalyser(task) && f.record() == before,
                "Invalid download progress published its candidate");
        return;
    }

    const auto required = f.game.voiceAnalyser(task)->required;
    for (int tick = 0; tick < 100 && f.game.voiceAnalyser(task)->completed < required; ++tick) f.step();
    const auto *pending = f.game.voiceAnalyser(task);
    require(pending && pending->phase == Downloading && pending->completed == required &&
                pending->percentage == 73 && f.record() == before,
            "Selected progress rule did not hold the completed work and report its own percentage");
    f.step();
    const auto *ready = f.game.voiceAnalyser(task);
    require(ready && ready->phase == Ready && ready->completed == required &&
                ready->sample == VoiceSample{"Speaker", phoneAddress} && f.record() == before,
            "Selected completion changed the captured sample or canonical world");
}

void failures(Fixture &f) {
    stage="target guards";
    const auto slot=f.addSample(); const auto h=f.launch(); auto view=std::make_shared<View>(); f.game.attachVoiceAnalyser(h,view);
    auto stale=f.gatewayTarget(h,slot); ++f.game.state()->date; const auto before=f.record();
    rejects([&]{f.game.commitFileTarget(stale);}); require(f.record()==before && f.game.voiceAnalyser(h)->phase==VoiceAnalyserPhase::Awaiting,"Stale full-world target changed task");
    view->preflight=[] {throw std::runtime_error("prepared view failed");};
    rejects([&]{f.gatewayTarget(h,slot);}); require(f.record()==before && f.game.voiceAnalyser(h),"View preflight changed bank or killed task");
    view->preflight={};
    auto invalidSlot=f.addSample("no such phone",1); auto invalid=f.gatewayTarget(h,invalidSlot); f.game.commitFileTarget(invalid);
    require(f.game.voiceAnalyser(h)->phase==VoiceAnalyserPhase::Awaiting,"Invalid title acquired a sample");
    auto pending=f.gatewayTarget(h,slot); f.game.commitFileTarget(pending); f.step();
    f.game.state()->gateway.files.erase(f.game.state()->gateway.files.atMemory(slot)->id); f.step();
    require(!f.game.voiceAnalyser(h),"Missing downloading source survived");
    const auto other=f.launch(); auto v=std::make_shared<View>(); f.game.attachVoiceAnalyser(other,v); ready(f,other,v);
    v->preflight=[] {throw std::runtime_error("playback preflight failed");};
    const auto retained=*f.game.voiceAnalyser(other); rejects([&]{f.game.playVoiceAnalyser(other);});
    require(*f.game.voiceAnalyser(other)==retained,"Failed playback changed analyser state");
    v->preflight={}; f.game.state()->population->people[0].name="Missing";
    rejects([&]{f.game.playVoiceAnalyser(other);}); require(*f.game.voiceAnalyser(other)==retained,"Missing sample person invented a voice");
}
void ui(Fixture &f, SDL_Renderer &renderer, const fs::path &root, bool custom) {
    stage=custom?"catalog UI":"live UI";
    f.connect(); auto &shared=*f.shared; ButtonManager buttons;
    MessageBox messages(shared.data,buttons,shared.assets->fonts,*shared.content,"en",1024,768);
    double now = .75;
    const auto &route = f.game.state()->route;
    const auto facts = prepareVoicePhone(*shared.content, *f.game.state(), route.back());
    auto binding = TimedFormSession::bind(shared, "phone.call", facts.address, PhonePresentation::inputs(facts, 1));
    auto phone = std::make_unique<TimedRemoteForm>(renderer, ViewSource(shared, *shared.content), buttons, messages,
        std::move(binding), TimedFormSession::lifetime(f.game, route), [&] { return now; });
    phone->start(); const auto h=f.launch(); std::vector<SoundCommand> audio;
    auto window = std::make_unique<VoiceAnalyserWindow>(renderer, shared, buttons, messages, f.game, h, audio, 0,
        [&](const ContentSet &, TaskWindowAction action) {
            if (action != TaskWindowAction::Select) return false;
            f.game.enableVoiceAnalyserFollow(h);
            f.select(h);
            return true;
        }, [&] { return PhonePresentation::observe(phone.get()); }, [&] { return now; });
    const auto id=[&](const char *name){return std::string(name)+" "+std::to_string(h.instance);};
    const auto tick=[&] {
        window->update(static_cast<std::uint32_t>(now),false);
        f.step();
        window->update(static_cast<std::uint32_t>(now),false);
    };
    require(buttons.get(id("analyser_title"))->bounds.x==200 && buttons.get(id("analyser_analyser"))->bounds.w==100,
        "Native analyser controls missing");
    buttons.pointer(PointerAction::Move,600,600);window->update(0,false);
    require(buttons.get(id("analyser_title"))->bounds.x==200 && !f.game.voiceAnalyser(h)->followMouse,
        "New analyser followed the pointer before title selection");
    buttons.activate(id("analyser_title"));window->update(static_cast<std::uint32_t>(now),false);
    require(buttons.get(id("analyser_title"))->bounds.x==604 && buttons.get(id("analyser_title"))->bounds.y==601,
        "Title selection lost native mouse offsets");
    const auto followed = buttons.get(id("analyser_title"))->bounds;
    buttons.pointer(PointerAction::Move,500,480);
    window->update(1,true);
    require(buttons.get(id("analyser_title"))->bounds.x == followed.x &&
                buttons.get(id("analyser_title"))->bounds.y == followed.y, "Blocked Analyser followed input");
    f.game.state()->speed = 0;
    window->update(1,false);
    require(buttons.get(id("analyser_title"))->bounds.x == followed.x &&
                buttons.get(id("analyser_title"))->bounds.y == followed.y, "Bundled Analyser followed while paused");
    f.game.state()->speed = 1;
    buttons.pointer(PointerAction::Move,196,399);window->update(2,false);f.game.tasks()->deselect();
    for(int i=0;i<12 && f.game.voiceAnalyser(h)->phase!=VoiceAnalyserPhase::Recording;++i) {
        now+=3000;phone->update(); tick();
    }
    require(f.game.voiceAnalyser(h)->phase==VoiceAnalyserPhase::Recording,"Real phone did not feed analyser");
    const auto observation = PhonePresentation::observe(phone.get());
    phone->reload(*shared.content, static_cast<std::uint32_t>(now));
    tick();
    require(PhonePresentation::observe(phone.get()) == observation && f.game.voiceAnalyser(h)->phase == VoiceAnalyserPhase::Recording,
            "Reload interrupted recording on the live phone");
    require(buttons.get(id("analyser_text"))->caption.empty(),"Caption change skipped its native reveal start");
    now+=2000;window->update(static_cast<std::uint32_t>(now),false);
    require(buttons.get(id("analyser_text"))->caption==(custom?"Capture de voix é...":"Recording voice pattern..."),"Selected recording caption not presented");
    check(SDL_SetRenderClipRect(&renderer, nullptr));
    check(SDL_SetRenderDrawColor(&renderer, 0, 0, 0, 255));
    check(SDL_RenderClear(&renderer));
    window->draw();
    auto recording = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>(
        SDL_RenderReadPixels(&renderer, nullptr), SDL_DestroySurface);
    check(bool(recording));
    const auto plot = buttons.get(id("analyser_analyser"))->bounds;
    const auto status = buttons.get(id("analyser_text"))->bounds;
    const auto color = [&](int x, int y) {
        Uint8 red, green, blue, alpha;
        check(SDL_ReadSurfacePixel(recording.get(), x * recording->w / 1024, y * recording->h / 768,
                                   &red, &green, &blue, &alpha));
        return std::array{red, green, blue};
    };
    require(color(plot.x, plot.y + 2) == std::array<Uint8, 3>{255, 255, 255} &&
                color(plot.x + 2, plot.y + 2) == std::array<Uint8, 3>{0, 0, 0} &&
                color(status.x, status.y + 2) == std::array<Uint8, 3>{81, 138, 215},
            "Canvas did not draw the Voice Analyser status and waveform panels");
    bool drewSamples = false;
    for (int y = plot.y + 1; y < plot.y + plot.h - 2 && !drewSamples; ++y) {
        for (int x = plot.x + 1; x < plot.x + plot.w - 2 && !drewSamples; ++x) {
            const auto green = color(x, y)[1];
            drewSamples = green >= 24 && green <= 27;
        }
    }
    require(drewSamples, "Canvas did not draw the Voice Analyser waveform samples");
    if (custom)
        check(SDL_SaveBMP(recording.get(), path(root / "analyser-recording-custom.bmp").c_str()));
    const auto callback=buttons.get(id("analyser_play"));
    for(int i=0;i<8 && f.game.voiceAnalyser(h)->phase==VoiceAnalyserPhase::Recording;++i) {
        now+=3000;phone->update();tick();
    }
    require(f.game.voiceAnalyser(h)->phase==VoiceAnalyserPhase::Analysing,"Real final speech did not start analysis");
    const auto deadline=f.game.voiceAnalyser(h)->deadline; now=deadline; tick();
    require(f.game.voiceAnalyser(h)->phase==VoiceAnalyserPhase::Analysing,"UI analysis lost strict deadline");
    now+=.5;tick(); require(f.game.voiceAnalyser(h)->phase==VoiceAnalyserPhase::Ready,"UI analysis did not finish");
    const auto before=f.record();
    audio.resize(maxPendingSoundCommands,PlaySound{"sounds/ringout.wav",1});
    buttons.activate(id("analyser_play")); rejects([&]{window->update(static_cast<std::uint32_t>(now),false);});
    require(f.game.voiceAnalyser(h)->phase==VoiceAnalyserPhase::Ready,"Full audio queue consumed ready sample"); audio.clear();
    buttons.activate(id("analyser_play"));window->update(static_cast<std::uint32_t>(now),false);
    require(audio.size()==1 && std::get<PlaySound>(audio[0]).resource=="sounds/analyser/verifyme2.wav","Playback sound request differs");
    phone.reset(); now=f.game.voiceAnalyser(h)->deadline+.5;tick();
    now+=3000;window->update(static_cast<std::uint32_t>(now),false);
    require(f.game.voiceAnalyser(h)->phase==VoiceAnalyserPhase::Ready && f.record()==before,"Page departure changed sample/world");
    check(SDL_SetRenderClipRect(&renderer,nullptr));check(SDL_SetRenderDrawColor(&renderer,0,0,0,255));check(SDL_RenderClear(&renderer));
    const SDL_Rect clip{12,13,30,40};check(SDL_SetRenderClipRect(&renderer,&clip));window->draw();SDL_Rect retained{};
    check(SDL_GetRenderClipRect(&renderer,&retained));require(SDL_RenderClipEnabled(&renderer) && retained.x==12 && retained.w==30,"Draw lost caller clip");
    check(SDL_SetRenderClipRect(&renderer,nullptr));
    auto pixels=std::unique_ptr<SDL_Surface,decltype(&SDL_DestroySurface)>(SDL_RenderReadPixels(&renderer,nullptr),SDL_DestroySurface);check(bool(pixels));
    check(SDL_SaveBMP(pixels.get(),path(root/(custom?"analyser-custom.bmp":"analyser-ready.bmp")).c_str()));
    auto shifted=f.gatewayTarget(h,-1);
    buttons.pointer(PointerAction::Move,200,399);window->update(static_cast<std::uint32_t>(now),false);
    const auto unmovedWorld=f.record();rejects([&]{f.game.commitFileTarget(shifted);});
    require(f.record()==unmovedWorld && f.game.voiceAnalyser(h)->phase==VoiceAnalyserPhase::Ready,
        "Changed presentation published a deferred store");
    auto stale=f.gatewayTarget(h,-1);
    window.reset(); require(f.game.voiceAnalyser(h),"Hiding controls removed task");
    const auto hidden=f.record();rejects([&]{f.game.commitFileTarget(stale);});
    require(f.record()==hidden && f.game.voiceAnalyser(h)->phase==VoiceAnalyserPhase::Ready,
        "Retired target view published a file or consumed the sample");
    ButtonManager retired;
    const std::array retiredControls{callback};
    ButtonManager::Replacement attachment(retired, {});
    attachment.attach(retiredControls); attachment.commit(); retired.activate(callback->id());
    require(audio.size()==1,"Retired callback emitted audio");
    bool closeRequested = false;
    auto recreated = std::make_unique<VoiceAnalyserWindow>(
        renderer, shared, buttons, messages, f.game, h, audio, static_cast<std::uint32_t>(now),
        [&](const ContentSet &, TaskWindowAction action) {
            closeRequested = action == TaskWindowAction::Close;
            return false;
        },
        [] { return std::optional<VoicePhoneObservation>{}; }, [&] { return now; });
    require(f.game.voiceAnalyser(h)->phase==VoiceAnalyserPhase::Awaiting,"Recreated window retained ready phase");
    require(f.game.voiceAnalyser(h)->followMouse,"Recreation reset the retained follow-mouse flag");
    const auto slot=f.addSample();const auto *file=f.game.state()->gateway.files.atMemory(slot);
    now += 1000;
    recreated->prepareInput(static_cast<std::uint32_t>(now));
    f.select(h);
    auto moving=f.game.prepareGatewayFileTarget({file->id,slot,FileTargetPosition{10,100,15}});
    f.game.commitFileTarget(moving);now+=500;recreated->update(static_cast<std::uint32_t>(now),false);
    require(buttons.get(id("analyser_title"))->bounds.x!=11,"Source movement completed before 1000 ms");
    now+=500;recreated->update(static_cast<std::uint32_t>(now),false);
    require(buttons.get(id("analyser_title"))->bounds.x==11 && buttons.get(id("analyser_title"))->bounds.y==101,
        "Source movement lost event time or native offsets");
    buttons.activate(id("analyser_close"));recreated->update(static_cast<std::uint32_t>(now)+1,false);
    require(closeRequested && f.game.voiceAnalyser(h), "Close did not request retirement through the host");
}
void releaseOrder(Fixture &f, SDL_Renderer &renderer, const fs::path &base, const fs::path &root) {
    const auto &shared = *f.shared;
    const auto playFirst = std::make_shared<const ContentSet>(
        ContentSet::load({base, root / "voice-play-first"}, &shared.data));
    const auto invalid = std::make_shared<const ContentSet>(
        ContentSet::load({base, root / "voice-invalid-input-order"}, &shared.data));
    const auto slot = f.addSample();
    for (bool replacement : {false, true}) {
        const auto task = f.launch();
        ButtonManager buttons;
        MessageBox messages(shared.data, buttons, shared.assets->fonts, *shared.content, "en", 1024, 768);
        std::vector<SoundCommand> audio;
        VoiceAnalyserWindow window(renderer, shared, buttons, messages, f.game, task, audio, 0,
            [&](const ContentSet &, TaskWindowAction action) {
                return action == TaskWindowAction::Close && f.game.tasks()->remove(task, TaskRetirement::Closed);
            }, {}, [] { return 1.0; });
        auto target = f.gatewayTarget(task, slot);
        f.game.commitFileTarget(target);
        for (int tick = 0; tick < 100 && f.game.voiceAnalyser(task)->phase != VoiceAnalyserPhase::Ready; ++tick) f.step();
        require(f.game.voiceAnalyser(task)->phase == VoiceAnalyserPhase::Ready, "Input-order fixture needs a ready sample");

        const auto suffix = " " + std::to_string(task.instance);
        const auto play = "analyser_play" + suffix;
        const auto close = "analyser_close" + suffix;
        const auto accepted = buttons.get(close);
        if (replacement) {
            rejects([&] { window.reload(invalid, 0); });
            require(buttons.get(close) == accepted, "Invalid input order replaced the accepted controls");
            window.reload(playFirst, 0);
            require(buttons.get(close) != accepted, "Replacement input order did not reload");
        }

        const auto queueBoth = [&] {
            buttons.activate(close);
            buttons.activate(play);
        };
        queueBoth();
        const auto beforeReload = buttons.get(close);
        rejects([&] { window.reload(playFirst, 1); });
        require(buttons.get(close) == beforeReload, "Reload replaced controls with queued releases");
        window.update(1, true);
        window.update(2, false);
        require(f.game.voiceAnalyser(task)->phase == VoiceAnalyserPhase::Ready && audio.empty(),
                "Blocked releases reached the Voice Analyser");

        queueBoth();
        window.update(3, false);
        require(!f.game.voiceAnalyser(task) && audio.size() == (replacement ? 1u : 0u),
                "Simultaneous Play and Close did not use the selected input order");
    }
}

void playVisibility(Fixture &f, SDL_Renderer &renderer, const fs::path &base, const fs::path &root) {
    stage = "Play visibility";
    const auto &shared = *f.shared;
    const auto hidden = std::make_shared<const ContentSet>(
        ContentSet::load({base, root / "voice-play-hidden"}, &shared.data));
    const auto invalid = std::make_shared<const ContentSet>(
        ContentSet::load({base, root / "voice-play-invalid"}, &shared.data));
    const auto slot = f.addSample();
    const auto task = f.launch();
    ButtonManager buttons;
    MessageBox messages(shared.data, buttons, shared.assets->fonts, *shared.content, "en", 1024, 768);
    std::vector<SoundCommand> audio;
    VoiceAnalyserWindow window(renderer, shared, buttons, messages, f.game, task, audio, 0, {}, {}, [] { return 1.0; });
    const auto id = "analyser_play " + std::to_string(task.instance);
    const auto original = buttons.get(id);
    require(bool(original), "Missing Play control");
    const SDL_Point point{original->bounds.x + 5, original->bounds.y + 5};
    require(buttons.findAt(point) != original, "Awaiting Play intercepted pointer input");

    auto target = f.gatewayTarget(task, slot);
    f.game.commitFileTarget(target);
    for (int tick = 0; tick < 100 && f.game.voiceAnalyser(task)->phase != VoiceAnalyserPhase::Ready; ++tick) f.step();
    require(f.game.voiceAnalyser(task)->phase == VoiceAnalyserPhase::Ready &&
                buttons.findAt(point) == original, "Ready Play did not receive pointer input");
    const auto pixels = [&] {
        const auto bounds = original->bounds;
        check(SDL_SetRenderClipRect(&renderer, nullptr));
        check(SDL_SetRenderDrawColor(&renderer, 0, 0, 0, 255));
        check(SDL_RenderClear(&renderer));
        window.draw();
        auto image = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>(
            SDL_RenderReadPixels(&renderer, &bounds), SDL_DestroySurface);
        check(bool(image));
        std::vector<std::array<Uint8, 4>> colors;
        for (int y = 0; y < image->h; ++y) {
            for (int x = 0; x < image->w; ++x) {
                auto &color = colors.emplace_back();
                check(SDL_ReadSurfacePixel(image.get(), x, y, &color[0], &color[1], &color[2], &color[3]));
            }
        }
        return colors;
    };
    const auto shown = pixels();
    rejects([&] { window.reload(invalid, 0); });
    require(buttons.get(id) == original && buttons.findAt(point) == original && pixels() == shown,
            "Rejected Play policy changed visibility or controls");

    window.reload(hidden, 0);
    require(buttons.get(id) != original && buttons.findAt(point) != buttons.get(id) && pixels() != shown,
            "Replacement did not hide Play from drawing and hit testing");
    buttons.pointer(PointerAction::Up, point.x, point.y);
    buttons.activate(id);
    window.update(1, false);
    require(audio.empty() && f.game.voiceAnalyser(task)->phase == VoiceAnalyserPhase::Ready,
            "Hidden Play started playback");

    window.reload(std::make_shared<const ContentSet>(ContentSet::load({base}, &shared.data)), 2);
    require(buttons.findAt(point) == buttons.get(id), "Restored Play did not receive pointer input");
    buttons.pointer(PointerAction::Up, point.x, point.y);
    window.update(3, false);
    require(audio.size() == 1 && f.game.voiceAnalyser(task)->phase == VoiceAnalyserPhase::Playing &&
                buttons.findAt(point) != buttons.get(id), "Playback did not start and hide Play");
}

void timing(Fixture &f, SDL_Renderer &renderer, const fs::path &base, const fs::path &root) {
    const auto &shared = *f.shared;
    const auto replacement = std::make_shared<const ContentSet>(
        ContentSet::load({base, root / "voice-reload", root / "voice-captions-custom"}, &shared.data));
    ButtonManager buttons;
    MessageBox messages(shared.data, buttons, shared.assets->fonts, *shared.content, "en", 1024, 768);
    std::vector<SoundCommand> audio;
    std::uint32_t now = 1000;
    const auto task = f.launch();
    const auto suffix = " " + std::to_string(task.instance);
    const auto slot = f.addSample();
    const auto open = [&](std::shared_ptr<const ContentSet> accepted) {
        return std::make_unique<VoiceAnalyserWindow>(renderer, shared, buttons, messages, f.game, task, audio, now,
            TaskWindowActionHandler{}, std::function<std::optional<VoicePhoneObservation>()>{}, [&] { return double(now); },
            VoicePlaybackPreparation{}, "hacker-elite:voice-analyser-window", std::move(accepted));
    };
    auto window = open({});
    const auto load = [&] {
        f.select(task);
        const auto *file = f.game.state()->gateway.files.atMemory(slot);
        auto target = f.game.prepareGatewayFileTarget({file->id, slot, FileTargetPosition{10, 100, 15}});
        f.game.commitFileTarget(target);
    };
    const auto tick = [&](std::uint32_t time) { window->update(now = time, false); };
    const auto title = [&] { return buttons.get("analyser_title" + suffix)->bounds; };

    const auto rejected = std::make_shared<const ContentSet>(
        ContentSet::load({base, root / "voice-captions-rejected"}, &shared.data));
    window->reload(rejected, now);
    const auto before = f.record();
    const auto awaiting = *f.game.voiceAnalyser(task);
    rejects(load);
    require(f.record() == before && *f.game.voiceAnalyser(task) == awaiting && title().x == 200,
            "Rejected caption changed the task, movement or world");
    const auto legacy = std::make_shared<const ContentSet>(
        ContentSet::load({base, root / "voice-legacy-motion"}, &shared.data));
    window->reload(legacy, now);

    load();
    tick(1400);
    const auto statusBounds = [&] { return buttons.get("analyser_text" + suffix)->bounds; };
    require(title().x == 125 && statusBounds().x == title().x,
            "Legacy layout lost its float-rate position or original geometry");
    window->reload(replacement, now);
    tick(1401);
    require(title().x == 125, "Reload changed the sampling of the in-flight source slide");
    const auto anchors = std::make_shared<const ContentSet>(
        ContentSet::load({base, root / "voice-custom-anchors"}, &shared.data));
    window->reload(anchors, now);
    tick(1999);
    require(title().x != 11, "Reload shortened the running source movement");
    tick(2000);
    require(title().x == 11 && statusBounds().x == 22 && statusBounds().w == 178,
            "Reload changed the source deadline or lost the replacement status geometry");
    const auto badge = buttons.get("analyser_badge" + suffix);
    require(badge && badge->bounds.x == 42 && badge->bounds.y == 101 &&
                buttons.findAt({43, 102}) == badge,
            "New anchor did not move with the window or use its declared layer");
    const auto hiddenPlay = buttons.get("analyser_play" + suffix);
    require(hiddenPlay && !hiddenPlay->visible && buttons.findAt({hiddenPlay->bounds.x + 1, hiddenPlay->bounds.y + 1}) != hiddenPlay,
            "Renamed Play role did not use the shared visibility decision");

    window.reset();
    window = open(replacement);
    const auto status = buttons.get("analyser_text" + suffix);
    f.step();
    require(f.game.voiceAnalyser(task)->phase == VoiceAnalyserPhase::Awaiting,
            "Caption observation unexpectedly changed the task phase");
    require(status->caption == "Recording voice pattern...",
            "Replacement did not publish the immediate caption during an unchanged awaiting phase");
    tick(2011);
    require(status->caption == "Recording voice pattern...", "A timer replaced the immediate caption");
    const auto sourceStart = now;
    load();
    tick(sourceStart + 1);
    require(title().x == 218, "New source slide did not use the layout's absolute sampling");
    tick(sourceStart + 398);
    require(title().x == 12, "Selected source movement did not approach its Lua deadline at the expected rate");
    tick(sourceStart + 400);
    require(title().x == 11 && title().y == 101, "Selected source movement ignored its Lua deadline");

    for (int step = 0; step < 4 && f.game.voiceAnalyser(task)->phase == VoiceAnalyserPhase::DownloadStart; ++step)
        f.step();
    require(f.game.voiceAnalyser(task)->phase == VoiceAnalyserPhase::Downloading, "Download did not start");
    const auto downloadStart = now;
    tick(downloadStart + 19);
    require(status->caption.empty(), "Selected caption interval revealed its first grapheme early");
    tick(downloadStart + 21);
    require(status->caption == "R", "Replacement caption did not reveal at the selected interval");
    f.step();
    require(f.game.voiceAnalyser(task)->phase == VoiceAnalyserPhase::Downloading &&
                f.game.voiceAnalyser(task)->completed > 0, "The restart check did not receive download work");
    tick(downloadStart + 41);
    require(status->caption == "Re", "Replacement view did not retain its active caption reveal");
    rejects([&] { window->reload(legacy, now); });
    require(buttons.get("analyser_text" + suffix) == status && status->caption == "Re",
            "Reload dropped the current custom recipe or changed its reveal");
    tick(downloadStart + 320);
    require(status->caption == "Recording 0%", "Replacement caption lost progress from the observation that started its reveal");

    for (int step = 0; step < 100 && f.game.voiceAnalyser(task)->phase != VoiceAnalyserPhase::Ready; ++step)
        f.step();
    require(f.game.voiceAnalyser(task)->phase == VoiceAnalyserPhase::Ready, "Download did not complete");
    const auto playbackStart = now + 11;
    tick(playbackStart);
    require(status->caption == "D", "Download completion did not start a reveal at the layout's default interval");

    f.game.playVoiceAnalyser(task);
    require(status->caption == "Reproducing voice sample...", "Playback caption did not appear immediately");
    tick(playbackStart + 50);
    require(status->caption == "Reproducing voice sample...", "The interrupted download caption resumed");
}
void remote(Fixture &f, bool holdsOnDisconnect = false) {
    stage="remote file bank";
    f.connect(Test::companyInternal);
    auto auth=f.game.prepareAuthentication("admin","ordinary-private-key");require(bool(auth),"Remote authentication failed");
    f.game.commitAuthentication(*auth);
    auto &b=*std::ranges::find(f.game.state()->hosts,Test::companyInternal,&SessionHost::address)->files;
    const auto source=b.insert({std::string(phoneAddress)+" ignored",1,2,0,0,1,0},2);require(source.has_value(),"Remote source missing");
    const auto h=f.launch();auto view=std::make_shared<View>();f.game.attachVoiceAnalyser(h,view);f.select(h);
    auto target=f.game.prepareRemoteFileTarget(FileSelection{source,2,FileTargetPosition{15,140,15}});
    f.game.commitFileTarget(target);f.step();require(f.game.voiceAnalyser(h)->phase==VoiceAnalyserPhase::Downloading,"Remote source did not bind");
    view->visible=false;f.connect("");f.step();
    require(f.game.voiceAnalyser(h),"Hidden remote download observed disconnect");
    view->visible = true;
    const auto completed = f.game.voiceAnalyser(h)->completed;
    f.step();
    if (!holdsOnDisconnect) {
        require(!f.game.voiceAnalyser(h), "Disconnected remote download survived");
        return;
    }

    const auto *held = f.game.voiceAnalyser(h);
    require(held && held->phase == VoiceAnalyserPhase::Downloading && held->completed == completed,
            "Replacement failed to suspend a disconnected download without spending work");
    f.connect(Test::companyInternal);
    f.step();
    const auto *resumed = f.game.voiceAnalyser(h);
    require(resumed && resumed->completed > completed, "Suspended download did not resume after reconnect");
}
void storage(Fixture &f) {
    stage="recording storage";
    const auto name=std::string(50,'a')+"é";
    f.game.state()->companyWorld->companies[1].name=name;
    std::ranges::find(f.game.state()->companyWorld->computers,phoneAddress,&SessionComputer::address)->company=name;
    f.game.state()->population->people[0].name=name;
    const auto slot=f.addSample(std::string("\t")+phoneAddress+"\rignored",1);
    const auto h=f.launch();auto view=std::make_shared<View>();f.game.attachVoiceAnalyser(h,view);
    auto load=f.gatewayTarget(h,slot);f.game.commitFileTarget(load);f.step();
    for(int i=0;i<100 && f.game.voiceAnalyser(h)->phase!=VoiceAnalyserPhase::Ready;++i)f.step();
    require(f.game.voiceAnalyser(h)->sample.name==name,"File suffix supplied identity instead of canonical phone owner");
    const auto before=f.record();auto occupied=f.gatewayTarget(h,slot);require(!occupied.bankAfter(),"Occupied slot overwrote source");
    f.game.commitFileTarget(occupied);require(f.record()==before && f.game.voiceAnalyser(h)->phase==VoiceAnalyserPhase::Ready,"Failed placement consumed sample");
    auto pending=f.gatewayTarget(h,-1);const auto *candidate=pending.bankAfter();require(candidate,"Missing UTF-8 recording candidate");
    const auto expected=std::string(phoneAddress)+" "+std::string(50,'a');
    require(std::ranges::any_of(candidate->entries(),[&](const auto &entry){return entry && entry->data.title==expected;}),
        "Title truncation split UTF-8 or exceeded native byte bound");
    SessionRandom advanced(f.game.state()->randomSeed);
    advanced.draw(0, 0);
    f.game.state()->randomSeed = advanced.state();
    const auto changed=f.record();rejects([&]{f.game.commitFileTarget(pending);});
    require(f.record()==changed && f.game.voiceAnalyser(h)->phase==VoiceAnalyserPhase::Ready,"Stale storage published bank or task");
}
void logging(Fixture &f) {
    stage="logging equality";f.connect();const auto before=f.record();
    for(const unsigned level:{0U,1U,2U,3U}) {
        Debug::configure({level,std::uint64_t{1}<<static_cast<unsigned>(Debug::Component::Tasks)});
        const auto h=f.launch();auto view=std::make_shared<View>();f.game.attachVoiceAnalyser(h,view);
        view->input=VoicePhoneObservation{phoneAddress,VoicePhoneObservation::Stage::Speaking};f.step();
        view->now=1000;view->input->stage=VoicePhoneObservation::Stage::HungUp;f.step();view->now=6001;f.step();
        f.game.playVoiceAnalyser(h);view->now=14002;f.step();
        require(f.record()==before,"Task logging changed gameplay state or RNG");f.game.tasks()->remove(h);
    }
    Debug::configure({});
}
bool voicePlotDrawsHeight(VoiceAnalysisPage &page, SDL_Renderer &renderer, ButtonManager &buttons, int height) {
    page.draw();
    const auto bounds = buttons.get("voicescreen_analysis")->bounds;
    auto image = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>(
        SDL_RenderReadPixels(&renderer, &bounds), SDL_DestroySurface);
    check(bool(image));
    for (int y = image->h - height - 1; y <= image->h - height; ++y) {
        Uint8 red, green, blue, alpha;
        check(SDL_ReadSurfacePixel(image.get(), image->w / 2, y, &red, &green, &blue, &alpha));
        if (green >= 24 && green <= 27 && std::abs(int(blue) - height * 255 / 40) <= 1) return true;
    }
    return false;
}

void waveformProvider(Fixture &f, SDL_Renderer &renderer, bool incomplete) {
    f.connect(Test::companyInternal);
    const auto world = f.record();
    const auto task = f.launch();
    auto view = std::make_shared<View>();
    f.game.attachVoiceAnalyser(task, view);
    f.step();
    view->now = 125;
    f.step();
    require(view->last && view->last->state.waveformTime == 0, "Replacement sampled at an equal deadline");
    const auto before = view->last->state;
    view->now = 125.5;
    if (incomplete) {
        rejects([&] { f.step(); });
        require(!f.game.voiceAnalyser(task) && view->last->state == before,
                "Incomplete rule frame reached the task presentation");
    } else {
        f.step();
        const auto &wave = f.game.voiceAnalyser(task)->waveform;
        require(std::ranges::all_of(wave, [](int sample) { return sample == 17; }) &&
                    f.game.voiceAnalyser(task)->waveformTime == 125,
                "Voice Analyser ignored the replacement waveform");
    }

    auto &shared = *f.shared;
    ButtonManager buttons;
    MessageBox messages(shared.data, buttons, shared.assets->fonts, *shared.content, "en", 1024, 768);
    double now = 125;
    VoiceAnalysisPage page(renderer, shared, buttons, messages, f.game, *f.game.state(), 0, 8, [&] { return now; });
    page.start();
    page.update(1000);
    require(voicePlotDrawsHeight(page, renderer, buttons, 5), "Voice page ignored replacement initialization or sampled at equality");
    now = 125.5;
    if (incomplete) {
        rejects([&] { page.update(1001); });
        require(voicePlotDrawsHeight(page, renderer, buttons, 5) && page.current(), "Incomplete rule frame changed the live voice page");
    } else {
        page.update(1001);
        require(voicePlotDrawsHeight(page, renderer, buttons, 17), "Voice page ignored the replacement waveform");
    }
    require(f.record() == world, "Waveform provider changed the world or its RNG");
}
void child(Fixture &f, SDL_Renderer &renderer, const fs::path &root, const fs::path &base,
           bool custom, bool broken = false) {
    stage=broken?"failed voice child":custom?"custom voice child":"default voice child";f.connect(Test::companyInternal);
    auto &shared=*f.shared;ButtonManager buttons;
    MessageBox messages(shared.data,buttons,shared.assets->fonts,*shared.content,"en",1024,768);
    double now=.75;std::uint32_t tick=0;
    const auto worldBeforePage=f.record();
    auto page=std::make_unique<VoiceAnalysisPage>(renderer,shared,buttons,messages,f.game,*f.game.state(),tick,8,[&]{return now;});
    page->start();
    require(page->phase()==VoiceAnalysisPage::Phase::Awaiting && !page->authenticate(),"Voice child starts accepted");
    buttons.activate("voicescreen_access");require(!page->takeAccessRequest(),"Denied Access emitted a return");
    require(buttons.get("voicescreen_analysis")->bounds.x==75 && buttons.get("voicescreen_sentence")->bounds.w==250,
        "Voice child bounds differ");
    auto &rows = f.game.state()->companyWorld->computers[1].highSecurity;
    const auto original = *rows;
    const auto access = buttons.get("voicescreen_access");
    rows->erase(rows->begin() + 1);
    rejects([&] { page->reload(*shared.content, tick); });
    *rows = original;
    require(buttons.contains(access) && page->current(), "Reload ignored the removed voice requirement");
    page->update(1000);require(buttons.get("voicescreen_sentence")->caption.size()>1,"Sentence reveal did not advance");
    now=75.5;page->update(1001);
    require(f.record()==worldBeforePage,"Voice construction or waveform changed gameplay state/RNG");
    const auto h=f.launch();std::vector<SoundCommand> audio;
    bool fillAudioOnStart = false;
    VoiceAnalyserWindow window(renderer,shared,buttons,messages,f.game,h,audio,tick,{},[]{return std::optional<VoicePhoneObservation>{};},[&]{return now;},
        [&](VoicePlaybackAction action,std::string_view name)->std::unique_ptr<VoiceAnalyserCommit>{
            if (fillAudioOnStart && action == VoicePlaybackAction::Start)
                audio.resize(maxPendingSoundCommands, PlaySound{"retained.wav", 1});
            return page?page->preparePlayback(action,name):nullptr;
        });
    const auto slot=f.addSample();auto load=f.gatewayTarget(h,slot);f.game.commitFileTarget(load);f.step();
    for(int i=0;i<100 && f.game.voiceAnalyser(h)->phase!=VoiceAnalyserPhase::Ready;++i)f.step();
    require(f.game.voiceAnalyser(h)->phase==VoiceAnalyserPhase::Ready,"Child fixture could not load recording");
    const auto before=f.record();
    const bool replacementAudio = !custom && !broken;
    if (replacementAudio) {
        const auto reloadAudio = [&](std::string_view pack) {
            auto content = std::make_shared<const ContentSet>(ContentSet::load({base, root / pack}, &shared.data));
            window.reload(std::move(content), tick);
        };
        const auto readyState = *f.game.voiceAnalyser(h);
        for (const auto *pack : {"voice-audio-rejected", "voice-audio-duplicate"}) {
            reloadAudio(pack);
            rejects([&] { f.game.playVoiceAnalyser(h); });
            require(audio.empty() && f.record() == before && *f.game.voiceAnalyser(h) == readyState &&
                        page->phase() == VoiceAnalysisPage::Phase::Awaiting && buttons.contains(access),
                    "Rejected cue selection changed playback, the live child or the world");
        }
        reloadAudio("voice-audio-custom");
        fillAudioOnStart = true;
        rejects([&] { f.game.playVoiceAnalyser(h); });
        fillAudioOnStart = false;
        require(audio.size() == maxPendingSoundCommands &&
                    std::ranges::all_of(audio, [](const auto &command) {
                        const auto *play = std::get_if<PlaySound>(&command);
                        return play && play->resource == "retained.wav";
                    }) &&
                    f.record() == before && *f.game.voiceAnalyser(h) == readyState &&
                    page->phase() == VoiceAnalysisPage::Phase::Awaiting,
                "Cue publication changed the task or child after its queue filled during preparation");
        audio.clear();
    }
    audio.resize(maxPendingSoundCommands,PlaySound{"retained.wav",1});
    rejects([&]{f.game.playVoiceAnalyser(h);});
    require(page->phase()==VoiceAnalysisPage::Phase::Awaiting && f.game.voiceAnalyser(h)->phase==VoiceAnalyserPhase::Ready,
        "Failed audio preflight changed child or analyser");audio.clear();
    f.game.playVoiceAnalyser(h);require(page->phase()==VoiceAnalysisPage::Phase::Playing,"Play did not start the current child");
    if (replacementAudio) {
        const auto *cue = audio.size() == 1 ? std::get_if<PlaySound>(&audio.front()) : nullptr;
        require(cue && cue->resource == "sounds/ringout.wav" && cue->gain == .75f,
                "The analyser did not publish the reloaded playback cue");
    }
    const auto waveform = [&] {
        page->draw();
        const SDL_Rect bounds = buttons.get("voicescreen_analysis")->bounds;
        auto image = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>(
            SDL_RenderReadPixels(&renderer, &bounds), SDL_DestroySurface);
        check(bool(image));
        const auto *first = static_cast<const unsigned char *>(image->pixels);
        return std::vector<unsigned char>(first, first + image->h * image->pitch);
    };
    const auto wave = waveform();
    const auto sentence = buttons.get("voicescreen_sentence")->caption;
    auto pending = page->preparePlayback(VoicePlaybackAction::Start, {});
    page->reload(*shared.content, 1001);
    require(!pending->current() && page->phase() == VoiceAnalysisPage::Phase::Playing && waveform() == wave &&
                buttons.get("voicescreen_sentence")->caption == sentence && f.record() == before,
            "Reload changed the active waveform, reveal, playback or world, or retained pending playback");
    auto oldButton=buttons.get("voicescreen_access");page.reset();
    now=f.game.voiceAnalyser(h)->deadline;
    f.step();require(f.game.voiceAnalyser(h)->phase==VoiceAnalyserPhase::Playing,"Child playback deadline comparison differs");
    page=std::make_unique<VoiceAnalysisPage>(renderer,shared,buttons,messages,f.game,*f.game.state(),tick,9,[&]{return now;});page->start();
    now+=.5;
    if(broken) {
        const auto playing=f.record();rejects([&]{f.step();});
        require(!f.game.voiceAnalyser(h) && page->phase()==VoiceAnalysisPage::Phase::Awaiting && f.record()==playing && !f.game.remoteIdentity(),
            "Failed selected voice query published a result or used a fallback");return;
    }
    f.step();
    require(page->phase()==VoiceAnalysisPage::Phase::Granted && !f.game.remoteIdentity() && f.record()==before,
        "Playback did not finish on the current child, or granted access before clicking");
    require(buttons.get("voicescreen_access")->caption==(custom?"Voix acceptée":"Access granted"),
        "Voice result ignored the selected catalog");
    ButtonManager retired;ButtonManager::Replacement attached(retired,{});
    const std::array controls{oldButton};attached.attach(controls);attached.commit();retired.activate(oldButton->id());
    require(!page->takeAccessRequest(),"Retired callback operated a replacement child");
    auto authentication=page->authenticate();require(bool(authentication),"Accepted child did not retain an identity");
    require(authentication->principal()==(custom?RemotePrincipal{"Lua voice",7}:RemotePrincipal{"Admin",1}),
        "Live child replaced selected voice policy");
    auto prepared=f.game.prepareHighSecurityReturn(page->presentation(),std::move(*authentication));
    const auto *computer=prepared.state().findComputer(Test::companyInternal);
    require(computer->highSecurity->at(1).security==(custom?7:1) && computer->highSecurity->at(0).security==10 &&
        computer->highSecurity->at(2).security==10 && f.record()==before,
        "Voice return captured another child or published before destination preflight");
    auto retry=page->authenticate();require(bool(retry),"Failed destination preflight consumed the displayed voice result");
    auto start=page->preparePlayback(VoicePlaybackAction::Start,{});require(start->current(),"Start preparation not current");start->publish();
    rejects([&]{f.game.commitHighSecurity(prepared);});rejects([&]{f.game.commitAuthentication(*retry);});
    require(f.record()==before && !f.game.remoteIdentity(),"Replayed voice result retained an old return capability");
    auto denied=page->preparePlayback(VoicePlaybackAction::Finish,"not Speaker");require(denied->current(),"Denied result not current");denied->publish();
    require(page->phase()==VoiceAnalysisPage::Phase::Denied && !page->authenticate(),"Mismatching voice retained old identity");
    page->reload(*shared.content, tick);
    buttons.activate("voicescreen_access");
    require(page->phase() == VoiceAnalysisPage::Phase::Denied && !page->takeAccessRequest() &&
                !page->authenticate() && buttons.get("voicescreen_access")->caption == "Access denied",
            "Reload lost a denial or manufactured access");
    auto stale=page->preparePlayback(VoicePlaybackAction::Finish,"Speaker");++f.game.state()->date;
    require(!stale->current() && page->phase()==VoiceAnalysisPage::Phase::Denied,"Changed world retained a prepared child result");
    --f.game.state()->date;
    Debug::configure({3, std::uint64_t{1} << static_cast<unsigned>(Debug::Component::Scripts)});
    auto accepted = page->preparePlayback(VoicePlaybackAction::Finish, "Speaker");
    require(accepted->current(), "Fresh voice result not current");
    accepted->publish();
    const auto previous = page->presentation();
    auto granted = page->authenticate();
    auto oldReturn = f.game.prepareHighSecurityReturn(previous, std::move(*granted));
    const auto oldAccess = buttons.get("voicescreen_access");
    buttons.activate(oldAccess->id());
    auto &administrator = f.game.state()->companyWorld->companies[0].administrator;
    const auto originalAdministrator = std::exchange(administrator, std::nullopt);
    rejects([&] { page->reload(*shared.content, tick); });
    administrator = originalAdministrator;
    require(previous->active() && buttons.contains(oldAccess), "Stale world replaced the current voice proof");
    page->reload(*shared.content, tick);
    rejects([&] { f.game.commitHighSecurity(oldReturn); });
    require(!previous->active() && !page->takeAccessRequest() && !buttons.contains(oldAccess) &&
                page->phase() == VoiceAnalysisPage::Phase::Granted && page->authenticate() && f.record() == before,
            "Reload retained a pending return or lost a checked voice result");
    ButtonManager staleButtons;
    ButtonManager::Replacement attach(staleButtons, {});
    const std::array staleControls{oldAccess};
    attach.attach(staleControls);
    attach.commit();
    staleButtons.activate(oldAccess->id());
    require(!page->takeAccessRequest(), "Old Access callback operated the reloaded page");
    now+=4000;page->update(5000);
    check(SDL_SetRenderClipRect(&renderer,nullptr));check(SDL_SetRenderDrawColor(&renderer,0,0,0,255));check(SDL_RenderClear(&renderer));
    const SDL_Rect clip{10,11,12,13};check(SDL_SetRenderClipRect(&renderer,&clip));page->draw();SDL_Rect retainedClip{};
    check(SDL_GetRenderClipRect(&renderer,&retainedClip));require(SDL_RenderClipEnabled(&renderer) && retainedClip.x==10 && retainedClip.h==13,"Voice drawing lost clip");
    check(SDL_SetRenderClipRect(&renderer,nullptr));
    auto pixels=std::unique_ptr<SDL_Surface,decltype(&SDL_DestroySurface)>(SDL_RenderReadPixels(&renderer,nullptr),SDL_DestroySurface);check(bool(pixels));
    const auto pixel = [&](int x, int y) {
        std::uint8_t r, g, b, a;
        check(SDL_ReadSurfacePixel(pixels.get(), x, y, &r, &g, &b, &a));
        return Rgb{r, g, b};
    };
    const auto edge = pixel(75, 225);
    require(edge.r == 255 && edge.g == 255 && edge.b == 255 && pixel(60, 190).b > pixel(410, 190).b,
            "Voice waveform border or panel gradient was lost");
    const auto indicator = pixel(303, 303);
    require(custom ? indicator.g != 150 : (indicator.g == 150 && !indicator.r && !indicator.b),
            "Granted indicator did not switch between the fixture image and translated text");
    check(SDL_SaveBMP(pixels.get(),path(root/(custom?"voice-child-custom.bmp":"voice-child.bmp")).c_str()));
    buttons.activate("voicescreen_access");require(page->takeAccessRequest() && !page->takeAccessRequest(),"Granted Access request not consumed once");
    auto result=page->authenticate();auto returned=f.game.prepareHighSecurityReturn(page->presentation(),std::move(*result));
    f.game.commitHighSecurity(returned);
    Debug::configure({});
    require(!page->current() && f.game.remoteIdentity() && !f.game.remotePrincipal() && !f.game.permitsRemote(RemoteOperation::ReadLogs),
        "Voice child supplied full authority or kept its old page live");
    const auto *bank=f.game.state()->findComputer(Test::companyInternal);
    require(bank->highSecurity->at(1).security==(custom?7:1) && bank->highSecurity->at(0).security==10 && bank->highSecurity->at(2).security==10,
        "Voice return satisfied password or cypher");
    rejects([&]{page->authenticate();});
    page.reset();
    page=std::make_unique<VoiceAnalysisPage>(renderer,shared,buttons,messages,f.game,*f.game.state(),tick,10,[&]{return now;});page->start();
    auto sameRoute=page->preparePlayback(VoicePlaybackAction::Finish,"Speaker");sameRoute->publish();
    auto oldEpoch=page->authenticate();f.connect(Test::companyInternal);const auto reconnected=f.record();
    rejects([&]{f.game.commitAuthentication(*oldEpoch);});
    require(!page->current() && f.record()==reconnected,"Same-route reconnect retained old voice authority");
}
void playbackPresentation(Fixture &f, SDL_Renderer &renderer, const fs::path &root, const fs::path &base) {
    stage = "voice playback presentation";
    using namespace Test::Scenario;
    f.connect(Test::companyInternal);
    auto &shared = *f.shared;
    ButtonManager buttons;
    MessageBox messages(shared.data, buttons, shared.assets->fonts, *shared.content, "en", 1024, 768);
    double now = 0;
    std::map<std::string, ContentSet> views;
    VoiceAnalysisPage page(renderer, shared, buttons, messages, f.game, *f.game.state(), 0, 8, [&] { return now; });
    page.start();
    const auto world = f.record();
    std::unique_ptr<VoiceAnalyserCommit> pending;
    Snapshots<std::shared_ptr<Button>> controls;
    Snapshots<std::shared_ptr<HighSecurityPresentation>> proofs;
    const auto access = [&] { return buttons.get("voicescreen_access"); };
    std::string diagnostic;
    const auto accepted = [&](auto action) {
        diagnostic.clear();
        try {
            action();
            return true;
        } catch (const std::exception &error) {
            diagnostic = error.what();
            require(diagnostic.find("analyser-private-marker") == diagnostic.npos, "Private error leaked");
            return false;
        }
    };
    const auto script = Detail::readFile(root / "voice_playback_presentation.lua", maxScriptSourceBytes);
    ScriptProgram scenario(std::string(script.begin(), script.end()), "voice_playback_presentation.lua", {
        {"reload", {String}, Boolean, [&](Args args) {
            const auto pack = leaf(text(args[0]));
            if (!views.contains(pack))
                views.emplace(pack, ContentSet::load({base, root / "voice-visual-waveform", root / pack}, &shared.data));
            return accepted([&] { page.reload(views.at(pack), static_cast<std::uint32_t>(now)); });
        }},
        {"prepare", {String}, Boolean, [&](Args args) {
            const auto &event = text(args[0]);
            require(event == "start" || event == "matched" || event == "mismatched", "Unknown playback request");
            const auto action = event == "start" ? VoicePlaybackAction::Start : VoicePlaybackAction::Finish;
            return accepted([&] { pending = page.preparePlayback(action, event == "matched" ? "Speaker" : "Mismatch"); });
        }},
        {"pending", {}, Boolean, [&](Args) { return pending && pending->current(); }},
        {"diagnostic", {}, String, [&](Args) { return diagnostic; }},
        {"publish", {}, Nil, [&](Args) -> ScriptValue { pending->publish(); return {}; }},
        {"control", {}, Integer, [&](Args) { return controls.capture(access()); }},
        {"caption", {}, String, [&](Args) { return access()->caption; }},
        {"proof", {}, Integer, [&](Args) { return proofs.capture(page.presentation()); }},
        {"proof_active", {Integer}, Boolean, [&](Args args) {
            const auto &proof = proofs.at(static_cast<std::size_t>(number(args[0])));
            return proof && proof->active();
        }},
        {"can_authenticate", {}, Boolean, [&](Args) { return page.authenticate().has_value(); }},
        {"access", {}, Boolean, [&](Args) {
            buttons.activate(access()->id());
            return page.takeAccessRequest();
        }},
        {"tick", {Integer}, Nil, [&](Args args) -> ScriptValue {
            now += number(args[0]);
            page.update(static_cast<std::uint32_t>(now));
            return {};
        }},
        {"wave", {Integer}, Boolean, [&](Args args) {
            return voicePlotDrawsHeight(page, renderer, buttons, static_cast<int>(number(args[0])));
        }},
        {"unchanged", {}, Boolean, [&](Args) { return f.record() == world && !f.game.remoteIdentity(); }},
    });
    scenario.invoke("run");
}

void reloadWindow(Fixture &f, Desktop &page, SDL_Renderer &renderer, TaskHandle task, TaskHandle other,
                  std::uint32_t &now) {
    auto target = f.gatewayTarget(task, f.addSample());
    f.game.commitFileTarget(target);
    for (int i = 0; i < 120 && f.game.voiceAnalyser(task)->phase != VoiceAnalyserPhase::Ready; ++i)
        page.update(now += 100);
    require(f.game.voiceAnalyser(task)->phase == VoiceAnalyserPhase::Ready, "Analyser reload needs a sample");
    f.game.state()->speed = 0;
    f.game.playVoiceAnalyser(task);
    const auto playing = *f.game.voiceAnalyser(task);
    require(playing.phase == VoiceAnalyserPhase::Playing && !page.takeSoundCommands().empty(),
            "Analyser reload needs an active playback presentation");
    page.update(now += 250);

    const auto root = f.shared->developmentPacks.back().parent_path();
    Test::Scenario::DesktopInput input{&renderer, SDL_GetRenderWindow(&renderer), &page, now, {}};
    const auto bytes = Detail::readFile(root / "voice_analyser_reload.lua", maxScriptSourceBytes);
    auto bindings = input.bindings(f.shared->assets->theme, root, "");
    using enum ScriptKind;
    bindings.push_back({"move_pointer", {Integer, Integer}, Nil, [&](auto args) -> ScriptValue {
        input.point(static_cast<float>(std::get<std::int64_t>(args[0])),
                    static_cast<float>(std::get<std::int64_t>(args[1])), false);
        return {};
    }});
    ScriptProgram scenario(std::string(bytes.begin(), bytes.end()), "voice_analyser_reload.lua", std::move(bindings));
    const std::array<ScriptValue, 2> args{std::to_string(task.instance), std::to_string(other.instance)};
    scenario.invoke("reload", args);
    require(f.game.voiceAnalyser(task) && *f.game.voiceAnalyser(task) == playing &&
                f.game.tasks()->snapshot().size() == 2 && page.takeSoundCommands().empty(),
            "Reload changed playback, recreated a task, or replayed audio");
    f.select(task);
    scenario.invoke("raise_focus", args);
    require(f.game.tasks()->selected() == task && !f.game.voiceAnalyser(task)->followMouse,
            "Raise-only focus enabled following on an already selected task");
    scenario.invoke("follow", args);
    require(f.game.tasks()->selected() == task && f.game.voiceAnalyser(task)->followMouse &&
                f.game.voiceAnalyser(task)->phase == playing.phase && f.game.voiceAnalyser(task)->deadline == playing.deadline,
            "Replacement follow policy changed task selection or playback");
    f.game.tasks()->deselect();
}
void desktop(Fixture &f, SDL_Renderer &renderer, const fs::path &missingArt = {}) {
    const bool movedLayout = stage == "desktop-layout";
    const bool incompleteLayout = stage == "desktop-incomplete";
    stage += " Desktop launch";
    f.game.state()->gateway.snapshot.reset();
    Desktop page(renderer,*f.shared,f.game,*f.game.state(),0,Desktop::Entry::Restored);page.start(0);
    std::uint32_t now=0;
    const auto click=[&](std::string_view id) {
        const auto control=page.buttons().get(id);
        require(bool(control),"Missing Desktop control "+std::string(id)+": "+page.takeError().value_or("no error"));
        float x,y;check(SDL_RenderCoordinatesToWindow(&renderer,control->bounds.x+1.f,control->bounds.y+1.f,&x,&y));
        SDL_Event event{};event.type=SDL_EVENT_MOUSE_MOTION;event.motion.windowID=SDL_GetWindowID(SDL_GetRenderWindow(&renderer));
        event.motion.x=x;event.motion.y=y;page.event(event,++now);
        event={};event.type=SDL_EVENT_MOUSE_BUTTON_DOWN;event.button.windowID=SDL_GetWindowID(SDL_GetRenderWindow(&renderer));
        event.button.button=SDL_BUTTON_LEFT;event.button.x=x;event.button.y=y;page.event(event,++now);
        event.type=SDL_EVENT_MOUSE_BUTTON_UP;page.event(event,++now);
        page.update(now+=600);
        return page.takeSoundCommands();
    };
    click("okbutton 0 0 127.0.0.1");click("hud_software");click("hud_swmenu 10");
    std::string program;
    for (const auto &row : page.buttons().drawing())
        if (row.button->id().starts_with("hud_software ") && row.button->caption.starts_with(f.program)) program=row.button->id();
    require(!program.empty(), "Installed analyser missing from launcher");
    auto parked = missingArt;
    if (!missingArt.empty()) {
        parked += ".parked";
        fs::rename(missingArt, parked);
    }
    const auto cues = click(program);
    if (!missingArt.empty() || incompleteLayout) {
        if (!missingArt.empty()) fs::rename(parked, missingArt);
        const auto error = page.takeError();
        require(error && (!incompleteLayout || error->find("Missing Voice Analyser caption recipe 'played'") != std::string::npos) &&
                    page.messages().visible() && f.game.tasks()->snapshot().empty() &&
                    !page.buttons().get("svb_priority 0") &&
                    std::ranges::none_of(page.buttons().drawing(), [](const auto &row) {
                        return row.button->id().starts_with("analyser_");
                    }) &&
                    std::ranges::none_of(cues, [](const auto &cue) {
                        const auto *play = std::get_if<PlaySound>(&cue);
                        return play && play->resource == "sounds/runsoftware.wav";
                    }),
                "Rejected pack analyser launch published a task, control or run cue");
        return;
    }
    const auto h = f.game.tasks()->first(f.program);
    require(h && f.game.voiceAnalyser(h), "Launcher did not create typed analyser task");
    const auto suffix = std::to_string(h.instance);
    const auto title = page.buttons().get("analyser_title " + suffix);
    require(title && (!movedLayout || (title->bounds.x == 219 && title->caption == "Sample studio")),
            "Desktop did not attach the selected analyser view");
    require(!f.game.voiceAnalyser(h)->followMouse,"Desktop launch changed the initial follow flag");
    click("hud_software");click("hud_swmenu 10");click(program);
    const auto records=f.game.tasks()->snapshot();
    require(records.size()==2,"Second analyser did not launch independently");
    const auto topTitle=[&] {
        std::string title;
        for(const auto &row:page.buttons().drawing())
            if(row.button->id().starts_with("analyser_title "))title=row.button->id();
        return title;
    };
    require(topTitle()!="analyser_title "+suffix,"Second analyser was not raised");
    const auto before=*f.game.voiceAnalyser(h);
    const auto textId = "analyser_text " + suffix;
    const auto beforeCaption = page.buttons().get(textId)->caption;
    click("svb_priority 0");
    const auto &after=*f.game.voiceAnalyser(h);
    require(topTitle()=="analyser_title "+suffix && after.phase==before.phase && after.sample==before.sample &&
        page.buttons().get(textId)->caption == beforeCaption && after.followMouse==before.followMouse,
        "CPU Show failed to raise the existing analyser without resetting it");
    if (!f.shared->developmentPacks.empty())
        reloadWindow(f, page, renderer, h, records.back().handle, now);
    if (f.program == "Voice_Studio") {
        auto target = f.gatewayTarget(h, f.addSample());
        f.game.commitFileTarget(target);
        require(f.game.voiceAnalyser(h)->phase == VoiceAnalyserPhase::DownloadStart,
                "Pack analyser could not use the gateway definitions loaded at launch");
    }
    click("analyser_close "+suffix);require(!f.game.voiceAnalyser(h),"Desktop Close retained task");
}
void restoredRecording(Fixture &f, const FileData &expected) {
    require(f.game.tasks()->snapshot().empty(), "Restore retained transient tasks");
    const auto task = f.launch();
    auto view = std::make_shared<View>();
    f.game.attachVoiceAnalyser(task, view);
    const auto &bank = f.game.state()->gateway.files;
    const auto stored = std::ranges::find_if(bank.entries(), [&](const auto &file) {
        return file && file->data == expected;
    });
    require(stored != bank.entries().end(), "Fresh-process restore lost recording metadata");
    const auto slot = bank.memoryIndex(static_cast<std::int32_t>(stored - bank.entries().begin()));
    auto target = f.gatewayTarget(task, slot);
    f.game.commitFileTarget(target);
    f.step();
    for (int tick = 0; tick < 100 && f.game.voiceAnalyser(task)->phase != VoiceAnalyserPhase::Ready; ++tick) f.step();
    f.game.playVoiceAnalyser(task);
    require(view->last->playVoice == 2, "Restored recording cannot play");
}

void run(const fs::path &root,const fs::path &data,const fs::path &base,const fs::path &font,bool restore) {
    if (restore) {
        {
            Fixture original(root, data, base, font, "persist", 2, {}, true);
            restoredRecording(original, defaultRecording());
        }
        Fixture replacement(root, data, base, font, "metadata-persist", 2, "voice-recording-metadata", true);
        restoredRecording(replacement, customRecording());
        return;
    }
    check(SDL_Init(SDL_INIT_VIDEO));struct Quit{~Quit(){SDL_Quit();}}quit;
    auto window=std::unique_ptr<SDL_Window,decltype(&SDL_DestroyWindow)>(SDL_CreateWindow("Analyser",1024,768,0),SDL_DestroyWindow);check(bool(window));
    auto renderer=std::unique_ptr<SDL_Renderer,decltype(&SDL_DestroyRenderer)>(SDL_CreateRenderer(window.get(),nullptr),SDL_DestroyRenderer);check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(),1024,768,SDL_LOGICAL_PRESENTATION_LETTERBOX));
    {Fixture f(root,data,base,font,"observers");observers(f);}
    for (const std::string provider : {"voice-recording-flow", "voice-invalid-recording"}) {
        Fixture f(root, data, base, font, provider, 2, provider);
        recordingFlow(f, provider == "voice-invalid-recording");
    }
    {
        Fixture f(root, data, base, font, "voice-complete-at-deadline", 2, "voice-complete-at-deadline");
        phaseCompletion(f);
    }
    for (const std::string provider : {"voice-phase-timing", "voice-invalid-analysis", "voice-invalid-playback"}) {
        Fixture f(root, data, base, font, provider, 2, provider);
        phaseTiming(f, provider);
    }
    {
        Fixture f(root, data, base, font, "voice-tick-hold-stored", 2, "voice-tick-hold-stored");
        storedTickRoute(f);
    }
    {Fixture f(root,data,base,font,"persist");files(f,false,true);}
    {
        Fixture f(root, data, base, font, "metadata-persist", 2, "voice-recording-metadata");
        files(f, false, true, 2, customRecording());
    }
    {
        Fixture f(root, data, base, font, "invalid-metadata", 2, "voice-invalid-metadata");
        const auto task = f.launch();
        auto view = std::make_shared<View>();
        f.game.attachVoiceAnalyser(task, view);
        ready(f, task, view);
        const auto before = f.record();
        const auto state = *f.game.voiceAnalyser(task);
        bool prepared = false;
        view->preflight = [&] { prepared = true; };
        rejects([&] { f.gatewayTarget(task, -1); });
        require(!prepared && *f.game.voiceAnalyser(task) == state && f.record() == before,
                "Invalid recording metadata published a candidate");
    }
    {Fixture f(root,data,base,font,"custom",2,"custom");files(f,true,false);}
    {
        Fixture f(root,data,base,font,"selected-legacy-file-target",1,"voice-legacy-file-target");
        files(f, false, false, 1);
    }
    {
        Fixture f(root,data,base,font,"invalid-file-target",2,"voice-invalid-file-target");
        const auto slot = f.addSample();
        const auto task = f.launch();
        auto view = std::make_shared<View>();
        f.game.attachVoiceAnalyser(task, view);
        const auto before = f.record();
        bool prepared = false;
        view->preflight = [&] { prepared = true; };
        rejects([&] { f.gatewayTarget(task, slot); });
        require(!prepared && f.game.voiceAnalyser(task)->phase == VoiceAnalyserPhase::Awaiting &&
                    f.game.tasks()->selected() == task && f.record() == before,
                "Invalid Voice Analyser file-target action published a candidate");
    }
    for (const std::string provider : {"voice-download-hold", "voice-invalid-download"}) {
        Fixture f(root, data, base, font, provider, 2, provider);
        downloadFlow(f, provider == "voice-invalid-download");
    }
    {Fixture f(root,data,base,font,"guards");failures(f);}
    {Fixture f(root,data,base,font,"remote");remote(f);}
    {
        Fixture f(root, data, base, font, "remote-paused", 2, "voice-download-hold-disconnected");
        remote(f, true);
    }
    {Fixture f(root,data,base,font,"storage");storage(f);}
    {Fixture f(root,data,base,font,"logging");logging(f);}
    {Fixture f(root,data,base,font,"desktop");desktop(f,*renderer);}
    {Fixture f(root,data,base,font,"desktop-pack",2,"voice-launch");desktop(f,*renderer);}
    {Fixture f(root,data,base,font,"desktop-pack-rollback",2,"voice-launch");
        desktop(f,*renderer,root / "graphics/software/play_h.tif");}
    {Fixture f(root,data,base,font,"desktop-layout",2,"voice-layout");desktop(f,*renderer);}
    {Fixture f(root,data,base,font,"desktop-incomplete",2,"voice-incomplete");desktop(f,*renderer);}
    {Fixture f(root,data,base,font,"voice-timing");timing(f,*renderer,base,root);}
    {Fixture f(root,data,base,font,"voice-release-order");releaseOrder(f,*renderer,base,root);}
    {Fixture f(root,data,base,font,"voice-play-visibility");playVisibility(f,*renderer,base,root);}
    {Fixture f(root,data,base,font,"desktop-reload");
        f.shared->developmentPacks = {base, root / "voice-reload"}; desktop(f,*renderer);}
    {Fixture f(root,data,base,font,"child-waveform",2,"voice-waveform");waveformProvider(f,*renderer,false);}
    {Fixture f(root,data,base,font,"child-waveform-incomplete",2,"voice-waveform-incomplete");waveformProvider(f,*renderer,true);}
    {Fixture f(root,data,base,font,"child");child(f,*renderer,root,base,false);}
    {Fixture f(root,data,base,font,"child-custom",2,"voice-custom");child(f,*renderer,root,base,true);}
    {Fixture f(root,data,base,font,"child-error",2,"voice-error");child(f,*renderer,root,base,false,true);}
    {Fixture f(root,data,base,font,"child-indicator",2,"voice-visual-waveform");playbackPresentation(f,*renderer,root,base);}
    {Fixture f(root,data,base,font,"child-bad-text",2,"voice-bad-text");f.connect(Test::companyInternal);
        ButtonManager b;MessageBox m(f.shared->data,b,f.shared->assets->fonts,*f.shared->content,"en",1024,768);
        const auto before=f.record();rejects([&]{VoiceAnalysisPage page(*renderer,*f.shared,b,m,f.game,*f.game.state(),0,0);});
        require(b.drawing().empty() && f.record()==before,"Bad voice catalog published controls or world");}
    {Fixture f(root,data,base,font,"ui");ui(f,*renderer,root,false);}
    {Fixture f(root,data,base,font,"text",2,"text");ui(f,*renderer,root,true);}
    {Fixture f(root,data,base,font,"v1",1);const auto slot=f.addSample();const auto h=f.launch(1);auto view=std::make_shared<View>();f.game.attachVoiceAnalyser(h,view);
        auto target=f.gatewayTarget(h,slot);f.game.commitFileTarget(target);require(f.game.voiceAnalyser(h)->phase==VoiceAnalyserPhase::Awaiting,"Version 1 accepted file input");ready(f,h,view);
        auto store=f.gatewayTarget(h,-1);require(!store.bankAfter(),"Version 1 proposed a recording write");f.game.commitFileTarget(store);
        require(f.game.voiceAnalyser(h)->phase==VoiceAnalyserPhase::Ready,"Version 1 changed phase on a storage target");}
    {Fixture f(root,data,base,font,"bad-text",2,"bad-text");const auto h=f.launch();ButtonManager b;std::vector<SoundCommand>a;
        MessageBox m(f.shared->data,b,f.shared->assets->fonts,*f.shared->content,"en",1024,768);
        const auto before=f.record();rejects([&]{VoiceAnalyserWindow v(*renderer,*f.shared,b,m,f.game,h,a,0,{},{});});
        require(f.record()==before && b.drawing().empty(),"Bad catalog published controls or world");}
    {Fixture f(root,data,base,font,"error",2,"error");const auto slot=f.addSample();const auto h=f.launch();auto view=std::make_shared<View>();f.game.attachVoiceAnalyser(h,view);
        const auto before=f.record();rejects([&]{f.gatewayTarget(h,slot);});require(f.record()==before && f.game.voiceAnalyser(h)->phase==VoiceAnalyserPhase::Awaiting,"Failed selected load fell back or published");}
    {Fixture f(root,data,base,font,"bad-work",2,"bad-work");const auto slot=f.addSample();const auto h=f.launch();
        auto view=std::make_shared<View>();f.game.attachVoiceAnalyser(h,view);const auto before=f.record();
        auto load=f.gatewayTarget(h,slot);f.game.commitFileTarget(load);f.step();rejects([&]{f.step();});
        require(!f.game.voiceAnalyser(h) && f.record()==before,"Failed selected work fell back or published a file");}
    std::cout<<"Live analyser acquisition, deadlines, playback, selected file work, publication guards and C++ controls passed\n";
}
} // namespace
int main(int argc,char *argv[]) {
    try {if(argc!=5 && argc!=6)return 2;run(fs::path(argv[1]),fs::path(argv[2]),fs::path(argv[3]),fs::path(argv[4]),argc==6);return 0;}
    catch(const std::exception &why){std::cerr<<stage<<": "<<why.what()<<'\n';return 1;}
}
