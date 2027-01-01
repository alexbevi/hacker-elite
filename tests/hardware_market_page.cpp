// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/frontend.h"
#include "game/hardware_market.h"
#include "game/session_creation.h"
#include "inspection_scenario.h"
#include "scheduled_event_fixture.h"
#include "session_record_frame.h"
#include "profiles/onboarding_identity.h"
#include "sdl_wide_main.h"
#include <algorithm>
#include <array>
#include <cstdlib>
#include <iostream>
#include <ranges>

using namespace HackerElite;
namespace {
void require(bool valid, const char *reason) {
    if (!valid) throw std::runtime_error(reason);
}
void sdl(bool valid) { require(valid, SDL_GetError()); }
std::string utf8(const std::filesystem::path &path) {
    const auto text = path.u8string();
    return {text.begin(), text.end()};
}
std::vector<WorldEvent> hardwareEvents(const SessionState &state) {
    std::vector<WorldEvent> found;
    for (const auto &event : state.worldSchedule->events)
        if (isHardwareOrderEvent(event)) found.push_back(event);
    return found;
}
void deferOtherEvents(SessionState &state, std::uint32_t until) {
    for (auto &event : state.worldSchedule->events) {
        if (isHardwareOrderEvent(event)) continue;
        event.date = until;
        if (isLoanInterestEvent(event)) state.loanInterestNext = until;
    }
    std::ranges::sort(state.worldSchedule->events, {}, [](const auto &event) {
        return std::pair{event.date, event.sequence};
    });
}

void writeLegacyHardwareOrders(const std::filesystem::path &home, const StoredSession &saved,
                               std::size_t expectedRows) {
    auto body = nlohmann::json::parse(saved.record.begin() + 8, saved.record.end() - 4);
    std::size_t written = 0;
    for (auto &row : body.at("state").at("world_schedule").at("events")) {
        if (row.at("kind") != "pack-stateless") continue;
        const auto &pack = row.at("pack");
        if (pack.at("owner") != "hacker-elite") continue;
        const auto name = pack.at("name").get<std::string>();
        if (name != hardwareWarningEventName && name != hardwareInstallEventName) continue;
        row["hardware"] = nlohmann::json::parse(pack.at("payload").get<std::string>());
        row["kind"] = name;
        row.erase("pack");
        ++written;
    }
    require(written == expectedRows, "Saved fixture has the wrong number of hardware events");
    Test::writeSessionWireFrame(home / ("Agent.state" + std::to_string(saved.slot)), body);
}

void runHardwareDeliveryScenario(const std::filesystem::path &root, const std::filesystem::path &base,
                                 const CatalogLoginData &shared, const OnboardingProfile &profile) {
    using Test::Scenario::leaf;
    using Test::Scenario::Snapshots;
    using enum ScriptKind;
    using Args = std::span<const ScriptValue>;
    std::unique_ptr<ContentSet> content;
    std::unique_ptr<GameSession> session;
    Snapshots<std::vector<std::uint8_t>> records;
    Snapshots<std::vector<std::uint8_t>> saves;
    Snapshots<SessionGateway> hardware;
    Snapshots<FileBank> fileBanks;
    Snapshots<std::vector<WorldEvent>> queues;
    Snapshots<std::vector<std::string>> notices;
    Snapshots<SessionRandomState> seeds;
    unsigned reopenCount = 0;
    const auto world = [&]() -> SessionState & { return *session->state(); };
    const auto bytes = Detail::readFile(root / "hardware_delivery.lua", maxScriptSourceBytes);
    ScriptProgram suite(std::string(bytes.begin(), bytes.end()), "hardware_delivery.lua", {
        {"restore", {String}, Nil, [&](Args args) -> ScriptValue {
            std::vector packs{base};
            const auto &pack = std::get<std::string>(args[0]);
            if (!pack.empty()) packs.push_back(root / leaf(pack));
            auto selected = std::make_unique<ContentSet>(ContentSet::load(packs, &shared.data));
            auto opened = prepareSession(*shared.sessions, *selected, profile, {}, {}, nullptr, shared.resources->reader());
            auto next = std::make_unique<GameSession>();
            next->publish(opened, *selected);
            session = std::move(next);
            content = std::move(selected);
            const auto deadline = Test::firstScheduledDeadline(*world().worldSchedule, hardwareInstallEventName);
            deferOtherEvents(world(), deadline.value() + 100);
            return {};
        }},
        {"deadline", {Boolean}, Integer, [&](Args args) -> std::int64_t {
            const auto type = std::get<bool>(args[0]) ? hardwareWarningEventName : hardwareInstallEventName;
            return Test::firstScheduledDeadline(*world().worldSchedule, type).value_or(0);
        }},
        {"pending", {}, Integer, [&](Args) -> std::int64_t { return hardwareEvents(world()).size(); }},
        {"rename_hardware_event", {Boolean}, Nil, [&](Args args) -> ScriptValue {
            const auto warning = std::get<bool>(args[0]);
            auto &events = world().worldSchedule->events;
            const auto event = std::ranges::find_if(events, [warning](const WorldEvent &entry) {
                return isHardwareOrderEvent(entry) && isHardwareWarningEvent(entry) == warning;
            });
            require(event != events.end() && event->pack.has_value(), "Missing saved hardware order event");
            event->pack->owner = "org.example.flow";
            event->pack->name = "copied-hardware-order";
            return {};
        }},
        {"paid", {}, Integer, [&](Args) -> std::int64_t {
            std::int64_t total = 0;
            for (const auto &event : hardwareEvents(world()))
                if (!isHardwareWarningEvent(event)) total += hardwareEventOrder(event).price;
            return total;
        }},
        {"at", {Integer}, Nil, [&](Args args) -> ScriptValue {
            world().date = static_cast<std::uint32_t>(std::get<std::int64_t>(args[0]));
            world().worldNextUpdate = 0;
            return {};
        }},
        {"dispatch", {}, Boolean, [&](Args) -> ScriptValue {
            try {
                auto update = session->prepareWorldUpdate();
                session->commitSecurity(update);
                return true;
            } catch (const std::runtime_error &failure) {
                if (std::string_view(failure.what()) != "Scheduled world event evaluation failed") throw;
                return false;
            }
        }},
        {"record", {}, Integer, [&](Args) { return records.capture(encodeSessionRecord(world(), *content)); }},
        {"saved", {}, Integer, [&](Args) { return saves.capture(shared.sessions->load(profile, *content).value().record); }},
        {"queue", {}, Integer, [&](Args) { return queues.capture(hardwareEvents(world())); }},
        {"hardware", {}, Integer, [&](Args) {
            auto gateway = world().gateway;
            gateway.proximity.reset();
            return hardware.capture(std::move(gateway));
        }},
        {"file_bank", {}, Integer, [&](Args) { return fileBanks.capture(world().gateway.files); }},
        {"file_at", {Integer}, String, [&](Args args) -> ScriptValue {
            const auto slot = std::get<std::int64_t>(args[0]);
            const auto &files = world().gateway.files;
            require(slot >= 0 && std::uint64_t(slot) < files.memory().size(), "Unknown delivery fixture slot");
            const auto *entry = files.atMemory(static_cast<std::int32_t>(slot));
            return entry ? entry->data.title : std::string{};
        }},
        {"rng", {}, Integer, [&](Args) { return seeds.capture(world().randomSeed); }},
        {"fill_storage", {}, Nil, [&](Args) -> ScriptValue {
            auto &files = world().gateway.files;
            while (std::ranges::find(files.memory(), -1) != files.memory().end())
                require(files.insert({"Driver fixture filler", 0, 1}).has_value(), "Cannot fill delivery fixture file bank");
            return {};
        }},
        {"grow_storage", {Integer}, Nil, [&](Args args) -> ScriptValue {
            auto &gateway = world().gateway;
            const auto capacity = std::get<std::int64_t>(args[0]);
            require(capacity >= gateway.memory && capacity <= std::int64_t(FileBank::maxCapacity),
                    "Invalid delivery fixture capacity");
            gateway.files.grow(static_cast<std::size_t>(capacity));
            gateway.memory = static_cast<std::uint32_t>(capacity);
            return {};
        }},
        {"remove_storage_filler", {}, Nil, [&](Args) -> ScriptValue {
            auto &files = world().gateway.files;
            const auto filler = std::ranges::find_if(files.entries(), [](const auto &entry) {
                return entry && entry->data.title == "Driver fixture filler";
            });
            require(filler != files.entries().end() && files.erase((*filler)->id), "Cannot free delivery fixture slot");
            return {};
        }},
        {"security_devices", {}, Integer, [&](Args) -> std::int64_t { return world().gateway.security.size(); }},
        {"has_device", {String}, Boolean, [&](Args args) {
            const auto &name = std::get<std::string>(args[0]);
            return std::ranges::find(world().gateway.security, name) != world().gateway.security.end();
        }},
        {"reopen_delivery", {}, Nil, [&](Args) -> ScriptValue {
            const auto directory = root / ("hardware-delivery-save-" + std::to_string(++reopenCount));
            require(std::filesystem::create_directory(directory), "Cannot create isolated hardware session storage");
            const OnboardingProfiles onboarding(directory);
            auto checkpoint = profile;
            checkpoint.stage = OnboardingProfile::Stage::GatewaySelected;
            require(onboarding.create(checkpoint).succeeded() && onboarding.complete(checkpoint).succeeded(),
                    "Cannot complete isolated hardware profile");
            const SessionStorage storage(directory);
            auto snapshot = world();
            snapshot.generation = 0;
            storage.save(snapshot, *content);
            auto opened = prepareSession(storage, *content, profile, {}, {}, nullptr, shared.resources->reader());
            auto next = std::make_unique<GameSession>();
            next->publish(opened, *content);
            session = std::move(next);
            return {};
        }},
        {"gateway_definition", {}, String, [&](Args) { return world().gateway.definition; }},
        {"release_gateway", {String, Number}, String, [&](Args args) -> std::string {
            const auto task = session->runInstalledSoftware(std::get<std::string>(args[0]),
                static_cast<float>(std::get<double>(args[1])), *content, "en");
            require(task.has_value(), "Restored driver failed to launch");
            try {
                auto release = session->prepareGatewayDestruction(*task, *content);
                if (!release) return "unavailable";
                session->commitSecurity(*release);
                require(world().gateway.selfDestructed, "Gateway replacement did not publish");
                return "replaced";
            } catch (const std::runtime_error &error) {
                if (std::string_view(error.what()).find("Gateway replacement definition is out of range") ==
                    std::string_view::npos) throw;
                return "rejected";
            }
        }},
        {"driver_count", {String, Integer, Number}, Integer, [&](Args args) -> std::int64_t {
            const FileData driver{std::get<std::string>(args[0]), 2, static_cast<std::int32_t>(std::get<std::int64_t>(args[1])),
                                  0, 0, static_cast<float>(std::get<double>(args[2])), 2};
            return std::ranges::count_if(world().gateway.files.entries(), [&](const auto &entry) {
                return entry && entry->data == driver;
            });
        }},
        {"proximity", {}, Integer, [&](Args) -> std::int64_t { return world().gateway.proximity.value(); }},
        {"balance", {}, Integer, [&](Args) -> std::int64_t { return world().account.balance; }},
        {"messages", {}, Integer, [&](Args) -> std::int64_t { return world().messages.size(); }},
        {"delivery_notices", {Integer}, Integer, [&](Args args) {
            const auto start = std::get<std::int64_t>(args[0]);
            const auto &messages = world().messages;
            require(start >= 0 && start <= std::ssize(messages), "Invalid delivery notice index");
            std::vector<std::string> snapshot;
            for (const auto &notice : std::span(messages).subspan(static_cast<std::size_t>(start))) {
                const auto &item = notice.body.references.at("item");
                snapshot.push_back(notice.sender);
                snapshot.push_back(formatSessionText(*content, "en", notice.from));
                snapshot.push_back(formatSessionText(*content, "en", notice.subject));
                snapshot.push_back(formatSessionText(*content, "en", notice.body));
                snapshot.push_back(item.key);
                snapshot.push_back(std::to_string(std::get<std::int64_t>(item.arguments.at("amount"))));
            }
            return notices.capture(std::move(snapshot));
        }},
        {"fill_inbox", {Integer}, Nil, [&](Args args) -> ScriptValue {
            auto &state = world();
            const auto count = std::get<std::int64_t>(args[0]);
            require(!state.messages.empty() && count >= std::ssize(state.messages) && count <= 256,
                    "Invalid refund inbox fixture size");
            auto notice = state.messages.back();
            while (std::ssize(state.messages) < count) {
                notice.id = state.mail->nextMessageId++;
                state.messages.push_back(notice);
            }
            return {};
        }},
        {"delete_last_mail", {}, Nil, [&](Args) -> ScriptValue {
            const auto &inbox = world().messages;
            require(!inbox.empty(), "Refund fixture inbox is empty");
            auto deletion = prepareSessionCommand(*session,
                DeleteInboxMessage{session->revision(), inbox.size() - 1, inbox.back().id});
            deletion.commit(*session);
            return {};
        }},
        {"sender", {}, String, [&](Args) { return world().messages.back().sender; }},
        {"subject", {}, String, [&](Args) { return world().messages.back().subject.key; }},
        {"body", {}, String, [&](Args) { return formatSessionText(*content, "en", world().messages.back().body); }},
    }, {.hostCalls = 640});
    suite.invoke("run");
    suite.invoke("notice_replay");
    suite.invoke("partial_refunds");
    suite.invoke("driver_placement");
    suite.invoke("driver_slot_selection");
    suite.invoke("reject_renamed_orders");
}

struct WorkCounter final : Task {
    explicit WorkCounter(std::shared_ptr<unsigned> count) : work(std::move(count)) {}
    void tick(std::int32_t units) override { *work += units; }
    void cancel() noexcept override {}
    std::shared_ptr<unsigned> work;
};

void installedProgramsJourney(SDL_Window &window, SDL_Renderer &renderer, const CatalogLoginData &shared,
                              GameSession &session, const std::filesystem::path &root, bool custom,
                              std::string_view singleScenario = {}) {
    using namespace Test::Scenario;
    auto &state = *session.state();
    const auto &gateway = state.gateway;
    state.gateway.upgrades.push_back("HUD_ConnectionAnalysis");
    state.gateway.upgrades.push_back("HUD_LANView");
    Desktop desktop(renderer, shared, session, state, 0, Desktop::Entry::Restored);
    desktop.start(0);
    std::int64_t terminalPublications = 0;
    if (singleScenario == "terminal_deferred") {
        desktop.setTerminalPublication([&](Desktop::LiveEnding ending, const SessionState &, std::uint32_t,
                                          const Desktop::TerminalAcceptance &accept) {
            require(ending == Desktop::LiveEnding::GatewayLoss, "Unexpected deferred terminal publication");
            (void)accept();
            ++terminalPublications;
        });
    }
    const Test::InspectionScenario scenario(renderer, window, root, "gateway_devices.lua");
    Snapshots<SessionGateway> gatewaySnapshots;
    Snapshots<FileBank> fileSnapshots;
    Snapshots<TaskHandle> taskHandles;
    const auto work = std::make_shared<unsigned>(0);
    const auto saved = shared.sessions->load(state.profile, *shared.content);
    const auto capturedTask = [&](Args args) { return taskHandles.at(number(args[0])); };

    const std::vector<ScriptHostFunction> bindings{
        {"custom", {}, Boolean, [&](Args) { return custom; }},
        {"task_instance", {String}, Integer, [&](Args args) {
            return std::int64_t(session.tasks()->first(text(args[0])).instance);
        }},
        {"selected_task", {}, Integer, [&](Args) { return std::int64_t(session.tasks()->selected().instance); }},
        {"selected_title", {}, String, [&](Args) {
            const auto task = session.tasks()->record(session.tasks()->selected());
            return task ? task->title : std::string{};
        }},
        {"capture_selected_task", {}, Integer, [&](Args) { return taskHandles.capture(session.tasks()->selected()); }},
        {"task_live", {Integer}, Boolean, [&](Args args) { return session.tasks()->contains(capturedTask(args)); }},
        {"task_version", {Integer}, Number, [&](Args args) {
            const auto task = session.tasks()->record(capturedTask(args));
            return task ? double(task->version) : 0.0;
        }},
        {"remove_task", {Integer}, Boolean, [&](Args args) { return session.tasks()->remove(capturedTask(args)); }},
        {"add_work_counter", {String}, Integer, [&](Args args) {
            *work = 0;
            return taskHandles.capture(session.tasks()->add(text(args[0]), 1, std::make_unique<WorkCounter>(work)));
        }},
        {"work_count", {}, Integer, [&](Args) { return std::int64_t(*work); }},
        {"install_program", {String, Number, Integer, Integer}, Integer, [&](Args args) -> std::int64_t {
            return state.gateway.files.insert({
                text(args[0]), 2, std::int32_t(number(args[2])), 0, 0,
                float(std::get<double>(args[1])), std::int32_t(number(args[3]))
            }).value_or(0);
        }},
        {"erase_program", {Integer}, Boolean, [&](Args args) { return state.gateway.files.erase(number(args[0])); }},
        {"set_campaign_fact", {String, Integer}, Nil, [&](Args args) -> ScriptValue {
            state.campaignState.set(baseCampaignOwner, text(args[0]), number(args[1]));
            return {};
        }},
        {"played_sounds", {String, String}, String, [&](Args args) {
            std::string resources;
            for (const auto &command : desktop.takeSoundCommands()) {
                const auto *play = std::get_if<PlaySound>(&command);
                if (!play || (play->resource != text(args[0]) && play->resource != text(args[1]))) continue;
                if (!resources.empty()) resources += '\n';
                resources += play->resource;
            }
            return resources;
        }},
        {"update_notice", {Integer}, Nil, [&](Args args) -> ScriptValue {
            desktop.messages().update(number(args[0]), false);
            return {};
        }},
        {"notice", {}, String, [&](Args) { return std::string(desktop.messages().text()); }},
        {"set_speed", {Integer}, Nil, [&](Args args) -> ScriptValue {
            state.speed = number(args[0]);
            return {};
        }},
        {"make_world_due", {}, Integer, [&](Args) {
            state.worldNextUpdate = state.date - 1;
            return std::int64_t(state.worldNextUpdate);
        }},
        {"world_cursor", {}, Integer, [&](Args) { return std::int64_t(state.worldNextUpdate); }},
        {"speed", {}, Integer, [&](Args) { return std::int64_t(state.speed); }},
        {"set_proximity", {Integer}, Nil, [&](Args args) -> ScriptValue {
            state.gateway.proximity = number(args[0]);
            return {};
        }},
        {"set_gateway_instance", {Integer}, Nil, [&](Args args) -> ScriptValue {
            state.gateway.instanceId = number(args[0]);
            return {};
        }},
        {"gateway_snapshot", {}, Integer, [&](Args) { return gatewaySnapshots.capture(gateway); }},
        {"files_snapshot", {}, Integer, [&](Args) { return fileSnapshots.capture(gateway.files); }},
        {"has_device", {String}, Boolean, [&](Args args) {
            return std::ranges::find(gateway.security, text(args[0])) != gateway.security.end();
        }},
        {"set_device", {String, Boolean}, Nil, [&](Args args) -> ScriptValue {
            auto &devices = state.gateway.security;
            if (std::get<bool>(args[1])) devices.push_back(text(args[0]));
            else std::erase(devices, text(args[0]));
            return {};
        }},
        {"gateway_replaced", {}, Boolean, [&](Args) { return gateway.selfDestructed; }},
        {"terminal_publications", {}, Integer, [&](Args) { return terminalPublications; }},
        {"gateway_definition", {}, String, [&](Args) { return gateway.definition; }},
        {"gateway_number", {String}, Integer, [&](Args args) -> std::int64_t {
            const auto &field = text(args[0]);
            if (field == "instance") return gateway.instanceId.value_or(-1);
            if (field == "proximity") return gateway.proximity.value_or(-1);
            if (field == "devices") return gateway.security.size();
            if (field == "upgrades") return gateway.upgrades.size();
            if (field == "cpus") return gateway.cpus.size();
            if (field == "cpu") return gateway.cpus.empty() ? 0 : gateway.cpus.front();
            if (field == "memory") return gateway.memory;
            if (field == "modem") return gateway.modem;
            throw std::invalid_argument("Unknown Gateway fixture field: " + field);
        }},
        {"balance", {}, Integer, [&](Args) { return std::int64_t(state.account.balance); }},
        {"link_index", {String}, Integer, [&](Args args) -> std::int64_t {
            const auto link = std::ranges::find(state.links, text(args[0]));
            return link == state.links.end() ? -1 : link - state.links.begin();
        }},
        {"connected", {}, Boolean, [&](Args) { return state.connected; }},
        {"route_address", {Integer}, String, [&](Args args) {
            const auto index = std::size_t(number(args[0]));
            return index > 0 && index <= state.route.size() ? state.route[index - 1] : std::string{};
        }},
        {"file_entry_count", {}, Integer, [&](Args) { return std::int64_t(gateway.files.entries().size()); }},
        {"file_id", {Integer}, Integer, [&](Args args) -> std::int64_t {
            const auto &file = gateway.files.entries().at(number(args[0]) - 1);
            return file ? file->id : 0;
        }},
        {"has_file", {Integer}, Boolean, [&](Args args) { return bool(gateway.files.find(number(args[0]))); }},
        {"file_at", {Integer}, String, [&](Args args) {
            const auto *file = gateway.files.atMemory(number(args[0]));
            return file ? file->data.title : std::string{};
        }},
        {"storage_unchanged", {}, Boolean, [&](Args) {
            const auto current = shared.sessions->load(state.profile, *shared.content);
            return saved && current && saved->record == current->record;
        }},
        {"world_round_trips", {}, Boolean, [&](Args) {
            const auto &content = *shared.content;
            return decodeSessionRecord(encodeSessionRecord(state, content), state.profile, content).sameWorld(state);
        }},
    };
    if (!singleScenario.empty()) {
        scenario(std::string(singleScenario), desktop, shared, 1000, bindings);
    } else {
        const auto now = scenario("play", desktop, shared, 1000, bindings);
        scenario("campaign_programs", desktop, shared, now, bindings);
    }
}

void gatewayLossJourney(SDL_Window &window, SDL_Renderer &renderer, CatalogLoginData &shared,
                        const OnboardingProfile &profile, const std::filesystem::path &root,
                        std::string_view variant, std::string_view operation) {
    using enum ScriptKind;
    using namespace Test::Scenario;
    Frontend front(window, renderer, shared, 0);
    std::uint32_t now = 0;
    std::optional<SessionState> liveBefore;
    const auto before = shared.sessions->load(profile, *shared.content);
    const auto buttons = [&]() -> ButtonManager & {
        if (auto *desktop = front.desktop()) return desktop->buttons();
        if (auto *ending = front.connectionLost()) return ending->buttons;
        throw std::runtime_error("Gateway loss scenario has no active controls");
    };
    const auto pointer = [&](Args a, bool hover) -> ScriptValue {
        const auto control = buttons().get(text(a[0]));
        require(bool(control), "Missing gateway loss control");
        float x = 0, y = 0;
        sdl(SDL_RenderCoordinatesToWindow(&renderer, control->bounds.x + 2.f, control->bounds.y + 2.f, &x, &y));
        SDL_Event event{};
        if (hover) {
            event.type = SDL_EVENT_MOUSE_MOTION;
            event.motion.windowID = SDL_GetWindowID(&window);
            event.motion.x = x;
            event.motion.y = y;
        } else {
            event.type = SDL_EVENT_MOUSE_BUTTON_UP;
            event.button.windowID = SDL_GetWindowID(&window);
            event.button.button = SDL_BUTTON_LEFT;
            event.button.x = x;
            event.button.y = y;
        }
        front.event(event, ++now);
        return {};
    };
    const auto script = Detail::readFile(root / "gateway_loss.lua", maxScriptSourceBytes);
    ScriptProgram suite(std::string(script.begin(), script.end()), "gateway_loss.lua", {
        {"login", {}, Nil, [&](Args) -> ScriptValue {
            require(front.login() && front.login()->input.replace("userid_name", profile.registration.name) &&
                        front.login()->input.replace("userid_code", "irrelevant"),
                    "Gateway loss fixture could not fill Login");
            SDL_Event event{};
            event.type = SDL_EVENT_KEY_DOWN;
            event.key.key = SDLK_RETURN;
            event.key.windowID = SDL_GetWindowID(&window);
            front.event(event, ++now);
            return {};
        }},
        {"surface", {}, String, [&](Args) {
            if (front.desktop() && front.session()) return std::string("desktop");
            if (front.connectionLost() && !front.disavowed() && !front.desktop() && !front.session() && !front.obituary())
                return std::string("connection-lost");
            if (front.login() && !front.session() && !front.connectionLost()) return std::string("login");
            return std::string{};
        }},
        {"operation", {}, String, [&](Args) { return std::string(front.connectionLost()->form.operation()); }},
        {"mouse", {String, Boolean}, Nil, [&](Args a) { return pointer(a, std::get<bool>(a[1])); }},
        {"point_at", {String}, Nil, [&](Args a) { return pointer(a, true); }},
        {"tick", {Integer}, Nil, [&](Args a) -> ScriptValue {
            const auto elapsed = number(a[0]);
            if (elapsed == 1) SDL_Delay(1);
            front.update(now += elapsed);
            return {};
        }},
        {"find_control", {String, String}, String, [&](Args a) {
            for (const auto &row : buttons().drawing())
                if (row.button->id().starts_with(text(a[0])) && row.button->caption.starts_with(text(a[1])))
                    return row.button->id();
            return std::string{};
        }},
        {"exists", {String}, Boolean, [&](Args a) { return bool(buttons().get(text(a[0]))); }},
        {"caption", {String}, String, [&](Args a) {
            const auto control = buttons().get(text(a[0]));
            require(bool(control), "Missing gateway loss caption");
            return control->caption;
        }},
        {"capture_world", {}, Nil, [&](Args) -> ScriptValue { liveBefore = *front.session(); return {}; }},
        {"same_world", {}, Boolean, [&](Args) {
            return front.session() && liveBefore && liveBefore->sameWorld(*front.session());
        }},
        {"failed", {}, Boolean, [&](Args) { return front.failed(); }},
        {"generation", {}, Integer, [&](Args) { return std::int64_t(front.session()->generation); }},
        {"replaced", {}, Boolean, [&](Args) { return front.session()->gateway.selfDestructed; }},
        {"route", {}, String, [&](Args) { return front.session()->route.back(); }},
        {"connected", {}, Boolean, [&](Args) { return front.session()->connected; }},
        {"same_save", {}, Boolean, [&](Args) {
            const auto current = shared.sessions->load(profile, *shared.content);
            return before && current && current->record == before->record;
        }},
        {"saved_replacement", {Integer, Integer}, Boolean, [&](Args a) {
            const auto saved = shared.sessions->load(profile, *shared.content);
            return saved && saved->state.gateway.selfDestructed && !saved->state.obituary &&
                   saved->state.generation == number(a[0]) &&
                   saved->state.gateway.cpus == std::vector<std::uint32_t>{std::uint32_t(number(a[1]))};
        }},
    });
    const std::array<ScriptValue, 2> args{std::string(variant), std::string(operation)};
    std::get<std::monostate>(suite.invoke("run", args));
}

void journey(SDL_Window &window, SDL_Renderer &renderer, const std::filesystem::path &root,
             const std::filesystem::path &icu, const std::filesystem::path &base,
             const std::filesystem::path &font, bool custom) {
    const auto profiles = root / (custom ? "custom-profiles" : "default-profiles");
    std::filesystem::create_directory(profiles);
    std::vector<std::string> arguments{"test", "--login", "macos", utf8(root), utf8(icu), utf8(base),
                                       "--profiles", utf8(profiles), "--fallback", utf8(font), "--locale", "en"};
    if (custom)
        arguments.insert(arguments.end(), {"--pack", utf8(root / "custom"), "--pack", utf8(root / "parts"),
                                           "--pack", utf8(root / "sensor-view"), "--pack", utf8(root / "confirmation-view"),
                                           "--pack", utf8(root / "device-router"), "--pack", utf8(root / "campaign-feedback"),
                                           "--pack", utf8(root / "campaign-router"),
                                           "--pack", utf8(root / "gateway-ending-route"), "--dev-pack", utf8(base)});
    std::vector<char *> argv;
    for (auto &value : arguments) argv.push_back(value.data());
    auto shared = loadCatalogLogin(static_cast<int>(argv.size()), argv.data(), 1);
    const auto &content = *shared->content;
    OnboardingProfile profile{{"Hardware Agent", "private-hardware-test-key"}, {3, true},
        OnboardingProfile::Stage::GatewaySelected, captureOnboardingIdentity(content)};
    require(shared->onboarding->create(profile).succeeded() && shared->onboarding->complete(profile).succeeded(),
            "Could not complete authored profile");
    profile.stage = OnboardingProfile::Stage::GatewayConnected;
    auto initial = createSession(content, profile, Image{594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)},
                                 SessionRandom(12345));
    initial.bootComplete = true;
    initial.speed = 1;
    initial.account.balance = 10000;
    initial.gateway.proximity = 0;
    const auto file = initial.gateway.files.insert({"Hardware test data", 1, 2});
    require(file.has_value(), "Test data could not be installed");
    const auto bank = initial.gateway.files;
    shared->sessions->save(initial, content);
    const auto restore = [&](GameSession &session) {
        auto opening = prepareSession(*shared->sessions, content, profile, {}, {}, nullptr, shared->resources->reader());
        session.publish(opening, content);
    };
    std::vector<WorldEvent> pending;
    auto expected = initial.account.balance;
    std::uint32_t date = 0;
    const auto warningDelay = custom ? 60u : 48600u;
    const auto installDelay = custom ? 90u : 50400u;
    {
        GameSession session;
        restore(session);
        auto &state = *session.state();
        date = state.date;
        deferOtherEvents(state, date + 172800);
        Desktop desktop(renderer, *shared, session, state, 0, Desktop::Entry::Restored);
        desktop.start(0);
        std::uint32_t now = 1000;
        const auto advance = [&](unsigned elapsed) {
            desktop.update(now += elapsed);
            desktop.draw();
            sdl(SDL_RenderPresent(&renderer));
        };
        const auto moveTo = [&](float x, float y) {
            SDL_FPoint point;
            sdl(SDL_RenderCoordinatesToWindow(&renderer, x, y, &point.x, &point.y));
            SDL_Event event{};
            event.type = SDL_EVENT_MOUSE_MOTION;
            event.motion.windowID = SDL_GetWindowID(&window);
            event.motion.x = point.x;
            event.motion.y = point.y;
            desktop.event(event, ++now);
            return point;
        };
        const auto mouseButton = [&](SDL_FPoint point, Uint32 type) {
            SDL_Event event{};
            event.type = type;
            event.button.windowID = SDL_GetWindowID(&window);
            event.button.button = SDL_BUTTON_LEFT;
            event.button.x = point.x;
            event.button.y = point.y;
            desktop.event(event, ++now);
        };
        const auto click = [&](std::string_view id) {
            auto button = desktop.buttons().get(id);
            if (!button) throw std::runtime_error("Missing " + std::string(id) + ": " + desktop.takeError().value_or("no controller error"));
            const auto point = moveTo(button->bounds.x + 2.f, button->bounds.y + 2.f);
            mouseButton(point, SDL_EVENT_MOUSE_BUTTON_DOWN);
            mouseButton(point, SDL_EVENT_MOUSE_BUTTON_UP);
        };
        require(!session.hasHardwareMarketAccess(content), "Disconnected session has hardware authority");
        click("okbutton 0 0 127.0.0.1");
        advance(1000);
        const auto link = std::ranges::find(state.links, "128.185.0.8");
        require(link != state.links.end(), "Missing Internal Services link");
        click("linksscreen_link " + std::to_string(link - state.links.begin()));
        for (unsigned i = 0; i < 15 && desktop.buttons().get("dialler.number"); ++i)
            advance(110);
        click("useridscreen_code 0");
        advance(5000);
        click("useridscreen_proceed");
        advance(1500);
        require(session.hasHardwareMarketAccess(content), "Internal Services did not grant hardware authority");
        click("menuscreentext 3 7 128.185.0.8");
        advance(1);
        const auto boundsOf = [&](std::string_view id) {
            auto button = desktop.buttons().get(id);
            require(bool(button), "A hardware screen control is missing");
            return button->bounds;
        };
        const auto selector = [&] {
            const auto cpu = boundsOf("hardware_market_category_cpu");
            const auto memory = boundsOf("hardware_market_category_memory");
            const auto modem = boundsOf("hardware_market_category_modem");
            const auto security = boundsOf("hardware_market_category_security");
            const auto back = boundsOf("hardware_market_menu");
            require(cpu.x == 80 && cpu.y == 180 && memory.x == 280 && memory.y == 180 &&
                        modem.x == cpu.x && modem.y == 230 && security.x == memory.x && security.y == 230 &&
                        back.x == memory.x && back.y == 320,
                    "Hardware selector does not have two category columns with the return below the right column");
            require(!desktop.buttons().get("hardware_market_order") && !desktop.buttons().get("hardware_market_cpu_60"),
                    "The selector exposed purchase controls");
        };
        selector();
        const auto readFrame = [&] {
            desktop.draw();
            auto frame = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>(
                SDL_RenderReadPixels(&renderer, nullptr), SDL_DestroySurface);
            sdl(bool(frame));
            return frame;
        };
        const auto ink = shared->assets->theme.color("DefaultText").rgb();
        const auto matchingPixels = [&](SDL_Surface &frame, SDL_Rect bounds, Rgb color) {
            int count = 0;
            for (int y = bounds.y; y < bounds.y + bounds.h; ++y)
                for (int x = bounds.x; x < bounds.x + bounds.w; ++x) {
                    Uint8 r, g, b, a;
                    sdl(SDL_ReadSurfacePixel(&frame, x, y, &r, &g, &b, &a));
                    if (std::abs(int(r) - color.r) <= 3 && std::abs(int(g) - color.g) <= 3 &&
                        std::abs(int(b) - color.b) <= 3)
                        ++count;
                }
            return count;
        };
        const auto textPixels = [&](SDL_Surface &frame, SDL_Rect bounds) {
            return matchingPixels(frame, {bounds.x + 8, bounds.y + 3, bounds.w - 16, bounds.h - 6}, ink);
        };
        const auto frame = readFrame();
        const auto symbolColor = shared->assets->theme.color("PanelBorder").rgb();
        const auto menuInk = shared->assets->theme.color("MenuText").rgb();
        constexpr std::array options{
            std::pair{"hardware_market_category_cpu", "Browse processor upgrades"},
            std::pair{"hardware_market_category_memory", "Browse memory upgrades"},
            std::pair{"hardware_market_category_modem", "Browse modem upgrades"},
            std::pair{"hardware_market_category_security", "Browse security upgrades"},
            std::pair{"hardware_market_menu", "Return to Internal Services"},
        };
        for (std::size_t i = 0; i < options.size(); ++i) {
            const auto &[id, tip] = options[i];
            const auto icon = boundsOf(id);
            const SDL_Rect imagePixels{icon.x + 8, icon.y + 8, 16, 16};
            const auto imageColor = [&](std::uint8_t green) -> Rgb {
                return {static_cast<std::uint8_t>(50 + 30 * i), green, static_cast<std::uint8_t>(210 - 16 * i)};
            };
            const auto captionId = std::string(id) + "_caption";
            const auto label = boundsOf(captionId);
            require(icon.w == 32 && icon.h == 32 && label.x > icon.x + icon.w && label.y == icon.y,
                    "A hardware icon and caption did not occupy separate adjacent bounds");
            require(matchingPixels(*frame, label, menuInk) > 8, "A hardware selector caption did not render");
            require(matchingPixels(*frame, imagePixels, imageColor(70)) == 256,
                    "The installed normal-state hardware bitmap did not render");
            moveTo(530.f, 420.f);
            click(captionId);
            require(desktop.buttons().tooltip().empty(), "A passive hardware caption requested a tooltip");
            selector();
            const auto point = moveTo(icon.x + 16.f, icon.y + 16.f);
            require(desktop.buttons().tooltip() == tip, "A hardware icon did not request its tooltip");
            require(matchingPixels(*readFrame(), imagePixels, imageColor(125)) == 256,
                    "The installed hover-state hardware bitmap did not render");
            mouseButton(point, SDL_EVENT_MOUSE_BUTTON_DOWN);
            require(matchingPixels(*readFrame(), imagePixels, imageColor(180)) == 256,
                    "The installed pressed-state hardware bitmap did not render");
            mouseButton(moveTo(530.f, 420.f), SDL_EVENT_MOUSE_BUTTON_UP);
        }
        const auto exitIcon = boundsOf("hardware_market_menu");
        moveTo(exitIcon.x + 16.f, exitIcon.y + 16.f);
        advance(1500);
        const auto tooltip = desktop.buttons().get("tooltip");
        require(tooltip && tooltip->caption == "Return to Internal Services" && tooltip->bounds.y == 753,
                "The hardware icon tooltip did not reveal in the bottom bar");
        require(textPixels(*readFrame(), tooltip->bounds) > 8, "The hardware icon tooltip did not render");
        moveTo(530.f, 420.f);
        require(desktop.buttons().tooltip().empty() && tooltip->caption == " ",
                "Leaving the hardware icon for blank space did not clear the tooltip");
        const auto start = encodeSessionRecord(state, content);
        click("hardware_market_category_security");
        require(desktop.buttons().get("hardware_market_back") && desktop.buttons().get("hardware_market_order") &&
                    !desktop.buttons().get("hardware_market_category_security") &&
                    desktop.buttons().get("hardware_market_security_1")->caption == "Gateway Self Destruct  20000c" &&
                    desktop.buttons().get("hardware_market_security_2")->caption == "Gateway Motion Sensor  10000c",
                "Security did not open its two offers in native order");
        click("hardware_market_security_2");
        advance(2000);
        require(desktop.buttons().get("hardware_market_details")->caption.starts_with("Gateway Motion Sensor\n\n"),
                "The selected device did not reveal its description");
        if (!custom) {
            while (state.gateway.files.insert({"Memory filler", 1, 1})) {}
            const auto full = encodeSessionRecord(state, content);
            click("hardware_market_order");
            require(encodeSessionRecord(state, content) == full &&
                        desktop.buttons().get("hardware_market_details")->caption.starts_with("Free at least 1Gq"),
                    "A security order with no room for the driver changed the world");
            state.gateway.files = bank;
        }
        click("hardware_market_back");
        selector();

        const auto selectorButton = desktop.buttons().get("hardware_market_category_modem");
        click("hardware_market_category_modem");
        require(desktop.buttons().get("hardware_market_modem_4") && !desktop.buttons().get("hardware_market_cpu_60") &&
                    !desktop.buttons().get("hardware_market_memory_8"),
                "Modem listing contains another category");
        constexpr std::array modemRows{
            std::pair{1, "Modem ( 1 Gq / s )  1000c"},
            std::pair{2, "Modem ( 2 Gq / s )  2000c"},
            std::pair{4, "Modem ( 4 Gq / s )  4000c"},
            std::pair{6, "Modem ( 6 Gq / s )  6000c"},
            std::pair{8, "Modem ( 8 Gq / s )  8000c"},
            std::pair{10, "Modem ( 10 Gq / s )  10000c"},
        };
        for (const auto &[bandwidth, caption] : modemRows) {
            const auto row = desktop.buttons().get("hardware_market_modem_" + std::to_string(bandwidth));
            require(row && row->caption == caption, "The modem row differs from the native sale title or cost");
        }
        click("hardware_market_order");
        require(encodeSessionRecord(state, content) == start, "Order without selection changed the world");
        click("hardware_market_modem_4");
        advance(2000);
        const auto &modemDetails = desktop.buttons().get("hardware_market_details")->caption;
        require(modemDetails.starts_with("Modem ( 4 Gq / s )\n\n") &&
                    modemDetails.ends_with("A midrange modem with a modest price."),
                "The selected modem did not reveal its sale title and model description");
        click("hardware_market_order");
        require(encodeSessionRecord(state, content) == start, "Over-capacity modem changed the world");
        const auto retiredOffer = desktop.buttons().get("hardware_market_modem_4");
        SDL_Event escape{};
        escape.type = SDL_EVENT_KEY_DOWN;
        escape.key.windowID = SDL_GetWindowID(&window);
        escape.key.key = SDLK_ESCAPE;
        escape.key.repeat = true;
        desktop.event(escape, ++now);
        require(desktop.buttons().contains(retiredOffer), "Holding Escape left the category");
        escape.key.repeat = false;
        desktop.event(escape, ++now);
        selector();
        require(desktop.buttons().contains(selectorButton), "Back rebuilt the hardware selector");
        require(!desktop.buttons().contains(retiredOffer) && encodeSessionRecord(state, content) == start,
                "Leaving a category retained a sale control or changed the world");

        click("hardware_market_category_cpu");
        const auto details = desktop.buttons().get("hardware_market_details");
        require(details && details->caption.empty(), "CPU market opened with a selected item");
        const auto inexpensive = desktop.buttons().get("hardware_market_cpu_20");
        const auto expensive = desktop.buttons().get("hardware_market_cpu_200");
        require(inexpensive && expensive && expensive->caption.find("12000c") != std::string::npos,
                "CPU market did not expose its price column");
        const auto up = boundsOf("hardware_market_scroll_up");
        const auto down = boundsOf("hardware_market_scroll_down");
        const auto orderButton = boundsOf("hardware_market_order");
        const auto backButton = boundsOf("hardware_market_back");
        require(desktop.buttons().get("hardware_market_order")->caption == "Purchase" &&
                    desktop.buttons().get("hardware_market_back")->caption == "Exit Market",
                "Hardware market action labels do not match the native labels");
        const auto body = details->bounds;
        require(inexpensive->bounds.x == 20 && inexpensive->bounds.y == 50 && inexpensive->bounds.h == 17 &&
                    expensive->bounds.y - inexpensive->bounds.y == 6 * 20 && up.y == inexpensive->bounds.y &&
                    up.x == down.x && up.x >= inexpensive->bounds.x + inexpensive->bounds.w &&
                    down.y + down.h < body.y && body.x == inexpensive->bounds.x && body.y == 290 &&
                    body.h == 110 && orderButton.x >= body.x + body.w && orderButton.y == body.y &&
                    backButton.x == orderButton.x && backButton.y + backButton.h == body.y + body.h,
                "Hardware market controls do not follow the table, rail, details and side actions layout");
        const auto marketFrame = readFrame();
        require(textPixels(*marketFrame, {20, 30, 330, 15}) > 8 &&
                    textPixels(*marketFrame, {354, 30, 72, 15}) > 8,
                "Hardware market did not render both column headers above its first row");
        for (const auto arrow : {up, down}) {
            require(matchingPixels(*marketFrame, {arrow.x + 2, arrow.y + 2, arrow.w - 4, arrow.h - 4}, symbolColor) > 5,
                    "A hardware market scroll arrow did not render");
        }
        require(matchingPixels(*marketFrame, {up.x, up.y + up.h + 2, 1, down.y - up.y - up.h - 4}, symbolColor) > 30 &&
                    matchingPixels(*marketFrame, {body.x, body.y, body.w, 1}, symbolColor) > 100,
                "Hardware market did not render the right rail or the details border");
        require(textPixels(*marketFrame, inexpensive->bounds) > 8 && textPixels(*marketFrame, expensive->bounds) == 0,
                "Hardware prices did not dim the unaffordable row");
        if (!custom) {
            state.account.balance = 12000;
            advance(1);
            require(textPixels(*readFrame(), expensive->bounds) > 8 && details->caption.empty(),
                    "Live funds did not refresh the unaffordable offer");
            state.account.balance = expected;
            advance(1);
            require(textPixels(*readFrame(), expensive->bounds) == 0,
                    "Live funds did not dim the offer again");
            click("hardware_market_scroll_down");
            require(desktop.buttons().contains(inexpensive) && details->caption.empty(),
                    "A short hardware list scrolled beyond its available offers");
        }
        moveTo(expensive->bounds.x + 2.f, expensive->bounds.y + 2.f);
        require(desktop.buttons().tooltip() == "View item details", "A dimmed offer did not request its tooltip");
        advance(1500);
        const auto offerTooltip = desktop.buttons().get("tooltip");
        require(offerTooltip && offerTooltip->caption == "View item details" && details->caption.empty(),
                "A dimmed offer did not show its tooltip without selecting the row");
        click("hardware_market_cpu_200");
        require(details->caption.empty(), "Selecting an item skipped the details reveal");
        advance(1000);
        const auto partial = details->caption;
        require(partial.find("200 GHz CPU") != std::string::npos, "Unaffordable rows cannot reveal details");
        advance(1000);
        require(details->caption.starts_with(partial) && details->caption.size() > partial.size() &&
                    details->caption == "200 GHz CPU\n\nAn accelerated processor for time-critical workloads.",
                "The selected CPU did not reveal its heading and model description in two seconds");
        require(textPixels(*readFrame(), {body.x, body.y + 22, body.w, body.h - 22}) > 8,
                "The selected offer description did not render below its heading");
        require(encodeSessionRecord(state, content) == start, "Browsing hardware changed the world");

        if (custom) {
            click("hardware_market_cpu_20");
            advance(2000);
            const auto selectedBeforeScroll = details->caption;
            require(!desktop.buttons().get("hardware_market_cpu_309"), "The viewport exceeded twelve rows");
            for (int i = 0; i < 5; ++i) click("hardware_market_scroll_down");
            require(!desktop.buttons().contains(inexpensive) && !desktop.buttons().get("hardware_market_cpu_20") &&
                        desktop.buttons().get("hardware_market_cpu_309") && details->caption == selectedBeforeScroll,
                    "Scrolling did not clamp or preserve the selected offer");
            click("hardware_market_cpu_309");
            advance(2000);
            require(details->caption == "309 GHz CPU\n\nFits a free slot or replaces the slowest installed processor.",
                    "A replacement catalogue model had no description fallback");
            const auto beforeInterruptedOrder = encodeSessionRecord(state, content);
            click("hardware_market_order");
            const auto failure = desktop.takeError().value_or("no diagnostic");
            require(failure.find("Hardware order interrupted after scheduling") != failure.npos &&
                        desktop.messages().visible() && encodeSessionRecord(state, content) == beforeInterruptedOrder,
                    "Interrupted hardware order published a debit or delivery");
            click("msgbox_close");
            click("hardware_market_cpu_308");
            click("hardware_market_order");
            require(desktop.takeError().has_value() && desktop.messages().visible() &&
                        encodeSessionRecord(state, content) == beforeInterruptedOrder,
                    "Incomplete hardware delivery published a debit or warning");
            click("msgbox_close");
            click("hardware_market_scroll_up");
            require(!desktop.buttons().get("hardware_market_cpu_309"), "Scrolling up did not move one row");
        }
        click("hardware_market_back");
        selector();
        click("hardware_market_category_memory");
        const auto memoryDetails = desktop.buttons().get("hardware_market_details");
        for (const int amount : {8, 16}) {
            const auto capacity = std::to_string(amount);
            click("hardware_market_memory_" + capacity);
            advance(2000);
            require(memoryDetails->caption == capacity + " Gq memory\n\nAdds " + capacity + " Gigaquads of storage.",
                    "The selected memory offer did not reveal its own storage capacity");
        }
        click("hardware_market_back");
        selector();

        if (custom) {
            const auto reload = [&](const char *manifest) {
                std::filesystem::copy_file(root / manifest, root / "parts/manifest.json",
                                           std::filesystem::copy_options::overwrite_existing);
                SDL_Event event = escape;
                event.key.key = SDLK_F5;
                desktop.event(event, ++now);
            };
            const auto original = desktop.buttons().get("hardware_market_category_cpu");
            const auto before = encodeSessionRecord(state, content);
            reload("replacement.json");
            require(!desktop.buttons().contains(original) && boundsOf("processors").x == 40,
                    "Reload kept the original hardware selector");
            const auto processors = desktop.buttons().get("processors");
            click("bad_category");
            const auto diagnostic = desktop.takeError().value_or("");
            require(diagnostic.find("rejected category preview") != diagnostic.npos && desktop.messages().visible() &&
                        desktop.buttons().contains(processors) && !desktop.buttons().get("partial") &&
                        encodeSessionRecord(state, content) == before,
                    "Rejected category replaced the selector or changed the world");
            click("msgbox_close");
            click("processors");
            const auto offer = desktop.buttons().get("part_0");
            require(offer && offer->caption == "250c", "Replacement did not start at the first price");
            const auto track = boundsOf("scrollbar parts");
            mouseButton(moveTo(track.x + 2.f, track.y + 1.f), SDL_EVENT_MOUSE_BUTTON_DOWN);
            moveTo(track.x + 2.f, track.y + track.h - 1.f);
            require(offer->caption == "100c", "Dragging the replacement scrollbar did not reach the added offers");
            mouseButton(moveTo(track.x + 30.f, track.y - 15.f), SDL_EVENT_MOUSE_BUTTON_UP);
            click("scrolldown parts");
            require(offer->caption == "777c", "Replacement lost the selected gameplay provider's price");
            click("part_0");
            const auto preview = desktop.buttons().get("preview");
            require(preview && preview->caption == "Processors", "Edited preview did not select the offer");
            state.account.balance = 0;
            advance(1);
            advance(1);
            require(textPixels(*readFrame(), offer->bounds) > 8 && preview->caption == "Processors",
                    "Replacement did not defer the balance refresh");
            const auto beforeRefusal = encodeSessionRecord(state, content);
            click("buy");
            require(!desktop.messages().visible() &&
                        preview->caption == "You have insufficient credits for this order." &&
                        textPixels(*readFrame(), offer->bounds) == 0 && encodeSessionRecord(state, content) == beforeRefusal,
                    "Checkout used the deferred balance or published a refused order");
            state.account.balance = expected;
            click("part_0");
            click("buy");
            const auto error = desktop.takeError().value_or("no diagnostic");
            if (error.find("rejected hardware preview") == error.npos)
                throw std::runtime_error("Unexpected hardware order error: " + error);
            require(desktop.messages().visible() && desktop.buttons().contains(offer) &&
                        preview->caption == "Processors" && encodeSessionRecord(state, content) == before,
                    "Failed preview published feedback, debit or delivery");
            click("msgbox_close");
            reload("original.json");
            selector();
            require(!desktop.buttons().contains(offer), "Reload retained the replacement offer");
        }

        const auto order = [&](std::string_view category, std::string_view id, int price) {
            const auto count = hardwareEvents(state).size();
            click(std::string("hardware_market_category_") + std::string(category));
            click("hardware_market_order");
            require(state.account.balance == expected && hardwareEvents(state).size() == count,
                    "A new category retained the previous selection");
            click(id);
            click("hardware_market_order");
            expected -= price;
            require(state.account.balance == expected && hardwareEvents(state).size() == count + 2,
                    "Order failed to charge exactly once and enqueue both stages");
            click("hardware_market_back");
            selector();
        };
        if (!custom) state.account.balance = expected = 50000;
        const auto oldCpus = state.gateway.cpus;
        if (!custom) {
            for (const auto *pack : {"legacy-order", "hardware-required-driver"}) {
                const auto legacy = ContentSet::load({base, root / pack}, &shared->data);
                auto candidate = state;
                const auto outcome = prepareHardwareOrder(legacy, candidate, {HardwareKind::Cpu, 60, 1000},
                                                          shared->resources->reader(), {});
                const auto events = hardwareEvents(candidate);
                require(outcome == HardwarePurchaseOutcome::Ordered && candidate.account.balance == expected - 1000 &&
                            events.size() == 2 && events[0].date == state.date + warningDelay &&
                            events[1].date == state.date + installDelay && events[0].sequence < events[1].sequence,
                        "Legacy hardware order lost its debit, deadlines or delivery order");
            }
        }
        order("cpu", "hardware_market_cpu_60", custom ? 777 : 1000);
        if (!custom) {
            auto stale = session.prepareHardwarePurchase(HardwareKind::Cpu, 80, content);
            order("memory", "hardware_market_memory_8", 3000);
            const auto memoryOrdered = encodeSessionRecord(state, content);
            bool rejected = false;
            try {
                session.commitHardwarePurchase(stale, content);
            } catch (const std::runtime_error &) {
                rejected = true;
            }
            require(rejected && encodeSessionRecord(state, content) == memoryOrdered,
                    "Stale order replaced a competing purchase");
            order("memory", "hardware_market_memory_8", 3000);
            order("modem", "hardware_market_modem_2", 2000);
            order("security", "hardware_market_security_2", 10000);
            order("security", "hardware_market_security_1", 20000);
            order("security", "hardware_market_security_2", 10000);
            const auto before = encodeSessionRecord(state, content);
            click("hardware_market_category_cpu");
            click("hardware_market_cpu_200");
            click("hardware_market_order");
            require(encodeSessionRecord(state, content) == before, "Insufficient credits changed the world");
            click("hardware_market_back");
            selector();
        }
        require(state.gateway.cpus == oldCpus && state.gateway.files == bank && state.gateway.modem == 1,
                "Ordering installed hardware prematurely");
        pending = hardwareEvents(state);
        const auto count = pending.size() / 2;
        for (std::size_t i = 0; i < count; ++i) {
            const auto &warning = pending[i];
            const auto &install = pending[i + count];
            require(warning.kind == WorldEventKind::Pack && install.kind == WorldEventKind::Pack &&
                        isStatelessPackEvent(warning, "hacker-elite", "hardware-warning") && warning.date == date + warningDelay &&
                        isStatelessPackEvent(install, "hacker-elite", "hardware-install") && install.date == date + installDelay &&
                        hardwareEventOrder(warning) == hardwareEventOrder(install),
                    "Captured warning, delivery or purchase values differ from the contract");
        }
        click("hardware_market_menu");
        require(desktop.buttons().get("menuscreentext 3 7 128.185.0.8") && !desktop.buttons().get("hardware_market_order"),
                "Leaving the market retained its controls");
        require(!desktop.takeError(), "Hardware market reported a controller error");
        session.save(*shared->sessions, content);
        if (!custom) {
            const auto packed = shared->sessions->load(profile, content);
            require(packed && hardwareEvents(packed->state) == pending,
                    "Saved hardware pack events changed order or payload");
            writeLegacyHardwareOrders(profiles, *packed, pending.size());
            const auto selected = shared->sessions->load(profile, content);
            require(selected && selected->state.generation == packed->state.generation &&
                        selected->state.sameWorld(packed->state),
                    "Historical hardware orders did not decode into the saved pack queue");
        }
    }
    const auto count = pending.size() / 2;
    if (!custom) runHardwareDeliveryScenario(root, base, *shared, profile);
    std::size_t messagesBeforeFill = 0;
    {
        GameSession session;
        restore(session);
        auto &state = *session.state();
        require(!state.connected && hardwareEvents(state) == pending && state.account.balance == expected,
                "Reopening changed pending work or its payment");
        const auto mailCount = state.messages.size();
        if (custom) {
            const auto checkpoint = shared->sessions->load(profile, content);
            require(checkpoint.has_value() && !state.messages.empty(), "Paid warning checkpoint is missing");
            GameSession replay;
            restore(replay);
            auto &full = *replay.state();
            auto notice = full.messages.back();
            while (full.messages.size() < 256) {
                notice.id = full.mail->nextMessageId++;
                full.messages.push_back(notice);
            }
            full.date = date + warningDelay + 1;
            full.worldNextUpdate = 0;
            const auto before = encodeSessionRecord(full, content);
            bool refused = false;
            try {
                (void)replay.prepareWorldUpdate();
            } catch (const std::runtime_error &) {
                refused = true;
            }
            const auto saved = shared->sessions->load(profile, content);
            require(refused && encodeSessionRecord(full, content) == before && saved &&
                        saved->record == checkpoint->record, "Rejected warning changed the queue, proximity, or save");
            auto deletion = prepareSessionCommand(replay,
                DeleteInboxMessage{replay.revision(), full.messages.size() - 1, full.messages.back().id});
            deletion.commit(replay);
            auto retry = replay.prepareWorldUpdate();
            replay.commitSecurity(retry);
            require(full.messages.size() == 256 && full.gateway.proximity == 1 &&
                        hardwareEvents(full) == std::vector{pending.back()},
                    "Warning retry did not publish once and retain the paid installation");
        }
        Desktop desktop(renderer, *shared, session, state, 0, Desktop::Entry::Restored);
        desktop.start(0);
        const auto sweep = [&](std::uint32_t time, std::uint32_t uiTime) {
            state.date = time;
            state.worldNextUpdate = 0;
            desktop.update(uiTime);
            desktop.draw();
            sdl(SDL_RenderPresent(&renderer));
        };
        sweep(date + warningDelay, 1000);
        require(state.messages.size() == mailCount && hardwareEvents(state) == pending, "Warning arrived at equality");
        sweep(date + warningDelay + 1, 1100);
        require(state.messages.size() == mailCount + count && state.gateway.proximity == int(count) &&
                    state.gateway.files == bank && hardwareEvents(state).size() == count &&
                    state.messages.back().subject.key.ends_with("warning.subject"),
                "Warning did not publish its mail and technician proximity");
        require(desktop.buttons().get("hud_message " + std::to_string(mailCount)) && !desktop.takeError(),
                "Warning did not publish a live mail notification");
        if (custom) {
            messagesBeforeFill = state.messages.size();
            auto notice = state.messages.back();
            while (state.messages.size() < 256) {
                notice.id = state.mail->nextMessageId++;
                state.messages.push_back(notice);
            }
        }
        session.save(*shared->sessions, content);
    }
    {
        GameSession session;
        restore(session);
        auto &state = *session.state();
        require(state.gateway.proximity == int(count) && hardwareEvents(state).size() == count &&
                    state.messages.back().subject.key.ends_with("warning.subject"), "Warning checkpoint was not saved");
        const auto &warning = state.messages.back();
        require(warning.subject.behavior == "hacker-elite:events.hardware-warning" &&
                    warning.body.references.contains("item"),
                "Restoring a warning lost its catalog recipe");
        if (custom)
            require(formatSessionText(content, "en", warning.subject) == "Technician on the way" &&
                        formatSessionText(content, "en", warning.body).find("60 GHz") != std::string::npos,
                    "Restoring a warning lost the selected subject or saved hardware amount");
        auto mailCount = state.messages.size();
        const auto sweep = [&](std::uint32_t time) {
            state.date = time;
            state.worldNextUpdate = 0;
            auto next = session.prepareWorldUpdate();
            session.commitSecurity(next);
        };
        sweep(date + installDelay);
        require(hardwareEvents(state).size() == count && state.messages.size() == mailCount, "Delivery occurred at equality");
        if (custom) {
            require(mailCount == 256 && hardwareEvents(state) == std::vector{pending.back()},
                    "Restore changed the full inbox or its paid installation");
            const auto requireRollback = [&](std::uint32_t time) {
                state.date = time;
                state.worldNextUpdate = 0;
                const auto before = encodeSessionRecord(state, content);
                const auto saved = shared->sessions->load(profile, content);
                bool refused = false;
                try {
                    (void)session.prepareWorldUpdate();
                } catch (const std::runtime_error &) {
                    refused = true;
                }
                const auto unchanged = shared->sessions->load(profile, content);
                require(refused && encodeSessionRecord(state, content) == before &&
                            saved && unchanged && saved->record == unchanged->record,
                        "A rejected installation changed the paid order, hardware, inbox or saved profile");
            };
            requireRollback(date + installDelay + 1);
            auto deletion = prepareSessionCommand(session,
                DeleteInboxMessage{session.revision(), mailCount - 1, state.messages.back().id});
            deletion.commit(session);
            mailCount = state.messages.size();
            requireRollback(date + installDelay + 2);
        }
        sweep(date + installDelay + (custom ? 3 : 1));
        require(hardwareEvents(state).empty() && state.gateway.cpus == std::vector<std::uint32_t>{60} &&
                    state.gateway.proximity == 0 && state.messages.size() == mailCount + count,
                "Delivery did not replace the CPU, retire events and restore proximity");
        if (!custom) {
            const auto checkpoint = shared->sessions->load(profile, content);
            require(checkpoint.has_value(), "Paid installation checkpoint is missing");
            for (const auto *handler : {"install-handler-price", "install-handler-phase",
                                        "install-handler-missing-notice", "install-handler-incomplete",
                                        "install-handler-recur"}) {
                const auto replacement = ContentSet::load({base, root / handler}, &shared->data);
                auto opened = prepareSession(*shared->sessions, replacement, profile, {}, {}, nullptr,
                                             shared->resources->reader());
                GameSession replay;
                replay.publish(opened, replacement);
                auto &live = *replay.state();
                live.date = date + installDelay + 1;
                live.worldNextUpdate = 0;
                const auto before = encodeSessionRecord(live, replacement);
                bool rejected = false;
                try {
                    (void)replay.prepareWorldUpdate();
                } catch (const std::runtime_error &error) {
                    rejected = true;
                    if (std::string_view(handler) == "install-handler-incomplete")
                        require(dynamic_cast<const ScriptError *>(&error) == nullptr,
                                "The incomplete handler must return before its missing effect is rejected");
                }
                require(rejected && encodeSessionRecord(live, replacement) == before,
                        "Invalid installation changed the saved order or live hardware");
                const auto saved = shared->sessions->load(profile, content);
                require(saved && saved->record == checkpoint->record, "Replacement installation wrote the checkpoint");
            }
            require(state.gateway.security == std::vector<std::string>{"Gateway Motion Sensor", "Gateway Self Destruct"} &&
                        std::ranges::any_of(state.gateway.files.entries(), [](const auto &entry) {
                            return entry && entry->data == FileData{"Motion_Sensor", 2, 1, 0, 0, 1.f, 2};
                        }) && std::ranges::any_of(state.gateway.files.entries(), [](const auto &entry) {
                            return entry && entry->data == FileData{"Gateway_Nuke", 2, 1, 0, 0, 1.f, 2};
                        }) && state.messages.back().subject.key.ends_with("security-refunded.subject"),
                    "Contending security orders did not install both devices and refund the third");
            require(state.gateway.memory == 32 && state.gateway.files.memory().size() == 32 && state.gateway.modem == 2 &&
                        state.gateway.files.find(*file) && state.gateway.files.nextId() == bank.nextId() + 2 &&
                        std::ranges::equal(bank.memory(), state.gateway.files.memory() | std::views::take(bank.memory().size()),
                            [](int previous, int current) { return previous == -1 || previous == current; }) &&
                        state.account.balance == expected + 13000 &&
                        state.messages[mailCount + 2].subject.key.ends_with("refunded.subject"),
                    "Memory race/refund, file identity or modem delivery changed");
        } else {
            require(state.account.balance == expected && state.gateway.files == bank,
                    "Custom price or unrelated hardware changed at delivery");
            const auto &installed = state.messages.back();
            require(installed.subject.behavior == "hacker-elite:events.hardware-install" &&
                        formatSessionText(content, "en", installed.subject) == "Upgrade ready" &&
                        formatSessionText(content, "en", installed.body).find("60 GHz") != std::string::npos,
                    "Selected installation notice lost its subject or saved amount");
        }
        sweep(date + installDelay + 2);
        require(state.messages.size() == mailCount + count, "A delivered order replayed");
        require(decodeSessionRecord(encodeSessionRecord(state, content), profile, content).sameWorld(state),
                "Installed hardware and notices did not round trip");
        if (custom) {
            state.messages.erase(state.messages.begin() + messagesBeforeFill, state.messages.end() - 1);
            state.gateway.security = {"Gateway Motion Sensor", "Gateway Self Destruct"};
            require(state.gateway.files.insert({"Motion_Sensor", 2, 1, 0, 0, 1.f, 2}) &&
                        state.gateway.files.insert({"Gateway_Nuke", 2, 1, 0, 0, 1.f, 2}),
                    "Could not stage the installed drivers for the replacement rule check");
        }
        session.save(*shared->sessions, content);
    }
    if (!custom) {
        GameSession reloaded;
        restore(reloaded);
        shared->developmentPacks = {base, root / "device-reload"};
        installedProgramsJourney(window, renderer, *shared, reloaded, root, false, "reload_devices");
        shared->developmentPacks.clear();
    }
    GameSession devices;
    restore(devices);
    installedProgramsJourney(window, renderer, *shared, devices, root, custom);
    const auto runDeferred = [&](const std::vector<std::filesystem::path> &packs, std::string_view scenario) {
        auto original = std::exchange(shared->content,
            std::make_unique<const ContentSet>(ContentSet::load(packs, &shared->data)));
        const auto &selected = *shared->content;
        auto opening = prepareSession(*shared->sessions, selected, profile, {}, {}, nullptr, shared->resources->reader());
        GameSession deferred;
        deferred.publish(opening, selected);
        installedProgramsJourney(window, renderer, *shared, deferred, root, false, scenario);
        shared->content = std::move(original);
    };
    if (!custom) {
        const auto routeOnly = ContentSet::load({base, root / "defer-both"}, &shared->data);
        const auto feedbackOnly = ContentSet::load({base, root / "campaign-feedback"}, &shared->data);
        require(routeOnly.sha256() != content.sha256() && feedbackOnly.sha256() == content.sha256(),
                "Campaign routing and feedback have incorrect gameplay identity");
        for (const auto &[name, scenario] : {
                 std::pair{"faith-first", "faith_first"},
                 std::pair{"duplicate-deferred", "duplicate_deferred"},
                 std::pair{"wrong-campaign-effect", "wrong_campaign_effect"}}) {
            const bool wrongEffect = std::string_view(name) == "wrong-campaign-effect";
            std::vector<std::filesystem::path> packs{base, root / name};
            if (!wrongEffect)
                packs.insert(packs.begin() + 1, root / "defer-both");
            runDeferred(packs, scenario);
        }
    }
    if (!custom) {
        runDeferred({base, root / "rejected-loss-toolbar"}, "rejected_loss_toolbar");
        runDeferred({base}, "keep_status_on_loss");
        runDeferred({base, root / "gateway-loss-pane"}, "close_status_on_loss");
        runDeferred({base, root / "gateway-loss-pane"}, "reject_loss_pane");
        runDeferred({base}, "close_loss_overlays");
        runDeferred({base, root / "reopen-loss-overlays"}, "reopen_loss_overlays");
        runDeferred({base, root / "reject-loss-overlay"}, "reject_loss_overlay");
    }
    if (!custom) {
        for (const auto &[pack, variant] : {std::pair{"stay-after-gateway-loss", "desktop"},
                                           std::pair{"reject-gateway-loss-destination", "rejected"}}) {
            auto original = std::exchange(shared->content,
                std::make_unique<const ContentSet>(ContentSet::load({base, root / pack}, &shared->data)));
            gatewayLossJourney(window, renderer, *shared, profile, root, variant, "");
            shared->content = std::move(original);
        }
    }
    gatewayLossJourney(window, renderer, *shared, profile, root, "connection-lost", custom ? "ending" : "gateway.loss");
    if (!custom)
        runDeferred({base, root / "defer-both"}, "terminal_deferred");
}
} // namespace

#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
    SDL_SetMainReady();
#else
int main(int argc, char *argv[]) {
#endif
    try {
        if (argc != 5) return 2;
        sdl(SDL_Init(SDL_INIT_VIDEO));
        struct Quit { ~Quit() { SDL_Quit(); } } quit;
        std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(
            SDL_CreateWindow("Hardware market", 1024, 768, 0), SDL_DestroyWindow);
        sdl(bool(window));
        std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(), nullptr),
            SDL_DestroyRenderer);
        sdl(bool(renderer));
        sdl(SDL_SetRenderLogicalPresentation(renderer.get(), 1024, 768, SDL_LOGICAL_PRESENTATION_LETTERBOX));
        for (const auto custom : {false, true})
            journey(*window, *renderer, argv[1], argv[2], argv[3], argv[4], custom);
        std::cout << "Authenticated hardware orders, warning and installation across saved checkpoints passed\n";
        return 0;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
