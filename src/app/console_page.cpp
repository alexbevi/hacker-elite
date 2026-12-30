// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/console_page.h"
#include "app/game_entry.h"
#include "app/remote_data.h"
#include "app/view_arguments.h"
#include "engine/presentation_deadlines.h"
#include "app/view_canvas.h"
#include "engine/view.h"
#include "i18n/utf8.h"
#include "ui/access_log_rows.h"
#include "ui/login_input.h"
#include <algorithm>
#include <array>
#include <charconv>
#include <iterator>
#include <limits>
#include <map>
#include <ranges>
#include <utility>

namespace HackerElite {
namespace {
using namespace ViewArguments;
using Args = std::span<const ScriptValue>;
using Control = std::shared_ptr<Button>;
struct Command {
    std::string action, value;
    std::uint32_t delay = 0;
};

constexpr std::size_t queueLimit = 2 * AccessLogBank::maxSlots + 256;

class ConsoleQueue {
public:
    explicit ConsoleQueue(const ContentSet &content)
        : _order(content.activateView("hacker-elite:console-queue", {}, {.instructions = 1000000})) {
        if (!std::holds_alternative<std::monostate>(_order->invoke("open")) || headId() != 0)
            throw std::runtime_error("Invalid Console queue initialization");
    }

    struct Head {
        std::int64_t id;
        Command &command;
    };

    std::size_t size() const { return _commands.size(); }
    bool empty() const { return _commands.empty(); }
    auto commands() const { return std::views::values(_commands); }

    void clear() noexcept {
        _order.reset();
        _commands.clear();
    }

    std::optional<Head> head(std::int64_t pinned) {
        if (empty() && !pinned) return std::nullopt;
        const auto id = headId();
        const auto command = _commands.find(id);
        if (command == _commands.end() || (pinned && pinned != id))
            throw std::runtime_error("Invalid Console queue head");
        return Head{id, command->second};
    }

    void insert(std::vector<Command> batch, bool front, std::int64_t pinned) {
        if (batch.empty()) return;
        if (batch.size() > queueLimit - size() ||
            std::int64_t(batch.size()) > std::numeric_limits<std::int64_t>::max() - _next)
            throw std::runtime_error("Console queue is full");
        const auto previous = head(pinned);
        const auto first = _next;
        for (auto &command : batch) _commands.emplace(_next++, std::move(command));

        const std::array<ScriptValue, 4> args{
            std::string(front ? "front" : "back"), first, std::int64_t(batch.size()), pinned != 0,
        };
        const auto count = std::get<std::int64_t>(_order->invoke("handle", args));
        const auto head = headId();
        if (count != std::int64_t(size()) || !_commands.contains(head) ||
            (previous && (pinned || !front) && head != previous->id))
            throw std::runtime_error("Invalid Console queue insertion");
    }

    Command take(std::int64_t id) {
        const std::array<ScriptValue, 1> args{std::string("take")};
        const auto removed = std::get<std::int64_t>(_order->invoke("handle", args));
        if (removed != id || !_commands.contains(id))
            throw std::runtime_error("Invalid Console queue removal");
        auto record = _commands.extract(id);
        return std::move(record.mapped());
    }

private:
    std::int64_t headId() {
        return std::get<std::int64_t>(_order->invoke("compose"));
    }

    std::unique_ptr<ScriptProgram> _order;
    std::map<std::int64_t, Command> _commands;
    std::int64_t _next = 1;
};

constexpr std::string_view updateTarget = "hacker-elite:console-update";
enum class ConsoleStep { Wait, WaitUntilDeadline, Reveal, StartDelay, ScheduleDelay, Dispatch };

constexpr std::string_view placementTarget = "hacker-elite:console-queue-placement";
enum class QueuePlacement { Front, Back };

QueuePlacement placementFor(ScriptProgram &policy, const std::string &action) {
    const std::array<ScriptValue, 1> facts{action};
    const auto placement = std::get<std::string>(policy.invoke("handle", facts));
    if (placement == "front") return QueuePlacement::Front;
    if (placement == "back") return QueuePlacement::Back;
    throw std::runtime_error("Invalid Console queue placement");
}

ConsoleDirectory directoryFor(const std::string &name) {
    for (auto directory : {ConsoleDirectory::Root, ConsoleDirectory::Public, ConsoleDirectory::User,
                           ConsoleDirectory::Logs, ConsoleDirectory::Records, ConsoleDirectory::System})
        if (name == consoleDirectoryName(directory)) return directory;
    throw std::runtime_error("Invalid Console directory");
}

struct ConsoleViewState {
    ConsoleDirectory directory;
    bool sysDeleted = false;

