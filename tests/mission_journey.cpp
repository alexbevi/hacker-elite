// SPDX-License-Identifier: GPL-3.0-or-later
#include "scheduled_event_fixture.h"
#include "fixtures/upper_career_native.h"
#include "session_account_fixture.h"
#include "npc_trace_fixture.h"
#include "software_market_world_fixture.h"
#include "mission_generation_world_fixture.h"
#include "app/desktop.h"
#include "game/company_world.h"
#include "game/access_codes.h"
#include "game/game_date_text.h"
#include "game/initialized_computers.h"
#include "game/npc_connection.h"
#include "game/security_reset.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include "resources/resources.h"
#include "content/sha256.h"
#include "debug/log.h"
#include <SDL3/SDL_main.h>
#include <algorithm>
#include <array>
#include <bit>
#include <charconv>
#include <cstdlib>
#include <fstream>
#include <functional>
#include <iostream>
#include <iterator>
#include <nlohmann/json.hpp>
#include <ranges>
#include <set>
#include <tuple>

namespace {
using namespace HackerElite;
using Test::UpperCareerRank;
using Test::upperCareerRanks;
namespace fs = std::filesystem;
using Json = nlohmann::json;
void require(bool value, const std::string &why) { if (!value) throw std::runtime_error(why); }
void check(bool value) { if (!value) throw std::runtime_error(SDL_GetError()); }
std::string utf8(const fs::path &path) { const auto s = path.u8string(); return {s.begin(), s.end()}; }
std::string recordHash(const SessionState &state, const ContentSet &content) {
    const auto bytes = encodeSessionRecord(state, content);
    return ContentDetail::sha256({reinterpret_cast<const char *>(bytes.data()), bytes.size()});
}
std::string bankHash(const RecordBank &bank) {
    Json records=Json::array();
    for (const auto &record:bank.entries()) records.push_back({{"id",record.id},{"fields",record.fields}});
    const auto value=Json{{"next",bank.nextId()},{"records",records}}.dump();
    return ContentDetail::sha256(value);
}
struct Tour {
    SDL_Renderer &renderer;
    CatalogLoginData &shared;
    GameSession &session;
    Desktop desktop;
    fs::path captures;
    bool retailAssets = false;
    std::uint32_t now = 0;
    unsigned frames = 0;
    bool clockRuns = true;
    bool useSavedCareerRoute = false;
    bool savedCareerRoute = false;
    int memoryOffset = 0;
    Tour(SDL_Renderer &r, CatalogLoginData &s, GameSession &game, fs::path capture, bool runClock = true)
        : renderer(r), shared(s), session(game), desktop(r, s, game, *game.state(), 0, Desktop::Entry::Restored),
          captures(std::move(capture)), clockRuns(runClock) {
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
            // Frontend consumes cues after events; audio output has its own checks.
            desktop.takeSoundCommands();
        }
    }
    void frame(std::uint32_t elapsed = 101,std::string_view expectedMessage = {}) {
        now += elapsed;
        if (clockRuns) session.updateClock(now);
        desktop.update(now);desktop.takeSoundCommands();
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
        require(!desktop.messages().visible() || (!expectedMessage.empty() && expectedMessage.starts_with(desktop.messages().text())),
                "Mission journey opened an error dialog: " + std::string(desktop.messages().text()));
    }
    void wait(unsigned count) { while (count--) frame(); }
    void key(SDL_Keycode value) {
        SDL_Event e{}; e.type=SDL_EVENT_KEY_DOWN;
        e.key.windowID=SDL_GetWindowID(SDL_GetRenderWindow(&renderer));e.key.key=value;
        desktop.event(e,++now);
    }
    void text(const std::string &value) {
        SDL_Event e{};e.type=SDL_EVENT_TEXT_INPUT;
        e.text.windowID=SDL_GetWindowID(SDL_GetRenderWindow(&renderer));e.text.text=value.c_str();
        desktop.event(e,++now);
    }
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
    enum class Route { Direct, Bounced, Long };
    static constexpr unsigned longRouteRelays = 80;
    void connect(std::string_view address, Route route = Route::Direct, std::string_view finalRelay = {}) {
        const bool bounced = route != Route::Direct || !finalRelay.empty(), longRoute = route == Route::Long;
        require(!session.state()->connected, "Connection requires the local gateway");
        if (bounced) {
            click("worldmap_smallmap"); wait(10);
            if (session.state()->route.size() > 1) click("worldmap_cancel");
            const auto pointInsideMap = [&] {
                // Map locations ignore activation while the pointer is outside the map.
                const auto bounds = button("worldmap_largemap")->bounds;
                SDL_Event move{};
                move.type = SDL_EVENT_MOUSE_MOTION;
                move.motion.windowID = SDL_GetWindowID(SDL_GetRenderWindow(&renderer));
                check(SDL_RenderCoordinatesToWindow(&renderer, bounds.x + bounds.w / 2.f,
                    bounds.y + bounds.h / 2.f, &move.motion.x, &move.motion.y));
                desktop.event(move, ++now);
            };
            if (longRoute) pointInsideMap();
            if (longRoute && useSavedCareerRoute && finalRelay.empty()) {
                if (savedCareerRoute) {
                    click("worldmap_loadconnection");
                } else {
                    unsigned relays = 0;
                    for (const auto &host : session.state()->hosts) {
                        if (host.address == "127.0.0.1" || host.address.find('.') == host.address.npos) continue;
                        const auto id = "worldmap " + host.address;
                        if (!desktop.buttons().get(id)) continue;
                        desktop.buttons().activate(id);
                        desktop.update(++now);
                        desktop.takeSoundCommands();
                        if (++relays > longRouteRelays) break;
                    }
                    require(relays == longRouteRelays + 1, "Career lacks a spare saved relay");
                    click("worldmap_saveconnection");
                    savedCareerRoute = true;
                }
                pointInsideMap();
                if (std::ranges::find(session.state()->route, address) != session.state()->route.end()) {
                    desktop.buttons().activate("worldmap " + std::string(address));
                    desktop.update(++now);
                    desktop.takeSoundCommands();
                }
                require(session.state()->route.size() >= longRouteRelays + 1 &&
                            std::ranges::find(session.state()->route, address) == session.state()->route.end(),
                        "Saved career route lost its long bounce or retained the destination");
            } else if(longRoute) {
                unsigned relays=0;
                for(const auto &host:session.state()->hosts) {
                    if (host.address == address || host.address == finalRelay || host.address == "127.0.0.1" ||
                        host.address.find('.') == host.address.npos) continue;
                    const auto id="worldmap "+host.address;
                    if(!desktop.buttons().get(id))continue;
                    desktop.buttons().activate(id);desktop.update(++now);desktop.takeSoundCommands();
                    if (++relays == longRouteRelays) break;
                }
                require(relays == longRouteRelays, "Journey lacks enough discovered relays");
            } else if (finalRelay.empty()) for (const auto relay : {"458.615.48.651", "234.773.0.666", "128.185.0.8"})
                click("worldmap " + std::string(relay));
            if (!finalRelay.empty()) click("worldmap " + std::string(finalRelay));
            else if (!longRoute) {
                click("worldmap " + session.state()->account.bank);
                if (address != "128.185.0.4") click("worldmap 128.185.0.4");
            }
            const auto destination = "worldmap " + std::string(address);
            if (longRoute) {
                require(desktop.buttons().get(destination) != nullptr, "Long route has no map location for " + std::string(address));
                const auto staged = std::ranges::find(session.state()->route, address) != session.state()->route.end();
                desktop.buttons().activate(destination);
                desktop.update(++now);
                desktop.takeSoundCommands();
                require(session.state()->route.back() == address,
                        "Long route ends at " + session.state()->route.back() + " after selecting " + std::string(address) +
                            " (" + std::to_string(session.state()->route.size()) + " hops, previously selected=" +
                            std::to_string(staged) + ")");
            } else click(destination);
            click("worldmap_connect");
        } else {
            const auto &links = session.state()->links;
            const auto found = std::ranges::find(links, address);
            require(found != links.end(), "Missing mission link");
            const auto visible=[&] {
                for(const auto &row:desktop.buttons().drawing())
                    if(row.button->id().starts_with("linksscreen_link ") && row.button->caption==address) return row.button->id();
                return std::string{};
            };
            auto control=visible();
            if(control.empty()) {
                const auto &name = session.state()->findHost(address)->name;
                click("linksscreen_filtertext");key(SDLK_ESCAPE);
                text(formatSessionText(*shared.content, shared.locale, name));
                click("linksscreen_filter");wait(3);
                control=visible();
            }
            require(!control.empty(), "Mission link " + std::string(address) + " is absent from its filtered UI");
            click(control);
        }
        until([&] { return session.state()->connected && !desktop.buttons().get("dialler.number"); }, "Connection did not finish");
        const auto &connectedRoute = session.state()->route;
        require(connectedRoute.back() == address &&
                    (finalRelay.empty() ? (!bounced || connectedRoute.size() >= 6) :
                     (connectedRoute.size() >= 3 && connectedRoute[connectedRoute.size() - 2] == finalRelay)),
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
    SessionMission starter() {
        internal();click("menuscreentext 2 6 128.185.0.8");wait(10);
        click("SWsale 22");click("swsales_accept");wait(12);
        require(session.state()->account.balance==1500 && session.tasks()->first("Password_Breaker")==TaskHandle{},
                "Shop did not purchase the installed Password Breaker at its native price");
        disconnect();hack("128.185.0.4",false);
        const auto mission=session.state()->missions.front();
        const auto data=copy("128.185.0.4",mission.data);
        disconnect();submit(mission.id,data);
        require(session.state()->uplinkRating==2 && session.state()->mail->uplinkScore==2 &&
                session.state()->account.balance==1500 && session.state()->account.logs.size()==2,
                "Real starter assignment did not earn ordinary board access");
        return mission;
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
        if(!task || session.tasks()->record(task)->title!=title) {
            capture("launch-failed");
            const auto pointer=desktop.buttons().getCurrentButton();
            throw std::runtime_error("Installed mission tool "+std::string(title)+" clicked "+caption+" selected "+
                (task?session.tasks()->record(task)->title:"none")+"; pointer="+(pointer?pointer->id():"none")+
                "; tasks="+std::to_string(session.tasks()->snapshot().size())+"; "+desktop.takeError().value_or("no controller error"));
        }
        return task;
    }
    void hack(std::string_view address, bool ordinary, Route route = Route::Bounced) {
        connect(address, route);
        if (!ordinary) { click("messagescreen_click 1 128.185.0.4"); wait(3); }
        const auto task = launch("Password_Breaker", 4);
        const auto *computer = session.securityComputer();
        const bool shouldTrace = session.security()->progress.tracing || (computer->action > 0 &&
            std::ranges::any_of(computer->systems, [](const auto &system) {
                return system.type == 4 && system.enabled && !system.bypassed;
            }));
        click("useridscreen_image");
        require(session.security() && session.security()->progress.tracing == shouldTrace,
                "Password targeting trace differs from the canonical Monitor/action facts");
        const auto expected = ordinary ? session.state()->findComputer(address)->accounts()[0].password : "rosebud";
        until([&] {
            const auto *work=session.passwordBreaker(task);
            return (!work || work->progress.locked==static_cast<int>(expected.size())) &&
                button("useridscreen_name")->caption=="admin" && button("useridscreen_code")->caption==expected;
        }, "Password reveal did not finish");
        require(!session.remotePrincipal(), "Password discovery granted access before Proceed");
        if (session.passwordBreaker(task)) click("passwordbreaker_close " + std::to_string(task.instance));
        if (ordinary) {
            disconnect();
            connect(address, route);
            unsigned index=0;std::optional<unsigned> current;
            for(const auto &code:session.state()->codes) if(code.address==address) {
                const auto parsed=parseAccessCode(code.value);
                if(parsed && parsed->code==expected) current=index;
                ++index;
            }
            require(current.has_value(),"Discovered ordinary code was not retained");
            click("useridscreen_code " + std::to_string(*current));wait(40);
            until([&] { return button("useridscreen_name")->caption=="admin" && button("useridscreen_code")->caption == expected; },
                  "Remembered ordinary access code did not populate UserID after reconnect");
        }
        click("useridscreen_proceed"); wait(12);
        require(session.permitsRemote(RemoteOperation::ListFiles), "Discovered credentials did not grant file access");
        click("menuscreentext 0 " + std::string(ordinary ? "2 " : "4 ") + std::string(address));
        wait(12);
    }
    void clickMemorySlot(int slot) {
        constexpr int visibleRows = 48;
        require(slot >= 0 && std::size_t(slot) < session.state()->gateway.files.memory().size(),
                "Mission file has no valid gateway placement");
        while (slot >= memoryOffset + visibleRows) {
            click("scrolldown memory_scroll");
            ++memoryOffset;
        }
        while (slot < memoryOffset) {
            click("scrollup memory_scroll");
            --memoryOffset;
        }
        click("memory_block " + std::to_string(slot - memoryOffset));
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
        click(fileRow(data.title));
        until([&] { return session.fileCopier(copier)->phase == FileCopierPhase::Destination; }, "Mission download did not finish");
        click("hud_memory"); wait(12);
        const auto slot = session.state()->gateway.files.findPlacement(data);
        require(slot.has_value(), "No gateway placement for copied mission file");
        clickMemorySlot(*slot); wait(3);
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
    FileData eraseWith(TaskHandle task, std::string_view address, std::string_view title, bool custom) {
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
        // Keep unrelated world events from changing this bank while checking deletion.
        const bool wasClockRunning = clockRuns;
        clockRuns = false;
        click(fileRow(data.title));
        require(session.fileDeleter(task) && session.fileDeleter(task)->required == data.size * (custom ? 3 : 9),
                "Paid deletion task ignored selected work cost");
        until([&] { return !bank.find(id); }, "Paid mission deletion did not finish");
        clockRuns = wasClockRunning;
        require(bank == retained, "Paid deletion changed unrelated target data (" +
                    std::to_string(retained.entries().size()) + " expected slots, " +
                    std::to_string(bank.entries().size()) + " actual slots)");
        require(session.state()->gateway.files == player, "Paid deletion changed gateway files");
        capture("deleted");
        return data;
    }
    void closeDeleter(TaskHandle task) {
        SDL_Event drop{}; drop.type = SDL_EVENT_MOUSE_BUTTON_UP; drop.button.button = SDL_BUTTON_RIGHT;
        drop.button.windowID = SDL_GetWindowID(SDL_GetRenderWindow(&renderer)); drop.button.x = 200; drop.button.y = 600;
        desktop.event(drop, ++now);
        click("filedeleter_close " + std::to_string(task.instance));
        frame();
        require(!session.fileDeleter(task), "Paid deletion window did not retire through Close");
    }
    FileData erase(std::string_view address, std::string_view title, bool custom) {
        const auto task = launch("File_Deleter", 1);
        const auto data = eraseWith(task, address, title, custom);
        closeDeleter(task);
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
        click("hud_memory");wait(12);clickMemorySlot(bank.memoryIndex(index));
        until([&] { return !bank.find(id); }, "Memory cleanup did not finish");
        require(bank == expected, "Memory cleanup changed unrelated files");
        SDL_Event drop{};drop.type=SDL_EVENT_MOUSE_BUTTON_UP;drop.button.button=SDL_BUTTON_RIGHT;
        drop.button.windowID=SDL_GetWindowID(SDL_GetRenderWindow(&renderer));drop.button.x=200;drop.button.y=600;
        desktop.event(drop,++now);click("filedeleter_close " + std::to_string(task.instance));frame();click("hud_memory");
    }
    std::string fileRow(std::string_view title) {
        for (unsigned page = 0; page < 256; ++page) {
            for (unsigned i = 0; i < 15; ++i)
                if (const auto row = desktop.buttons().get("fileserverscreen_file " + std::to_string(i));
                    row && row->caption.starts_with(std::string(title) + "    ")) return row->id();
            require(bool(desktop.buttons().get("scrolldown fileserverscreen_scroll")), "Mission file is absent from the server UI");
            click("scrolldown fileserverscreen_scroll");wait(2);
        }
        throw std::runtime_error("Mission file is absent from the scrolled server UI");
    }
    void upload(const FileData &data, std::string_view address) {
        auto &bank = session.state()->gateway.files;
        const auto found = std::ranges::find_if(bank.entries(), [&](const auto &f) { return f && f->data == data; });
        require(found != bank.entries().end(), "Upload requires the actual local file");
        const auto index = static_cast<std::int32_t>(found - bank.entries().begin());
        const auto task = launch("File_Copier", 1);
        click("hud_memory");wait(12);clickMemorySlot(bank.memoryIndex(index));
        until([&] { return session.fileCopier(task)->phase == FileCopierPhase::Destination; }, "Mission upload work did not finish");
        click("hud_memory");wait(5);
        std::string empty;
        for (unsigned i=0;i<15;++i) {
            const auto id="fileserverscreen_file "+std::to_string(i);
            if (button(id)->caption.starts_with("Free space    ")) {empty=id;break;}
        }
        require(!empty.empty(), "No visible delivery slot for the mission upload");
        const auto before = bank;
        click(empty);wait(3);
        const auto &remote = *session.state()->findHost(address)->files;
        require(bank == before && std::ranges::any_of(remote.entries(), [&](const auto &f) { return f && f->data == data; }),
            "Mission upload changed its source or lost file metadata");
        SDL_Event drop{};drop.type=SDL_EVENT_MOUSE_BUTTON_UP;drop.button.button=SDL_BUTTON_RIGHT;
        drop.button.windowID=SDL_GetWindowID(SDL_GetRenderWindow(&renderer));drop.button.x=200;drop.button.y=600;
        desktop.event(drop,++now);click("filecopier_close "+std::to_string(task.instance));frame();
    }
    FileData decrypt(FileData data, bool custom, unsigned installedVersion = 3) {
        auto &bank = session.state()->gateway.files;
        const auto found = std::ranges::find_if(bank.entries(), [&](const auto &f) { return f && f->data == data; });
        require(found != bank.entries().end() && data.encrypted > 0, "Decryption requires the actual encrypted copy");
        const auto index = static_cast<std::int32_t>(found - bank.entries().begin());
        auto expected = bank;
        require(expected.setEncryption((*found)->id, 0), "Cannot prepare expected decrypted bank");
        const auto task = launch("Decrypter", 4);
        require(session.tasks()->record(task)->version == (custom ? 1.f : float(installedVersion)), "Shop/launcher lost the purchased Decrypter version");
        click("hud_memory");wait(12);
        clickMemorySlot(bank.memoryIndex(index));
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
    void showOffer(const SessionMissionOffer &job) {
        if (!session.state()->connected) internal();
        require(session.state()->route.back()=="128.185.0.8" && session.permitsRemote(RemoteOperation::ListMissions),
                "Offer selection requires current Internal Services access");
        const bool opening = !desktop.buttons().get("bbs_date");
        if (opening) {click("menuscreentext 1 4 128.185.0.8");wait(12);}
        const auto &offers = session.state()->missionBoard->offers;
        const auto found = std::ranges::find(offers, job.mission.id, [](const auto &o) { return o.mission.id; });
        require(found != offers.end(), "Required journey offer is missing from the board");
        auto row = found - offers.begin();
        require(opening || row < 12, "Scrolling to an offer requires a newly opened board");
        for (; row >= 12; --row) click("scrolldown bbs_scroll");
        click("BBmessage " + std::to_string(row));
        until([&] { return button("bbs_details")->caption == formatSessionText(*shared.content, shared.locale, job.publicDetails); }, "Job terms did not reveal");
    }
    void accept(const SessionMissionOffer &job) {
        showOffer(job);
        const auto balance = session.state()->account.balance;
        auto assignments = session.state()->missions;
        if (job.mission.type == 3 || job.mission.type == 4) {
            click("bbs_contact");
            const auto transcript = [&] {
                std::string value;
                for (unsigned i=0;i<14;++i) value+=button("contact_text "+std::to_string(i))->caption+'\n';
                return value;
            };
            click("contact_question 0");
            until([&] { return transcript().find(formatSessionText(*shared.content,"en",*job.mission.contactTerms->moneyReason)) != std::string::npos; },
                  "Academic Contact omitted its generated money reason");
            click("contact_question 1");
            until([&] { return transcript().find(formatSessionText(*shared.content,"en",*job.mission.contactTerms->targetInformation)) != std::string::npos; },
                  "Academic Contact omitted its generated target answer");
            if(job.mission.contactTerms->securityInformation) {
                click("contact_question 2");
                until([&]{return transcript().find(formatSessionText(*shared.content,"en",*job.mission.contactTerms->securityInformation))!=std::string::npos;},
                    "Record Contact omitted its generated security answer");
            }
            capture("record-contact");
            click("contact_question 6");
        } else {
            click("bbs_accept");
        }
        wait(12);
        assignments.push_back(job.mission);
        require(session.state()->missions == assignments &&
                    session.state()->account.balance == balance, "Board acceptance changed terms or paid early");
        disconnect();
    }
    void personRecord(const std::string &address,const std::string &person) {
        const bool social=session.state()->socialSecurity && session.state()->socialSecurity->host==address;
        connect(address,social?Route::Long:Route::Bounced);
        require(button("messagescreen_maintitle")->caption==(social?"Social Security Database":session.state()->findComputer(address)->name),
                "Academic welcome ignored the canonical role name");
        click("messagescreen_click 1 "+address);
        const auto password=session.state()->findComputer(address)->accounts().front().password;
        const auto task=launch("Password_Breaker",4);click("useridscreen_image");
        until([&] {return button("useridscreen_code")->caption==password;},"Academic password discovery did not finish");
        require(!session.remotePrincipal(),"Academic discovery granted access before Proceed");
        if (session.passwordBreaker(task)) click("passwordbreaker_close "+std::to_string(task.instance));
        click("useridscreen_proceed");wait(12);
        require(session.permitsRemote(RemoteOperation::ReadRecords),"Academic credentials did not grant search access");
        click("menuscreentext 0 5 "+address);
        click("name 0 0");key(SDLK_ESCAPE);text(person);key(SDLK_RETURN);
        until([&] {return button(social?"ss_name":"academic_name")->caption==person;},"Academic search did not find the mission's generated person");
    }
    void disableProxy() {
        const auto task=launch("Proxy_Disable",3);const auto suffix=" "+std::to_string(task.instance);
        click("proxydisable_title"+suffix);
        until([&]{return session.securityDisable(task) && session.securityDisable(task)->phase==SecurityDisablePhase::Success;},
              "Social Proxy work did not finish");
        until([&]{return button("proxydisable_progress"+suffix)->caption=="Success";},"Proxy success did not reveal");
        capture("social-proxy");click("proxydisable_close"+suffix);wait(3);
        require(!session.securityDisable(task),"Proxy Close retained task");
    }
    void socialResult(std::string_view expected) {
        click("ss_commit");require(desktop.messages().visible(),"Social Commit omitted its result");
        for(unsigned i=0;i<100 && desktop.messages().text()!=expected;++i)frame(101,expected);
        require(desktop.messages().text()==expected,"Social Commit used wrong result");click("msgbox_close");
    }
    void criminalRecord(const std::string &address,const std::string &person) {
        connect(address,Route::Long);
        require(button("messagescreen_maintitle")->caption==session.state()->findComputer(address)->name,
                "Criminal welcome ignored canonical role/name");
        click("messagescreen_click 1 "+address);click("highsecurity_systemtitle 0");
        const auto password=session.state()->findComputer(address)->accounts().front().password;
        const auto breaker=launch("Password_Breaker",4);click("useridscreen_image");
        until([&]{return button("useridscreen_code")->caption==password;},"Criminal password discovery failed");
        require(!session.remotePrincipal(),"Password discovery granted full criminal access");
        if(session.passwordBreaker(breaker))click("passwordbreaker_close "+std::to_string(breaker.instance));
        click("useridscreen_proceed");
        require(session.remoteIdentity() && !session.remotePrincipal(),"Criminal UserID bypassed two-part authentication");
        click("highsecurity_systemtitle 1");
        const auto decypher=launch("Decypher",4);click("cypherscreen_cypher");
        until([&]{return session.decypher(decypher) && session.decypher(decypher)->phase==DecypherPhase::Finished;},
              "Purchased Decypher did not finish real criminal work");
        require(desktop.currentCypher() && desktop.currentCypher()->unlocked()==0 && !session.remotePrincipal(),
                "Decypher lost cells or granted authority before Proceed");
        capture("criminal-decypher");click("decypher_close "+std::to_string(decypher.instance));
        click("cypherscreen_proceed");click("highsecurity_proceed");wait(12);
        require(session.remotePrincipal() && session.permitsRemote(RemoteOperation::ReadRecords),"Full criminal login did not grant record access");
        click("menuscreentext 0 7 "+address);click("name 0 0");key(SDLK_ESCAPE);text(person);key(SDLK_RETURN);
        until([&]{return button("criminal_name")->caption==person;},"Criminal scan did not find generated person");
    }
    void criminalChange(const SessionRecordChange &objective) {
        click(objective.firstFragment=="None"?"criminal_clear":"criminal_newconvictionadd");
    }
    void editAcademic(const SessionMission &mission,const std::string &value) {
        const auto &objective=*mission.recordChange;
        const auto field=objective.field=="University" ? "academic_uniquals" : "academic_otherquals";
        click(field);key(SDLK_ESCAPE);text(value);
        require(button(field)->caption==value,"Academic text input lost the authored objective value");
        click("academic_commit");
        constexpr std::string_view success="Academic record updated";
        require(desktop.messages().visible(),"Academic Commit omitted its result dialog");
        for (unsigned i=0;i<100 && desktop.messages().text()!=success;++i) frame(101,success);
        require(desktop.messages().text()==success,"Academic Commit did not present success");
        capture("academic-updated");click("msgbox_close");
        require(session.remotePrincipal() && session.permitsRemote(RemoteOperation::ReadRecords),
                "Academic data edit revoked valid credentials");
    }
    void assignedBrief(const SessionMission &mission,std::string_view captureName) {
        const auto found=std::ranges::find(session.state()->missions,mission.id,&SessionMission::id);
        require(found!=session.state()->missions.end(),"Assigned academic brief lost its mission");
        click("hud_mission "+std::to_string(found-session.state()->missions.begin()));
        const auto description=formatSessionText(*shared.content,"en",mission.description);
        const auto details=formatSessionText(*shared.content,"en",mission.details);
        until([&] {return button("mission_description")->caption==description &&
            button("mission_details box")->caption.find(details)!=std::string::npos;},"Assigned academic terms did not reach the Mission UI");
        if (mission.recordChange && mission.recordChange->firstFragment=="Lua qualification é")
            require(button("mission_details box")->caption.find("Lua qualification é")!=std::string::npos,
                    "Mission UI lost the custom recurring qualification");
        capture(captureName);click("mission_close");
    }
    enum class Submission { Complete, Retry, Queued };
    void submit(std::uint32_t mission, std::optional<FileData> data = {}, Submission result = Submission::Complete,
                std::string_view answer = {}) {
        const auto &missions = session.state()->missions;
        const auto found = std::ranges::find(missions, mission, &SessionMission::id);
        require(found != missions.end(), "Mission disappeared before Reply");
        const auto index = found - missions.begin();
        const auto contact = found->contact;
        const auto description = formatSessionText(*shared.content, "en", found->description);
        const auto localized = found->definition
            ? std::optional(formatSessionText(*shared.content, shared.locale, found->description)) : std::nullopt;
        const auto balance = session.state()->account.balance;
        click("hud_mission " + std::to_string(index)); wait(15);
        click("mission_reply"); wait(35);
        if (localized) {
            until([&] { return button("sendmail_body box")->caption.find(*localized) != std::string::npos; },
                  "The authored mail composer omitted the localized title");
        }
        if (!answer.empty()) {
            click("sendmail_body box"); key(SDLK_ESCAPE); text(description + "\n" + std::string(answer));
        }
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
        if (result == Submission::Queued) return;
        if (result == Submission::Retry) {
            until([&] { return session.state()->mail->pending.empty(); }, "Retry submission was not processed");
            require(session.state()->account.balance == balance &&
                    std::ranges::find(session.state()->missions, mission, &SessionMission::id) != session.state()->missions.end(),
                    "Retry paid or removed the assignment");
            return;
        }
        until([&] { return std::ranges::find(session.state()->missions, mission, &SessionMission::id) == session.state()->missions.end(); },
              "Deferred mission completion did not publish");
        require(session.state()->mail->pending.empty(), "Completion retained its queued submission");
    }
    void views(const Json &expected, std::string_view prefix) {
        if (!desktop.buttons().get("finance_balance")) click("hud_finance");
        wait(6);
        require(button("finance_balance")->caption == "Balance : " + std::to_string(expected.at("balance").get<int>()) + " credits",
                "Finance UI did not present actual mission payment");
        capture(std::string(prefix) + "finance");
        click("hud_finance");
        if (!desktop.buttons().get("status_uplinkrating")) click("hud_status");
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
    void clearOldMail(std::uint32_t keep = 0) {
        while (session.state()->messages.size() > 20) {
            wait(12);
            const auto &messages = session.state()->messages;
            const auto found = std::ranges::find_if(messages, [&](const auto &m) { return m.id != keep; });
            require(found != messages.end(), "Crowded test inbox has no older message to delete");
            const auto size = messages.size();
            click("hud_message " + std::to_string(found - messages.begin())); wait(12);
            click("email_delete"); wait(12);
            require(session.state()->messages.size() + 1 == size, "Inbox Delete did not remove its selected message");
        }
    }
    struct RecurringFilter {
        std::optional<std::uint32_t> type;
        std::string target;
        bool automatic=false;
        std::optional<int> period=std::nullopt, payment=std::nullopt;
        std::optional<FinancialQueryMode> financialMode=std::nullopt;
    };
    SessionMissionOffer recurring(bool custom, std::string_view prefix, RecurringFilter filter) {
        internal(); click("menuscreentext 1 4 128.185.0.8"); wait(12);
        const auto before = session.state()->missionBoard->offers;
        const auto pendingEvents = session.state()->worldSchedule->events;
        const auto previousNext = session.state()->missionBoard->nextMissionId;
        const auto newVisible = [&](const auto &offer) {
            return offer.mission.id >= previousNext && (!filter.type || offer.mission.type==*filter.type) &&
                (filter.target.empty() || offer.mission.target==filter.target) &&
                (!filter.financialMode || (offer.mission.financialQuery && offer.mission.financialQuery->mode==*filter.financialMode)) &&
                (!filter.automatic || offer.acceptRating<=static_cast<int>(session.state()->uplinkRating)) &&
                session.missionOfferVisible(offer.mission.id);
        };
        std::set<std::uint32_t> takenByNpc;
        session.state()->speed = 4;
        until([&] {
            if (const auto &npc = session.state()->npcWorld)
                for (const auto &person : npc->people)
                    for (const auto &mission : person.missions) takenByNpc.insert(mission.id);
            return std::ranges::any_of(session.state()->missionBoard->offers, newVisible);
        },
              "Selected recurring generator produced no visible job", 2000);
        session.state()->speed = 1;
        const auto &offers = session.state()->missionBoard->offers;
        for (const auto &old : before) {
            if (takenByNpc.contains(old.mission.id) || std::uint64_t(old.date) + 43200 * 60 < session.state()->date ||
                std::ranges::find(offers, old.mission.id, [](const auto &o) { return o.mission.id; }) != offers.end())
                continue;
            bool expiredByCampaign = false;
            if (const auto objective = old.mission.specialMission; objective && *objective >= 1 && *objective <= 3) {
                // Act 4 scenes 13 to 15 expire the three Arunmor board offers.
                const PlotScene expiry{4, 12 + *objective};
                const auto &remaining = session.state()->worldSchedule->events;
                expiredByCampaign = std::ranges::any_of(pendingEvents, [&](const auto &event) {
                    return event.plotScene() == expiry && event.date < session.state()->date &&
                        std::ranges::find(remaining, event.sequence, &WorldEvent::sequence) == remaining.end();
                });
            }
            require(expiredByCampaign,
                    "Recurring work removed offer " + std::to_string(old.mission.id) +
                        " of type " + std::to_string(old.mission.type) + " without expiry or NPC uptake");
        }
        const auto found = std::ranges::find_if(offers, newVisible);
        require(found != offers.end() && (filter.payment ? found->mission.payment==*filter.payment : !custom || found->mission.payment == 777),
                "Recurring offer lost its selected Lua terms");
        const auto job = *found;
        const auto event = std::ranges::find_if(session.state()->worldSchedule->events, Test::matchesScheduledEvent(WorldEventKind::MissionGeneration));
        require(event != session.state()->worldSchedule->events.end() &&
                    event->date == job.date - 1 + filter.period.value_or(custom ? 1800 : 43200),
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
    const auto assigned=expected.value("assigned_id",std::uint32_t(0));
    const bool assignments=assigned ? state.missions.size()==1 && state.missions.front().id==assigned &&
        state.missions.front().type==4 && state.missions.front().recordChange.has_value() : state.missions.empty();
    require(state.account.balance == expected.at("balance") && state.account.logs.size() == expected.value("logs",std::size_t(3)) &&
                state.mail->uplinkScore == expected.at("score") && state.uplinkRating == expected.at("rank") &&
                state.neuromancerRating == expected.at("neuro_rank") && state.mail->neuromancerScore == expected.at("neuro_score") && state.creditRating == 10 &&
                assignments && state.mail->pending.empty() && state.messages.size() == expected.at("messages"),
            "Paid mission facts differ: " + Json{{"balance",state.account.balance},{"logs",state.account.logs.size()},
                {"score",state.mail->uplinkScore},{"rank",state.uplinkRating},{"neuro_score",state.mail->neuromancerScore},
                {"neuro_rank",state.neuromancerRating},{"credit",state.creditRating},{"messages",state.messages.size()},
                {"missions",state.missions.size()},{"pending",state.mail->pending.size()},{"expected",expected}}.dump());
    const auto *target = state.findHost(expected.at("target").get<std::string>());
    require(target && std::ranges::find(state.links, target->address) != state.links.end(),
            "Completed mission lost its target link");
    if (expected.at("type")==4) {
        const auto *computer=state.findComputer(target->address);
        require(target->display==expected.at("target_display") && !target->targetable.value_or(true) && computer &&
                bankHash(computer->records)==expected.at("bank_hash").get<std::string>() && state.population &&
                (expected.value("criminal",false) ? (state.criminal && state.criminal->host==target->address) : expected.value("social",false) ? (state.socialSecurity && state.socialSecurity->host==target->address) : state.population->academicHost==target->address),"Record completion/reload changed protected target or records at " +
                std::string(expected.contains("assigned_id") ? "assigned" : expected.contains("scheduled_id") ? "recurring" : "paid") +
                " checkpoint");
    } else require(target->display==0 && target->files,"Completed file mission did not hide its target while retaining Data");
    const auto originalComputers = expected.value("computers",std::size_t(252));
    const bool retainedComputers = state.companyWorld && state.companyWorld->computers.size() >= originalComputers &&
        std::all_of(state.companyWorld->computers.begin() + originalComputers, state.companyWorld->computers.end(),
            [&](const auto &computer) {
                const auto *host = state.findHost(computer.address);
                return computer.layout == ComputerLayout::FileServer && host && host->files && !computer.accounts().empty();
            });
    require(retainedComputers && state.companyWorld->companies.size() == expected.value("companies", std::size_t(120)) && state.population &&
                state.financial && state.financial->banks.size() == 8 && state.financial->people.size() == 80 &&
                state.population->people.size() == 80 && state.population->academicHost &&
                std::ranges::none_of(state.missionBoard->offers, [&](const auto &o) { return o.mission.id == expected.at("id"); }),
            "Offer identity returned or generated world facts disappeared");
    if (expected.contains("scheduled_id")) {
        const auto id=expected.at("scheduled_id").get<std::uint32_t>();
        const auto found = std::ranges::find(state.missionBoard->offers,id,
                                             [](const auto &o) { return o.mission.id; });
        if (assigned) {
            const auto &mission=state.missions.front();
            require(assigned==id && found==state.missionBoard->offers.end() && mission.payment==expected.at("scheduled_payment") &&
                    mission.target==expected.at("target").get<std::string>() &&
                    mission.recordChange->firstFragment==expected.at("scheduled_fragment").get<std::string>(),
                    "Reload lost the accepted recurring academic objective or returned its offer");
        } else require(found != state.missionBoard->offers.end() && found->mission.data == expected.at("scheduled_title").get<std::string>() &&
                    found->mission.payment == expected.at("scheduled_payment") && found->date == expected.at("scheduled_date"),
                    "Reload lost scheduled offer consequences");
        require(state.account.loan==expected.at("loan"),"Reload lost scheduled interest consequences");
    }
    for (std::size_t i = 1; i < state.account.logs.size(); ++i) {
        const auto &log = Test::catalogAccountLog(state.account.logs, i);
        require(log.source == "unknown" && log.owner == "Agent" && log.type == 1 && log.suspicious == 0,
                "Mission payment bank-log metadata differs");
    }
    if (expected.at("type")==4) return;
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
void expectMembershipFees(const SessionState &state, Json &expected) {
    auto expectedLogCount = expected.at("logs").get<std::size_t>();
    auto expectedBalance = expected.at("balance").get<int>();
    for (; expectedLogCount < state.account.logs.size(); ++expectedLogCount) {
        const auto &receipt = Test::catalogAccountLog(state.account.logs, expectedLogCount);
        require(receipt.description.key == "hacker-elite:membership-fee.receipt",
                "Record offer recurrence wrote an unexpected bank receipt");
        expectedBalance -= 300;
    }
    expected["logs"] = expectedLogCount;
    expected["balance"] = expectedBalance;
}
void expectResetRecordBank(const RecordBank &beforeRecurrence, const RecordBank &current, Json &expected) {
    auto resetBank=beforeRecurrence;
    for(const auto account:{"admin","readwrite","readonly"}) {
        const auto *before=resetBank.first("Name",account);
        const auto *after=current.first("Name",account);
        require(before && after && after->field("Password"),"Record security reset lost an account");
        resetBank.setField(before->id,"Password",*after->field("Password"));
    }
    if (resetBank != current) {
        std::string difference;
        for (const auto &before : resetBank.entries()) {
            const auto *after = current.find(before.id);
            if (!after || before == *after) continue;
            for (const auto &[key, value] : before.fields) {
                const auto *next = after->field(key);
                if (!next || value != *next) difference += " " + std::to_string(before.id) + "/" + key;
            }
        }
        throw std::runtime_error("Recurrence record difference, rows " + std::to_string(resetBank.entries().size()) +
                                 " -> " + std::to_string(current.entries().size()) + "; fields" + difference);
    }
    expected["bank_hash"]=bankHash(resetBank);
}
Json academicContinuation(GameSession &projection,const ContentSet &content) {
    Json hashes=Json::array();
    for (unsigned boundary=0;boundary<3;++boundary) {
        auto &state=*projection.state();
        const auto event=std::ranges::find_if(state.worldSchedule->events, Test::matchesScheduledEvent(WorldEventKind::MissionGeneration));
        require(event!=state.worldSchedule->events.end(),"Academic continuation lost its generation event");
        const auto deadline=event->date;
        state.date=std::max(state.date,deadline)+1;
        auto pending=projection.prepareWorldUpdate();
        const auto next=std::ranges::find_if(pending.state().worldSchedule->events, Test::matchesScheduledEvent(WorldEventKind::MissionGeneration));
        require(next!=pending.state().worldSchedule->events.end() && next->date>deadline,"Academic continuation did not pass its due boundary");
        hashes.push_back(recordHash(pending.state(),content));
        projection.commitSecurity(pending);
    }
    return hashes;
}
void academicJourney(Tour &t,const std::string &scenario,bool custom,const fs::path &home,bool restart,
                     const std::string &restoredHash) {
    auto &session=t.session;auto &state=*session.state();
    if (restart) {
        Json expected;std::ifstream(home/"expected.json")>>expected;
        require(restoredHash==expected.at("record_sha256").get<std::string>(),"Academic restart changed the complete saved record");
        verify(state,expected);
        require(!state.connected && !session.remotePrincipal() && session.tasks()->snapshot().empty(),
                "Academic restart retained transient authority or tasks");
        GameSession continuation;
        auto opening=prepareSession(*t.shared.sessions,*t.shared.content,state.profile,{}, {},nullptr,t.shared.resources->reader());
        continuation.publish(opening,*t.shared.content);continuation.state()->bootComplete=true;
        require(academicContinuation(continuation,*t.shared.content)==expected.at("continuation_hashes"),
                "Academic restart changed world/RNG/schedule across due boundaries");
        t.views(expected,"restart-");
        t.personRecord(expected.at("target").get<std::string>(),expected.at("record").get<std::string>());
        require(t.button("academic_uniquals")->caption==expected.at("university").get<std::string>() &&
                t.button("academic_otherquals")->caption==expected.at("other").get<std::string>(),"Academic restart UI lost committed qualifications");
        t.capture("restart-academic-record");t.click("academic_close");t.wait(12);t.disconnect();
        const auto saved=state.missions.front();t.assignedBrief(saved,"restart-academic-catalog");
        require(formatSessionText(*t.shared.content,"en",saved.description).starts_with("Saved catalog"),
                "Catalog-only restart did not change the saved academic description");
        const auto next=t.recurring(custom,"restart-academic-",{4,*state.population->academicHost});
        require(next.mission.recordChange && (!custom || next.mission.recordChange->firstFragment=="Lua qualification é"),
                "Restored academic recurrence lost selected objective policy");
        std::cout<<scenario<<" fresh-process academic fields, catalog-only UI and recurring continuation passed\n";
        return;
    }
    const auto openingComputers = state.companyWorld->computers.size();
    const auto openingCompanies = state.companyWorld->companies.size();
    t.starter();
    for (unsigned paid=0;state.uplinkRating<3 && paid<2;++paid) {
        t.internal();t.click("menuscreentext 1 4 128.185.0.8");t.wait(12);
        const auto &offers=state.missionBoard->offers;
        const auto end=offers.begin()+std::min<std::size_t>(12,offers.size());
        const auto eligibleFor=[&](unsigned kind) {
            return std::find_if(offers.begin(),end,[&](const auto &offer) {
                return offer.mission.type==kind && offer.mission.difficulty==2 && offer.acceptRating==2 && session.missionOfferVisible(offer.mission.id);
            });
        };
        auto eligible=eligibleFor(1);if(eligible==end)eligible=eligibleFor(2);
        std::optional<SessionMissionOffer> selected;
        if(eligible!=end)selected=*eligible;
        else {t.disconnect();selected=t.recurring(custom,"academic-earn-",{.type=2,.automatic=true});}
        const auto job=*selected;require(job.mission.difficulty==2,"Academic baseline needs Beginner work");
        t.accept(job);t.hack(job.mission.target,true);
        const auto data=job.mission.type==2 ? t.erase(job.mission.target,job.mission.data,custom) : t.copy(job.mission.target,job.mission.data);
        t.disconnect();
        if (job.mission.type==2) t.submit(job.mission.id);else t.submit(job.mission.id,data);
    }
    require(state.uplinkRating==3,"Academic access was not earned at Novice through paid work");
    const auto earnedScore = state.mail->uplinkScore;
    t.internal();t.click("menuscreentext 1 4 128.185.0.8");t.wait(12);
    const auto chosen=std::ranges::find_if(state.missionBoard->offers,[&](const auto &offer) {
        return offer.mission.type==4 && offer.mission.target==*state.population->academicHost && session.missionOfferVisible(offer.mission.id);
    });
    std::optional<SessionMissionOffer> selected;
    if (chosen!=state.missionBoard->offers.end()) {
        selected = *chosen;
        t.disconnect();
    }
    else {t.disconnect();selected=t.recurring(custom,"academic-first-",{4,*state.population->academicHost});}
    const auto job=*selected;
    require(job.mission.recordChange && job.mission.target==*state.population->academicHost,
            "Generated academic job did not use the canonical role");
    t.accept(job);
    const auto targetDisplay=state.findHost(job.mission.target)->display;
    const auto bankBefore=state.findComputer(job.mission.target)->records;
    const auto &objective=*job.mission.recordChange;
    const auto *person=bankBefore.first("Name",objective.record);
    require(person,"Generated academic person is absent from the real bank");
    const auto firstReply=state.mail->nextMessageId;
    t.submit(job.mission.id,{},Tour::Submission::Retry);
    require(state.findComputer(job.mission.target)->records==bankBefore,"Unchanged academic claim edited records");
    const auto incomplete=std::ranges::find_if(state.messages,[&](const auto &message) {
        return message.id>=firstReply && message.sender==job.mission.contact && message.body.key=="hacker-elite:mail.incomplete.not-changed";
    });
    require(incomplete!=state.messages.end(),"Unchanged academic claim omitted its native reply");
    t.click("hud_message "+std::to_string(incomplete-state.messages.begin()));
    t.until([&]{return t.button("email_body box")->caption.find("You haven't changed the data yet")!=std::string::npos;},
            "Academic retry reply did not reach the email UI");
    t.capture("academic-retry");t.click("email_close");
    t.personRecord(job.mission.target,objective.record);t.capture("academic-before");
    auto changed=person->fields.at(objective.field);
    if (objective.field=="University") {
        if (objective.firstFragment==objective.secondFragment) {
            const auto at=changed.rfind(", Class ");require(at!=changed.npos,"Generated class-change record lost its subject");
            changed=changed.substr(0,at)+", Class "+objective.firstFragment;
        } else changed=objective.firstFragment+", Class "+objective.secondFragment;
    } else changed=(changed=="None" || changed.empty() ? "" : changed+"\n")+objective.firstFragment;
    t.editAcademic(job.mission,changed);
    auto expectedBank=bankBefore;expectedBank.setField(person->id,objective.field,changed);
    require(state.findComputer(job.mission.target)->records==expectedBank,"Academic UI changed unrelated fields, records, IDs or accounts");
    t.click("academic_close");t.wait(12);t.disconnect();
    const auto balance=state.account.balance,score=state.mail->uplinkScore,neuro=state.mail->neuromancerScore;
    const auto messages=state.messages.size(),logs=state.account.logs.size();
    const auto oldNeuro = state.neuromancerRating;
    const auto paidReply=state.mail->nextMessageId;
    t.submit(job.mission.id);
    const int reward=custom ? 794 : job.mission.payment;
    require(score == earnedScore && job.mission.difficulty >= 3 && job.mission.difficulty <= 5,
            "Academic journey did not retain the earned baseline and visible native difficulty");
    const int nextScore=score+int(job.mission.difficulty)+(custom?4:0),nextNeuro=neuro+(custom?37:-5);
    require(nextScore < 35 && nextNeuro >= -16 && nextNeuro < 64, "Academic payment escaped the checked rank range");
    const int nextRank = nextScore >= 15 ? 4 : 3;
    const unsigned nextNeuroRank = nextNeuro >= 32 ? 6 : nextNeuro < 0 ? 4 : 5;
    const auto *record=expectedBank.find(person->id);
    Json expected{{"type",4},{"id",job.mission.id},{"target",job.mission.target},{"target_display",targetDisplay},
        {"record",objective.record},{"bank_hash",bankHash(expectedBank)},{"university",record->fields.at("University")},
        {"other",record->fields.at("Other")},{"contact",job.mission.contact},{"reward",reward},{"balance",balance+reward},
        {"score",nextScore},{"rank",nextRank},{"rank_name",nextRank==4?"Confident":"Novice"},{"neuro_score",nextNeuro},
        {"neuro_rank",nextNeuroRank},{"neuro_name",nextNeuroRank==6?"Aggressive":nextNeuroRank==4?"Untrustworthy":"Neutral"},
        {"logs",logs+1},{"messages",messages+1+(nextRank>3)+(nextNeuroRank!=oldNeuro)},{"reply_id",paidReply},
        {"computers",openingComputers},{"companies",openingCompanies}};
    verify(state,expected);t.views(expected,"");
    const auto beforeRecurrence=state.findComputer(job.mission.target)->records;
    const auto live=t.recurring(custom,"academic-",{4,*state.population->academicHost});
    expectResetRecordBank(beforeRecurrence, state.findComputer(job.mission.target)->records, expected);
    require(live.mission.recordChange && (!custom || (live.mission.recordChange->field=="Other" &&
            live.mission.recordChange->firstFragment=="Lua qualification é")),"Live academic offer lost selected qualification policy");
    expectMembershipFees(state, expected);
    expected["scheduled_id"]=live.mission.id;expected["scheduled_title"]=live.mission.data;
    expected["scheduled_payment"]=live.mission.payment;expected["scheduled_date"]=live.date;
    expected["messages"]=state.messages.size();expected["loan"]=state.account.loan;
    verify(state,expected);
    t.accept(live);t.assignedBrief(live.mission,"academic-recurring-assigned");
    expected["assigned_id"]=live.mission.id;expected["scheduled_fragment"]=live.mission.recordChange->firstFragment;
    expected["messages"]=state.messages.size();expected["loan"]=state.account.loan;
    verify(state,expected);t.desktop.storeState();session.save(*t.shared.sessions,*t.shared.content);
    expected["record_sha256"]=recordHash(state,*t.shared.content);
    expected["continuation_hashes"]=academicContinuation(session,*t.shared.content);
    std::ofstream output(home/"expected.json");output<<expected.dump(2);output.close();
    require(!output.fail(),"Cannot save academic journey expectations");
    std::cout<<scenario<<" board/Contact/hack/search/retry/edit/mail/payment passed reward="<<reward<<'\n';
}
void socialJourney(Tour &t,const std::string &scenario,bool custom,const fs::path &home,bool restart,
                   const std::string &restoredHash,bool reselected,const ContentSet *nextContent) {
    auto &session=t.session;auto &state=*session.state();const auto &content=*t.shared.content;
    const auto target=*state.socialSecurity->host;
    if(restart) {
        Json expected;std::ifstream(home/"expected.json")>>expected;
        require(restoredHash==expected.at(reselected?"reselected_record_sha256":"record_sha256").get<std::string>(),
                "Social restart changed complete saved record");
        verify(state,expected);
        require(!state.connected && !session.remotePrincipal() && session.tasks()->snapshot().empty(),
                "Social restart retained transient authority or tasks");
        GameSession continuation;
        auto opening=prepareSession(*t.shared.sessions,content,state.profile,{}, {},nullptr,t.shared.resources->reader());
        continuation.publish(opening,content);continuation.state()->bootComplete=true;
        require(academicContinuation(continuation,content)==expected.at(reselected?"reselected_continuation_hashes":"continuation_hashes"),
                "Social restart changed world/RNG/queue at three controlled generation boundaries");
        t.views(expected,"restart-social-");
        t.personRecord(target,expected.at("record").get<std::string>());
        for(const auto &[id,key]:std::initializer_list<std::pair<const char *,const char *>>{
                {"ss_num","Social Security"},{"ss_dob","D.O.B"},{"ss_marital","Marital Status"},{"ss_personal","Personal Status"}})
            require(t.button(id)->caption==expected.at("fields").at(key).get<std::string>(),"Social restored UI lost saved field bytes");
        t.capture("restart-social-record");t.click("ss_close");t.wait(12);t.disconnect();
        const auto saved=state.missions.front();t.assignedBrief(saved,"restart-social-catalog");
        require(formatSessionText(content,"en",saved.description).starts_with("Saved catalog"),
                "Catalog-only restart did not change the saved social description");
        for(unsigned i=0;i<(reselected?2u:1u);++i) {
            const auto live=t.recurring(custom,reselected?"reselected-social-":"restart-social-",
                {.type=4,.target=target,.period=reselected?std::optional(900):std::nullopt,
                 .payment=reselected?std::optional(888):std::nullopt});
            require(live.mission.recordChange && ((!custom && !reselected) ||
                live.mission.recordChange->firstFragment==(reselected?"Reselected status é":"Lua status é")),
                "Restart social generation lost the active objective rule");
            if(custom || reselected)
                require(formatSessionText(content,"en",live.mission.details).find(live.mission.recordChange->firstFragment)!=std::string::npos,
                        "Selected social brief omitted its raw UTF-8 objective");
            t.accept(live);t.assignedBrief(live.mission,reselected?"reselected-social-assigned":"restart-social-assigned");
        }
        std::cout<<scenario<<" fresh-process paid fields, catalog, exact projections and "
            <<(reselected?"two reselected":"live")<<" social assignments passed"<<std::endl;
        return;
    }
    const auto openingComputers = state.companyWorld->computers.size();
    const auto openingCompanies = state.companyWorld->companies.size();
    t.starter();
    for(unsigned paid=0;state.uplinkRating<4 && paid<12;++paid) {
        t.internal();t.click("menuscreentext 1 4 128.185.0.8");t.wait(12);
        const auto &offers=state.missionBoard->offers;
        const auto end=offers.begin()+std::min<std::size_t>(12,offers.size());
        const auto found=std::find_if(offers.begin(),end,[&](const auto &offer) {
            const auto &m=offer.mission;
            if((m.type!=1 && m.type!=2) || offer.acceptRating>static_cast<int>(state.uplinkRating) || !session.missionOfferVisible(m.id))return false;
            const auto *host=state.findHost(m.target);
            return host && host->files && std::ranges::any_of(host->files->entries(),[&](const auto &f){return f && f->data.title==m.data && f->data.encrypted==0;});
        });
        std::optional<SessionMissionOffer> selected;
        if(found!=end)selected=*found;
        else {t.disconnect();selected=t.recurring(custom,"social-earn-",{.type=2,.automatic=true});}
        const auto job=*selected;t.accept(job);t.hack(job.mission.target,true);
        const auto data=job.mission.type==2?t.erase(job.mission.target,job.mission.data,custom):t.copy(job.mission.target,job.mission.data);
        t.disconnect();t.submit(job.mission.id,job.mission.type==2?std::nullopt:std::optional(data));
        if(job.mission.type==1)t.clearLocal(job.mission.data);
        std::cout<<scenario<<" earned work "<<paid+1<<" rank="<<state.uplinkRating<<" score="<<state.mail->uplinkScore<<std::endl;
    }
    require(state.uplinkRating==4 && state.mail->uplinkScore>=15,"Social board access was not earned through paid missions");
    t.internal();t.click("menuscreentext 2 6 128.185.0.8");t.wait(10);
    std::string proxyRow;
    for(const auto &row:t.desktop.buttons().drawing())if(row.button->id().starts_with("SWsale ") && row.button->caption.starts_with("Proxy_Disable"))proxyRow=row.button->id();
    require(!proxyRow.empty(),"Market lost Proxy Disable");const auto balanceBeforeTool=state.account.balance;
    t.click(proxyRow);t.click("swsales_accept");t.wait(12);
    require(state.account.balance==balanceBeforeTool-3000 && std::ranges::any_of(state.gateway.files.entries(),[](const auto &f){return f && f->data.title=="Proxy_Disable" && f->data.version==1;}),
            "Social journey did not buy native Proxy Disable v1");t.disconnect();
    t.internal();t.click("menuscreentext 1 4 128.185.0.8");t.wait(12);
    const auto &offers=state.missionBoard->offers;
    const auto end=offers.begin()+std::min<std::size_t>(12,offers.size());
    const auto found=std::find_if(offers.begin(),end,[&](const auto &offer){return offer.mission.type==4 && offer.mission.target==target && session.missionOfferVisible(offer.mission.id);});
    std::optional<SessionMissionOffer> selected;
    if(found!=end)selected=*found;else{t.disconnect();selected=t.recurring(custom,"social-first-",{4,target});}
    const auto job=*selected;require(job.mission.recordChange && job.mission.recordChange->field=="Personal Status","Social job lost native objective");
    t.accept(job);const auto objective=*job.mission.recordChange;
    const auto targetDisplay=state.findHost(target)->display;
    const auto bankBefore=state.findComputer(target)->records;const auto *person=bankBefore.first("Name",objective.record);
    require(person,"Social target person is missing");
    const auto firstReply=state.mail->nextMessageId;t.submit(job.mission.id,{},Tour::Submission::Retry);
    require(state.findComputer(target)->records==bankBefore,"Incomplete social claim mutated its bank");
    const auto incomplete=std::ranges::find_if(state.messages,[&](const auto &m){return m.id>=firstReply && m.sender==job.mission.contact && m.body.key=="hacker-elite:mail.incomplete.not-changed";});
    require(incomplete!=state.messages.end(),"Social retry lost its native reply");
    t.click("hud_message "+std::to_string(incomplete-state.messages.begin()));
    t.until([&]{return t.button("email_body box")->caption.find("You haven't changed the data yet")!=std::string::npos;},"Social retry did not reach mail UI");
    t.capture("social-retry");t.click("email_close");
    t.personRecord(target,objective.record);t.click("ss_personal");t.key(SDLK_ESCAPE);t.text(objective.firstFragment);
    t.socialResult("Denied access by Proxy Server");require(state.findComputer(target)->records==bankBefore,"Proxy denied edit changed bank");
    t.disableProxy();require(session.remotePrincipal(),"Proxy work lost accepted social login");
    t.socialResult("Social Security Record updated");
    auto expectedBank=bankBefore;expectedBank.setField(person->id,objective.field,objective.firstFragment);
    require(state.findComputer(target)->records==expectedBank,"Social UI changed credentials, other fields or stable records");
    t.capture("social-updated");t.click("ss_close");t.wait(12);t.disconnect();
    const auto balance=state.account.balance,score=state.mail->uplinkScore,neuro=state.mail->neuromancerScore;
    const auto logs=state.account.logs.size(),messages=state.messages.size();const auto oldNeuro=state.neuromancerRating;
    const auto reply=state.mail->nextMessageId;t.submit(job.mission.id);
    const auto reward=custom?794:job.mission.payment;
    const int nextScore=score+int(job.mission.difficulty)+(custom?4:0),nextNeuro=neuro+(custom?37:-5);
    require(nextScore>=15 && nextScore<35 && nextNeuro>=-16 && nextNeuro<256,"Social expected rank vector needs explicit extension");
    const unsigned neuroRank=nextNeuro>=64?7:nextNeuro>=32?6:nextNeuro>=0?5:4;
    const char *neuroName=neuroRank==7?"Single minded":neuroRank==6?"Aggressive":neuroRank==5?"Neutral":"Untrustworthy";
    const auto &bank=state.findComputer(target)->records;const auto *record=bank.find(person->id);
    Json expected{{"social",true},{"type",4},{"id",job.mission.id},{"target",target},{"target_display",targetDisplay},
        {"computers",openingComputers},{"companies",openingCompanies},
        {"record",objective.record},{"bank_hash",bankHash(bank)},{"fields",record->fields},{"contact",job.mission.contact},
        {"reward",reward},{"balance",balance+reward},{"score",nextScore},{"rank",4},{"rank_name","Confident"},
        {"neuro_score",nextNeuro},{"neuro_rank",neuroRank},{"neuro_name",neuroName},{"logs",logs+1},
        {"messages",messages+1+(neuroRank!=oldNeuro)},{"reply_id",reply}};
    verify(state,expected);t.views(expected,"social-");
    const auto beforeRecurrence=state.findComputer(target)->records;
    const auto live=t.recurring(custom,"social-",{4,target});
    require(live.mission.recordChange && (!custom || live.mission.recordChange->firstFragment=="Lua status é"),
            "Live social generation lost selected objective policy");
    if(custom)require(formatSessionText(content,"en",live.mission.details).find("Lua status é")!=std::string::npos,
                      "Custom social brief omitted its raw UTF-8 objective");
    expectResetRecordBank(beforeRecurrence, state.findComputer(target)->records, expected);
    expectMembershipFees(state, expected);
    expected["scheduled_id"]=live.mission.id;expected["scheduled_title"]=live.mission.data;
    expected["scheduled_payment"]=live.mission.payment;expected["scheduled_date"]=live.date;
    expected["messages"]=state.messages.size();expected["loan"]=state.account.loan;verify(state,expected);
    t.accept(live);t.assignedBrief(live.mission,"social-recurring-assigned");
    expected["assigned_id"]=live.mission.id;expected["scheduled_fragment"]=live.mission.recordChange->firstFragment;
    expected["messages"]=state.messages.size();expected["loan"]=state.account.loan;
    verify(state,expected);t.desktop.storeState();session.save(*t.shared.sessions,content);
    expected["record_sha256"]=recordHash(state,content);
    require(nextContent,"Social journey lacks its reselected continuation provider");
    GameSession changed;
    auto opening=prepareSession(*t.shared.sessions,*nextContent,state.profile,{}, {},nullptr,t.shared.resources->reader());
    changed.publish(opening,*nextContent);changed.state()->bootComplete=true;
    expected["reselected_record_sha256"]=recordHash(*changed.state(),*nextContent);
    require(expected["reselected_record_sha256"]==recordHash(state,*nextContent),
            "Rule reselection changed known saved social facts");
    expected["reselected_continuation_hashes"]=academicContinuation(changed,*nextContent);
    expected["continuation_hashes"]=academicContinuation(session,content);
    std::ofstream out(home/"expected.json");out<<expected.dump(2);out.close();require(!out.fail(),"Cannot save social expectations");
    std::cout<<scenario<<" generated/Contact/password/Proxy/edit/retry/paid mission passed reward="<<reward<<std::endl;
}
void lookupTraceAddress(Tour &t, const std::string &input, std::string_view address, bool found);

void connectFinancialBank(Tour &t, const std::string &bank) {
    auto &session = t.session;
    if (std::ranges::find(session.state()->links, bank) == session.state()->links.end()) {
        const bool clockRan = t.clockRuns;
        t.clockRuns = false;
        lookupTraceAddress(t, bank, bank, true);
        t.clockRuns = clockRan;
    }
    if (session.state()->findHost(bank)->display == 0) {
        t.click("linksscreen_filtertext"); t.key(SDLK_ESCAPE);
        t.text(session.state()->findComputer(bank)->name); t.click("linksscreen_filter");
        const auto &links = session.state()->links;
        const auto found = std::ranges::find(links, bank);
        require(found != links.end(), "Completed financial target lost its saved link");
        t.click("linksscreen_showlink 0");
        require(session.state()->findHost(bank)->display == 1,
                "Saved financial link did not reveal its map location");
        t.click("linksscreen_filtertext"); t.key(SDLK_ESCAPE); t.click("linksscreen_filter");
    }
    t.connect(bank, Tour::Route::Long);
}
void openFinancialCustomer(Tour &t, const FinancialAccountReference &reference) {
    auto &session = t.session;
    connectFinancialBank(t, reference.bank);
    t.click("menuscreentext 2 2 " + reference.bank);
    const auto name = std::to_string(reference.number);
    const auto *record = session.state()->findComputer(reference.bank)->records.first("Name", name);
    require(record && record->field("Password"), "Financial customer has no login record");
    const auto password = *record->field("Password");
    t.click("useridscreen_name"); t.text(name);
    const auto task = t.launch("Password_Breaker", 4);
    t.click("useridscreen_image");
    require(session.security()->progress.tracing && !session.remotePrincipal(),
            "Customer password work omitted Monitor tracing or authenticated early");
    t.until([&] { return t.button("useridscreen_code")->caption == password; },
            "Purchased Password Breaker did not discover the generated customer password", 5000);
    if (session.passwordBreaker(task)) t.click("passwordbreaker_close " + std::to_string(task.instance));
    t.click("useridscreen_proceed"); t.wait(12);
    require(session.remoteBankAccount() && session.remoteBankAccount()->reference == reference,
            "Customer login did not bind the mission's exact account");
}
std::string inspectFinancialAccount(Tour &t, const SessionMission &mission, std::string_view capture) {
    require(mission.type == 3 && mission.financialQuery, "Financial job has no typed objective");
    auto &session = t.session;
    const FinancialAccountReference reference{mission.target, mission.financialQuery->account};
    const auto facts = session.state()->financialAccount(reference);
    require(facts.has_value(), "Generated financial objective has no real account");
    const auto owner = std::string(facts->owner);
    const auto balance = facts->balance, loan = facts->loan;
    const auto money = session.state()->account;
    openFinancialCustomer(t, reference);
    if (mission.financialQuery->mode == FinancialQueryMode::TraceTransfer) {
        const auto financial = session.state()->financial;
        t.click("bank_option1"); t.wait(12);
        require(t.button("logscreen_subtitle")->caption == "Account Statement",
                "Trace job did not open the source account statement");
        FinancialAccountReference receiver;
        for (unsigned row = 0; row < 15; ++row) {
            const auto control = t.desktop.buttons().get("logscreen_log " + std::to_string(row));
            if (!control) continue;
            const auto &caption = control->caption;
            constexpr std::string_view prefix = "c transfered to IP ", separator = ", acc no. ";
            const auto at = caption.find(prefix);
            if (at == caption.npos) continue;
            const auto start = at + prefix.size(), split = caption.find(separator, start);
            require(split != caption.npos, "Statement transfer lacks its counterpart account");
            receiver.bank = caption.substr(start, split-start);
            const auto number = std::string_view(caption).substr(split+separator.size());
            const auto parsed = std::from_chars(number.data(), number.data()+number.size(), receiver.number);
            require(parsed.ec == std::errc{} && parsed.ptr == number.data()+number.size(),
                    "Statement counterpart number is not a complete signed integer");
            if (t.retailAssets) {
                const auto action = caption.substr(caption.find("    ") + 4);
                const auto width = t.shared.assets->fonts.get(FontRole::Small).layoutLegacy(action).width;
                require(width <= 300, "Statement counterpart extends beyond the visible row: " + std::to_string(width));
            }
            break;
        }
        require(!receiver.bank.empty() && receiver != reference && session.state()->financial == financial,
                "Source statement did not reveal a distinct receiver or changed financial state");
        t.capture("financial-trace-statement");
        t.click("logscreen_close"); t.wait(12);
        require(session.remoteBankAccount() && session.remoteBankAccount()->reference == reference,
                "Closing the statement changed source customer authority");
        t.disconnect();
        openFinancialCustomer(t, receiver);
        t.click("bank_option0");
        const auto answer = t.button("accountscreen_accountname")->caption;
        t.capture("financial-trace-receiver");
        require(t.button("accountscreen_accountnumber")->caption == std::to_string(receiver.number) &&
                    session.remoteBankAccount()->reference == receiver && !answer.empty(),
                "Receiver UI lost its exact account/authority binding");
        require(!mission.financialQuery->receiver || answer == *mission.financialQuery->receiver,
                "Most recent visible transfer does not lead to this generated job's captured receiver");
        require(session.state()->financial == financial, "Customer inspection changed financial bank values");
        require(session.state()->account == money, "Customer inspection changed current Player money/logs");
        t.click("accountscreen_close"); t.wait(12); t.click("bank_option4"); t.wait(12);
        t.disconnect();
        return answer;
    }
    t.click("bank_option0");
    const auto name = std::to_string(reference.number);
    require(t.button("accountscreen_accountname")->caption == owner &&
                t.button("accountscreen_accountnumber")->caption == name &&
                t.button("accountscreen_balance")->caption == std::to_string(balance) &&
                t.button("accountscreen_loan")->caption == std::to_string(loan) &&
                session.state()->account == money,
            "Generated account UI displayed another owner or changed player money");
    const auto answer = t.button(mission.financialQuery->mode == FinancialQueryMode::Balance ?
                                 "accountscreen_balance" : "accountscreen_loan")->caption;
    t.capture(capture); t.click("accountscreen_close"); t.wait(12);
    t.click("bank_option4"); t.wait(12);
    require(session.remoteBankAccount().has_value(), "Same-bank Done lost customer authority");
    t.disconnect();
    return answer;
}
SessionMissionOffer awaitCareerOffer(Tour &t, std::uint32_t kind,
                                    const std::function<bool(const SessionMissionOffer &)> &available = {}) {
    auto &state = *t.session.state();
    const auto nextId = state.missionBoard->nextMissionId;
    const auto eligible = [&](const SessionMissionOffer &offer) {
        const auto &mission = offer.mission;
        return mission.id >= nextId && mission.type == kind &&
               offer.minimumRating <= static_cast<int>(state.uplinkRating) &&
               (kind != 3 || (mission.financialQuery && mission.financialQuery->mode == FinancialQueryMode::Balance)) &&
               (!available || available(offer));
    };
    state.speed = 4;
    t.until([&] { return std::ranges::any_of(state.missionBoard->offers, eligible); },
            "The default career generator produced no eligible new offer", 4000);
    state.speed = 1;
    return *std::ranges::find_if(state.missionBoard->offers, eligible);
}

void shutdownCareer(Tour &t, const fs::path &home, const SessionMissionOffer &retained);
void reopenPaidCareer(Tour &t, const fs::path &home, const std::string &restoredHash);

void earnCareerRank(Tour &t, std::uint32_t rank) {
    auto &state = *t.session.state();
    for (unsigned paid = 0; state.uplinkRating < rank && paid < 12; ++paid) {
        const auto job = awaitCareerOffer(t, 3);
        t.accept(job);
        const auto answer = inspectFinancialAccount(t, job.mission, "career-balance");
        const auto score = state.mail->uplinkScore;
        const auto balance = state.account.balance;
        t.submit(job.mission.id, {}, Tour::Submission::Complete, answer);
        require(state.mail->uplinkScore == score + static_cast<std::int32_t>(job.mission.difficulty) &&
                    state.account.balance == balance + job.mission.payment,
                "Career advancement did not come from the paid financial claim");
        t.clearOldMail();
    }
}

void skilledCareer(Tour &t, const fs::path &home, bool restart, const std::string &restoredHash) {
    auto &session = t.session;
    auto &state = *session.state();
    const auto &content = *t.shared.content;
    require(state.missions.empty(), "The career checkpoint retained an earlier assignment");
    if (restart) {
        Json saved;
        std::ifstream(home / "career.json") >> saved;
        require(restoredHash == saved.at("record_sha256").get<std::string>() && state.uplinkRating == 6 &&
                    state.mail->uplinkScore == saved.at("score"),
                "Reopening changed the earned rank or its world");
        const auto offer = std::ranges::find(state.missionBoard->offers, saved.at("offer").get<std::uint32_t>(),
            [](const auto &entry) { return entry.mission.id; });
        require(offer != state.missionBoard->offers.end() && offer->mission.type == 8,
                "Reopening lost the remove-computer offer");
        shutdownCareer(t, home, *offer);
        return;
    }
    earnCareerRank(t, 6);
    require(state.uplinkRating == 6 && state.mail->uplinkScore >= 60,
            "The career did not earn Skilled through completed jobs");
    t.click("hud_status");
    t.until([&] { return t.button("status_uplinkrating")->caption.find("Skilled") != std::string::npos; },
            "Status did not show the earned Skilled rank");
    t.click("hud_status");
    const auto offer = awaitCareerOffer(t, 8);
    require(state.findComputer(offer.mission.target) && offer.minimumRating >= 6,
            "Live remove-computer generation lost the world target or rank gate");
    t.showOffer(offer);
    t.disconnect();
    t.desktop.storeState();
    session.save(*t.shared.sessions, content);
    std::ofstream out(home / "career.json");
    out << Json{{"offer", offer.mission.id}, {"score", state.mail->uplinkScore},
        {"record_sha256", recordHash(state, content)}};
    out.close();
    require(!out.fail(), "Cannot save career expectations");
    std::cout << "Earned Skilled and saw a newly generated remove-computer offer\n";
}

void financialJourney(Tour &t, const fs::path &home, bool restart, const std::string &restoredHash, bool paidOnly,
                      bool custom, bool reselected, const ContentSet *nextContent, Resources::Reader runtimeResources,
                      bool traceOnly, bool career) {
    auto &session = t.session; auto &state = *session.state(); const auto &content = *t.shared.content;
    Json expected;
    if (career && paidOnly) { reopenPaidCareer(t, home, restoredHash); return; }
    if (career && restart) { skilledCareer(t, home, true, restoredHash); return; }
    if (restart) {
        std::ifstream(home / "expected.json") >> expected;
        require(restoredHash == expected.at(reselected ? "reselected_record_sha256" : "record_sha256").get<std::string>(),
                "Financial restart changed the complete saved record");
        require(!state.connected && !session.remotePrincipal() && session.tasks()->snapshot().empty(),
                "Financial restart retained transient access or tasks");
        require(state.missions.size() == 1 && state.missions.front().id == expected.at("assigned_id") &&
                    state.missions.front().financialQuery &&
                    state.missions.front().financialQuery->account == expected.at("assigned_account") &&
                    state.missions.front().payment == expected.at("assigned_payment"),
                "Financial restart lost the retained typed assignment");
        GameSession continuation;
        auto opening = prepareSession(*t.shared.sessions, content, state.profile, {}, {}, nullptr,
                                      runtimeResources);
        continuation.publish(opening, content); continuation.state()->bootComplete = true;
        require(academicContinuation(continuation, content) ==
                    expected.at(reselected ? "reselected_continuation_hashes" : "continuation_hashes"),
                "Financial restart changed complete world/RNG/queue at controlled generation boundaries");
        require(state.account.balance == expected.at("saved_balance"),
                "Financial restart changed the saved player balance");
        auto restoredViews = expected;
        restoredViews["balance"] = expected.at("saved_balance");
        t.clearOldMail(expected.at("reply_id").get<std::uint32_t>());
        t.views(restoredViews, "financial-restart-");
        for (const auto &job : expected.at("jobs")) {
            if (traceOnly) continue;
            SessionMission mission;
            mission.type = 3; mission.target = job.at("target").get<std::string>();
            mission.financialQuery = SessionFinancialQuery{job.at("account").get<std::int32_t>(),
                job.at("mode") == "Balance" ? FinancialQueryMode::Balance : FinancialQueryMode::Loan};
            require(inspectFinancialAccount(t, mission, "financial-restored-" + job.at("mode").get<std::string>()) ==
                        job.at("saved_answer").get<std::string>(),
                    "Fresh-process financial UI lost the inspected answer");
        }
        const auto saved = state.missions.front();
        t.assignedBrief(saved, "financial-saved-catalog");
        require(formatSessionText(content, "en", saved.description).starts_with("Saved catalog"),
                "Catalog-only restart did not change the retained financial description");
        if (traceOnly && !reselected) {
            require(saved.financialQuery->mode == FinancialQueryMode::TraceTransfer && saved.financialQuery->receiver,
                    "Saved trace assignment lost its captured name");
            require(inspectFinancialAccount(t, saved, "financial-restored-trace") == *saved.financialQuery->receiver,
                    "Fresh-process statement and receiver UI lost the retained trace answer");
        }
        if (reselected) {
            const auto answer = inspectFinancialAccount(t, saved, "financial-reselected-account");
            const auto balance = state.account.balance, score = state.mail->uplinkScore;
            const auto neuro = state.mail->neuromancerScore;
            const auto financial = state.financial;
            t.submit(saved.id, {}, Tour::Submission::Retry, (custom ? "verified é " : "") + answer);
            require(state.mail->uplinkScore == score && state.mail->neuromancerScore == neuro && state.financial == financial,
                    "Reselected financial predicate paid or changed the account on an old-rule answer");
            t.wait(12);
            const auto reply = state.mail->nextMessageId;
            t.submit(saved.id, {}, Tour::Submission::Complete, "reviewed é " + answer);
            const auto nextScore = score + static_cast<int>(saved.difficulty) + 1;
            require(state.account.balance == balance + saved.payment + 29 && state.mail->uplinkScore == nextScore &&
                        state.mail->neuromancerScore == neuro && state.financial == financial && state.missions.empty(),
                    "Saved financial assignment did not use the newly selected predicate and rewards");
            auto paid = expected;
            paid["balance"] = balance + saved.payment + 29; paid["reward"] = saved.payment + 29;
            paid["reply_id"] = reply; paid["contact"] = saved.contact;
            require(nextScore >= 35 && nextScore < 90, "Reselected financial score escaped the checked rank range");
            paid["rank_name"] = nextScore < 60 ? "Intermediate" : "Skilled";
            t.clearOldMail(reply); t.views(paid, "financial-reselected-paid-");
        }
        for (unsigned i = 0; i < (reselected ? 2u : 1u); ++i) {
            const auto live = t.recurring(custom, "financial-restored-",
                {.type=3, .period=reselected ? std::optional(900) : std::nullopt,
                 .payment=reselected ? std::optional(888) : std::nullopt});
            require(live.mission.financialQuery.has_value(), "Restored financial generation lost its typed objective");
            t.accept(live); t.assignedBrief(live.mission, "financial-restored-recurring");
        }
        std::cout << "financial-" << (custom ? "custom" : "default")
                  << " fresh-process record, accounts, catalog, projections and "
                  << (reselected ? "reselected paid/live rules" : "live recurrence") << " passed" << std::endl;
        return;
    }
    if (!paidOnly) t.starter();
    for (unsigned paid = 0; !paidOnly && state.uplinkRating < 5 && paid < 24; ++paid) {
        t.internal(); t.click("menuscreentext 1 4 128.185.0.8"); t.wait(12);
        const auto &offers = state.missionBoard->offers;
        const auto end = offers.begin() + std::min<std::size_t>(12, offers.size());
        const auto found = std::find_if(offers.begin(), end, [&](const auto &offer) {
            const auto &m = offer.mission;
            if ((m.type != 1 && m.type != 2) || offer.acceptRating > static_cast<int>(state.uplinkRating) ||
                !session.missionOfferVisible(m.id)) return false;
            const auto *host = state.findHost(m.target);
            return host && host->files && std::ranges::any_of(host->files->entries(), [&](const auto &f) {
                return f && f->data.title == m.data && f->data.encrypted == 0;
            });
        });
        std::optional<SessionMissionOffer> selected;
        if (found != end) selected = *found;
        else { t.disconnect(); selected = t.recurring(custom, "financial-earn-", {.type=2, .automatic=true}); }
        const auto job = *selected; t.accept(job); t.hack(job.mission.target, true);
        const auto data = job.mission.type == 2 ? t.erase(job.mission.target, job.mission.data, custom) :
                                                t.copy(job.mission.target, job.mission.data);
        t.disconnect(); t.submit(job.mission.id, job.mission.type == 2 ? std::nullopt : std::optional(data));
        if (job.mission.type == 1) t.clearLocal(job.mission.data);
        std::cout << "financial-" << (custom ? "custom" : "default") << " earned work " << paid + 1 << " rank=" << state.uplinkRating << std::endl;
    }
    require(state.uplinkRating == 5 && state.mail->uplinkScore >= 35,
            "Financial board access was not earned through actual paid jobs");
    require(state.missions.empty(), "Financial earned checkpoint retained an earlier assignment");
    t.clearOldMail();
    if (career) { skilledCareer(t, home, false, {}); return; }
    t.desktop.storeState(); session.save(*t.shared.sessions, content);
    Json jobs = Json::array();
    const auto modes = traceOnly ? std::vector{FinancialQueryMode::TraceTransfer} :
                                  std::vector{FinancialQueryMode::Balance, FinancialQueryMode::Loan};
    for (const auto mode : modes) {
        const auto job = t.recurring(custom, "financial-", {.type=3, .financialMode=mode});
        t.accept(job); t.assignedBrief(job.mission, "financial-assigned");
        const auto financial = state.financial;
        const auto answer = inspectFinancialAccount(t, job.mission,
            mode == FinancialQueryMode::Balance ? "financial-customer-Balance" :
            mode == FinancialQueryMode::Loan ? "financial-customer-Loan" : "financial-customer-TraceTransfer");
        const auto balance = state.account.balance, score = state.mail->uplinkScore;
        const auto neuro = state.mail->neuromancerScore; const auto neuroRank = state.neuromancerRating;
        const auto logs = state.account.logs.size();
        const auto firstReply = state.mail->nextMessageId;
        t.submit(job.mission.id, {}, Tour::Submission::Retry, custom ? answer : "deliberately inaccurate");
        const auto incomplete = std::ranges::find_if(state.messages, [&](const auto &m) {
            return m.id >= firstReply && m.sender == job.mission.contact &&
                   m.body.key == (mode == FinancialQueryMode::TraceTransfer ?
                       "hacker-elite:mail.incomplete.not-responsible" :
                       "hacker-elite:mail.incomplete.inaccurate");
        });
        require(incomplete != state.messages.end() && state.financial == financial &&
                    state.mail->uplinkScore == score && state.mail->neuromancerScore == neuro &&
                    state.account.logs.size() == logs,
                "Inaccurate financial reply changed money, ratings or the target accounts");
        t.click("hud_message " + std::to_string(incomplete - state.messages.begin()));
        t.until([&] { return t.button("email_body box")->caption.find(mode == FinancialQueryMode::TraceTransfer ?
            "that person is not responsible" : "not accurate") != std::string::npos; },
                "Financial retry did not reach the mail UI");
        t.capture("financial-retry"); t.click("email_close"); t.wait(12);
        const auto messages = state.messages.size();
        const auto reply = state.mail->nextMessageId;
        t.submit(job.mission.id, {}, Tour::Submission::Complete, (custom ? "verified é " : "") + answer);
        const auto nextScore = score + static_cast<int>(job.mission.difficulty) + (custom ? 4 : 0);
        const auto reward = job.mission.payment + (custom ? 17 : 0);
        require(nextScore < 60, "Financial paid journey escaped the expected Intermediate rank");
        constexpr std::array neuroNames{"Morally bankrupt", "Sociopathic", "Indiscriminate", "Notorious",
            "Untrustworthy", "Neutral", "Aggressive", "Single minded", "Activist", "Anarchic", "Revolutionary"};
        expected = {{"balance",balance + reward}, {"reward",reward},
            {"rank_name","Intermediate"}, {"neuro_name",neuroNames.at(neuroRank)},
            {"contact",job.mission.contact}, {"reply_id",reply}};
        require(state.account.balance == balance + reward && state.account.logs.size() == logs + 1 &&
                    state.mail->uplinkScore == nextScore && state.uplinkRating == 5 &&
                    state.mail->neuromancerScore == neuro && state.neuromancerRating == neuroRank &&
                    state.messages.size() == messages + 1 && state.financial == financial &&
                    state.missions.empty() && state.mail->pending.empty() &&
                    state.findHost(job.mission.target)->display == 0 &&
                    std::ranges::none_of(state.missionBoard->offers, [&](const auto &o) { return o.mission.id == job.mission.id; }),
                "Paid financial outcome changed the target accounts or lost native rewards/removal");
        const auto &log = Test::catalogAccountLog(state.account.logs, state.account.logs.size() - 1);
        require(log.source == "unknown" && log.owner == "Agent" && log.type == 1 && !log.suspicious,
                "Financial reward lost its player-account payment log");
        t.views(expected, "financial-paid-");
        jobs.push_back({{"target",job.mission.target}, {"account",job.mission.financialQuery->account},
            {"mode",financialQueryModeName(mode)}});
        std::cout << "financial-" << (custom ? "custom" : "default") << ' ' << jobs.back().at("mode")
                  << " generated/password/retry/paid passed" << std::endl;
    }
    const auto live = t.recurring(custom, "financial-saved-",
        {.type=3, .financialMode=traceOnly ? std::optional(FinancialQueryMode::TraceTransfer) : std::nullopt});
    t.accept(live); t.assignedBrief(live.mission, "financial-saved-assigned");
    if (!traceOnly) {
        for (auto &job : jobs) {
            const FinancialAccountReference reference{job.at("target").get<std::string>(),
                job.at("account").get<std::int32_t>()};
            const auto account = state.financialAccount(reference);
            require(account.has_value(), "Saved financial checkpoint lost an inspected account");
            job["saved_answer"] = std::to_string(job.at("mode") == "Balance" ? account->balance : account->loan);
        }
    }
    expected["assigned_id"] = live.mission.id; expected["assigned_account"] = live.mission.financialQuery->account;
    expected["assigned_payment"] = live.mission.payment;
    expected["saved_balance"] = state.account.balance;
    t.desktop.storeState(); session.save(*t.shared.sessions, content);
    expected["jobs"] = jobs; expected["record_sha256"] = recordHash(state, content);
    require(nextContent, "Financial journey lacks its reselected providers");
    GameSession changed;
    auto opening = prepareSession(*t.shared.sessions, *nextContent, state.profile, {}, {}, nullptr,
                                  runtimeResources);
    changed.publish(opening, *nextContent); changed.state()->bootComplete = true;
    expected["reselected_record_sha256"] = recordHash(*changed.state(), *nextContent);
    require(expected["reselected_record_sha256"] == recordHash(state, *nextContent),
            "Rule reselection changed known saved financial facts");
    expected["reselected_continuation_hashes"] = academicContinuation(changed, *nextContent);
    expected["continuation_hashes"] = academicContinuation(session, content);
    std::ofstream out(home / "expected.json"); out << expected.dump(2); out.close();
    require(!out.fail(), "Cannot save financial journey expectations");
}
void criminalJourney(Tour &t,const std::string &scenario,bool custom,const fs::path &home,bool restart,
                   const std::string &restoredHash,bool reselected,const ContentSet *nextContent) {
    auto &session=t.session;auto &state=*session.state();const auto &content=*t.shared.content;
    const auto target=*state.criminal->host;
    if(restart) {
        Json expected;std::ifstream(home/"expected.json")>>expected;
        require(restoredHash==expected.at(reselected?"reselected_record_sha256":"record_sha256").get<std::string>(),
                "Criminal restart changed complete saved record");
        verify(state,expected);
        require(!state.connected && !session.remotePrincipal() && session.tasks()->snapshot().empty(),
                "Criminal restart retained transient authority or tasks");
        GameSession continuation;
        auto opening=prepareSession(*t.shared.sessions,content,state.profile,{}, {},nullptr,t.shared.resources->reader());
        continuation.publish(opening,content);continuation.state()->bootComplete=true;
        require(academicContinuation(continuation,content)==expected.at(reselected?"reselected_continuation_hashes":"continuation_hashes"),
                "Criminal restart changed world/RNG/queue at three controlled generation boundaries");
        t.clearOldMail(expected.at("reply_id").get<std::uint32_t>());
        t.views(expected,"restart-criminal-");
        t.criminalRecord(target,expected.at("record").get<std::string>());
        require(t.button("criminal_history")->caption==expected.at("fields").at("Convictions").get<std::string>(),
                "Criminal restored UI lost saved history");
        t.capture("restart-criminal-record");t.click("criminal_close");t.wait(12);t.disconnect();
        const auto saved=state.missions.front();t.assignedBrief(saved,"restart-criminal-catalog");
        require(formatSessionText(content,"en",saved.description).starts_with("Saved catalog"),
                "Catalog-only restart did not change the saved criminal description");
        for(unsigned i=0;i<(reselected?2u:1u);++i) {
            const auto live=t.recurring(custom,reselected?"reselected-criminal-":"restart-criminal-",
                {.type=4,.target=target,.period=reselected?std::optional(900):std::nullopt,
                 .payment=reselected?std::optional(888):std::nullopt});
            require(live.mission.recordChange && ((!custom && !reselected) ||
                live.mission.recordChange->firstFragment==(reselected?"Reselected conviction é":"Lua conviction é")),
                "Restart criminal generation lost the active objective rule");
            if(custom || reselected)
                require(formatSessionText(content,"en",live.mission.details).find(live.mission.recordChange->firstFragment)!=std::string::npos,
                        "Selected criminal brief omitted its raw UTF-8 objective");
            t.accept(live);t.assignedBrief(live.mission,reselected?"reselected-criminal-assigned":"restart-criminal-assigned");
        }
        std::cout<<scenario<<" fresh-process paid fields, catalog, exact projections and "
            <<(reselected?"two reselected":"live")<<" criminal assignments passed"<<std::endl;
        return;
    }
    const auto computerCount=state.companyWorld->computers.size();
    const auto companyCount=state.companyWorld->companies.size();
    t.starter();
    for(unsigned paid=0;state.uplinkRating<5 && paid<24;++paid) {
        t.internal();t.click("menuscreentext 1 4 128.185.0.8");t.wait(12);
        const auto &offers=state.missionBoard->offers;
        const auto end=offers.begin()+std::min<std::size_t>(12,offers.size());
        const auto found=std::find_if(offers.begin(),end,[&](const auto &offer) {
            const auto &m=offer.mission;
            if((m.type!=1 && m.type!=2) || offer.acceptRating>static_cast<int>(state.uplinkRating) || !session.missionOfferVisible(m.id))return false;
            const auto *host=state.findHost(m.target);
            return host && host->files && std::ranges::any_of(host->files->entries(),[&](const auto &f){return f && f->data.title==m.data && f->data.encrypted==0;});
        });
        std::optional<SessionMissionOffer> selected;
        if(found!=end)selected=*found;
        else {t.disconnect();selected=t.recurring(custom,"criminal-earn-",{.type=2,.automatic=true});}
        const auto job=*selected;t.accept(job);t.hack(job.mission.target,true);
        const auto data=job.mission.type==2?t.erase(job.mission.target,job.mission.data,custom):t.copy(job.mission.target,job.mission.data);
        t.disconnect();t.submit(job.mission.id,job.mission.type==2?std::nullopt:std::optional(data));
        if(job.mission.type==1)t.clearLocal(job.mission.data);
        std::cout<<scenario<<" earned work "<<paid+1<<" rank="<<state.uplinkRating<<" score="<<state.mail->uplinkScore<<std::endl;
    }
    require(state.uplinkRating==5 && state.mail->uplinkScore>=35,"Criminal board access was not earned through paid missions");
    t.clearOldMail();
    t.internal();t.click("menuscreentext 2 6 128.185.0.8");t.wait(10);
    for(const auto *title:{"Proxy_Disable","Decypher"}) {
        std::string row;
        for(const auto &item:t.desktop.buttons().drawing())if(item.button->id().starts_with("SWsale ") && item.button->caption.starts_with(title))row=item.button->id();
        require(!row.empty(),"Market lost required criminal tool");const auto balance=state.account.balance;
        t.click(row);t.click("swsales_accept");t.wait(12);
        require(state.account.balance==balance-3000 && std::ranges::any_of(state.gateway.files.entries(),[&](const auto &file){return file && file->data.title==title && file->data.version==1;}),
                "Earned funds did not purchase criminal tool v1");
    }
    t.disconnect();
    t.internal();t.click("menuscreentext 1 4 128.185.0.8");t.wait(12);
    const auto &offers=state.missionBoard->offers;
    const auto end=offers.begin()+std::min<std::size_t>(12,offers.size());
    const auto found=std::find_if(offers.begin(),end,[&](const auto &offer){return offer.mission.type==4 && offer.mission.target==target && session.missionOfferVisible(offer.mission.id);});
    std::optional<SessionMissionOffer> selected;
    if(found!=end)selected=*found;else{t.disconnect();selected=t.recurring(custom,"criminal-first-",{4,target});}
    const auto job=*selected;require(job.mission.recordChange && job.mission.recordChange->field=="Convictions","Criminal job lost native objective");
    t.accept(job);const auto objective=*job.mission.recordChange;
    const auto targetDisplay=state.findHost(target)->display;
    const auto bankBefore=state.findComputer(target)->records;const auto *person=bankBefore.first("Name",objective.record);
    require(person,"Criminal target person is missing");
    const auto firstReply=state.mail->nextMessageId;t.submit(job.mission.id,{},Tour::Submission::Retry);
    require(state.findComputer(target)->records==bankBefore,"Incomplete criminal claim mutated its bank");
    const auto incomplete=std::ranges::find_if(state.messages,[&](const auto &m){return m.id>=firstReply && m.sender==job.mission.contact && m.body.key=="hacker-elite:mail.incomplete.not-changed";});
    require(incomplete!=state.messages.end(),"Criminal retry lost its native reply");
    t.click("hud_message "+std::to_string(incomplete-state.messages.begin()));
    t.until([&]{return t.button("email_body box")->caption.find("You haven't changed the data yet")!=std::string::npos;},"Criminal retry did not reach mail UI");
    t.capture("criminal-retry");t.click("email_close");
    t.criminalRecord(target,objective.record);
    t.click("criminal_newconvictiontext");t.key(SDLK_ESCAPE);t.text(objective.firstFragment);
    t.criminalChange(objective);
    constexpr std::string_view denied="Denied access by Proxy Server";
    require(t.desktop.messages().visible(),"Criminal edit bypassed native Proxy");
    for(unsigned i=0;i<100 && t.desktop.messages().text()!=denied;++i)t.frame(101,denied);
    require(t.desktop.messages().text()==denied && state.findComputer(target)->records==bankBefore &&
        t.button("criminal_newconvictiontext")->caption==objective.firstFragment,"Proxy denial changed criminal bank or input");
    t.click("msgbox_close");t.disableProxy();
    require(session.remotePrincipal(),"Proxy work lost full criminal authority");
    const auto principal=*session.remotePrincipal();const auto tracing=session.security()->progress;
    t.criminalChange(objective);
    require(!t.desktop.messages().visible() && session.remotePrincipal() && *session.remotePrincipal()==principal &&
        session.security()->progress==tracing,"Criminal edit added a success modal or changed authority/trace");
    require(t.button("criminal_newconvictiontext")->caption==(objective.firstFragment=="None"?"None":""),"Criminal Add/Clear input publication differs");
    auto expectedBank=bankBefore;expectedBank.setField(person->id,"Convictions",objective.firstFragment);
    require(state.findComputer(target)->records==expectedBank,"Criminal UI changed credentials, other fields or stable IDs");
    t.capture("criminal-updated");t.click("criminal_close");t.wait(12);t.disconnect();
    const auto balance=state.account.balance,score=state.mail->uplinkScore,neuro=state.mail->neuromancerScore;
    const auto logs=state.account.logs.size(),messages=state.messages.size();const auto oldNeuro=state.neuromancerRating;
    const auto reply=state.mail->nextMessageId;t.submit(job.mission.id);
    const auto reward=custom?794:job.mission.payment;
    const int nextScore=score+int(job.mission.difficulty)+(custom?4:0),nextNeuro=neuro+(custom?37:-5);
    require(nextScore>=35 && nextScore<60,"Criminal paid score escaped the expected Intermediate range");
    constexpr std::array thresholds{-1024,-512,-128,-32,-16,0,32,64,256,1024,2048};
    constexpr std::array names{"Morally bankrupt","Sociopathic","Indiscriminate","Notorious","Untrustworthy","Neutral","Aggressive","Single minded","Activist","Anarchic","Revolutionary"};
    unsigned neuroRank=0;for(unsigned i=0;i<thresholds.size();++i)if(nextNeuro>=thresholds[i])neuroRank=i;
    const auto *neuroName=names[neuroRank];
    const auto &bank=state.findComputer(target)->records;const auto *record=bank.find(person->id);
    Json expected{{"criminal",true},{"type",4},{"id",job.mission.id},{"target",target},{"target_display",targetDisplay},
        {"record",objective.record},{"bank_hash",bankHash(bank)},{"fields",record->fields},{"contact",job.mission.contact},
        {"reward",reward},{"balance",balance+reward},{"score",nextScore},{"rank",5},{"rank_name","Intermediate"},{"computers",computerCount},{"companies",companyCount},
        {"neuro_score",nextNeuro},{"neuro_rank",neuroRank},{"neuro_name",neuroName},{"logs",logs+1},
        {"messages",messages+1+(neuroRank!=oldNeuro)},{"reply_id",reply}};
    verify(state,expected);t.views(expected,"criminal-");
    const auto beforeRecurrence=state.findComputer(target)->records;
    const auto live=t.recurring(custom,"criminal-",{4,target});
    require(live.mission.recordChange && (!custom || live.mission.recordChange->firstFragment=="Lua conviction é"),
            "Live criminal generation lost selected objective policy");
    if(custom)require(formatSessionText(content,"en",live.mission.details).find("Lua conviction é")!=std::string::npos,
                      "Custom criminal brief omitted its raw UTF-8 objective");
    expectResetRecordBank(beforeRecurrence, state.findComputer(target)->records, expected);
    expectMembershipFees(state, expected);
    expected["scheduled_id"]=live.mission.id;expected["scheduled_title"]=live.mission.data;
    expected["scheduled_payment"]=live.mission.payment;expected["scheduled_date"]=live.date;
    expected["messages"]=state.messages.size();expected["loan"]=state.account.loan;verify(state,expected);
    t.accept(live);t.assignedBrief(live.mission,"criminal-recurring-assigned");
    expected["assigned_id"]=live.mission.id;expected["scheduled_fragment"]=live.mission.recordChange->firstFragment;
    expected["messages"]=state.messages.size();expected["loan"]=state.account.loan;
    verify(state,expected);t.desktop.storeState();session.save(*t.shared.sessions,content);
    expected["record_sha256"]=recordHash(state,content);
    require(nextContent,"Criminal journey lacks its reselected continuation provider");
    GameSession changed;
    auto opening=prepareSession(*t.shared.sessions,*nextContent,state.profile,{}, {},nullptr,t.shared.resources->reader());
    changed.publish(opening,*nextContent);changed.state()->bootComplete=true;
    expected["reselected_record_sha256"]=recordHash(*changed.state(),*nextContent);
    require(expected["reselected_record_sha256"]==recordHash(state,*nextContent),
            "Rule reselection changed known saved criminal facts");
    expected["reselected_continuation_hashes"]=academicContinuation(changed,*nextContent);
    expected["continuation_hashes"]=academicContinuation(session,content);
    std::ofstream out(home/"expected.json");out<<expected.dump(2);out.close();require(!out.fail(),"Cannot save criminal expectations");
    std::cout<<scenario<<" generated/Contact/password/Proxy/edit/retry/paid mission passed reward="<<reward<<std::endl;
}
WorldEvent initializedResetEvent(const SessionState &state) {
    const auto &events=state.worldSchedule->events;
    const auto found=std::ranges::find_if(events, Test::matchesScheduledEvent(WorldEventKind::SecurityReset));
    require(found!=events.end(),"Initialized journey lost its reset event");return *found;
}
Json initializedContinuation(GameSession &session,const ContentSet &content) {
    Json hashes=Json::array();
    for (unsigned boundary=0;boundary<3;++boundary) {
        for (const auto &target:{session.state()->initializedWorld->roles.at(InitializedComputerRole::UplinkInternal),session.state()->account.bank}) {
            auto connection=session.prepareConnection({"127.0.0.1","234.773.0.666",target},true,content);
            session.commitConnection(connection);
            const std::size_t proxy[]{0};auto dirty=session.prepareSystemDisable({proxy,false});session.commitSecurity(dirty);
            auto home=session.prepareConnection({"127.0.0.1"},false,content);session.commitConnection(home);
        }
        const auto before=initializedResetEvent(*session.state());
        session.state()->date=before.date+1;
        auto next=session.prepareWorldUpdate();session.commitSecurity(next);
        require(initializedResetEvent(*session.state()).date>before.date,"Initialized continuation did not advance its saved event");
        hashes.push_back(recordHash(*session.state(),content));
    }
    return hashes;
}
void initializedJourney(Tour &t,const fs::path &home,bool custom,bool restart,const std::string &restoredHash,bool reselected) {
    auto &session=t.session;auto &state=*session.state();const auto &content=*t.shared.content;
    const auto address=[&](InitializedComputerRole role)->const std::string & {
        require(state.initializedWorld.has_value(),"Initialized journey has no known phase");
        return state.initializedWorld->roles.at(role);
    };
    const auto internal=address(InitializedComputerRole::UplinkInternal), test=address(InitializedComputerRole::UplinkTest);
    const auto bank=address(InitializedComputerRole::PlayerBank),internic=address(InitializedComputerRole::InterNic);
    const auto bankAt=[&](std::string_view host)->const RecordBank & {return session.state()->findComputer(host)->records;};
    const auto enabled=[&](std::string_view host) {return session.state()->findComputer(host)->security.systems[0].enabled;};
    const auto testPassword=[&] {return session.state()->findComputer(test)->accounts()[0].password;};
    const auto internalRecords=bankAt(internal),customerRecords=bankAt(bank);
    const auto *internalIdentity=&bankAt(internal),*customerIdentity=&bankAt(bank);
    if (restart) {
        Json expected;std::ifstream(home/"expected.json")>>expected;
        require(restoredHash==expected.at("record_sha256").get<std::string>() &&
                    bankHash(bankAt(internal))==expected.at("internal_bank").get<std::string>() &&
                    bankHash(bankAt(bank))==expected.at("customer_bank").get<std::string>() &&
                    testPassword()==expected.at("test_password").get<std::string>() &&
                    initializedResetEvent(state).date==expected.at("deadline"),
                "Fresh process changed initialized canonical records/RNG/roles/schedule");
        require(!state.connected && !session.remotePrincipal() && session.tasks()->snapshot().empty(),
                "Initialized restart retained transient connection, access or tools");
        if(!reselected) {
            GameSession projection;
            auto opening=prepareSession(*t.shared.sessions,content,state.profile,{}, {},nullptr,t.shared.resources->reader());
            projection.publish(opening,content);
            require(initializedContinuation(projection,content)==expected.at("continuation_hashes"),
                    "Initialized fresh-process continuation changed complete records/RNG/event order");
        }
    }
    // A long actual map route allows native work to finish before the trace.
    const auto connect=[&](const std::string &target) {
        require(!state.connected,"Initialized tool connection requires home");
        t.click("worldmap_smallmap");t.wait(10);
        unsigned relays=0;
        for (const auto &host:state.hosts) {
            if (host.address=="127.0.0.1" || host.address==target || !host.listed) continue;
            const auto id="worldmap "+host.address;
            if (!t.desktop.buttons().get(id)) continue;
            // Button activation names the exact generated relay despite icon overlap.
            t.desktop.buttons().activate(id);t.desktop.update(++t.now);t.desktop.takeSoundCommands();
            if (++relays==40) break;
        }
        require(relays==40,"Initialized journey lacks enough real map relays");
        t.desktop.buttons().activate("worldmap "+target);t.desktop.update(++t.now);t.desktop.takeSoundCommands();
        t.click("worldmap_connect");
        t.until([&]{return state.connected && !t.desktop.buttons().get("dialler.number");},"Initialized map connection did not finish");
        require(state.route.back()==target && state.route.size()==42,"Initialized map route lost its actual relays/target");t.wait(12);
    };
    const auto proxy=[&] {
        const auto task=t.launch("Proxy_Disable",3);const auto suffix=" "+std::to_string(task.instance);
        t.click("proxydisable_title"+suffix);
        t.until([&]{return session.securityDisable(task) && session.securityDisable(task)->phase==SecurityDisablePhase::Success;},
                "Initialized Proxy window did not complete native work");
        t.until([&]{return t.button("proxydisable_progress"+suffix)->caption=="Success";},"Initialized Proxy terminal caption did not reveal");
        t.capture("initialized-proxy");t.click("proxydisable_close"+suffix);t.wait(3);
        require(!session.securityDisable(task),"Initialized Proxy Close retained its task");
    };
    const auto exposed=[&] {
        t.until([&]{return session.security() && session.security()->progress.cursor>=static_cast<std::int32_t>(state.route.size()/2+1);},
                "Initialized exposed-route fixture never reached its midpoint");
    };
    const auto bankWork=[&](bool expose) {
        connect(bank);
        require(t.button("menuscreen_maintitle")->caption==(custom?"Lua Uplink":"Uplink") &&
                    t.desktop.buttons().get("menuscreentext 2 2 "+bank) && !session.remotePrincipal() &&
                    !t.desktop.buttons().get("bank_option0"),"Public bank entry lost Lua title or fabricated owned-account access");
        proxy();
        require(!enabled(bank) && state.findComputer(bank)->security.systems[1].enabled &&
                    session.security()->progress.tracing && !session.remotePrincipal(),
                "Bank Proxy did not disable its canonical Proxy while retaining Monitor/trace and Guest access");
        t.click("menuscreentext 2 2 "+bank);
        require(t.desktop.buttons().get("useridscreen_name") && !session.remotePrincipal(),
                "Bank flag publication retired public menu callbacks or fabricated account access");
        t.capture("initialized-bank-proxy");
        if(expose)exposed();
        t.disconnect();
        require(enabled(bank)==(expose && !custom),"Bank disconnect ignored exposure or selected reset policy");
    };
    const auto internicWork=[&] {
        connect(internic);t.key(SDLK_RETURN);t.wait(12);
        require(t.desktop.buttons().get("menuscreentext 0 2 "+internic) &&
                    state.findComputer(internic)->security.systems.empty() && !session.remotePrincipal(),
                "InterNIC entry lost public menu or invented account/security facts");
        proxy();
        require(!session.security()->progress.tracing && !session.remotePrincipal(),"Zero-system InterNIC Proxy fabricated a trace or grant");
        t.capture("initialized-internic-proxy");t.disconnect();
    };
    const auto member=[&] {
        connect(internal);t.click("useridscreen_code 0");t.wait(40);t.click("useridscreen_proceed");t.wait(12);
        require(session.remotePrincipal() && session.remotePrincipal()->security==5 &&
                    session.permitsRemote(RemoteOperation::ListMissions),"Initialized member UI lost canonical TYPE-0 permissions");
    };
    const auto testLogin=[&](bool expectStale) {
        t.connect(test,Tour::Route::Bounced);t.click("messagescreen_click 1 "+test);t.wait(3);
        const auto expected=testPassword();
        if (t.desktop.buttons().get("useridscreen_code 0")) {
            t.click("useridscreen_code 0");t.wait(40);t.click("useridscreen_proceed");t.wait(12);
            require(bool(session.remotePrincipal())!=expectStale,"Saved initialized credential did not retain its selected validity");
        }
        if (!session.remotePrincipal()) {
            const auto task=t.launch("Password_Breaker",4);t.click("useridscreen_image");
            t.until([&]{return t.button("useridscreen_code")->caption==expected;},"Initialized credential tool lost the canonical password");
            require(!session.remotePrincipal(),"Initialized password discovery granted login");
            if (session.passwordBreaker(task))t.click("passwordbreaker_close "+std::to_string(task.instance));
            t.click("useridscreen_proceed");t.wait(12);
        }
        require(session.remotePrincipal() && session.remotePrincipal()->security==1 &&
                    session.permitsRemote(RemoteOperation::ListFiles),"Initialized test UI lost canonical credential/permission");
    };
    if(reselected) {
        require(!enabled(bank) && !enabled(internal),"Reselected journey lost saved disabled systems");
        const auto &bankComputer = *state.findComputer(bank);
        const SecurityResetComputer bankFacts{bank, bankComputer.name, "player-bank", bankComputer.security.type,
            bankComputer.running, true, bankComputer.security.systems, {}};
        SecurityResetRule reset(content);
        const auto resetOnly = reset.sweep(std::span(&bankFacts, 1), state.randomSeed);
        require(resetOnly.randomSeed == state.randomSeed, "Reselected bank reset consumed randomness");
        const auto oldPassword=testPassword();
        for(unsigned boundary=0;boundary<2;++boundary) {
            const auto before=initializedResetEvent(state);
            state.date=before.date+1;t.frame(1001);
            require(enabled(bank) && !enabled(internal), "Reselected rule did not reset only the bank Proxy");
            require(testPassword() == oldPassword, "Reselected rule changed the Test Machine password");
            require(initializedResetEvent(state).date == before.date + 7200,
                    "Reselected rule retained the old cadence");
            bankWork(false);internicWork();
        }
        require(bankAt(internal)==internalRecords && bankAt(bank)==customerRecords &&
                    &bankAt(internal)==internalIdentity && &bankAt(bank)==customerIdentity,
                "Reselected rule replaced canonical banks/credentials");
        std::cout<<"Changed live bank reset, two recurring UI continuations and unchanged initialization passed\n";return;
    }
    proxy();require(!state.connected && !session.security(),"Local initialized Proxy created a remote connection");
    if (!restart) {
        const auto *memberRecord = bankAt(internal).first("Name", state.profile.registration.name);
        require(memberRecord && memberRecord->field("Created"), "Opening omitted the initialized member's Created field");
        require(address(InitializedComputerRole::Gateway) == "127.0.0.1" &&
                    state.findComputer(internal)->name == (custom ? "Lua Internal" : "Uplink Internal Services System"),
                "Opening ignored selected initialized metadata");
        t.connect(address(InitializedComputerRole::UplinkPublic));proxy();t.disconnect();
        testLogin(false);proxy();t.disconnect();
        member();proxy();
        exposed();
        t.disconnect();
        require(enabled(internal)==!custom,"Initialized exposed disconnect ignored the selected reset policy");
        internicWork();bankWork(true);
        t.click("hud_finance");t.wait(12);t.click("finance_account 0");
        t.until([&]{return state.connected && !t.desktop.buttons().get("dialler.number");},"Initialized Finance bank dial did not finish");
        require(state.route.back()==bank && t.desktop.buttons().get("bank_maintitle"),"Initialized bank identity lost Finance routing");
        const auto bankTask=t.launch("Proxy_Disable",3);const auto suffix=" "+std::to_string(bankTask.instance);
        t.click("proxydisable_title"+suffix);t.wait(3);
        require(session.securityDisable(bankTask) && session.securityDisable(bankTask)->required==100 && enabled(bank)==!custom,
                "Bank Go did not observe two canonical systems before cancellation");
        t.click("proxydisable_close"+suffix);t.click("hud_finance");t.disconnect();
    }
    for (unsigned boundary=0;boundary<(restart?1u:2u);++boundary) {
        const auto before=initializedResetEvent(state);const auto old=testPassword();
        state.date=before.date+1;t.frame(1001);
        require(enabled(internal) && enabled(bank)==!custom && (testPassword()!=old)==custom &&
                    initializedResetEvent(state).date==before.date+(custom?14400:28800),
                "Initialized periodic reset lost role flags, credential policy or cadence");
        testLogin(custom);t.capture("initialized-periodic-login");t.disconnect();
        member();proxy();t.disconnect();
        require(!enabled(internal),"Unexposed initialized disconnect reset disabled Proxy");
        bankWork(false);internicWork();
    }
    require(bankAt(internal)==internalRecords && bankAt(bank)==customerRecords &&
                &bankAt(internal)==internalIdentity && &bankAt(bank)==customerIdentity,
            "Initialized work/reset replaced fixed-service bank identities or credentials");
    if (restart) {std::cout<<"Initialized fresh-process UI and three exact recurring continuations passed\n";return;}
    t.desktop.storeState();session.save(*t.shared.sessions,content);
    Json expected{{"record_sha256",recordHash(state,content)},{"internal_bank",bankHash(bankAt(internal))},
        {"customer_bank",bankHash(bankAt(bank))},{"test_password",testPassword()},{"deadline",initializedResetEvent(state).date}};
    expected["continuation_hashes"]=initializedContinuation(session,content);
    std::ofstream(home/"expected.json")<<expected.dump(2);
    std::cout<<(custom?"custom":"default")<<" initialized local/public/test/Internal/bank/InterNIC work, exposure and repeated reset passed\n";
}
std::string resetTarget(const SessionState &state) {
    const auto target=std::ranges::find_if(state.companyWorld->computers,[](const auto &c){
        return c.security.type==2&&std::ranges::any_of(c.security.systems,[](const auto &s){return s.type==1;});
    });
    require(target!=state.companyWorld->computers.end(),"Reset journey has no canonical internal host");
    return target->address;
}
void resetJourney(Tour &t,const fs::path &home,bool custom,bool restart,const std::string &restoredHash) {
    auto &session=t.session;auto &state=*session.state();const auto &content=*t.shared.content;
    const auto address=resetTarget(state);
    const auto password=[&]{return session.state()->findComputer(address)->accounts()[0].password;};
    const auto event=[&] {
        const auto &events=session.state()->worldSchedule->events;
        const auto found=std::ranges::find_if(events, Test::matchesScheduledEvent(WorldEventKind::SecurityReset));
        require(found!=events.end(),"Reset journey lost its saved event");return *found;
    };
    if(restart) {
        Json expected;std::ifstream(home/"expected.json")>>expected;
        require(restoredHash==expected.at("record_sha256").get<std::string>()&&password()==expected.at("password").get<std::string>()&&
                    event().date==expected.at("deadline"),"Fresh process changed reset fields/RNG/phase");
    } else {t.starter();t.hack(address,true);}
    const auto dirty=[&] {
        const auto &systems=session.securityComputer()->systems;
        const auto found=std::ranges::find(systems,1,&SecuritySystemState::type);
        require(found!=systems.end(),"Reset journey target has no Proxy");
        const std::array<std::size_t,1> indices{std::size_t(found-systems.begin())};
        auto change=session.prepareSystemDisable({indices,false});session.commitSecurity(change);
    };
    const unsigned count=restart?1:2;
    for(unsigned boundary=0;boundary<count;++boundary) {
        if(state.connected) {dirty();t.disconnect();}
        const auto old=password();const auto before=event();
        state.date=before.date+1;t.frame(1001);
        const auto next=password();
        require(next!=old&&event().date==before.date+(custom?14400:28800),"Periodic rule did not change the credential/cadence");
        t.connect(address,Tour::Route::Bounced);t.click("useridscreen_code 0");t.wait(12);
        require(t.button("useridscreen_code")->caption==old,"Saved stale code was discarded instead of retained");
        t.click("useridscreen_proceed");t.wait(12);
        require(!session.remotePrincipal()&&t.desktop.buttons().get("useridscreen_image"),"Stale periodic credential still logged in");
        const auto task=t.launch("Password_Breaker",4);t.click("useridscreen_image");
        t.until([&]{return t.button("useridscreen_code")->caption==next;},"Password UI did not reveal the periodic credential");
        if(session.passwordBreaker(task))t.click("passwordbreaker_close "+std::to_string(task.instance));
        t.click("useridscreen_proceed");t.wait(12);
        require(session.remotePrincipal()&&session.permitsRemote(RemoteOperation::ListFiles),"Periodic credential failed through the existing login UI");
        if(restart) {t.disconnect();return;}
    }
    dirty();t.disconnect();t.desktop.storeState();session.save(*t.shared.sessions,content);
    Json expected{{"record_sha256",recordHash(state,content)},{"password",password()},{"deadline",event().date}};
    std::ofstream(home/"expected.json")<<expected.dump(2);
    std::cout<<(custom?"custom":"default")<<" repeated reset/stale-code/crack/login UI and saved phase passed\n";
}
Json theftState(const SessionState &state, const ContentSet &content) {
    const auto bytes=encodeSessionRecord(state,content);
    return Json::parse(bytes.begin()+8,bytes.end()-4).at("state");
}
void enterMissionLanFiles(Tour &t, const std::string &address) {
    auto &game = t.session;
    const auto network = [&]() -> const LanTopology & { return *game.state()->findComputer(address)->lanTopology; };
    const auto router = network().entry().id;
    const auto &edges = network().links;
    require(edges.size() == 6 && edges[4].from == router, "Wrong generated LAN route for the paid fixture");
    const auto hub = edges[4].to, terminal = edges.back().from, server = edges.back().to;
    require(network().find(terminal)->kind == LanNodeKind::Terminal &&
                network().find(server)->kind == LanNodeKind::MainServer,
            "Wrong generated LAN endpoints for the paid fixture");

    require(game.currentLanNode() && game.currentLanNode()->id == router &&
                !game.permitsRemote(RemoteOperation::ListFiles),
            "The mission source did not open at its LAN router");
    const auto finish = [&](TaskHandle task) {
        t.until([&] { return game.lanDiscovery(task) && game.lanDiscovery(task)->phase == LanDiscoveryPhase::Finished; },
                "Mission LAN discovery did not finish", 80);
    };
    const auto scan = t.launch("LAN_Scan", 6);
    const auto scanId = " " + std::to_string(scan.instance);
    t.click("lanscan_title" + scanId);
    finish(scan);
    require(network().find(server)->visibility == 2 && network().links.back().visibility == 0,
            "Scan did not discover the server independently of its links");
    t.click("lanscan_close" + scanId);
    const auto probe = t.launch("LAN_Probe", 6);
    const auto probeId = " " + std::to_string(probe.instance);
    t.click("hud_lanview");
    const auto node = [](unsigned id) { return "lansystem " + std::to_string(id); };
    for (const auto id : {router, hub, terminal}) {
        t.click("lanprobe_border" + probeId);
        t.click(node(id));
        require(game.lanDiscovery(probe) && game.lanDiscovery(probe)->phase == LanDiscoveryPhase::Targeted,
                "Mission LAN probe did not take the next target");
        finish(probe);
        t.frame();
    }
    t.click("lanprobe_close" + probeId);
    t.click("lan_cancel");
    for (const auto id : {hub, terminal, server}) {
        t.click(node(id));
        require(game.lanPath().back() == id, "Could not stage a discovered mission LAN hop");
    }
    t.click("lan_connect");
    require(game.atLanMainServer() && !game.permitsRemote(RemoteOperation::ListFiles),
            "The LAN path bypassed the main-server access check");
    t.click("lan_main_server_ok");
    t.wait(12);
    t.click("highsecurity_proceed");
    require(!game.remotePrincipal(), "The LAN parent granted access before the password");
    t.click("highsecurity_systemtitle 0");
    t.wait(12);
    const auto breaker = t.launch("Password_Breaker", 4);
    t.click("passwordscreen_password");
    require(game.passwordBreaker(breaker) && game.passwordBreaker(breaker)->targeted,
            "Mission Password Breaker did not bind the LAN server's password");
    t.until([&] { return bool(t.desktop.buttons().get("highsecurity_proceed")); },
            "The LAN password task did not return to its parent");
    if (game.passwordBreaker(breaker)) t.click("passwordbreaker_close " + std::to_string(breaker.instance));
    require(!game.remotePrincipal(), "The LAN password child bypassed the parent");
    t.click("highsecurity_proceed");
    t.wait(12);
    require(game.permitsRemote(RemoteOperation::ListFiles) && game.state()->highSecurityHacks == 1,
            "Main-server authentication did not grant file access");
    t.click("menuscreentext 0 4 " + address);
    t.wait(12);
    t.capture("lan-files");
}

void disableMissionSystem(Tour &t, const char *tool, std::string_view component) {
    const auto task = t.launch(tool, 3);
    const auto id = " " + std::to_string(task.instance);
    t.click(std::string(component) + "_title" + id);
    t.until([&] {
        const auto *work = t.session.securityDisable(task);
        return work && work->phase == SecurityDisablePhase::Success;
    }, "Mission security work did not finish");
    t.click(std::string(component) + "_close" + id);
}

void allFileJourney(const fs::path &root,const fs::path &data,const fs::path &base,const fs::path &font,
                     const std::string &scenario,std::string_view mode) {
    require(mode=="probe"||mode=="journey"||mode=="restart","Unknown ALL journey mode");
    check(SDL_Init(SDL_INIT_VIDEO));struct Quit {~Quit(){SDL_Quit();}} quit;
    Json test;std::ifstream(root/(scenario+".json"))>>test;
    const bool deletion=scenario.starts_with("all-deletion-");
    const bool custom=scenario.ends_with("custom"),restart=mode=="restart",birth=test.at("birth").get<bool>(),protectedSource=test.value("protected",false);
    const bool mainframe=test.value("mainframe",false);
    const bool lan=test.value("lan",false);
    const bool stagedSource = mainframe || lan;
    const auto home=root/(scenario+"-profiles");fs::create_directories(home);
    std::vector<std::string> args{"test","--login","macos",utf8(root),utf8(data),utf8(base),"--profiles",utf8(home),
        "--fallback",utf8(font),"--pack",utf8(root/"theft-parent")};
    if(custom)args.insert(args.end(),{"--pack",utf8(root/"theft-custom")});
    std::vector<char*> argv;for(auto &arg:args)argv.push_back(arg.data());
    auto shared=loadCatalogLogin(int(argv.size()),argv.data(),1);
    const CompanyWorldSource source{[]{return Image{594,315,std::vector<std::uint8_t>(594*315*4,255)};},
        [&](std::string_view key){return shared->resources->read(key);}};
    OnboardingProfile profile;GameSession session;
    if(restart) {
        require(shared->onboarding->load("Agent",profile).succeeded(),"Missing ALL journey profile");
        auto opening=prepareSession(*shared->sessions,*shared->content,profile,{}, {},&source,shared->resources->reader());
        session.publish(opening,*shared->content);
    } else {
        profile={{"Agent","all-journey-private-key"},{3,true},OnboardingProfile::Stage::GatewaySelected,captureOnboardingIdentity(*shared->content)};
        require(shared->onboarding->create(profile).succeeded()&&shared->onboarding->complete(profile).succeeded(),"Cannot prepare ALL profile");
        profile.stage=OnboardingProfile::Stage::GatewayConnected;
        auto opening=prepareSession(*shared->sessions,*shared->content,profile,[&](ScriptCancellation){
            auto state=Test::missionGenerationWorld(*shared->content,profile);state.generation=0;state.population.emplace();
            state=prepareInitializedComputers(*shared->content,state,source.read,true);
            // Put the two ordinary targets on opposite sides of the name index root.
            std::ranges::find(state.companyWorld->computers, Test::companyInternal, &SessionComputer::address)->name =
                "Fixture Workstation";
            state.financial=SessionFinancialWorld{{{state.account.bank,FinancialBank::restore(
                {{std::int32_t(state.account.number),CurrentFinancialAccount{}}},{})}}, {}};
            state.gateway.definitionValue=0;
            for(unsigned i=0;i<80;++i) {
                const auto address="1.2.3."+std::to_string(100+i);
                auto host=*state.findHost(Test::companyPublic);host.address=address;host.location={int(10+i*5),200};host.targetable=false;
                auto computer=*state.findComputer(Test::companyPublic);computer.address=address;computer.name="Relay "+std::to_string(i);
                state.hosts.push_back(std::move(host));state.companyWorld->computers.push_back(std::move(computer));
                state.links.push_back(address);
            }
            for(auto &company:state.companyWorld->companies) {
                company.administrator="Unlisted";company.managingDirector="Unlisted";
                if(protectedSource)company.size=12;
            }
            if(birth)for(auto &host:state.hosts)host.targetable=false;
            if (mainframe) {
                for (auto &host : state.hosts) host.targetable = false;
                auto relay = std::ranges::find(state.hosts, "10.20.30.42", &SessionHost::address);
                relay->location = {280, 120};
                relay->display = 2;
                state.links.push_back(relay->address);
                auto created = prepareCentralMainframe(*shared->content, state, "Another Company", source);
                state = std::move(created.state);
                auto target = std::ranges::find(state.companyWorld->computers, created.address, &SessionComputer::address);
                // Seed the satisfied voice challenge and exercise the password child and final grant.
                std::ranges::find(*target->highSecurity, SecurityChallengeKind::Voice, &SessionSecurityChallenge::kind)->security = 1;
                state.highSecurityHacks = 0;
                if (!deletion) state.gateway.memory = 128;
            }
            if (lan) {
                for (auto &host : state.hosts) host.targetable = false;
                state.randomSeed = 146;
                auto created = prepareLanComputer(*shared->content, state, "Another Company", source);
                state = std::move(created.state);
                auto &target = *std::ranges::find(state.companyWorld->computers, created.address, &SessionComputer::address);
                require(target.highSecurity.has_value(), "Generated mission LAN has no main-server challenge");
                auto &challenges = *target.highSecurity;
                // The dedicated access journey exercises voice playback.
                std::ranges::find(challenges, SecurityChallengeKind::Voice, &SessionSecurityChallenge::kind)->security = 1;
                state.highSecurityHacks = 0;
                state.gateway.memory = 128;
                state.gateway.cpus = {200, 200, 200, 200};
                state.gateway.upgrades.push_back("HUD_LANView");
            }
            FileBank workspace(state.gateway.memory);
            for(const auto &file:state.gateway.files.entries())if(file&&file->data.title!="Tutorial")
                require(workspace.insert(file->data).has_value(),"Cannot place ALL fixture software");
            require(workspace.insert({"Password_Breaker",2,2,0,0,1,4}).has_value()&&
                workspace.insert({"Decrypter",2,5,0,0,7,4}).has_value(),"Cannot install ALL fixture tools");
            if(protectedSource || mainframe)require(workspace.insert({"Firewall_Disable",2,1,0,0,1,3}).has_value(),
                "Cannot install ALL Firewall tool");
            if (stagedSource && deletion)
                require(workspace.insert({"Proxy_Disable", 2, lan ? 3 : 1, 0, 0, lan ? 5.0f : 1.0f, 3}).has_value(),
                        "Cannot install mission Proxy tool");
            if (lan) require(workspace.insert({"LAN_Scan", 2, 2, 0, 0, 3, 6}).has_value() &&
                                 workspace.insert({"LAN_Probe", 2, 3, 0, 0, 3, 6}).has_value(),
                             "Cannot install mission LAN tools");
            state.gateway.files=std::move(workspace);
            state.uplinkRating = state.creditRating = lan ? 7 : 6;
            state.mail->uplinkScore = lan ? 90 : 60;
            state.missions.clear();
            return state;
        },{},&source,shared->resources->reader());session.publish(opening,*shared->content);
        auto &state=*session.state();state.bootComplete=true;state.speed=1;
        state.worldSchedule.emplace();state.worldSchedule->missionDueEnabled=false;
        state.worldSchedule->insertPack(state.date+3600, Test::basePackEvent("mission-generation"));
        for(const auto kind:{WorldEventKind::LoanInterest,WorldEventKind::OfferExpiry,WorldEventKind::SecurityReset,
                             WorldEventKind::NpcMissionDispatch,WorldEventKind::RecentHackCheck})
            state.worldSchedule->insertPack(state.date+(deletion&&kind==WorldEventKind::SecurityReset?28800:1000000), Test::basePackEvent(worldEventKindName(kind)));
        state.loanInterestNext=state.date+1000000;state.worldNextUpdate=state.date;
        if(mode=="probe") {std::ofstream(root/(scenario+"-before.json"))<<theftState(state,*shared->content);return;}
    }
    const auto checkpoint=root/(scenario+"-checkpoint.json");
    Json expected;
    if(restart) {std::ifstream(checkpoint)>>expected;require(theftState(*session.state(),*shared->content)==expected.at("state"),"ALL opening changed captured delivery or RNG");}
    std::unique_ptr<SDL_Window,decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("Paid ALL files",1024,768,0),SDL_DestroyWindow);
    check(bool(window));std::unique_ptr<SDL_Renderer,decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(),nullptr),SDL_DestroyRenderer);check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(),1024,768,SDL_LOGICAL_PRESENTATION_LETTERBOX));
    const auto capture=std::getenv("HE_MISSION_CAPTURE");
    Tour t{*renderer,*shared,session,capture?fs::path(capture)/scenario:fs::path{},false};
    auto &state=*session.state();
    SessionMission mission;
    if(!restart) {
        t.clockRuns=true;
        const auto computerCount=state.companyWorld->computers.size();
        t.internal();t.click("menuscreentext 1 4 128.185.0.8");t.wait(10);
        // The vector starts at the scheduled offer, after connection and login work.
        state.randomSeed = test.at("seed").get<std::uint32_t>();
        state.speed=4;t.until([&]{return !state.missionBoard->offers.empty();},"First ALL event produced no offer",20);state.speed=1;
        const auto job=state.missionBoard->offers.front();mission=job.mission;
        const auto targetAddress = test.at("target").get<std::string>();
        require(mission.target == targetAddress,
                "ALL generation chose " + mission.target + " instead of " + targetAddress);
        require((deletion?mission.type==2&&mission.allDeletionCategory.has_value()&&!mission.allFileTheft:mission.allFileTheft.has_value())&&mission.difficulty<=(lan?7:6)&&mission.data=="ALL"&&
            (custom?mission.payment==777:mission.payment==test.at("payment")),"ALL recurrence lost default/custom terms for " +
                mission.target + " (kind " + std::to_string(mission.type) + ", difficulty " + std::to_string(mission.difficulty) +
                ", payment " + std::to_string(mission.payment) + ")");
        require(state.companyWorld->computers.size()==computerCount+(birth?1:0)+(deletion?0:1),"ALL source/delivery birth count differs");
        require(state.randomSeed==test.at("rng").get<std::uint32_t>(),"ALL generation RNG differs from the independent model");
        t.capture("generated-board");t.accept(job);t.assignedBrief(mission,"all-brief");
        t.submit(mission.id,{},Tour::Submission::Retry);
        require(state.news->empty(),"Premature claim published completion news");
        if (lan) {
            require(state.findComputer(mission.target)->security.type == 0x40 && mission.difficulty == 7 &&
                        job.publicDetails.key.ends_with(".lan"),
                    "The generated job lost the LAN target, brief or difficulty bonus");
            t.clockRuns = false;
            t.connect(mission.target, Tour::Route::Long);
            if (deletion) disableMissionSystem(t, "Proxy_Disable", "proxydisable");
            enterMissionLanFiles(t, mission.target);
        }
        if (mainframe) {
            require(state.findComputer(mission.target)->security.type == 4 && mission.difficulty == 6,
                    "The generated ALL job lost the mainframe target or difficulty bonus");
            t.clockRuns = false;
            t.click("worldmap_smallmap"); t.wait(12);
            if (state.route.size() > 1) t.click("worldmap_cancel");
            t.click("worldmap 10.20.30.42");
            t.click("worldmap " + mission.target); t.click("worldmap_connect");
            t.until([&] { return bool(t.desktop.buttons().get("highsecurity_proceed")); },
                    "Private mainframe did not open through its company relay");
            const auto &challenges = *state.findComputer(mission.target)->highSecurity;
            const auto passwordRow = std::ranges::find(challenges, SecurityChallengeKind::Password,
                                                       &SessionSecurityChallenge::kind) - challenges.begin();
            t.click("highsecurity_systemtitle " + std::to_string(passwordRow)); t.wait(12);
            const auto breaker = t.launch("Password_Breaker", 4); t.click("useridscreen_image");
            const auto password = state.findComputer(mission.target)->accounts().front().password;
            t.until([&] { return t.button("useridscreen_code")->caption == password; },
                    "Mainframe Password Breaker did not reach its captured account");
            if (session.passwordBreaker(breaker)) t.click("passwordbreaker_close " + std::to_string(breaker.instance));
            t.click("useridscreen_proceed"); t.wait(12);
            require(!session.remotePrincipal(), "Mainframe password child bypassed the parent");
            t.click("highsecurity_proceed"); t.wait(12);
            require(session.permitsRemote(RemoteOperation::ListFiles) && state.highSecurityHacks == 1,
                    "Mainframe administration did not grant File Server access");
            if (deletion) disableMissionSystem(t, "Proxy_Disable", "proxydisable");
            disableMissionSystem(t, "Firewall_Disable", "firewalldisable");
            t.click("menuscreentext 0 4 " + mission.target); t.wait(12);
            t.capture("mainframe-files");
        }
        if (deletion) {
            require(mission.codes.empty() && mission.links == std::vector<std::string>{mission.target},
                    "ALL deletion fabricated delivery authority");
            if (!stagedSource) t.hack(mission.target, true, Tour::Route::Long);
            std::vector<std::string> titles;
            for(const auto &file:state.findHost(mission.target)->files->entries())if(file)titles.push_back(file->data.title);
            require(!titles.empty(),"ALL deletion has no real source files");
            if (lan) {
                const auto deleter = t.launch("File_Deleter", 1);
                // The tool opens below its last target row.
                for (const auto &title : titles | std::views::reverse) {
                    t.eraseWith(deleter, mission.target, title, false);
                    t.until([&] {
                        const auto *work = session.fileDeleter(deleter);
                        return work && work->phase == FileDeleterPhase::Target && session.tasks()->selected() == deleter;
                    }, "File Deleter did not return to target selection", 10);
                }
                t.closeDeleter(deleter);
            } else {
                for (const auto &title : titles) t.erase(mission.target, title, false);
            }
            t.disconnect();
            if (stagedSource) t.clockRuns = true;
            require(state.findHost(mission.target)->files->formatted()&&state.news->empty(),
                "Deleting the final file did not retain pending destruction news");
            t.submit(mission.id,{},Tour::Submission::Retry);
        } else {
            const auto &objective=*mission.allFileTheft;
            const auto owner=state.findComputer(mission.target)->company;
            const auto suffix=objective.category=="SCIENTIFIC"?"rsrch":objective.category=="CORPORATE"?"corp":objective.category=="CUSTOMER"?"custmr":"softw";
            const auto prefix=owner.substr(0,4)+"-"+suffix+" ";
            std::vector<std::string> titles;
            for(const auto &file:state.findHost(mission.target)->files->entries())if(file&&file->data.title.starts_with(prefix))titles.push_back(file->data.title);
            require(titles.size()==std::size_t(objective.fileCount),"Generated ALL data is missing");
            std::vector<FileData> downloaded;
            if (stagedSource) {
                const auto &systems = state.findComputer(mission.target)->security.systems;
                const auto proxy = std::ranges::find(systems, 1, &SecuritySystemState::type);
                require(proxy != systems.end() && proxy->enabled && !proxy->bypassed,
                        "Batch theft changed the source Proxy");
                const auto original = *state.findHost(mission.target)->files;
                for (const auto &title : titles) downloaded.push_back(t.copy(mission.target, title));
                require(*state.findHost(mission.target)->files == original, "Download changed the source bank");
                t.disconnect();
            }
            bool firstSourceVisit=true;
            for (std::size_t i = 0; i < titles.size(); ++i) {
                const auto &title = titles[i];
                if (!stagedSource) t.hack(mission.target,true,Tour::Route::Long);
                if(protectedSource) {
                    const auto &systems=state.findComputer(mission.target)->security.systems;
                    const auto firewall=std::ranges::find(systems,2,&SecuritySystemState::type);
                    const auto proxy=std::ranges::find(systems,1,&SecuritySystemState::type);
                    require(firewall!=systems.end() && proxy!=systems.end() && proxy->enabled && !proxy->bypassed,
                        "Protected source lost its native Firewall/Proxy systems");
                    require(!firewall->bypassed && firewall->enabled==firstSourceVisit,
                        "First source visit was unprotected or reconnect lost the disabled Firewall");
                    if(firstSourceVisit) {
                        const auto before=*state.findHost(mission.target)->files;
                        const auto copier=t.launch("File_Copier",1);t.click(t.fileRow(title));
                        require(t.desktop.messages().visible() && session.tasks()->selected()==copier &&
                            session.fileCopier(copier)->phase==FileCopierPhase::Source &&
                            *state.findHost(mission.target)->files==before,
                            "Running Firewall did not reject the file target before task/source mutation");
                        for(unsigned i=0;i<100 && t.desktop.messages().text()!="Denied access by Firewall";++i)
                            t.frame(101,"Denied access by Firewall");
                        require(t.desktop.messages().text()=="Denied access by Firewall","Firewall refusal did not reveal");
                        t.capture("firewall-denied");t.click("msgbox_close");
                        t.click("filecopier_close "+std::to_string(copier.instance));
                        const auto tool=t.launch("Firewall_Disable",3);const auto suffix=" "+std::to_string(tool.instance);
                        t.click("firewalldisable_title"+suffix);
                        require(session.securityDisable(tool)->required==std::int32_t(systems.size())*40,
                            "Firewall tool did not observe all native systems");
                        t.until([&]{return session.securityDisable(tool) && session.securityDisable(tool)->phase==SecurityDisablePhase::Success;},
                            "Protected-source Firewall work did not finish");
                        t.until([&]{return t.button("firewalldisable_progress"+suffix)->caption=="Success";},"Firewall result did not reveal");
                        require(!firewall->enabled && !firewall->bypassed && proxy->enabled && !proxy->bypassed &&
                            session.security() && session.security()->progress.tracing,
                            "Firewall tool changed unrelated Proxy flags, fabricated a bypass or lost live tracing");
                        t.capture("firewall-disabled");t.click("firewalldisable_close"+suffix);
                        require(!session.securityDisable(tool),"Firewall Close retained its task");
                    }
                    firstSourceVisit=false;
                }
                auto data = stagedSource ? downloaded[i] : t.copy(mission.target, title);
                if (!stagedSource) t.disconnect();
                if(data.encrypted)data=t.decrypt(data,false,7);
                t.connect(objective.delivery);t.click("useridscreen_code 0");t.wait(40);t.click("useridscreen_proceed");t.wait(12);
                require(session.permitsRemote(RemoteOperation::ListFiles),"Granted ALL delivery code did not authorize files");
                t.upload(data,objective.delivery);t.capture("delivered-files");t.disconnect();t.clearLocal(title);
            }
        }
        t.clockRuns=false;state.speed=1;session.save(*shared->sessions,*shared->content);
        expected={{"state",theftState(state,*shared->content)},{"mission",mission.id},{"payment",mission.payment},
            {"contact",mission.contact},{"balance",state.account.balance},{"score",state.mail->uplinkScore},
            {"neuro",state.mail->neuromancerScore},{"password",state.findComputer(mission.target)->accounts().front().password}};
        std::ofstream(checkpoint)<<expected.dump();
    } else {
        const auto found=std::ranges::find(state.missions,expected.at("mission").get<std::uint32_t>(),&SessionMission::id);
        require(found!=state.missions.end()&&(deletion?found->allDeletionCategory.has_value():found->allFileTheft.has_value()),"ALL checkpoint lost its assignment");mission=*found;
    }
    t.assignedBrief(mission,restart?"restored-all-brief":"delivered-all-brief");
    if(deletion) {
        const auto &bank=*state.findHost(mission.target)->files;
        require(bank.formatted()&&std::ranges::none_of(bank.entries(),[](const auto &file){return file.has_value();})&&state.news->empty(),
            "Saved ALL deletion lost pending empty-bank facts");
        t.now+=2000;t.clockRuns=true;
        t.submit(mission.id,{},Tour::Submission::Retry);
        const auto serverPassword = state.findComputer(mission.target)->passwordChallenge;
        const auto due=initializedResetEvent(state);
        state.date=due.date+1;t.frame(1001);
        require(!bank.formatted()&&state.news->size()==1&&state.news->front().type==3&&state.news->front().data1==mission.target,
            "Scheduled security sweep did not consume the flag and publish target destruction news");
        const auto &target = *state.findComputer(mission.target);
        const bool adminChanged = target.accounts().front().password != expected.at("password").get<std::string>();
        if (lan) {
            require(!adminChanged && serverPassword && target.passwordChallenge == serverPassword,
                    "LAN sweep changed a saved password");
            require(target.running && std::ranges::all_of(target.security.systems, &SecuritySystemState::enabled),
                    "LAN sweep did not leave its running systems enabled");
        } else require(adminChanged, "Deletion news did not rotate credentials");
        require(initializedResetEvent(state).date==due.date+28800,
            "Deletion news did not retain the selected recurring deadline");
        t.clockRuns=false;
        t.capture("destruction-news-ready");
    } else {
        t.connect(mission.allFileTheft->delivery);t.click("useridscreen_code 0");t.wait(40);t.click("useridscreen_proceed");t.wait(12);
        require(session.permitsRemote(RemoteOperation::ListFiles),"Saved ALL delivery lost its credentials");t.capture("restored-delivery");t.disconnect();
    }
    t.now+=2000;t.clockRuns=true;t.submit(mission.id);t.clockRuns=false;
    require(state.account.balance==expected.at("balance").get<int>()+mission.payment&&state.mail->uplinkScore==expected.at("score").get<int>()+int(mission.difficulty),
        "ALL payment or score was not applied exactly once");
    require(state.mail->neuromancerScore==expected.at("neuro").get<int>()+(deletion?5:0),"ALL completion lost its moral delta");
    require(state.news&&state.news->size()==1&&state.news->front().type==(deletion?3:4)&&
        std::ranges::any_of(state.missionBoard->offers,[&](const auto &o){return o.mission.type==6&&o.mission.traceHacker=="PLAYER"&&o.mission.target==mission.target;}),
        "ALL completion lost its news or the Player investigation");
    const auto reply=std::ranges::find_if(state.messages,[&](const auto &m){return m.sender==mission.contact&&formatSessionText(*shared->content,"en",m.subject)=="Mission completed";});
    require(reply!=state.messages.end(),"Paid ALL job has no completion mail");
    Json views{{"balance",state.account.balance},{"reward",mission.payment},{"contact",mission.contact},{"reply_id",reply->id},
        {"rank_name",lan?"Experienced":"Skilled"},
        {"neuro_name","Neutral"}};
    t.views(views,restart?"restored-paid-":"paid-");
    Json result{{"paid",theftState(state,*shared->content)}};
    for(unsigned i=0;i<2;++i) {
        const auto previous=std::ranges::find_if(state.worldSchedule->events, Test::matchesScheduledEvent(WorldEventKind::MissionGeneration))->date;
        t.clockRuns=true;state.speed=4;t.until([&]{return std::ranges::find_if(state.worldSchedule->events, Test::matchesScheduledEvent(WorldEventKind::MissionGeneration))->date>previous+1;},"Saved ALL recurrence did not advance",30);state.speed=1;t.clockRuns=false;
        result["boundaries"].push_back(theftState(state,*shared->content));
    }
    std::ofstream(root/(scenario+(restart?"-resumed.json":"-continuous.json")))<<result.dump();
    std::cout<<scenario<<" "<<mode<<" paid ALL files/UI and recurrence passed\n";
}


constexpr std::uint32_t traceIncidentSeed = 245;
constexpr PersonId traceCulpritId = 9;
constexpr auto traceOrigin = "11.0.0.2";

SessionState traceJourneyWorld(const ContentSet &content, const OnboardingProfile &profile,
                               int caughtAction, std::uint32_t resetPeriod) {
    constexpr auto target = Test::npcTraceTarget, origin = traceOrigin;
    constexpr std::array relays{"11.0.0.1", "11.0.0.3", "11.0.0.4", "11.0.0.5"};
    auto state = createSession(content, profile, {594,315,std::vector<std::uint8_t>(594*315*4,255)}, SessionRandom(12345));
    Test::addNpcTraceWorld(state, caughtAction);
    for (auto &person : state.npcWorld->people) { person.missions.clear(); person.status = person.person == traceCulpritId ? 0 : 17; }
    auto &person = *state.findPerson(traceCulpritId);
    person.ratings.uplink = 9; person.localHost = person.remoteHost = origin;
    person.connection = SessionActorConnection{0, 0, {origin}};
    const auto culprit = person.name;
    state.companyWorld->companies.push_back({culprit, "", "", 0, 0, 0, 0, false});
    for (auto &computer : state.companyWorld->computers) computer.logs.emplace();
    auto model = *state.findComputer(target);
    model.security = {2, 3600, caughtAction, {}}; model.records = {};
    model.records.append({{"Name", "admin"}, {"Password", "qq"}, {"Security", "1"}});
    *std::ranges::find(state.companyWorld->computers, target, &SessionComputer::address) = model;
    for (const auto address : {relays[0], relays[1], relays[2], relays[3], origin}) {
        auto computer = model; computer.address = address;
        computer.name = address == origin ? culprit + " Personal Computer" : "Trace relay " + std::string(address);
        if (address == origin) computer.company = culprit;
        auto host = *state.findHost(target); host.address = address;
        host.name = {std::string(mailRuleTarget), "hacker-elite:mail.authored", {{"value", computer.name}}};
        host.owner = {std::string(mailRuleTarget), "hacker-elite:mail.authored", {{"value", computer.company}}};
        host.files.reset(); state.hosts.push_back(std::move(host));
        state.companyWorld->computers.push_back(std::move(computer));
    }
    SessionComputer market{"128.185.0.8", "Fixture market", "Fixture Company", {0,5,9,{}}, 300, true, true, {}};
    market.records.append({{"Name", profile.registration.name}, {"Password", profile.registration.password}, {"Security", "5"}});
    state.companyWorld->computers.push_back(std::move(market));
    state.initializedWorld->roles.emplace(InitializedComputerRole::UplinkInternal, "128.185.0.8");
    auto criminal = std::ranges::find(state.companyWorld->computers, "criminal", &SessionComputer::address);
    criminal->records.append({{"Name", profile.registration.name}, {"Convictions", "None"}});
    for (auto &host : state.hosts) {
        const bool relay = std::ranges::find(relays, host.address) != relays.end();
        host.targetable = host.address == target || relay;
        host.display = relay || host.address == origin ? 0 : 2;
    }
    auto &files = std::ranges::find(state.hosts, target, &SessionHost::address)->files;
    files.emplace(20); require(files->insert({"NPC data",1,4,2}).has_value(), "Cannot prepare NPC incident data");
    auto incident = state.missions.front(); incident.id = state.missionBoard->nextMissionId++;
    incident.type = 2; incident.target = target; incident.links = {target}; incident.data = incident.displayFile = "ALL";
    incident.details.arguments["target_file"] = std::string("ALL"); incident.allDeletionCategory = "CORPORATE";
    incident.traceHacker.reset(); incident.traceReceiver.reset();
    std::ranges::find(state.npcWorld->people, traceCulpritId, &SessionNpcPerson::person)->missions.push_back(std::move(incident));
    state.missions.clear(); state.missionBoard->offers.clear(); state.news.emplace();
    state.gateway.definitionValue = 0;
    require(state.gateway.files.insert({"Password_Breaker",2,2,0,0,1,4}).has_value(), "Cannot install trace investigation tool");
    require(state.gateway.files.insert({"Log_UnDeleter",2,1,0,0,1,3}).has_value(), "Cannot install log recovery tool");
    require(state.gateway.files.insert({"IP_Lookup",2,1,0,0,1,10}).has_value(), "Cannot install address lookup tool");
    state.uplinkRating = state.creditRating = 10; state.mail->uplinkScore = 220;
    state.mail->neuromancerScore = 0; state.neuromancerRating = 5; state.progress = SessionProgress{};
    state.worldSchedule = WorldSchedule{}; state.worldSchedule->missionDueEnabled = false;
    state.worldSchedule->insertPack(state.date + 60, Test::basePackEvent("npc-attempt", culprit));
    state.worldSchedule->insertPack(state.date + resetPeriod, Test::basePackEvent("security-reset"));
    state.loanInterestNext = state.date + 1000000;
    for (const auto kind : {WorldEventKind::LoanInterest, WorldEventKind::MissionGeneration,
                           WorldEventKind::OfferExpiry, WorldEventKind::NpcMissionDispatch})
        state.worldSchedule->insertPack(*state.loanInterestNext, Test::basePackEvent(worldEventKindName(kind)));
    // Fixed vector selects four relays and admits the default investigation.
    state.randomSeed = traceIncidentSeed; state.generation = 0;
    return state;
}

void lookupTraceAddress(Tour &t, const std::string &input, std::string_view address, bool found = true) {
    auto &session = t.session;
    auto &state = *session.state();
    const auto &content = *t.shared.content;
    const auto before = state;
    const auto task = t.launch("IP_Lookup", 10);
    const auto field = "iplookup_display " + std::to_string(task.instance);
    const auto bounds = t.button(field)->bounds;
    require(bounds.x == 325 && bounds.y == 444 && bounds.w == 185 && bounds.h == 14,
            "Lookup display geometry differs from native");
    t.click(field); t.key(SDLK_ESCAPE); t.text(input); t.key(SDLK_RETURN);
    require(session.ipLookup(task)->phase == IpLookupPhase::Input,
            "Enter submitted lookup instead of editing the display");
    t.click("iplookup_go " + std::to_string(task.instance));
    const auto caption = found ? formatSessionText(content, "en", state.findHost(address)->name)
                               : "IP Not found";
    t.until([&] {
        return session.ipLookup(task) && session.ipLookup(task)->phase == IpLookupPhase::Result &&
               t.button(field)->caption == caption;
    }, "Address lookup did not publish its rendered result");
    auto expectedState = before;
    if (found) {
        if (std::ranges::find(expectedState.links, address) == expectedState.links.end())
            expectedState.links.insert(expectedState.links.begin(), std::string(address));
        auto host = std::ranges::find(expectedState.hosts, address, &SessionHost::address);
        if (!host->display) host->display = 1;
    }
    require(state.sameWorld(expectedState),
            "Rendered lookup changed more than its saved link and visibility");
    t.capture(found ? "lookup-found" : "lookup-missing");
    t.click("iplookup_close " + std::to_string(task.instance));
    require(!session.ipLookup(task), "Lookup Close retained its task");
}

std::string openTraceLogs(Tour &t, std::string_view address) {
    auto &session = t.session;
    auto &state = *session.state();
    t.connect(address);
    const auto title = t.button("useridscreen_maintitle")->caption;
    const auto task = t.launch("Password_Breaker", 4); t.click("useridscreen_image");
    const auto password = state.findComputer(address)->accounts().front().password;
    t.until([&] { return t.button("useridscreen_code")->caption == password; }, "Investigation admin crack failed");
    if (session.passwordBreaker(task)) t.click("passwordbreaker_close " + std::to_string(task.instance));
    t.click("useridscreen_proceed"); t.wait(12);
    require(session.permitsRemote(RemoteOperation::ReadLogs), "Investigation admin did not grant Logs");
    t.click("menuscreentext 3 7 " + std::string(address)); t.wait(12);
    t.click("menuscreentext 0 3 " + std::string(address)); t.wait(12);
    return title;
}

std::string identifyTraceCulprit(Tour &t, const SessionMission &mission, int recoveryWork) {
    auto &session = t.session;
    auto &state = *session.state();
    const auto &target = mission.target;
    t.connect(target);
    const auto name = t.button("useridscreen_name")->caption;
    lookupTraceAddress(t, "missing-address", {}, false);
    require(!session.remotePrincipal() && t.button("useridscreen_name")->caption == name,
            "Lookup input submitted or edited the underlying login form");
    t.click("useridscreen_code 0"); t.wait(40); t.click("useridscreen_proceed"); t.wait(12);
    require(session.permitsRemote(RemoteOperation::ListFiles) && !session.permitsRemote(RemoteOperation::ReadLogs),
            "Trace grant did not preserve native level-3 permissions");
    t.disconnect();
    std::string address=target, downstream, culprit;
    std::vector<std::string> trail;
    unsigned recovered=0;
    while (trail.size()<8) {
        require(std::ranges::find(trail,address)==trail.end(),"Rendered trace trail repeated a host");
        trail.push_back(address);
        if (std::ranges::find(state.links, address) == state.links.end()) {
            require(state.findHost(address)->display == 0, "Undiscovered trace host was already visible");
            lookupTraceAddress(t, address, address);
        }
        const auto title=openTraceLogs(t, address);
        const auto predecessor=[&] {
            for (unsigned row=0;row<15;++row) {
                const auto &caption=t.button("logscreen_log "+std::to_string(row))->caption;
                constexpr std::string_view established="Connection established from ", routed="Connection from ", to=" routed to ";
                if (const auto at=caption.find(established);at!=caption.npos) {
                    const auto source=caption.substr(at+established.size());
                    if (source!="127.0.0.1") return source;
                }
                if (const auto at=caption.find(routed);at!=caption.npos) {
                    const auto split=caption.find(to,at+routed.size());
                    if (split!=caption.npos && caption.substr(split+to.size())==downstream)
                        return caption.substr(at+routed.size(),split-at-routed.size());
                }
            }
            return std::string{};
        };
        const auto outgoing=[&] {
            for (unsigned row=0;row<15;++row)
                if (t.button("logscreen_log "+std::to_string(row))->caption.ends_with("Connection opened to "+downstream)) return true;
            return false;
        };
        auto previous=predecessor();
        if (previous.empty() && !outgoing()) {
            t.capture("altered-relay");
            const auto task=t.launch("Log_UnDeleter",3);
            for (unsigned row=0;row<15 && previous.empty() && !outgoing();++row) {
                const auto control="logscreen_log "+std::to_string(row);
                if (t.button(control)->caption.empty()) continue;
                const auto before=state;
                t.click(control);
                const auto *work=session.logUndeleter(task);
                require(work && work->slot>=0 && work->required==recoveryWork,"Rendered log selection did not admit selected recovery work");
                const auto slot=work->slot;
                t.until([&] {return session.logUndeleter(task) && session.logUndeleter(task)->slot==-1;},"Investigation log recovery did not finish");
                auto expectedState=before;
                auto pairs=expectedState.findComputer(address)->logs->entries();
                require(pairs[slot].visible && pairs[slot].original,"Selected recovery lacks a paired visible row");
                pairs[slot].visible=pairs[slot].original;
                *findLogBank(expectedState,ComputerLogReference{address})=AccessLogBank::restore(std::move(pairs));
                require(state.sameWorld(expectedState),"Investigation recovery changed more than its selected visible log");
                if (state.findComputer(address)->logs!=before.findComputer(address)->logs) ++recovered;
                previous=predecessor();
            }
            t.capture("recovered-relay");
            t.click("logundeleter_close "+std::to_string(task.instance));
        }
        if (previous.empty()) {
            require(outgoing(),"Rendered trail ended without an origin outgoing log");
            culprit=title;t.capture("origin");t.disconnect();break;
        }
        require(previous!="127.0.0.1","Investigation followed its own login");
        t.capture("trace-hop-"+std::to_string(trail.size()));t.disconnect();
        downstream=address;address=std::move(previous);
    }
    require(trail.size()>=6 && recovered>0 && address==traceOrigin && culprit==*mission.traceHacker,
        "Rendered investigation did not recover a forged relay and follow four relays to its culprit");
    return culprit;
}

void traceUserJourney(const fs::path &root, const fs::path &data, const fs::path &base,
                      const fs::path &font, const std::string &scenario, std::string_view mode) {
    const bool play = mode == "journey", custom = scenario.ends_with("custom");
    require(play || mode == "assigned" || mode == "queued" || mode == "paid", "Unknown trace-user mode");
    check(SDL_Init(SDL_INIT_VIDEO)); struct Quit { ~Quit() { SDL_Quit(); } } quit;
    const auto home = root / (scenario + (play ? "" : "-" + std::string(mode)) + "-profiles");
    fs::create_directories(home);
    std::vector<std::string> args{"test", "--login", "macos", utf8(root), utf8(data), utf8(base),
        "--profiles", utf8(home), "--fallback", utf8(font), "--pack", utf8(root / (custom ? "trace-custom" : "trace-parent"))};
    if (custom) args.insert(args.end(), {"--pack", utf8(root / "trace-reset"), "--pack", utf8(root / "trace-recovery")});
    if (!play) args.insert(args.end(), {"--pack", utf8(root / "trace-catalog")});
    std::vector<char *> argv; for (auto &arg : args) argv.push_back(arg.data());
    auto shared = loadCatalogLogin(int(argv.size()), argv.data(), 1);
    const auto &content = *shared->content;
    constexpr auto target = Test::npcTraceTarget, origin = traceOrigin;
    constexpr std::array relays{"11.0.0.1", "11.0.0.3", "11.0.0.4", "11.0.0.5"};
    OnboardingProfile profile;
    if (play) {
        profile = {{"Agent", "trace-user-journey-private-key"}, {3, true}, OnboardingProfile::Stage::GatewaySelected,
            captureOnboardingIdentity(content)};
        require(shared->onboarding->create(profile).succeeded() && shared->onboarding->complete(profile).succeeded(),
                "Cannot create trace-user profile");
        profile.stage = OnboardingProfile::Stage::GatewayConnected;
        auto state = traceJourneyWorld(content, profile, 1, custom ? 1800 : 28800);
        shared->sessions->save(state, content);
    } else require(shared->onboarding->load("Agent", profile).succeeded(), "Missing trace-user checkpoint profile");
    auto opening = prepareSession(*shared->sessions, content, profile, {}, {}, nullptr, shared->resources->reader());
    GameSession session; session.publish(opening, content);
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("Trace-user jobs",1024,768,0), SDL_DestroyWindow);
    check(bool(window));
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(),nullptr), SDL_DestroyRenderer);
    check(bool(renderer)); check(SDL_SetRenderLogicalPresentation(renderer.get(),1024,768,SDL_LOGICAL_PRESENTATION_LETTERBOX));
    const auto capture = std::getenv("HE_MISSION_CAPTURE");
    Tour t{*renderer, *shared, session, capture ? fs::path(capture)/scenario/std::string(mode) : fs::path{}, false};
    auto &state = *session.state();
    Json expected;
    const auto checkpointFile = root / (scenario + "-expectations.json");
    if (!play) std::ifstream(checkpointFile) >> expected;
    std::unique_ptr<SessionStorage> replay;
    const auto checkpoint = [&](std::string_view phase) {
        t.desktop.storeState();
        if (!play) {
            if (!replay) { const auto output = root / (scenario + "-" + std::string(mode) + "-output");
                fs::copy(home, output, fs::copy_options::recursive); replay = std::make_unique<SessionStorage>(output); }
            session.save(*replay, content); return;
        }
        session.save(*shared->sessions, content);
        fs::copy(home, root / (scenario + "-" + std::string(phase) + "-profiles"), fs::copy_options::recursive);
    };
    const auto due = [&](WorldEventKind kind) {
        const auto event = std::ranges::find_if(state.worldSchedule->events, Test::matchesScheduledEvent(kind));
        require(event != state.worldSchedule->events.end(), "Missing trace-user scheduled boundary");
        const auto sequence = event->sequence; const auto notified = event->date; state.date = notified + 1; state.worldNextUpdate = state.date - 1;
        t.frame(1001);
        require(std::ranges::none_of(state.worldSchedule->events, [&](const auto &value) { return value.sequence == sequence; }),
                "Trace-user scheduled boundary did not dispatch");
        return notified;
    };
    SessionMission mission;
    if (play) {
        state.randomSeed = traceIncidentSeed;
        due(WorldEventKind::NpcMissionAttempt);
        require(state.findHost(target)->files->entries().empty() && state.npcWorld->people[1].missions.empty(),
                "NPC incident did not delete its actual source and consume its job");
        if (state.missionBoard->offers.size() != 1) {
            Json observed{{"seed", std::get<std::uint32_t>(state.randomSeed.value())}, {"computers", Json::array()}};
            for (const auto address : {target, relays[0], relays[1], relays[2], relays[3], origin}) {
                Json rows = Json::array();
                for (const auto &entry : state.findComputer(address)->logs->entries())
                    if (entry.visible) rows.push_back({{"source", entry.visible->source}, {"type", entry.visible->type}});
                observed["computers"].push_back({{"address", address}, {"rows", rows}});
            }
            std::ofstream(root / "trace-incident-observation.json") << observed;
        }
        require(state.missionBoard->offers.size() == 1, "NPC incident did not generate its investigation");
        const auto offer = state.missionBoard->offers.front(); mission = offer.mission;
        require(mission.type == 6 && mission.traceHacker == state.findPerson(9)->name && mission.traceReceiver == "" &&
                    mission.contactTerms && mission.codes.size() == 1 && (!custom || mission.payment == 777),
                "Generated investigation lost native captures, terms, grant or selected payment");
        const auto beforeAdmission = state.account.balance;
        t.showOffer(offer); t.capture("trace-offer");
        if (custom) {
            t.click("bbs_contact"); t.wait(12);
            t.click("contact_question 0"); t.click("contact_question 1"); t.click("contact_question 2");
            t.click("contact_question 4"); t.click("contact_question 6");
        } else t.click("bbs_accept");
        t.wait(12); require(state.missions.size() == 1, "Generated trace investigation was not accepted");
        mission = state.missions.front();
        require(state.account.balance == beforeAdmission + (custom ? mission.payment / 2 : 0),
                "Generated trace admission did not publish its native advance");
        t.disconnect(); checkpoint("assigned");
        expected = {{"mission", mission.id}, {"payment", mission.payment}, {"difficulty", mission.difficulty},
                    {"initial_balance", state.account.balance}, {"contact", mission.contact}};
        std::ofstream(checkpointFile) << expected;
    } else if (mode == "assigned") mission = state.missions.front();
    if (play || mode == "assigned") {
        t.assignedBrief(mission, "trace-brief");
        const auto culprit = identifyTraceCulprit(t, mission, custom ? 2 : 60);
        t.submit(mission.id, {}, Tour::Submission::Queued, "wrong person");
        state.worldNextUpdate = state.date - 1; t.frame(1001);
        t.until([&] { return state.mail->pending.empty(); }, "Trace retry was not delivered at its due world boundary");
        require(state.missions.size() == 1 && state.account.balance == expected.at("initial_balance").get<int>(),
                "Trace retry paid or removed its assignment");
        const auto &retry = state.messages.back();
        require(retry.body.key == "hacker-elite:mail.incomplete.trace-user.receiver-only" && state.progress->livesRuined == 0,
                "Generated empty receiver retry changed tracking or lost its native reason");
        t.submit(mission.id, {}, Tour::Submission::Queued, culprit); checkpoint("queued");
    }
    if (mode != "paid") {
        state.worldNextUpdate = state.date - 1; t.frame(1001);
        t.until([&] { return state.missions.empty(); }, "Generated trace claim did not complete");
        require(state.progress->livesRuined == 1 && state.mail->neuromancerScore == -30 &&
                    state.mail->uplinkScore == 220 + expected.at("difficulty").get<int>(),
                "Generated trace claim counters differ: lives=" + std::to_string(state.progress->livesRuined) +
                " uplink=" + std::to_string(state.mail->uplinkScore) +
                " neuro=" + std::to_string(state.mail->neuromancerScore) +
                " difficulty=" + std::to_string(expected.at("difficulty").get<int>()));
        checkpoint("paid");
    }
    const auto reply = std::ranges::find_if(state.messages, [&](const auto &message) {
        return message.sender == expected.at("contact").get<std::string>() && message.subject.key == "hacker-elite:mail.completed.subject";
    });
    require(reply != state.messages.end(), "Generated trace job has no success reply");
    const int payment = expected.at("payment").get<int>(); const int reward = custom ? payment / 2 : payment;
    require(state.account.balance == expected.at("initial_balance").get<int>() + reward, "Generated trace settlement differs");
    t.views({{"balance", state.account.balance}, {"reward", reward}, {"contact", expected.at("contact")}, {"reply_id", reply->id},
             {"rank_name", "Professional"}, {"neuro_name", "Notorious"}}, "trace-paid-");
    Json result{{"paid", theftState(state, content)}};
    for (unsigned i = 0; i < 2; ++i) {
        const auto notified = due(WorldEventKind::SecurityReset);
        const auto next = std::ranges::find_if(state.worldSchedule->events, Test::matchesScheduledEvent(WorldEventKind::SecurityReset));
        require(next->date == notified + (custom ? 1800 : 28800) && state.progress->livesRuined == 1,
                "Saved trace recurrence changed its selected period or repeated identification");
        result["boundaries"].push_back(theftState(state, content));
    }
    std::ofstream(root / (scenario + "-" + std::string(mode) + "-result.json")) << result;
    std::cout << scenario << ' ' << mode << " generated investigation, log UI, rewards and recurrence passed\n";
}

