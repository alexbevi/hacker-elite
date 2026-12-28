// SPDX-License-Identifier: GPL-3.0-or-later
#include "desktop_input.h"
#include "game/file_mission.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include "resources/detail.h"
#include "sdl_wide_main.h"
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <map>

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
struct UnmodeledTask final : Task {
    void tick(std::int32_t) override {}
    void cancel() noexcept override {}
};
template <class F> void rejects(F operation) {
    try {
        operation();
    } catch (const std::exception &) {
        return;
    }
    throw std::runtime_error("Expected stale or unsupported file-target rejection");
}
struct Case {
    std::string name, locale, pack, overlay, fixture;
    bool development;
};

std::vector<Case> discover(const std::string &script, std::string_view selected) {
    std::vector<Case> cases;
    ScriptProgram suite(script, "file server", {
        {"scenario", {String, String, String, String, String, Boolean}, Nil, [&](Args a) -> ScriptValue {
            auto name = leaf(text(a[0]));
            if (!selected.empty() && selected != name) return {};
            if (std::ranges::find(cases, name, &Case::name) != cases.end())
                throw std::runtime_error("Duplicate File Server scenario");
            cases.push_back({name, text(a[1]), text(a[2]), text(a[3]), text(a[4]), std::get<bool>(a[5])});
            return {};
        }}
    });
    std::get<std::monostate>(suite.invoke("cases"));
    require(!cases.empty(), "No matching File Server scenario");
    return cases;
}

SessionHost &testHost(GameSession &session) {
    auto &hosts = session.state()->hosts;
    const auto found = std::ranges::find(hosts, "128.185.0.4", &SessionHost::address);
    if (found == hosts.end()) throw std::runtime_error("Test machine is unavailable");
    return *found;
}

struct Driver {
    DesktopInput &input;
    GameSession &session;
    CatalogLoginData &shared;
    const std::filesystem::path &home;
    Snapshots<std::vector<std::uint8_t>> records;
    Snapshots<Files> saves;
    Snapshots<SessionAccount> accounts;
    Snapshots<FileBank> banks;
    Snapshots<FileData> files;
    std::optional<FileData> detached;
    std::optional<SessionFileTarget> pending;
    std::optional<FileId> oldId;
    GameSession completed;

    Driver(DesktopInput &input, GameSession &session, CatalogLoginData &shared, const std::filesystem::path &home)
        : input(input), session(session), shared(shared), home(home) {}

    SessionState &model() { return completed.state() ? *completed.state() : *session.state(); }
    FileBank &remote() { return testHost(session).files.value(); }

    const FileInstance &source() {
        const auto *file = remote().atMemory(0);
        if (!file) throw std::runtime_error("Missing source file");
        return *file;
    }

    TaskHandle handle(std::int64_t instance) {
        for (const auto &row : session.tasks()->snapshot())
            if (row.handle.instance == std::uint64_t(instance)) return row.handle;
        throw std::runtime_error("Unknown task instance");
    }

    void pointer(int x, int y) {
        SDL_Event move{};
        move.type = SDL_EVENT_MOUSE_MOTION;
        move.motion.windowID = SDL_GetWindowID(input.window);
        check(SDL_RenderCoordinatesToWindow(input.renderer, x, y, &move.motion.x, &move.motion.y));
        input.desktop->event(move, ++input.now);
    }