    bool operator==(const ConsoleViewState &) const = default;
};

ConsoleViewState readViewState(ScriptProgram &state) {
    return {directoryFor(std::get<std::string>(state.invoke("compose"))),
            std::get<bool>(state.invoke("handle"))};
}

std::unique_ptr<ScriptProgram> prepareViewState(const ContentSet &content, ConsoleViewState snapshot) {
    auto state = content.activateView("hacker-elite:console-state");
    const std::array<ScriptValue, 2> args{std::string(consoleDirectoryName(snapshot.directory)), snapshot.sysDeleted};
    if (!std::holds_alternative<std::monostate>(state->invoke("open", args)) || readViewState(*state) != snapshot)
        throw std::runtime_error("Console state did not preserve its snapshot");
    return state;
}

std::string outcomeName(ConsoleOutcome result) {
    using enum ConsoleOutcome;
    switch (result) {
    case Ready: return "ready";
    case ReadyFormat: return "ready-format";
    case Applied: return "applied";
    case Declined: return "declined";
    case Proxy: return "proxy";
    case Firewall: return "firewall";
    case Inaccessible: return "inaccessible";
    case Reboot: return "reboot";
    case KernelMissing: return "kernel-missing";
    case Disconnected: return "disconnected";
    case Opened: break;
    }
    throw std::runtime_error("Unexpected Console outcome");
}

constexpr std::string_view historyTarget = "hacker-elite:console-history";

struct Display {
    const ContentSet &content;
    std::string target;
    TutorialRemotePage observation;
    std::unique_ptr<ViewCanvas> canvas;
    std::unique_ptr<ScriptProgram> update, placement, history, state;
    std::unique_ptr<LoginInput> input;
    std::vector<Control> rows;
    Control field;

    Display(const ContentSet &views, ViewRoute route)
        : content(views), target(GameEntry::formTarget(std::move(route), "", "Console")),
          observation(GameEntry::observe(views, ConsolePage::operation(), "form")) {}
};

void changeHistory(Display &page, std::string_view action, std::size_t row, const std::string &caption) {
    const std::array<ScriptValue, 3> args{std::string(action), std::int64_t(row), caption};
    if (!std::holds_alternative<std::monostate>(page.history->invoke("handle", args)))
        throw std::runtime_error("Invalid Console history operation");
}

std::vector<std::string> readHistory(Display &page) {
    std::vector<std::string> captions;
    captions.reserve(page.rows.size());
    for (std::size_t row = 1; row <= page.rows.size(); ++row) {
        const std::array<ScriptValue, 1> args{std::int64_t(row)};
        auto caption = std::get<std::string>(page.history->invoke("compose", args));
        if (!validUtf8(caption)) throw std::runtime_error("Invalid Console history caption");
        captions.push_back(std::move(caption));
    }
    return captions;
}

std::vector<ViewCanvas::Caption> prepareHistory(Display &page, const std::vector<std::string> &captions) {
    std::vector<ViewCanvas::Caption> prepared;
    for (std::size_t i = 0; i < captions.size(); ++i) {
        if (page.rows[i]->caption == captions[i]) continue;
        auto caption = page.canvas->prepareRegionCaption(page.rows[i], captions[i]);
        page.canvas->preflightCaption(caption);
        prepared.push_back(std::move(caption));
    }
    return prepared;
}

void publishHistory(Display &page, std::vector<ViewCanvas::Caption> captions) {
    for (auto &caption : captions) page.canvas->publishCaption(std::move(caption));
}
} // namespace

struct ConsolePage::State {
    SDL_Renderer *renderer;
    const IcuData &data;
    ViewSource::Assets assets;
    const Resources &resources;
    std::string locale;
    bool localized;
    GameSession *session;
    ButtonManager *buttons;
    MessageBox *messages;
    std::shared_ptr<Display> display;
    ConsoleQueue queue;
    CaptionReveal reveal;
    bool started = false, failed = false, redrawRequested = false;
    struct Delay {
        std::int64_t command;
        std::uint32_t deadline;
        bool wakeAtDeadline;
    };
    std::optional<Delay> wait;
    std::optional<ConsoleNavigation> request;
    std::optional<SessionConsoleChange> disconnection;
    std::optional<std::string> error;
    std::vector<std::string> route;
    AgentRegistration registration;
    std::optional<RemotePrincipal> principal;
    std::uint64_t revision, access;
    std::optional<std::uint64_t> lanConnection;
    std::optional<std::uint32_t> lanOwner;
    std::uint32_t now;