void removeUserJourney(const fs::path &root, const fs::path &data, const fs::path &base,
                       const fs::path &font, const std::string &scenario, std::string_view mode) {
    const bool play = mode == "journey", custom = scenario.ends_with("custom");
    require(play || mode == "assigned" || mode == "arrest-pending" || mode == "queued" || mode == "paid",
            "Unknown Remove User checkpoint");
    check(SDL_Init(SDL_INIT_VIDEO));
    struct Quit { ~Quit() { SDL_Quit(); } } quit;
    const auto home = root / (scenario + (play ? "" : "-" + std::string(mode)) + "-profiles");
    fs::create_directories(home);
    std::vector<std::string> args{"test", "--login", "macos", utf8(root), utf8(data), utf8(base),
        "--profiles", utf8(home), "--fallback", utf8(font)};
    if (custom) args.insert(args.end(), {"--pack", utf8(root / "remove-user-custom")});
    std::vector<char *> argv;
    for (auto &arg : args) argv.push_back(arg.data());
    auto shared = loadCatalogLogin(int(argv.size()), argv.data(), 1);
    const auto &content = *shared->content;
    OnboardingProfile profile;
    if (play) {
        profile = {{"Agent", "remove-user-journey-private-key"}, {3, true}, OnboardingProfile::Stage::GatewaySelected,
            captureOnboardingIdentity(content)};
        require(shared->onboarding->create(profile).succeeded() && shared->onboarding->complete(profile).succeeded(),
                "Cannot create Remove User profile");
        profile.stage = OnboardingProfile::Stage::GatewayConnected;
        auto initial = traceJourneyWorld(content, profile, 8, 28800);
        auto &events = initial.worldSchedule->events;
        const auto generation = std::ranges::find_if(events, Test::matchesScheduledEvent(WorldEventKind::MissionGeneration));
        events.erase(generation);
        initial.worldSchedule->insertPack(initial.date + 1, Test::basePackEvent("mission-generation"));
        std::ranges::find(initial.npcWorld->people, PersonId(7), &SessionNpcPerson::person)->status = 0;
        shared->sessions->save(initial, content);
    } else require(shared->onboarding->load("Agent", profile).succeeded(), "Missing Remove User checkpoint profile");
    auto opening = prepareSession(*shared->sessions, content, profile, {}, {}, nullptr, shared->resources->reader());
    GameSession session;
    session.publish(opening, content);
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("Remove User jobs", 1024, 768, 0), SDL_DestroyWindow);
    check(bool(window));
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(), nullptr), SDL_DestroyRenderer);
    check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(), 1024, 768, SDL_LOGICAL_PRESENTATION_LETTERBOX));
    const auto capture = std::getenv("HE_MISSION_CAPTURE");
    Tour t{*renderer, *shared, session, capture ? fs::path(capture) / scenario / std::string(mode) : fs::path{}, false};
    auto &state = *session.state();
    const auto culprit = state.findPerson(traceCulpritId)->name;
    const auto status = [&] { return state.actorFacts(PersonActor{traceCulpritId})->status; };
    const auto next = [&](WorldEventKind kind) {
        const auto event = std::ranges::find_if(state.worldSchedule->events, Test::matchesScheduledEvent(kind));
        require(event != state.worldSchedule->events.end(), "Missing Remove User boundary " + std::string(worldEventKindName(kind)));
        return *event;
    };
    const auto dispatch = [&] {
        state.worldNextUpdate = state.date - 1;
        t.frame(1001);
    };
    const auto due = [&](WorldEventKind kind) {
        const auto event = next(kind);
        require(state.date <= event.date, "Remove User boundary passed before dispatch");
        state.date = event.date + 1;
        dispatch();
        require(std::ranges::find(state.worldSchedule->events, event.sequence, &WorldEvent::sequence) == state.worldSchedule->events.end(),
                "Remove User boundary did not dispatch");
        return event;
    };
    std::optional<SessionStorage> replay;
    const auto checkpoint = [&](std::string_view phase) {
        t.desktop.storeState();
        if (!play) {
            if (!replay) {
                const auto output = root / (scenario + "-" + std::string(mode) + "-output");
                fs::copy(home, output, fs::copy_options::recursive);
                replay.emplace(output);
            }
            session.save(*replay, content);
            return;
        }
        session.save(*shared->sessions, content);
        fs::copy(home, root / (scenario + "-" + std::string(phase) + "-profiles"), fs::copy_options::recursive);
    };
    const auto arrestCount = [&] {
        return std::ranges::count_if(*state.news, [&](const auto &news) { return news.type == 2 && news.data1 == culprit; });
    };
    const auto assigned = [&] { return state.missions.size() == 1 && state.missions.front().type == 10 && state.missions.front().data == culprit; };
    const auto payment = custom ? 777 : 14600;
    const auto period = custom ? 21600u : 43200u;
    if (play) {
        // Set the offer vector after restore has initialized missing event phases.
        state.randomSeed = 144;
        const auto event = due(WorldEventKind::MissionGeneration);
        require(next(WorldEventKind::MissionGeneration).date == event.date + period, "Remove User successor used a different period");
        require(state.missionBoard->offers.size() == 1, "Scheduled generation lost the Remove User offer");
        const auto offer = state.missionBoard->offers.front();
        require(offer.mission.type == 10 && offer.mission.data == culprit && offer.mission.payment == payment &&
                    offer.mission.difficulty == 8 && offer.mission.links.empty() && offer.mission.codes.empty() &&
                    state.randomSeed == 969478851,
                "First Remove User offer differs from the selected target, terms or RNG vector");
        if (custom) {
            const auto balance = state.account.balance;
            t.showOffer(offer);
            t.click("bbs_contact");
            t.click("contact_question 6");
            t.wait(12);
            require(state.account.balance == balance, "Remove User Contact paid before a claim");
            t.disconnect();
        } else t.accept(offer);
        require(assigned() && state.missions.front() == offer.mission, "Remove User admission changed the raw objective or terms");
        // Start the independent NPC incident at the known four-relay vector before saving the assignment.
        state.randomSeed = traceIncidentSeed;
        checkpoint("assigned");
    }
    if (play || mode == "assigned") {
        require(assigned() && status() == 0 && arrestCount() == 0, "Assigned Remove User checkpoint already has evidence");
        const auto removal = state.missions.front();
        t.assignedBrief(removal, "remove-user-assigned");
        t.submit(removal.id, {}, Tour::Submission::Queued);
        dispatch();
        require(assigned() && state.mail->pending.empty() && state.progress->livesRuined == 0 &&
                    state.messages.back().body.key == "hacker-elite:mail.incomplete.remove-user",
                "The early Remove User claim did not return the insufficient-evidence retry");
        due(WorldEventKind::NpcMissionAttempt);
        require(state.findHost(Test::npcTraceTarget)->files->entries().empty() && state.missionBoard->offers.size() == 1,
                "NPC deletion did not generate an investigation from its real world effects");
        const auto investigation = state.missionBoard->offers.front();
        require(investigation.mission.type == 6 && investigation.mission.traceHacker == culprit && arrestCount() == 0,
                "Investigation selected a different culprit or published an early arrest");
        t.accept(investigation);
        const auto found = identifyTraceCulprit(t, investigation.mission, 60);
        const auto balance = state.account.balance;
        t.submit(investigation.mission.id, {}, Tour::Submission::Queued, found);
        dispatch();
        require(assigned() && state.account.balance == balance + investigation.mission.payment &&
                    state.progress->livesRuined == 1 && state.mail->neuromancerScore == -30 && status() == 0 && arrestCount() == 0,
                "Correct trace report did not settle while leaving the arrest pending");
        const auto arrest = next(WorldEventKind::Arrest);
        const auto warning = next(WorldEventKind::ArrestWarning);
        require(arrest.date == state.date + 180 * 60 && warning.date == arrest.date - 2 * 60 &&
                    arrest.legal->name == culprit && arrest.legal->address == Test::npcTraceTarget &&
                    warning.legal->wrappedDate == arrest.date && warning.legal->name == culprit,
                "Trace report did not earn the native arrest and warning for the captured culprit");
        checkpoint("arrest-pending");
    }
    if (play || mode == "assigned" || mode == "arrest-pending") {
        require(assigned() && status() == 0 && arrestCount() == 0, "Pending arrest reopened as completed");
        due(WorldEventKind::ArrestWarning);
        require(status() == 0 && arrestCount() == 0, "NPC warning itself manufactured arrest evidence");
        const auto arrest = due(WorldEventKind::Arrest);
        require(status() == 1 && arrestCount() == 1 && state.news->front().data2 == Test::npcTraceTarget &&
                    state.news->front().date == arrest.date + 1,
                "Due arrest did not publish the culprit's status and ordered news together");
        t.submit(state.missions.front().id, {}, Tour::Submission::Queued);
        checkpoint("queued");
    }
    if (mode != "paid") {
        require(assigned() && status() == 1 && arrestCount() == 1 && state.mail->pending.size() == 1,
                "Saved Remove User submission lacks its earned arrest evidence");
        const auto balance = state.account.balance;
        const auto score = state.mail->uplinkScore;
        dispatch();
        require(state.missions.empty() && state.mail->pending.empty() && state.account.balance == balance + payment &&
                    state.mail->uplinkScore == score + 8 && state.mail->neuromancerScore == -90 && state.progress->livesRuined == 2,
                "Earned Remove User payment, ratings or tracking differ");
        checkpoint("paid");
    }
    const auto newestFirst = state.messages | std::views::reverse;
    const auto reply = std::ranges::find_if(newestFirst, [&](const auto &mail) {
        return mail.subject.key == "hacker-elite:mail.completed.subject" &&
            formatSessionText(content, "en", mail.body).find(std::to_string(payment)) != std::string::npos;
    });
    require(reply != newestFirst.end(), "Remove User completion reply was not retained");
    t.views({{"balance", state.account.balance}, {"reward", payment}, {"reply_id", reply->id}, {"contact", reply->sender},
             {"rank_name", "Professional"}, {"neuro_name", "Indiscriminate"}}, "remove-user-paid-");
    Json result{{"paid", theftState(state, content)}};
    unsigned generated = 0;
    for (unsigned count = 0; count < 20 && generated < 2; ++count) {
        const auto first = state.missionBoard->nextMissionId;
        const auto event = due(WorldEventKind::MissionGeneration);
        require(next(WorldEventKind::MissionGeneration).date == event.date + period &&
                    arrestCount() == 1 && status() == 1 && state.progress->livesRuined == 2,
                "Recurring generation changed the legal or payment history");
        const auto offer = std::ranges::find_if(state.missionBoard->offers, [&](const auto &value) {
            return value.mission.id >= first && value.mission.type == 10;
        });
        if (offer != state.missionBoard->offers.end()) {
            require(offer->mission.data == state.findPerson(7)->name && (!custom || offer->mission.payment == payment),
                    "Recurring Remove User generation reused the arrested culprit or lost the selected payment");
            t.showOffer(*offer);
            t.capture("remove-user-recurring");
            t.disconnect();
            ++generated;
        }
        result["boundaries"].push_back(theftState(state, content));
    }
    require(generated == 2, "The saved world did not generate two further Remove User offers");
    std::ofstream(root / (scenario + "-" + std::string(mode) + "-result.json")) << result;
    std::cout << scenario << ' ' << mode << " earned arrest, paid UI and recurring Remove User offers passed\n";
}