    void bindSession(std::vector<ScriptHostFunction> &bindings) {
        bindings.insert(bindings.end(), {
            {"link", {String}, Integer, [this](Args a) -> std::int64_t {
                const auto &links = model().links;
                const auto link = std::ranges::find(links, text(a[0]));
                return link == links.end() ? -1 : link - links.begin();
            }},
            {"disk", {}, Integer, [this](Args) { return saves.capture(diskSnapshot(home)); }},
            {"record", {}, Integer, [this](Args) { return records.capture(encodeSessionRecord(model(), *shared.content)); }},
            {"with_log", {String}, Integer, [this](Args a) {
                auto candidate = model();
                auto &computers = candidate.companyWorld->computers;
                auto computer = std::ranges::find(computers, testHost(session).address, &SessionComputer::address);
                require(computer != computers.end() && computer->logs, "File Server lacks a paired log bank");
                computer->logs->append({candidate.date, candidate.route.at(candidate.route.size() - 2), "PLAYER", 1, 0,
                                        {text(a[0])}});
                return records.capture(encodeSessionRecord(candidate, *shared.content));
            }},
            {"authenticated", {}, Boolean, [this](Args) { return session.remotePrincipal() != nullptr; }},
            {"permitted", {}, Boolean, [this](Args) { return session.permitsRemote(RemoteOperation::ListFiles); }},
            {"message", {}, String, [this](Args) { return std::string(input.desktop->messages().text()); }},
            {"speed", {Integer}, Nil, [this](Args a) -> ScriptValue {
                model().speed = number(a[0]);
                return {};
            }},
            {"hover", {String}, Nil, [this](Args a) -> ScriptValue {
                const auto rect = input.button(text(a[0]))->bounds;
                pointer(rect.x + 1, rect.y + 1);
                return {};
            }},
            {"drop", {Integer, Integer}, Nil, [this](Args a) -> ScriptValue {
                pointer(number(a[0]), number(a[1]));
                SDL_Event drop{};
                drop.type = SDL_EVENT_MOUSE_BUTTON_UP;
                drop.button.windowID = SDL_GetWindowID(input.window);
                drop.button.button = SDL_BUTTON_RIGHT;
                input.desktop->event(drop, ++input.now);
                return {};
            }},
        });
    }

    void bindTasks(std::vector<ScriptHostFunction> &bindings) {
        bindings.insert(bindings.end(), {
            {"tutorial", {Boolean}, Integer, [this](Args a) -> std::int64_t {
                if (!std::get<bool>(a[0])) return session.startTutorial(*shared.content, "en").instance;
                input.desktop->runTutorial(input.now);
                session.tasks()->deselect();
                return session.tasks()->first("Tutorial").instance;
            }},
            {"observations", {}, Integer, [this](Args) -> std::int64_t {
                const auto *facts = session.tutorial(session.tasks()->first("Tutorial"));
                if (!facts) throw std::runtime_error("Tutorial was retired");
                return facts->state;
            }},
            {"task", {String}, Integer, [this](Args a) -> std::int64_t { return session.tasks()->first(text(a[0])).instance; }},
            {"launch", {String}, Integer, [this](Args a) -> std::int64_t {
                GatewayDefinitions definitions;
                definitions.load(*shared.resources);
                return session.runInstalledSoftware(text(a[0]), 1, *shared.content, "en", &definitions).value().instance;
            }},
            {"task_row", {Integer}, Integer, [this](Args a) -> std::int64_t {
                const auto tasks = session.tasks()->snapshot();
                return std::ranges::find(tasks, handle(number(a[0])), &TaskRecord::handle) - tasks.begin();
            }},
            {"selected", {}, Integer, [this](Args) -> std::int64_t { return session.tasks()->selected().instance; }},
            {"select", {Integer}, Nil, [this](Args a) -> ScriptValue {
                session.tasks()->select(handle(number(a[0])));
                return {};
            }},
            {"last_target", {Integer}, Boolean, [this](Args a) { return session.tasks()->isLastTarget(handle(number(a[0]))); }},
            {"remove", {Integer}, Boolean, [this](Args a) { return session.tasks()->remove(handle(number(a[0]))); }},
            {"copier", {String}, Integer, [this](Args a) -> std::int64_t {
                const auto *copy = session.fileCopier(session.tasks()->first("File_Copier"));
                if (!copy) throw std::runtime_error("No running copier");
                if (text(a[0]) == "required") return copy->required;
                if (text(a[0]) == "completed") return copy->completed;
                if (text(a[0]) == "phase") return std::int64_t(copy->phase);
                throw std::invalid_argument("Unknown copier field");
            }},
        });
    }

