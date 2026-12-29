// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/console_page.h"
#include "app/game_entry.h"
#include "app/view_arguments.h"
#include "app/view_canvas.h"
#include "i18n/utf8.h"
#include "ui/access_log_rows.h"
#include "ui/login_input.h"
#include <algorithm>
#include <array>
#include <iterator>
#include <list>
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

constexpr std::string_view updateTarget = "hacker-elite:console-update";
enum class ConsoleStep { Wait, Reveal, StartDelay, Dispatch };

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
    std::unique_ptr<ScriptProgram> update, placement, history;
    std::unique_ptr<LoginInput> input;
    std::vector<Control> rows;
    Control field, post;
    CatalogSelection blank;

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

void publishHistory(Display &page, std::vector<std::string> captions) {
    for (std::size_t i = 0; i < captions.size(); ++i)
        page.rows[i]->caption = std::move(captions[i]);
}
} // namespace

struct ConsolePage::State {
    SDL_Renderer *renderer;
    const CatalogLoginData *shared;
    GameSession *session;
    ButtonManager *buttons;
    MessageBox *messages;
    RemoteTextPainter painter;
    std::shared_ptr<Display> display;
    std::list<Command> queue;
    CaptionReveal reveal;
    ConsoleDirectory directory = ConsoleDirectory::Root;
    bool viewState = false, started = false, failed = false;
    std::optional<std::uint32_t> deadline;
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

    State(SDL_Renderer &r, const CatalogLoginData &s, ButtonManager &b, MessageBox &m, GameSession &game,
          std::uint32_t time, const RetainedLanMenuChoice *choice)
        : renderer(&r), shared(&s), session(&game), buttons(&b), messages(&m),
          painter(r,s.assets->fonts,s.assets->theme), reveal(s.data),
          revision(game.revision()), access(game.remoteAccessEpoch()), now(time) {
        const bool permitted = choice ? game.permitsRetainedLanEntry(*choice, RemoteOperation::OpenConsole) :
            game.permitsRemote(RemoteOperation::OpenConsole);
        const auto *identity = game.remotePrincipal();
        if (!game.usesGameplay(*s.content) || !permitted || (!identity && !choice))
            throw std::logic_error("Console requires its current remote authority");
        if (identity) principal = *identity;
        route = game.state()->route;
        registration = game.state()->profile.registration;
        if (const auto *owner = game.lanMainServerPage()) {
            lanOwner = owner->id;
            lanConnection = game.lanConnectionEpoch();
        }
    }
    RemoteText line(const Display &page, const std::string &text, SDL_Rect bounds) const {
        auto selected = page.blank;
        selected.message.text = text;
        return prepareRemoteText(shared->data, shared->assets->fonts, selected, RemoteTextStyle::ConsoleText, bounds,
                                 !shared->localized && shared->locale == "en");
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
        failed = true; queue.clear(); reveal.cancel(); deadline.reset();
    }
    const FileBank &files() const {
        const auto *host=session->state()->findHost(session->state()->computerAddressAt(route.back()));
        if (!host || !host->files) throw std::logic_error("Console file bank is unavailable");
        return *host->files;
    }
    const AccessLogBank &logs() const {
        const auto *computer=session->state()->computerAt(route.back());
        if (!computer || !computer->logs) throw std::logic_error("Console log bank is unavailable");
        return *computer->logs;
    }
    std::vector<ScriptHostFunction> sources() const {
        using enum ScriptKind;
        const auto file = [this](Args a) -> const FileData & {
            const auto &entries = files().entries();
            return entries.at(number(a[0], 1, int(entries.size())) - 1).value().data;
        };
        const auto log = [this](Args a) -> const AccessLog & {
            const auto &entries = logs().entries();
            return entries.at(number(a[0], 1, int(entries.size())) - 1).visible.value();
        };
        return {
            literalSearch(),
            {"extent", {String}, Integer, [this](Args a) -> std::int64_t {
                if (string(a[0]) == "logs") return logs().entries().size();
                if (string(a[0]) == "files") return files().entries().size();
                if (string(a[0]) == "populated")
                    return std::ranges::count_if(files().entries(), [](const auto &f) { return f.has_value(); });
                throw std::runtime_error("Unknown Console bank");
            }},
            {"present", {String, Integer}, Boolean, [this](Args a) {
                const auto slot = number(a[1], 1, AccessLogBank::maxSlots) - 1;
                if (string(a[0]) == "logs") return logs().entries().at(slot).visible.has_value();
                if (string(a[0]) == "files") return files().entries().at(slot).has_value();
                throw std::runtime_error("Unknown Console bank");
            }},
            {"file_name", {Integer}, String, [file](Args a) { return file(a).title; }},
            {"file_type", {Integer}, Integer, [file](Args a) { return std::int64_t(file(a).type); }},
            {"file_size", {Integer}, Integer, [file](Args a) { return std::int64_t(file(a).size); }},
            {"number", {Integer, String}, Integer, [log](Args a) { return logNumber(log(a), string(a[1])); }},
            {"value", {Integer, String, Integer}, String, [log](Args a) {
                return logValue(log(a), string(a[1]), number(a[2], 0, 64));
            }},
        };
    }

