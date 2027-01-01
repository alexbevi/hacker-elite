// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/local_form_pane.h"
#include "app/mail_draft_editor.h"
#include "app/notification_document.h"
#include "game/game_session.h"
#include "game/player_financial.h"
#include "app/view_audio.h"
#include "app/view_form.h"
#include "app/view_poll_policy.h"
#include <algorithm>
#include <array>
#include <charconv>
#include <utility>

namespace HackerElite {
namespace {
std::string_view selectUpdatePhase(const ContentSet &content, std::string_view kind, std::string_view operation,
                                   std::string_view snapshot) {
    static constexpr std::array<std::string_view, 5> phases{
        "before-layout", "after-layout", "after-layout-running", "after-remote", "",
    };
    const auto policy = content.activateView("hacker-elite:desktop-local-form-refresh");
    const std::array<ScriptValue, 3> args{std::string(kind), std::string(operation), std::string(snapshot)};
    const auto result = policy->invoke("phase", args);
    const auto phase = std::ranges::find(phases, ViewArguments::string(result));
    if (phase == phases.end()) throw std::runtime_error("Invalid local form refresh phase");
    return *phase;
}

std::span<const GatewayPoint> slots(const GatewayDefinition &definition, std::string_view kind) {
    if (kind == "cpu") return definition.cpus;
    if (kind == "memory") return definition.memory;
    if (kind == "security") return definition.security;
    if (kind == "modem") return {&definition.modem, 1};
    if (kind == "power") return {&definition.power, 1};
    throw std::runtime_error("Unknown gateway slot type");
}

std::vector<FinancialAccountReference> selectFinanceRows(
    const ContentSet &content, std::span<const FinancialAccountReference> accounts) {
    using enum ScriptKind;
    using Args = std::span<const ScriptValue>;
    std::vector<bool> emitted(accounts.size());
    std::vector<FinancialAccountReference> rows;
    rows.reserve(accounts.size());
    const auto index = [&](const ScriptValue &value) {
        return ViewArguments::number(value, 1, int(accounts.size())) - 1;
    };
    const auto rule = content.activateView("hacker-elite:finance-account-order", {
        {"bank", {Integer}, String, [&](Args args) { return accounts[index(args[0])].bank; }},
        {"account_number", {Integer}, Integer, [&](Args args) -> ScriptValue {
            return std::int64_t(accounts[index(args[0])].number);
        }},
        {"row", {Integer}, Nil, [&](Args args) -> ScriptValue {
            const auto position = index(args[0]);
            if (emitted[position]) throw std::runtime_error("Duplicate Finance account row");
            rows.push_back(accounts[position]);
            emitted[position] = true;
            return {};
        }},
    }, ScriptLimits{.hostCalls = 8192});
    const std::array<ScriptValue, 1> args{std::int64_t(accounts.size())};
    if (!std::holds_alternative<std::monostate>(rule->invoke("order", args)) || rows.size() != accounts.size())
        throw std::runtime_error("Incomplete Finance account order");
    return rows;
}

} // namespace

struct LocalFormPane::HardwareSnapshot {
    explicit HardwareSnapshot(const Hardware &hardware)
        : definition(hardware.definition), cpus(hardware.gateway.cpus), devices(hardware.gateway.security),
          upgrades(hardware.gateway.upgrades), modem(hardware.gateway.modem), memory(hardware.gateway.memory),
          display(hardware.display) {
        if (definition.bandwidth < 1 || hardware.gateway.definition != definition.name)
            throw std::runtime_error("Hardware requires the selected gateway definition");
    }

    void bind(ViewForm::Model &model, std::vector<ScriptHostFunction> &bindings) const {
        using enum ScriptKind;
        model.numbers = {{"modem", modem}, {"bandwidth", definition.bandwidth}, {"memory", memory},
                         {"cpu_count", cpus.size()}, {"devices_count", devices.size()},
                         {"upgrades_count", upgrades.size()}};
        bindings.push_back({"cpu", {Integer}, Integer, [this](auto args) {
            const auto index = ViewArguments::number(args[0], 1, static_cast<int>(cpus.size()));
            return std::int64_t(cpus[index - 1]);
        }});
        bindings.push_back({"equipment", {String, Integer}, String, [this](auto args) {
            const auto &kind = ViewArguments::string(args[0]);
            if (kind != "devices" && kind != "upgrades") throw std::runtime_error("Unknown equipment list");
            const auto &items = kind == "devices" ? devices : upgrades;
            return items[ViewArguments::number(args[1], 1, static_cast<int>(items.size())) - 1];
        }});
        if (display != Display::Layout) return;
        if (definition.width < 1 || definition.height < 1)
            throw std::runtime_error("Gateway diagram requires positive dimensions");
        model.diagram = [this](const ContentSet &content) {
            const std::array<ScriptValue, 2> args{std::int64_t(definition.imageIndex), definition.artworkStem};
            const auto rule = content.activateView("hacker-elite:gateway-layout-artwork");
            const auto result = rule->invoke("select", args);
            return GatewayDefinition::artworkPath(ViewArguments::string(result));
        };
        model.numbers.insert({{"width", definition.width}, {"height", definition.height},
                              {"cpu_slots", definition.cpus.size()}, {"memory_slots", definition.memory.size()},
                              {"security_slots", definition.security.size()}});
        bindings.push_back({"slot", {String, Integer, String}, Integer, [this](auto args) -> ScriptValue {
            const auto points = slots(definition, ViewArguments::string(args[0]));
            const auto &point = points[ViewArguments::number(args[1], 1, static_cast<int>(points.size())) - 1];
            const auto &axis = ViewArguments::string(args[2]);
            if (axis == "x") return std::int64_t(point.x);
            if (axis == "y") return std::int64_t(point.y);
            throw std::runtime_error("Unknown slot axis");
        }});
    }