    void bindFiles(std::vector<ScriptHostFunction> &bindings) {
        bindings.insert(bindings.end(), {
            {"reset_bank", {Integer, Integer}, Nil, [this](Args a) -> ScriptValue {
                const auto capacity = number(a[0]);
                if (capacity < 0 || capacity > std::int64_t(FileBank::maxCapacity))
                    throw std::invalid_argument("Invalid fixture capacity");
                remote() = FileBank(capacity);
                for (int i = 0; i < number(a[1]); ++i)
                    require(remote().insert({"Row", 0, 1, 0, 0, 1, 0}).has_value(), "Cannot populate bank");
                return {};
            }},
            {"source_name", {}, String, [this](Args) { return source().data.title; }},
            {"remote_bank", {}, Integer, [this](Args) { return banks.capture(remote()); }},
            {"gateway_bank", {}, Integer, [this](Args) { return banks.capture(model().gateway.files); }},
            {"source_data", {}, Integer, [this](Args) { return files.capture(source().data); }},
            {"placement", {}, Integer, [this](Args) -> std::int64_t {
                return model().gateway.files.findPlacement(source().data).value_or(-1);
            }},
            {"gateway_data", {Integer}, Integer, [this](Args a) -> std::int64_t {
                const auto *file = model().gateway.files.atMemory(number(a[0]));
                return file ? files.capture(file->data) : 0;
            }},
            {"erase", {Integer}, Boolean, [this](Args a) {
                auto &bank = model().gateway.files;
                const auto *file = bank.atMemory(number(a[0]));
                return file && bank.erase(file->id);
            }},
        });
    }

    void bindCommands(std::vector<ScriptHostFunction> &bindings) {
        bindings.insert(bindings.end(), {
            {"reject_direct_entry", {}, Nil, [this](Args) -> ScriptValue {
                rejects([&] { session.prepareRemoteFileTarget(std::nullopt); });
                rejects([&] {
                    const auto operation = RemoteOperation::ListFiles;
                    RemoteView rejected(*input.renderer, ViewSource(shared, *shared.content), input.desktop->buttons(),
                                        input.desktop->messages(), session, input.now, operation,
                                        RemoteView::lookup(*shared.content, operation));
                });
                return {};
            }},
            {"prepare_source", {}, Nil, [this](Args) -> ScriptValue {
                pending = session.prepareRemoteFileTarget(FileSelection{.file = source().id, .memoryStart = 0, .serverRow = 0});
                return {};
            }},
            {"prepare_free", {Integer}, Nil, [this](Args a) -> ScriptValue {
                pending = session.prepareRemoteFileTarget(FileSelection{{}, std::int32_t(number(a[0]))});
                return {};
            }},
            {"prepare_destination", {Integer}, Nil, [this](Args a) -> ScriptValue {
                pending = session.prepareGatewayFileTarget({{}, std::int32_t(number(a[0]))});
                return {};
            }},
            {"discard", {}, Nil, [this](Args) -> ScriptValue {
                pending.reset();
                return {};
            }},
            {"reject_stale", {}, Nil, [this](Args) -> ScriptValue {
                auto &target = pending.value();
                rejects([&] { session.commitFileTarget(target); });
                pending.reset();
                return {};
            }},
            {"unsupported_task", {String}, Integer, [this](Args a) -> std::int64_t {
                return session.tasks()->add(text(a[0]), 1, std::make_unique<UnmodeledTask>()).instance;
            }},
            {"reject_source", {}, Nil, [this](Args) -> ScriptValue {
                const auto id = source().id;
                rejects([&] { session.prepareRemoteFileTarget(FileSelection{id, 0}); });
                return {};
            }},
            {"replace_source", {}, Nil, [this](Args) -> ScriptValue {
                const auto previous = source();
                oldId = previous.id;
                require(remote().erase(previous.id) && remote().insert(previous.data, 0), "Cannot replace source");
                return {};
            }},
            {"check_command_lifetime", {}, Nil, [this](Args) -> ScriptValue {
                auto consumed = session.prepareRemoteFileTarget(std::nullopt);
                auto moved = std::move(consumed);
                rejects([&] { session.commitFileTarget(consumed); });
                session.commitFileTarget(moved);
                rejects([&] { session.commitFileTarget(moved); });
                const auto id = oldId.value();
                rejects([&] { session.prepareRemoteFileTarget(FileSelection{id, 0}); });
                rejects([&] { session.prepareRemoteFileTarget(FileSelection{{}, 1}); });
                return {};
            }},
            {"deselect", {}, Nil, [this](Args) -> ScriptValue {
                session.tasks()->deselect();
                return {};
            }},
            {"disconnect", {}, Nil, [this](Args) -> ScriptValue {
                auto disconnect = session.prepareConnection({"127.0.0.1"}, false, *shared.content);
                session.commitConnection(disconnect);
                return {};
            }},
            {"reconnect", {}, Nil, [this](Args) -> ScriptValue {
                auto reconnect = session.prepareConnection({"127.0.0.1", testHost(session).address}, true, *shared.content);
                session.commitConnection(reconnect);
                auto auth = session.prepareAuthentication("admin", "rosebud");
                session.commitAuthentication(auth.value());
                return {};
            }},
        });
    }

