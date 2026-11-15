// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/desktop.h"
#include "game/company_world.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include "resources/resources.h"
#include "content/sha256.h"
#include <SDL3/SDL_main.h>
#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>

namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
using Json = nlohmann::json;
void require(bool value, const std::string &why) { if (!value) throw std::runtime_error(why); }
void check(bool value) { if (!value) throw std::runtime_error(SDL_GetError()); }
std::string utf8(const fs::path &path) { const auto s = path.u8string(); return {s.begin(), s.end()}; }
std::string recordHash(const SessionState &state, const ContentSet &content) {
    const auto bytes = encodeSessionRecord(state, content);
    return ContentDetail::sha256({reinterpret_cast<const char *>(bytes.data()), bytes.size()});
}
struct Tour {
    SDL_Renderer &renderer;
    CatalogLoginData &shared;
    GameSession &session;
    Desktop desktop;
    fs::path captures;
    std::uint32_t now = 0;
    unsigned frames = 0;
    Tour(SDL_Renderer &r, CatalogLoginData &s, GameSession &game, fs::path capture)
        : renderer(r), shared(s), session(game), desktop(r, s, game, *game.state(), 0, Desktop::Entry::Restored),
          captures(std::move(capture)) {
        desktop.start(0);
        click("okbutton 0 0 127.0.0.1");
        wait(12);
    }
    std::shared_ptr<Button> button(std::string_view id) {
        auto value = desktop.buttons().get(id);
        if (!value) throw std::runtime_error("Missing mission control " + std::string(id) + ": " + desktop.takeError().value_or("none"));
        return value;
    }
    void click(std::string_view id) {
        desktop.draw(); check(SDL_RenderPresent(&renderer));
        const auto bounds = button(id)->bounds;
        float x, y;
        check(SDL_RenderCoordinatesToWindow(&renderer, bounds.x + 2.f, bounds.y + 2.f, &x, &y));
        for (const auto type : {SDL_EVENT_MOUSE_MOTION, SDL_EVENT_MOUSE_BUTTON_DOWN, SDL_EVENT_MOUSE_BUTTON_UP}) {
            SDL_Event e{}; e.type = type;
            if (type == SDL_EVENT_MOUSE_MOTION) {
                e.motion.windowID = SDL_GetWindowID(SDL_GetRenderWindow(&renderer)); e.motion.x = x; e.motion.y = y;
            } else {
                e.button.windowID = SDL_GetWindowID(SDL_GetRenderWindow(&renderer));
                e.button.button = SDL_BUTTON_LEFT; e.button.x = x; e.button.y = y;
            }
            desktop.event(e, ++now);
        }
    }
    void frame(std::uint32_t elapsed = 101) {
        session.updateClock(now += elapsed);
        desktop.update(now);
        if (++frames % 5 == 0) { desktop.draw(); check(SDL_RenderPresent(&renderer)); }
        if (const auto error = desktop.takeError()) {
            auto context = *error;
            for (const auto &task : session.tasks()->snapshot())
                if (const auto *copy = session.fileCopier(task.handle))
                    context += "; copier=" + std::to_string(task.handle.instance) + " phase=" +
                        std::to_string(static_cast<int>(copy->phase)) + " work=" + std::to_string(copy->completed) +
                        "/" + std::to_string(copy->required);
            throw std::runtime_error(context);
        }
        require(!desktop.messages().visible(), "Mission journey opened an error dialog: " + std::string(desktop.messages().text()));
    }
    void wait(unsigned count) { while (count--) frame(); }
    template<class F> void until(F done, const char *why, unsigned limit = 2400) {
        for (unsigned i = 0; i < limit && !done(); ++i) frame();
        require(done(), why);
    }
    void capture(std::string_view name) {
        if (captures.empty()) return;
        fs::create_directories(captures);
        desktop.draw();
        std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> pixels(
            SDL_RenderReadPixels(&renderer, nullptr), SDL_DestroySurface);
        check(bool(pixels));
        check(SDL_SaveBMP(pixels.get(), utf8(captures / (std::string(name) + ".bmp")).c_str()));
    }
    void connect(std::string_view address, bool bounced = false) {
        require(!session.state()->connected, "Connection requires the local gateway");
        if (bounced) {
            click("worldmap_smallmap"); wait(10);
            if (session.state()->route.size() > 1) click("worldmap_cancel");
            for (const auto relay : {"458.615.48.651", "234.773.0.666", "128.185.0.8"})
                click("worldmap " + std::string(relay));
            click("worldmap " + session.state()->account.bank);
            if (address != "128.185.0.4") click("worldmap 128.185.0.4");
            click("worldmap " + std::string(address));
            click("worldmap_connect");
        } else {
            const auto &links = session.state()->links;
            const auto found = std::ranges::find(links, address);
            require(found != links.end(), "Missing mission link");
            click("linksscreen_link " + std::to_string(found - links.begin()));
        }
        until([&] { return session.state()->connected && !desktop.buttons().get("dialler.number"); }, "Connection did not finish");
        require(session.state()->route.back() == address && (!bounced || session.state()->route.size() >= 6),
                "UI connection did not retain the selected destination/relay route");
        wait(12);
    }
    void disconnect() {
        click("worldmap_connect");
        require(!session.state()->connected && !session.remotePrincipal() && !session.security(),
                "Mission disconnect retained authority or tracing");
        click("disconnectedscreen_click 0 127.0.0.1"); wait(12);
    }
    void internal() {
        connect("128.185.0.8");
        click("useridscreen_code 0"); wait(40);
        click("useridscreen_proceed"); wait(12);
        require(session.permitsRemote(RemoteOperation::ListMissions), "Internal Services login failed");
    }
    TaskHandle launch(std::string_view title, unsigned category) {
        if (desktop.buttons().get("hud_swmenu 1")) click("hud_software");
        click("hud_software"); wait(6);
        click("hud_swmenu " + std::to_string(category)); wait(5);
        std::string program;
        for (const auto &row : desktop.buttons().drawing())
            if (row.button->id().starts_with("hud_software ") && row.button->caption.starts_with(title)) program = row.button->id();
        require(!program.empty(), "Installed mission tool is missing from its menu");
        if (title == "File_Deleter" || title == "Decrypter") {
            capture(title == "Decrypter" ? "decrypter-menu" : "deleter-menu");
        }
        const auto caption = button(program)->caption;
        click(program);
        const auto task = session.tasks()->selected();
        require(bool(task) && session.tasks()->record(task)->title == title,
                "Installed mission tool " + std::string(title) + " clicked " + caption + " selected " +
                    (task ? session.tasks()->record(task)->title : "none"));
        return task;
    }
    void hack(std::string_view address, bool ordinary) {
        connect(address, true);
        if (!ordinary) { click("messagescreen_click 1 128.185.0.4"); wait(3); }
        const auto task = launch("Password_Breaker", 4);
        click("useridscreen_image");
        require(session.security() && session.security()->progress.tracing, "Password target did not start tracing");
        const auto expected = ordinary ? session.state()->findComputer(address)->accounts()[0].password : "rosebud";
        until([&] { return button("useridscreen_code")->caption == expected; }, "Password reveal did not finish");
        require(!session.remotePrincipal(), "Password discovery granted access before Proceed");
        if (session.passwordBreaker(task)) click("passwordbreaker_close " + std::to_string(task.instance));
        if (ordinary) {
            disconnect();
            connect(address, true);
            click("useridscreen_code 0");
            until([&] { return button("useridscreen_code")->caption == expected; },
                  "Remembered ordinary access code did not populate UserID after reconnect");
        }
        click("useridscreen_proceed"); wait(12);
        require(session.permitsRemote(RemoteOperation::ListFiles), "Discovered credentials did not grant file access");
        click("menuscreentext 0 " + std::string(ordinary ? "2 " : "4 ") + std::string(address));
        wait(12);
    }
    FileData copy(std::string_view address, std::string_view title) {
        const auto *host = session.state()->findHost(address);
        require(host && host->files && session.state()->route.back() == address, "Copy requires the actual connected file bank");
        const auto &bank = *host->files;
        const auto before = bank;
        const auto found = std::ranges::find_if(bank.entries(), [&](const auto &file) { return file && file->data.title == title; });
        require(found != bank.entries().end(), "Generated objective has no actual target Data");
        const auto data = (*found)->data;
        const auto copier = launch("File_Copier", 1);
        std::string source;
        for (unsigned i = 0; i < 15; ++i)
            if (const auto row = desktop.buttons().get("fileserverscreen_file " + std::to_string(i));
                row && row->caption.starts_with(data.title + "    ")) source = row->id();
        require(!source.empty(), "Generated Data is absent from the visible file-server rows");
        click(source);
        until([&] { return session.fileCopier(copier)->phase == FileCopierPhase::Destination; }, "Mission download did not finish");
        click("hud_memory"); wait(12);
        const auto slot = session.state()->gateway.files.findPlacement(data);
        require(slot && *slot < 48, "No visible gateway placement for copied mission file");
        click("memory_block " + std::to_string(*slot)); wait(3);
        require(session.state()->gateway.files.atMemory(*slot)->data == data && bank == before,
                "Copied mission Data changed its source or metadata");
        capture("memory");
        click("hud_memory");
        SDL_Event drop{}; drop.type = SDL_EVENT_MOUSE_BUTTON_UP; drop.button.button = SDL_BUTTON_RIGHT;
        drop.button.windowID = SDL_GetWindowID(SDL_GetRenderWindow(&renderer)); drop.button.x = 200; drop.button.y = 600;
        desktop.event(drop, ++now);
        click("filecopier_close " + std::to_string(copier.instance));
        frame();
        require(!session.fileCopier(copier), "Copied-file window did not retire after its visible Close control");
        return data;
    }
    FileData erase(std::string_view address, std::string_view title, bool custom) {
        const auto *host = session.state()->findHost(address);
        require(host && host->files && session.state()->route.back() == address,
                "Deletion requires the actual connected target bank");
        const auto &bank = *host->files;
        const auto found = std::ranges::find_if(bank.entries(), [&](const auto &file) { return file && file->data.title == title; });
        require(found != bank.entries().end(), "Generated deletion objective has no target Data");
        const auto data = (*found)->data;
        const auto id = (*found)->id;
        const auto player = session.state()->gateway.files;
        auto retained = bank;
        require(retained.erase(id), "Cannot prepare expected deletion bank");
        const auto task = launch("File_Deleter", 1);
        std::string source;
        for (unsigned i = 0; i < 15; ++i)
            if (const auto row = desktop.buttons().get("fileserverscreen_file " + std::to_string(i));
                row && row->caption.starts_with(data.title + "    ")) source = row->id();
        require(!source.empty(), "Generated deletion file is absent from visible File Server rows");
        click(source);
        require(session.fileDeleter(task) && session.fileDeleter(task)->required == data.size * (custom ? 3 : 9),
                "Paid deletion task ignored selected work cost");
        until([&] { return !bank.find(id); }, "Paid mission deletion did not finish");
        require(bank == retained && session.state()->gateway.files == player,
                "Paid deletion removed unrelated target data or changed player files");
        capture("deleted");
        SDL_Event drop{}; drop.type = SDL_EVENT_MOUSE_BUTTON_UP; drop.button.button = SDL_BUTTON_RIGHT;
        drop.button.windowID = SDL_GetWindowID(SDL_GetRenderWindow(&renderer)); drop.button.x = 200; drop.button.y = 600;
        desktop.event(drop, ++now);
        click("filedeleter_close " + std::to_string(task.instance));
        frame();
        require(!session.fileDeleter(task), "Paid deletion window did not retire through Close");
        return data;
    }
    void clearLocal(std::string_view title) {
        auto &bank = session.state()->gateway.files;
        const auto found = std::ranges::find_if(bank.entries(), [&](const auto &f) { return f && f->data.title == title; });
        require(found != bank.entries().end(), "Completed copied file disappeared before Memory cleanup");
        const auto index = static_cast<std::int32_t>(found - bank.entries().begin());
        const auto id = (*found)->id;
        auto expected = bank;expected.erase(id);
        const auto task = launch("File_Deleter", 1);
        click("hud_memory");wait(12);click("memory_block " + std::to_string(bank.memoryIndex(index)));
        until([&] { return !bank.find(id); }, "Memory cleanup did not finish");
        require(bank == expected, "Memory cleanup changed unrelated files");
        SDL_Event drop{};drop.type=SDL_EVENT_MOUSE_BUTTON_UP;drop.button.button=SDL_BUTTON_RIGHT;
        drop.button.windowID=SDL_GetWindowID(SDL_GetRenderWindow(&renderer));drop.button.x=200;drop.button.y=600;
        desktop.event(drop,++now);click("filedeleter_close " + std::to_string(task.instance));frame();click("hud_memory");
    }
    FileData decrypt(FileData data, bool custom) {
        auto &bank = session.state()->gateway.files;
        const auto found = std::ranges::find_if(bank.entries(), [&](const auto &f) { return f && f->data == data; });
        require(found != bank.entries().end() && data.encrypted > 0, "Decryption requires the actual encrypted copy");
        const auto index = static_cast<std::int32_t>(found - bank.entries().begin());
        auto expected = bank;
        require(expected.setEncryption((*found)->id, 0), "Cannot prepare expected decrypted bank");
        const auto task = launch("Decrypter", 4);
        require(session.tasks()->record(task)->version == (custom ? 1.f : 3.f), "Shop/launcher lost the purchased Decrypter version");
        click("hud_memory");wait(12);
        click("memory_block " + std::to_string(bank.memoryIndex(index)));
        require(session.decrypter(task)->required == data.size * (custom ? 3 : 90), "Paid decryption ignored the selected work cost");
        until([&] { return session.decrypter(task)->phase == DecrypterPhase::Finished; }, "Paid decryption did not finish");
        require(session.decrypter(task)->outcome == DecryptionOutcome::Decrypted && bank == expected,
                "Paid decryption failed or changed unrelated local files");
        capture("decrypted");
        SDL_Event drop{};drop.type=SDL_EVENT_MOUSE_BUTTON_UP;drop.button.button=SDL_BUTTON_RIGHT;
        drop.button.windowID=SDL_GetWindowID(SDL_GetRenderWindow(&renderer));drop.button.x=200;drop.button.y=600;
        desktop.event(drop,++now);
        click("decrypter_close " + std::to_string(task.instance));frame();
        click("hud_memory");
        require(!session.decrypter(task), "Decryption Close retained its task");
        data.encrypted = 0;return data;
    }
    void accept(const SessionMissionOffer &job) {
        internal();click("menuscreentext 1 4 128.185.0.8");wait(12);
        const auto &offers = session.state()->missionBoard->offers;
        const auto found = std::ranges::find(offers, job.mission.id, [](const auto &o) { return o.mission.id; });
        require(found != offers.end() && found - offers.begin() < 12, "Required journey offer is outside the board page");
        const auto balance = session.state()->account.balance;
        click("BBmessage " + std::to_string(found - offers.begin()));
        until([&] { return button("bbs_details")->caption == formatSessionText(*shared.content, "en", job.publicDetails); }, "Job terms did not reveal");
        click("bbs_accept");wait(12);
        require(session.state()->missions.size() == 1 && session.state()->missions.front() == job.mission &&
                    session.state()->account.balance == balance, "Board acceptance changed terms or paid early");
        disconnect();
    }
    enum class Submission { Complete, Retry };
    void submit(std::uint32_t mission, std::optional<FileData> data = {}, Submission result = Submission::Complete) {
        const auto &missions = session.state()->missions;
        const auto found = std::ranges::find(missions, mission, &SessionMission::id);
        require(found != missions.end(), "Mission disappeared before Reply");
        const auto index = found - missions.begin();
        const auto contact = found->contact;
        const auto balance = session.state()->account.balance;
        click("hud_mission " + std::to_string(index)); wait(15);
        click("mission_reply"); wait(35);
        if (data) {
            click("sendmail_file"); wait(12);
            std::string row;
            for (std::size_t i = 0; i < session.state()->gateway.files.entries().size(); ++i)
                if (const auto b = desktop.buttons().get("sendmail_file " + std::to_string(i)); b && b->caption == data->title) row = b->id();
            require(!row.empty(), "Actual copied mission file is absent from attachment picker");
            click(row); wait(3);
        }
        capture("composed");
        click("sendmail_send");
        require(session.state()->mail->pending.size() == 1 &&
                    session.state()->mail->pending[0].draft.attachment == data &&
                    session.state()->mail->pending[0].mailbox == contact && session.state()->account.balance == balance &&
                    std::ranges::find(session.state()->missions, mission, &SessionMission::id) != session.state()->missions.end(),
                "Send lost owned Data/identity, or completed a mission before deferred dispatch");
        if (result == Submission::Retry) {
            until([&] { return session.state()->mail->pending.empty(); }, "Encrypted submission was not processed");
            require(session.state()->account.balance == balance &&
                    std::ranges::find(session.state()->missions, mission, &SessionMission::id) != session.state()->missions.end(),
                    "Encrypted retry paid or removed the assignment");
            return;
        }
        until([&] { return std::ranges::find(session.state()->missions, mission, &SessionMission::id) == session.state()->missions.end(); },
              "Deferred mission completion did not publish");
        require(session.state()->mail->pending.empty(), "Completion retained its queued submission");
    }
    void views(const Json &expected, std::string_view prefix) {
        click("hud_finance"); wait(6);
        require(button("finance_balance")->caption == "Balance : " + std::to_string(expected.at("balance").get<int>()) + " credits",
                "Finance UI did not present actual mission payment");
        capture(std::string(prefix) + "finance");
        click("hud_finance");
        click("hud_status");
        until([&] { return button("status_uplinkrating")->caption.find(expected.at("rank_name").get<std::string>()) != std::string::npos; },
              "Status UI did not present actual mission rank");
        until([&] { return button("status_neuromancerrating")->caption == "NEUROMANCER (Unofficial)\nRating: " + expected.at("neuro_name").get<std::string>(); },
              "Status UI did not reveal the selected Neuromancer outcome");
        capture(std::string(prefix) + "status");
        click("hud_status");
        const auto &messages = session.state()->messages;
        const auto reply = std::ranges::find_if(messages, [&](const auto &message) {
            return expected.contains("reply_id") ? message.id == expected.at("reply_id").get<std::uint32_t>() :
                message.sender == expected.at("contact").get<std::string>();
        });
        require(reply != messages.end(), "Completed ordinary mission has no canonical employer response");
        click("hud_message " + std::to_string(reply - messages.begin()));
        until([&] { return button("email_body box")->caption.find(std::to_string(expected.at("reward").get<int>())) != std::string::npos; },
              "Employer reply does not present actual reward");
        until([&] {
            return button("email_from")->caption == "From : " + expected.at("contact").get<std::string>() &&
                button("email_subject")->caption == "Subject : Mission completed";
        }, "Employer reply headers did not finish their native reveal");
        require(button("email_date")->caption.starts_with("Date : "), "Employer reply lost its displayed date");
        capture(std::string(prefix) + "reply");
        click("email_close");
    }
    SessionMissionOffer recurring(bool custom, std::string_view prefix) {
        internal(); click("menuscreentext 1 4 128.185.0.8"); wait(12);
        const auto before = session.state()->missionBoard->offers;
        const auto previousNext = session.state()->missionBoard->nextMissionId;
        const auto newVisible = [&](const auto &offer) {
            return offer.mission.id >= previousNext && session.missionOfferVisible(offer.mission.id);
        };
        session.state()->speed = 4;
        until([&] { return std::ranges::any_of(session.state()->missionBoard->offers, newVisible); },
              "Selected recurring generator produced no visible job", 2000);
        session.state()->speed = 1;
        const auto &offers = session.state()->missionBoard->offers;
        for (const auto &old : before)
            require(std::ranges::find(offers, old.mission.id, [](const auto &o) { return o.mission.id; }) != offers.end(),
                    "Recurring generation removed an earlier available offer");
        const auto found = std::ranges::find_if(offers, newVisible);
        require(found != offers.end() && (!custom || found->mission.payment == 777),
                "Recurring offer lost its selected Lua terms");
        const auto job = *found;
        const auto event = std::ranges::find(session.state()->worldSchedule->events, WorldEventKind::MissionGeneration,
                                             &WorldEvent::kind);
        require(event != session.state()->worldSchedule->events.end() &&
                    event->date == job.date - 1 + (custom ? 1800 : 43200),
                "Default/custom cadence did not use the clock-mutated prior event date");
        const auto row = found - offers.begin();
        require(row < 12, "New live offer is outside the first board page");
        click("BBmessage " + std::to_string(row));
        until([&] { return button("bbs_details")->caption == formatSessionText(*shared.content, "en", job.publicDetails); },
              "Open board did not publish/reveal the live offer's terms");
        capture(std::string(prefix) + "recurring-board");
        disconnect();
        return job;
    }
};
void verify(const SessionState &state, const Json &expected) {
    require(state.account.balance == expected.at("balance") && state.account.logs.size() == expected.value("logs",std::size_t(3)) &&
                state.mail->uplinkScore == expected.at("score") && state.uplinkRating == expected.at("rank") &&
                state.neuromancerRating == expected.at("neuro_rank") && state.mail->neuromancerScore == expected.at("neuro_score") && state.creditRating == 10 &&
                state.missions.empty() && state.mail->pending.empty() && state.messages.size() == expected.at("messages"),
            "Paid mission facts differ: " + Json{{"balance",state.account.balance},{"logs",state.account.logs.size()},
                {"score",state.mail->uplinkScore},{"rank",state.uplinkRating},{"neuro_score",state.mail->neuromancerScore},
                {"neuro_rank",state.neuromancerRating},{"credit",state.creditRating},{"messages",state.messages.size()},
                {"missions",state.missions.size()},{"pending",state.mail->pending.size()},{"expected",expected}}.dump());
    const auto *target = state.findHost(expected.at("target").get<std::string>());
    require(target && target->display == 0 &&
                std::ranges::find(state.links, target->address) != state.links.end() && target->files,
            "Completed mission did not hide its target while retaining its link/Data");
    require(state.companyWorld && state.companyWorld->companies.size() == 111 &&
                state.companyWorld->computers.size() == 223 && state.population &&
                state.population->people.size() == 80 && state.population->academicHost &&
                std::ranges::none_of(state.missionBoard->offers, [&](const auto &o) { return o.mission.id == expected.at("id"); }),
            "Offer identity returned or generated world facts disappeared");
    if (expected.contains("scheduled_id")) {
        const auto found = std::ranges::find(state.missionBoard->offers, expected.at("scheduled_id").get<std::uint32_t>(),
                                             [](const auto &o) { return o.mission.id; });
        require(found != state.missionBoard->offers.end() && found->mission.data == expected.at("scheduled_title").get<std::string>() &&
                    found->mission.payment == expected.at("scheduled_payment") && found->date == expected.at("scheduled_date") &&
                    state.account.loan == expected.at("loan"), "Reload lost scheduled offer consequences");
    }
    for (std::size_t i = 1; i < state.account.logs.size(); ++i) {
        const auto &log = state.account.logs[i];
        require(log.source == "unknown" && log.owner == "Agent" && log.type == 1 && log.suspicious == 0,
                "Mission payment bank-log metadata differs");
    }
    const auto title = expected.at("title").get<std::string>();
    const FileData file{title, 1, expected.at("size").get<std::int32_t>(), 0, 0, 1, 0};
    if (expected.at("type") == 2) {
        require(std::ranges::none_of(target->files->entries(), [&](const auto &f) { return f && f->data.title == title; }) &&
                    std::ranges::none_of(state.gateway.files.entries(), [&](const auto &f) { return f && f->data.title == title; }),
                "Deletion completion/reload restored its target or manufactured an attachment");
    } else {
        auto source = file;source.encrypted = expected.value("source_encrypted",0);
        require(std::ranges::any_of(state.gateway.files.entries(), [&](const auto &f) { return f && f->data == file; }) &&
                    std::ranges::any_of(target->files->entries(), [&](const auto &f) { return f && f->data == source; }),
                "Completion or reload lost the copied Data/source");
    }
}
void run(const fs::path &root, const fs::path &data, const fs::path &base, const fs::path &font,
         std::string scenario, bool restart, std::string variant, const fs::path &retail) {
    check(SDL_Init(SDL_INIT_VIDEO));
    struct Quit { ~Quit() { SDL_Quit(); } } quit;
    const bool custom = scenario.ends_with("custom");
    const bool deletion = scenario.starts_with("deletion-");
    const bool encrypted = scenario.starts_with("encrypted-");
    const auto home = root / (scenario + "-profiles");
    fs::create_directories(home);
    require(retail.empty() || restart, "Retail assets are an optional saved-state presentation check");
    std::vector<std::string> args{"test", "--login", std::move(variant), utf8(retail.empty() ? root : retail), utf8(data), utf8(base),
        "--profiles", utf8(home), "--fallback", utf8(font)};
    if (custom) args.insert(args.end(), {"--pack", utf8(root / "custom")});
    std::vector<char *> argv; for (auto &arg : args) argv.push_back(arg.data());
    auto shared = loadCatalogLogin(static_cast<int>(argv.size()), argv.data(), 1, true);
    OnboardingProfile profile;
    GameSession session;
    if (restart) {
        require(shared->onboarding->load("Agent", profile).succeeded(), "Cannot reload journey profile");
        auto opening = prepareSession(*shared->sessions, *shared->content, profile, {});
        session.publish(opening, *shared->content);
    } else {
        profile = {{"Agent", "mission-journey-private-key"}, {3, true},
            OnboardingProfile::Stage::GatewaySelected, captureOnboardingIdentity(*shared->content)};
        require(shared->onboarding->create(profile).succeeded() && shared->onboarding->complete(profile).succeeded(),
                "Cannot create mission journey profile");
        profile.stage = OnboardingProfile::Stage::GatewayConnected;
        const CompanyWorldSource source{[] { return Image{594,315,std::vector<std::uint8_t>(594*315*4,255)}; },
            [&](std::string_view key) { return shared->resources->read(key); }};
        auto opening = prepareSession(*shared->sessions, *shared->content, profile, [&](ScriptCancellation token) {
            return createSession(*shared->content, profile, source.mask(), SessionRandom(12345), token);
        }, {}, &source);
        session.publish(opening, *shared->content);
        session.state()->bootComplete = true;
        session.state()->speed = 1;
    }
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("Paid mission journey",1024,768,0),SDL_DestroyWindow);
    check(bool(window));
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(),nullptr),SDL_DestroyRenderer);
    check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(),1024,768,SDL_LOGICAL_PRESENTATION_LETTERBOX));
    const auto capture = std::getenv("HE_MISSION_CAPTURE");
    const auto restoredHash = restart ? recordHash(*session.state(), *shared->content) : std::string{};
    Tour t{*renderer, *shared, session, capture ? fs::path(capture) / scenario : fs::path{}};
    if (restart) {
        std::ifstream input(home / "expected.json"); const auto expected = Json::parse(input);
        require(restoredHash == expected.at("record_sha256").get<std::string>(), "Fresh process changed the complete saved canonical record");
        verify(*session.state(), expected);
        require(!session.state()->connected && !session.remotePrincipal() && session.tasks()->snapshot().empty(),
                "Fresh process retained transient access/task state");
        t.views(expected, retail.empty() ? "restart-" : "retail-");
        if (retail.empty()) t.recurring(custom, "restart-");
        std::cout << scenario << " fresh-process paid state and UI passed\n";
        return;
    }
    const auto &offers = session.state()->missionBoard->offers;
    const auto chosen = std::ranges::find_if(offers, [&](const auto &o) {
        return o.mission.type == (deletion ? 2u : 1u) && o.minimumRating <= 2 && o.acceptRating == 2;
    });
    require(chosen != offers.end(), "Seed has no ordinary offer accepting the earned Beginner rank");
    const auto job = *chosen;
    std::cout << scenario << " generated offers=" << offers.size() << " payment=" << job.mission.payment << std::endl;
    t.internal();
    t.click("menuscreentext 2 6 128.185.0.8"); t.wait(10);
    t.click("SWsale 22"); t.click("swsales_accept"); t.wait(12);
    require(session.state()->account.balance == 1500 && session.tasks()->first("Password_Breaker") == TaskHandle{},
            "Shop did not purchase the installed Password Breaker at its native price");
    t.disconnect();
    t.hack("128.185.0.4", false);
    const auto starter = session.state()->missions[0];
    const auto testData = t.copy("128.185.0.4", starter.data);
    t.disconnect(); t.submit(starter.id, testData);
    require(session.state()->uplinkRating == 2 && session.state()->mail->uplinkScore == 2 &&
                session.state()->account.balance == 1500 && session.state()->account.logs.size() == 2,
            "Real starter assignment did not earn ordinary board access");
    auto remaining = offers;
    std::erase_if(remaining, [&](const auto &offer) { return offer.mission.id == job.mission.id; });
    t.internal(); t.click("menuscreentext 1 4 128.185.0.8"); t.wait(12);
    const auto row = std::ranges::find(offers, job.mission.id, [](const auto &o) { return o.mission.id; }) - offers.begin();
    t.click("BBmessage " + std::to_string(row));
    t.until([&] { return t.button("bbs_details")->caption == formatSessionText(*shared->content, "en", job.publicDetails); },
            "Generated public terms did not finish revealing");
    t.capture("board");
    t.click("bbs_accept"); t.wait(12);
    require(session.state()->missions.size() == 1 && session.state()->missions[0] == job.mission &&
                session.state()->account.balance == 1500 && session.state()->missionBoard->offers == remaining,
            "Actual board Accept lost identity/terms, changed other offers or paid early");
    t.capture("accepted"); t.disconnect();
    t.hack(job.mission.target, true); t.capture("files");
    const auto objective = deletion ? t.erase(job.mission.target, job.mission.data, custom) :
        t.copy(job.mission.target, job.mission.data);
    require(!custom || (objective.size == 4 && job.mission.payment == 777 && objective.title.starts_with("Lua-owned-brief-")),
            "Custom generation did not reach actual UI/task/Data behavior");
    t.disconnect();
    if (deletion) t.submit(job.mission.id);
    else t.submit(job.mission.id, objective);
    const auto reward = custom ? 794 : job.mission.payment;
    Json expected{{"type",deletion?2:1},{"neuro_score",deletion?(custom?37:5):0},
        {"neuro_rank",deletion&&custom?6:5},{"neuro_name",deletion&&custom?"Aggressive":"Neutral"},{"id",job.mission.id},{"target",job.mission.target},{"title",job.mission.data},
        {"contact",job.mission.contact},{"size",objective.size},{"reward",reward},{"balance",1500+reward},{"score",custom?8:4},
        {"rank",custom?3:2},{"rank_name",custom?"Novice":"Beginner"},{"messages",custom?(deletion?6:5):4}};
    verify(*session.state(), expected);
    require(session.state()->missionBoard->offers == remaining, "Completing one job changed unrelated available offers");
    if (encrypted) {
        t.clearLocal(starter.data);t.clearLocal(job.mission.data);
        if (!custom) {
            const auto warm = std::ranges::find_if(offers, [](const auto &o) { return (o.mission.type == 1 || o.mission.type == 2) && o.acceptRating == 2; });
            require(warm != offers.end(), "Seed has no second Beginner job for earned Novice access");
            const auto warmJob = *warm;
            t.accept(warmJob);t.hack(warmJob.mission.target,true);
            const auto warmData = warmJob.mission.type == 2 ? t.erase(warmJob.mission.target,warmJob.mission.data,false) :
                t.copy(warmJob.mission.target,warmJob.mission.data);
            const auto balance = session.state()->account.balance;
            t.disconnect();
            if (warmJob.mission.type == 2) t.submit(warmJob.mission.id);else t.submit(warmJob.mission.id,warmData);
            require(session.state()->account.balance == balance + warmJob.mission.payment &&
                        session.state()->mail->uplinkScore == 6 && session.state()->uplinkRating == 3 &&
                        session.state()->account.logs.size() == 4 && session.state()->messages.size() == 6,
                    "Second paid Beginner job did not earn native Novice access");
            if (warmJob.mission.type == 1) t.clearLocal(warmJob.mission.data);
        }
        require(session.state()->uplinkRating == 3, "Encrypted job access was not earned through paid missions");
        const auto advanced = std::ranges::find_if(offers, [&](const auto &o) {
            if (o.mission.type != 1 || o.mission.difficulty != 3 || o.acceptRating > 3) return false;
            const auto &bank = *session.state()->findHost(o.mission.target)->files;
            return std::ranges::any_of(bank.entries(), [&](const auto &f) {
                return f && f->data.title == o.mission.data && f->data.encrypted > 0 && f->data.encrypted <= 3;
            });
        });
        require(advanced != offers.end(), "Seed has no generated encrypted Novice job");
        const auto encryptedJob = *advanced;
        const auto balance = session.state()->account.balance;
        const auto purchaseLogs = session.state()->account.logs.size();
        t.internal();t.click("menuscreentext 2 6 128.185.0.8");t.wait(10);t.click("SWsale 0");
        if (!custom) {t.click("swsales_nextver");t.click("swsales_nextver");}
        t.click("swsales_accept");t.wait(12);
        const auto toolCost = custom ? 800 : 1600;
        require(session.state()->account.balance == balance - toolCost && session.state()->account.logs.size() == purchaseLogs + 1 &&
                    std::ranges::any_of(session.state()->gateway.files.entries(), [&](const auto &f) {
                        return f && f->data.title == "Decrypter" && f->data.version == (custom ? 1.f : 3.f);
                    }), "Earned funds did not purchase the selected native Decrypter version");
        t.capture("decrypter-purchase");t.disconnect();
        t.accept(encryptedJob);t.hack(encryptedJob.mission.target,true);
        const auto encryptedData = t.copy(encryptedJob.mission.target,encryptedJob.mission.data);
        require(encryptedData.encrypted > 1 && encryptedData.encrypted <= 3 &&
                    formatSessionText(*shared->content,"en",encryptedJob.mission.details).find("The file will be encrypted.") != std::string::npos,
                "Generated encrypted Data or assigned warning was lost");
        t.disconnect();
        const auto score = session.state()->mail->uplinkScore;
        const auto messages = session.state()->messages.size();
        t.submit(encryptedJob.mission.id,encryptedData,Tour::Submission::Retry);
        require(session.state()->mail->uplinkScore == score && session.state()->messages.size() == messages + 1,
                "Encrypted retry changed ratings or response count");
        const auto incomplete = std::ranges::find_if(session.state()->messages, [&](const auto &m) {
            return m.sender == encryptedJob.mission.contact && formatSessionText(*shared->content,"en",m.subject) == "Mission NOT completed";
        });
        require(incomplete != session.state()->messages.end() &&
                    formatSessionText(*shared->content,"en",incomplete->body).find("level " + std::to_string(encryptedData.encrypted)) != std::string::npos,
                "Encrypted retry did not report the actual attachment level");
        const auto incompleteIndex = incomplete - session.state()->messages.begin();
        const auto incompleteBody = formatSessionText(*shared->content,"en",incomplete->body);
        t.click("hud_message " + std::to_string(incompleteIndex));
        t.until([&] { return t.button("email_body box")->caption == incompleteBody; }, "Encrypted response did not reveal");
        t.capture("encrypted-retry");t.click("email_close");
        const auto originalBank = *session.state()->findHost(encryptedJob.mission.target)->files;
        const auto decrypted = t.decrypt(encryptedData,custom);
        require(*session.state()->findHost(encryptedJob.mission.target)->files == originalBank,
                "Local decryption changed the remote source");
        const auto firstPaidReply = session.state()->mail->nextMessageId;
        t.submit(encryptedJob.mission.id,decrypted);
        const auto reward = custom ? 794 : encryptedJob.mission.payment;
        const auto response = std::ranges::find_if(session.state()->messages, [&](const auto &m) {
            return m.id >= firstPaidReply && m.sender == encryptedJob.mission.contact && formatSessionText(*shared->content,"en",m.subject) == "Mission completed" &&
                formatSessionText(*shared->content,"en",m.body).find(std::to_string(reward)) != std::string::npos;
        });
        require(response != session.state()->messages.end(), "Decrypted job has no actual paid reply");
        expected = {{"type",1},{"id",encryptedJob.mission.id},{"target",encryptedJob.mission.target},{"title",encryptedJob.mission.data},
            {"contact",encryptedJob.mission.contact},{"size",decrypted.size},{"source_encrypted",encryptedData.encrypted},
            {"reward",reward},{"balance",balance-toolCost+reward},{"score",custom?15:9},{"rank",custom?4:3},
            {"rank_name",custom?"Confident":"Novice"},{"neuro_rank",5},{"neuro_score",custom?0:5},{"neuro_name","Neutral"},
            {"logs",custom?5:6},{"messages",8},{"reply_id",response->id}};
        verify(*session.state(),expected);
        std::cout<<scenario<<" encrypted retry/decrypt/paid result passed reward="<<reward<<std::endl;
    }
    t.views(expected, "");
    const auto live = t.recurring(custom, "");
    expected["scheduled_id"] = live.mission.id;
    expected["scheduled_title"] = live.mission.data;
    expected["scheduled_payment"] = live.mission.payment;
    expected["scheduled_date"] = live.date;
    expected["messages"] = session.state()->messages.size();
    expected["loan"] = session.state()->account.loan;
    verify(*session.state(), expected);
    t.desktop.storeState(); session.save(*shared->sessions, *shared->content);
    expected["record_sha256"] = recordHash(*session.state(), *shared->content);
    std::ofstream output(home / "expected.json"); output << expected.dump(2); output.close();
    require(!output.fail(), "Cannot save independent journey expectations");
    std::cout << scenario << (deletion ? " list/accept/hack/delete/Send/paid result passed\n" :
                                  " list/accept/hack/copy/Send/paid result passed\n");
}
} // namespace
int main(int argc, char **argv) {
    try {
        if (argc != 7 && argc != 9) return 2;
        run(argv[1],argv[2],argv[3],argv[4],argv[5],std::string_view(argv[6])=="restart",
            argc == 9 ? argv[7] : "macos", argc == 9 ? fs::path(argv[8]) : fs::path{}); return 0;
    } catch (const std::exception &error) { std::cerr << "Mission journey: " << error.what() << '\n'; return 1; }
}