const AccountChangeObjective framingTransfer{{Test::npcTraceTarget, 201}, {Test::npcTraceTarget, 202}, 500, 2000, 100};

void prepareFramingBank(SessionState &state, PersonId recipient) {
    const auto &target = framingTransfer.source.bank;
    auto computer = std::ranges::find(state.companyWorld->computers, target, &SessionComputer::address);
    computer->security.type = 8;
    computer->name = "Fixture International Bank";
    computer->records = {};
    computer->passwordChallenge = SessionPasswordChallenge{"frame-bank-test-key", 300};
    computer->cypherDifficulty = 300;
    // Begin with all three bank challenges satisfied. Proceed still has to grant live administration.
    computer->highSecurity = std::vector<SessionSecurityChallenge>{{SecurityChallengeKind::Password, 1},
        {SecurityChallengeKind::Voice, 1}, {SecurityChallengeKind::Cypher, 1}};
    auto host = std::ranges::find(state.hosts, target, &SessionHost::address);
    host->files.reset();
    host->name = {std::string(mailRuleTarget), "hacker-elite:mail.authored", {{"value", computer->name}}};
    FinancialBank bank(203);
    for (const auto &[reference, person, balance] : {
            std::tuple{framingTransfer.source, traceCulpritId, framingTransfer.sourceBalance},
            std::tuple{framingTransfer.destination, recipient, framingTransfer.destinationBalance}}) {
        const auto number = std::to_string(reference.number);
        computer->records.append({{"Name", number}, {"Password", "account-test-key"},
                                  {"Security", "3"}, {"Account Number", number}});
        bank.insert({reference.number, OwnedFinancialAccount{person, balance, 0, {}}});
        auto owner = std::ranges::find(state.financial->people, person, &SessionPersonFinancial::person);
        if (owner == state.financial->people.end()) state.financial->people.push_back({person, 0, {reference}});
        else owner->accounts.push_back(reference);
    }
    state.financial->banks.push_back({target, std::move(bank)});
    auto &attempt = std::ranges::find(state.npcWorld->people, traceCulpritId, &SessionNpcPerson::person)->missions.front();
    attempt.type = 7;
    attempt.data.clear();
    attempt.displayFile.clear();
    attempt.allDeletionCategory.reset();
    attempt.accountChange = framingTransfer;
}