    GatewayDefinition definition;
    std::vector<std::uint32_t> cpus;
    std::vector<std::string> devices, upgrades;
    std::uint32_t modem, memory;
    Display display;
};

struct LocalFormPane::AccountTable {
    explicit AccountTable(const GameSession &session) : session(session) {}

    void selectPresentationPolicies(const ContentSet &content) {
        pollPolicy.emplace(content, "hacker-elite:finance-poll", session.state()->speed, delay);
        auto rule = content.activateView("hacker-elite:finance-animation");
        for (std::size_t speed = 0; speed < animation.size(); ++speed) {
            const std::array<ScriptValue, 1> args{std::int64_t(speed)};
            const auto result = rule->invoke("enabled", args);
            const auto *enabled = std::get_if<bool>(&result);
            if (!enabled) throw std::runtime_error("Finance animation policy must return a boolean");
            animation[speed] = *enabled;
        }
    }

    bool animatesAtCurrentSpeed() const {
        return animation.at(session.state()->speed);
    }

    bool pollDue(std::uint32_t now) {
        return delay && pollPolicy->ready(session.state()->speed, now - start, *delay);
    }

    int selectedRow(const SessionState &state) const {
        const auto selected = std::ranges::find(references,
            FinancialAccountReference{state.account.bank, state.account.number});
        return selected == references.end() ? 0 : int(selected - references.begin()) + 1;
    }

    template<class Present>
    void compose(const ContentSet &content, const SessionState &state, bool initial, bool preview,
                 std::uint32_t now, Present present) {
        const bool linked = state.financial && state.financial->playerAccounts;
        auto captured = linked ? *state.financial->playerAccounts :
            std::vector<FinancialAccountReference>{{state.account.bank, state.account.number}};
        auto accounts = captured == sourceReferences ? references : selectFinanceRows(content, captured);
        auto previousBalances = balances;
        if (accounts != references) {
            previousBalances.clear();
            for (std::size_t row = 0; row < accounts.size(); ++row) {
                const auto previous = std::ranges::find(references, accounts[row]);
                const auto index = std::size_t(previous - references.begin());
                if (index >= balances.size()) continue;
                previousBalances.resize(row + 1, -1);
                previousBalances[row] = balances[index];
            }
        }

        ViewList::Model table{int(accounts.size()), false, false, {}, {}};
        table.layout = ViewList::Layout::Form;
        table.grid = true;
        table.preview = preview;
        table.replaceRows = accounts != references;
        const auto selected = std::ranges::find(accounts,
            FinancialAccountReference{state.account.bank, state.account.number});
        if (selected != accounts.end()) table.selectedRow = int(selected - accounts.begin()) + 1;
        table.extra = {std::int64_t(now), std::int64_t(previousBalances.size())};
        std::optional<std::uint32_t> nextDelay;
        using enum ScriptKind;
        table.bindings.push_back({"refresh_after", {Integer}, Nil, [&](auto args) -> ScriptValue {
            if (nextDelay) throw std::runtime_error("Duplicate refresh request");
            nextDelay = ViewArguments::number(args[0], 0, INT32_MAX);
            return {};
        }});

        std::vector<std::int32_t> nextBalances;
        if (!initial) {
            const auto total = linked ? playerBalance(content, state) : state.account.balance;
            for (const auto &account : accounts) {
                if (!linked) {
                    nextBalances.push_back(state.account.balance);
                    continue;
                }
                const auto summary = state.financialAccount(account);
                if (!summary) throw std::runtime_error("Finance account is missing");
                nextBalances.push_back(summary->balance);
            }
            table.number = [&, total](int index, std::string_view field) -> std::int64_t {
                if (!index && field == "total") return total;
                if (index && field == "number") return accounts.at(index - 1).number;
                if (index && field == "balance") return nextBalances.at(index - 1);
                if (index && field == "previous") return previousBalances.at(index - 1);
                throw std::runtime_error("Unknown Finance value");
            };
            table.bindings.push_back({"bank", {Integer}, String, [&](auto args) {
                return accounts[ViewArguments::number(args[0], 1, table.count) - 1].bank;
            }});
        }
        present(table);
        if (preview) return;
        sourceReferences.swap(captured);
        references.swap(accounts);
        balances.swap(nextBalances);
        delay = nextDelay;
        start = now;
    }

