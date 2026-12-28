// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/criminal_record_page.h"
#include "app/view_form.h"
#include "game/game_date_text.h"
#include "ui/view_image.h"
#include <algorithm>
#include <array>
#include <charconv>
#include <iterator>
#include <utility>

namespace HackerElite {
namespace {
struct RecordDisplay {
    std::string name = " ";
    std::string history;
    std::int32_t photo = 0;
};

struct Frame {
    RecordDisplay record;
    std::unique_ptr<ImageTexture> photo;
    std::unique_ptr<ViewForm> view;
    std::string valueKey;
    std::uint32_t scanDelay = 0;
    std::string page;
};

struct ScanPosition {
    std::size_t ordinal = 0;
    bool scanning = false;
};

ScanPosition selectRecord(const ViewForm &view, const RecordBank &bank, ScanPosition current,
                          std::string_view query) {
    using enum ScriptKind;
    const auto &records = bank.entries();
    std::optional<ScanPosition> result;
    const auto size = std::int64_t(records.size());
    const std::array<ScriptValue, 5> args{std::string("record"), std::string("scan"),
                                          std::int64_t(current.ordinal), size, std::string(query)};
    const auto state = view.content().invokeView(view.target(), "handle", args, {
        {"record_name", {Integer}, String, [&](auto values) -> ScriptValue {
            const auto ordinal = std::get<std::int64_t>(values[0]);
            if (ordinal < 1 || ordinal > size) throw std::runtime_error("Invalid record ordinal");
            const auto *name = records[static_cast<std::size_t>(ordinal - 1)].field("Name");
            if (!name) throw std::runtime_error("Criminal record has no name");
            return *name;
        }},
        {"select_record", {Integer, Boolean}, Nil, [&](auto values) -> ScriptValue {
            const auto ordinal = std::get<std::int64_t>(values[0]);
            const auto scanning = std::get<bool>(values[1]);
            if (result || ordinal < 0 || ordinal > size || (ordinal == 0 && scanning))
                throw std::runtime_error("Invalid record scan result");
            result = ScanPosition{static_cast<std::size_t>(ordinal), scanning};
            return {};
        }}
    }, {.instructions = 250000, .hostCalls = RecordBank::maxRecords + 2});
    if (state != "record" || !result) throw std::runtime_error("Expected record scan result");
    return *result;
}
} // namespace
struct CriminalRecordPage::State {
    SDL_Renderer &renderer;
    const CatalogLoginData &shared;
    ButtonManager &buttons;
    MessageBox &messages;
    GameSession &session;
    PublicServerControls feedback;
    std::weak_ptr<State> self;
    std::shared_ptr<Frame> frame;
    std::vector<std::string> route;
    RemotePrincipal principal;
    std::uint64_t revision, access, generation = 0;
    std::uint32_t now, scanTick = 0;
    RecordBank captured;
    ScanPosition cursor;
    std::string query;
    std::optional<std::string> error;
    bool alive = true, started = false, returning = false, reveal = false, failed = false;
    State(SDL_Renderer &r, const CatalogLoginData &s, ButtonManager &b, MessageBox &m, GameSession &g,
          std::uint32_t time)
        : renderer(r), shared(s), buttons(b), messages(m), session(g),
          feedback(s.data, s.content->catalogs(), s.assets->fonts, s.locale, s.localized, {&b, &m}),
          revision(g.revision()), access(g.remoteAccessEpoch()), now(time) {
        const auto *state = g.state();
        const auto *account = g.remotePrincipal();
        if (!state || !state->bootComplete || !g.usesGameplay(*s.content) || !state->connected ||
            state->route.size() < 2 || !state->criminal || state->criminal->host != state->route.back() ||
            !account || !g.permitsRemote(RemoteOperation::ReadRecords))
            throw std::logic_error("Criminal record page requires canonical full access");
        route = state->route;
        principal = *account;
    }
    void retire() noexcept {
        alive = false;
        feedback.cancel();
        frame.reset();
    }
    bool scope() const {
        const auto *state = session.state();
        const auto *account = session.remotePrincipal();
        return alive && state && account && *account == principal && revision == session.revision() &&
               access == session.remoteAccessEpoch() && state->connected && state->route == route &&
               state->criminal && state->criminal->host == route.back();
    }
    bool live() const {
        return started && !returning && scope() && frame &&
               std::ranges::all_of(frame->view->registrations(),
                                   [&](const auto &b) { return buttons.contains(b); });
    }
    bool interactive() const { return live() && !messages.visible(); }
    const RecordBank &bank() const { return session.state()->findComputer(route.back())->records; }
    std::optional<RecordId> selectedRecord() const {
        if (cursor.ordinal) return captured.entries().at(cursor.ordinal - 1).id;
        return std::nullopt;
    }