void framingJourney(const fs::path &root, const fs::path &data, const fs::path &base,
                    const fs::path &font, const std::string &scenario, std::string_view mode) {
    constexpr PersonId framedId = 7, investigatorId = 10;
    constexpr auto residence = "198.51.100.7", target = Test::npcTraceTarget;
    enum Checkpoint { Start, Edited, Corroborated, ArrestPending, WrongCrime, Queued };
    constexpr std::array phases{"journey", "edited", "corroborated", "arrest-pending", "wrong-crime", "queued", "paid"};
    const auto phase = std::ranges::find(phases, mode) - phases.begin();
    const bool destruction = scenario.starts_with("frame-destruction-");
    const bool financial = scenario.starts_with("frame-financial-");
    const bool siteCrime = destruction || financial;
    require(phase < std::ssize(phases) && (phase != WrongCrime || destruction) &&
                (phase != Corroborated || financial), "Unknown framing checkpoint");
    const bool play = phase == Start, custom = scenario.ends_with("custom");
    const auto crime = financial ? FrameUserCrime::Financial : destruction ? FrameUserCrime::Destruction : FrameUserCrime::Hacking;
    const std::string site = siteCrime ? target : "";
    const int defaultReward = financial ? 22199 : destruction ? 22439 : 19200;
    const int reward = custom ? (siteCrime ? 932 : 777) : defaultReward;
    const auto prefix = scenario.substr(0, scenario.rfind('-') + 1);
    const auto home = root / (scenario + (play ? "" : "-" + std::string(mode)) + "-profiles");
    fs::create_directories(home);
    check(SDL_Init(SDL_INIT_VIDEO));
    struct Quit { ~Quit() { SDL_Quit(); } } quit;
    std::vector<std::string> options{"test", "--login", "macos", utf8(root), utf8(data), utf8(base),
        "--profiles", utf8(home), "--fallback", utf8(font)};
    if (custom) options.insert(options.end(), {"--pack", utf8(root / "frame-journey-custom")});
    std::vector<char *> argv;
    for (auto &option : options) argv.push_back(option.data());
    auto shared = loadCatalogLogin(int(argv.size()), argv.data(), 1);
    const auto &content = *shared->content;
    OnboardingProfile profile;
    if (play) {
        profile = {{"Agent", "frame-journey-private-key"}, {3, true},
                   OnboardingProfile::Stage::GatewaySelected, captureOnboardingIdentity(content)};
        require(shared->onboarding->create(profile).succeeded() && shared->onboarding->complete(profile).succeeded(),
                "Cannot create framing profile");
        profile.stage = OnboardingProfile::Stage::GatewayConnected;
        // Only the site-specific crimes need a corroborating security sweep during the journey.
        const auto firstSweep = financial ? 2 * 3600 : destruction ? 7 * 86400 + 9 * 3600 : 60 * 86400;
        auto initial = traceJourneyWorld(content, profile, 8, firstSweep);
        // This journey uses person arrests. The shared trace fixture also has a corporate mailbox case.
        auto criminal = std::ranges::find(initial.companyWorld->computers, initial.criminal->host, &SessionComputer::address);
        if (const auto *mailbox = criminal->records.first("Name", initial.companyWorld->companies.front().mailbox))
            criminal->records.erase(mailbox->id);
        std::ranges::find(initial.hosts, Test::companyInternal, &SessionHost::address)->targetable = !financial;
        if (financial) prepareFramingBank(initial, investigatorId);
        auto &events = initial.worldSchedule->events;
        for (const auto kind : {WorldEventKind::MissionGeneration, WorldEventKind::NpcMissionDispatch}) {
            const auto event = std::ranges::find_if(events, Test::matchesScheduledEvent(kind));
            require(event != events.end(), "Missing framing fixture event");
            events.erase(event);
        }
        initial.worldSchedule->insertPack(initial.date + 1, Test::basePackEvent("mission-generation"));
        // Non-priority investigations qualify after seven days.
        initial.worldSchedule->insertPack(initial.date + 7 * 86400 + 120, Test::basePackEvent("npc-dispatch"));
        auto framed = std::ranges::find(initial.population->people, framedId, &SessionPerson::id);
        framed->localHost = framed->remoteHost = residence;
        framed->connection = SessionActorConnection{0, 0, {residence}};
        framed->ratings.uplink = 0;
        auto investigator = std::ranges::find(initial.population->people, investigatorId, &SessionPerson::id);
        investigator->targetable = true;
        investigator->ratings.uplink = 10;
        investigator->agent = SessionAgentFacts{"Investigator"};
        std::ranges::find(initial.population->people, traceCulpritId, &SessionPerson::id)->targetable = false;
        for (auto &person : initial.npcWorld->people)
            if (person.person == framedId || person.person == investigatorId) person.status = 0;
        auto origin = *initial.findComputer(traceOrigin);
        origin.address = residence;
        origin.name = "Fixture residence";
        if (financial) origin.security.action = 0;
        origin.logs.emplace();
        origin.logs->append({initial.date + 61, "LOCAL", framed->name, 1, 0, {"Local activity", {}, {}}});
        initial.companyWorld->computers.push_back(std::move(origin));
        auto host = *initial.findHost(traceOrigin);
        host.address = residence;
        host.name.arguments["value"] = std::string("Fixture residence");
        initial.hosts.push_back(std::move(host));
        require(initial.gateway.files.insert({"Log_Modifier", 2, 1, 0, 0, 1, 3}).has_value(),
                "Cannot install the framing editor");
        shared->sessions->save(initial, content);
    } else
        require(shared->onboarding->load("Agent", profile).succeeded(), "Missing framing profile");
    auto opening = prepareSession(*shared->sessions, content, profile, {}, {}, nullptr, shared->resources->reader());
    GameSession session;
    session.publish(opening, content);
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(
        SDL_CreateWindow("Framing jobs", 1024, 768, 0), SDL_DestroyWindow);
    check(bool(window));
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(), nullptr), SDL_DestroyRenderer);
    check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(), 1024, 768, SDL_LOGICAL_PRESENTATION_LETTERBOX));
    const auto capture = std::getenv("HE_MISSION_CAPTURE");
    Tour t{*renderer, *shared, session, capture ? fs::path(capture) / scenario / std::string(mode) : fs::path{}, false};
    auto &state = *session.state();
    const auto framed = state.findPerson(framedId)->name;
    const auto culprit = state.findPerson(traceCulpritId)->name;
    const auto status = [&](PersonId id) { return state.actorFacts(PersonActor{id})->status; };
    const auto next = [&](WorldEventKind kind) {
        const auto event = std::ranges::find_if(state.worldSchedule->events, Test::matchesScheduledEvent(kind));
        require(event != state.worldSchedule->events.end(), "Missing framing boundary " + std::string(worldEventKindName(kind)));
        return *event;
    };
    const auto dispatch = [&] {
        state.worldNextUpdate = state.date - 1;
        t.frame(1001);
    };
    const auto due = [&](WorldEventKind kind) {
        const auto event = next(kind);
        state.date = std::max(state.date, event.date + 1);
        dispatch();
        require(std::ranges::find(state.worldSchedule->events, event.sequence, &WorldEvent::sequence) ==
                state.worldSchedule->events.end(), "Framing event did not dispatch");
        return event;
    };
    std::optional<SessionStorage> replay;
    const auto checkpoint = [&](std::string_view stage) {
        t.desktop.storeState();
        if (play) {
            session.save(*shared->sessions, content);
            fs::copy(home, root / (scenario + "-" + std::string(stage) + "-profiles"), fs::copy_options::recursive);
        } else {
            if (!replay) {
                const auto output = root / (scenario + "-" + std::string(mode) + "-output");
                fs::copy(home, output, fs::copy_options::recursive);
                replay.emplace(output);
            }
            session.save(*replay, content);
        }
    };
    const auto arrestCount = [&] {
        return std::ranges::count_if(*state.news, [](const auto &news) { return news.type == 2; });
    };
    const auto corroboratingStories = [&] {
        return std::ranges::count_if(*state.news, [&](const auto &news) {
            return news.type == (financial ? 1 : 3) && news.data1 == target;
        });
    };
    const auto pendingFrame = [&] {
        return state.missions.size() == 1 && state.missions.front().type == 5 &&
            state.missions.front().frameUserCrime == crime && state.missions.front().data == framed &&
            state.missions.front().target == site;
    };
    if (play) {
        // Set the crime-specific vector after restore has initialized missing event phases.
        state.randomSeed = financial ? 87 : destruction ? 898 : 178;
        due(WorldEventKind::MissionGeneration);
        require(state.missionBoard->offers.size() == 1, "Framing generation did not produce an offer");
        const auto offer = state.missionBoard->offers.front();
        auto links = std::vector<std::string>{residence};
        if (siteCrime) links.push_back(site);
        require(offer.mission.type == 5 && offer.mission.frameUserCrime == crime,
                "Initial framing draw did not select the intended crime");
        require(offer.mission.data == framed && offer.mission.target == site && offer.mission.links == links,
                "Initial framing draw did not select the intended person and site");
        require(offer.mission.payment == reward,
                "Initial framing draw offered " + std::to_string(offer.mission.payment) +
                    " credits. Expected " + std::to_string(reward));
        if (custom) {
            t.showOffer(offer);
            t.click("bbs_contact"); t.click("contact_question 6"); t.wait(12); t.disconnect();
        } else t.accept(offer);
        require(pendingFrame(), "Framing admission lost the selected objective");
        t.assignedBrief(state.missions.front(), std::string(prefix) + "assigned");
        t.submit(offer.mission.id, {}, Tour::Submission::Queued);
        dispatch();
        require(pendingFrame() && arrestCount() == 0 &&
                    state.messages.back().body.key == "hacker-elite:mail.incomplete.frame-user",
                "Framing claim succeeded before the investigation");
        // Select an incident whose route leaves an admitted investigation draw.
        auto probe = state;
        std::uint32_t seed = 1;
        for (; seed < 100; ++seed) {
            probe.randomSeed = seed;
            const auto route = prepareNpcConnection(content, probe, traceCulpritId, target);
            const auto draw = SessionRandom(route.state.randomSeed).draw(0, 0x7fffffff);
            if ((std::int64_t(draw) * 100 >> 31) < 30) break;
        }
        require(seed < 100, "No admitted framing investigation vector");
        state.randomSeed = seed;
        due(WorldEventKind::NpcMissionAttempt);
        if (financial) {
            require(state.financialAccount(framingTransfer.source)->balance == 1500 &&
                        state.financialAccount(framingTransfer.destination)->balance == 600,
                    "NPC incident did not settle the bank transfer");
        } else {
            const auto &files = *state.findHost(target)->files;
            require(files.entries().empty() && files.formatted(), "NPC incident did not erase the file bank");
        }
        require(corroboratingStories() == 0 && state.missionBoard->offers.size() == 1,
                "NPC incident failed to generate an investigation");
        const auto inquiry = state.missionBoard->offers.front().mission;
        require(inquiry.type == 6 && inquiry.traceHacker == culprit && inquiry.target == target &&
                    (!financial || inquiry.traceReceiver == state.findPerson(investigatorId)->name),
                "Investigation did not capture the original suspect and incident site");
        const auto observedBank = *state.findComputer(target)->logs;
        const auto match = std::ranges::find_if(observedBank.entries(), [&](const auto &pair) {
            return pair.visible && pair.visible->type == 2 && pair.visible->suspicious && pair.visible->owner == culprit;
        });
        require(match != observedBank.entries().end() && match->visible->date == state.date,
                "NPC incident did not leave a suspicious login at its own time");
        const auto originalSource = match->visible->source;
        const auto edit = [&](std::string_view address, const std::string &renderedSuffix, int beforeType, int afterType,
                              const std::string &source, const std::optional<std::string> &data1) {
            if (std::ranges::find(state.links, address) == state.links.end())
                lookupTraceAddress(t, std::string(address), address);
            if (financial && address == target) {
                t.connect(address);
                t.click("menuscreentext 3 6 " + site);
                t.click("highsecurity_proceed"); t.wait(12);
                require(session.permitsRemote(RemoteOperation::ReadLogs), "Bank administration did not grant Logs");
                t.click("menuscreentext 1 18 " + site); t.wait(12);
            } else openTraceLogs(t, address);
            std::string control;
            for (int row = 0; row < 15; ++row) {
                const auto key = "logscreen_log " + std::to_string(row);
                if (t.button(key)->caption.ends_with(renderedSuffix)) { control = key; break; }
            }
            require(!control.empty(), "Framing evidence row is absent from rendered Logs");
            const auto task = t.launch("Log_Modifier", 3);
            const auto suffix = " " + std::to_string(task.instance);
            t.click(control); t.wait(11);
            require(session.logModifier(task) && session.logModifier(task)->phase == LogModifierPhase::Editing &&
                        session.logModifier(task)->draft->type == beforeType, "Modifier opened a different row");
            if (!source.empty()) {
                t.click("logmodifier_fromip" + suffix); t.key(SDLK_ESCAPE); t.text(source);
            }
            if (data1) {
                t.click("logmodifier_data1" + suffix); t.key(SDLK_ESCAPE); t.text(*data1);
            }
            for (int type = beforeType; type < afterType; ++type) t.click("logmodifier_type" + suffix);
            t.capture("frame-editor-" + std::string(address));
            t.click("logmodifier_commit" + suffix);
            const auto *work = session.logModifier(task);
            require(work && work->required == (custom ? 2 : 50), "Framing used the wrong modifier work");
            t.until([&] { return !session.logModifier(task); }, "Live framing edit did not finish");
            t.disconnect();
        };
        edit(residence, "Local activity", 1, 4, "", std::string(target));
        edit(target, "Connection established from " + originalSource, 2, 2, residence, {});
        const auto &local = state.findComputer(residence)->logs->entries().front();
        const auto &remote = state.findComputer(target)->logs->entries()[match - observedBank.entries().begin()];
        require(local.visible && local.visible == local.original && local.visible->type == 4 && local.visible->data[0] == target &&
                    remote.visible && remote.visible == remote.original && remote.visible->source == residence &&
                    remote.visible->suspicious && remote.visible->owner == culprit && arrestCount() == 0,
                "Desktop did not publish the paired evidence for the innocent residence");
        checkpoint("edited");
    }
    if (phase <= Edited) {
        require(pendingFrame() && arrestCount() == 0, "Edited checkpoint changed the framing or legal state");
        if (financial) {
            const auto bankIncident = [&]() -> AccessLog {
                const auto &logs = state.findComputer(target)->logs->entries();
                const auto login = std::ranges::find_if(logs, [&](const auto &pair) {
                    return pair.visible && pair.visible->type == 2 && pair.visible->owner == culprit &&
                        pair.visible->source == residence;
                });
                require(login != logs.end() && login->visible == login->original, "Bank breach lost the edited evidence");
                return *login->visible;
            };
            const auto incident = bankIncident();
            require(incident.suspicious == 1 && corroboratingStories() == 0, "Edited bank incident was already swept");
            due(WorldEventKind::SecurityReset);
            require(bankIncident().suspicious == 2 && corroboratingStories() == 0,
                    "First sweep did not promote suspicion before the breach report");
            const auto sweep = due(WorldEventKind::SecurityReset);
            const auto story = std::ranges::find_if(*state.news, [&](const auto &news) {
                return news.type == 1 && news.data1 == site && news.data2 == " " && news.date == sweep.date + 1;
            });
            require(bankIncident().suspicious == 3 && story != state.news->end() && story->details &&
                        std::get<SessionText>(story->headline).key.starts_with("hacker-elite:missions.hacked.bank.") &&
                        std::get<std::string>(std::get<SessionText>(*story->details).arguments.at("occurred")) ==
                            formatGameDate(content.catalogs(), "en", GameDate(incident.date)).longText.message.text,
                    "Second sweep did not publish the same-bank breach at the log's occurrence time");
            const auto balance = state.account.balance, score = state.mail->uplinkScore;
            t.submit(state.missions.front().id, {}, Tour::Submission::Queued);
            dispatch();
            require(pendingFrame() && arrestCount() == 0 && state.account.balance == balance &&
                        state.mail->uplinkScore == score &&
                        state.messages.back().body.key == "hacker-elite:mail.incomplete.frame-user",
                    "A bank breach without the arrest did not remain a retry");
            checkpoint("corroborated");
        }
    }
    if (phase <= Corroborated) {
        require(!financial || corroboratingStories() > 0, "Corroborated checkpoint lost the bank breach");
        const auto inquiry = std::ranges::find_if(state.missionBoard->offers, [&](const auto &offer) {
            return offer.mission.type == 6 && offer.mission.traceHacker == culprit;
        });
        require(inquiry != state.missionBoard->offers.end(), "Edited checkpoint lost its pending investigation");
        const auto id = inquiry->mission.id;
        const auto uptakeDate = next(WorldEventKind::NpcMissionDispatch).date;
        while (next(WorldEventKind::MissionGeneration).date < uptakeDate)
            due(WorldEventKind::MissionGeneration);
        due(WorldEventKind::NpcMissionDispatch);
        const auto &jobs = std::ranges::find(state.npcWorld->people, investigatorId, &SessionNpcPerson::person)->missions;
        require(jobs.size() == 1 && jobs.front().id == id, "Aged investigation did not reach the NPC investigator");
        const auto attempt = due(WorldEventKind::NpcMissionAttempt);
        const auto arrest = next(WorldEventKind::Arrest);
        const auto warning = next(WorldEventKind::ArrestWarning);
        require(npcAttemptInvestigator(attempt) == state.findPerson(investigatorId)->name &&
                    arrest.legal->name == framed && arrest.legal->address == target &&
                    arrest.date == state.date + 180 * 60 && warning.date == arrest.date - 120 &&
                    arrestCount() == 0 && status(framedId) == 0 && status(traceCulpritId) == 0 &&
                    state.progress->livesRuined == 0,
                "NPC investigation did not earn the framed person's pending arrest");
        checkpoint("arrest-pending");
    }
    if (phase <= ArrestPending) {
        due(WorldEventKind::ArrestWarning);
        require(arrestCount() == 0 && status(framedId) == 0, "Warning published arrest evidence early");
        due(WorldEventKind::Arrest);
        require(pendingFrame() && status(framedId) == 1 && status(traceCulpritId) == 0 && arrestCount() == 1 &&
                    state.news->front().type == 2 && state.news->front().data1 == framed && state.news->front().data2 == target,
                "Due arrest did not publish the framed person's status and news");
        if (destruction) {
            require(corroboratingStories() == 0, "Arrest unexpectedly published its corroborating story");
            const auto mission = state.missions.front();
            const auto nextMail = state.mail->nextMessageId;
            const auto balance = state.account.balance, score = state.mail->uplinkScore;
            t.submit(mission.id, {}, Tour::Submission::Queued);
            dispatch();
            const auto reply = std::ranges::find_if(state.messages, [&](const auto &message) {
                return message.id >= nextMail && message.body.key == "hacker-elite:mail.failed.frame-user";
            });
            require(pendingFrame() && state.missions.front() == mission && state.mail->pending.empty() &&
                        state.mail->uplinkScore == score - 2 * static_cast<int>(mission.difficulty) &&
                        state.uplinkRating == 9 && state.mail->neuromancerScore == 0 &&
                        state.account.balance == balance && state.progress->livesRuined == 0 &&
                        state.progress->systemsDestroyed == 0 && reply != state.messages.end() &&
                        reply->sender == "Fixture Company",
                    "Wrong-crime reply failed to retain the assignment and apply only the Uplink penalty");
            t.click("hud_message " + std::to_string(reply - state.messages.begin()));
            t.until([&] { return t.button("email_subject")->caption == "Subject : Mission FAILED"; },
                    "Wrong-crime reply did not appear in the mail UI");
            t.capture(prefix + "wrong-crime");
            t.click("email_close");
            checkpoint("wrong-crime");
        }
    }
    if (phase <= WrongCrime) {
        require(pendingFrame() && arrestCount() == 1, "Framing checkpoint lost its earned arrest");
        if (destruction) {
            require(corroboratingStories() == 0 && state.findHost(target)->files->formatted() && state.uplinkRating == 9,
                    "Wrong-crime checkpoint lost the pending deletion or penalty");
            const auto sweep = due(WorldEventKind::SecurityReset);
            require(!state.findHost(target)->files->formatted() && corroboratingStories() == 1 &&
                        state.news->front().type == 3 && state.news->front().data1 == site &&
                        state.news->front().date == sweep.date + 1,
                    "Security sweep failed to publish and acknowledge the same-site deletion");
        }
        t.submit(state.missions.front().id, {}, Tour::Submission::Queued);
        checkpoint("queued");
    }
    const int destroyed = destruction ? 1 : 0;
    if (phase <= Queued) {
        require(pendingFrame() && arrestCount() == 1 && state.mail->pending.size() == 1 &&
                    (siteCrime ? corroboratingStories() > 0 : corroboratingStories() == 0),
                "Queued framing claim lost its assignment or earned evidence");
        const int balance = state.account.balance, score = state.mail->uplinkScore;
        const auto difficulty = static_cast<int>(state.missions.front().difficulty);
        dispatch();
        require(state.missions.empty() && state.mail->pending.empty() && state.account.balance == balance + reward &&
                    state.mail->uplinkScore == score + difficulty && state.mail->neuromancerScore == -20 &&
                    state.progress->livesRuined == 1 && state.progress->systemsDestroyed == destroyed,
                "Framing claim paid the wrong reward or counters");
        checkpoint("paid");
    }
    const auto reply = std::ranges::find(state.messages, "hacker-elite:mail.completed.subject",
        [](const auto &message) { return std::string_view(message.subject.key); });
    require(reply != state.messages.end(), "Framing completion reply is missing");
    t.views({{"balance", state.account.balance}, {"reward", reward}, {"reply_id", reply->id}, {"contact", reply->sender},
             {"rank_name", destruction ? "Uber-Skilled" : "Professional"}, {"neuro_name", "Notorious"}},
            std::string(prefix) + "paid-");
    Json result{{"paid", theftState(state, content)}};
    unsigned generated = 0;
    for (int trial = 0; trial < 70 && generated < 2; ++trial) {
        const auto first = state.missionBoard->nextMissionId;
        const auto event = due(WorldEventKind::MissionGeneration);
        require(next(WorldEventKind::MissionGeneration).date == event.date + 43200 &&
                    arrestCount() == 1 && state.progress->livesRuined == 1 &&
                    state.progress->systemsDestroyed == destroyed &&
                    (financial ? corroboratingStories() > 0 : corroboratingStories() == destroyed),
                "Recurring phase replayed framing effects");
        const auto offer = std::ranges::find_if(state.missionBoard->offers, [&](const auto &candidate) {
            return candidate.mission.id >= first && candidate.mission.frameUserCrime == crime &&
                candidate.minimumRating <= static_cast<int>(state.uplinkRating);
        });
        if (offer != state.missionBoard->offers.end()) {
            require(offer->mission.data != framed && (!custom || offer->mission.payment == reward),
                    "Recurring offer reused the arrested person or lost replacement terms");
            t.showOffer(*offer);
            t.capture(std::string(prefix) + "recurring");
            t.disconnect();
            ++generated;
        }
        result["boundaries"].push_back(theftState(state, content));
    }
    require(generated == 2, "Saved framing world did not produce two further offers of the selected crime");
    std::ofstream(root / (scenario + "-" + std::string(mode) + "-result.json")) << result;
    std::cout << scenario << ' ' << mode << " earned framing and recurrence passed\n";
}