    bool permitsErase(const std::optional<SessionConsoleChange> &change, const std::string &name) const {
        if (!change) return false;
        if (change->outcome() == ConsoleOutcome::ReadyFormat) return name == "sys" || name == "usr";
        return change->outcome() == ConsoleOutcome::Ready && name == consoleDirectoryName(directory) &&
            (name == "usr" || name == "log" || name == "sys");
    }

    void execute(const Command &command) {
        using enum ScriptKind;
        const auto &action = command.action;
        const auto &value = command.value;
        std::list<Command> pending, tail;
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
        const auto enqueue = [&](std::list<Command> &batch, const std::string &event, const std::string &payload,
                                 std::uint32_t delay = 0) -> ScriptValue {
            if (pending.size() + tail.size() + queue.size() >= 2 * AccessLogBank::maxSlots + 256)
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
        auto host = sources();
        host.insert(host.end(), {
            {"string_arg", {String, String}, Nil, [&](Args a) { return argument(string(a[0]), string(a[1])); }},
            {"integer_arg", {String, Integer}, Nil, [&](Args a) { return argument(string(a[0]), std::get<std::int64_t>(a[1])); }},
            {"format", {String}, String, [&](Args a) {
                auto result = display->content.viewText(display->target, shared->locale, string(a[0]), arguments);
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
                if (action != "execute") throw std::runtime_error("Unexpected Console program callback");
                const auto slot = number(a[0], 1, FileBank::maxFiles) - 1;
                const auto *file = files().at(slot);
                if (!file) throw std::runtime_error("Console program slot is empty");
                return prepareOutcome({.action = ConsoleAction::Run, .directory = directory,
                    .program = value, .programFile = file->id});
            }},
            {"apply", {}, String, [&](Args) -> std::string {
                if (action == "delete") return prepareOutcome({ConsoleAction::Delete, directory});
                if (action == "shutdown") return prepareOutcome({ConsoleAction::Shutdown, directory, viewState});
                if (action == "execute") return prepareOutcome({ConsoleAction::Run, directory, false, value});
                if (action == "erase" && value == "sys") {
                    stageState(true);
                    return "applied";
                }
                if (action == "erase") return prepareOutcome({ConsoleAction::Erase, directoryFor(value)});
                throw std::runtime_error("Unexpected Console effect");
            }},
            {"enqueue", {String, String, Integer}, Nil, [&](Args a) -> ScriptValue {
                const auto &event = string(a[0]), &payload = string(a[1]);
                if (event.empty() || event.size() > 64 || event == "enter" || event == "submit")
                    throw std::runtime_error("Invalid queued action");
                if (event == "erase" && (action != "delete" || !permitsErase(change, payload)))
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
                caption.emplace(shared->data, display->rows.back()->caption);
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
        const std::array<ScriptValue, 4> args{std::string(consoleDirectoryName(directory)), action, value, viewState};
        ScriptLimits limits;
        if (action == "run" || action == "execute") limits.hostCalls = 1024;
        if (action == "dir" || action == "delete") {
            limits.hostCalls = 65536;
            limits.instructions = 1000000;
        }
        const auto next = directoryFor(display->content.invokeView(display->target, "handle", args, std::move(host), limits));
        if (!arguments.empty() || (next != directory && action != "cd") || (prompt && !prompt->current()))
            throw std::runtime_error("Invalid Console publication");
        auto insertion = queue.end();
        if (!pending.empty() && placementFor(*display->placement, action) == QueuePlacement::Front)
            insertion = deadline ? std::next(queue.begin()) : queue.begin();
        std::vector<std::string> captions;
        if (caption) {
            changeHistory(*display, "roll", display->rows.size(), caption->text());
            captions = readHistory(*display);
            if (captions.back() != caption->text())
                throw std::runtime_error("Invalid current Console history caption");
        }
        if (caption || (!pending.empty() && action != "submit")) {
            display->canvas->draw(true, [&] {
                if (caption) {
                    for (std::size_t i = 0; i + 1 < captions.size(); ++i) {
                        const auto &text = captions[i];
                        const bool seen = std::ranges::any_of(display->rows, [&](const auto &row) {
                            return row->caption == text;
                        });
                        if (!seen) painter.draw(line(*display, text, display->rows[i]->bounds));
                    }
                    painter.draw(line(*display, output, display->rows.back()->bounds));
                }
                preflight(*display, pending);
            });
        }
        if (dialog) display->canvas->showError(dialog->first, dialog->second, now);
        if (change) {
            if (change->outcome() == ConsoleOutcome::Disconnected) disconnection.emplace(std::move(*change));
            else if (action != "execute" || change->outcome() != ConsoleOutcome::Declined) session->commitConsole(*change);
        }
        if (prompt) prompt->publish();
        if (caption) {
            reveal = std::move(*caption);
            publishHistory(*display, std::move(captions));
        }
        directory = next;
        if (nextViewState) viewState = *nextViewState;
        request = navigation;
        queue.splice(insertion, pending);
        queue.splice(queue.end(), tail);
    }
    void bind(const std::shared_ptr<Display> &page, const Control &button, const std::string &role) {
        if (role == "output") {
            if (button->bounds.w <= 20 || button->bounds.h <= 4) throw std::runtime_error("Invalid Console row");
            page->rows.push_back(button);
            return;
        }
        if (role == "edit" && !page->field) page->field = button;
        else if (role == "submit" && !page->post) page->post = button;
        else throw std::runtime_error("Unexpected Console control");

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

    void preflight(const Display &page, const std::list<Command> &commands) {
        for (const auto &command : commands)
            if (command.action == "text") painter.draw(line(page, command.value, page.rows.back()->bounds));
    }

    void render(Display &page, bool preview = false) {
        page.canvas->draw(preview, [&] {
            if (preview) preflight(page, queue);
            for (const auto &row : page.rows) painter.draw(line(page, row->caption, row->bounds));
            if (!SDL_SetRenderClipRect(renderer, nullptr)) throw std::runtime_error(SDL_GetError());
            page.input->draw(now / 1000);
        });
    }

    ConsoleStep nextStep(ScriptProgram &policy) const {
        const bool revealing = reveal.active();
        const auto delay = queue.empty() ? -1 : std::int64_t(queue.front().delay);
        const std::array<ScriptValue, 4> facts{
            std::int64_t(now), revealing, deadline ? std::int64_t(*deadline) : -1, delay,
        };
        const auto step = std::get<std::string>(policy.invoke("handle", facts));
        if (step == "wait") return ConsoleStep::Wait;
        if (step == "reveal" && revealing) return ConsoleStep::Reveal;
        if (step == "delay" && !revealing && delay > 0) return ConsoleStep::StartDelay;
        if (step == "dispatch" && !revealing && delay == 0) return ConsoleStep::Dispatch;
        throw std::runtime_error("Invalid Console update operation");
    }

    void present(const ContentSet &content, ViewRoute route) {
        std::span<const Control> previous;
        const bool focused = display && buttons->highlighted() == display->field;
        auto page = std::make_shared<Display>(content, std::move(route));
        nextStep(*content.activateView(updateTarget));
        page->update = content.activateView(updateTarget);
        const auto placementProbe = content.activateView(placementTarget);
        placementFor(*placementProbe, "enter");
        placementFor(*placementProbe, "submit");
        page->placement = content.activateView(placementTarget);
        if (display) previous = display->canvas->registrations();
        else directory = directoryFor(content.invokeView(page->target, "open", {}, {}));

        ButtonManager::Replacement replacement(*buttons, previous);
        page->canvas = std::make_unique<ViewCanvas>(*renderer, ViewSource(*shared, content), *buttons, *messages,
            page->target, now, [this, weak = std::weak_ptr(page)](const Control &control, const std::string &role) {
                bind(weak.lock(), control, role);
            });
        auto host = page->canvas->bindings();
        using enum ScriptKind;
        host.push_back({"output_style", {String}, Nil, [&](Args a) -> ScriptValue {
            page->blank = content.viewText(page->target, shared->locale, string(a[0]));
            return {};
        }});
        const std::array<ScriptValue, 2> args{std::string(consoleDirectoryName(directory)), viewState};
        const auto prompt = content.invokeView(page->target, "compose", args, std::move(host));
        if (page->rows.empty() || !page->field || !page->post || page->blank.provider.empty() ||
            (display && page->rows.size() != display->rows.size()))
            throw std::runtime_error("Invalid Console controls or changed history size");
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
        publishHistory(*page, std::move(captions));
        page->field->caption = display ? display->field->caption : prompt;
        buttons->makeEditable(page->field->id());
        page->input = std::make_unique<LoginInput>(*SDL_GetRenderWindow(renderer), *renderer, shared->data,
            shared->assets->fonts, *buttons, *messages, content.catalogs(), shared->assets->theme, shared->locale,
            !shared->localized && shared->locale == "en",
            InputConfiguration{{{page->field->id(), InputFieldStyle::Text}}, page->post->id()});
        render(*page, true);
        const bool opening = !display;
        display = page;
        if (opening) execute({"enter", principal ? principal->name : std::string{}});
        using Replacement = ButtonManager::Replacement;
        replacement.commit(Replacement::Interaction::Retain,
                           opening ? Replacement::Placement::Front : Replacement::Placement::PreviousLayer);
        if (focused) buttons->highlight(page->field);
    }
};

ConsolePage::ConsolePage(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons,
                         MessageBox &messages, GameSession &session, std::uint32_t now,
                         const ContentSet &views, ViewRoute route, const RetainedLanMenuChoice *choice)
    : _state(std::make_shared<State>(renderer, shared, buttons, messages, session, now, choice)) {
    _state->present(views, std::move(route));
}

void ConsolePage::reload(const ContentSet &content, std::uint32_t now) {
    if (!_state->interactive() || _state->display->input->composing())
        throw std::logic_error("Console is unavailable during input composition or while inactive");
    _state->now = now;
    _state->present(content, GameEntry::lookup(content, operation()));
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
        if (s.started && !s.current() && !s.retainedOnLan()) { s.queue.clear(); s.reveal.cancel(); s.deadline.reset(); }
        return;
    }
    try {
        s.display->canvas->update(now);
        if (!s.reveal.active() && s.queue.empty()) return;
        switch (s.nextStep(*s.display->update)) {
        case ConsoleStep::Wait:
            break;
        case ConsoleStep::Reveal:
            s.reveal.update(now);
            if (s.display->rows.back()->caption != s.reveal.text()) {
                changeHistory(*s.display, "set", s.display->rows.size(), s.reveal.text());
                s.display->rows.back()->caption = s.reveal.text();
            }
            break;
        case ConsoleStep::StartDelay:
            s.deadline = now + std::exchange(s.queue.front().delay, 0);
            break;
        case ConsoleStep::Dispatch: {
            s.deadline.reset();
            auto command = std::move(s.queue.front());
            s.queue.pop_front();
            s.execute(command);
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
    return s.interactive() && (!s.queue.empty() || s.reveal.active() || s.deadline ||
                               s.display->canvas->animating(s.now) || s.display->input->animating());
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
