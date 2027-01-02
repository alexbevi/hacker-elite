// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/remote_view.h"
#include "app/console_page.h"
#include "app/game_entry.h"
#include "app/remote_rows.h"
#include "app/remote_computer.h"
#include "app/remote_record_form.h"
#include "app/remote_log_rows.h"
#include "app/remote_file_rows.h"
#include "content/view_action.h"
#include <algorithm>
#include <utility>

namespace HackerElite {
namespace {
bool matchesMenuRoute(RemoteComputerKind kind, RemoteMenu menu, std::string_view operation) {
    const auto scope = remoteSiteName(kind) + (menu == RemoteMenu::Main ? ".menu" : ".admin");
    if (operation == scope) return true;
    return operation.starts_with(scope + ".") && operation.size() > scope.size() + 1;
}

bool hasOperatorMenu(RemoteComputerKind kind) {
    return kind == RemoteComputerKind::CompanyInternal || kind == RemoteComputerKind::StockMarket;
}
} // namespace
struct RemoteView::State final : RemotePanels {
    SDL_Renderer *renderer;
    ViewSource shared;
    GameSession *session;
    ButtonManager *buttons;
    MessageBox *messages;
    std::weak_ptr<State> self;
    std::shared_ptr<ViewList> frame, rootFrame;
    std::shared_ptr<ViewForm> form;
    std::unique_ptr<RemoteRecordForm> recordForm;
    std::optional<RemoteLogRows> logs;
    std::optional<RemoteFileRows> files;
    std::shared_ptr<Button> reloadFocus;
    std::string formCollection;
    SoundCommandQueue sounds;
    std::optional<RemoteSnapshot> snapshot;
    std::string page;
    RemoteRoute destination;
    std::optional<RemoteMenu> parent;
    std::optional<RemoteOperation> selection;
    std::map<RemoteOperation, bool> permissions;
    std::optional<RemoteComputerKind> menuSite;
    std::size_t reports = 0;
    RemoteBranch branch;
    std::string target;
    std::unique_ptr<RemoteRows> rows;
    TutorialRemotePage observation = TutorialRemotePage::Other;
    std::vector<std::string> route;
    std::optional<RemotePrincipal> principal;
    struct LanMenu {
        std::uint32_t owner;
        std::uint64_t connection;
    };
    std::optional<LanMenu> lan;
    AgentRegistration registration;
    std::uint64_t revision, access, generation = 0, serial = 0;
    std::uint32_t now;
    std::optional<std::string> error;
    std::optional<PreparedSessionCommand> request;
    std::uint64_t requestFrame = 0;
    bool started = false, returning = false, failed = false, revealTasks = false;
    State(SDL_Renderer &r, ViewSource s, ButtonManager &b, MessageBox &m, GameSession &game,
          std::uint32_t time, RemoteRoute dest, ViewRoute view, const State *previous,
          std::optional<RemoteActions> purchases, RemoteBranch child, const SessionAuthentication *login,
          const RetainedLanMenuChoice *choice)
        : renderer(&r), shared(s), session(&game), buttons(&b), messages(&m), destination(dest),
          branch(std::move(child)), target(view.target), revision(game.revision()), access(game.remoteAccessEpoch()), now(time) {
        const auto &siteContent = purchases ? purchases->rules : s.content;
        const auto *operation = std::get_if<RemoteOperation>(&destination);
        const bool devices = branch.open && operation && *operation == RemoteOperation::AdministerHost;
        const bool records = operation && *operation == RemoteOperation::ReadRecords;
        const bool fileSource = operation && *operation == RemoteOperation::ListFiles;
        const bool logSource = operation && (*operation == RemoteOperation::ReadLogs ||
                                              *operation == RemoteOperation::ReadBankStatement);
        if (logSource && (branch.open || !view.snapshot.empty() ||
                          (!view.collection.empty() && view.collection != "logs")))
            throw std::runtime_error("Expected a log source");
        if (fileSource && (branch.open || !view.snapshot.empty() ||
                           (!view.collection.empty() && view.collection != "files")))
            throw std::runtime_error("File Server cannot request a data source");
        if (choice && !logSource && !fileSource)
            throw std::logic_error("Retained LAN choice requires Files or Logs");
        const bool editableRecords = records && RemoteRecordForm::supports(view.collection);
        if (records && (branch.open || (view.snapshot != "record" && !editableRecords)))
            throw std::runtime_error("Expected a record source");
        const auto *state = game.state();
        if (!state || !state->bootComplete || !game.usesGameplay(s.content) || !state->connected ||
            state->route.size() < 2 || (operation && !devices && !records && !logSource && !fileSource && !state->isInternalServices(state->route.back())) ||
            (operation && !logSource && !fileSource && !game.permitsRemote(*operation))) {
            if (records) throw std::logic_error("Host records require current records permission");
            if (devices) throw std::logic_error("Security requires current administrator access");
            throw std::logic_error("Remote view requires current Internal Services access");
        }

        if (devices) {
            if (view.parent == "administration") parent = RemoteMenu::Administration;
            else if (view.parent == "main") parent = RemoteMenu::Main;
            else throw std::runtime_error("Expected a parent menu");
        } else if (!view.parent.empty()) {
            throw std::runtime_error("Unexpected parent menu");
        } else if (!branch.open && destination != RemoteRoute{RemoteMenu::Main}) {
            parent = RemoteMenu::Main;
        }
        const auto *active = login ? &login->principal() : game.remotePrincipal();
        if (active) principal = *active;
        if (!operation || fileSource || (logSource && *operation == RemoteOperation::ReadLogs)) {
            const auto *node = logSource ? game.lanLogServerPage() : nullptr;
            if (!node) node = game.lanMainServerPage();
            if (node) lan = LanMenu{node->id, game.lanConnectionEpoch().value()};
        }
        if (!principal && !retained())
            throw std::logic_error("Remote access was cancelled");
        route = state->route;
        registration = state->profile.registration;
        const bool wantsSnapshot = !view.snapshot.empty();
        if (previous) {
            if (previous->session != session || previous->destination != destination ||
                previous->principal != principal || !previous->scope())
                throw std::logic_error("Cannot reload a stale view");
            if (bool(previous->logs) != logSource || bool(previous->files) != fileSource ||
                previous->snapshot.has_value() != wantsSnapshot ||
                bool(previous->recordForm) != editableRecords ||
                (editableRecords && previous->formCollection != view.collection))
                throw std::runtime_error("Cannot change a data source during reload");
        }
        if (!operation) {
            menuSite = connectedRemoteComputerKind(siteContent, game, *state);
            const auto menu = std::get<RemoteMenu>(destination);
            if (!menuSite || !matchesMenuRoute(*menuSite, menu, branch.name))
                throw std::logic_error("Menu does not match the current computer");
            if (hasOperatorMenu(*menuSite) && menu == RemoteMenu::Administration &&
                !game.permitsRemote(RemoteOperation::AdministerHost))
                throw std::logic_error("Administration requires current administrator access");
            if (view.collection != "operations" || branch.open) throw std::runtime_error("Expected a service menu");
            return;
        }
        if (logSource) {
            if (previous) {
                if (previous->failed || previous->returning || !previous->started || messages->visible())
                    throw std::logic_error("Logs are unavailable");
                logs.emplace(*previous->logs, shared);
            } else {
                logs.emplace(game, siteContent, shared, *operation, login, choice);
            }
            return;
        }
        if (fileSource) {
            if (previous) {
                if (!previous->started || previous->failed || messages->visible() ||
                    previous->files->read(*game.state()) != previous->files->bank())
                    throw std::logic_error("File Server is unavailable");
                files = previous->files;
            } else {
                files.emplace(game, siteContent, login, choice);
            }
            return;
        }
        if (editableRecords) {
            formCollection = std::move(view.collection);
            return;
        }
        if (branch.open) {
            rows = branch.open(shared, view);
            return;
        }
        if (wantsSnapshot)
            snapshot.emplace(view.snapshot, *operation, game, shared.content, previous ? &previous->snapshot.value() : nullptr);
        if (!view.collection.empty())
            rows = RemoteRows::open(view.collection, *operation, game, shared, target, *this, std::move(purchases), sounds);
    }