void transferAccountChange(Tour &t, const SessionMission &mission, std::int32_t amount) {
    auto &session = t.session;
    auto &state = *session.state();
    const auto objective = *mission.accountChange;
    openFinancialCustomer(t,objective.source);
    const auto &systems = state.findComputer(objective.source.bank)->security.systems;
    if (std::ranges::any_of(systems,[](const auto &s){return s.type==1 && s.enabled && !s.bypassed;})) {
        const auto task=t.launch("Proxy_Disable",3); const auto suffix=" "+std::to_string(task.instance);
        t.click("proxydisable_title"+suffix);
        t.until([&]{return session.securityDisable(task) && session.securityDisable(task)->phase==SecurityDisablePhase::Success;},
            "Account-change Proxy work did not finish");
        t.until([&]{return t.button("proxydisable_progress"+suffix)->caption=="Success";},"Proxy result did not reveal");
        t.click("proxydisable_close"+suffix);
    }
    const auto from=state.financialAccount(objective.source)->balance, to=state.financialAccount(objective.destination)->balance;
    const auto player=state.account;
    t.click("bank_option2"); t.wait(12);
    const auto fill=[&](std::string_view id,const std::string &value){t.desktop.buttons().highlight(t.button(id));t.key(SDLK_ESCAPE);t.text(value);};
    fill("t_ip_value 0 0",objective.destination.bank); fill("t_accno_value 0 0",std::to_string(objective.destination.number));
    fill("amount_value 0 0",std::to_string(amount)); t.click("transfer 10 -1 "+objective.source.bank); t.wait(20);
    require(t.button("messagescreen_subtitle")->caption=="Transfer completed" && state.account==player &&
        state.financialAccount(objective.source)->balance==from-amount && state.financialAccount(objective.destination)->balance==to+amount,
        "Account-change transfer UI lost its actual NPC debit/credit or changed Player money");
    t.capture("account-transferred"); t.key(SDLK_RETURN); t.wait(12); t.disconnect();
}

