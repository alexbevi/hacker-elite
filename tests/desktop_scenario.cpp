// SPDX-License-Identifier: GPL-3.0-or-later
#include "desktop_input.h"
#include "debug/session_encoding.h"
#include "game/access_codes.h"
#include "game/company_world.h"
#include "game/initialized_computers.h"
#include "game/session_creation.h"
#include "game/world_population.h"
#include "i18n/text_buffer.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include "company_world_fixture.h"
#include "criminal_entry_fixture.h"
#include "lan_menu_fixture.h"
#include "stock_market_fixture.h"
#include <SDL3/SDL_main.h>
#include <algorithm>
#include <array>
#include <chrono>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <map>
#include <memory>
#include <set>

using namespace HackerElite;
using namespace HackerElite::Test::Scenario;
namespace {
using Files = std::map<std::filesystem::path, std::pair<std::vector<std::uint8_t>, std::filesystem::file_time_type>>;
Files diskSnapshot(const std::filesystem::path &root) {
    Files result;
    for (const auto &entry : std::filesystem::recursive_directory_iterator(root))
        if (entry.is_regular_file())
            result[entry.path().lexically_relative(root)] = {Detail::readFile(entry.path(), 4 * 1024 * 1024),
                                                             entry.last_write_time()};
    return result;
}

struct Case {
    std::string name, locale, pack, overlay, development;
    std::uint32_t seed;
    bool contributions;
};

std::vector<Case> discover(const std::string &script, bool synthetic) {
    std::vector<Case> cases;
    std::set<std::string> names;
    ScriptProgram suite(script, "desktop", {
        {"scenario", {String, String, String, String, String, Integer, Boolean}, Nil, [&](Args a) -> ScriptValue {
            auto name = leaf(text(a[0]));
            if (!names.emplace(name).second) throw std::runtime_error("Duplicate scenario");
            cases.push_back({name, text(a[1]), text(a[2]), text(a[3]), text(a[4]),
                             std::uint32_t(number(a[5])), std::get<bool>(a[6])});
            return {};
        }}
    });
    const std::array<ScriptValue, 1> args{synthetic};
    std::get<std::monostate>(suite.invoke("cases", args));
    require(!cases.empty(), "No desktop cases registered");
    return cases;
}

void run(const std::filesystem::path &root, const std::filesystem::path &data, const std::filesystem::path &base,
         const std::filesystem::path &font, const std::filesystem::path &examples, std::string variant,
         const std::filesystem::path &retail, const std::filesystem::path &file,
         std::string_view selected, bool resume) {
    check(SDL_Init(SDL_INIT_VIDEO));
    struct Quit {
        ~Quit() { SDL_Quit(); }
    } quit;
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("Desktop scenario", 1024, 768, 0),
                                                                     SDL_DestroyWindow);
    check(bool(window));
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(), nullptr),
                                                                           SDL_DestroyRenderer);
    check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(), 1024, 768, SDL_LOGICAL_PRESENTATION_LETTERBOX));

    const auto bytes = Detail::readFile(file, maxScriptSourceBytes);
    const std::string script(bytes.begin(), bytes.end());
    bool ran = false;
    for (const auto &test : discover(script, retail.empty())) {
        if (!selected.empty() && test.name != selected) continue;
        ran = true;
        const auto expected = root / (test.name + ".expected");
        std::cout << (!resume ? "Checking " : "Restoring ") << test.name << std::endl;
        const auto home = root / (test.name + "-profiles");
        std::filesystem::create_directory(home);
        std::vector<std::string> arguments{"test", "--login", variant, utf8(retail.empty() ? root : retail),
                                           utf8(data), utf8(base), "--profiles", utf8(home),
                                           "--fallback", utf8(font), "--locale", test.locale};
        for (const auto &pack : {test.pack, test.overlay, test.development}) {
            if (pack.empty()) continue;
            const auto fixture = leaf(pack);
            const auto path = std::filesystem::exists(root / fixture) ? root / fixture : examples / fixture;
            arguments.insert(arguments.end(), {"--pack", utf8(path)});
        }
        if (!test.development.empty()) arguments.insert(arguments.end(), {"--dev-pack", utf8(base)});
        std::vector<char *> argv;
        for (auto &value : arguments)
            argv.push_back(value.data());
        auto shared = loadCatalogLogin(static_cast<int>(argv.size()), argv.data(), 1);
        OnboardingProfile profile{{"Agent", "scenario-private-key"},
                                  {3, true},
                                  OnboardingProfile::Stage::GatewaySelected,
                                  captureOnboardingIdentity(*shared->content)};
        if (!resume) {
            require(shared->onboarding->create(profile).succeeded() && shared->onboarding->complete(profile).succeeded(),
                    "Cannot create scenario profile");
            profile.stage = OnboardingProfile::Stage::GatewayConnected;
            auto state = createSession(*shared->content, profile,
                Image{594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)}, SessionRandom(test.seed));
            if (test.contributions) state = prepareMissionContributions(*shared->content, state);
            state.bootComplete = true;
            shared->sessions->save(state, *shared->content);
        } else {
            require(shared->onboarding->load("Agent", profile).succeeded(), "Cannot load scenario profile");
        }
        const auto &content = *shared->content;
        std::unique_ptr<GameSession> active;
        std::unique_ptr<Desktop> desktop;
        std::uint32_t now = 1000;
        DesktopInput input{renderer.get(), window.get(), nullptr, now, {}};
        const auto reopen = [&](bool booted = false) {
            auto opening = prepareSession(*shared->sessions, content, profile, {});
            auto next = std::make_unique<GameSession>();
            const auto entry = booted ? Desktop::Entry::Booted : Desktop::restoredEntry(opening);
            auto page = std::make_unique<Desktop>(*renderer, *shared, *next, *opening.state(), 0, entry);
            next->publish(opening, content);
            desktop = std::move(page);
            active = std::move(next);
            input.now = 1000;
            desktop->start(0);
            input.desktop = desktop.get();
        };
        reopen();
        auto host = input.bindings(shared->assets->theme, root, test.development);
        host.insert(host.end(), {
            {"hit_target", {String}, String, [&](Args args) -> ScriptValue {
                const auto bounds = input.button(text(args[0]))->bounds;
                const auto target = desktop->buttons().findAt({bounds.x + 1, bounds.y + 1});
                return target ? target->id() : std::string{};
            }},
            {"write_lua_source", {String, String}, Nil, [&](Args args) -> ScriptValue {
                require(!test.development.empty(), "No development pack");
                const auto path = root / leaf(test.development) / (leaf(text(args[0])) + ".lua");
                std::ofstream out(path, std::ios::binary);
                out << text(args[1]);
                out.close();
                require(!out.fail(), "Cannot edit development Lua source");
                return {};
            }},
            {"move_pointer", {Integer, Integer}, Nil, [&](Args args) -> ScriptValue {
                input.point(static_cast<float>(number(args[0])), static_cast<float>(number(args[1])), false);
                return {};
            }},
            {"show_message", {String, String}, Boolean, [&](Args args) {
                const auto &catalog = content.catalogs();
                return desktop->messages().show(catalog.lookup(shared->locale, text(args[0])),
                                                catalog.lookup(shared->locale, text(args[1])), input.now);
            }},
            {"present_checkpoint", {String}, Nil, [&](Args args) -> ScriptValue {
                using namespace std::chrono;
                const auto label = leaf(text(args[0]));
                desktop->draw();
                check(SDL_RenderPresent(renderer.get()));
                const auto presented = duration_cast<nanoseconds>(system_clock::now().time_since_epoch());
                std::cout << "Presented " << label << ' ' << presented.count() << ' ' << content.sha256() << std::endl;
                return {};
            }},
            {"frame_preserves_renderer", {}, Boolean, [&](Args) {
                const SDL_Rect clip{13, 17, 51, 63};
                check(SDL_SetRenderClipRect(renderer.get(), &clip));
                check(SDL_SetRenderDrawBlendMode(renderer.get(), SDL_BLENDMODE_ADD));
                desktop->draw();
                SDL_Rect afterward{};
                SDL_BlendMode blend;
                check(SDL_GetRenderClipRect(renderer.get(), &afterward));
                check(SDL_GetRenderDrawBlendMode(renderer.get(), &blend));
                const bool preserved = SDL_RenderClipEnabled(renderer.get()) &&
                                       SDL_RectsEqual(&clip, &afterward) && blend == SDL_BLENDMODE_ADD;
                check(SDL_SetRenderClipRect(renderer.get(), nullptr));
                check(SDL_SetRenderDrawBlendMode(renderer.get(), SDL_BLENDMODE_NONE));
                return preserved;
            }},
        });
        const auto world = [&]() -> SessionState & { return *active->state(); };
        host.push_back({"seed_saved_links", {Integer}, Nil, [&](Args args) -> ScriptValue {
            const auto count = number(args[0]);
            require(count > 0 && count < 255, "Invalid saved-links fixture size");
            auto &state = world();
            for (int i = 1; i <= count; ++i) {
                const auto address = "192.0.2." + std::to_string(i);
                require(!state.findHost(address), "Saved-links fixture address already exists");
                state.hosts.push_back(SessionHost{.address = address, .name = state.hosts.front().name,
                                                  .owner = state.hosts.front().owner, .files = {}});
                state.links.push_back(address);
            }
            return {};
        }});
        const auto board = [&]() -> SessionMissionBoard & { return world().missionBoard.value(); };
        const auto offer = [&](Args a) -> SessionMissionOffer & { return board().offers.at(number(a[0]) - 1); };
        const auto mission = [&](Args a) -> const SessionMission & {
            const auto index = number(a[1]) - 1;
            if (text(a[0]) == "offer") return board().offers.at(index).mission;
            if (text(a[0]) == "assigned") return world().missions.at(index);
            throw std::invalid_argument("Unknown mission source");
        };
        Snapshots<Files> files;
        Snapshots<std::vector<std::uint8_t>> records;
        Snapshots<SessionMission> missions;
        Snapshots<std::vector<SessionMission>> assignments;
        Snapshots<SessionMissionBoard> boards;
        const auto record = [&] { return encodeSessionRecord(world(), content); };
        const auto authenticate = [&](const std::string &name, const std::string &password) {
            auto access = active->prepareAuthentication(name, password);
            if (access) active->commitAuthentication(*access);
            return access.has_value();
        };
        Snapshots<SecurityState> progress;
        Snapshots<RemoteComputerLogs> logBooks;
        Snapshots<FileBank> banks;
        Snapshots<FileData> metadata;
        const auto server = [&]() -> const FileBank & {
            const auto *site = world().findHost(world().route.back());
            require(site && site->files, "Missing file server");
            return *site->files;
        };
        const auto source = [&](Args a) -> const FileData & {
            const auto *file = server().atMemory(number(a[0]));
            require(file, "Missing server file");
            return file->data;
        };
        const auto logs = [&]() -> const AccessLogBank & {
            const auto *site = world().findComputer(world().route.back());
            require(site && site->logs, "Missing site logs");
            return *site->logs;
        };
        const CompanyWorldSource resources{
            [] { return Image{594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)}; },
            [&](std::string_view name) { return shared->resources->read(name); }};
        host.insert(host.end(), {
            {"mainframe", {Integer}, String, [&](Args a) {
                auto &state = world();
                Test::addCompanyWorld(state);
                Test::addMainframe(state);
                auto &target = state.companyWorld->computers.back();
                target.security.systems.clear();
                target.highSecurity->at(0).security = number(a[0]);
                target.highSecurity->at(1).security = 1;
                state.highSecurityHacks = 0;
                return target.address;
            }},
            {"lan_main_server", {String}, Nil, [&](Args a) -> ScriptValue {
                auto &state = world();
                auto &target = state.companyWorld->computers.back();
                require(target.address == text(a[0]), "Missing mainframe fixture");
                Test::stageLanMainServer(target);
                target.lanTopology->nodes.push_back({18, LanNodeKind::FileServer, 420, 170, 2});
                target.lanTopology->links.push_back({15, 18, 3});
                target.security.speed = -1;
                target.security.action = 0;
                if (test.name != "lan-view-alias-unowned")
                    state.gateway.upgrades.push_back(test.name == "lan-view-alias" ? "Network Cartographer" : "HUD_LANView");
                return {};
            }},
            {"plan_route", {String, String}, Nil, [&](Args a) -> ScriptValue {
                world().route = {"127.0.0.1", text(a[0]), text(a[1])};
                return {};
            }},
            {"fixed_sites", {}, Nil, [&](Args) -> ScriptValue {
                auto &state = world();
                Test::addCompanyWorld(state);
                state.population.emplace();
                state.socialSecurity.emplace();
                state.criminal.emplace();
                state.financial.emplace();
                state = prepareInitializedComputers(content, state,
                    [](auto) { return std::vector<std::uint8_t>{'a', 'b', 'c', '\n'}; }, true);
                for (auto &company : state.companyWorld->companies) company.administrator = "Unlisted";
                return {};
            }},
            {"password_site", {String, String, Integer}, Nil, [&](Args a) -> ScriptValue {
                auto &sites = world().companyWorld.value().computers;
                auto site = std::ranges::find(sites, text(a[0]), &SessionComputer::address);
                require(site != sites.end(), "Missing fixed site");
                site->passwordChallenge = SessionPasswordChallenge{text(a[1]), int(number(a[2]))};
                site->logs.emplace();
                return {};
            }},
            {"stock_market", {String}, Nil, [&](Args a) -> ScriptValue {
                Test::addCompanyWorld(world());
                world().initializedWorld.emplace();
                Test::addStockMarket(world(), text(a[0]));
                return {};
            }},
            {"criminal_database", {String, Integer, Integer}, Nil, [&](Args a) -> ScriptValue {
                Test::addCriminalDatabase(world(), text(a[0]), number(a[1]), number(a[2]));
                return {};
            }},
            {"challenge_level", {Integer}, Integer, [&](Args a) -> std::int64_t {
                const auto *computer = world().findComputer(world().route.back());
                require(computer && computer->highSecurity, "No challenges on this computer");
                return computer->highSecurity->at(number(a[0])).security;
            }},
            {"population", {String}, Nil, [&](Args a) -> ScriptValue {
                world().companyWorld.emplace();
                world() = preparePopulation(content, world(), resources);
                world() = prepareSocialSecurity(content, world(), resources);
                world().links.push_back(text(a[0]));
                return {};
            }},
            {"private_site", {String, String, Boolean}, Nil, [&](Args a) -> ScriptValue {
                auto &state = world();
                state.companyWorld = Test::companyFacts();
                auto &company = *state.companyWorld;
                company.companies.front().publicHost = text(a[0]);
                company.computers.front().address = text(a[0]);
                auto &target = company.computers.at(1);
                target.address = text(a[1]);
                target.externallyOpen = false;
                target.running = std::get<bool>(a[2]);
                for (auto &host : state.hosts)
                    if (host.address == target.address || host.address == text(a[0])) host.targetable = true;
                return {};
            }},
            {"company_world", {String}, Nil, [&](Args a) -> ScriptValue {
                world().population.emplace();
                world().financial.emplace();
                world() = prepareCompanyWorld(content, world(), resources);
                world().links.push_back(text(a[0]));
                return {};
            }},
            {"internal_service", {String, String, String}, Nil, [&](Args a) -> ScriptValue {
                const auto &address = text(a[0]);
                const auto &agent = profile.registration;
                auto site = std::ranges::find(world().hosts, address, &SessionHost::address);
                require(site != world().hosts.end(), "Missing internal service");
                site->targetable = false;
                world().companyWorld = SessionCompanyWorld{{{"Uplink", "", "", 1, 0, 0, 0, false}}, {
                    {address, "Uplink Internal Services System", "Uplink", {0, 0, 0, {}}, 300, true, true,
                     Test::accountRecords({{text(a[1]), text(a[2]), 1}, {agent.name, agent.password, 5}})}}};
                world().companyWorld->computers.front().logs.emplace();
                world().initializedWorld.emplace().roles.emplace(InitializedComputerRole::UplinkInternal, address);
                return {};
            }},
            {"add_system", {Integer, Integer}, Nil, [&](Args a) -> ScriptValue {
                world().companyWorld.value().computers.at(0).security.systems.push_back(
                    {std::int32_t(number(a[0])), std::int32_t(number(a[1]))});
                return {};
            }},
            {"enabled", {Integer}, Boolean, [&](Args a) {
                const auto *computer = active->securityComputer();
                require(computer, "Missing security description");
                return computer->systems.at(number(a[0])).enabled;
            }},
            {"disable_system", {Integer}, Nil, [&](Args a) -> ScriptValue {
                const std::array slots{std::size_t(number(a[0]))};
                auto change = active->prepareSystemDisable({slots});
                active->commitSecurity(change);
                return {};
            }},
            {"record_without_system", {Integer}, Integer, [&](Args a) {
                auto expected = world();
                expected.companyWorld.value().computers.at(0).security.systems.at(number(a[0])).enabled = false;
                return records.capture(encodeSessionRecord(expected, content));
            }},
            {"authenticate", {String, String}, Boolean, [&](Args a) {
                return authenticate(text(a[0]), text(a[1]));
            }},
            {"buy_software", {String, Integer}, Boolean, [&](Args a) {
                auto purchase = active->prepareSoftwarePurchase(text(a[0]), number(a[1]), content);
                if (purchase.outcome() != SoftwarePurchaseOutcome::Purchased) return false;
                active->commitSoftwarePurchase(purchase, content);
                return true;
            }},
            {"run_software", {String, Integer}, Integer, [&](Args a) -> std::int64_t {
                const auto task = active->runInstalledSoftware(text(a[0]), number(a[1]), content, test.locale);
                return task ? task->instance : 0;
            }},
            {"remove_task", {String}, Nil, [&](Args a) -> ScriptValue {
                const auto task = active->tasks()->first(text(a[0]));
                require(bool(task), "Missing task");
                active->tasks()->remove(task);
                return {};
            }},
            {"install_gateway_device", {String}, Nil, [&](Args a) -> ScriptValue {
                world().gateway.security.push_back(text(a[0]));
                return {};
            }},
            {"install", {String, Integer}, Nil, [&](Args a) -> ScriptValue {
                require(world().gateway.files.insert({text(a[0]), 2, 1, 0, 0, 1.f, std::int32_t(number(a[1]))}).has_value(),
                        "Cannot install fixture software");
                return {};
            }},
            {"instance", {String}, Integer, [&](Args a) -> std::int64_t {
                const auto task = active->tasks()->first(text(a[0]));
                return task ? task.instance : 0;
            }},
            {"control_above", {String, String}, Boolean, [&](Args a) {
                const auto controls = input.desktop->buttons().drawing();
                const auto find = [&](const auto &id) {
                    return std::ranges::find_if(controls, [&](const auto &row) { return row.button->id() == id; });
                };
                const auto front = find(text(a[0]));
                const auto back = find(text(a[1]));
                require(front != controls.end() && back != controls.end(), "Missing stacked controls");
                return front > back;
            }},
            {"selected_task", {}, Integer, [&](Args) { return std::int64_t(active->tasks()->selected().instance); }},
            {"select_task", {Integer}, Nil, [&](Args a) -> ScriptValue {
                const auto records = active->tasks()->snapshot();
                const auto selected = std::ranges::find_if(records, [&](const auto &task) {
                    return std::int64_t(task.handle.instance) == number(a[0]);
                });
                require(selected != records.end(), "Missing task to select");
                active->tasks()->select(selected->handle);
                return {};
            }},
            {"targeted", {String}, Boolean, [&](Args a) {
                const auto *task = active->passwordBreaker(active->tasks()->first(text(a[0])));
                return task && task->targeted;
            }},
            {"working", {String}, Boolean, [&](Args a) {
                const auto task = active->tasks()->first(text(a[0]));
                const auto *state = active->decypher(task);
                return state && state->phase == DecypherPhase::Work;
            }},
            {"choosing_destination", {String}, Boolean, [&](Args a) {
                const auto task = active->tasks()->first(text(a[0]));
                const auto *state = active->fileCopier(task);
                return state && state->phase == FileCopierPhase::Destination;
            }},
            {"server_bank", {}, Integer, [&](Args) { return banks.capture(server()); }},
            {"server_size", {}, Integer, [&](Args) { return std::int64_t(server().memory().size()); }},
            {"server_title", {Integer}, String, [&](Args a) { return source(a).title; }},
            {"server_file", {Integer}, Integer, [&](Args a) { return metadata.capture(source(a)); }},
            {"placement", {Integer}, Integer, [&](Args a) {
                return std::int64_t(world().gateway.files.findPlacement(source(a)).value_or(-1));
            }},
            {"gateway_file", {Integer}, Integer, [&](Args a) {
                const auto *file = world().gateway.files.atMemory(number(a[0]));
                require(file, "Missing local file");
                return metadata.capture(file->data);
            }},
            {"log_snapshot", {String}, Integer, [&](Args a) {
                if (text(a[0]) == "view") return logBooks.capture(active->remoteComputerLogs().value());
                const auto *computer = world().findComputer(text(a[0]));
                require(computer && computer->logs, "Missing computer log bank");
                return logBooks.capture({computer->address, computer->name, *computer->logs});
            }},
            {"with_log", {String, String, Integer, String}, Integer, [&](Args a) {
                const auto *site = world().findComputer(world().route.back());
                require(site && site->logs, "Missing site logs");
                RemoteComputerLogs expected{site->address, site->name, *site->logs};
                expected.logs.append({world().date, text(a[0]), text(a[1]), int(number(a[2])), 0, {text(a[3])}});
                return logBooks.capture(std::move(expected));
            }},
            {"log_count", {}, Integer, [&](Args) { return std::int64_t(logs().entries().size()); }},
            {"last_log", {}, String, [&](Args) {
                const auto &entries = logs().entries();
                require(!entries.empty() && entries.back().visible, "Missing log entry");
                return entries.back().visible->data[0].value_or("");
            }},
            {"computer_logs", {}, Boolean, [&](Args) { return active->remoteComputerLogs().has_value(); }}
        });
        host.insert(host.end(), {
            {"graphic", {String, Boolean}, Nil, [&](Args a) -> ScriptValue {
                require(retail.empty(), "Only synthetic graphics may be moved");
                const auto name = leaf(text(a[0]));
                auto from = root / "graphics" / name;
                auto to = root / ("parked-" + name);
                if (std::get<bool>(a[1])) std::swap(from, to);
                require(std::filesystem::is_regular_file(from) && !std::filesystem::exists(to), "Invalid graphic fixture");
                std::filesystem::rename(from, to);
                return {};
            }},
            {"theme", {String}, Nil, [&](Args a) -> ScriptValue {
                shared->assets->theme.load(text(a[0]));
                return {};
            }},
            {"lines", {String, Integer, Integer}, String, [&](Args a) {
                std::string lines;
                for (int i = 0; i < number(a[2]); ++i)
                    lines += input.button(text(a[0]) + std::to_string(number(a[1]) + i))->caption + '\n';
                (void)TextBuffer(shared->data, lines);
                return lines;
            }},
            {"encodes", {}, Integer, [](Args) { return std::int64_t(Debug::sessionRecordEncodes()); }},
            {"checkpoint", {}, Nil, [&](Args) -> ScriptValue {
                active->save(*shared->sessions, content);
                const auto bytes = record();
                std::ofstream out(expected, std::ios::binary);
                out.write(reinterpret_cast<const char *>(bytes.data()), bytes.size());
                out.close();
                require(!out.fail(), "Cannot write scenario checkpoint");
                return {};
            }},
            {"expected", {}, Integer, [&](Args) {
                return records.capture(Detail::readFile(expected, maxSessionRecordBytes));
            }},
            {"catalog", {String}, String, [&](Args a) {
                return content.catalogs().lookup(shared->locale, text(a[0])).message.text;
            }},
            {"development", {}, Boolean, [&](Args) { return !test.development.empty(); }},
            {"ui_module", {String, String}, Nil, [&](Args a) -> ScriptValue {
                require(!test.development.empty(), "No development pack");
                const auto pack = root / test.development;
                std::filesystem::copy_file(pack / (leaf(text(a[0])) + ".lua"),
                                           pack / "src/ui" / (leaf(text(a[1])) + ".lua"),
                                           std::filesystem::copy_options::overwrite_existing);
                return {};
            }},
            {"disk", {}, Integer, [&](Args) { return files.capture(diskSnapshot(home)); }},
            {"record", {}, Integer, [&](Args) { return records.capture(record()); }},
            {"roundtrip", {}, Integer, [&](Args) {
                return records.capture(encodeSessionRecord(decodeSessionRecord(record(), profile, content), content));
            }},
            {"save", {}, Nil, [&](Args) -> ScriptValue {
                active->save(*shared->sessions, content);
                return {};
            }},
            {"boot_desktop", {}, Nil, [&](Args) -> ScriptValue {
                reopen(true);
                return {};
            }},
            {"same_gameplay", {}, Boolean, [&](Args) {
                return content.sha256() == ContentSet::load({base}, &shared->data).sha256();
            }},
            {"reopen", {}, Nil, [&](Args) -> ScriptValue {
                reopen();
                return {};
            }},
            {"reopen_error", {}, String, [&](Args) -> std::string {
                try {
                    reopen();
                    return {};
                } catch (const std::exception &error) {
                    return error.what();
                }
            }},
            {"ready_exchange", {String, Integer, Integer, Integer, Integer}, Nil, [&](Args a) -> ScriptValue {
                world().gateway.readyExchange = GatewayExchange{text(a[0]), std::uint32_t(number(a[1])),
                    std::uint32_t(number(a[2])), std::uint32_t(number(a[3])), std::int32_t(number(a[4]))};
                return {};
            }},
            {"link", {String}, Integer, [&](Args a) -> std::int64_t {
                const auto &links = world().links;
                const auto found = std::ranges::find(links, text(a[0]));
                return found == links.end() ? -1 : found - links.begin();
            }},
            {"connect", {String, String}, Nil, [&](Args a) -> ScriptValue {
                std::vector<std::string> route{text(a[0])};
                if (!text(a[1]).empty()) route.push_back(text(a[1]));
                auto connection = active->prepareConnection(route, route.size() > 1, content);
                active->commitConnection(connection);
                return {};
            }},
            {"login", {}, Boolean, [&](Args) {
                return authenticate(profile.registration.name, profile.registration.password);
            }},
            {"permitted", {String}, Boolean, [&](Args a) {
                const auto op = remoteOperation(text(a[0]));
                if (!op) throw std::invalid_argument("Unknown operation");
                return active->remotePrincipal() && active->permitsRemote(*op);
            }},
            {"has_security", {}, Boolean, [&](Args) { return bool(active->security()); }},
            {"has_identity", {}, Boolean, [&](Args) { return active->remoteIdentity() != nullptr; }},
            {"principal", {}, String, [&](Args) {
                const auto *principal = active->remotePrincipal();
                return principal ? principal->name : std::string{};
            }},
            {"hop", {Integer}, String, [&](Args a) {
                const auto index = std::size_t(number(a[0]));
                const auto &route = world().route;
                return index < route.size() ? route[index] : std::string{};
            }},
            {"destination", {}, String, [&](Args) {
                return world().connected ? world().route.back() : std::string{};
            }},
            {"codes", {String, String}, Nil, [&](Args a) -> ScriptValue {
                std::erase_if(world().codes, [&](const auto &code) { return code.address == text(a[0]); });
                if (!text(a[1]).empty()) world().codes.push_back({text(a[0]), text(a[1])});
                return {};
            }},
            {"remember", {String, String, String}, Nil, [&](Args a) -> ScriptValue {
                world().rememberCode({text(a[0]), userIdAccessCode(text(a[1]), text(a[2]))});
                return {};
            }},
            {"security_progress", {}, Integer, [&](Args) {
                require(active->security(), "Missing connection security");
                return progress.capture(active->security()->progress);
            }},
            {"tracing", {}, Boolean, [&](Args) {
                require(active->security(), "Missing connection security");
                return active->security()->progress.tracing;
            }},
            {"clock", {Integer}, Nil, [&](Args a) -> ScriptValue {
                active->updateClock(input.now += number(a[0]));
                return {};
            }},
            {"append_hud_notice", {}, Integer, [&](Args) -> ScriptValue {
                auto &state = world();
                require(!state.messages.empty() && state.messages.size() < 256, "Expected room for a HUD notice");
                auto notice = state.messages.front();
                notice.id = state.mail->nextMessageId++;
                notice.date = state.date;
                state.messages.push_back(std::move(notice));
                return std::int64_t(state.messages.size() - 1);
            }},
            {"deadline", {String}, Integer, [&](Args a) -> std::int64_t {
                const std::string_view id = text(a[0]);
                const auto separator = id.find(':');
                const std::string_view owner = separator == id.npos ? "hacker-elite" : id.substr(0, separator);
                const auto name = separator == id.npos ? id : id.substr(separator + 1);
                for (const auto &event : world().worldSchedule.value().events)
                    if (isStatelessPackEvent(event, owner, name)) return event.date;
                throw std::invalid_argument("No such event");
            }},
            {"fact", {String}, Integer, [&](Args a) -> std::int64_t {
                const auto &name = text(a[0]);
                if (name == "tasks") return active->tasks()->snapshot().size();
                if (name == "logType" || name == "logSuspicious") {
                    const auto &entries = logs().entries();
                    require(!entries.empty() && entries.back().visible, "Missing log entry");
                    const auto &entry = *entries.back().visible;
                    return name == "logType" ? entry.type : entry.suspicious;
                }
                if (name == "lanNode") return active->currentLanNode() ? std::int64_t(active->currentLanNode()->id) : -1;
                if (name == "lanPathSize") return active->lanPath().size();
                if (name == "lanConnection") return active->lanConnectionEpoch().value_or(0);
                if (name == "access") return active->remoteAccessEpoch();
                if (name == "security") {
                    require(active->remotePrincipal(), "Missing access grant");
                    return active->remotePrincipal()->security;
                }
                if (name == "highSecurityHacks") return world().highSecurityHacks.value();
                if (name == "date") return world().date;
                if (name == "connected") return world().connected;
                if (name == "contact") return active->missionContactId().value_or(0);
                if (name == "contactEpoch") return active->missionContactEpoch();
                if (name == "balance") return world().account.balance;
                if (name == "speed") return world().speed;
                if (name == "rating") return world().uplinkRating;
                if (name == "messages") return world().messages.size();
                if (name == "assignments") return world().missions.size();
                if (name == "offers") return board().offers.size();
                if (name == "nextMissionId") return board().nextMissionId;
                throw std::invalid_argument("Unknown world fact");
            }},
            {"set", {String, Integer}, Nil, [&](Args a) -> ScriptValue {
                if (text(a[0]) == "rating") world().uplinkRating = number(a[1]);
                else if (text(a[0]) == "balance") world().account.balance = number(a[1]);
                else if (text(a[0]) == "speed") world().speed = number(a[1]);
                else if (text(a[0]) == "selfDestructed") world().gateway.selfDestructed = number(a[1]) != 0;
                else throw std::invalid_argument("Unknown scenario setting");
                return {};
            }},
            {"convictions", {String}, Nil, [&](Args a) -> ScriptValue {
                world().playerConvictions = text(a[0]);
                return {};
            }},
            {"populate_hosts", {String, Integer, Integer, Integer, String}, Nil, [&](Args a) -> ScriptValue {
                for (int n = 1; n <= number(a[1]); ++n) {
                    auto host = world().hosts.front();
                    host.address = text(a[0]) + std::to_string(n);
                    host.files.emplace(number(a[2]));
                    for (int i = 0; i < number(a[3]); ++i)
                        require(host.files->insert({text(a[4]) + std::to_string(i), 1, 2}).has_value(), "File did not fit");
                    world().hosts.push_back(std::move(host));
                }
                return {};
            }},
            {"reschedule", {String, Integer}, Nil, [&](Args a) -> ScriptValue {
                auto &schedule = world().worldSchedule.value();
                const auto matches = [&](const WorldEvent &event) {
                    return isStatelessPackEvent(event, "hacker-elite", text(a[0]));
                };
                const auto event = std::ranges::find_if(schedule.events, matches);
                require(event != schedule.events.end(), "Missing event to reschedule");
                auto pack = event->pack;
                auto candidate = schedule;
                std::erase_if(candidate.events, matches);
                candidate.insertPack(number(a[1]), std::move(pack));
                schedule = std::move(candidate);
                world().worldNextUpdate = number(a[1]);
                return {};
            }},
            {"world_update", {}, Nil, [&](Args) -> ScriptValue {
                auto update = active->prepareWorldUpdate();
                active->commitSecurity(update);
                return {};
            }},
            {"assignments", {}, Integer, [&](Args) { return assignments.capture(world().missions); }},
            {"board", {}, Integer, [&](Args) { return boards.capture(board()); }},
            {"mission", {String, Integer}, Integer, [&](Args a) { return missions.capture(mission(a)); }},
            {"mission_id", {String, Integer}, Integer, [&](Args a) { return std::int64_t(mission(a).id); }},
            {"mission_text", {String, Integer, String}, String, [&](Args a) {
                const auto &job = mission(a);
                const auto &field = text(a[2]);
                if (field == "definition") return job.definition.value_or("");
                if (field == "details") return formatSessionText(content, shared->locale, job.details);
                if (field == "destination") {
                    const auto *destination = world().findHost(job.links.at(0));
                    require(destination, "Missing mission destination");
                    return formatSessionText(content, shared->locale, destination->name);
                }
                throw std::invalid_argument("Unknown mission field");
            }},
            {"briefing", {Integer}, String, [&](Args a) {
                return formatSessionText(content, shared->locale, offer(a).publicDetails);
            }},
            {"offer_date", {Integer}, Integer, [&](Args a) { return std::int64_t(offer(a).date); }},
            {"add_offer", {Integer, Integer, Integer, Integer, String, String}, Nil, [&](Args a) -> ScriptValue {
                const auto &base = world().missions.at(number(a[0]) - 1);
                SessionMissionOffer item{base, world().date, base.description, std::int32_t(number(a[2])),
                                         std::int32_t(number(a[3]))};
                item.mission.id = number(a[1]);
                item.mission.description = {text(a[4]), text(a[5]), {}};
                board().nextMissionId = std::max(board().nextMissionId, std::uint64_t(item.mission.id) + 1);
                board().offers.push_back(std::move(item));
                return {};
            }},
            {"offer_value", {Integer, String}, Integer, [&](Args a) -> std::int64_t {
                if (text(a[1]) == "payment") return offer(a).mission.payment;
                if (text(a[1]) == "paymentStatus") return offer(a).mission.paymentStatus;
                throw std::invalid_argument("Unknown offer field");
            }},
            {"set_offer", {Integer, String, Integer}, Nil, [&](Args a) -> ScriptValue {
                if (text(a[1]) == "date") offer(a).date = number(a[2]);
                else if (text(a[1]) == "difficulty") offer(a).mission.difficulty = number(a[2]);
                else if (text(a[1]) == "payment") offer(a).mission.payment = number(a[2]);
                else if (text(a[1]) == "maximum") {
                    auto &terms = offer(a).mission.contactTerms;
                    if (!terms) terms.emplace();
                    terms->maximumPayment = number(a[2]);
                } else if (text(a[1]) == "paymentStatus") offer(a).mission.paymentStatus = number(a[2]);
                else throw std::invalid_argument("Unknown offer setting");
                return {};
            }},
            {"remove_offer", {Integer}, Nil, [&](Args a) -> ScriptValue {
                auto &offers = board().offers;
                const auto index = number(a[0]) - 1;
                if (index < 0 || std::size_t(index) >= offers.size()) throw std::out_of_range("Missing offer");
                offers.erase(offers.begin() + index);
                return {};
            }},
            {"visibility", {Integer}, String, [&](Args a) -> std::string {
                try { return active->missionOfferVisible(number(a[0])) ? "visible" : "hidden"; }
                catch (const std::logic_error &) { return "unavailable"; }
            }},
            {"admission", {Integer}, String, [&](Args a) -> std::string {
                try { return std::string(missionAdmissionName(active->prepareMissionAdmission(number(a[0]), content).outcome())); }
                catch (const std::invalid_argument &) { return "invalid"; }
            }}
        });
        ScriptProgram suite(script, utf8(file.filename()), std::move(host), {.hostCalls = 8192});
        const std::array<ScriptValue, 2> args{test.name, retail.empty()};
        std::get<std::monostate>(suite.invoke(!resume ? "run" : "resume", args));
    }
    require(ran, "Unknown scenario requested");
}
} // namespace

int main(int argc, char **argv) {
    try {
        std::string_view selected;
        const bool resume = argc >= 9 && std::string_view(argv[argc - 2]) == "--resume";
        if (resume || (argc >= 9 && std::string_view(argv[argc - 2]) == "--case")) {
            selected = argv[argc - 1];
            argc -= 2;
        }
        require(argc == 7 || argc == 9, "Expected root, ICU, base, font, examples, scenario and optional retail layout/root");
        run(argv[1], argv[2], argv[3], argv[4], argv[5], argc == 9 ? argv[7] : "macos", argc == 9 ? argv[8] : "", argv[6], selected, resume);
        return 0;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