    void failure(const std::exception &why) {
        if (!files || !failed) error = why.what();
        failed = bool(files) || bool(logs) || world() || (rows && rows->stopsOnError());
        sounds.discardStaged();
    }
    WorldRows *world() const { return rows ? rows->world() : nullptr; }

    bool enabled(RemoteOperation operation) const {
        const auto found = permissions.find(operation);
        return found != permissions.end() && found->second;
    }
    bool retained() const {
        return lan && session->retainsLanPage(lan->owner) && !session->remoteIdentity();
    }
    bool scope() const {
        const auto *state = session->state();
        if (!state || !state->bootComplete || !state->connected || (rows && !rows->available()) ||
            (recordForm && !recordForm->available()) ||
            session->revision() != revision || state->route != route || state->profile.registration != registration)
            return false;
        if (lan) {
            const auto *node = logs && logs->lanLogServer() ? session->lanLogServerPage()
                                                            : session->lanMainServerPage();
            if (!node || node->id != lan->owner || session->lanConnectionEpoch() != lan->connection) return false;
            if (retained()) return true;
        }
        const auto *active = session->remotePrincipal();
        return session->remoteAccessEpoch() == access && active && *active == principal;
    }
    bool current() const {
        if (!scope() || (!frame && !form)) return false;
        const auto &controls = form ? form->registrations() : frame->registrations();
        return std::ranges::all_of(controls, [&](const auto &b) { return buttons->contains(b); });
    }
    bool interactive() const { return started && !returning && current() && !messages->visible(); }
    Button::Callback hover(std::uint64_t token) {
        return [weak = self, token](Button &button) {
            if (auto s = weak.lock(); s && token == s->generation && s->interactive()) {
                auto active = s->buttons->get(button.id());
                if (active.get() == &button) s->buttons->hover(active, s->now);
            }
        };
    }
    void action(const std::shared_ptr<Button> &b, std::uint64_t token, Button::Callback callback) {
        b->on(PointerAction::Up, std::move(callback));
        b->on(PointerAction::Down, [weak = self, token](Button &button) {
            if (auto s = weak.lock(); s && token == s->generation && s->interactive())
                s->buttons->press(s->buttons->get(button.id()));
        });
        b->on(PointerAction::Move, hover(token));
    }
    TutorialRemotePage observe(const std::string &role) const {
        return GameEntry::observe(shared.content, routeName(destination, branch.name), role);
    }