void completeIsolatedMissionSchedule(SessionState &state, const ContentSet &content) {
    state.worldSchedule = prepareWorldSchedule(content, state, false).worldSchedule;
    auto &events = state.worldSchedule->events;
    for (auto &event : events) {
        if (!isStatelessPackEvent(event, "hacker-elite", "mission-generation") &&
            !isStatelessPackEvent(event, "hacker-elite", "security-reset"))
            event.date = *state.loanInterestNext;
    }
    std::ranges::sort(events, {}, [](const auto &event) { return std::pair{event.date, event.sequence}; });
}

void accountChangeJourney(const fs::path &root, const fs::path &data, const fs::path &base,
                          const fs::path &font, const std::string &scenario, std::string_view mode) {
    const bool play = mode == "journey", custom = scenario.ends_with("custom");
    require(play || mode == "assigned" || mode == "transferred" || mode == "paid", "Unknown account-change mode");
    if (std::getenv("HE_ACCOUNT_TRACE"))
        Debug::configure({3, std::uint64_t{1} << static_cast<unsigned>(Debug::Component::Tracing)});
    check(SDL_Init(SDL_INIT_VIDEO)); struct Quit { ~Quit() { SDL_Quit(); } } quit;
    Json test; std::ifstream(root / (scenario + ".json")) >> test;
    const auto home = root / (scenario + (play ? "" : "-" + std::string(mode)) + "-profiles");
    fs::create_directories(home);
    std::vector<std::string> args{"test", "--login", "macos", utf8(root), utf8(data), utf8(base),
        "--profiles", utf8(home), "--fallback", utf8(font), "--pack", utf8(root / (custom ? "account-custom" : "account-parent"))};
    if (!play) args.insert(args.end(), {"--pack", utf8(root / "account-catalog")});
    std::vector<char *> argv; for (auto &arg : args) argv.push_back(arg.data());
    auto shared = loadCatalogLogin(int(argv.size()), argv.data(), 1);
    const auto &content = *shared->content;
    OnboardingProfile profile; GameSession session;
    if (play) {
        profile = {{"Agent", "account-journey-private-key"}, {3, true}, OnboardingProfile::Stage::GatewaySelected,
            captureOnboardingIdentity(content)};
        require(shared->onboarding->create(profile).succeeded() && shared->onboarding->complete(profile).succeeded(),
            "Cannot create account-change profile");
        profile.stage = OnboardingProfile::Stage::GatewayConnected;
        auto opening = prepareSession(*shared->sessions, content, profile, [&](ScriptCancellation token) {
            auto state = createSession(content, profile, {594,315,std::vector<std::uint8_t>(594*315*4,255)}, SessionRandom(12345), token);
            state.account.number = 50; Test::addFinancialMarketWorld(state); state.population->academicHost.reset();
            auto &computer = state.companyWorld->computers[1];
            computer.security = {8,15,3,{{1,1,true,false},{4,1,true,false}}};
            auto entries = state.financial->banks[0].accounts.entries();
            for (std::size_t i = 0; i < entries.size(); ++i) {
                auto &value = std::get<OwnedFinancialAccount>(entries[i].value);
                value.balance = test.at("balances")[i].get<std::int32_t>(); value.logs = {};
                const auto *record = computer.records.first("Account Number", std::to_string(entries[i].number));
                require(record, "Account-change fixture lost its credential record");
                computer.records.setField(record->id, "Password", "qq");
            }
            state.financial->banks[0].accounts = FinancialBank::restore(std::move(entries), 999);
            for (unsigned i = 0; i < 80; ++i) {
                const auto address = "1.2.3." + std::to_string(100+i);
                auto host = *state.findHost(Test::companyPublic); host.address = address;
                host.location = {int(10+i*5),200}; host.targetable = false;
                auto relay = *state.findComputer(Test::companyPublic); relay.address = address;
                relay.name = "Account relay " + std::to_string(i);
                state.hosts.push_back(std::move(host)); state.companyWorld->computers.push_back(std::move(relay));
                state.links.push_back(address);
            }
            state.gateway.definitionValue = 0;
            FileBank tools(state.gateway.files.memory().size());
            require(tools.insert({"Password_Breaker",2,2,0,0,1,4}).has_value() &&
                tools.insert({"Proxy_Disable",2,3,0,0,5,3}).has_value(), "Cannot install account-change tools");
            state.gateway.files = std::move(tools); state.missions.clear();
            state.uplinkRating = state.creditRating = 10; state.mail->uplinkScore = 220;
            state.mail->neuromancerScore = 0; state.neuromancerRating = 5;
            return state;
        }, {}, nullptr, shared->resources->reader());
        session.publish(opening, content);
        auto &state = *session.state(); state.bootComplete = true; state.speed = 1;
        state.worldSchedule.emplace(); state.worldSchedule->missionDueEnabled = false;
        state.worldSchedule->insertPack(state.date + 3600, Test::basePackEvent("mission-generation"));
        for (const auto kind : {WorldEventKind::LoanInterest, WorldEventKind::OfferExpiry,
                               WorldEventKind::SecurityReset, WorldEventKind::NpcMissionDispatch})
            state.worldSchedule->insertPack(state.date + 1000000, Test::basePackEvent(worldEventKindName(kind)));
        state.loanInterestNext = state.date + 1000000; state.worldNextUpdate = state.date;
        completeIsolatedMissionSchedule(state, content);
    } else {
        require(shared->onboarding->load("Agent", profile).succeeded(), "Missing account-change checkpoint profile");
        auto opening = prepareSession(*shared->sessions, content, profile, {}, {}, nullptr, shared->resources->reader());
        session.publish(opening, content);
        Json captured; std::ifstream(root / (scenario + "-" + std::string(mode) + "-checkpoint.json")) >> captured;
        const auto changes = Json::diff(captured.at("state"), theftState(*session.state(), content));
        if (!changes.empty())
            throw std::runtime_error("Account-change opening changed " + changes.front().at("path").get<std::string>());
        require(!session.remotePrincipal() && !session.state()->connected && session.tasks()->snapshot().empty(),
            "Account-change opening restored transient authority or tools");
    }
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("Account-change jobs",1024,768,0), SDL_DestroyWindow);
    check(bool(window));
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(),nullptr), SDL_DestroyRenderer);
    check(bool(renderer)); check(SDL_SetRenderLogicalPresentation(renderer.get(),1024,768,SDL_LOGICAL_PRESENTATION_LETTERBOX));
    const auto capture = std::getenv("HE_MISSION_CAPTURE");
    Tour t{*renderer, *shared, session, capture ? fs::path(capture)/scenario/std::string(mode) : fs::path{}, false};
    auto &state = *session.state();
    const auto deadline = [&] {
        const auto event = std::ranges::find_if(state.worldSchedule->events, Test::matchesScheduledEvent(WorldEventKind::MissionGeneration));
        require(event != state.worldSchedule->events.end(), "Missing account-change generation event"); return event->date;
    };
    std::unique_ptr<SessionStorage> replayStorage;
    const auto checkpoint = [&](std::string_view phase) {
        t.desktop.storeState();
        if (!play) {
            // Match save generations in a copied store while retaining read-only input checkpoints.
            if (!replayStorage) {
                const auto copy=root/(scenario+"-"+std::string(mode)+"-output");
                fs::copy(home,copy,fs::copy_options::recursive);
                replayStorage=std::make_unique<SessionStorage>(copy);
            }
            session.save(*replayStorage,content);
            return;
        }
        session.save(*shared->sessions, content);
        const auto copy = root / (scenario + "-" + std::string(phase) + "-profiles");
        fs::copy(home, copy, fs::copy_options::recursive);
        std::ofstream(root / (scenario + "-" + std::string(phase) + "-checkpoint.json")) << Json{{"state",theftState(state,content)}};
    };
    SessionMission mission;
    Json expected;
    if (play) {
        t.internal(); t.click("menuscreentext 1 4 128.185.0.8"); t.wait(10);
        state.randomSeed = test.at("seed").get<std::uint32_t>();
        state.date = deadline()+1; t.frame(1001);
        require(state.missionBoard->offers.size() == 1, "Recurring account-change event did not create its native offer");
        const auto offer = state.missionBoard->offers.front(); mission = offer.mission;
        require(mission.type == 7 && mission.accountChange && mission.codes.empty() &&
            mission.payment == test.at("payment") && state.randomSeed == test.at("rng").get<std::uint32_t>(),
            "Recurring account-change offer lost its selected terms or native RNG order");
        const auto &objective = *mission.accountChange;
        require(objective.source.number == test.at("from") && objective.destination.number == test.at("to") &&
            objective.amount == test.at("amount") && objective.source != objective.destination,
            "Generated account-change objective differs from the independent vector");
        t.showOffer(offer); t.capture("account-board");
        // Exercise automatic admission under the default and generated Contact under the custom parent.
        if (custom) {
            t.click("bbs_contact");
            for (unsigned question = 0; question < 3; ++question) {
                const auto &terms = *mission.contactTerms;
                const auto &answer = question == 0 ? terms.moneyReason : question == 1 ? terms.targetInformation : terms.securityInformation;
                t.click("contact_question " + std::to_string(question));
                t.until([&] {
                    std::string transcript;
                    for (unsigned line=0;line<14;++line) transcript += t.button("contact_text "+std::to_string(line))->caption+'\n';
                    return transcript.find(formatSessionText(content,"en",*answer)) != std::string::npos;
                }, "Generated account-change Contact answer did not reveal");
            }
            t.capture("account-contact"); t.click("contact_question 6"); t.wait(12); t.disconnect();
        } else { t.click("bbs_accept"); t.wait(12); t.disconnect(); }
        require(state.missions.size()==1 && state.missions.front()==mission,
            "Account-change admission lost its generated typed objective or terms");
        t.assignedBrief(mission,"account-assigned"); checkpoint("assigned");
        expected = {{"mission",mission.id},{"balance",state.account.balance},{"score",state.mail->uplinkScore},
            {"neuro",state.mail->neuromancerScore},{"payment",mission.payment},{"gameplay",content.sha256()}};
        std::ofstream(root/(scenario+"-expected.json")) << expected;
    } else {
        std::ifstream(root/(scenario+"-expected.json")) >> expected;
        require(content.sha256()==expected.at("gameplay").get<std::string>(),"Catalog-only account-change reload changed gameplay identity");
        if (mode != "paid") {
            require(state.missions.size()==1 && state.missions.front().id==expected.at("mission"), "Checkpoint lost its assignment");
            mission = state.missions.front();
            require(formatSessionText(content,"en",mission.description).starts_with("Saved catalog"),
                "Catalog-only reload did not change the retained brief");
            t.assignedBrief(mission,"account-restored");
        }
    }
    const auto submit = [&](bool complete, std::string_view reason) {
        const auto first=state.mail->nextMessageId;
        t.submit(mission.id,{},Tour::Submission::Queued);
        state.date=std::max(state.date,state.worldNextUpdate)+1; t.frame(1001);
        require(state.mail->pending.empty(),"Account-change queued claim did not dispatch");
        require((std::ranges::find(state.missions,mission.id,&SessionMission::id)==state.missions.end())==complete,
            "Account-change claim published the wrong completion outcome");
        const auto reply=std::ranges::find_if(state.messages,[&](const auto &m){return m.id>=first && m.sender==mission.contact;});
        require(reply!=state.messages.end(),"Account-change claim omitted its employer reply");
        if (!complete) {
            require(state.account.balance==expected.at("balance") && state.mail->uplinkScore==expected.at("score") &&
                state.mail->neuromancerScore==expected.at("neuro"),"Account-change retry paid or changed ratings");
            const auto body=formatSessionText(content,"en",reply->body); require(body.starts_with(reason),"Wrong native account-change retry reason");
            t.click("hud_message "+std::to_string(reply-state.messages.begin()));
            t.until([&]{return t.button("email_body box")->caption==body;},"Account-change retry did not reach the mail UI");
            t.capture("account-retry"); t.click("email_close");
        }
    };
    if (play || mode=="assigned") {
        submit(false,"The transfer has not occured."); transferAccountChange(t, mission, 1);
        submit(false,"A transfer seem to have occured, verify the amount transfered.");
        checkpoint("transferred");
    }
    if (mode!="paid") {
        const auto objective=*mission.accountChange; transferAccountChange(t, mission, objective.amount);
        require(state.financialAccount(objective.source)->balance==objective.sourceBalance-objective.amount-1 &&
            state.financialAccount(objective.destination)->balance==objective.destinationBalance+objective.amount+1,
            "Account-change full transfer lost captured balance continuity");
        const auto receipt = [&](const FinancialAccountReference &reference, const FinancialAccountReference &other,
                                 std::int32_t type) {
            const auto *entry=state.findFinancialBank(reference.bank)->find(reference.number);
            const auto *owned=std::get_if<OwnedFinancialAccount>(&entry->value);
            require(owned && owned->logs.entries().size()==2,"Account-change transfer lost its paired account histories");
            const AccessLog expectedLog{state.date,objective.source.bank,"PLAYER",type,0,
                {other.bank+" "+std::to_string(other.number),std::to_string(objective.amount),
                 std::string(state.financialAccount(other)->owner)}};
            const auto &pair=owned->logs.entries().back();
            require(pair.visible==expectedLog && pair.original==expectedLog,
                "Account-change transfer did not publish the exact original and visible receipt");
        };
        receipt(objective.source,objective.destination,6); receipt(objective.destination,objective.source,7);
        submit(true,{});
        require(state.account.balance==expected.at("balance").get<int>()+mission.payment &&
            state.mail->uplinkScore==expected.at("score").get<int>()+int(mission.difficulty) &&
            state.mail->neuromancerScore==expected.at("neuro").get<int>()-10,
            "Account-change completion lost its native payment or ratings");
        const auto investigation=std::ranges::find_if(state.missionBoard->offers,[&](const auto &o){
            return o.mission.type==6 && o.mission.traceHacker=="PLAYER" && o.mission.target==objective.source.bank;
        });
        require(investigation!=state.missionBoard->offers.end() && investigation->mission.npcPriority &&
            investigation->mission.traceReceiver==state.financialAccount(objective.destination)->owner &&
            investigation->mission.codes==std::vector<SessionCode>{{objective.source.bank,userIdAccessCode(std::to_string(objective.source.number),"qq")}},
            "Paid account-change job lost its bank investigation, captured receiver or grant");
        checkpoint("paid");
    }
    const auto paidReply=std::ranges::find_if(state.messages,[&](const auto &m){return m.subject.key=="hacker-elite:mail.completed.subject";});
    require(paidReply!=state.messages.end(),"Paid checkpoint lost its completion mail");
    Json views{{"balance",state.account.balance},{"reward",expected.at("payment")},{"reply_id",paidReply->id},
        {"contact",paidReply->sender},{"rank_name","Professional"},{"neuro_name","Untrustworthy"}};
    t.views(views,"account-paid-");
    Json result{{"paid",theftState(state,content)}};
    t.internal(); t.click("menuscreentext 1 4 128.185.0.8"); t.wait(10);
    unsigned generated=0;
    for (unsigned boundary=0; boundary<20 && generated<2; ++boundary) {
        const auto due=deadline(); const auto previous=state.missionBoard->nextMissionId;
        state.date=due+1; t.frame(1001); t.wait(12);
        require(deadline()==due+(custom?1800:43200),"Account-change generation lost its selected saved cadence");
        for (const auto &offer:state.missionBoard->offers) if (offer.mission.id>=previous && offer.mission.type==7) {
            const auto job=offer;
            require(job.mission.accountChange && (!custom || (job.mission.payment==777 && job.mission.accountChange->amount==750)),
                "Saved recurring account-change rule lost its distinct custom consequences");
            t.showOffer(job); t.capture("account-recurring"); ++generated; break;
        }
        result["boundaries"].push_back(theftState(state,content));
    }
    require(generated==2,"Saved recurring account-change generation did not produce two further offers");
    std::ofstream(root/(scenario+"-"+std::string(mode)+"-result.json")) << result;
    std::cout<<scenario<<" "<<mode<<" generated job, transfers, paid UI and recurrence passed\n";
}

struct MainframeDestination {
    std::string target, publicAddress, phone, administrator;
};

void performMainframeShutdown(Tour &t, const MainframeDestination &destination, Tour::Route route, bool partial) {
    auto &session = t.session;
    auto &state = *session.state();
    const auto &target = destination.target;
    const auto &phone = destination.phone;
    const auto highSecurityHacks = state.highSecurityHacks.value_or(0);
    const auto analyser=t.launch("Voice_Analyser",10);const auto suffix=" "+std::to_string(analyser.instance);t.connect(phone);
    const auto limit=SDL_GetTicks()+40000;
    while(session.voiceAnalyser(analyser)->phase!=VoiceAnalyserPhase::Ready && SDL_GetTicks()<limit){SDL_Delay(10);t.frame();}
    require(session.voiceAnalyser(analyser)->phase==VoiceAnalyserPhase::Ready && session.voiceAnalyser(analyser)->sample==VoiceSample{destination.administrator, phone},
        "Actual company phone did not supply a recorded administrator voice");
    t.click("hud_memory");t.wait(12);t.click("analyser_title"+suffix);
    const FileData sample{phone + " " + destination.administrator,1,1,0,0,1,0};const auto placement=state.gateway.files.findPlacement(sample);
    require(placement && *placement<48,"Recorded sample has no visible storage slot");t.clickMemorySlot(*placement);t.wait(3);
    require(state.gateway.files.atMemory(*placement) && state.gateway.files.atMemory(*placement)->data==sample,"Voice recording did not publish its real Data");
    t.click("memory_title");t.wait(12);t.click("analyser_close"+suffix);t.disconnect();
    t.connect(target, route, destination.publicAddress);
    require(bool(t.desktop.buttons().get("highsecurity_proceed")),
            "Private mainframe did not enter its parent through a same-company bounce");
    for(const auto &[title,component]:std::array{std::pair{"Proxy_Disable","proxydisable"},std::pair{"Firewall_Disable","firewalldisable"}}) {
        const auto task=t.launch(title,3);const auto id=" "+std::to_string(task.instance);t.click(std::string(component)+"_title"+id);
        t.until([&]{return session.securityDisable(task) && session.securityDisable(task)->phase==SecurityDisablePhase::Success;},"Mainframe security work did not finish");
        t.click(std::string(component)+"_close"+id);
    }
    const auto row=[&](SecurityChallengeKind kind) {
        const auto &rows=*state.findComputer(target)->highSecurity;
        t.click("highsecurity_systemtitle "+std::to_string(std::ranges::find(rows,kind,&SessionSecurityChallenge::kind)-rows.begin()));t.wait(12);
    };
    row(SecurityChallengeKind::Password);const auto breaker=t.launch("Password_Breaker",4);t.click("useridscreen_image");
    const auto password=state.findComputer(target)->accounts().front().password;
    t.until([&]{return t.button("useridscreen_code")->caption==password;},"Mainframe Password Breaker did not discover the generated secret");
    if(session.passwordBreaker(breaker))t.click("passwordbreaker_close "+std::to_string(breaker.instance));
    t.click("useridscreen_proceed");t.wait(12);require(!session.remotePrincipal(),"Password child bypassed the mainframe parent");
    const auto voice=t.launch("Voice_Analyser",10);const auto voiceId=" "+std::to_string(voice.instance);
    t.click("hud_memory");t.wait(12);t.click("analyser_title"+voiceId);t.clickMemorySlot(*placement);
    t.until([&]{return session.voiceAnalyser(voice)->phase==VoiceAnalyserPhase::Ready;},"Saved recording did not load for mainframe playback");
    t.click("memory_title");t.wait(12);row(SecurityChallengeKind::Voice);t.click("analyser_play"+voiceId);
    const auto playback=SDL_GetTicks()+10000;
    while(session.voiceAnalyser(voice)->phase==VoiceAnalyserPhase::Playing && SDL_GetTicks()<playback){SDL_Delay(10);t.frame();}
    require(t.button("voicescreen_access")->caption=="Access granted","Recorded administrator voice did not identify the mainframe owner");
    t.click("voicescreen_access");t.wait(12);t.click("analyser_close"+voiceId);t.click("highsecurity_proceed");t.wait(12);
    require(session.permitsRemote(RemoteOperation::OpenConsole) && state.highSecurityHacks == highSecurityHacks + 1,"Completed mainframe gate did not grant Console once");
    t.click("menuscreentext 2 6 "+target);state.speed=0;
    t.until([&]{return !t.desktop.animating();},"Console introduction did not finish");
    const auto command=[&](const char *text) {
        t.button("console_typehere")->caption+=text;t.click("console_post");
        t.until([&]{return !t.desktop.animating();},"Console command queue did not finish");
    };
    command("cd usr");command("delete");
    require(state.findHost(target)->files->formatted() != partial,"Selected Console USR policy did not affect actual target files");
    command("cd log");command("delete");
    command("cd sys");command("delete");t.capture("remove-console");command("shutdown");
    require(!state.connected && !state.findComputer(target)->running, "Console shutdown lost the pending offline state");
    t.click("disconnectedscreen_click 0 127.0.0.1");t.wait(12);state.speed=1;
}

std::optional<MainframeDestination> careerMainframe(const SessionState &state, const SessionMissionOffer &offer) {
    const auto *target = state.findComputer(offer.mission.target);
    if (!target || !target->running || target->revelationVersion != 0.0f ||
        !target->highSecurity || target->highSecurity->size() != 2) return {};
    const auto company = std::ranges::find(state.companyWorld->companies, target->company, &SessionCompany::name);
    if (company == state.companyWorld->companies.end() || !company->administrator) return {};
    const auto *publicComputer = state.findComputer(company->publicHost);
    if (!publicComputer || !publicComputer->running || publicComputer->security.type != 1) return {};
    const auto person = std::ranges::find(state.population->people, *company->administrator, &SessionPerson::name);
    if (person == state.population->people.end()) return {};
    const auto npc = std::ranges::find(state.npcWorld->people, person->id, &SessionNpcPerson::person);
    if (npc == state.npcWorld->people.end() || npc->status != 0) return {};
    return MainframeDestination{target->address, company->publicHost, person->phone, person->name};
}

void buyShutdownTool(Tour &t, std::string_view title, int version, int cost) {
    auto &state = *t.session.state();
    t.internal();
    t.click("menuscreentext 2 6 128.185.0.8");
    t.wait(10);
    std::string row;
    for (unsigned scroll = 0; row.empty() && scroll < 48; ++scroll) {
        for (const auto &item : t.desktop.buttons().drawing())
            if (item.button->id().starts_with("SWsale ") && item.button->caption.starts_with(title)) row = item.button->id();
        if (row.empty()) t.click("scrolldown swsales_scroll");
    }
    require(!row.empty(), "The software market lost a shutdown tool");
    const auto balance = state.account.balance;
    t.click(row);
    for (int current = 1; current < version; ++current) t.click("swsales_nextver");
    t.click("swsales_accept");
    t.wait(12);
    require(state.account.balance == balance - cost &&
                std::ranges::any_of(state.gateway.files.entries(), [&](const auto &file) {
                    return file && file->data.title == title && file->data.version == static_cast<float>(version);
                }), "The career could not buy " + std::string(title) + " with earned funds");
    t.disconnect();
}

void discoverMainframeRelay(Tour &t, const MainframeDestination &destination) {
    auto &state = *t.session.state();
    const auto &directory = state.initializedWorld->roles.at(InitializedComputerRole::InterNic);
    if (std::ranges::find(state.links, destination.publicAddress) == state.links.end()) {
        t.connect(directory);
        t.key(SDLK_RETURN);
        t.wait(12);
        t.click("menuscreentext 0 2 " + directory);
        t.click("linksscreen_filtertext");
        t.key(SDLK_ESCAPE);
        t.text(state.findComputer(destination.publicAddress)->name);
        t.click("linksscreen_filter");
        t.wait(4);
        require(t.button("linksscreen_link 0")->caption == destination.publicAddress,
                "InterNIC did not list the generated company's public server");
        t.click("linksscreen_addlink 0");
        t.click("linksscreen_close");
        t.disconnect();
    }
    t.connect(destination.publicAddress);
    t.key(SDLK_RETURN);
    t.wait(12);
    require(t.button("companyscreen_admin")->caption.find(destination.administrator) != std::string::npos,
            "The company page lost the generated administrator");
    if (std::ranges::find(state.links, destination.phone) == state.links.end()) t.click("companyscreen_adminadd");
    require(std::ranges::find(state.links, destination.phone) != state.links.end(),
            "The generated administrator's phone did not reach Links");
    t.disconnect();
}

void acceptCareerOffer(Tour &t, const SessionMissionOffer &offer) {
    auto &state = *t.session.state();
    t.showOffer(offer);
    if (offer.acceptRating <= static_cast<int>(state.uplinkRating)) {
        t.click("bbs_accept");
    } else {
        t.click("bbs_contact");
        t.click("contact_question 6");
    }
    t.wait(12);
    require(state.missions == std::vector{offer.mission}, "The career did not accept the generated offer");
    t.disconnect();
}

std::uint32_t completedCareerReply(Tour &t, const SessionMission &mission, std::uint32_t firstReply) {
    const auto &messages = t.session.state()->messages;
    const auto receipt = std::ranges::find_if(messages, [&](const auto &message) {
        return message.id >= firstReply && message.sender == mission.contact &&
               message.subject.key == "hacker-elite:mail.completed.subject";
    });
    require(receipt != messages.end(), "The career payment has no employer receipt");
    return receipt->id;
}

void saveCareerPayment(Tour &t, const fs::path &input, const fs::path &output, std::uint32_t reply, std::int32_t amount,
                       std::optional<std::uint32_t> investigation = {}) {
    auto &session = t.session;
    auto &state = *session.state();
    const auto &content = *t.shared.content;
    t.clearOldMail(reply);
    fs::copy(input, output, fs::copy_options::recursive | fs::copy_options::overwrite_existing);
    t.desktop.storeState();
    session.save(SessionStorage(output), content);
    std::ofstream out(output / "career-paid.json");
    Json expected{{"record_sha256", recordHash(state, content)}, {"reply", reply}, {"payment", amount}};
    if (investigation) expected["investigation"] = *investigation;
    out << expected;
    out.close();
    require(!out.fail(), "Cannot save the paid career checkpoint");
}

void shutdownCareer(Tour &t, const fs::path &home, const SessionMissionOffer &retained) {
    auto &session = t.session;
    auto &state = *session.state();
    require(state.companyWorld && state.population && state.npcWorld && state.news && state.progress && state.mail,
            "The earned career is missing world or progress facts");
    const auto usable = [&](const auto &offer) { return careerMainframe(state, offer).has_value(); };
    auto offer = retained;
    if (!usable(offer)) {
        t.showOffer(retained);
        t.disconnect();
        offer = awaitCareerOffer(t, 8, usable);
    }
    const auto destination = *careerMainframe(state, offer);
    acceptCareerOffer(t, offer);
    t.assignedBrief(offer.mission, "career-shutdown-assigned");

    const auto starterCopy = std::ranges::find_if(state.gateway.files.entries(), [](const auto &file) {
        return file && file->data.type == 1;
    });
    require(starterCopy != state.gateway.files.entries().end(), "The career lost its copied starter Data");
    t.clearLocal((*starterCopy)->data.title);
    buyShutdownTool(t, "Firewall_Disable", 5, 8000);
    buyShutdownTool(t, "Proxy_Disable", 5, 10000);
    buyShutdownTool(t, "Voice_Analyser", 2, 10000);
    discoverMainframeRelay(t, destination);

    const auto reports = [&] {
        return std::ranges::count_if(*state.news, [&](const auto &news) {
            return news.type == 6 && news.data1 == destination.target;
        });
    };
    const auto previousReports = reports();
    performMainframeShutdown(t, destination, Tour::Route::Long, false);
    require(reports() == previousReports, "The shutdown published the target's recovery report early");
    state.speed = 4;
    t.until([&] { return state.findComputer(destination.target)->running && reports() > previousReports; },
            "The scheduled recovery did not publish the career shutdown report");
    state.speed = 1;
    const auto balance = state.account.balance;
    const auto score = state.mail->uplinkScore;
    const auto destroyed = state.progress->systemsDestroyed;
    const auto firstReply = state.mail->nextMessageId;
    t.submit(offer.mission.id);
    require(state.missions.empty() && state.account.balance == balance + offer.mission.payment &&
                state.mail->uplinkScore == score + static_cast<std::int32_t>(offer.mission.difficulty) &&
                state.progress->systemsDestroyed == destroyed + 1,
            "The generated career shutdown lost payment, rank credit or its destruction count");

    const auto paid = home.parent_path() / "financial-career-default-paid-profiles";
    saveCareerPayment(t, home, paid, completedCareerReply(t, offer.mission, firstReply), offer.mission.payment);
    std::cout << "Earned career completed its generated mainframe shutdown and received payment\n";
}

Json showCareerPayment(Tour &t, const fs::path &home, const std::string &restoredHash) {
    const auto &state = *t.session.state();
    Json expected;
    std::ifstream(home / "career-paid.json") >> expected;
    require(restoredHash == expected.at("record_sha256").get<std::string>() && state.missions.empty(),
            "Reopening changed the paid career world or restored the finished job");
    const auto reply = std::ranges::find(state.messages, expected.at("reply").get<std::uint32_t>(), &SessionMessage::id);
    require(reply != state.messages.end(), "Reopening lost the career receipt");
    t.click("hud_message " + std::to_string(reply - state.messages.begin()));
    const auto payment = std::to_string(expected.at("payment").get<std::int32_t>());
    t.until([&] { return t.button("email_body box")->caption.find(payment) != std::string::npos; },
            "The reopened career receipt did not display the payment");
    t.click("email_close");
    return expected;
}

bool hasCareerTransferReceipts(const SessionState &state, const AccountChangeObjective &objective,
                               std::string_view actor, std::uint32_t since) {
    const auto receipt = [&](const FinancialAccountReference &account, const FinancialAccountReference &other, int type) {
        const auto *bank = state.findFinancialBank(account.bank);
        const auto *entry = bank ? bank->find(account.number) : nullptr;
        const auto *owned = entry ? std::get_if<OwnedFinancialAccount>(&entry->value) : nullptr;
        const auto counterparty = other.bank + " " + std::to_string(other.number);
        const auto amount = std::to_string(objective.amount);
        return owned && std::ranges::any_of(owned->logs.entries(), [&](const auto &pair) {
            return pair.original && pair.visible == pair.original && pair.original->date >= since &&
                pair.original->type == type && pair.original->owner == actor &&
                pair.original->data[0] == counterparty && pair.original->data[1] == amount;
        });
    };
    return receipt(objective.source, objective.destination, 6) && receipt(objective.destination, objective.source, 7);
}

void reopenPaidCareer(Tour &t, const fs::path &home, const std::string &restoredHash) {
    auto &state = *t.session.state();
    showCareerPayment(t, home, restoredHash);
    t.showOffer(awaitCareerOffer(t, 8));
    std::cout << "Paid career reopened its receipt and showed another live shutdown offer\n";
    t.disconnect();

    earnCareerRank(t, 7);
    require(state.uplinkRating == 7 && state.mail->uplinkScore >= 90,
            "The career did not earn Experienced through completed jobs");
    t.click("hud_status");
    t.until([&] { return t.button("status_uplinkrating")->caption.find("Experienced") != std::string::npos; },
            "Status did not show the earned Experienced rank");
    t.click("hud_status");
    std::cout << "Earned Experienced in the same career\n";

    const auto usable = [&](const SessionMissionOffer &offer) {
        if (!offer.mission.accountChange) return false;
        const auto &objective = *offer.mission.accountChange;
        const auto source = state.financialAccount(objective.source);
        return objective.source != objective.destination && source && source->balance >= objective.amount &&
               state.financialAccount(objective.destination).has_value();
    };
    const auto offer = awaitCareerOffer(t, 7, usable);
    const auto &mission = offer.mission;
    const auto &objective = *mission.accountChange;
    acceptCareerOffer(t, offer);
    t.assignedBrief(mission, "career-account-assigned");
    const auto beforeTransfer = state.date;
    transferAccountChange(t, mission, objective.amount);
    require(hasCareerTransferReceipts(state, objective, "PLAYER", beforeTransfer),
            "The career transfer failed to retain both account receipts");
    const auto balance = state.account.balance;
    const auto score = state.mail->uplinkScore;
    const auto neuro = state.mail->neuromancerScore;
    const auto firstReply = state.mail->nextMessageId;
    const auto firstOffer = state.missionBoard->nextMissionId;
    t.submit(mission.id);
    require(state.account.balance == balance + mission.payment &&
                state.mail->uplinkScore == score + static_cast<std::int32_t>(mission.difficulty) &&
                state.mail->neuromancerScore == neuro - 10,
            "The career transfer claim lost its payment or ratings");
    const auto investigation = std::ranges::find_if(state.missionBoard->offers, [&](const auto &entry) {
        const auto &job = entry.mission;
        return job.id >= firstOffer && job.type == 6 && job.npcPriority && job.traceHacker == "PLAYER" &&
               job.target == objective.source.bank && job.traceReceiver == state.financialAccount(objective.destination)->owner;
    });
    require(investigation != state.missionBoard->offers.end(),
            "The paid career transfer did not publish its priority investigation");
    const auto investigationId = investigation->mission.id;

    const auto paid = home.parent_path() / "financial-career-default-experienced-profiles";
    saveCareerPayment(t, home, paid, completedCareerReply(t, mission, firstReply), mission.payment, investigationId);
    std::cout << "Experienced career completed its generated account-change job and received payment\n";
}

struct CareerNpcAssignment {
    PersonId investigator;
    SessionMission mission;
};

template<class Matches>
CareerNpcAssignment awaitCareerNpcAssignment(Tour &t, Matches matches) {
    const auto &state = *t.session.state();
    std::optional<CareerNpcAssignment> assignment;
    t.until([&] {
        for (const auto &person : state.npcWorld->people) {
            if (person.missions.empty()) continue;
            const auto &mission = person.missions.front();
            if (matches(mission)) {
                assignment = CareerNpcAssignment{person.person, mission};
                return true;
            }
        }
        return false;
    }, "The recurring dispatcher did not assign the expected NPC job");
    const auto &name = state.findPerson(assignment->investigator)->name;
    require(std::ranges::any_of(state.worldSchedule->events, [&](const auto &event) {
        return isNpcAttemptEvent(event) && npcAttemptInvestigator(event) == name && event.date > state.date;
    }), "The recurring NPC assignment has no attempt scheduled");
    return *assignment;
}