    static std::optional<ViewCommand> command(const ViewForm &view, std::string action,
                                              std::vector<ScriptValue> args = {}) {
        args.insert(args.begin(), {std::string("record"), std::move(action)});
        return handleView(view.content(), view.target(), args).command;
    }

    void dispatch(const ViewForm::Event &event) {
        const auto &view = *frame->view;
        const auto action = GameEntry::handle(view.content(), view.operation(), event.input, event.repeated);
        if (action.empty()) return;
        const std::array<ScriptValue, 2> args{frame->page, action};
        const auto result = handleView(view.content(), view.target(), args);
        if (result.state == "closed") {
            returning = true;
        } else if (result.state == "record" && frame->page == "search") {
            search(result.state);
        } else if (result.command) {
            const auto &name = result.command->name;
            if (frame->page != "record" || !result.command->argument.empty())
                throw std::runtime_error("Invalid criminal page command");
            if (name == "add" && frame->view->input()) change(CriminalEditAction::Add);
            else if (name == "clear" && frame->view->input()) change(CriminalEditAction::Clear);
            else if (name == "arrest") authoriseArrest();
            else throw std::runtime_error("Invalid criminal page action");
        } else if (!result.state.empty() && result.state != frame->page) {
            throw std::runtime_error("Invalid criminal page transition");
        }
    }

    std::unique_ptr<ImageTexture> photo(ViewForm &view, std::int32_t index) {
        const auto selected = command(view, "photo", {std::int64_t(index)});
        if (!selected || selected->name != "image") throw std::runtime_error("Expected a view image");
        std::size_t bytes = 0;
        return std::make_unique<ImageTexture>(renderer, loadViewImage(*shared.resources, selected->argument, -1, 0, bytes));
    }

    CatalogSelection recordValue(const Frame &display, const std::string &value) const {
        return display.view->content().viewText(display.view->target(), shared.locale, display.valueKey,
                                                {{"value", value}});
    }