    void refresh(ViewForm &view, const SessionState &state, std::uint32_t now, bool preview,
                 const IsCurrent &current) {
        compose(view.content(), state, false, preview, now, [&](auto &table) {
            table.accept = [&] {
                if (!current()) throw std::runtime_error("Finance preparation was cancelled");
            };
            view.refresh(table, now);
        });
    }

    const GameSession &session;
    std::vector<FinancialAccountReference> references;
    std::vector<std::int32_t> balances;

private:
    std::vector<FinancialAccountReference> sourceReferences;
    std::optional<ViewPollPolicy> pollPolicy;
    std::array<bool, 5> animation{};
    std::optional<std::uint32_t> delay;
    std::uint32_t start = 0;
};

struct LocalFormPane::FileTable {
    FileTable(const Files &source, const ContentSet &content)
        : session(source.session), bank(session.state()->gateway.files) {
        using enum ScriptKind;
        using ViewArguments::number;
        const int capacity = int(bank.memory().size());
        std::optional<MemoryViewState> restored;
        bool restoring = false;
        auto rule = content.activateView("hacker-elite:memory-viewport", {
            {"group", {Integer}, Integer, [&](auto args) {
                return groupAt(bank, number(args[0], -1, capacity));
            }},
            {"viewport", {Integer, Integer}, Nil, [&](auto args) -> ScriptValue {
                if (!restoring || restored) throw std::runtime_error("Expected one Memory viewport");
                const int offset = number(args[0], 0, FileBank::maxCapacity);
                const int group = number(args[1], 0, std::max(int(FileBank::maxFiles), source.initial.hoveredGroup));
                if (group && group != source.initial.hoveredGroup && !bank.at(group - 1))
                    throw std::runtime_error("Memory viewport selected an unknown file group");
                restored = MemoryViewState{offset, group};
                return {};
            }},
        });
        const std::array<ScriptValue, 3> args{std::int64_t(source.initial.offset),
                                            std::int64_t(source.initial.hoveredGroup), std::int64_t(capacity)};
        restoring = true;
        if (!std::holds_alternative<std::monostate>(rule->invoke("restore", args)) || !restored)
            throw std::runtime_error("Incomplete Memory viewport");
        hovered = restored->hoveredGroup;
        initialOffset = restored->offset;
    }

    ViewList::Model rows(const FileBank &snapshot, int offset) const {
        using enum ScriptKind;
        using ViewArguments::number;
        const auto capacity = int(snapshot.memory().size());
        ViewList::Model model{capacity, false, false, {}, {}};
        model.layout = ViewList::Layout::Strips;
        model.extra = {std::int64_t(offset)};
        model.selectedRow = hovered;
        model.bindings.push_back({"group", {Integer}, Integer, [&snapshot, capacity](auto args) -> ScriptValue {
            return groupAt(snapshot, number(args[0], -1, capacity));
        }});
        const auto file = [&snapshot](const ScriptValue &group) -> const FileData & {
            const auto *entry = snapshot.at(number(group, 1, FileBank::maxFiles) - 1);
            if (!entry) throw std::runtime_error("Missing file group");
            return entry->data;
        };
        model.bindings.push_back({"file_type", {Integer}, Integer, [file](auto args) {
            return std::int64_t(file(args[0]).type);
        }});
        model.bindings.push_back({"file_title", {Integer}, String, [file](auto args) {
            return file(args[0]).title;
        }});
        model.decimal = [&snapshot](int index, std::string_view field) {
            const auto *entry = snapshot.atMemory(index - 1);
            if (!entry || field != "version") throw std::runtime_error("Missing file version");
            return double(entry->data.version);
        };
        return model;
    }

    static std::int64_t groupAt(const FileBank &bank, int slot) {
        const auto &memory = bank.memory();
        return slot < 0 || slot >= int(memory.size()) ? 0 : memory[slot] + 1;
    }

    GameSession &session;
    FileBank bank;
    int hovered;
    int initialOffset;
};

struct LocalFormPane::ConnectionScan {
    ConnectionScan(GameSession &session, const ContentSet &content) : session(session) {
        selectRefreshPolicy(content);
    }

    bool acceptsDevices() const { return available && systems.size() <= capacity; }