    std::string initial() const {
        auto state = shared.content.invokeView(target, "open", {}, {});
        if (state.empty() || state.size() > 256) throw std::runtime_error("Invalid remote view state");
        return state;
    }

    std::uint64_t nextToken() {
        if (serial == UINT64_MAX) throw std::runtime_error("Remote view generation exhausted");
        return ++serial;
    }

    std::shared_ptr<ViewList> makeList(std::uint64_t token, bool trackHover) {
        return std::make_shared<ViewList>(*renderer, shared, *buttons, *messages, target,
            [weak = self, token](const std::string &event, int value) {
                if (auto owner = weak.lock()) owner->dispatch({"action", event}, token, value);
            }, trackHover ? hover(token) : Button::Callback{});
    }

    using Interaction = ButtonManager::Replacement::Interaction;

    void replacePanel(const std::string &role, bool restore, Interaction interaction, const Render &render) {
        const auto tag = observe(role);
        ButtonManager::Replacement replacement(*buttons, frame->registrations());
        const auto token = restore ? 0 : nextToken();
        auto next = restore ? rootFrame : makeList(token, !files);
        if (restore) replacement.attach(next->registrations());
        render(*next);
        frame = std::move(next);
        generation = token;
        observation = tag;
        replacement.commit(interaction);
    }

    void presentFiles(RemoteFileRows next, int offset, const std::function<void()> &publish = {}) {
        auto state = initial();
        replacePanel("list", false, Interaction::Retain, [&](ViewList &list) {
            next.compose(list, shared, state, offset, now);
            if (publish) publish();
        });
        files = std::move(next);
        page = std::move(state);
    }

    void refreshFiles(const FileBank &bank, const std::function<void()> &publish = {}) {
        presentFiles(RemoteFileRows(*files, bank), frame->offset(), publish);
    }

    void dispatchFile(const ViewCommand &command, int value, bool guest) {
        if (!command.argument.empty()) throw std::runtime_error("Unexpected File Server argument");
        if (command.name == "close" && files->canClose()) {
            returning = true;
            return;
        }
        if (failed) return;
        const auto &bank = files->read(*session->state());
        if (command.name == "scroll" && !guest)
            return presentFiles(RemoteFileRows(*files, bank), value);
        if (command.name != "target") throw std::runtime_error("Invalid File Server action");

        const bool changed = bank != files->bank();
        auto pending = session->prepareRemoteFileTarget(files->selection(*frame, value, changed),
                                                        guest ? std::optional(lan->owner) : std::nullopt);
        const auto publish = [&] { session->commitFileTarget(pending); };
        if (pending.outcome() == FileTargetOutcome::FirewallDenied)
            frame->showFeedback("denied", now);
        else if (changed)
            return refreshFiles(bank, publish);
        else if (const auto *after = pending.bankAfter())
            return refreshFiles(*after, publish);
        else
            frame->draw();
        publish();
    }

    ViewList &show(Panel panel, const Render &render) override {
        const bool restore = panel == Panel::List;
        if (restore && frame == rootFrame) throw std::logic_error("Invalid form transition");
        replacePanel(restore ? "list" : "form", restore, Interaction::Reset, render);
        return *frame;
    }

    void browse(const std::string &category) {
        auto next = rows->browse(category);
        auto state = initial();
        const bool restore = next->selector();
        replacePanel(restore ? "selector" : "list", restore, Interaction::Retain, [&](ViewList &list) {
            if (!restore) next->compose(list, state, route.back(), now, nullptr);
            list.draw();
        });
        rows = std::move(next);
        page = std::move(state);
    }