    void prepare(const ContentSet &views, std::string page, bool retain = false,
                 const RecordBank *initial = nullptr, std::string_view query = {}) {
        if (!scope() || generation == UINT64_MAX)
            throw std::logic_error("Criminal page replacement is stale");
        const bool search = page == "search";
        const auto token = generation + 1;
        const bool canEdit = !search && session.canEditCriminalRecords(*shared.content);
        const bool canArrest = !search && session.canAuthoriseArrest(*shared.content);
        const std::string editor = search ? "query" : "conviction";
        std::optional<std::string> draft;
        bool focused = false;
        if (retain && frame->view->input() && (search || canEdit)) {
            const auto &field = frame->view->field(editor);
            draft = field->caption;
            focused = buttons.highlighted() == field;
        }
        auto f = std::make_shared<Frame>();
        f->page = std::move(page);
        ViewForm::Model model{std::string(CriminalRecordPage::operation), route.back(),
            {f->page, session.state()->findComputer(route.back())->name,
             canEdit, canArrest}, {}, now};
        if (search || canEdit) model.editors.push_back({editor, false, std::move(draft)});
        ViewList::Model layout{0, false, false, {}, {}};
        layout.layout = ViewList::Layout::Form;
        if (!search) {
            layout.surface = [display = f.get()](SDL_Rect bounds, ButtonState) {
                if (display->photo) display->photo->draw(bounds.x, bounds.y, ImageDrawMode::Opaque);
            };
        }

        ButtonManager::Replacement replacement(buttons, frame ? frame->view->registrations()
                                                              : std::vector<std::shared_ptr<Button>>{});
        f->view = std::make_unique<ViewForm>(renderer, shared, views, buttons, messages, std::move(model),
            [weak = self, token](const ViewForm::Event &event) {
                if (auto s = weak.lock(); s && token == s->generation && s->interactive()) {
                    // Search can replace the form while this callback is running.
                    const auto current = s->frame;
                    try { s->dispatch(event); }
                    catch (...) { s->error = "Criminal view action failed"; }
                }
            }, std::vector<ScriptHostFunction>{}, std::move(layout));
        auto nextCursor = cursor;
        if (!search) {
            if (initial) nextCursor = selectRecord(*f->view, *initial, {}, query);
            if (retain) f->record = frame->record;
            const auto delay = command(*f->view, "scan-delay");
            if (!delay || delay->name != "delay") throw std::runtime_error("Expected a scan delay");
            const auto &value = delay->argument;
            const auto parsed = std::from_chars(value.data(), value.data() + value.size(), f->scanDelay);
            if (parsed.ec != std::errc{} || parsed.ptr != value.data() + value.size() ||
                f->scanDelay == 0 || f->scanDelay >= 0x80000000U)
                throw std::runtime_error("Invalid scan delay");
            const auto key = command(*f->view, "value");
            if (!key || key->name != "text") throw std::runtime_error("Expected a record caption format");
            f->valueKey = key->argument;
            auto name = f->view->prepareLabel("criminal_name", recordValue(*f, f->record.name));
            auto history = f->view->prepareLabel("criminal_history", recordValue(*f, f->record.history));
            f->photo = photo(*f->view, f->record.photo);
            f->view->publishCaption(std::move(name));
            f->view->publishCaption(std::move(history));
            f->view->draw();
        }
        frame = std::move(f);
        cursor = nextCursor;
        generation = token;
        replacement.commit(ButtonManager::Replacement::Interaction::Reset,
                           retain ? ButtonManager::Replacement::Placement::PreviousLayer
                                  : ButtonManager::Replacement::Placement::Front);
        if (focused) buttons.highlight(frame->view->field(editor));
    }

    struct Preview {
        ViewCanvas::Caption name, history;
        std::unique_ptr<ImageTexture> photo;
        RecordDisplay record;
    };

    Preview preview(const SessionState &state, RecordId id) {
        const auto *record = state.findComputer(route.back())->records.find(id);
        if (!record || !record->field("Name"))
            throw std::runtime_error("Criminal presentation record is unavailable");
        RecordDisplay display{*record->field("Name"), frame->record.history};
        if (const auto *history = record->field("Convictions")) display.history = *history;
        if (state.population) {
            const auto person = std::ranges::find(state.population->people, display.name, &SessionPerson::name);
            if (person != state.population->people.end()) display.photo = person->photo;
        }
        auto &view = *frame->view;
        return {view.prepareLabel("criminal_name", recordValue(*frame, display.name)),
                view.prepareLabel("criminal_history", recordValue(*frame, display.history)),
                photo(view, display.photo), std::move(display)};
    }