void awaitCareerNpcExecution(Tour &t, const CareerNpcAssignment &assignment) {
    const auto &state = *t.session.state();
    t.until([&] {
        const auto person = std::ranges::find(state.npcWorld->people, assignment.investigator, &SessionNpcPerson::person);
        return std::ranges::find(person->missions, assignment.mission.id, &SessionMission::id) == person->missions.end();
    }, "The scheduled attempt did not consume the recurring NPC job");
}

bool hasCareerNpcConnection(const SessionState &state, PersonId investigator, std::string_view address, std::uint32_t since) {
    const auto *computer = state.findComputer(address);
    const auto &name = state.findPerson(investigator)->name;
    return computer && computer->logs && std::ranges::any_of(computer->logs->entries(), [&](const auto &pair) {
        return pair.original && pair.visible == pair.original && pair.original->type == 2 &&
               pair.original->owner == name && pair.original->date >= since;
    });
}

void followCareerNpcFiles(Tour &t) {
    const auto &state = *t.session.state();
    const auto bank = [&](const SessionMission &mission) -> const FileBank & {
        const auto *host = state.findHost(mission.target);
        require(host && host->files, "The NPC file assignment has no target bank");
        return *host->files;
    };
    const auto hasFiles = [](const FileBank &files) {
        return std::ranges::any_of(files.entries(), [](const auto &file) { return file.has_value(); });
    };

    const auto theft = awaitCareerNpcAssignment(t, [](const SessionMission &mission) {
        return mission.type == 1 && mission.data == "ALL";
    });
    const auto original = bank(theft.mission);
    const auto assigned = state.date;
    require(hasFiles(original), "The NPC theft did not start with any target files");
    awaitCareerNpcExecution(t, theft);
    require(bank(theft.mission) == original &&
                hasCareerNpcConnection(state, theft.investigator, theft.mission.target, assigned),
            "NPC ALL theft failed to connect or changed the target file bank");

    const auto deletion = awaitCareerNpcAssignment(t, [](const SessionMission &mission) {
        return mission.type == 2 && mission.data == "ALL";
    });
    require(hasFiles(bank(deletion.mission)), "The NPC deletion did not start with any target files");
    awaitCareerNpcExecution(t, deletion);
    const auto &formatted = bank(deletion.mission);
    require(formatted.formatted() && !hasFiles(formatted), "NPC ALL deletion did not format the target file bank");
    std::cout << "Recurring NPC ALL theft kept its target files and ALL deletion formatted its target bank\n";
}

void followCareerNpcShutdown(Tour &t) {
    const auto &state = *t.session.state();
    const auto shutdown = awaitCareerNpcAssignment(t, [](const SessionMission &mission) { return mission.type == 8; });
    const auto &address = shutdown.mission.data;
    const auto *target = state.findComputer(address);
    require(target && target->running, "The recurring NPC shutdown did not start with a running target");
    const auto assigned = state.date;
    awaitCareerNpcExecution(t, shutdown);
    require(!state.findComputer(address)->running && hasCareerNpcConnection(state, shutdown.investigator, address, assigned),
            "The recurring NPC attempt failed to connect and stop its target");
    std::cout << "A recurring NPC shutdown took its running target offline\n";
}

void followCareerNpcTransfer(Tour &t) {
    const auto &state = *t.session.state();
    const auto transfer = awaitCareerNpcAssignment(t, [&](const SessionMission &mission) {
        if (mission.type != 7 || !mission.accountChange) return false;
        const auto &objective = *mission.accountChange;
        if (objective.source == objective.destination || objective.amount <= 0) return false;
        const auto source = state.financialAccount(objective.source);
        return source && source->balance >= objective.amount && state.financialAccount(objective.destination);
    });
    const auto &objective = *transfer.mission.accountChange;
    const auto source = state.financialAccount(objective.source);
    const auto destination = state.financialAccount(objective.destination);

    const auto actor = state.findPerson(transfer.investigator)->name;
    const auto assigned = state.date;
    const auto amount = std::uint32_t(objective.amount);
    const auto debit = std::bit_cast<std::int32_t>(std::uint32_t(source->balance) - amount);
    const auto credit = std::bit_cast<std::int32_t>(std::uint32_t(destination->balance) + amount);
    awaitCareerNpcExecution(t, transfer);
    const auto debited = state.financialAccount(objective.source);
    const auto credited = state.financialAccount(objective.destination);
    require(debited && debited->balance == debit && credited && credited->balance == credit &&
                hasCareerTransferReceipts(state, objective, actor, assigned),
            "The recurring NPC transfer did not publish its debit, credit and both receipts");
    std::cout << "A recurring NPC bank transfer moved the assigned amount and wrote both account receipts\n";
}

void reopenExperiencedCareer(Tour &t, const fs::path &home, const std::string &restoredHash) {
    auto &state = *t.session.state();
    require(state.uplinkRating == 7, "Reopening lost the earned Experienced rank");
    const auto expected = showCareerPayment(t, home, restoredHash);
    const auto id = expected.at("investigation").get<std::uint32_t>();
    const auto pending = [&] {
        return std::ranges::find_if(state.missionBoard->offers, [&](const auto &offer) { return offer.mission.id == id; });
    };
    const auto offer = pending();
    require(offer != state.missionBoard->offers.end() && offer->mission.type == 6 &&
                offer->mission.npcPriority && offer->mission.traceHacker == "PLAYER",
            "Reopening lost the priority investigation of the paid transfer");
    const auto bank = offer->mission.target;
    const auto bankLogs = [&]() -> const auto & {
        const auto *computer = state.findComputer(bank);
        require(computer && computer->logs, "The investigation lost its source bank's access logs");
        return computer->logs->entries();
    };
    const auto investigating = [&] {
        return std::ranges::find_if(state.npcWorld->people, [&](const auto &person) {
            return std::ranges::find(person.missions, id, &SessionMission::id) != person.missions.end();
        });
    };
    const auto firstAttemptEvent = state.worldSchedule->nextSequence;
    state.speed = 4;
    t.until([&] { return investigating() != state.npcWorld->people.end(); },
            "The scheduled NPC dispatch did not take the priority investigation", 10000);
    require(pending() == state.missionBoard->offers.end(), "NPC uptake left the assigned investigation on the board");
    const auto investigator = investigating();
    require(investigator->missions.front().id == id, "The priority investigation is not the investigator's first job");
    const auto name = state.findPerson(investigator->person)->name;
    require(std::ranges::any_of(state.worldSchedule->events, [&](const auto &event) {
        return event.sequence >= firstAttemptEvent && isNpcAttemptEvent(event) &&
               npcAttemptInvestigator(event) == name && event.date > state.date;
    }), "NPC uptake did not schedule the investigator's attempt");

    const auto *accounts = state.findFinancialBank(bank);
    require(accounts && !accounts->entries().empty(), "The investigation's bank has no customer account");
    const auto account = accounts->entries().front().number;
    const bool clockWasRunning = t.clockRuns;
    t.clockRuns = false;
    const auto evidenceDate = state.date;
    connectFinancialBank(t, bank);
    t.click("menuscreentext 2 2 " + bank);
    t.click("useridscreen_name");
    t.text(std::to_string(account));
    const auto breaker = t.launch("Password_Breaker", 4);
    t.click("useridscreen_image");
    require(t.session.security()->progress.tracing, "The source bank did not start tracing the new connection");
    t.click("passwordbreaker_close " + std::to_string(breaker.instance));
    t.disconnect();
    t.clockRuns = clockWasRunning;

    const auto evidence = std::ranges::find_if(bankLogs(), [evidenceDate](const auto &pair) {
        return pair.visible && pair.original == pair.visible && pair.visible->date >= evidenceDate && pair.visible->owner == "PLAYER" &&
               pair.visible->type == 2 && pair.visible->suspicious != 0;
    });
    require(evidence != bankLogs().end(), "The investigator has no suspicious Player connection at the source bank");
    auto cleared = *evidence;
    cleared.visible->suspicious = 0;
    cleared.original->suspicious = 0;
    const auto firstNotice = state.mail->nextMessageId;
    const auto firstEvent = state.worldSchedule->nextSequence;
    t.until([&] { return investigating() == state.npcWorld->people.end(); },
            "The scheduled NPC attempt did not consume the priority investigation", 10000);
    require(std::ranges::find(bankLogs(), cleared) != bankLogs().end(),
            "The NPC did not clear both copies of the suspicious bank connection");
    require(state.missions.empty() && std::ranges::none_of(state.messages, [&](const auto &message) {
        return message.id >= firstNotice && message.subject.key == "hacker-elite:caught.warning.subject";
    }) && std::ranges::none_of(state.worldSchedule->events, [&](const auto &event) {
        return event.sequence >= firstEvent && ((event.legal && event.legal->name == "PLAYER") ||
                                                (event.seizure && event.seizure->name == "PLAYER"));
    }), "The exhausted trace unexpectedly published caught consequences");
    std::cout << "The NPC exhausted the paid transfer investigation and cleared the bank connection's suspicion\n";
    state.speed = 1;
    t.showOffer(awaitCareerOffer(t, 7));
    std::cout << "Experienced career reopened its transfer receipt and showed another live account-change offer\n";
    t.disconnect();
    state.speed = 4;
    followCareerNpcFiles(t);
    followCareerNpcShutdown(t);
    followCareerNpcTransfer(t);
    state.speed = 1;
    std::cout << "Starting further paid jobs from score " << state.mail->uplinkScore << std::endl;
    earnCareerRank(t, 8);
    require(state.uplinkRating == 8 && state.mail->uplinkScore >= 125,
            "The retained career did not earn Knowledgeable through completed jobs");
    t.click("hud_status");
    t.until([&] { return t.button("status_uplinkrating")->caption.find("Knowledgeable") != std::string::npos; },
            "Status did not show the earned Knowledgeable rank");
    t.click("hud_status");
    const auto checkpoint = home.parent_path() / "financial-career-default-knowledgeable-profiles";
    fs::copy(home, checkpoint, fs::copy_options::recursive | fs::copy_options::overwrite_existing);
    t.desktop.storeState();
    t.session.save(SessionStorage(checkpoint), *t.shared.content);
    std::ofstream out(checkpoint / "career.json");
    out << Json{{"record_sha256", recordHash(state, *t.shared.content)}, {"score", state.mail->uplinkScore}};
    out.close();
    require(!out.fail(), "Cannot save the Knowledgeable career checkpoint");
    std::cout << "Reached Knowledgeable at score " << state.mail->uplinkScore << std::endl;
}

void earnCareerRankWithTransfers(Tour &t, std::uint32_t rank, unsigned maxPayments) {
    const auto &state = *t.session.state();
    const auto funded = [&](const SessionMissionOffer &offer) {
        if (offer.mission.type != 7 || !offer.mission.accountChange ||
            offer.minimumRating > static_cast<int>(state.uplinkRating)) return false;
        const auto &objective = *offer.mission.accountChange;
        const auto source = state.financialAccount(objective.source);
        return objective.source != objective.destination && source && source->balance >= objective.amount &&
               state.financialAccount(objective.destination).has_value();
    };
    for (unsigned paid = 0; state.uplinkRating < rank && paid < maxPayments; ++paid) {
        const auto candidate = std::ranges::find_if(state.missionBoard->offers, funded);
        const auto work = candidate == state.missionBoard->offers.end() ? awaitCareerOffer(t, 7, funded) : *candidate;
        acceptCareerOffer(t, work);
        const auto &job = work.mission;
        transferAccountChange(t, job, job.accountChange->amount);
        const auto score = state.mail->uplinkScore;
        const auto balance = state.account.balance;
        t.submit(job.id);
        require(state.mail->uplinkScore == score + static_cast<std::int32_t>(job.difficulty) &&
                    state.account.balance == balance + job.payment,
                "The paid transfer did not advance the career score and balance");
        t.clearOldMail();
        std::cout << "Career transfer paid at score " << state.mail->uplinkScore << std::endl;
    }
}

void reopenKnowledgeableCareer(Tour &t, const fs::path &home, const std::string &restoredHash) {
    auto &state = *t.session.state();
    Json expected;
    std::ifstream(home / "career.json") >> expected;
    require(restoredHash == expected.at("record_sha256").get<std::string>() && state.uplinkRating == 8 &&
                state.mail->uplinkScore == expected.at("score") && state.missions.empty(),
            "Reopening changed the Knowledgeable rank or world");

    const auto firstOffer = state.missionBoard->nextMissionId;
    const auto visibleRemoveUser = [&](const SessionMissionOffer &offer) {
        return offer.mission.id >= firstOffer && offer.mission.type == 10 && offer.minimumRating <= 8;
    };
    const std::set<std::uint32_t> ordinaryKinds{3, 4, 7, 8, 10};
    std::set<std::uint32_t> observed;
    state.speed = 4;
    t.until([&] {
        require(state.uplinkRating == 8, "The career changed rank during the Knowledgeable offer check");
        for (const auto &offer : state.missionBoard->offers) {
            const auto &mission = offer.mission;
            if (mission.id < firstOffer || mission.type == 6) continue;
            require(ordinaryKinds.contains(mission.type), "Knowledgeable generated a job outside its native offer mix");
            observed.insert(mission.type);
        }
        return observed.contains(7) && observed.contains(8) &&
               std::ranges::any_of(state.missionBoard->offers, visibleRemoveUser);
    }, "The Knowledgeable board did not generate account-change, shutdown and visible remove-user jobs", 2400);
    state.speed = 1;

    const auto offer = *std::ranges::find_if(state.missionBoard->offers, visibleRemoveUser);
    const auto &mission = offer.mission;
    require(mission.data != "PLAYER" && state.findActor(mission.data) && mission.target.empty() &&
                mission.links.empty() && mission.codes.empty(),
            "The generated remove-user job lost its person objective or included unrelated grants");
    t.showOffer(offer);
    std::cout << "Reopened Knowledgeable, observed its live offer mix and displayed a generated remove-user job\n";
    t.disconnect();

    earnCareerRankWithTransfers(t, 9, 8);
    require(state.uplinkRating == 9 && state.mail->uplinkScore >= 160, "Paid transfers did not earn Uber-Skilled");
    t.click("hud_status");
    t.until([&] { return t.button("status_uplinkrating")->caption.find("Uber-Skilled") != std::string::npos; },
            "Status did not show the earned Uber-Skilled rank");
    t.click("hud_status");
    const auto framing = awaitCareerOffer(t, 5);
    require(framing.mission.frameUserCrime && framing.minimumRating == 9,
            "The generated framing offer lost its objective or viewing rank");
    t.showOffer(framing);
    t.disconnect();

    const auto checkpoint = home.parent_path() / "financial-career-default-uberskilled-profiles";
    fs::copy(home, checkpoint, fs::copy_options::recursive | fs::copy_options::overwrite_existing);
    t.desktop.storeState();
    t.session.save(SessionStorage(checkpoint), *t.shared.content);
    std::ofstream out(checkpoint / "career.json");
    out << Json{{"record_sha256", recordHash(state, *t.shared.content)}, {"score", state.mail->uplinkScore},
                {"offer", framing.mission.id}};
    out.close();
    require(!out.fail(), "Cannot save the Uber-Skilled career checkpoint");
    std::cout << "Earned Uber-Skilled and displayed a new framing offer\n";
}

void reopenUberSkilledCareer(Tour &t, const fs::path &home, const std::string &restoredHash) {
    auto &state = *t.session.state();
    Json expected;
    std::ifstream(home / "career.json") >> expected;
    require(restoredHash == expected.at("record_sha256").get<std::string>() && state.uplinkRating == 9 &&
                state.mail->uplinkScore == expected.at("score") && state.missions.empty(),
            "Reopening changed the Uber-Skilled rank or world");
    const auto &offers = state.missionBoard->offers;
    const auto framing = std::ranges::find(offers, expected.at("offer").get<std::uint32_t>(),
                                          [](const auto &offer) { return offer.mission.id; });
    require(framing != offers.end() && framing->mission.type == 5 && framing->mission.frameUserCrime,
            "Reopening lost the generated framing offer");
    const auto offer = *framing;
    t.showOffer(offer);
    std::cout << "Reopened Uber-Skilled and displayed the same framing offer\n";
    t.disconnect();

    earnCareerRankWithTransfers(t, 10, 12);
    require(state.uplinkRating == 10 && state.mail->uplinkScore >= 220, "Paid transfers did not earn Professional");
    t.click("hud_status");
    t.until([&] { return t.button("status_uplinkrating")->caption.find("Professional") != std::string::npos; },
            "Status did not show the earned Professional rank");
    t.click("hud_status");

    const auto firstOffer = state.missionBoard->nextMissionId;
    const std::set<std::uint32_t> ordinaryKinds{5, 7, 8, 10};
    std::set<std::uint32_t> observed;
    state.speed = 4;
    t.until([&] {
        require(state.uplinkRating == 10, "The career changed rank during the Professional offer check");
        for (const auto &entry : state.missionBoard->offers) {
            const auto &mission = entry.mission;
            if (mission.id < firstOffer || mission.type == 6) continue;
            require(ordinaryKinds.contains(mission.type), "Professional generated a job outside its native offer mix");
            observed.insert(mission.type);
        }
        return observed.contains(5) && observed.contains(7) && observed.contains(10);
    }, "The Professional board missed a recurring family");
    state.speed = 1;

    const auto checkpoint = home.parent_path() / "financial-career-default-professional-profiles";
    fs::copy(home, checkpoint, fs::copy_options::recursive | fs::copy_options::overwrite_existing);
    t.desktop.storeState();
    t.session.save(SessionStorage(checkpoint), *t.shared.content);
    std::ofstream out(checkpoint / "career.json");
    out << Json{{"record_sha256", recordHash(state, *t.shared.content)}, {"score", state.mail->uplinkScore}};
    out.close();
    require(!out.fail(), "Cannot save the Professional career checkpoint");
    std::cout << "Earned Professional and checked its live offer mix\n";
}

void reopenProfessionalCareer(Tour &t, const fs::path &home, const std::string &restoredHash) {
    const auto &state = *t.session.state();
    Json expected;
    std::ifstream(home / "career.json") >> expected;
    require(restoredHash == expected.at("record_sha256").get<std::string>() && state.uplinkRating == 10 &&
                state.mail->uplinkScore == expected.at("score") && state.missions.empty(),
            "Reopening changed the Professional rank or world");
    t.click("hud_status");
    t.until([&] { return t.button("status_uplinkrating")->caption.find("Professional") != std::string::npos; },
            "Status did not show the saved Professional rank");
    std::cout << "Reopened the earned Professional career\n";
    t.click("hud_status");
    earnCareerRankWithTransfers(t, 11, 16);
    auto &live = *t.session.state();
    require(live.uplinkRating == 11 && live.mail->uplinkScore >= 300, "Paid transfers did not earn Elite");
    t.click("hud_status");
    t.until([&] { return t.button("status_uplinkrating")->caption.find("Elite") != std::string::npos; },
            "Status did not show the earned Elite rank");
    t.click("hud_status");
    const auto firstOffer = live.missionBoard->nextMissionId;
    const std::set<std::uint32_t> ordinaryKinds{1, 2, 3, 4, 5, 7, 8, 10};
    std::set<std::uint32_t> observed;
    live.speed = 4;
    t.until([&] {
        require(live.uplinkRating == 11, "The career changed rank during the Elite offer check");
        for (const auto &entry : live.missionBoard->offers) {
            const auto &mission = entry.mission;
            if (mission.id < firstOffer || mission.type == 6) continue;
            require(ordinaryKinds.contains(mission.type), "Elite generated an offer outside its native offer mix");
            observed.insert(mission.type);
        }
        return !observed.empty() && *observed.begin() <= 4 && observed.contains(5) && observed.contains(7) &&
            observed.contains(8) && observed.contains(10);
    }, "The Elite board missed a recurring family", 4000);
    live.speed = 1;
    const auto checkpoint = home.parent_path() / "financial-career-default-elite-profiles";
    fs::copy(home, checkpoint, fs::copy_options::recursive | fs::copy_options::overwrite_existing);
    t.desktop.storeState();
    t.session.save(SessionStorage(checkpoint), *t.shared.content);
    std::ofstream out(checkpoint / "career.json");
    out << Json{{"record_sha256", recordHash(live, *t.shared.content)}, {"score", live.mail->uplinkScore}};
    out.close();
    require(!out.fail(), "Cannot save the Elite career checkpoint");
    std::cout << "Earned Elite and checked its live offer mix" << std::endl;
}

void reopenEliteCareer(Tour &t, const fs::path &home, const std::string &restoredHash) {
    const auto &state = *t.session.state();
    Json expected;
    std::ifstream(home / "career.json") >> expected;
    require(restoredHash == expected.at("record_sha256").get<std::string>() && state.uplinkRating == 11 &&
                state.mail->uplinkScore == expected.at("score") && state.missions.empty(),
            "Reopening changed the Elite rank or world");
    t.click("hud_status");
    t.until([&] { return t.button("status_uplinkrating")->caption.find("Elite") != std::string::npos; },
            "Status did not show the saved Elite rank");
    std::cout << "Reopened the earned Elite career\n";
    t.click("hud_status");
    t.useSavedCareerRoute = true;
    earnCareerRankWithTransfers(t, 12, 20);
    require(state.uplinkRating == 12 && state.mail->uplinkScore >= 400, "Paid transfers did not earn Mage");
    t.click("hud_status");
    t.until([&] { return t.button("status_uplinkrating")->caption.find("Mage") != std::string::npos; },
            "Status did not show the earned Mage rank");
    t.click("hud_status");
    const auto checkpoint = home.parent_path() / "financial-career-default-mage-profiles";
    fs::copy(home, checkpoint, fs::copy_options::recursive | fs::copy_options::overwrite_existing);
    t.desktop.storeState();
    t.session.save(SessionStorage(checkpoint), *t.shared.content);
    std::ofstream out(checkpoint / "career.json");
    out << Json{{"record_sha256", recordHash(state, *t.shared.content)}, {"score", state.mail->uplinkScore}};
    out.close();
    require(!out.fail(), "Cannot save the Mage career checkpoint");
    std::cout << "Earned Mage and retained the live career" << std::endl;
}

constexpr std::string_view careerAdvancePrefix = "advance-";

auto upperCareerRankForMode(std::string_view mode) {
    if (mode.starts_with(careerAdvancePrefix))
        mode.remove_prefix(careerAdvancePrefix.size());
    return std::ranges::find(upperCareerRanks, mode, &UpperCareerRank::checkpoint);
}

void checkUpperCareerRank(Tour &t, const UpperCareerRank &rank) {
    const auto &state = *t.session.state();
    const auto label = std::string(rank.label);
    require(state.uplinkRating == rank.rating && state.mail->uplinkScore >= rank.minimumScore,
            "Paid career did not reach " + label);
    t.click("hud_status");
    t.until([&] { return t.button("status_uplinkrating")->caption.ends_with(rank.label); },
            "Status did not show the earned upper rank");
    t.click("hud_status");
}

void reopenUpperCareer(Tour &t, const fs::path &home, const std::string &restoredHash,
                       const UpperCareerRank &rank) {
    const auto &state = *t.session.state();
    Json expected;
    std::ifstream(home / "career.json") >> expected;
    require(restoredHash == expected.at("record_sha256").get<std::string>() &&
                state.mail->uplinkScore == expected.at("score") && state.missions.empty(),
            "Reopening changed the upper-rank world");
    checkUpperCareerRank(t, rank);
    std::cout << "Reopened the earned " << rank.label << " career" << std::endl;
}

void advanceUpperCareer(Tour &t, const fs::path &home, const UpperCareerRank &rank) {
    auto &state = *t.session.state();
    const auto checkpoint = home.parent_path() /
        ("financial-career-default-" + std::string(rank.checkpoint) + "-profiles");
    t.useSavedCareerRoute = true;
    t.savedCareerRoute = state.savedRoute.size() > Tour::longRouteRelays + 1;
    const auto maximumPayments = static_cast<unsigned>(rank.minimumScore - state.mail->uplinkScore);
    earnCareerRankWithTransfers(t, rank.rating, maximumPayments);
    checkUpperCareerRank(t, rank);
    fs::copy(home, checkpoint, fs::copy_options::recursive | fs::copy_options::overwrite_existing);
    t.desktop.storeState();
    t.session.save(SessionStorage(checkpoint), *t.shared.content);
    std::ofstream out(checkpoint / "career.json");
    out << Json{{"record_sha256", recordHash(state, *t.shared.content)}, {"score", state.mail->uplinkScore}};
    out.close();
    require(!out.fail(), "Cannot save the earned upper-rank career");
    std::cout << "Earned " << rank.label << " at score " << state.mail->uplinkScore << std::endl;
}

void removeComputerJourney(const fs::path &root,const fs::path &data,const fs::path &base,const fs::path &font,
                           const std::string &scenario,std::string_view mode) {
    const bool play=mode=="journey",custom=scenario.ends_with("custom"),probe=mode=="probe";
    require(play || probe || mode=="assigned" || mode=="offline" || mode=="queued" || mode=="paid","Unknown remove-computer mode");
    check(SDL_Init(SDL_INIT_VIDEO));struct Quit{~Quit(){SDL_Quit();}}quit;
    Json test;std::ifstream(root/(scenario+".json"))>>test;
    const auto home=root/(scenario+((play || probe)?"":"-"+std::string(mode))+"-profiles");fs::create_directories(home);
    std::vector<std::string> args{"test","--login","macos",utf8(root),utf8(data),utf8(base),"--profiles",utf8(home),
        "--fallback",utf8(font),"--pack",utf8(root/(custom?"remove-custom":"remove-parent"))};
    std::vector<char*> argv;for(auto &a:args)argv.push_back(a.data());
    auto shared=loadCatalogLogin(int(argv.size()),argv.data(),1);const auto &content=*shared->content;
    constexpr auto phone="10.20.30.44",directorPhone="10.20.30.45";
    OnboardingProfile profile;GameSession session;
    if(play || probe) {
        profile={{"Agent","remove-journey-private-key"},{3,true},OnboardingProfile::Stage::GatewaySelected,captureOnboardingIdentity(content)};
        require(shared->onboarding->create(profile).succeeded() && shared->onboarding->complete(profile).succeeded(),"Cannot create remove-computer profile");
        profile.stage=OnboardingProfile::Stage::GatewayConnected;
        auto opening=prepareSession(*shared->sessions,content,profile,[&](ScriptCancellation token) {
            auto s=createSession(content,profile,{594,315,std::vector<std::uint8_t>(594*315*4,255)},SessionRandom(12345),token);
            Test::addFinancialMarketWorld(s);
            s.companyWorld->companies.push_back({"Government",{},{},0,0,0,0,false,"Unlisted","Unlisted"});
            s.companyWorld->computers.push_back({"458.615.48.651","InterNIC","Government",{0,15,3,{}},0,true,true,{}});
            std::ranges::find(s.hosts,"458.615.48.651",&SessionHost::address)->targetable=false;
            s.initializedWorld->roles.emplace(InitializedComputerRole::InterNic,"458.615.48.651");
            s.companyWorld->companies[0].administrator="Speaker";s.companyWorld->companies[0].managingDirector="Director";
            for(unsigned i=0;i<2;++i) {
                auto &person=s.population->people[i];person.name=i?"Speaker":"Director";person.phone=i?phone:directorPhone;
                person.voice=i;
                s.companyWorld->companies.push_back({person.name,{},{},0,0,0,0,false,"Unlisted","Unlisted"});
                s.companyWorld->computers.push_back({person.phone,person.name+" phone",person.name,{32,0,1,{}},0,true,true,{}});
                auto host=*s.findHost(Test::companyPublic);host.address=person.phone;host.display=0;host.listed=false;
                host.location={300+int(i)*80,100};host.targetable=false;s.hosts.push_back(std::move(host));
            }
            s.npcWorld=SessionNpcWorld{0,{{7,0,{},{},{}},{9,0,{},{},{}}}};
            s.gateway.definitionValue=0;s.gateway.memory=128;FileBank tools(128);
            for(const auto &file:std::array{FileData{"Password_Breaker",2,2,0,0,1,4},FileData{"Proxy_Disable",2,3,0,0,5,3},
                FileData{"Firewall_Disable",2,3,0,0,5,3},FileData{"Voice_Analyser",2,5,0,0,2,10}})
                require(tools.insert(file).has_value(),"Cannot install remove-computer tools");
            s.gateway.files=std::move(tools);s.missions.clear();s.generation=0;
            s.uplinkRating=s.creditRating=10;s.mail->uplinkScore=220;s.mail->neuromancerScore=0;s.neuromancerRating=5;
            s.progress=SessionProgress{0,0,0};s.highSecurityHacks=0;s.playerConvictions=std::string{};
            return s;
        },{},nullptr,shared->resources->reader());session.publish(opening,content);
        auto &s=*session.state();s.bootComplete=true;s.speed=1;s.worldSchedule.emplace();s.worldSchedule->missionDueEnabled=false;
        s.worldSchedule->insertPack(s.date+3600, Test::basePackEvent("mission-generation"));
        for(const auto kind:{WorldEventKind::LoanInterest,WorldEventKind::OfferExpiry,WorldEventKind::SecurityReset,WorldEventKind::NpcMissionDispatch})
            s.worldSchedule->insertPack(s.date+(kind==WorldEventKind::SecurityReset?4500:10000000), Test::basePackEvent(worldEventKindName(kind)));
        s.loanInterestNext=s.date+10000000;s.worldNextUpdate=s.date;
        completeIsolatedMissionSchedule(s, content);
        if(probe){std::ofstream(root/(scenario+"-before.json"))<<theftState(s,content);return;}
    } else {
        require(shared->onboarding->load("Agent",profile).succeeded(),"Missing remove-computer checkpoint");
        auto opening=prepareSession(*shared->sessions,content,profile,{}, {},nullptr,shared->resources->reader());session.publish(opening,content);
        Json saved;std::ifstream(root/(scenario+"-"+std::string(mode)+"-checkpoint.json"))>>saved;
        const auto changes = Json::diff(saved, theftState(*session.state(), content));
        if (!changes.empty())
            throw std::runtime_error("Remove-computer opening changed " + changes.front().at("path").get<std::string>());
        require(!session.state()->connected && !session.remotePrincipal() && session.tasks()->snapshot().empty(),"Remove-computer restore retained transient work");
    }
    std::unique_ptr<SDL_Window,decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("Paid mainframe shutdown",1024,768,0),SDL_DestroyWindow);check(bool(window));
    std::unique_ptr<SDL_Renderer,decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(),nullptr),SDL_DestroyRenderer);check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(),1024,768,SDL_LOGICAL_PRESENTATION_LETTERBOX));
    const auto capture=std::getenv("HE_MISSION_CAPTURE");
    Tour t{*renderer,*shared,session,capture?fs::path(capture)/scenario/std::string(mode):fs::path{},false};auto &state=*session.state();
    const auto due=[&](WorldEventKind kind) {
        const auto event=std::ranges::find_if(state.worldSchedule->events, Test::matchesScheduledEvent(kind));
        require(event!=state.worldSchedule->events.end(),"Remove-computer schedule lost an event");return event->date;
    };
    std::unique_ptr<SessionStorage> replay;
    const auto checkpoint=[&](std::string phase) {
        t.desktop.storeState();
        if(!play) {
            if(!replay){const auto output=root/(scenario+"-"+std::string(mode)+"-output");fs::copy(home,output,fs::copy_options::recursive);replay=std::make_unique<SessionStorage>(output);}
            session.save(*replay,content);return;
        }
        session.save(*shared->sessions,content);fs::copy(home,root/(scenario+"-"+phase+"-profiles"),fs::copy_options::recursive);
        std::ofstream(root/(scenario+"-"+phase+"-checkpoint.json"))<<theftState(state,content);
    };
    SessionMission mission;Json expected;
    if(play) {
        t.internal();t.click("menuscreentext 1 4 128.185.0.8");t.wait(10);
        state.randomSeed=test.at("seed").get<std::uint32_t>();state.date=due(WorldEventKind::MissionGeneration)+1;t.frame(1001);
        require(state.missionBoard->offers.size()==1,"Native kind-8 event did not create one offer");const auto offer=state.missionBoard->offers.front();mission=offer.mission;
        require(mission.type==8 && mission.payment==test.at("payment") && mission.target==test.at("target").get<std::string>() && state.randomSeed==test.at("rng").get<std::uint32_t>() &&
            mission.links==std::vector<std::string>{mission.target} && mission.codes.empty(),"Generated remove-computer terms or constructor RNG differ");
        t.showOffer(offer);t.capture("remove-board");const auto admissionBalance=state.account.balance;
        if(custom) {
            t.click("bbs_contact");t.click("contact_question 4");
            t.until([&]{return state.missionBoard->offers.front().mission.paymentStatus==1;},"Half-upfront negotiation did not change native terms");
            t.click("contact_question 6");t.wait(12);mission=state.missions.front();t.disconnect();
        } else {t.click("bbs_accept");t.wait(12);t.disconnect();}
        require(state.missions.size()==1 && mission.paymentStatus==(custom?1:0) &&
            state.account.balance==admissionBalance+(custom?mission.payment/2:0),"Remove-computer admission lost its negotiated assignment or advance");
        expected={{"mission",mission.id},{"target",mission.target},{"balance",state.account.balance},{"score",state.mail->uplinkScore},
            {"neuro",state.mail->neuromancerScore},{"payment",mission.payment},{"difficulty",mission.difficulty}};
        std::ofstream(root/(scenario+"-expected.json"))<<expected;checkpoint("assigned");
    } else {
        std::ifstream(root/(scenario+"-expected.json"))>>expected;
        if(mode!="paid"){require(state.missions.size()==1,"Saved remove-computer assignment missing");mission=state.missions.front();}
    }
    const auto target=expected.at("target").get<std::string>();
    const auto dispatch=[&] {state.date=std::max(state.date,state.worldNextUpdate)+1;t.frame(1001);};
    const auto retry=[&] {
        const auto before=state.account.balance;const auto next=state.mail->nextMessageId;
        t.submit(mission.id,{},Tour::Submission::Queued);dispatch();
        require(state.missions.size()==1 && state.account.balance==before && state.mail->pending.empty() &&
            state.mail->uplinkScore==expected.at("score") && state.mail->neuromancerScore==expected.at("neuro"),"No-news claim changed reward or assignment");
        const auto response=std::ranges::find_if(state.messages,[&](const auto &m){return m.id>=next && m.subject.key=="hacker-elite:mail.incomplete.subject";});
        require(response!=state.messages.end(),"No-news claim omitted its retry mail");
        t.click("hud_message "+std::to_string(response-state.messages.begin()));
        const auto body=formatSessionText(content,"en",response->body);t.until([&]{return t.button("email_body box")->caption==body;},"No-news retry did not reach the UI");
        t.capture("remove-awaiting-news");t.click("email_close");
    };
    if(play || mode=="assigned") {
        t.assignedBrief(mission,"remove-assigned");retry();
        t.connect("458.615.48.651");t.key(SDLK_RETURN);t.wait(12);t.click("menuscreentext 0 2 458.615.48.651");
        int publicRow=-1;for(int i=0;i<33;++i)if(t.button("linksscreen_link "+std::to_string(i))->caption==Test::companyPublic)publicRow=i;
        require(publicRow>=0,"InterNIC directory did not list the target company's public server");
        t.click("linksscreen_addlink "+std::to_string(publicRow));t.capture("remove-directory");t.click("linksscreen_close");t.disconnect();
        t.click("worldmap_smallmap");t.wait(12);if(state.route.size()>1)t.click("worldmap_cancel");
        t.click("worldmap "+std::string(Test::companyPublic));t.click("worldmap_connect");
        t.until([&]{return state.connected && t.desktop.buttons().get("messagescreen_click 1 "+std::string(Test::companyPublic));},"Company public discovery did not connect");
        t.key(SDLK_RETURN);t.click("companyscreen_adminadd");t.capture("remove-company-contact");t.disconnect();
        performMainframeShutdown(t, {target, Test::companyPublic, phone, "Speaker"}, Tour::Route::Direct, custom);
        require(state.news->empty(), "Console shutdown invented immediate news");
        checkpoint("offline");
    }
    if(play || mode=="assigned" || mode=="offline") {
        require(!state.findComputer(target)->running && state.news->empty(),"Saved offline checkpoint lost its pending destruction facts");retry();
        state.date=due(WorldEventKind::SecurityReset)+1;t.frame(1001);
        require(state.findComputer(target)->running && state.news && state.news->size()==1 && state.news->front().type==(custom?5:6) &&
            state.news->front().data1==target,"Scheduled recovery did not publish the actual full/partial target news");
        t.submit(mission.id,{},Tour::Submission::Queued);checkpoint("queued");
    }
    const auto reward=custom?expected.at("payment").get<int>()/2/2:expected.at("payment").get<int>();
    if(mode!="paid") {
        dispatch();require(state.missions.empty() && state.mail->pending.empty() && state.account.balance==expected.at("balance").get<int>()+reward &&
            state.mail->uplinkScore==expected.at("score").get<int>()+expected.at("difficulty").get<int>() &&
            state.mail->neuromancerScore==expected.at("neuro").get<int>()+30 && state.progress->systemsDestroyed==(custom?0:1),
            "Remove-computer settlement lost partial/upfront arithmetic, rewards or destruction tracking");
        checkpoint("paid");
    }
    const auto reply=std::ranges::find_if(state.messages,[](const auto &m){return m.subject.key=="hacker-elite:mail.completed.subject";});
    require(reply!=state.messages.end(),"Paid remove-computer mail missing");
    t.views({{"balance",state.account.balance},{"reward",custom?expected.at("payment").get<int>()/2/2:reward},
        {"reply_id",reply->id},{"contact",reply->sender},{"rank_name","Professional"},{"neuro_name","Neutral"}},"remove-paid-");
    Json result{{"paid",theftState(state,content)}};t.internal();t.click("menuscreentext 1 4 128.185.0.8");t.wait(10);
    unsigned generated=0;
    for(unsigned n=0;n<80 && generated<2;++n) {
        const auto previous=state.missionBoard->nextMissionId;const auto date=due(WorldEventKind::MissionGeneration);
        state.date=date+1;t.frame(1001);t.wait(12);
        require(due(WorldEventKind::MissionGeneration)==date+(custom?1800:43200),"Saved recurring shutdown cadence changed");
        for(const auto &offer:state.missionBoard->offers)if(offer.mission.id>=previous && offer.mission.type==8) {
            const auto next=offer;require(!custom || next.mission.payment==777,"Recurring custom shutdown lost its changed reward");
            t.showOffer(next);t.capture("remove-recurring");++generated;break;
        }
        result["boundaries"].push_back(theftState(state,content));
    }
    require(generated==2,"Saved recurring rules did not produce two further remove-computer offers");
    std::ofstream(root/(scenario+"-"+std::string(mode)+"-result.json"))<<result;
    std::cout<<scenario<<" "<<mode<<" earned mainframe access, actual shutdown, paid UI and recurrence passed\n";
}