    void prepareMenu(const SessionState &world, const SessionAuthentication *login,
                     const std::function<void()> &publish = {}) {
        const bool admin = std::get<RemoteMenu>(destination) == RemoteMenu::Administration;
        const bool operatorMenu = hasOperatorMenu(*menuSite);
        const auto count = !admin && *menuSite == RemoteComputerKind::Uplink ? world.campaignVersionReportEntries() : 0;
        auto state = initial();
        const auto tag = observe("form");
        const auto token = nextToken();
        ButtonManager::Replacement replacement(*buttons, frame ? frame->registrations() : std::vector<std::shared_ptr<Button>>{});
        auto next = makeList(token, true);
        std::map<RemoteOperation, bool> allowed;
        ViewList::Model model{0, false, false, {}, {}};
        model.layout = ViewList::Layout::Form;
        model.extra = {remoteSiteName(*menuSite), admin,
                       remoteTitleArgument(*menuSite, world, route.back()), std::int64_t(count)};
        model.bindings.push_back({"permitted", {ScriptKind::String}, ScriptKind::Boolean, [&](auto args) {
            const auto op = remoteOperation(std::get<std::string>(args[0]));
            if (!principal || !op || (*op == RemoteOperation::ReadCampaignVersions && !count)) return false;
            if (lan && *op != RemoteOperation::ListFiles && *op != RemoteOperation::ReadLogs &&
                *op != RemoteOperation::OpenConsole)
                return false;
            if (operatorMenu && !admin && (*op == RemoteOperation::ReadLogs || *op == RemoteOperation::OpenConsole))
                return false;
            auto [item, fresh] = allowed.try_emplace(*op);
            if (fresh) item->second = login ? session->permitsRemote(*login, *op) : session->permitsRemote(*op);
            return item->second;
        }});
        next->compose(state, route.back(), model, now);
        next->draw();
        if (publish) publish();
        page = std::move(state);
        frame = std::move(next);
        permissions = std::move(allowed);
        reports = count;
        generation = token;
        observation = tag;
        selection.reset();
        replacement.commit();
    }

    void prepare(std::string nextPage, const ViewCommand *command = nullptr) {
        const auto *operation = std::get_if<RemoteOperation>(&destination);
        if (!operation || !scope() || !session->permitsRemote(*operation))
            throw std::logic_error("Remote access is stale");
        if (rows && command && command->name == "browse") return browse(command->argument);
        if (rows || snapshot) {
            if (!frame) {
                if (snapshot || branch.open) observation = observe("form");
                else observation = observe(rows->selector() ? "selector" : "list");
                frame = makeList(0, snapshot || rows->tracksHover());
                if (rows) rootFrame = frame;
            }
            if (snapshot) frame->compose(nextPage, route.back(), snapshot->model(shared, target, *frame), now);
            else rows->compose(*frame, nextPage, route.back(), now, command);
            page = std::move(nextPage);
            return;
        }

        const auto token = nextToken();
        auto removed = frame ? frame->registrations() : std::vector<std::shared_ptr<Button>>{};
        ButtonManager::Replacement replacement(*buttons, removed);
        auto next = std::make_shared<ViewList>(*renderer, shared, *buttons, *messages, target, now,
            [this, token](const std::shared_ptr<Button> &button, std::string event) {
                action(button, token, [weak = self, token, event = std::move(event)](Button &) {
                    if (auto owner = weak.lock()) owner->dispatch({"action", event}, token);
                });
            });
        using enum ScriptKind;
        const std::array<ScriptValue, 2> context{nextPage, route.back()};
        auto role = next->composeCanvas(context, now, ScriptHostFunction{"allowed", {String, String}, Boolean,
            [this, queried = false](std::span<const ScriptValue> args) mutable {
                if (std::exchange(queried, true)) throw std::runtime_error("Only one command query is allowed per view");
                return remoteCommandAllowed(*session, std::get<std::string>(args[0]), std::get<std::string>(args[1]));
            }});
        const auto tag = observe(role);
        next->draw();
        frame = std::move(next);
        page = std::move(nextPage);
        observation = tag;
        request.reset();
        generation = token;
        replacement.commit(ButtonManager::Replacement::Interaction::Retain);
    }