    State(SDL_Renderer &r, const ViewSource &source, ButtonManager &b, MessageBox &m, GameSession &game,
          std::uint32_t time, const RetainedLanMenuChoice *choice)
        : renderer(&r), data(source.data), assets(source.assets), resources(source.resources),
          locale(source.locale), localized(source.localized), session(&game), buttons(&b), messages(&m),
          queue(source.content), reveal(data),
          revision(game.revision()), access(game.remoteAccessEpoch()), now(time) {
        const bool permitted = choice ? game.permitsRetainedLanEntry(*choice, RemoteOperation::OpenConsole) :
            game.permitsRemote(RemoteOperation::OpenConsole);
        const auto *identity = game.remotePrincipal();
        if (!game.usesGameplay(source.content) || !permitted || (!identity && !choice))
            throw std::logic_error("Console requires its current remote authority");
        if (identity) principal = *identity;
        route = game.state()->route;
        registration = game.state()->profile.registration;
        if (const auto *owner = game.lanMainServerPage()) {
            lanOwner = owner->id;
            lanConnection = game.lanConnectionEpoch();
        }
    }
    bool attached() const {
        const auto *state = session->state();
        return state && state->bootComplete && state->connected && state->route == route &&
            state->profile.registration == registration && session->revision() == revision &&
            std::ranges::all_of(display->canvas->registrations(), [&](const auto &button) { return buttons->contains(button); });
    }
    bool current() const {
        const auto *identity = session->remotePrincipal();
        return identity && principal == *identity && session->remoteAccessEpoch() == access && attached();
    }
    bool retainedOnLan() const {
        return lanOwner && lanConnection && session->lanConnectionEpoch() == lanConnection &&
            session->retainsLanPage(*lanOwner) && !session->remoteIdentity() && attached();
    }
    bool interactive() const {
        return started && !failed && !request && !disconnection && !messages->visible() &&
            (current() || retainedOnLan());
    }
    SessionConsoleChange prepare(ConsoleRequest command) {
        return session->prepareConsole(std::move(command), {}, current() ? std::nullopt : lanOwner);
    }
    void failure(const std::exception &why) {
        if (!failed) error = why.what();
        failed = true; queue.clear(); reveal.cancel(); wait.reset();
    }
    std::vector<ScriptHostFunction> sources(const FileBank &files, const AccessLogBank &logs) const {
        using enum ScriptKind;
        const auto file = [&files](Args a) -> const FileData & {
            const auto *entry = files.at(number(a[0], 1, int(files.entries().size())) - 1);
            if (!entry) throw std::runtime_error("Expected an occupied file slot");
            return entry->data;
        };
        const auto log = [&logs](Args a) -> const AccessLog & {
            const auto *entry = visibleAccessLog(logs, number(a[0], 1, int(logs.entries().size())) - 1);
            if (!entry) throw std::runtime_error("Expected a visible log slot");
            return *entry;
        };
        return {
            literalSearch(),
            {"extent", {String}, Integer, [&files, &logs](Args a) -> std::int64_t {
                const auto &bank = string(a[0]);
                if (bank == "logs") return logs.entries().size();
                if (bank == "files") return files.entries().size();
                if (bank == "populated")
                    return std::ranges::count_if(files.entries(), [](const auto &entry) { return entry.has_value(); });
                throw std::runtime_error("Unknown Console bank");
            }},
            {"present", {String, Integer}, Boolean, [&files, &logs](Args a) {
                const auto &bank = string(a[0]);
                if (bank == "logs")
                    return visibleAccessLog(logs, number(a[1], 1, int(logs.entries().size())) - 1) != nullptr;
                if (bank == "files")
                    return files.at(number(a[1], 1, int(files.entries().size())) - 1) != nullptr;
                throw std::runtime_error("Unknown Console bank");
            }},
            {"file_name", {Integer}, String, [file](Args a) { return file(a).title; }},
            {"file_number", {Integer, String}, Integer, [file](Args a) { return remoteFileNumber(file(a), string(a[1])); }},
            {"file_type", {Integer}, Integer, [file](Args a) { return remoteFileNumber(file(a), "type"); }},
            {"file_size", {Integer}, Integer, [file](Args a) { return remoteFileNumber(file(a), "size"); }},
            {"number", {Integer, String}, Integer, [log](Args a) { return logNumber(log(a), string(a[1])); }},
            {"value", {Integer, String, Integer}, String, [log](Args a) {
                return logValue(log(a), string(a[1]), number(a[2], 0, 64));
            }},
        };
    }