    void bindMail(std::vector<ScriptHostFunction> &bindings) {
        bindings.insert(bindings.end(), {
            {"connected", {}, Boolean, [this](Args) { return model().connected; }},
            {"store", {}, Nil, [this](Args) -> ScriptValue {
                input.desktop->storeState();
                return {};
            }},
            {"contact", {}, String, [this](Args) { return model().missions.at(0).contact; }},
            {"mission_count", {}, Integer, [this](Args) -> std::int64_t { return model().missions.size(); }},
            {"claim_matches", {}, Boolean, [this](Args) {
                const auto &mission = model().missions.at(0);
                return model().draft.claims == std::vector<MissionClaim>{{mission.id,
                    formatSessionText(*shared.content, shared.locale, mission.description)}};
            }},
            {"mission_complete", {}, Boolean, [this](Args) {
                const auto &draft = model().draft;
                FileMissionRule evaluator(*shared.content);
                return evaluator.evaluate(model().missions.at(0), draft, draft.claims.at(0)) == FileMissionOutcome::Completed;
            }},
            {"attachment", {}, Integer, [this](Args) -> std::int64_t {
                const auto &data = model().draft.attachment;
                return data ? files.capture(*data) : 0;
            }},
            {"swap_attachment", {}, Nil, [this](Args) -> ScriptValue {
                detached.swap(model().draft.attachment);
                return {};
            }},
            {"draft_empty", {}, Boolean, [this](Args) { return model().draft == SessionDraft{}; }},
            {"pending_count", {}, Integer, [this](Args) -> std::int64_t { return model().mail->pending.size(); }},
            {"pending_attachment", {}, Integer, [this](Args) {
                return files.capture(model().mail->pending.at(0).draft.attachment.value());
            }},
            {"cursor", {}, Integer, [this](Args) -> std::int64_t { return model().worldNextUpdate; }},
            {"advance_to", {Integer}, Nil, [this](Args a) -> ScriptValue {
                model().date = std::max(model().date, std::uint32_t(number(a[0])));
                return {};
            }},
            {"account", {}, Integer, [this](Args) { return accounts.capture(model().account); }},
            {"balance", {}, Integer, [this](Args) -> std::int64_t { return model().account.balance; }},
            {"receipts", {}, Integer, [this](Args) -> std::int64_t { return model().account.logs.size(); }},
            {"messages", {}, Integer, [this](Args) -> std::int64_t { return model().messages.size(); }},
            {"rating", {}, Integer, [this](Args) -> std::int64_t { return model().uplinkRating; }},
            {"save", {}, Nil, [this](Args) -> ScriptValue {
                session.save(*shared.sessions, *shared.content);
                return {};
            }},
            {"draft_restored", {}, Boolean, [this](Args) {
                const auto saved = shared.sessions->load(model().profile, *shared.content);
                return saved && saved->state.draft == model().draft;
            }},
            {"reopen", {}, Nil, [this](Args) -> ScriptValue {
                auto candidate = prepareSession(*shared.sessions, *shared.content, session.state()->profile, {});
                completed.publish(candidate, *shared.content);
                return {};
            }},
        });
    }