    void publish(Preview &value) noexcept {
        frame->view->publishCaption(std::move(value.name));
        frame->view->publishCaption(std::move(value.history));
        frame->photo.swap(value.photo);
        frame->record = std::move(value.record);
    }
    void search(const std::string &page) {
        try {
            if (!session.permitsRemote(RemoteOperation::ReadRecords))
                throw std::runtime_error("Criminal search denied");
            auto value = frame->view->field("query")->caption;
            if (value.size() > 127) {
                const TextBuffer valid(shared.data, value);
                const auto &ends = valid.byteOffsets();
                value.resize(*std::prev(std::upper_bound(ends.begin(), ends.end(), std::size_t(127))));
            }
            auto bankCopy = bank();
            prepare(frame->view->content(), page, false, &bankCopy, value);
            captured = std::move(bankCopy);
            query = std::move(value);
            reveal = true;
        } catch (...) {
            error = "Criminal search preparation failed";
        }
    }
    void update() {
        if (!live() || !cursor.scanning)
            return;
        const auto elapsed = now - scanTick;
        if (elapsed < frame->scanDelay || elapsed >= 0x80000000U)
            return;
        try {
            if (bank() != captured)
                throw std::runtime_error("Criminal search bank changed");
            const auto current = selectedRecord();
            if (!current) throw std::runtime_error("Criminal scan has no selected record");
            auto shown = preview(*session.state(), *current);
            const auto following = selectRecord(*frame->view, captured, cursor, query);
            if (!live())
                throw std::runtime_error("Criminal scan was retired during preparation");
            publish(shown);
            cursor = following;
            scanTick = now;
        } catch (...) {
            failed = true;
            cursor.scanning = false;
            error = "Criminal scan presentation failed";
        }
    }
    void modal(std::string_view key, const std::function<void()> &publish = {}, const MessageArguments &args = {}) {
        bool opened = false;
        try {
            ButtonManager::Replacement rollback(buttons, std::span<const std::shared_ptr<Button>>{});
            const auto &view = *frame->view;
            const auto choice = command(view, "feedback", {std::string(key)});
            if (!choice || choice->name != "notice") throw std::runtime_error("Expected criminal record feedback");
            const auto title = view.content().viewText(view.target(), shared.locale, choice->argument + ".title");
            const auto body = view.content().viewText(view.target(), shared.locale, choice->argument + ".body", args);
            if (publish) feedback.show(title, body, now);
            else feedback.showError(title, body, now);
            opened = messages.visible();
            if (!opened)
                throw std::runtime_error("Criminal result dialog unavailable");
            MessageBoxView dialog(renderer, shared.assets->fonts, shared.assets->theme);
            dialog.draw(messages);
            if (publish) publish();
            rollback.commit(ButtonManager::Replacement::Interaction::Retain);
        } catch (...) {
            if (opened)
                messages.close();
            throw;
        }
    }
    void authoriseArrest() {
        const auto selected = selectedRecord();
        if (!selected || failed) return;
        try {
            if (bank() != captured) throw std::logic_error("Criminal arrest record bank changed");
            const auto record = *selected;
            auto arrest = session.prepareCriminalArrest(record, *shared.content);
            if (arrest.outcome() != RecordEditAccess::Allowed) {
                modal(arrest.outcome() == RecordEditAccess::ProxyDenied ? "proxy" : "arrest-denied");
                return;
            }
            const auto token = generation;
            const auto &events = arrest.state()->worldSchedule->events;
            const auto sequence = session.state()->worldSchedule->nextSequence;
            const auto due = std::ranges::find(events, sequence, &WorldEvent::sequence);
            if (due == events.end() || !isArrestEvent(*due))
                throw std::logic_error("Arrest candidate has no scheduled deadline");
            const auto scheduled = formatGameDate(shared.content->catalogs(), shared.locale, GameDate(due->date))
                                       .longText.message.text;
            modal("arrest-allowed", [&] {
                if (!live() || generation != token || selectedRecord() != record || bank() != captured)
                    throw std::logic_error("Criminal arrest record changed during presentation");
                session.commitCriminalEdit(arrest, *shared.content);
            }, {{"scheduled", scheduled}});
        } catch (...) {
            error = "Criminal arrest presentation failed";
        }
    }
    void change(CriminalEditAction action) {
        const auto record = selectedRecord();
        if (!record || failed)
            return;
        try {
            if (bank() != captured)
                throw std::runtime_error("Criminal form bank changed");
            const auto selected = *record;
            const auto token = generation;
            const auto conviction =
                action == CriminalEditAction::Add ? frame->view->field("conviction")->caption : std::string{};
            auto edit = session.prepareCriminalEdit(selected, action, conviction, *shared.content);
            if (edit.outcome() != RecordEditAccess::Allowed) {
                modal(edit.outcome() == RecordEditAccess::ProxyDenied ? "proxy" : "denied");
                return;
            }
            auto accepted = edit.state()->findComputer(route.back())->records;
            auto shown = preview(*edit.state(), selected);
            std::unique_ptr<InputFieldPublication> inputChange;
            if (action == CriminalEditAction::Add) {
                const std::array values{InputFieldReplacement{frame->view->field("conviction")->id(), {}}};
                inputChange = frame->view->input()->prepareReplacements(values);
            }
            if (!interactive() || generation != token || selectedRecord() != selected ||
                (inputChange && !inputChange->current()))
                throw std::runtime_error("Criminal source changed during preparation");
            session.commitCriminalEdit(edit, *shared.content);
            std::swap(captured, accepted);
            publish(shown);
            if (inputChange)
                inputChange->publish();
        } catch (...) {
            error = "Criminal edit presentation failed";
        }
    }
};
CriminalRecordPage::CriminalRecordPage(SDL_Renderer &renderer, const CatalogLoginData &shared,
                                       ButtonManager &buttons, MessageBox &messages, GameSession &session,
                                       std::uint32_t now, const ContentSet *views)
    : _state(std::make_shared<State>(renderer, shared, buttons, messages, session, now)) {
    _state->self = _state;
    _state->prepare(views ? *views : *shared.content, "search");
}
CriminalRecordPage::~CriminalRecordPage() { _state->retire(); }
void CriminalRecordPage::start() noexcept { _state->started = true; }
bool CriminalRecordPage::event(const SDL_Event &event, std::uint32_t now) {
    auto &s = *_state;
    s.now = now;
    if (!s.live())
        return false;
    if (s.frame->view->input() && s.frame->view->input()->event(event))
        return true;
    if (event.type == SDL_EVENT_KEY_DOWN &&
        event.key.windowID == SDL_GetWindowID(SDL_GetRenderWindow(&s.renderer)) &&
        event.key.key == SDLK_ESCAPE && !s.messages.visible()) {
        try { s.dispatch({{"key", "Escape"}, event.key.repeat}); }
        catch (...) { s.error = "Criminal view action failed"; }
        return s.returning;
    }
    return false;
}
void CriminalRecordPage::update(std::uint32_t now) {
    _state->now = now;
    _state->update();
}
void CriminalRecordPage::reload(const ContentSet &views, std::uint32_t now) {
    auto &s = *_state;
    if (!s.interactive()) throw std::logic_error("Criminal page reload is stale");
    s.now = now;
    s.prepare(views, s.frame->page, true);
}
void CriminalRecordPage::draw() {
    auto &s = *_state;
    if (s.scope())
        s.frame->view->draw();
}
bool CriminalRecordPage::animating() const {
    auto &s = *_state;
    return s.live() && (s.cursor.scanning || s.frame->view->animating());
}
bool CriminalRecordPage::takeMenuRequest() { return std::exchange(_state->returning, false); }
bool CriminalRecordPage::takeTaskRevealRequest() { return std::exchange(_state->reveal, false); }
std::optional<std::string> CriminalRecordPage::takeError() { return std::exchange(_state->error, {}); }
std::vector<std::shared_ptr<Button>> CriminalRecordPage::registrations() const {
    return _state->frame->view->registrations();
}
} // namespace HackerElite