    bool permitsErase(const std::optional<SessionConsoleChange> &change, const std::string &name,
                      ConsoleDirectory directory) const {
        if (!change) return false;
        if (change->outcome() == ConsoleOutcome::ReadyFormat) return name == "sys" || name == "usr";
        return change->outcome() == ConsoleOutcome::Ready && name == consoleDirectoryName(directory) &&
            (name == "usr" || name == "log" || name == "sys");
    }

    void execute(const Command &command) {
        using enum ScriptKind;
        const auto &action = command.action;
        const auto &value = command.value;
        const auto currentState = readViewState(*display->state);
        const auto directory = currentState.directory;
        const auto &world = *session->state();
        const auto computer = world.computerAddressAt(route.back());
        const auto &fileBank = readRemoteFileBank(world, computer);
        const auto &logBank = readRemoteLogBank(world, computer);
        std::vector<Command> pending, tail;
        MessageArguments arguments;
        std::optional<SessionConsoleChange> change;
        std::optional<ConsoleNavigation> navigation;
        std::optional<std::pair<std::string, std::string>> dialog;
        std::unique_ptr<InputFieldPublication> prompt;
        std::optional<CaptionReveal> caption;
        std::string output;
        std::optional<bool> nextViewState;
        const auto stageState = [&](bool state) {
            if (nextViewState || action != "erase" || value != "sys")
                throw std::runtime_error("Unexpected Console view state change");
            nextViewState = state;
        };
        const auto enqueue = [&](std::vector<Command> &batch, const std::string &event, const std::string &payload,
                                 std::uint32_t delay = 0) -> ScriptValue {
            if (pending.size() + tail.size() + queue.size() >= queueLimit)
                throw std::runtime_error("Console queue is full");
            batch.push_back({event, payload, delay});
            return {};
        };
        const auto argument = [&](const std::string &name, auto data) -> ScriptValue {
            if (name.empty() || name.size() > 64 || arguments.size() >= 16 || !arguments.emplace(name, data).second)
                throw std::runtime_error("Invalid Console message argument");
            return {};
        };
        const auto prepareOutcome = [&](ConsoleRequest request) {
            if (change || nextViewState) throw std::runtime_error("Repeated Console effect");
            change.emplace(prepare(request));
            return change->feedback().empty() ? outcomeName(change->outcome()) : change->feedback();
        };
        const auto runFile = [&](std::size_t slot) {
            if (action != "execute") throw std::runtime_error("Unexpected Console program callback");
            const auto *file = fileBank.at(slot - 1);
            if (!file) throw std::runtime_error("Console program slot is empty");
            return prepareOutcome({.action = ConsoleAction::Run, .directory = directory,
                .program = value, .programFile = file->id});
        };
        const auto stageCommand = [&](Engine::ViewCommand request) -> std::string {
            const auto &argument = request.argument;
            if (request.name == "console.delete" && action == "delete" && argument.empty())
                return prepareOutcome({ConsoleAction::Delete, directory});
            if (request.name == "console.shutdown" && action == "shutdown" && argument.empty())
                return prepareOutcome({ConsoleAction::Shutdown, directory, currentState.sysDeleted});
            if (request.name == "console.erase" && action == "erase" && argument == value && value != "sys")
                return prepareOutcome({ConsoleAction::Erase, directoryFor(value)});
            if (request.name == "console.run-file" && action == "execute") {
                std::size_t slot = 0;
                const auto end = argument.data() + argument.size();
                const auto parsed = std::from_chars(argument.data(), end, slot);
                if (parsed.ec != std::errc{} || parsed.ptr != end || slot < 1 || slot > FileBank::maxFiles)
                    throw std::runtime_error("Invalid Console program slot");
                return runFile(slot);
            }
            throw std::runtime_error("Unexpected Console command");
        };
        auto host = sources(fileBank, logBank);
        host.push_back(Engine::commandBinding(String, [&](Engine::ViewCommand request) -> ScriptValue {
            return stageCommand(std::move(request));
        }));
        host.insert(host.end(), {
            {"string_arg", {String, String}, Nil, [&](Args a) { return argument(string(a[0]), string(a[1])); }},
            {"integer_arg", {String, Integer}, Nil, [&](Args a) { return argument(string(a[0]), std::get<std::int64_t>(a[1])); }},
            {"format", {String}, String, [&](Args a) {
                auto result = display->content.viewText(display->target, locale, string(a[0]), arguments);
                arguments.clear();
                return result.message.text;
            }},
            {"prompt", {String}, Nil, [&](Args a) -> ScriptValue {
                if (prompt || (action != "submit" && action != "cd")) throw std::runtime_error("Unexpected prompt");
                const std::array fields{InputFieldReplacement{display->field->id(), string(a[0])}};
                prompt = display->input->prepareReplacements(fields);
                return {};
            }},
            {"stage_state", {Boolean}, Nil, [&](Args a) -> ScriptValue {
                stageState(std::get<bool>(a[0]));
                return {};
            }},
            {"run_file", {Integer}, String, [&](Args a) -> std::string {
                return runFile(number(a[0], 1, FileBank::maxFiles));
            }},
            {"apply", {}, String, [&](Args) -> std::string {
                if (action == "delete") return stageCommand({"console.delete", ""});
                if (action == "shutdown") return stageCommand({"console.shutdown", ""});
                if (action == "execute") return prepareOutcome({ConsoleAction::Run, directory, false, value});
                if (action == "erase" && value == "sys") {
                    stageState(true);
                    return "applied";
                }
                if (action == "erase") return stageCommand({"console.erase", value});
                throw std::runtime_error("Unexpected Console effect");
            }},
            {"enqueue", {String, String, Integer}, Nil, [&](Args a) -> ScriptValue {
                const auto &event = string(a[0]), &payload = string(a[1]);
                if (event.empty() || event.size() > 64 || event == "enter" || event == "submit")
                    throw std::runtime_error("Invalid queued action");
                if (event == "erase" && (action != "delete" || !permitsErase(change, payload, directory)))
                    throw std::runtime_error("Unapproved erase callback");
                if (event == "execute" && (action != "run" || payload != value))
                    throw std::runtime_error("Unapproved program callback");
                if ((event == "erase" || event == "execute") &&
                    std::ranges::any_of(pending, [&](const auto &c) { return c.action == event && c.value == payload; }))
                    throw std::runtime_error("Repeated Console callback");
                return enqueue(pending, event, payload, number(a[2], 0, INT32_MAX));
            }},
            {"append", {String}, Nil, [&](Args a) -> ScriptValue {
                return enqueue(tail, "text", string(a[0]));
            }},
            {"reveal", {String, Integer}, Nil, [&](Args a) -> ScriptValue {
                if (caption || (action != "text" && action != "echo")) throw std::runtime_error("Unexpected reveal");
                output = string(a[0]);
                caption.emplace(data, display->rows.back()->caption);
                caption->start(string(a[0]), now, number(a[1], 1, 60000));
                return {};
            }},
            {"dialog", {String, String}, Nil, [&](Args a) -> ScriptValue {
                if (dialog) throw std::runtime_error("Duplicate Console dialog");
                dialog.emplace(string(a[0]), string(a[1]));
                return {};
            }},
            {"navigate", {String}, Nil, [&](Args a) -> ScriptValue {
                if (navigation) throw std::runtime_error("Duplicate Console navigation");
                if (string(a[0]) == "exit") navigation = ConsoleNavigation::Menu;
                else if (string(a[0]) == "disconnect") navigation = ConsoleNavigation::Disconnect;
                else throw std::runtime_error("Invalid Console navigation");
                return {};
            }},
        });
        const std::array<ScriptValue, 4> args{
            std::string(consoleDirectoryName(directory)), action, value, currentState.sysDeleted,
        };
        ScriptLimits limits;
        if (action == "run" || action == "execute") limits.hostCalls = 1024;
        if (action == "dir" || action == "delete") {
            limits.hostCalls = 65536;
            limits.instructions = 1000000;
        }
        const auto next = directoryFor(display->content.invokeView(display->target, "handle", args, std::move(host), limits));
        if (!arguments.empty() || (next != directory && action != "cd") || (prompt && !prompt->current()))
            throw std::runtime_error("Invalid Console publication");
        const ConsoleViewState nextState{next, nextViewState.value_or(currentState.sysDeleted)};
        std::unique_ptr<ScriptProgram> candidate;
        if (nextState != currentState) candidate = prepareViewState(display->content, nextState);
        const bool front = !pending.empty() && placementFor(*display->placement, action) == QueuePlacement::Front;
        std::vector<ViewCanvas::Caption> history;
        if (caption) {
            changeHistory(*display, "roll", display->rows.size(), caption->text());
            const auto captions = readHistory(*display);
            if (captions.back() != caption->text())
                throw std::runtime_error("Invalid current Console history caption");
            history = prepareHistory(*display, captions);
            preflightLine(*display, output);
        }
        if (!pending.empty() && action != "submit") preflight(*display, pending);
        queue.insert(std::move(pending), front, delayedCommand());
        queue.insert(std::move(tail), false, delayedCommand());
        if (dialog) display->canvas->showError(dialog->first, dialog->second, now);
        if (change) {
            if (change->outcome() == ConsoleOutcome::Disconnected) disconnection.emplace(std::move(*change));
            else if (action != "execute" || change->outcome() != ConsoleOutcome::Declined) session->commitConsole(*change);
        }
        if (prompt) prompt->publish();
        if (caption) {
            reveal = std::move(*caption);
            publishHistory(*display, std::move(history));
        }
        if (candidate) display->state = std::move(candidate);
        request = navigation;
    }
    void bindInput(const std::shared_ptr<Display> &page, const Control &button, const std::string &role) {
        const auto active = [this, weak = std::weak_ptr(page)] {
            return !weak.expired() && weak.lock() == display && interactive();
        };
        button->on(PointerAction::Up, [this, active, role](Button &) {
            if (!active()) return;
            try {
                const auto action = GameEntry::handle(display->content, operation(), {"action", role}, false);
                if (action.empty()) return;
                if (action == "edit") buttons->highlight(display->field);
                else if (action == "submit") execute({action, display->field->caption});
                else throw std::runtime_error("Invalid Console action");
            } catch (const std::exception &why) { failure(why); }
        });
        button->on(PointerAction::Down, [this, active](Button &b) {
            if (active()) buttons->press(buttons->get(b.id()));
        });
        button->on(PointerAction::Move, [this, active](Button &b) {
            if (active()) buttons->hover(buttons->get(b.id()), now);
        });
    }