    void update(ViewForm &view, const CatalogLoginData &shared, std::uint32_t now, std::optional<PlaySound> &cue) {
        const auto &state = *session.state();
        const auto endpoint = state.connected && !state.route.empty() ? std::string_view(state.route.back()) : std::string_view{};
        const auto *security = endpoint.empty() ? nullptr : session.securityComputer();
        const auto *binding = endpoint.empty() ? nullptr : session.security();
        const int nextMonitor = binding ? binding->progress.monitor : 0;
        const int nextFlagged = binding ? binding->progress.flagged : -1;
        const bool initial = phase.empty();
        const bool changed = initial || target != endpoint || acceptsDevices() != (security && security->systems.size() <= capacity);
        const bool due = delay && now - started >= delay;
        const bool indicatorChanged = monitor != nextMonitor || flagged != nextFlagged;
        const auto refresh = refreshPolicy[4 * changed + 2 * due + indicatorChanged];
        if (refresh == Refresh::Hold) return;
        monitor = nextMonitor;
        flagged = nextFlagged;
        if (refresh == Refresh::Restart || refresh == Refresh::Advance) {
            started = now;
            deadlineRetained = false;
            phase = refresh == Refresh::Restart ? view.page() : next;
            target = endpoint;
            available = security != nullptr;
            systems.clear();
            if (security) systems = security->systems;
            const auto *computer = state.computerAt(endpoint);
            const auto *host = state.findHost(endpoint);
            name = target;
            if (computer && !computer->name.empty()) name = computer->name;
            else if (host) name = formatSessionText(*shared.content, shared.locale, host->name);
        }
        const auto deadline = delay;
        compose(view, initial, cue);
        if (deadlineRetained) delay = deadline;
    }

    void reload(ViewForm &view, const ViewForm &previous, std::optional<PlaySound> &cue) {
        selectRefreshPolicy(view.content());
        if (phase == previous.page()) phase = view.page();
        const auto deadline = delay;
        capacity = 0;
        compose(view, true, cue);
        if (deadline && !delay)
            throw std::runtime_error("Replacement Connection Analysis has no transition for the active scan");
        delay = deadline;
        deadlineRetained = true;
    }

    void compose(ViewForm &view, bool initial, std::optional<PlaySound> &cue) {
        using enum ScriptKind;
        using namespace ViewArguments;
        std::vector<ScriptHostFunction> hosts;
        if (initial) {
            hosts.push_back(ViewAudio::cue("close_sound", cue));
            hosts.push_back({"capacity", {Integer}, Nil, [this](auto args) -> ScriptValue {
                if (capacity) throw std::runtime_error("Duplicate diagram capacity");
                capacity = number(args[0], 1, 64);
                return {};
            }});
        }
        delay = 0;
        hosts.push_back({"after", {Integer, String}, Nil, [this](auto args) -> ScriptValue {
            if (delay) throw std::runtime_error("Duplicate diagram timer");
            delay = number(args[0], 1, 3600000);
            next = string(args[1]);
            if (next.empty() || next.size() > 256) throw std::runtime_error("Invalid diagram phase");
            return {};
        }});
        const auto device = [&](auto args) -> const SecuritySystemState & {
            return systems.at(number(args[0], 1, int(systems.size())) - 1);
        };
        hosts.push_back({"device_type", {Integer}, Integer, [&](auto a) { return std::int64_t(device(a).type); }});
        hosts.push_back({"enabled", {Integer}, Boolean, [&](auto a) { return device(a).enabled; }});
        hosts.push_back({"bypassed", {Integer}, Boolean, [&](auto a) { return device(a).bypassed; }});
        const std::array<ScriptValue, 9> args{phase, initial, std::int64_t(started), !target.empty(), name, available,
            std::int64_t(systems.size()), std::int64_t(monitor), std::int64_t(flagged)};
        view.composeDiagram(args, initial, std::move(hosts));
        if (!capacity) throw std::runtime_error("Expected a diagram with device capacity");
    }

    enum class Refresh { Hold, Restart, Advance, Redraw };

    void selectRefreshPolicy(const ContentSet &content) {
        auto rule = content.activateView("hacker-elite:connection-analysis-refresh");
        for (std::size_t index = 0; index < refreshPolicy.size(); ++index) {
            const bool changed = (index & 4) != 0;
            const bool due = (index & 2) != 0;
            const bool indicatorChanged = (index & 1) != 0;
            const std::array<ScriptValue, 3> args{changed, due, indicatorChanged};
            const auto result = rule->invoke("select", args);
            const auto *selection = std::get_if<std::string>(&result);
            using enum Refresh;
            if (selection && changed && *selection == "restart") refreshPolicy[index] = Restart;
            else if (selection && !changed && due && *selection == "advance") refreshPolicy[index] = Advance;
            else if (selection && !changed && indicatorChanged && *selection == "redraw") refreshPolicy[index] = Redraw;
            else if (selection && !changed && *selection == "hold") refreshPolicy[index] = Hold;
            else throw std::runtime_error("Invalid Connection Analysis refresh selection");
        }
    }