    void prepareForm(std::string state, const State *previous = nullptr) {
        if (!scope() || !session->permitsRemote(RemoteOperation::ReadRecords))
            throw std::logic_error("Editable form access is stale");
        const auto token = nextToken();
        auto data = std::make_unique<RemoteRecordForm>(*renderer, shared, *buttons, *messages, *session,
                                                       formCollection, branch.recordScanClock,
                                                       previous ? previous->recordForm.get() : nullptr);
        ViewForm::Model model{std::string(routeName(destination, branch.name)), route.back(), {}, {}, now};
        model.collection = formCollection;
        model.initialPage = state;
        ViewList::Model layout{0, false, false, {}, {}};
        layout.layout = ViewList::Layout::Form;
        data->configure(state, model, layout);

        std::optional<std::string> focus;
        if (previous) {
            const auto &old = *previous->form;
            if (old.input()) focus = old.input()->focusedRole();
            for (auto &editor : model.editors) {
                if (std::ranges::find(old.model().editors, editor.role, &ViewForm::Editor::role) ==
                    old.model().editors.end()) continue;
                const auto &field = old.field(editor.role);
                if (editor.retainOnReload && !editor.password) editor.initial = field->caption;
            }
        }

        ButtonManager::Replacement replacement(*buttons, form ? form->registrations()
                                                               : std::vector<std::shared_ptr<Button>>{});
        auto next = std::make_shared<ViewForm>(*renderer, shared, shared.content, *buttons, *messages,
            std::move(model), [weak = self, token](const ViewForm::Event &event) {
                if (auto owner = weak.lock()) owner->dispatch(event.input, token, 0, event.repeated);
            }, std::vector<ScriptHostFunction>{}, std::move(layout));
        data->prepare(*next, state, form.get());
        next->draw();
        auto nextFocus = focus && next->input() ? next->input()->fieldForRole(*focus) : nullptr;
        const bool transitioned = bool(form);
        observation = next->observation();
        form = std::move(next);
        recordForm = std::move(data);
        reloadFocus = std::move(nextFocus);
        page = std::move(state);
        generation = token;
        revealTasks = transitioned;
        replacement.commit(previous ? Interaction::Retain : Interaction::Reset);
    }

    void dispatchSnapshot(const ViewCommand &command) {
        if (command.name == "browse") {
            auto candidate = snapshot->browse(*session, command.argument);
            replacePanel("form", false, Interaction::Reset, [&](ViewList &list) {
                list.compose(page, route.back(), candidate.model(shared, target, list), now);
                list.draw();
            });
            snapshot.emplace(std::move(candidate));
        } else if (command.name == "commit" && command.argument.empty()) {
            snapshot->commitRecord(*session, shared.content, *frame, now);
        } else {
            throw std::runtime_error("Unknown data view command");
        }
    }

    bool dispatch(const Engine::Input &input, std::uint64_t token, int value = 0, bool repeated = false) {
        if (token != generation || !interactive()) return false;
        const bool refresh = rows && input.kind == "action" && input.key == "refresh";
        // A successful form transition replaces the callback's owning view.
        const auto activeForm = form;
        try {
            const auto event = GameEntry::handle(shared.content, routeName(destination, branch.name), input, repeated);
            if (event.empty()) return false;
            std::vector<ScriptValue> args{page, event};
            if (logs) {
                if (failed) return false;
                const bool guest = retained();
                logs->arguments(args, value, !guest, guest);
                const auto [next, command] = handleView(shared.content, target, args);
                if (!next.empty() && next != page) throw std::runtime_error("Unexpected Logs transition");
                if (command) {
                    if (logs->close(*command, guest)) returning = true;
                    else logs->apply(*frame, page, now, value, *command, guest ? std::optional(lan->owner) : std::nullopt);
                }
                return !next.empty();
            }
            if (files) {
                const bool guest = retained();
                args.insert(args.end(), {files->canClose(), std::int64_t(value), std::int64_t(files->count()), !guest});
                const auto [next, command] = handleView(shared.content, target, args);
                if (!next.empty() && next != page) throw std::runtime_error("Unexpected File Server transition");
                if (command) dispatchFile(*command, value, guest);
                return !next.empty();
            }
            args.emplace_back(bool(session->state()->speed));
            if (rows) {
                if (!branch.open) args.emplace_back(std::int64_t(value));
                rows->arguments(args);
            }
            if (snapshot) snapshot->arguments(args);
            const auto transition = rows ? rows->stateTransitionCommand() : std::string_view{};
            auto [next, command] = handleView(shared.content, target, args, {}, transition);
            if (recordForm) {
                if (next == "closed") returning = true;
                else if (command) {
                    if (page == "search") throw std::runtime_error("Edit command requires a result form");
                    recordForm->apply(*activeForm, *command, now, [this, token] {
                        return token == generation && current();
                    });
                } else if (!next.empty() && next != page) {
                    prepareForm(std::move(next));
                    return true;
                }
                return !next.empty() || command.has_value();
            }
            if (command) {
                request.reset();
                if (parent && command->name == "close" && command->argument.empty()) {
                    returning = true;
                } else if (std::holds_alternative<RemoteMenu>(destination)) {
                    const auto op = remoteOperation(command->argument);
                    if (command->name != "select" || !op || !enabled(*op))
                        throw std::runtime_error("Unavailable menu operation");
                    selection = op;
                } else if (failed || (error && command->name == "purchase")) {
                    return false;
                } else if (rows) {
                    prepare(std::move(next), &*command);
                } else if (snapshot) {
                    dispatchSnapshot(*command);
                } else {
                    request.emplace(prepareRemoteCommand(*session, command->name, std::move(command->argument)));
                    requestFrame = token;
                }
            } else if (failed || next.empty()) {
                return false;
            } else if (next != page || refresh) {
                if (std::holds_alternative<RemoteMenu>(destination) || snapshot || branch.open)
                    throw std::runtime_error("Unexpected form transition");
                prepare(std::move(next));
            }
        } catch (const std::exception &why) {
            if (recordForm) error = "Editable record form action failed";
            else failure(why);
            if (refresh) return false;
        }
        return true;
    }
};
struct RemoteView::Console {
    GameSession &session;
    std::optional<SessionConsoleChange> entry;
    ConsolePage page;