void fineJourney(const fs::path &root,const fs::path &data,const fs::path &base,const fs::path &font,
                 const std::string &scenario,std::string_view mode) {
    require(mode == "journey" || mode == "restart" || mode == "unpaid" || mode == "unpaid-query" ||
                mode == "reselected" || mode == "reselected-paid" || mode == "unpaid-restart",
            "Unknown fine journey mode");
    check(SDL_Init(SDL_INIT_VIDEO));struct Quit {~Quit(){SDL_Quit();}} quit;
    const bool custom = scenario.ends_with("custom");
    const bool reselected = mode == "reselected" || mode == "reselected-paid";
    const bool unpaidResult = mode == "reselected" || mode == "unpaid-restart";
    const bool unpaidCheckpoint = mode == "unpaid" || mode == "unpaid-query";
    const bool restart = mode == "restart" || reselected || mode == "unpaid-restart";
    const bool additional = scenario.starts_with("fine-additional-");
    const bool abandon =
        scenario.starts_with("fine-abandon-") || scenario.starts_with("fine-additional-abandon-");
    const auto home=root/(scenario+"-profiles");fs::create_directories(home);
    std::vector<std::string> args{"test","--login","macos",utf8(root),utf8(data),utf8(base),"--profiles",utf8(home),
        "--fallback",utf8(font),"--pack",utf8(root/"fine-no-offers")};
    if(custom)args.insert(args.end(),{"--pack",utf8(root/"fine-custom")});
    if (reselected)
        args.insert(args.end(),
                    {"--pack", utf8(root / (unpaidResult ? "fine-payment-unpaid" : "fine-payment-paid"))});
    if(custom && mode=="unpaid")args.insert(args.end(),{"--pack",utf8(root/"fine-expiry-custom")});
    if (custom && mode == "unpaid" && abandon)
        args.insert(args.end(),{"--pack",utf8(root/"fine-abandon-custom")});
    std::vector<char*> argv;for(auto &arg:args)argv.push_back(arg.data());
    auto shared=loadCatalogLogin(int(argv.size()),argv.data(),1);
    const CompanyWorldSource source{[]{return Image{594,315,std::vector<std::uint8_t>(594*315*4,255)};},
        [&](std::string_view key){return shared->resources->read(key);}};
    OnboardingProfile profile;GameSession session;
    if(restart) {
        require(shared->onboarding->load("Agent",profile).succeeded(),"Missing fine profile");
        auto opening=prepareSession(*shared->sessions,*shared->content,profile,{}, {},&source,shared->resources->reader());
        session.publish(opening,*shared->content);
    } else {
        profile={{"Agent","fine-journey-private-key"},{3,true},OnboardingProfile::Stage::GatewaySelected,captureOnboardingIdentity(*shared->content)};
        require(shared->onboarding->create(profile).succeeded()&&shared->onboarding->complete(profile).succeeded(),"Cannot create fine profile");
        profile.stage=OnboardingProfile::Stage::GatewayConnected;
        auto opening=prepareSession(*shared->sessions,*shared->content,profile,[&](ScriptCancellation token){
            return createSession(*shared->content,profile,source.mask(),SessionRandom(12345),token);
        },{},&source,shared->resources->reader());session.publish(opening,*shared->content);
        auto &state=*session.state();state.bootComplete=true;state.speed=1;state.account.balance=20000;state.missions.clear();
        FileBank workspace(state.gateway.files.memory().size());
        for(const auto &file:state.gateway.files.entries())if(file&&file->data.title!="Tutorial")
            require(workspace.insert(file->data).has_value(),"Cannot retain fine software");
        require(workspace.insert({"Password_Breaker",2,2,0,0,1,4}).has_value(),"Cannot install fine Password Breaker");
        state.gateway.files=std::move(workspace);
        for(auto &event:state.worldSchedule->events)if(!isStatelessPackEvent(event, "hacker-elite", "mission-due-check"))event.date=state.date+1000000;
        state.loanInterestNext=state.date+1000000;
        std::ranges::sort(state.worldSchedule->events,[](const auto &a,const auto &b){return a.date!=b.date?a.date<b.date:a.sequence<b.sequence;});
        const auto target=std::ranges::find_if(state.companyWorld->computers,[](const auto &c){return c.security.type==2&&c.security.action==5&&c.company!="Uplink";});
        require(target!=state.companyWorld->computers.end(),"Fine journey has no ordinary target");
        if(std::ranges::find(state.links,target->address)==state.links.end())state.links.push_back(target->address);
        if (additional) {
            const auto bank = std::ranges::find_if(
                state.financial->banks, [&](const auto &value) { return value.host != state.account.bank; });
            require(bank != state.financial->banks.end() && !bank->accounts.find(-17),
                    "Missing additional fine payer bank");
            const auto cursor = bank->accounts.previousNumber();
            auto accounts = FinancialBank::restore(bank->accounts.entries(), 0);
            accounts.insert({-17, PlayerFinancialAccount{unpaidCheckpoint ? 17000 : 20000, 0, {}}});
            bank->accounts = FinancialBank::restore(accounts.entries(), cursor);
            std::ranges::find(state.companyWorld->computers, bank->host, &SessionComputer::address)
                ->records.insertSorted({{"Name", "-17"},
                                        {"Account Number", "-17"},
                                        {"Password", profile.registration.password},
                                        {"Security", "3"}},
                                       "Name");
            state.financial->playerAccounts->push_back({bank->host, -17});
            state.validate(*shared->content);
            session.save(*shared->sessions, *shared->content);
            auto restored = prepareSession(*shared->sessions, *shared->content, profile, {}, {}, &source,
                                           shared->resources->reader());
            session.publish(restored, *shared->content);
        }
    }
    Json expected;
    const auto checkpoint=root/(scenario+"-checkpoint.json");
    if(restart) {std::ifstream(checkpoint)>>expected;require(theftState(*session.state(),*shared->content)==expected.at("state"),"Fine opening changed saved receipts or assignment");}
    std::unique_ptr<SDL_Window,decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("Fine payment",1024,768,0),SDL_DestroyWindow);check(bool(window));
    std::unique_ptr<SDL_Renderer,decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(),nullptr),SDL_DestroyRenderer);check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(),1024,768,SDL_LOGICAL_PRESENTATION_LETTERBOX));
    Tour t{*renderer,*shared,session,{},false};auto &state=*session.state();
    SessionMission fine;
    if(!restart) {
        const auto target=std::ranges::find_if(state.companyWorld->computers,[](const auto &c){return c.security.type==2&&c.security.action==5&&c.company!="Uplink";});
        require(target!=state.companyWorld->computers.end(),"Fine journey has no ordinary target");
        const auto address=target->address;
        t.connect(address);
        const auto password=target->accounts().front().password;
        const auto breaker=t.launch("Password_Breaker",4);t.click("useridscreen_image");
        t.until([&]{return t.button("useridscreen_name")->caption=="admin"&&t.button("useridscreen_code")->caption==password;},
            "Fine target password discovery did not finish");
        if(session.passwordBreaker(breaker))t.click("passwordbreaker_close "+std::to_string(breaker.instance));
        t.click("useridscreen_proceed");t.wait(12);
        require(session.remotePrincipal()&&session.permitsRemote(RemoteOperation::ListFiles),"Fine target login did not grant ordinary access");
        require(session.security()&&session.security()->progress.tracing,"Fine journey did not begin active tracing");
        const auto owner=std::ranges::find(state.companyWorld->companies,target->company,&SessionCompany::name);
        require(owner!=state.companyWorld->companies.end(),"Caught target has no employer");
        const auto amount=custom?777:(owner->size/10+1)*1000;
        for(unsigned hop=0;hop<8&&state.connected;++hop) {
            require(session.security()&&session.security()->progress.tracing,"Fine trace stopped before catching the Player");
            state.date=std::max(state.worldNextUpdate,session.security()->progress.deadline)+1;
            t.now+=2000;t.clockRuns=true;t.frame(1001);t.clockRuns=false;
        }
        require(!state.connected&&!session.remotePrincipal()&&!session.security(),"Caught fine did not retire the connection and authority");
        const auto caughtDate=state.date;
        const auto assigned=std::ranges::find(state.missions,20u,&SessionMission::type);
        require(assigned!=state.missions.end()&&assigned->fine&&assigned->fine->amount==amount&&
            assigned->fine->dueDate==((std::uint64_t(caughtDate)+604800)/86400)*86400,
            "Active tracing did not assign the selected amount and native due date");
        fine=*assigned;t.click("disconnectedscreen_click 0 127.0.0.1");t.wait(12);
        t.assignedBrief(fine,"fine-assigned");
        t.clockRuns=true;t.submit(fine.id,{},Tour::Submission::Retry);t.clockRuns=false;
        if (additional && unpaidCheckpoint) {
            const auto selected = state.financial->playerAccounts->back();
            t.click("hud_finance");
            t.wait(6);
            t.click("finance_account 1");
            t.click("hud_finance");
            require(!state.connected && state.account.bank == selected.bank &&
                        state.account.number == selected.number && state.account.balance == 17000,
                    "Unpaid fine checkpoint lost its selected additional account");
        }
        const auto balance=state.account.balance,score=state.mail->uplinkScore,neuro=state.mail->neuromancerScore;
        if (unpaidCheckpoint) {
            if (mode == "unpaid")
                t.click("hud_speed 0");
            session.save(*shared->sessions,*shared->content);
            Json captured{{"state", theftState(state, *shared->content)},
                          {"mission", fine.id},
                          {"amount", amount},
                          {"balance", balance},
                          {"score", score},
                          {"neuro", neuro}};
            if (additional)
                captured["total"] =
                    balance + state.financialAccount(state.financial->playerAccounts->front())->balance;
            std::ofstream(checkpoint) << captured.dump();
            std::cout<<scenario<<" earned unpaid fine checkpoint passed\n";
            return;
        }
        const auto currentAccount = state.account;
        const FinancialAccountReference current{state.account.bank, state.account.number};
        const auto from = additional ? state.financial->playerAccounts->back() : current;
        const auto payerBalance = state.financialAccount(from)->balance;
        const auto destination=state.financialAccount(fine.fine->destination);
        require(destination.has_value(),"Fine destination has no account");
        const auto destinationBalance=destination->balance;
        if (additional) {
            t.click("hud_finance");
            t.wait(6);
            t.click("finance_account 1");
            require(state.account.bank == from.bank && state.account.number == from.number &&
                        !state.connected,
                    "Finance failed to select the additional fine payer");
            t.click("finance_account 1");
            t.click("finance_account 0");
            require(state.account.bank == current.bank && state.account.number == current.number &&
                        t.desktop.buttons().get("dialler.number"),
                    "Fine payer dial did not retain its independent account");
            t.until([&] { return state.connected && !t.desktop.buttons().get("dialler.number"); },
                    "Additional fine payer dial did not finish");
            t.wait(12);
            t.click("hud_finance");
        } else {
            t.connect(from.bank);
            t.click("menuscreentext 2 2 " + from.bank);
            t.click("useridscreen_name");
            t.text(std::to_string(from.number));
            t.click("useridscreen_code");
            t.text(profile.registration.password);
            t.click("useridscreen_proceed");
            t.wait(12);
        }
        require(session.remoteBankAccount() && session.remoteBankAccount()->reference == from,
                "Fine payer did not reach its captured customer management");
        t.click("bank_option2");t.wait(12);
        const auto fill=[&](std::string_view id,const std::string &value){t.desktop.buttons().highlight(t.button(id));t.key(SDLK_ESCAPE);t.text(value);};
        fill("t_ip_value 0 0",fine.fine->destination.bank);fill("t_accno_value 0 0",std::to_string(fine.fine->destination.number));
        fill("amount_value 0 0",std::to_string(amount));t.click("transfer 10 -1 "+from.bank);t.wait(20);
        require(t.button("messagescreen_subtitle")->caption == "Transfer completed" &&
                    state.account.balance == balance - (additional ? 0 : amount) &&
                    (!additional || state.account == currentAccount) &&
                    state.financialAccount(from)->balance == payerBalance - amount &&
                    state.financialAccount(fine.fine->destination)->balance == destinationBalance + amount,
                "Fine transfer UI did not publish its actual debit and credit");
        t.key(SDLK_RETURN);t.wait(12);t.disconnect();
        require(std::ranges::find(state.missions,fine.id,&SessionMission::id)!=state.missions.end(),"Transfer removed a fine before confirmation");
        const auto *destinationBank = state.findFinancialBank(fine.fine->destination.bank);
        const auto *destinationAccount = destinationBank->find(fine.fine->destination.number);
        const auto &receiptBank = std::get<OwnedFinancialAccount>(destinationAccount->value).logs;
        require(std::ranges::any_of(receiptBank.entries(),
                                    [&](const auto &pair) {
                                        return pair.original && pair.original->type == 7 &&
                                               pair.original->data[1] == std::to_string(amount) &&
                                               pair.original->data[2] == profile.registration.name;
                                    }),
                "Fine payment has no original incoming receipt from its actual payer");
        session.save(*shared->sessions,*shared->content);
        expected={{"state",theftState(state,*shared->content)},{"mission",fine.id},{"balance",state.account.balance},
            {"score",score},{"neuro",neuro},{"contact",fine.contact},{"amount",amount}};
        std::ofstream(checkpoint)<<expected.dump();
    } else {
        const auto found=std::ranges::find(state.missions,expected.at("mission").get<std::uint32_t>(),&SessionMission::id);
        require(found!=state.missions.end()&&found->fine,"Saved fine was lost before confirmation");fine=*found;
    }
    const auto missionsBeforeConfirmation = state.missions;
    const auto messagesBeforeConfirmation = state.messages.size();
    const auto accountsBeforeConfirmation = state.financial;
    const auto currentBeforeConfirmation = state.account;
    t.assignedBrief(fine, "fine-pending-confirmation");
    t.now += 2000;
    t.clockRuns = true;
    t.submit(fine.id, {}, unpaidResult ? Tour::Submission::Retry : Tour::Submission::Complete);
    t.clockRuns = false;
    require(state.account.balance==expected.at("balance")&&state.mail->uplinkScore==expected.at("score")&&
        state.mail->neuromancerScore==expected.at("neuro"),"Fine confirmation applied ordinary mission rewards or changed money");
    require(state.financial == accountsBeforeConfirmation && state.account == currentBeforeConfirmation,
            "Fine confirmation changed a bank account or its original history");
    if (unpaidResult)
        require(state.missions == missionsBeforeConfirmation,
                "Unpaid confirmation changed the captured assignment");
    t.click("hud_finance");t.wait(6);
    std::int64_t total = state.account.balance;
    if (additional) {
        total = 0;
        for (const auto &reference : *state.financial->playerAccounts)
            total += state.financialAccount(reference)->balance;
    }
    require(t.button("finance_balance")->caption == "Balance : " + std::to_string(total) + " credits",
            "Finance lost the captured account balances");
    t.click("hud_finance");
    const std::string subject = unpaidResult ? "Outstanding fine still not paid" : "Fine paid";
    const auto reply = std::find_if(
        state.messages.begin() + messagesBeforeConfirmation, state.messages.end(), [&](const auto &m) {
            return m.sender == fine.contact &&
                   formatSessionText(*shared->content, "en", m.subject) == subject;
        });
    require(reply != state.messages.end(), "Fine confirmation has no new mail for its selected outcome");
    t.click("hud_message "+std::to_string(reply-state.messages.begin()));
    const auto body=formatSessionText(*shared->content,"en",reply->body);
    t.until(
        [&] {
            return t.button("email_subject")->caption == "Subject : " + subject &&
                   t.button("email_body box")->caption == body;
        },
        "Fine confirmation did not reach the mail UI");
    t.click("email_close");
    Json result{{unpaidResult ? "unpaid" : "paid", theftState(state, *shared->content)}};
    for(unsigned boundary=0;boundary<2;++boundary) {
        const auto previous=std::ranges::find_if(state.worldSchedule->events, Test::matchesScheduledEvent(WorldEventKind::MissionDueCheck))->date;
        state.date=previous+1;t.now+=2000;t.clockRuns=true;t.frame(1001);t.clockRuns=false;
        require(std::ranges::find_if(state.worldSchedule->events, Test::matchesScheduledEvent(WorldEventKind::MissionDueCheck))->date==previous+86400,
            "Fine continuation lost its daily cadence");
        if (unpaidResult)
            require(state.missions == missionsBeforeConfirmation,
                    "Unpaid fine was lost before its due date");
        result["boundaries"].push_back(theftState(state,*shared->content));
    }
    const auto resultMode = mode == "journey"   ? std::string("continuous")
                            : mode == "restart" ? std::string("resumed")
                                                : std::string(mode);
    std::ofstream(root / (scenario + "-" + resultMode + ".json")) << result.dump();
    std::cout << scenario << " " << mode << " "
              << (restart ? "saved facts and selected confirmation" : "active catch and actual payment")
              << ", mail UI and daily continuation passed\n";
}

void authoredPacksJourney(const fs::path &root, const fs::path &data, const fs::path &base,
                          const fs::path &font, std::string_view mode) {
    check(SDL_Init(SDL_INIT_VIDEO));
    struct Quit { ~Quit() { SDL_Quit(); } } quit;
    const auto home = root / (std::string(mode) + "-profiles");
    fs::create_directory(home);
    const auto load = [&] {
        std::vector<std::string> arguments{
            "test", "--login", "macos", utf8(root), utf8(data), utf8(base),
            "--profiles", utf8(home), "--fallback", utf8(font), "--locale", "en"};
        const auto add = [&](const char *pack) { arguments.insert(arguments.end(), {"--pack", utf8(root / pack)}); };
        if (mode == "restart") { add("reports"); add("file"); }
        else {
            if (mode == "file" || mode == "both") add("file");
            if (mode == "reports" || mode == "both") add("reports");
        }
        std::vector<char *> argv;
        for (auto &arg : arguments) argv.push_back(arg.data());
        return loadCatalogLogin(static_cast<int>(argv.size()), argv.data(), 1);
    };
    auto shared = load();
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(
        SDL_CreateWindow("Authored missions", 1024, 768, 0), SDL_DestroyWindow);
    check(bool(window));
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(), nullptr),
                                                                           SDL_DestroyRenderer);
    check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(), 1024, 768, SDL_LOGICAL_PRESENTATION_LETTERBOX));

    OnboardingProfile profile{{"Agent", "authored-private-key"}, {3, true}, OnboardingProfile::Stage::GatewaySelected,
                              captureOnboardingIdentity(*shared->content)};
    require(shared->onboarding->create(profile).succeeded() && shared->onboarding->complete(profile).succeeded(),
            "Cannot create authored mission journey checkpoint");
    profile.stage = OnboardingProfile::Stage::GatewayConnected;
    const Image mask{594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)};
    auto opening = prepareSession(*shared->sessions, *shared->content, profile, [&](ScriptCancellation token) {
        return createSession(*shared->content, profile, mask, SessionRandom(12345), token);
    });
    GameSession fresh;
    fresh.publish(opening, *shared->content);
    fresh.state()->bootComplete = true;
    fresh.state()->speed = 1;
    const auto submit = [](Tour &tour, std::uint32_t id, const std::optional<FileData> &data) {
        tour.submit(id, data, Tour::Submission::Queued);
        auto &state = *tour.session.state();
        state.date = state.worldNextUpdate + 1;
        tour.until([&] { return state.mail->pending.empty(); }, "Authored claim was not processed");
    };

    std::optional<FileData> attachment;
    std::optional<SessionMissionOffer> file;
    const bool walkthrough = mode == "file";
    std::optional<std::uint32_t> reports;
    int startBalance = 0;
    {
        Tour tour(*renderer, *shared, fresh, {});
        const auto starter = tour.starter();
        const auto &entries = fresh.state()->gateway.files.entries();
        const auto copy = std::ranges::find_if(entries, [&](const auto &entry) {
            return entry && entry->data.title == starter.data;
        });
        require(copy != entries.end(), "The existing file tool did not retain the starter attachment");
        attachment = (*copy)->data;
        std::vector<SessionMissionOffer> authored;
        for (const auto &offer : fresh.state()->missionBoard->offers)
            if (offer.mission.definition) authored.push_back(offer);
        const std::size_t expected = mode == "base" ? 0 : mode == "file" || mode == "reports" ? 1 : 2;
        require(authored.size() == expected, "New-game mission selection did not publish each pack's own offer");
        for (const auto &offer : authored) {
            if (offer.mission.definition->starts_with("org.example.file:")) file = offer;
            if (offer.mission.definition->starts_with("org.example.reports:")) {
                tour.accept(offer);
                reports = offer.mission.id;
            }
        }
        if (walkthrough && file) tour.accept(*file);
        tour.clockRuns = false;
        startBalance = fresh.state()->account.balance;
        if (reports) {
            submit(tour, *reports, {});
            const auto first = std::ranges::find(fresh.state()->missions, *reports, &SessionMission::id);
            require(first != fresh.state()->missions.end() && !first->ruleState &&
                        fresh.state()->account.balance == startBalance, "Wrong report advanced or paid a job");
            submit(tour, *reports, attachment);
            const auto pending = std::ranges::find(fresh.state()->missions, *reports, &SessionMission::id);
            require(pending != fresh.state()->missions.end() && pending->ruleState == 1 &&
                        fresh.state()->account.balance == startBalance, "First valid report did not retain progress");
        }
        fresh.save(*shared->sessions, *shared->content);
    }
    const auto fingerprint = shared->content->sha256();
    GameSession reopened;
    GameSession *play = &fresh;
    if (mode == "restart" || walkthrough) {
        fresh.reset();
        const auto packs = walkthrough ? std::vector{base, root / "file"}
            : std::vector{base, root / "reports", root / "file", root / "authored-translation", root / "authored-file-translation"};
        shared->content = std::make_unique<const ContentSet>(ContentSet::load(packs, &shared->data));
        shared->locale = "fr";
        require(shared->content->sha256() == fingerprint, "Translation changed the gameplay fingerprint");
        auto saved = prepareSession(*shared->sessions, *shared->content, profile, {});
        reopened.publish(saved, *shared->content);
        play = &reopened;
    }
    Tour tour(*renderer, *shared, *play, {}, false);
    const auto checkTitle = [&](std::uint32_t id) {
        const auto current = std::ranges::find(play->state()->missions, id, &SessionMission::id);
        require(current != play->state()->missions.end(), "Translated restore lost the accepted mission");
        tour.click("hud_mission " + std::to_string(current - play->state()->missions.begin()));
        tour.until([&] { return tour.button("mission_description")->caption == "Rapport du relais"; },
                   "Mission pane did not show the translated description");
        tour.click("mission_close");
    };
    if (reports) {
        if (mode == "restart") checkTitle(*reports);
        submit(tour, *reports, attachment);
        require(play->state()->account.balance == startBalance + 113, "Second report did not settle its assignment");
    }
    if (walkthrough && file) {
        checkTitle(file->mission.id);
        require(formatSessionText(*shared->content, "fr", file->mission.details) ==
                    formatSessionText(*shared->content, "en", file->mission.details),
                "The accepted file mission lost its English briefing fallback");
        submit(tour, file->mission.id, {});
        require(play->state()->account.balance == startBalance &&
                    std::ranges::find(play->state()->missions, file->mission.id, &SessionMission::id) != play->state()->missions.end(),
                "An incomplete file claim paid or retired the saved assignment");
        submit(tour, file->mission.id, attachment);
    } else if (file) {
        const auto &offers = play->state()->missionBoard->offers;
        const auto current = std::ranges::find(offers, file->mission.id,
                                              [](const auto &offer) { return offer.mission.id; });
        require(current != offers.end() && current->mission.definition == file->mission.definition,
                "The independent file offer lost its identity on reopening");
        const auto restoredOffer = *current;
        if (mode == "restart")
            require(formatSessionText(*shared->content, shared->locale, restoredOffer.publicDetails).starts_with("Copiez"),
                    "Report locale changed without applying the file offer translation");
        tour.accept(restoredOffer);
        submit(tour, file->mission.id, attachment);
    }
    const auto expectedBalance = startBalance + (reports ? 113 : 0) + (file ? 71 : 0);
    require(play->state()->missions.empty() && play->state()->account.balance == expectedBalance,
            "Independent jobs changed another assignment or paid the wrong total");
    tour.click("hud_finance");
    tour.until([&] {
        return tour.button("finance_balance")->caption == "Balance : " + std::to_string(expectedBalance) + " credits";
    }, "Finance did not present the authored rewards");
    const auto bytes = encodeSessionRecord(*play->state(), *shared->content);
    std::ofstream result(root / (std::string(mode) + ".result"), std::ios::binary);
    result.write(reinterpret_cast<const char *>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
    require(bool(result), "Could not retain the journey state for comparison");
    std::cout << mode << " authored mission journey passed\n";
}

void run(const fs::path &root, const fs::path &data, const fs::path &base, const fs::path &font,
         std::string scenario, std::string_view mode, std::string variant, const fs::path &retail) {
    check(SDL_Init(SDL_INIT_VIDEO));
    struct Quit { ~Quit() { SDL_Quit(); } } quit;
    const bool custom = scenario.ends_with("custom");
    const bool deletion = scenario.starts_with("deletion-");
    const bool encrypted = scenario.starts_with("encrypted-");
    const bool academic = scenario.starts_with("academic-");
    const bool social = scenario.starts_with("social-");
    const bool criminal = scenario.starts_with("criminal-");
    const bool financial = scenario.starts_with("financial-");
    const bool career = scenario == "financial-career-default";
    const bool restart = mode == "restart" || mode == "reselected";
    const bool reselected = mode == "reselected";
    const bool paidOnly = mode == "paid";
    const bool experienced = mode == "experienced";
    const bool knowledgeable = mode == "knowledgeable";
    const bool uberSkilled = mode == "uberskilled";
    const bool professional = mode == "professional";
    const bool elite = mode == "elite";
    const auto upperRank = upperCareerRankForMode(mode);
    const bool advanceCareer = mode.starts_with(careerAdvancePrefix);
    require(!advanceCareer || (upperRank != upperCareerRanks.end() && std::next(upperRank) != upperCareerRanks.end()),
            "Advancing requires a checkpoint below TERMINAL");
    const bool rankCheckpoint = experienced || knowledgeable || uberSkilled || professional || elite ||
        upperRank != upperCareerRanks.end();
    const bool continuingCareer = career && (paidOnly || rankCheckpoint);
    require(!paidOnly || financial, "Paid checkpoint mode requires the financial journey");
    require(career || !rankCheckpoint, "Rank checkpoint mode requires the career journey");
    const bool reset = scenario.starts_with("reset-");
    const bool initialized = scenario.starts_with("initialized-");
    const auto stage = upperRank == upperCareerRanks.end() ? mode : upperRank->checkpoint;
    const auto suffix = continuingCareer ? "-" + std::string(stage) + "-profiles" : "-profiles";
    const auto home = root / (scenario + suffix);
    fs::create_directories(home);
    require(retail.empty() || restart, "Retail assets are an optional saved-state presentation check");
    std::vector<std::string> args{"test", "--login", std::move(variant), utf8(retail.empty() ? root : retail), utf8(data), utf8(base),
        "--profiles", utf8(home), "--fallback", utf8(font)};
    if (custom) args.insert(args.end(), {"--pack", utf8(root / ((social || criminal || financial) && reselected ? "retained-custom" : "custom"))});
    if (initialized && restart && !custom) args.insert(args.end(), {"--pack",utf8(root/"changed-initializer")});
    if (initialized && reselected) args.insert(args.end(), {"--pack",utf8(root/"changed-reset")});
    if (academic && restart) args.insert(args.end(), {"--pack",utf8(root/"catalog-after-save")});
    if (social && restart) args.insert(args.end(), {"--pack",utf8(root/"social-catalog-after-save")});
    if (social && reselected) args.insert(args.end(), {"--pack",utf8(root/(custom?"changed-social-custom":"changed-social"))});
    if(criminal && restart)args.insert(args.end(),{"--pack",utf8(root/"criminal-catalog-after-save")});
    if(criminal && reselected)args.insert(args.end(),{"--pack",utf8(root/(custom?"changed-criminal-custom":"changed-criminal"))});
    if(financial && restart && !career)args.insert(args.end(),{"--pack",utf8(root/"financial-catalog-after-save")});
    if(financial && reselected)args.insert(args.end(),{"--pack",utf8(root/(custom?"changed-financial-custom":"changed-financial"))});
    std::vector<char *> argv; for (auto &arg : args) argv.push_back(arg.data());
    auto shared = loadCatalogLogin(static_cast<int>(argv.size()), argv.data(), 1);
    Resources gameplayResources;
    if (financial && !retail.empty()) gameplayResources.load(root, ResourceVariant::MacOS);
    const auto runtimeResources = financial && !retail.empty() ? gameplayResources.reader() : shared->resources->reader();
    std::unique_ptr<const ContentSet> socialReselected;
    if(social && !restart) {
        std::vector<fs::path> packs{base,root/(custom?"changed-social-custom":"changed-social"),root/"social-catalog-after-save"};
        if(custom)packs.push_back(root/"retained-custom");
        socialReselected=std::make_unique<const ContentSet>(ContentSet::load(packs,&shared->data));
    }
    std::unique_ptr<const ContentSet> criminalReselected;
    if(criminal && !restart) {
        std::vector<fs::path> packs{base,root/(custom?"changed-criminal-custom":"changed-criminal"),root/"criminal-catalog-after-save"};
        if(custom)packs.push_back(root/"retained-custom");
        criminalReselected=std::make_unique<const ContentSet>(ContentSet::load(packs,&shared->data));
    }
    std::unique_ptr<const ContentSet> financialReselected;
    if(financial && !restart && !career) {
        std::vector<fs::path> packs{base,root/(custom?"changed-financial-custom":"changed-financial"),root/"financial-catalog-after-save"};
        if(custom)packs.push_back(root/"retained-custom");
        financialReselected=std::make_unique<const ContentSet>(ContentSet::load(packs,&shared->data));
    }
    OnboardingProfile profile;
    GameSession session;
    if (restart || paidOnly || continuingCareer) {
        require(shared->onboarding->load("Agent", profile).succeeded(), "Cannot reload journey profile");
        const CompanyWorldSource knownSource{[]()->Image{throw std::runtime_error("Known initialized restore read a map");},
            [](auto)->std::vector<std::uint8_t>{throw std::runtime_error("Known initialized restore read source data");}};
        auto opening = prepareSession(*shared->sessions, *shared->content, profile, {}, {},initialized||social||criminal||financial?&knownSource:nullptr,runtimeResources);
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
            // The default encrypted journey needs two Beginner jobs and an encrypted Novice job.
            const auto seed = encrypted ? 2 : 11;
            auto initial = createSession(*shared->content, profile, source.mask(), SessionRandom(seed), token);
            // A saved inquiry can lead to a bank whose address has not been discovered yet.
            if (financial && !career)
                require(initial.gateway.files.insert({"IP_Lookup", 2, 1, 0, 0, 1, 10}).has_value(),
                        "Cannot install bank-address lookup tool");
            return initial;
        }, {}, &source,runtimeResources);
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
    const auto restoredHash = restart || continuingCareer ?
        recordHash(*session.state(), *shared->content) : std::string{};
    // This isolated reset scenario supplies a known target link before the UI opens.
    if(reset&&!restart) session.state()->links.push_back(resetTarget(*session.state()));
    if ((social || criminal || financial) && !restart && !continuingCareer) {
        // Leave one spare relay when the destination is among the prepared locations.
        auto &state = *session.state();
        unsigned relays = 0;
        for (const auto &host : state.hosts) {
            if (!host.display || host.address == "127.0.0.1" || host.address.find('.') == host.address.npos) continue;
            if (std::ranges::find(state.links, host.address) == state.links.end()) state.links.push_back(host.address);
            if (++relays > Tour::longRouteRelays) break;
        }
        require(relays > Tour::longRouteRelays, "The opening did not produce enough discovered locations");
    }
    if (initialized && !restart) {
        auto &state=*session.state();
        require(state.gateway.files.insert({"Proxy_Disable",2,2,0,0,5,3}).has_value() &&
                    state.gateway.files.insert({"Password_Breaker",2,2,0,0,1,4}).has_value(),"Cannot install initialized fixture tools");
        for (const auto &host:state.hosts)
            if (host.listed && std::ranges::find(state.links,host.address)==state.links.end()) state.links.push_back(host.address);
        for (auto &event:state.worldSchedule->events) if (!isStatelessPackEvent(event, "hacker-elite", "security-reset")) {
            event.date=state.date+100*28800;if(isLoanInterestEvent(event))state.loanInterestNext=event.date;
        }
        std::ranges::sort(state.worldSchedule->events,[](const auto &a,const auto &b){return a.date!=b.date?a.date<b.date:a.sequence<b.sequence;});
    }
    Tour t{*renderer, *shared, session, capture ? fs::path(capture) / scenario : fs::path{}};
    t.retailAssets = !retail.empty();
    if (experienced) { reopenExperiencedCareer(t, home, restoredHash); return; }
    if (knowledgeable) { reopenKnowledgeableCareer(t, home, restoredHash); return; }
    if (uberSkilled) { reopenUberSkilledCareer(t, home, restoredHash); return; }
    if (professional) { reopenProfessionalCareer(t, home, restoredHash); return; }
    if (elite) { reopenEliteCareer(t, home, restoredHash); return; }
    if (upperRank != upperCareerRanks.end()) {
        reopenUpperCareer(t, home, restoredHash, *upperRank);
        if (advanceCareer)
            advanceUpperCareer(t, home, *std::next(upperRank));
        return;
    }
    if(reset) {resetJourney(t,home,custom,restart,restoredHash);return;}
    if(initialized) {initializedJourney(t,home,custom,restart,restoredHash,reselected);return;}
    if(financial) {financialJourney(t,home,restart,restoredHash,paidOnly,custom,reselected,financialReselected.get(),runtimeResources,scenario.starts_with("financial-trace-"),career);return;}
    if(criminal){criminalJourney(t,scenario,custom,home,restart,restoredHash,reselected,criminalReselected.get());return;}
    if (social) { socialJourney(t,scenario,custom,home,restart,restoredHash,reselected,socialReselected.get());return; }
    if (academic) { academicJourney(t,scenario,custom,home,restart,restoredHash);return; }
    if (restart) {
        std::ifstream input(home / "expected.json"); const auto expected = Json::parse(input);
        require(restoredHash == expected.at("record_sha256").get<std::string>(), "Fresh process changed the complete saved canonical record");
        verify(*session.state(), expected);
        require(!session.state()->connected && !session.remotePrincipal() && session.tasks()->snapshot().empty(),
                "Fresh process retained transient access/task state");
        t.views(expected, retail.empty() ? "restart-" : "retail-");
        if (retail.empty()) t.recurring(custom, "restart-",{});
        std::cout << scenario << " fresh-process paid state and UI passed\n";
        return;
    }
    const auto &openingWorld = *session.state()->companyWorld;
    const auto openingComputers = openingWorld.computers.size();
    const auto openingCompanies = openingWorld.companies.size();
    const auto &offers = session.state()->missionBoard->offers;
    const auto chosen = std::ranges::find_if(offers, [&](const auto &o) {
        return o.mission.type == (deletion ? 2u : 1u) && o.mission.difficulty == 2 && o.minimumRating <= 2 && o.acceptRating == 2;
    });
    require(chosen != offers.end(), "Seed has no ordinary offer accepting the earned Beginner rank");
    const auto job = *chosen;
    std::cout << scenario << " generated offers=" << offers.size() << " payment=" << job.mission.payment << std::endl;
    const auto starter=t.starter();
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
        {"rank",custom?3:2},{"rank_name",custom?"Novice":"Beginner"},{"messages",custom?(deletion?6:5):4},
        {"computers",openingComputers},{"companies",openingCompanies}};
    verify(*session.state(), expected);
    require(session.state()->missionBoard->offers == remaining, "Completing one job changed unrelated available offers");
    if (encrypted) {
        int expectedNeuroScore = 0;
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
            if (warmJob.mission.type == 2) {
                t.submit(warmJob.mission.id);
                expectedNeuroScore = 5;
            } else {
                t.submit(warmJob.mission.id, warmData);
            }
            require(session.state()->account.balance == balance + warmJob.mission.payment &&
                        session.state()->mail->uplinkScore == 6 && session.state()->uplinkRating == 3 &&
                        session.state()->mail->neuromancerScore == expectedNeuroScore &&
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
            {"rank_name",custom?"Confident":"Novice"},{"neuro_rank",5},{"neuro_score",expectedNeuroScore},{"neuro_name","Neutral"},
            {"logs",custom?5:6},{"messages",8},{"reply_id",response->id},
            {"computers",openingComputers},{"companies",openingCompanies}};
        verify(*session.state(),expected);
        std::cout<<scenario<<" encrypted retry/decrypt/paid result passed reward="<<reward<<std::endl;
    }
    t.views(expected, "");
    const auto live = t.recurring(custom, "",{});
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
        if(std::getenv("HE_MISSION_SCRIPT_DEBUG"))Debug::configure({3,
            (std::uint64_t{1}<<static_cast<unsigned>(Debug::Component::Scripts))|
            (std::uint64_t{1}<<static_cast<unsigned>(Debug::Component::Mission))});
        if(std::getenv("HE_MISSION_TASK_DEBUG"))Debug::configure({2,std::uint64_t{1}<<static_cast<unsigned>(Debug::Component::Tasks)});
        const auto mode=std::string_view(argv[6]);
        if (std::string_view(argv[5]) == "authored-packs") {
            authoredPacksJourney(argv[1], argv[2], argv[3], argv[4], mode);
            return 0;
        }
        if(std::string_view(argv[5]).starts_with("remove-computer-")) {removeComputerJourney(argv[1],argv[2],argv[3],argv[4],argv[5],mode);return 0;}
        if(std::string_view(argv[5]).starts_with("remove-user-")) {removeUserJourney(argv[1],argv[2],argv[3],argv[4],argv[5],mode);return 0;}
        if (std::string_view(argv[5]).starts_with("frame-")) {
            framingJourney(argv[1], argv[2], argv[3], argv[4], argv[5], mode);
            return 0;
        }
        if(std::string_view(argv[5]).starts_with("trace-user-")) {traceUserJourney(argv[1],argv[2],argv[3],argv[4],argv[5],mode);return 0;}
        if(std::string_view(argv[5]).starts_with("account-change-")) {accountChangeJourney(argv[1],argv[2],argv[3],argv[4],argv[5],mode);return 0;}
        if(std::string_view(argv[5]).starts_with("fine-")) {fineJourney(argv[1],argv[2],argv[3],argv[4],argv[5],mode);return 0;}
        if(std::string_view(argv[5]).starts_with("all-theft-")||std::string_view(argv[5]).starts_with("all-deletion-")) {allFileJourney(argv[1],argv[2],argv[3],argv[4],argv[5],mode);return 0;}
        if (mode != "journey" && mode != "restart" && mode != "reselected" && mode != "paid" &&
            mode != "experienced" && mode != "knowledgeable" && mode != "uberskilled" &&
            mode != "professional" && mode != "elite" && upperCareerRankForMode(mode) == upperCareerRanks.end()) return 2;
        run(argv[1], argv[2], argv[3], argv[4], argv[5], mode, argc == 9 ? argv[7] : "macos",
            argc == 9 ? fs::path(argv[8]) : fs::path{});
        return 0;
    } catch (const HackerElite::ScriptError &error) {
        std::cerr << "Mission journey: " << error.what() << " reason=" << static_cast<int>(error.reason) << '\n';return 1;
    } catch (const std::exception &error) { std::cerr << "Mission journey: " << error.what() << '\n'; return 1; }
}