    GameSession &session;
    std::array<Refresh, 8> refreshPolicy{};
    std::vector<SecuritySystemState> systems;
    std::string target, name, phase, next;
    std::uint32_t started = 0, delay = 0;
    int monitor = 0, flagged = -1;
    std::size_t capacity = 0;
    bool available = false, deadlineRetained = false;
};

LocalFormPane::LocalFormPane(SDL_Renderer &renderer, const CatalogLoginData &shared, const ContentSet &content,
                               ButtonManager &buttons, MessageBox &messages, Source source, IsCurrent current,
                               std::uint32_t now, std::string_view operation,
                               std::shared_ptr<const ContentSet> retainedContent)
    : _renderer(renderer), _shared(shared), _buttons(buttons), _messages(messages),
      _operation(operation), _retainedContent(std::move(retainedContent)),
      _current(std::move(current)), _now(now) {
    if (!_current || !_current()) throw std::runtime_error("Local form requires a live booted session");
    if (const auto *draft = std::get_if<Draft>(&source)) {
        auto [view, editor] = composeDraft(content, *draft, now);
        _view = std::move(view);
        _editor = std::move(editor);
        _updatePhase = selectUpdatePhase(content, kind(), _operation, snapshot());
        return;
    }
    const auto *notification = std::get_if<Notification>(&source);
    if (const auto *hardware = std::get_if<Hardware>(&source))
        _hardware = std::make_unique<const HardwareSnapshot>(*hardware);
    else if (const auto *accounts = std::get_if<Accounts>(&source))
        _accounts = std::make_unique<AccountTable>(accounts->session);
    else if (const auto *files = std::get_if<Files>(&source))
        _files = std::make_unique<FileTable>(*files, content);
    else if (const auto *connection = std::get_if<Connection>(&source))
        _connection = std::make_unique<ConnectionScan>(connection->session, content);
    else if (notification)
        _document = std::make_unique<NotificationDocument>(_shared, notification->session, notification->entry);
    else
        _registeredForm = std::get<RegisteredForm>(std::move(source));
    _view = compose(content, ratings(), _closeSound, now, _accounts.get(), _files.get(), _connection.get(), _document.get(),
                    notification ? notification->candidate : nullptr);
    if (_accounts) _accounts->selectPresentationPolicies(content);
    _updatePhase = selectUpdatePhase(content, kind(), _operation, snapshot());
    if (!_current()) throw std::runtime_error("Local form cancelled during preparation");
}

LocalFormPane::~LocalFormPane() { cancel(); }

std::string_view LocalFormPane::snapshot() const {
    if (!_view) return {};
    return _view->model().snapshot;
}

std::optional<HudStatusRatings> LocalFormPane::ratings() const {
    if (isStatus()) return _registeredForm->status->ratings;
    return {};
}

std::unique_ptr<ViewForm> LocalFormPane::compose(const ContentSet &content, std::optional<HudStatusRatings> ratings,
                                                  std::optional<PlaySound> &cue, std::uint32_t now,
                                                  AccountTable *accounts, const FileTable *files,
                                                  ConnectionScan *connection, NotificationDocument *document,
                                                  const SessionState *notificationCandidate) {
    using enum ScriptKind;
    ViewForm::Model model{_operation, "", {}, {}, now};
    std::vector<ScriptHostFunction> bindings;
    model.desktopForm = document == nullptr;
    model.localNavigation = !isInspection() && !accounts && !files && !connection && !document;
    model.requireControls = !_hardware || _hardware->display == Display::Pane;
    if (isInspection() || accounts || files) bindings.push_back(ViewAudio::cue("close_sound", cue));
    if (_hardware) {
        model.snapshot = _hardware->display == Display::Layout ? layoutSnapshot : hardwareSnapshot;
        _hardware->bind(model, bindings);
    } else if (isStatus()) {
        model.snapshot = statusSnapshot;
        const auto &snapshot = ratings.value();
        model.numbers = {{"uplink", snapshot.uplinkRating}, {"neuromancer", snapshot.neuromancerRating}};
        bindings.push_back({"completed", {Integer}, Boolean, [this](auto args) {
            const auto id = std::get<std::int64_t>(args[0]);
            if (id < 0 || id > UINT32_MAX) throw std::runtime_error("Invalid objective ID");
            return std::ranges::binary_search(_registeredForm->status->completedObjectives, static_cast<std::uint32_t>(id));
        }});
    }
    const auto make = [&](std::optional<ViewList::Model> initial, std::vector<ScriptHostFunction> open = {}) {
        return std::make_unique<ViewForm>(_renderer, _shared, content, _buttons, _messages, std::move(model),
            [this](const ViewForm::Event &event) { activate(event); }, std::move(bindings), std::move(initial), std::move(open));
    };
    if (document) {
        model.surface = ViewForm::Surface::Document;
        auto next = make({}, document->openBindings());
        document->compose(*next, now, cue, notificationCandidate, _view ? _document.get() : nullptr);
        document->selectPollPolicy(next->content(), now);
        next->draw();
        return next;
    }
    if (connection) {
        model.snapshot = connectionSnapshot;
        model.surface = ViewForm::Surface::Diagram;
        auto next = make({});
        if (_view) connection->reload(*next, *_view, cue);
        else connection->update(*next, _shared, now, cue);
        next->drawDiagram(now);
        return next;
    }
    if (files) {
        model.snapshot = filesSnapshot;
        return make(files->rows(files->bank, files->initialOffset));
    }
    if (!accounts) return make({});
    model.snapshot = accountsSnapshot;
    std::unique_ptr<ViewForm> next;
    accounts->compose(content, *accounts->session.state(), true, false, now,
        [&](const auto &table) { next = make(table); });
    return next;
}

std::pair<std::unique_ptr<ViewForm>, std::unique_ptr<MailDraftEditor>> LocalFormPane::composeDraft(
    const ContentSet &content, const Draft &draft, std::uint32_t now) {
    ViewForm::Model model{_operation, "", {}, {}, now};
    model.desktopForm = true;
    model.snapshot = draftSnapshot;
    model.surface = ViewForm::Surface::Canvas;
    auto view = std::make_unique<ViewForm>(_renderer, _shared, content, _buttons, _messages, std::move(model),
        [this](const ViewForm::Event &event) { activate(event); });
    auto editor = std::make_unique<MailDraftEditor>(_renderer, _shared, *view, _buttons, _messages, draft.session,
                                                    draft.value, now, _current, draft.reply);
    editor->draw();
    return {std::move(view), std::move(editor)};
}

void LocalFormPane::activate(const ViewForm::Event &event) {
    if (!_view || !_current() || _failed || _request || _messages.visible()) return;
    if (_editor) {
        _editor->activate(event.input.key);
        return;
    }
    if (!registered()) {
        failure(std::runtime_error("Local form registrations changed"));
        return;
    }
    try {
        if (_document) {
            _request = _document->act(*_view, event, _now, _error);
            return;
        }
        const auto row = event.row;
        auto command = [&] {
            if (_files)
                return _view->handle(event, {false, std::int64_t(row), std::int64_t(_view->listOffset())}).command;
            if (_accounts || _connection) {
                const bool current = _accounts && row && _accounts->selectedRow(*_accounts->session.state()) == row;
                return _view->handle(event, {current, std::int64_t(row)}).command;
            }
            return !isInspection() ? _view->navigate(event, _now) : _view->handle(event).command;
        }();
        if (!command) return;
        if (command->name == "close" && command->argument.empty())
            _request = Close{};
        else if (_accounts && row && command->argument.empty() &&
                 (command->name == "select" || command->name == "dial")) {
            using enum FinanceAccountAction::Kind;
            _request = FinanceAccountAction{command->name == "select" ? Select : Dial,
                                            _accounts->references.at(row - 1)};
        } else if (_files) {
            if (command->name == "target") targetFile(row, command->argument);
            else if (!command->argument.empty()) throw std::runtime_error("Unexpected Memory command argument");
            else if (command->name == "scroll") refreshFiles(_files->session.state()->gateway.files, row);
            else if (command->name == "highlight") _files->hovered = _view->highlightRow(row);
            else throw std::runtime_error("Invalid Memory command");
        } else if (_connection) {
            if (!command->argument.empty()) throw std::runtime_error("Unexpected diagram argument");
            if (command->name != "target" || row <= 0 || std::size_t(row) > _connection->systems.size() ||
                !_connection->acceptsDevices())
                throw std::runtime_error("Invalid diagram command");
            _targetRequest = TargetRequest{_connection->target, std::size_t(row - 1), event.bounds};
        } else if (!isInspection() && !_accounts && !_files && command->name == "pack.action")
            _request = PackAction{_view->provider(), std::move(command->argument)};
        else if (_hardware && _hardware->display == Display::Pane &&
                 command->name == "layout" && command->argument.empty())
            _request = ShowGatewayLayout{};
        else
            throw std::runtime_error(isInspection() ? "Invalid inspection command" : "Invalid local form command");
    } catch (const std::exception &why) {
        if (_connection) _error = why.what();
        else failure(why, isInspection() || isFinance() || isMemory() || isNotification());
    }
}

bool LocalFormPane::registered() const {
    return _view && std::ranges::all_of(_view->registrations(), [this](const auto &b) { return _buttons.contains(b); });
}

void LocalFormPane::preflight(HudStatusRatings ratings) {
    if (!isStatus() || !_view || !_current() || _failed) throw std::runtime_error("Status preview is inactive");
    // Roll back even a successful preview. Status retains its entry snapshot until reopened.
    ButtonManager::Replacement preview(_buttons, _view->registrations());
    std::optional<PlaySound> cue;
    compose(_view->content(), ratings, cue, _now);
}

void LocalFormPane::preflight(const SessionState &candidate) {
    if (!_accounts || !registered() || !_current() || _failed)
        throw std::runtime_error("Finance preview is inactive");
    _accounts->refresh(*_view, candidate, _now, true, _current);
}

MemoryViewState LocalFormPane::memoryViewState() const {
    return _view && _files ? MemoryViewState{_view->listOffset(), _files->hovered} : MemoryViewState{};
}

void LocalFormPane::refreshFiles(FileBank bank, int offset, const std::function<void()> &publish) {
    auto model = _files->rows(bank, offset);
    model.accept = [&] {
        if (!_current() || !registered()) throw std::runtime_error("Memory preparation is stale");
        if (publish) publish();
    };
    _view->refresh(model, _now);
    static_assert(std::is_nothrow_move_assignable_v<FileBank>);
    _files->bank = std::move(bank);
}

void LocalFormPane::publishWorld(const SessionState &preview, const std::function<void()> &publish) {
    publishFileBank(preview.gateway.files, publish);
}

void LocalFormPane::publishFileBank(const FileBank &preview, const std::function<void()> &publish) {
    if (!_files || !_current() || !registered() || _failed)
        throw std::logic_error("File update has a stale Memory pane");
    if (_files->bank == preview) publish();
    else refreshFiles(preview, _view->listOffset(), publish);
}

void LocalFormPane::targetFile(int row, std::string_view argument) {
    auto &session = _files->session;
    const auto &current = session.state()->gateway.files;
    if (_files->bank != current) {
        refreshFiles(current, _view->listOffset());
        return;
    }
    if (row <= 0) throw std::runtime_error("Memory target requires a row");
    const int offset = _view->listOffset();
    int slot = offset + row - 1;
    if (!argument.empty()) {
        const auto end = argument.data() + argument.size();
        const auto parsed = std::from_chars(argument.data(), end, slot);
        if (parsed.ec != std::errc{} || parsed.ptr != end || slot < offset || slot == INT32_MAX)
            throw std::runtime_error("Invalid Memory target slot");
    }
    const auto bounds = _view->rowBounds(slot - offset + 1);
    const auto *file = _files->bank.atMemory(slot);
    auto pending = session.prepareGatewayFileTarget(
        {file ? std::optional(file->id) : std::nullopt, slot, FileTargetPosition{bounds.x, bounds.y, bounds.h}});
    if (const auto *bank = pending.bankAfter())
        publishFileBank(*bank, [&] { session.commitFileTarget(pending); });
    else session.commitFileTarget(pending);
}

bool LocalFormPane::event(const SDL_Event &event) {
    if (_editor) {
        if (!_current()) {
            cancel();
            return false;
        }
        return _editor->event(event);
    }
    if (!_view || (!_files && !_document) || !_current()) return false;
    if ((!_failed && !_messages.visible()) || event.type == SDL_EVENT_MOUSE_BUTTON_UP ||
        event.type == SDL_EVENT_WINDOW_FOCUS_LOST)
        _view->listEvent(event);
    return false;
}

void LocalFormPane::synchronizeInput() {
    if (!_editor) return;
    if (!_current()) return cancel();
    _editor->synchronizeInput();
}

void LocalFormPane::storeState() {
    if (_editor) _editor->storeState();
}

SessionDraft LocalFormPane::draft() const {
    if (!_editor) throw std::logic_error("Form has no mail draft");
    return _editor->draft();
}

void LocalFormPane::setEventTime(std::uint32_t now) {
    _now = now;
    if (_editor) _editor->setEventTime(now);
}

std::unique_ptr<LocalFormPane> LocalFormPane::prepareHardware(Hardware source, std::uint32_t now) const {
    auto next = std::make_unique<LocalFormPane>(_renderer, _shared, _view->content(), _buttons, _messages,
                                                std::move(source), _current, now, _operation, _retainedContent);
    next->draw();
    return next;
}

void LocalFormPane::reload(const ContentSet &content, std::uint32_t now) {
    if (!registered() || !_current() || _request || _targetRequest || (_editor && !_editor->reloadable()))
        throw std::runtime_error("Local form reload is inactive");
    const auto focus = _editor ? _editor->focusedField() : std::nullopt;
    using Replacement = ButtonManager::Replacement;
    Replacement replacement(_buttons, registrations());
    std::optional<PlaySound> cue;
    auto accounts = _accounts ? std::make_unique<AccountTable>(_accounts->session) : nullptr;
    auto files = _files ? std::make_unique<FileTable>(Files{_files->session, memoryViewState()}, content) : nullptr;
    auto connection = _connection ? std::make_unique<ConnectionScan>(*_connection) : nullptr;
    auto document = _document ? std::make_unique<NotificationDocument>(_shared, _document->session(), _document->entry())
                              : nullptr;
    std::unique_ptr<ViewForm> next;
    std::unique_ptr<MailDraftEditor> editor;
    if (_editor) {
        auto draft = composeDraft(content, {_editor->session(), _editor->draft()}, now);
        next = std::move(draft.first);
        editor = std::move(draft.second);
        editor->prepareReload(*_editor);
    } else {
        next = compose(content, ratings(), cue, now, accounts.get(), files.get(), connection.get(), document.get());
    }
    if (_accounts && !_accounts->balances.empty())
        accounts->refresh(*next, *accounts->session.state(), now, false, _current);
    if (accounts) accounts->selectPresentationPolicies(content);
    const auto updatePhase = selectUpdatePhase(content, kind(), _operation, next->model().snapshot);
    if (!_current()) throw std::runtime_error("Local form cancelled during reload");

    if (editor) editor->retainReveals(*_editor);
    _editor = std::move(editor);
    _view = std::move(next);
    _accounts = std::move(accounts);
    _files = std::move(files);
    _connection = std::move(connection);
    _document = std::move(document);
    _updatePhase = updatePhase;
    _closeSound = std::move(cue);
    _now = now;
    _failed = false;
    replacement.commit(Replacement::Interaction::Retain, Replacement::Placement::PreviousLayer);
    if (focus) _editor->restoreFocus(*focus);
}

void LocalFormPane::failure(const std::exception &why, bool freeze) {
    _failed = freeze;
    _request.reset();
    _error = why.what();
    if (_document) {
        _view->showError("hacker-elite:ui.action.failed.title", "hacker-elite:ui.action.failed.body", _now);
        return;
    }
    const auto &catalogs = _shared.content->catalogs();
    if (_messages.showError(catalogs.lookup(_shared.locale, "hacker-elite:ui.action.failed.title"),
                            catalogs.lookup(_shared.locale, "hacker-elite:ui.action.failed.body"), _now))
        _dialog = _buttons.get("msgbox_title");
}

std::string_view LocalFormPane::kind() const {
    if (isInspection()) return "inspection";
    if (isFinance()) return "finance";
    if (isMemory()) return "memory";
    if (isConnectionAnalysis()) return "connection-analysis";
    if (isNotification()) return "notification";
    if (isComposer()) return "composer";
    return "registered";
}

void LocalFormPane::update(std::uint32_t now, bool animateButtons) {
    _now = now;
    if (!_view) return;
    if (!_current()) return cancel();
    if (_failed || (_document && _request)) return;
    if (_editor) {
        _editor->update(now);
        return;
    }
    if (_connection) {
        if (!registered()) throw std::runtime_error("Diagram registrations changed");
        _connection->update(*_view, _shared, now, _closeSound);
        return;
    }
    try {
        if (!registered()) throw std::runtime_error("Local form registrations changed");
        if (_files) {
            const auto &bank = _files->session.state()->gateway.files;
            if (bank != _files->bank) refreshFiles(bank, _view->listOffset());
            return;
        }
        if (!_accounts || _accounts->animatesAtCurrentSpeed())
            _view->update(now, animateButtons);
        if (_document && _document->poll(now))
            _request = _document->act(*_view, {{"action", "poll"}}, now, _error);
        if (_accounts && _accounts->pollDue(now))
            _accounts->refresh(*_view, *_accounts->session.state(), now, false, _current);
    } catch (const std::exception &why) {
        failure(why);
    }
}

bool LocalFormPane::animating() const {
    return _view && !_failed && (_editor ? _editor->animating() : _view->animating());
}

void LocalFormPane::raise() {
    if (!_view) return;
    for (const auto &control : _view->registrations())
        if (_buttons.contains(control)) _buttons.bringToFront(control->id());
}

void LocalFormPane::draw() {
    if (!registered() || !_current()) return;
    if (_editor) _editor->draw();
    else if (_connection) _view->drawDiagram(_now);
    else if (_files) _view->draw(_files->hovered);
    else _view->draw(_accounts ? _accounts->selectedRow(*_accounts->session.state()) : 0);
}

std::vector<std::shared_ptr<Button>> LocalFormPane::registrations() const {
    if (!_view) return {};
    auto controls = _view->registrations();
    if (_editor) {
        auto fields = _editor->registrations();
        controls.insert(controls.end(), fields.begin(), fields.end());
    }
    return controls;
}

std::optional<LocalPane::Command> LocalFormPane::takeCommand() {
    if (!_view || !_current() || (!isInspection() && _messages.visible())) return {};
    if (_editor) return _editor->takeCommand();
    auto request = std::exchange(_request, {});
    if (_document && request &&
        (std::holds_alternative<MailReplyRequest>(*request) || std::holds_alternative<AbandonMission>(*request)) &&
        !_document->current())
        return Close{};
    return request;
}

const std::optional<PlaySound> &LocalFormPane::closeSound() const {
    if (_editor) return _editor->closeSound();
    return _registeredForm && !isStatus() ? _registeredForm->closeSound : _closeSound;
}

std::string_view LocalFormPane::diagnosticSource() const {
    if (isFinance()) return "desktop.finance";
    if (isMemory()) return "desktop.memory";
    if (isConnectionAnalysis()) return "desktop.connection-analysis";
    if (_document) return isMission() ? "desktop.mission" : "desktop.mail";
    if (_editor) return "desktop.compose";
    if (!isInspection()) return "desktop.local-form";
    return isStatus() ? "desktop.status" : "desktop.hardware";
}

bool LocalFormPane::isMission() const { return _document && _document->isMission(); }
bool LocalFormPane::current() const { return _view && _document && _current() && _document->current(); }
NotificationIdentity LocalFormPane::entry() const { return _document->entry(); }

std::optional<std::string> LocalFormPane::takeError() {
    return _editor ? _editor->takeError() : std::exchange(_error, {});
}

std::optional<LocalFormPane::TargetRequest> LocalFormPane::takeTargetRequest() {
    if (!_connection || !_current() || !registered()) {
        _targetRequest.reset();
        return {};
    }
    return std::exchange(_targetRequest, {});
}

void LocalFormPane::cancel() {
    _request.reset();
    _targetRequest.reset();
    if (_editor) _editor->cancel();
    _view.reset();
    if (auto dialog = _dialog.lock(); dialog && _buttons.contains(dialog)) _messages.close();
    _dialog.reset();
}
} // namespace HackerElite