    void play(const std::filesystem::path &root, const std::string &script, const std::string &name, bool development) {
        auto bindings = input.bindings(shared.assets->theme, root, "storage");
        bindSession(bindings);
        bindTasks(bindings);
        bindFiles(bindings);
        bindCommands(bindings);
        bindMail(bindings);
        ScriptProgram suite(script, "file server", std::move(bindings), {.hostCalls = 4096});
        const std::array<ScriptValue, 3> arguments{name, development, std::getenv("HE_FILE_SERVER_CAPTURE") != nullptr};
        std::get<std::monostate>(suite.invoke("run", arguments));
    }
};

void run(const std::filesystem::path &root, const std::filesystem::path &data, const std::filesystem::path &base,
         const std::filesystem::path &font, std::string variant, const std::filesystem::path &retail) {
    check(SDL_Init(SDL_INIT_VIDEO));
    struct Quit {
        ~Quit() { SDL_Quit(); }
    } quit;
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("File server", 1024, 768, 0),
                                                                     SDL_DestroyWindow);
    check(bool(window));
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(), nullptr),
                                                                           SDL_DestroyRenderer);
    check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(), 1024, 768, SDL_LOGICAL_PRESENTATION_LETTERBOX));
    const auto bytes = Detail::readFile(root / "file_server.lua", maxScriptSourceBytes);
    const std::string script(bytes.begin(), bytes.end());
    const auto *selected = std::getenv("HE_FILE_SERVER_CASE");
    const auto cases = discover(script, selected ? selected : "");
    for (const auto &item : cases) {
        std::cout << "Checking " << item.name << std::endl;
        const auto home = root / (item.name + "-profiles");
        std::filesystem::create_directory(home);
        std::vector<std::string> args{"test",       "--login",  variant,      utf8(retail.empty() ? root : retail),
                                      utf8(data),   utf8(base), "--profiles", utf8(home),
                                      "--fallback", utf8(font), "--locale",   item.locale};
        const bool development = retail.empty() && item.development;
        if (development) args.insert(args.end(), {"--pack", utf8(root / "storage"), "--dev-pack", utf8(base)});
        for (const auto &pack : {item.pack, item.overlay})
            if (!pack.empty()) args.insert(args.end(), {"--pack", utf8(root / leaf(pack))});
        std::vector<char *> argv;
        for (auto &arg : args)
            argv.push_back(arg.data());
        auto shared = loadCatalogLogin(static_cast<int>(argv.size()), argv.data(), 1);
        OnboardingProfile profile{{"Agent", "file-page-private-key"},
                                  {3, true},
                                  OnboardingProfile::Stage::GatewaySelected,
                                  captureOnboardingIdentity(*shared->content)};
        require(shared->onboarding->create(profile).succeeded() && shared->onboarding->complete(profile).succeeded(),
                "Cannot create file page profile");
        profile.stage = OnboardingProfile::Stage::GatewayConnected;
        auto state =
            createSession(*shared->content, profile, Image{594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)},
                          SessionRandom(12345));
        state.companyWorld.emplace();
        state.companyWorld->companies.push_back({"Uplink", "internal@Uplink.net", {}, 1});
        SessionComputer test{"128.185.0.4", "Uplink Test Machine", "Uplink", {0, 30, 1, {{4, 1, true, false}}},
                             30, true, true, {}};
        test.records.append({{"Name", "admin"}, {"Password", "rosebud"}, {"Security", "1"}});
        if (item.fixture == "firewall")
            test.security.systems.push_back({2, 1, true, false});
        SessionComputer internal{"128.185.0.8", "Uplink Internal Services System", "Uplink", {0, 5, 9, {}},
                                 300, true, true, {}};
        internal.records.append({{"Name", profile.registration.name}, {"Password", profile.registration.password},
                                 {"Security", "5"}});
        state.companyWorld->computers = {std::move(test), std::move(internal)};
        state.initializedWorld.emplace();
        state.initializedWorld->roles.emplace(InitializedComputerRole::UplinkTest, "128.185.0.4");
        state.initializedWorld->roles.emplace(InitializedComputerRole::UplinkInternal, "128.185.0.8");
        for (auto &host : state.hosts)
            if (state.initializedWorld->role(host.address)) host.targetable = false;
        state.bootComplete = true;
        state.codes.push_back({"128.185.0.4", "CODE:'rosebud'"});
        shared->sessions->save(state, *shared->content);
        GameSession session;
        auto opening = prepareSession(*shared->sessions, *shared->content, profile, {});
        session.publish(opening, *shared->content);
        if (item.fixture == "missing") testHost(session).files.reset();
        if (item.fixture == "fragmented") {
            testHost(session).files = FileBank(40);
            for (int i = 0; i < 20; ++i)
                require(testHost(session).files->insert({"Repeated title", 0, 1, 0, 0, 1, 0}, 2 * i).has_value(),
                        "Cannot prepare fragmented bank");
        }
        if (item.fixture == "tools") {
            auto connection = session.prepareConnection({"127.0.0.1", "128.185.0.8"}, true, *shared->content);
            session.commitConnection(connection);
            auto auth = session.prepareAuthentication("Agent", "file-page-private-key");
            require(bool(auth), "Cannot authenticate real purchases");
            session.commitAuthentication(*auth);
            for (const auto offer : {"password-breaker", "trace-tracker"}) {
                auto purchase = session.prepareSoftwarePurchase(offer, 1, *shared->content);
                require(purchase.outcome() == SoftwarePurchaseOutcome::Purchased, "Cannot purchase target test tool");
                session.commitSoftwarePurchase(purchase, *shared->content);
            }
            auto disconnect = session.prepareConnection({"127.0.0.1"}, false, *shared->content);
            session.commitConnection(disconnect);
        }
        rejects([&] { session.prepareRemoteFileTarget(std::nullopt); });
        Desktop desktop(*renderer, *shared, session, *session.state(), 0, Desktop::Entry::Restored);
        desktop.start(0);
        std::uint32_t now = 1000;
        DesktopInput input{renderer.get(), window.get(), &desktop, now, {}};
        Driver(input, session, *shared, home).play(root, script, item.name, development);
    }
    std::cout << "File Server scenarios passed: " << cases.size() << '\n';
}
} // namespace
#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
    SDL_SetMainReady();
#else
int main(int argc, char *argv[]) {
#endif
    try {
        if (argc != 5 && argc != 7) return 2;
        run(std::filesystem::path(argv[1]), std::filesystem::path(argv[2]), std::filesystem::path(argv[3]),
            std::filesystem::path(argv[4]), argc == 7 ? std::filesystem::path(argv[5]).string() : "macos",
            argc == 7 ? std::filesystem::path(argv[6]) : std::filesystem::path{});
        return 0;
    } catch (const std::exception &why) {
        std::cerr << why.what() << '\n';
        return 1;
    }
}