    Console(SDL_Renderer &renderer, const ViewSource &source, ButtonManager &buttons, MessageBox &messages,
            GameSession &game, std::uint32_t now, ViewRoute route, const RetainedLanMenuChoice *choice)
        : session(game), entry(game.prepareConsoleEntry(choice)),
          page(renderer, source, buttons, messages, game, now, std::move(route), choice) {
        page.draw();
    }
};

std::string_view RemoteView::routeName(RemoteRoute destination, std::string_view branch) {
    return branch.empty() ? remoteOperationName(std::get<RemoteOperation>(destination)) : branch;
}
ViewRoute RemoteView::lookup(const ContentSet &content, RemoteRoute destination, std::string_view branch) {
    return GameEntry::lookup(content, routeName(destination, branch));
}

RemoteView::RemoteView(SDL_Renderer &renderer, ViewSource shared, ButtonManager &buttons, MessageBox &messages,
                       GameSession &session, std::uint32_t now, RemoteRoute destination, ViewRoute route,
                       const RemoteView *previous, std::optional<RemoteActions> checkout, RemoteBranch branch,
                       const SessionAuthentication *login, const RetainedLanMenuChoice *choice) {
    if (destination == RemoteRoute{RemoteOperation::OpenConsole}) {
        if (previous || login || branch.open)
            throw std::logic_error("Console must open from its current remote menu");
        _console = std::make_unique<Console>(renderer, shared, buttons, messages, session, now, std::move(route), choice);
        return;
    }
    _state = std::make_shared<State>(renderer, shared, buttons, messages, session, now, destination, std::move(route),
                                    previous ? previous->_state.get() : nullptr, std::move(checkout), std::move(branch), login, choice);
    _state->self = _state;
    if (_state->logs) {
        const auto offset = previous ? std::optional(previous->_state->frame->offset()) : std::nullopt;
        _state->page = _state->initial();
        _state->observation = _state->observe("list");
        _state->frame = _state->makeList(0, true);
        _state->logs->compose(*_state->frame, _state->page, now, offset);
        return;
    }
    if (_state->files) {
        const auto prior = previous ? previous->_state->frame : nullptr;
        const auto offset = prior ? prior->offset() : 0;
        _state->page = _state->initial();
        _state->observation = _state->observe("list");
        _state->frame = _state->makeList(0, false);
        _state->files->compose(*_state->frame, shared, _state->page, offset, now);
        if (prior && (_state->frame->offset() != offset || _state->frame->capacity() != prior->capacity()))
            throw std::runtime_error("File Server reload changed the visible window");
        return;
    }
    if (!_state->formCollection.empty()) {
        _state->prepareForm(previous ? previous->_state->page : _state->initial(),
                            previous ? previous->_state.get() : nullptr);
        return;
    }
    if (std::holds_alternative<RemoteMenu>(destination)) {
        _state->prepareMenu(*session.state(), login);
        return;
    }
    ButtonManager::Replacement replacement(buttons, {});
    _state->prepare(_state->initial());
    if (_state->rows || _state->snapshot) _state->frame->draw();
    replacement.commit(ButtonManager::Replacement::Interaction::Retain);
}
RemoteView::~RemoteView() = default;
void RemoteView::commitEntry() {
    if (_console) {
        if (_console->entry) {
            _console->session.commitConsole(*_console->entry);
            _console->entry.reset();
        }
        return;
    }
    if (_state->snapshot) _state->snapshot->commitEntry(*_state->session, _state->shared.content);
}
bool RemoteView::reloadInPlace(const ContentSet &content, const ViewRoute &route, std::uint32_t now) {
    if (!_console) return false;
    _console->page.reload(content, route, now);
    return true;
}
void RemoteView::publishWorld(const SessionState &preview, const std::function<void()> &publish) {
    if (_console) return publish();
    auto &s = *_state;
    if (s.files) {
        if (s.current() && s.retained()) return publish();
        if (!s.current() || s.failed || !preview.connected || preview.route != s.route)
            throw std::logic_error("World update has a stale file-server page");
        const auto &bank = s.files->read(preview);
        if (bank != s.files->bank()) return s.refreshFiles(bank, publish);
        return publish();
    }
    if (s.logs) {
        if (!s.current() || s.failed || !preview.connected || preview.route != s.route)
            throw std::logic_error("World publication has stale Logs");
        return s.logs->publishWorld(*s.frame, s.page, s.now, preview, publish);
    }
    if (s.menuSite == RemoteComputerKind::Uplink && s.destination == RemoteRoute{RemoteMenu::Main} &&
        s.reports != preview.campaignVersionReportEntries()) {
        if (!s.current()) throw std::logic_error("Cannot refresh a stale menu");
        return s.prepareMenu(preview, nullptr, publish);
    }
    auto *world = s.world();
    if (!world) return publish();
    if (!s.current() || s.failed) throw std::logic_error("Cannot publish through a stale view");
    world->publishWorld(*s.frame, s.page, s.route.back(), s.now, preview, publish);
}
void RemoteView::publishFileBank(std::string_view address, const FileBank &preview,
                                 const std::function<void()> &publish) {
    if (!_state || !_state->files || !_state->current())
        throw std::logic_error("File update has a stale file-server page");
    auto &s = *_state;
    if (s.retained()) return publish();
    if (s.failed) throw std::logic_error("File update has a stale file-server page");
    if (address == s.files->address() && preview != s.files->bank()) return s.refreshFiles(preview, publish);
    publish();
}
const RemoteBranch &RemoteView::branch() const {
    static const RemoteBranch noBranch;
    return _state ? _state->branch : noBranch;
}
std::optional<RemoteTransition> RemoteView::takeTransition() {
    if (!_state) return {};
    auto &s = *_state;
    if (!s.rows) return {};
    auto next = s.rows->takeTransition();
    if (s.failed || !s.interactive()) return {};
    return next;
}
void RemoteView::start() noexcept {
    if (_console) return _console->page.start();
    if (_state->files || _state->logs || std::holds_alternative<RemoteMenu>(_state->destination))
        _state->access = _state->session->remoteAccessEpoch();
    _state->started = true;
}
bool RemoteView::editableForm() const { return _state && _state->form; }
bool RemoteView::fileView() const { return _state && _state->files.has_value(); }
bool RemoteView::logView() const { return _state && _state->logs.has_value(); }
void RemoteView::restoreFocus() {
    if (_state && _state->reloadFocus) _state->buttons->highlight(std::exchange(_state->reloadFocus, {}));
}
bool RemoteView::takeTaskRevealRequest() { return _state && std::exchange(_state->revealTasks, false); }

bool RemoteView::event(const SDL_Event &event, std::uint32_t now) {
    if (_console) return _console->page.event(event, now);
    auto &s = *_state;
    s.now = now;
    if (!s.interactive()) return false;
    if (auto form = s.form; form && form->input() && form->input()->event(event)) return true;
    if (event.type == SDL_EVENT_KEY_DOWN && event.key.windowID == SDL_GetWindowID(SDL_GetRenderWindow(s.renderer)))
        return s.dispatch({"key", SDL_GetKeyName(event.key.key)}, s.generation, 0, event.key.repeat);
    if (s.files && s.retained()) return false;
    if (s.world() && (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN || event.type == SDL_EVENT_MOUSE_BUTTON_UP) &&
        event.button.button == SDL_BUTTON_LEFT)
        s.world()->pointer(event.type == SDL_EVENT_MOUSE_BUTTON_DOWN);
    if (auto frame = s.frame) frame->event(event);
    return false;
}
void RemoteView::update(std::uint32_t now) {
    if (_console) return _console->page.update(now);
    auto &s = *_state;
    s.now = now;
    if (!s.started || !s.current() || s.failed || (s.rows && s.rows->suspended())) return;
    if (s.recordForm) {
        if (s.returning) return;
        try {
            s.form->update(now);
            const auto token = s.generation;
            s.recordForm->update(*s.form, now, [&s, token] { return token == s.generation && s.current(); });
        } catch (const std::exception &) {
            s.error = "Editable record form update failed";
        }
        return;
    }
    try {
        if (s.files) {
            if (s.retained()) return;
            const auto &bank = s.files->read(*s.session->state());
            if (bank != s.files->bank()) s.refreshFiles(bank);
            s.frame->update(now);
            return;
        }
        if (s.logs) s.logs->refresh(*s.frame, s.page, now, s.retained());
        if (s.frame->queued() && !s.frame->animating()) return s.prepare(s.page);
        s.frame->update(now);
        if (!s.rows) return;
        switch (s.rows->update()) {
        case RemoteRows::Update::None:
            break;
        case RemoteRows::Update::Refresh:
            if (!s.messages->visible() && !s.dispatch({"action", "refresh"}, s.generation))
                s.rows->rejectRefresh(*s.frame);
            break;
        case RemoteRows::Update::Redraw:
            s.prepare(s.page);
            break;
        }
    } catch (const std::exception &why) {
        if (s.rows) s.rows->rejectUpdate();
        s.failure(why);
        if (s.frame->queued()) s.failed = true;
    }
}
void RemoteView::draw() {
    if (_console) return _console->page.draw();
    if (!_state->current()) return;
    if (_state->form) _state->form->draw();
    else _state->frame->draw();
}
bool RemoteView::animating() const {
    if (_console) return _console->page.animating();
    if (_state->form)
        return !_state->returning && _state->current() && (_state->form->animating() || _state->recordForm->scanning());
    if (_state->rows && _state->rows->suspended()) return false;
    return !_state->failed && _state->current() && (_state->frame->animating() || _state->frame->queued());
}
std::optional<int> RemoteView::presentationWakeDelay(std::uint32_t now) const {
    return _console ? _console->page.presentationWakeDelay(now) : std::nullopt;
}
bool RemoteView::takeRedrawRequest() {
    return _console && _console->page.takeRedrawRequest();
}
const RemoteRoute &RemoteView::destination() const {
    static const RemoteRoute console = RemoteOperation::OpenConsole;
    return _state ? _state->destination : console;
}
std::optional<RemoteOperation> RemoteView::takeSelection() {
    if (!_state) return {};
    auto selection = std::exchange(_state->selection, {});
    return selection && _state->interactive() ? selection : std::nullopt;
}
std::vector<RemoteOperation> RemoteView::allowedSelections() const {
    std::vector<RemoteOperation> result;
    if (!_state || !_state->interactive()) return result;
    for (const auto &[operation, allowed] : _state->permissions) {
        if (allowed) result.push_back(operation);
    }
    return result;
}
std::optional<RetainedLanMenuChoice> RemoteView::retainedChoice(RemoteOperation operation) const {
    if (!_state) return {};
    const auto &s = *_state;
    if (!s.retained() || !s.interactive() || !s.enabled(operation)) return {};
    return RetainedLanMenuChoice(*s.session, operation, s.lan->owner, s.lan->connection);
}
TutorialRemotePage RemoteView::observation() const {
    return _console ? _console->page.observation() : _state->observation;
}
bool RemoteView::stopsOnError() const { return _state && _state->rows && _state->rows->stopsOnError(); }
std::vector<SoundCommand> RemoteView::takeSoundCommands() {
    return _state ? _state->sounds.take() : std::vector<SoundCommand>{};
}
std::optional<RemoteMenu> RemoteView::parentMenu() const { return _state ? _state->parent : std::nullopt; }
std::optional<RemoteViewExit> RemoteView::takeExit() {
    if (_console) {
        const auto action = _console->page.takeRequest();
        if (!action) return {};
        return *action == ConsoleNavigation::Menu ? RemoteViewExit::Menu : RemoteViewExit::Disconnect;
    }
    if (std::exchange(_state->returning, false) && _state->current()) return RemoteViewExit::Menu;
    return {};
}
std::optional<SessionConsoleChange> RemoteView::takeConsoleDisconnection() {
    return _console ? _console->page.takeDisconnection() : std::nullopt;
}
std::optional<PreparedSessionCommand> RemoteView::takeCommand() {
    if (!_state) return {};
    if (!_state->interactive() || _state->requestFrame != _state->generation) {
        _state->request.reset();
        return {};
    }
    auto request = std::move(_state->request);
    _state->request.reset();
    return request;
}
std::optional<std::string> RemoteView::takeError() {
    return _console ? _console->page.takeError() : std::exchange(_state->error, {});
}
std::vector<std::shared_ptr<Button>> RemoteView::registrations() const {
    if (_console) return _console->page.registrations();
    if (_state->form) return _state->form->registrations();
    return _state->frame ? _state->frame->registrations() : std::vector<std::shared_ptr<Button>>{};
}
} // namespace HackerElite