    void preflightLine(Display &page, std::string_view text) {
        page.canvas->preflightCaption(page.canvas->prepareRegionCaption(page.rows.back(), text));
    }

    void preflight(Display &page, const auto &commands) {
        for (const auto &command : commands)
            if (command.action == "text") preflightLine(page, command.value);
    }

    void render(Display &page, bool preview = false) {
        if (preview) {
            preflight(page, queue.commands());
            if (reveal.active()) preflightLine(page, reveal.target());
        }
        page.canvas->draw(preview, [&] { page.input->draw(now / 1000); });
    }

    std::int64_t delayedCommand() const { return wait ? wait->command : 0; }

    ConsoleStep nextStep(ScriptProgram &policy, const std::optional<ConsoleQueue::Head> &head) {
        const bool revealing = reveal.active();
        const auto delay = head ? std::int64_t(head->command.delay) : -1;
        const std::array<ScriptValue, 4> facts{
            std::int64_t(now), revealing, wait ? std::int64_t(wait->deadline) : -1, delay,
        };
        const auto step = std::get<std::string>(policy.invoke("handle", facts));
        if (step == "wait") return ConsoleStep::Wait;
        if (step == "wait-until-deadline" && wait && !revealing &&
            !Engine::presentationDeadlineExpired(now, wait->deadline)) return ConsoleStep::WaitUntilDeadline;
        if (step == "reveal" && revealing) return ConsoleStep::Reveal;
        if (!revealing && delay > 0) {
            if (step == "delay") return ConsoleStep::StartDelay;
            if (step == "schedule") return ConsoleStep::ScheduleDelay;
        }
        if (step == "dispatch" && !revealing && delay == 0) return ConsoleStep::Dispatch;
        throw std::runtime_error("Invalid Console update operation");
    }

    void present(const ContentSet &content, ViewRoute route) {
        std::span<const Control> previous;
        const auto focus = display ? display->input->focusedRole() : std::nullopt;
        auto page = std::make_shared<Display>(content, std::move(route));
        const auto timing = nextStep(*content.activateView(updateTarget), queue.head(delayedCommand()));
        page->update = content.activateView(updateTarget);
        const auto placementProbe = content.activateView(placementTarget);
        placementFor(*placementProbe, "enter");
        placementFor(*placementProbe, "submit");
        page->placement = content.activateView(placementTarget);
        if (display) previous = display->canvas->registrations();
        const auto snapshot = display ? readViewState(*display->state) :
            ConsoleViewState{directoryFor(content.invokeView(page->target, "open", {}, {}))};
        page->state = prepareViewState(content, snapshot);

        ButtonManager::Replacement replacement(*buttons, previous);
        auto legacy = std::make_shared<InputConfiguration>();
        page->canvas = std::make_unique<ViewCanvas>(*renderer, ViewSource(data, content, assets, resources, locale, localized), *buttons, *messages,
            page->target, now, [legacy, weak = std::weak_ptr(page)](const Control &control, const std::string &action) {
                if (action == "output") {
                    if (control->bounds.w <= 20 || control->bounds.h <= 4) throw std::runtime_error("Invalid Console row");
                    if (const auto owner = weak.lock()) owner->rows.push_back(control);
                } else if (action == "edit" && legacy->fields.empty()) {
                    legacy->fields.push_back({control->id(), InputFieldStyle::Text, "edit"});
                } else if (action == "submit" && legacy->submit.empty()) {
                    legacy->submit = control->id();
                } else {
                    throw std::runtime_error("Unexpected Console control");
                }
            });
        auto host = page->canvas->bindings();
        ViewCanvas::InputLayout input;
        auto editors = page->canvas->inputBindings(input);
        host.insert(host.end(), std::make_move_iterator(editors.begin()), std::make_move_iterator(editors.end()));
        using enum ScriptKind;
        std::optional<CatalogSelection> legacyOutput;
        host.push_back({"output_style", {String}, Nil, [&](Args a) -> ScriptValue {
            legacyOutput = content.viewText(page->target, locale, string(a[0]));
            return {};
        }});
        const std::array<ScriptValue, 2> args{std::string(consoleDirectoryName(snapshot.directory)), snapshot.sysDeleted};
        const auto prompt = content.invokeView(page->target, "compose", args, std::move(host));
        if (page->rows.empty() || (display && page->rows.size() != display->rows.size()))
            throw std::runtime_error("Missing Console output or changed history size");
        if (!input.placeholder && input.config.fields.empty()) {
            input.config = std::move(*legacy);
        } else if (!input.placeholder || !legacy->fields.empty() || !legacy->submit.empty()) {
            throw std::runtime_error("Incomplete or mixed Console input declarations");
        }
        if (input.config.fields.size() != 1 || input.config.submit.empty())
            throw std::runtime_error("Console requires one editor and a submit control");
        const auto &field = input.config.fields.front();
        if (field.role != "edit" || field.id == input.config.submit ||
            (field.style != InputFieldStyle::Text && field.style != InputFieldStyle::BoxedText))
            throw std::runtime_error("Console requires a visible single-line edit field and a separate submit control");
        const auto submit = buttons->get(input.config.submit);
        page->field = buttons->get(field.id);
        if (std::ranges::find(page->rows, page->field) != page->rows.end() ||
            std::ranges::find(page->rows, submit) != page->rows.end())
            throw std::runtime_error("Console input controls cannot be output rows");
        const std::array values{InputFieldReplacement{field.id, display ? display->field->caption : prompt}};
        page->input = page->canvas->prepareInput(std::move(input.config), values, page->canvas->registrations(),
                                                !localized && locale == "en");
        bindInput(page, page->field, "edit");
        bindInput(page, submit, "submit");
        for (const auto &row : page->rows) {
            if (legacyOutput) page->canvas->bindRegionCaption(row, *legacyOutput, RemoteTextStyle::InsetWrapped);
            page->canvas->preflightCaption(page->canvas->prepareRegionCaption(row, ""));
        }
        page->history = content.activateView(historyTarget);
        const std::array<ScriptValue, 1> rowCount{std::int64_t(page->rows.size())};
        if (!std::holds_alternative<std::monostate>(page->history->invoke("open", rowCount)))
            throw std::runtime_error("Invalid Console history initialization");
        if (display) {
            for (std::size_t i = 0; i < page->rows.size(); ++i)
                changeHistory(*page, "set", i + 1, display->rows[i]->caption);
        }
        auto captions = readHistory(*page);
        if (display) {
            for (std::size_t i = 0; i < captions.size(); ++i)
                if (captions[i] != display->rows[i]->caption)
                    throw std::runtime_error("Console history did not preserve its visible captions");
        }
        publishHistory(*page, prepareHistory(*page, captions));
        render(*page, true);
        const bool opening = !display;
        display = page;
        if (opening) execute({"enter", principal ? principal->name : std::string{}});
        using Replacement = ButtonManager::Replacement;
        replacement.commit(Replacement::Interaction::Retain,
                           opening ? Replacement::Placement::Front : Replacement::Placement::PreviousLayer);
        if (wait) wait->wakeAtDeadline = timing == ConsoleStep::WaitUntilDeadline;
        if (focus) buttons->highlight(page->input->fieldForRole(*focus));
    }
};

ConsolePage::ConsolePage(SDL_Renderer &renderer, const ViewSource &shared, ButtonManager &buttons,
                         MessageBox &messages, GameSession &session, std::uint32_t now,
                         ViewRoute route, const RetainedLanMenuChoice *choice)
    : _state(std::make_shared<State>(renderer, shared, buttons, messages, session, now, choice)) {
    _state->present(shared.content, std::move(route));
}

void ConsolePage::reload(const ContentSet &content, ViewRoute route, std::uint32_t now) {
    if (!_state->interactive() || _state->display->input->composing())
        throw std::logic_error("Console is unavailable during input composition or while inactive");
    _state->now = now;
    _state->present(content, std::move(route));
}
ConsolePage::~ConsolePage() = default;
void ConsolePage::start() noexcept { _state->started=true; }
bool ConsolePage::event(const SDL_Event &event,std::uint32_t now) {
    auto &s=*_state; s.now=now;
    return s.interactive() && s.display->input->event(event);
}
void ConsolePage::update(std::uint32_t now) {
    auto &s=*_state; s.now=now;
    if (!s.interactive()) {
        if (s.started && !s.current() && !s.retainedOnLan()) {
            s.started = false;
            s.queue.clear();
            s.reveal.cancel();
            s.wait.reset();
        }
        return;
    }
    try {
        s.display->canvas->update(now);
        if (!s.reveal.active() && s.queue.empty()) return;
        const auto head = s.queue.head(s.delayedCommand());
        const auto step = s.nextStep(*s.display->update, head);
        switch (step) {
        case ConsoleStep::Wait:
            if (s.wait) s.wait->wakeAtDeadline = false;
            break;
        case ConsoleStep::WaitUntilDeadline:
            s.wait->wakeAtDeadline = true;
            break;
        case ConsoleStep::Reveal:
            s.reveal.update(now);
            if (s.display->rows.back()->caption != s.reveal.text()) {
                auto caption = s.display->canvas->prepareRegionCaption(s.display->rows.back(), s.reveal.text());
                changeHistory(*s.display, "set", s.display->rows.size(), s.reveal.text());
                s.display->canvas->publishCaption(std::move(caption));
            }
            break;
        case ConsoleStep::StartDelay:
        case ConsoleStep::ScheduleDelay:
            s.wait = State::Delay{head->id, now + std::exchange(head->command.delay, 0),
                                  step == ConsoleStep::ScheduleDelay};
            break;
        case ConsoleStep::Dispatch: {
            if (s.wait) s.redrawRequested = true;
            s.wait.reset();
            s.execute(s.queue.take(head->id));
            break;
        }
        }
    } catch (const std::exception &why) { s.failure(why); }
}
void ConsolePage::draw() {
    auto &s = *_state;
    if (s.current() || s.retainedOnLan()) s.render(*s.display);
}
TutorialRemotePage ConsolePage::observation() const { return _state->display->observation; }
bool ConsolePage::animating() const {
    const auto &s = *_state;
    if (!s.interactive()) return false;
    const bool queueNeedsFrame = s.wait ? !s.wait->wakeAtDeadline : !s.queue.empty();
    return queueNeedsFrame || s.reveal.active() || s.display->canvas->animating(s.now) || s.display->input->animating();
}
std::optional<int> ConsolePage::presentationWakeDelay(std::uint32_t now) const {
    const auto &s = *_state;
    if (!s.interactive() || !s.wait || !s.wait->wakeAtDeadline || s.reveal.active()) return {};
    return Engine::presentationDelayUntilDue(now, s.wait->deadline);
}
bool ConsolePage::takeRedrawRequest() {
    return std::exchange(_state->redrawRequested, false);
}
std::optional<ConsoleNavigation> ConsolePage::takeRequest() { return std::exchange(_state->request,{}); }
std::optional<SessionConsoleChange> ConsolePage::takeDisconnection() {
    auto change = std::move(_state->disconnection);
    _state->disconnection.reset();
    return change;
}
std::optional<std::string> ConsolePage::takeError() { return std::exchange(_state->error,{}); }
std::vector<std::shared_ptr<Button>> ConsolePage::registrations() const { return _state->display->canvas->registrations(); }
} // namespace HackerElite
