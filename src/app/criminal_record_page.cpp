// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/criminal_record_page.h"
#include "game/game_date_text.h"
#include "ui/login_input.h"
#include "ui/public_server_controls.h"
#include "ui/remote_text.h"
#include <algorithm>
#include <array>
#include <ctime>
#include <iterator>
#include <utility>

namespace HackerElite {
namespace {
constexpr SDL_Rect photoBounds{30, 130, 128, 160}, nameBounds{190, 146, 190, 38},
    historyBounds{180, 215, 210, 140};
constexpr std::string_view submit = "OK 15 -1", newText = "criminal_newconvictiontext";
void check(bool value) {
    if (!value)
        throw std::runtime_error(SDL_GetError());
}
struct DrawState {
    SDL_Renderer &renderer;
    SDL_Rect clip{};
    bool clipped;
    SDL_BlendMode blend;
    Uint8 r, g, b, a;
    explicit DrawState(SDL_Renderer &value) : renderer(value), clipped(SDL_RenderClipEnabled(&value)) {
        check(SDL_GetRenderClipRect(&renderer, &clip));
        check(SDL_GetRenderDrawBlendMode(&renderer, &blend));
        check(SDL_GetRenderDrawColor(&renderer, &r, &g, &b, &a));
    }
    ~DrawState() {
        SDL_SetRenderClipRect(&renderer, clipped ? &clip : nullptr);
        SDL_SetRenderDrawBlendMode(&renderer, blend);
        SDL_SetRenderDrawColor(&renderer, r, g, b, a);
    }
    DrawState(const DrawState &) = delete;
    DrawState &operator=(const DrawState &) = delete;
};
enum class Backdrop { None, Button, TextBox, NameBorder };
struct Label {
    std::shared_ptr<Button> control;
    RemoteText text;
    Backdrop backdrop;
};
struct Frame {
    PublicServerControls controls;
    std::vector<Label> labels;
    std::unique_ptr<LoginInput> input;
    std::unique_ptr<ImageTexture> photo;
    Frame(const CatalogLoginData &shared, ButtonManager &buttons, MessageBox &messages)
        : controls(shared.data, shared.content->catalogs(), shared.assets->fonts, shared.locale,
                   shared.localized, {&buttons, &messages}) {}
};
std::string lower(std::string value) {
    for (auto &c : value)
        if (c >= 'A' && c <= 'Z')
            c += 'a' - 'A';
    return value;
}
std::optional<RecordId> next(const RecordBank &bank, std::optional<RecordId> after) {
    bool eligible = !after;
    for (const auto &record : bank.entries()) {
        if (!eligible) {
            if (record.id == after)
                eligible = true;
            continue;
        }
        const auto *name = record.field("Name");
        if (!name)
            throw std::runtime_error("Criminal scan requires named records");
        if (*name != "admin" && *name != "readwrite" && *name != "readonly")
            return record.id;
    }
    return {};
}
} // namespace
struct CriminalRecordPage::State {
    SDL_Renderer &renderer;
    const CatalogLoginData &shared;
    ButtonManager &buttons;
    MessageBox &messages;
    GameSession &session;
    RemoteTextPainter painter;
    ButtonBackgrounds backgrounds;
    std::weak_ptr<State> self;
    std::unique_ptr<Frame> frame;
    std::vector<std::string> route;
    RemotePrincipal principal;
    std::uint64_t revision, access, generation = 0;
    std::uint32_t now, scanTick = 0;
    RecordBank captured;
    std::optional<RecordId> cursor;
    std::optional<std::string> query, error;
    bool alive = true, started = false, returning = false, reveal = false, failed = false;
    State(SDL_Renderer &r, const CatalogLoginData &s, ButtonManager &b, MessageBox &m, GameSession &g,
          std::uint32_t time)
        : renderer(r), shared(s), buttons(b), messages(m), session(g),
          painter(r, s.assets->fonts, s.assets->theme), backgrounds(r, s.assets->theme),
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
               std::ranges::all_of(frame->controls.registrations(),
                                   [&](const auto &b) { return buttons.contains(b); });
    }
    bool interactive() const { return live() && !messages.visible(); }
    const RecordBank &bank() const { return session.state()->findComputer(route.back())->records; }
    CatalogSelection catalog(std::string_view key, const MessageArguments &args = {}) const {
        const auto id = "hacker-elite:remote.criminal." + std::string(key);
        return args.empty() ? shared.content->catalogs().lookup(shared.locale, id)
                            : shared.content->catalogs().format(shared.locale, id, args);
    }
    RemoteText text(const CatalogSelection &value, RemoteTextStyle style, SDL_Rect bounds) const {
        return prepareRemoteText(shared.data, shared.assets->fonts, value, style, bounds,
                                 !shared.localized && shared.locale == "en");
    }
    Label &part(std::string_view id) const {
        const auto found =
            std::ranges::find_if(frame->labels, [&](const auto &label) { return label.control->id() == id; });
        if (found == frame->labels.end())
            throw std::logic_error("Criminal presentation is missing a field");
        return *found;
    }
    std::shared_ptr<Button> label(Frame &f, std::string id, const CatalogSelection &value,
                                  RemoteTextStyle style, SDL_Rect bounds,
                                  Backdrop backdrop = Backdrop::None) {
        auto prepared = text(value, style, bounds);
        auto b = f.controls.add(std::move(id), bounds);
        b->caption = prepared.text;
        for (auto action : {PointerAction::Move, PointerAction::Down, PointerAction::Up})
            b->on(action, {});
        f.labels.push_back({b, std::move(prepared), backdrop});
        return b;
    }
    void action(const std::shared_ptr<Button> &b, std::uint64_t token, Button::Callback callback) {
        b->on(PointerAction::Up, std::move(callback));
        b->on(PointerAction::Down, [weak = self, token](Button &button) {
            if (auto s = weak.lock(); s && token == s->generation && s->interactive())
                s->buttons.press(s->buttons.get(button.id()));
        });
        b->on(PointerAction::Move, [weak = self, token](Button &button) {
            if (auto s = weak.lock(); s && token == s->generation && s->interactive())
                s->buttons.hover(s->buttons.get(button.id()), s->now);
        });
    }
    void tip(const std::shared_ptr<Button> &b, std::string_view key) {
        b->tooltip = catalog(key).message.text;
        buttons.validateTooltip(b->tooltip);
    }
    void input(Frame &f, InputConfiguration config) {
        f.input = std::make_unique<LoginInput>(
            *SDL_GetRenderWindow(&renderer), renderer, shared.data, shared.assets->fonts, buttons, messages,
            shared.content->catalogs(), shared.assets->theme, shared.locale,
            !shared.localized && shared.locale == "en", std::move(config));
    }
    std::unique_ptr<ImageTexture> photo(const SessionState &state, const DataRecord *record = nullptr) {
        std::int32_t index = 0;
        if (record && state.population) {
            const auto person =
                std::ranges::find(state.population->people, *record->field("Name"), &SessionPerson::name);
            if (person != state.population->people.end())
                index = person->photo;
        }
        const auto path = "graphics/photos/image" + std::to_string(index) + ".tif";
        return std::make_unique<ImageTexture>(renderer, decodeTiff(shared.resources->read(path), path));
    }
    void fill(SDL_Rect bounds, Rgb color) {
        check(SDL_SetRenderDrawBlendMode(&renderer, SDL_BLENDMODE_NONE));
        check(SDL_SetRenderDrawColor(&renderer, color.r, color.g, color.b, 255));
        const SDL_FRect box{float(bounds.x), float(bounds.y), float(bounds.w), float(bounds.h)};
        check(SDL_RenderFillRect(&renderer, &box));
    }
    void border(SDL_Rect bounds, std::string_view color) {
        const auto rgb = shared.assets->theme.color(color).rgb();
        check(SDL_SetRenderDrawColor(&renderer, rgb.r, rgb.g, rgb.b, 255));
        const SDL_FRect box{float(bounds.x), float(bounds.y), float(bounds.w), float(bounds.h)};
        check(SDL_RenderRect(&renderer, &box));
    }
    void render(Frame &f) {
        DrawState restore(renderer);
        for (const auto &item : f.labels) {
            check(SDL_SetRenderClipRect(&renderer, &item.control->bounds));
            if (item.backdrop == Backdrop::Button)
                backgrounds.button(item.control->bounds, buttons.state(item.control));
            if (item.backdrop == Backdrop::TextBox)
                fill(item.control->bounds, shared.assets->theme.color("Background").rgb());
            painter.draw(item.text);
            check(SDL_SetRenderClipRect(&renderer, &item.control->bounds));
            if (item.backdrop == Backdrop::TextBox)
                border(item.control->bounds, "TextBorder");
            if (item.backdrop == Backdrop::NameBorder)
                border(item.control->bounds, "MenuText");
        }
        if (f.photo) {
            check(SDL_SetRenderClipRect(&renderer, &photoBounds));
            f.photo->draw(30, 130, ImageDrawMode::Opaque);
        }
        check(SDL_SetRenderClipRect(&renderer, nullptr));
        if (f.input)
            f.input->draw(std::time(nullptr));
    }
    void prepare(bool search) {
        if (!scope() || generation == UINT64_MAX)
            throw std::logic_error("Criminal page replacement is stale");
        const auto token = generation + 1;
        ButtonManager::Replacement replacement(buttons, frame ? frame->controls.registrations()
                                                              : std::vector<std::shared_ptr<Button>>{});
        auto f = std::make_unique<Frame>(shared, buttons, messages);
        const auto title =
            catalog("title", {{"computer", session.state()->findComputer(route.back())->name}});
        label(*f, search ? "dialogscreen_maintitle" : "criminalscreen_maintitle", title,
              RemoteTextStyle::Title, {80, 60, 350, 25});
        label(*f, search ? "dialogscreen_subtitle" : "criminalscreen_subtitle",
              catalog(search ? "search.subtitle" : "record.subtitle"), RemoteTextStyle::Subtitle,
              {80, 80, 350, 20});
        if (search) {
            const std::array bounds{SDL_Rect{120, 170, 260, 4}, SDL_Rect{120, 266, 260, 4},
                                    SDL_Rect{120, 170, 4, 100}, SDL_Rect{380, 170, 4, 100}};
            for (unsigned i = 0; i < bounds.size(); ++i)
                label(*f, "border" + std::to_string(i + 1) + " 0 0",
                      catalog("value", {{"value", std::string{}}}), RemoteTextStyle::Button, bounds[i],
                      Backdrop::Button);
            auto field = f->controls.add("name 0 0", {150, 200, 200, 15});
            field->caption = catalog("search.placeholder").message.text;
            tip(field, "search.tooltip");
            buttons.makeEditable(field->id());
            auto ok = label(*f, std::string(submit), catalog("search.ok"), RemoteTextStyle::Button,
                            {150, 240, 80, 15}, Backdrop::Button);
            tip(ok, "search.ok.tooltip");
            action(ok, token, [weak = self, token](Button &) {
                if (auto s = weak.lock(); s && token == s->generation && s->interactive())
                    s->search();
            });
            auto cancel = label(*f, "Cancel 4 -1", catalog("search.cancel"), RemoteTextStyle::Button,
                                {270, 240, 80, 15}, Backdrop::Button);
            tip(cancel, "search.cancel.tooltip");
            action(cancel, token, [weak = self, token](Button &) {
                if (auto s = weak.lock(); s && token == s->generation && s->interactive())
                    s->returning = true;
            });
            input(*f, {{{"name 0 0", InputFieldStyle::Text}}, std::string(submit)});
        } else {
            auto image = f->controls.add("criminal_photo", photoBounds);
            tip(image, "record.photo.tooltip");
            for (auto a : {PointerAction::Move, PointerAction::Down, PointerAction::Up})
                image->on(a, {});
            f->photo = photo(*session.state());
            label(*f, "criminal_nametitle", catalog("record.name"), RemoteTextStyle::Button,
                  {180, 130, 210, 15}, Backdrop::Button);
            label(*f, "criminal_name", catalog("value", {{"value", std::string(" ")}}),
                  RemoteTextStyle::ClippedTitle, nameBounds);
            label(*f, "criminal_nameborder", catalog("value", {{"value", std::string{}}}),
                  RemoteTextStyle::Button, {180, 145, 210, 40}, Backdrop::NameBorder);
            label(*f, "criminal_historytitle", catalog("record.history"), RemoteTextStyle::Button,
                  {180, 200, 210, 15}, Backdrop::Button);
            label(*f, "criminal_history", catalog("value", {{"value", std::string{}}}),
                  RemoteTextStyle::ClippedBody, historyBounds, Backdrop::TextBox);
            if (session.canEditCriminalRecords(*shared.content)) {
                auto field = f->controls.add(std::string(newText), {180, 354, 180, 16});
                tip(field, "record.conviction.tooltip");
                buttons.makeEditable(field->id());
                input(*f, {{{std::string(newText), InputFieldStyle::BoxedText}}, "criminal_noop"});
                const auto mutation = [&](const char *id, const char *key, SDL_Rect bounds,
                                          CriminalEditAction kind) {
                    auto b = label(*f, id, catalog(key), RemoteTextStyle::Button, bounds, Backdrop::Button);
                    tip(b, std::string(key) + ".tooltip");
                    action(b, token, [weak = self, token, kind](Button &) {
                        if (auto s = weak.lock(); s && token == s->generation && s->interactive())
                            s->change(kind);
                    });
                };
                mutation("criminal_newconvictionadd", "record.add", {360, 355, 30, 15},
                         CriminalEditAction::Add);
                mutation("criminal_clear", "record.clear", {30, 315, 128, 15}, CriminalEditAction::Clear);
            }
            if (session.canAuthoriseArrest(*shared.content)) {
                auto arrest = label(*f, "criminal_arrest", catalog("record.arrest"), RemoteTextStyle::Button,
                                    {30, 335, 128, 15}, Backdrop::Button);
                tip(arrest, "record.arrest.tooltip");
                action(arrest, token, [weak = self, token](Button &) {
                    if (auto s = weak.lock(); s && token == s->generation && s->interactive())
                        s->authoriseArrest();
                });
            }
            auto done = label(*f, "criminal_close", catalog("record.done"), RemoteTextStyle::Button,
                              {30, 355, 128, 15}, Backdrop::Button);
            tip(done, "record.done.tooltip");
            action(done, token, [weak = self, token](Button &) {
                if (auto s = weak.lock(); s && token == s->generation && s->interactive())
                    s->returning = true;
            });
        }
        render(*f);
        frame = std::move(f);
        generation = token;
        replacement.commit();
    }
    struct Preview {
        Label *nameTarget, *historyTarget;
        RemoteText name, history;
        std::string nameCaption, historyCaption;
        std::unique_ptr<ImageTexture> photo;
    };
    Preview preview(const SessionState &state, RecordId id) {
        const auto *record = state.findComputer(route.back())->records.find(id);
        if (!record || !record->field("Name"))
            throw std::runtime_error("Criminal presentation record is unavailable");
        auto name = text(catalog("value", {{"value", *record->field("Name")}}), RemoteTextStyle::ClippedTitle,
                         nameBounds);
        auto history = record->field("Convictions")
                           ? text(catalog("value", {{"value", *record->field("Convictions")}}),
                                  RemoteTextStyle::ClippedBody, historyBounds)
                           : part("criminal_history").text;
        DrawState restore(renderer);
        painter.draw(name, 0);
        painter.draw(history, 0);
        Preview result{&part("criminal_name"), &part("criminal_history"), std::move(name),
                       std::move(history),     *record->field("Name"),    {},
                       photo(state, record)};
        result.historyCaption = result.history.text;
        return result;
    }
    void publish(Preview &value) noexcept {
        auto &name = *value.nameTarget, &history = *value.historyTarget;
        name.control->caption.swap(value.nameCaption);
        std::swap(name.text, value.name);
        history.control->caption.swap(value.historyCaption);
        std::swap(history.text, value.history);
        frame->photo.swap(value.photo);
    }
    void search() {
        try {
            if (!session.permitsRemote(RemoteOperation::ReadRecords))
                throw std::runtime_error("Criminal search denied");
            auto value = buttons.get("name 0 0")->caption;
            if (value.size() > 127) {
                const TextBuffer valid(shared.data, value);
                const auto &ends = valid.byteOffsets();
                value.resize(*std::prev(std::upper_bound(ends.begin(), ends.end(), std::size_t(127))));
            }
            auto bankCopy = bank();
            const auto first = next(bankCopy, {});
            auto requested = lower(std::move(value));
            prepare(false);
            captured = std::move(bankCopy);
            cursor = first;
            query = first ? std::optional(std::move(requested)) : std::nullopt;
            reveal = true;
        } catch (...) {
            error = "Criminal search preparation failed";
        }
    }
    void update() {
        if (!live() || !query)
            return;
        const auto elapsed = now - scanTick;
        if (elapsed <= 100 || elapsed >= 0x80000000U)
            return;
        try {
            if (bank() != captured)
                throw std::runtime_error("Criminal search bank changed");
            if (!cursor) {
                query.reset();
                return;
            }
            const auto *record = captured.find(*cursor);
            if (!record || !record->field("Name"))
                throw std::runtime_error("Criminal scan record changed");
            auto shown = preview(*session.state(), *cursor);
            const bool found = *query == lower(*record->field("Name"));
            const auto following = found ? cursor : next(captured, cursor);
            if (!live())
                throw std::runtime_error("Criminal scan was retired during preparation");
            publish(shown);
            if (found)
                query.reset();
            cursor = following;
            scanTick = now;
        } catch (...) {
            failed = true;
            query.reset();
            error = "Criminal scan presentation failed";
        }
    }
    void modal(std::string_view key, const std::function<void()> &publish = {}, const MessageArguments &args = {}) {
        bool opened = false;
        try {
            ButtonManager::Replacement rollback(buttons, std::span<const std::shared_ptr<Button>>{});
            const auto title = catalog(std::string(key) + ".title");
            const auto body = catalog(std::string(key) + ".body", args);
            if (publish) frame->controls.show(title, body, now);
            else frame->controls.showError(title, body, now);
            opened = messages.visible();
            if (!opened)
                throw std::runtime_error("Criminal result dialog unavailable");
            MessageBoxView view(renderer, shared.assets->fonts, shared.assets->theme);
            view.draw(messages);
            if (publish) publish();
            rollback.commit(ButtonManager::Replacement::Interaction::Retain);
        } catch (...) {
            if (opened)
                messages.close();
            throw;
        }
    }
    void authoriseArrest() {
        if (!cursor || failed) return;
        try {
            if (bank() != captured) throw std::logic_error("Criminal arrest record bank changed");
            const auto record = *cursor;
            auto arrest = session.prepareCriminalArrest(record, *shared.content);
            if (arrest.outcome() != RecordEditAccess::Allowed) {
                modal(arrest.outcome() == RecordEditAccess::ProxyDenied ? "proxy" : "arrest.denied");
                return;
            }
            const auto token = generation;
            const auto &events = arrest.state()->worldSchedule->events;
            const auto sequence = session.state()->worldSchedule->nextSequence;
            const auto due = std::ranges::find(events, sequence, &WorldEvent::sequence);
            if (due == events.end() || worldEventKind(*due) != WorldEventKind::Arrest)
                throw std::logic_error("Arrest candidate has no scheduled deadline");
            const auto scheduled = formatGameDate(shared.content->catalogs(), shared.locale, GameDate(due->date))
                                       .longText.message.text;
            modal("arrest.approved", [&] {
                if (!live() || generation != token || cursor != record || bank() != captured)
                    throw std::logic_error("Criminal arrest record changed during presentation");
                session.commitCriminalEdit(arrest, *shared.content);
            }, {{"scheduled", scheduled}});
        } catch (...) {
            error = "Criminal arrest presentation failed";
        }
    }
    void change(CriminalEditAction action) {
        if (!cursor || failed)
            return;
        try {
            if (bank() != captured)
                throw std::runtime_error("Criminal form bank changed");
            const auto selected = *cursor;
            const auto token = generation;
            const auto conviction =
                action == CriminalEditAction::Add ? buttons.get(newText)->caption : std::string{};
            auto edit = session.prepareCriminalEdit(selected, action, conviction, *shared.content);
            if (edit.outcome() != RecordEditAccess::Allowed) {
                modal(edit.outcome() == RecordEditAccess::ProxyDenied ? "proxy" : "denied");
                return;
            }
            auto accepted = edit.state()->findComputer(route.back())->records;
            auto shown = preview(*edit.state(), selected);
            std::unique_ptr<InputFieldPublication> inputChange;
            if (action == CriminalEditAction::Add) {
                const std::array values{InputFieldReplacement{std::string(newText), {}}};
                inputChange = frame->input->prepareReplacements(values);
            }
            if (!interactive() || generation != token || cursor != selected ||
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
                                       std::uint32_t now)
    : _state(std::make_shared<State>(renderer, shared, buttons, messages, session, now)) {
    _state->self = _state;
    _state->prepare(true);
}
CriminalRecordPage::~CriminalRecordPage() { _state->retire(); }
void CriminalRecordPage::start() noexcept { _state->started = true; }
bool CriminalRecordPage::event(const SDL_Event &event, std::uint32_t now) {
    auto &s = *_state;
    s.now = now;
    if (!s.live())
        return false;
    if (s.frame->input && s.frame->input->event(event))
        return true;
    if (event.type == SDL_EVENT_KEY_DOWN &&
        event.key.windowID == SDL_GetWindowID(SDL_GetRenderWindow(&s.renderer)) &&
        event.key.key == SDLK_ESCAPE && !s.messages.visible()) {
        s.returning = true;
        return true;
    }
    return false;
}
void CriminalRecordPage::update(std::uint32_t now) {
    _state->now = now;
    _state->update();
}
void CriminalRecordPage::draw() {
    auto &s = *_state;
    if (s.scope())
        s.render(*s.frame);
}
bool CriminalRecordPage::animating() const {
    auto &s = *_state;
    return s.live() && (s.query || (s.frame->input && s.frame->input->animating()));
}
bool CriminalRecordPage::takeMenuRequest() { return std::exchange(_state->returning, false); }
bool CriminalRecordPage::takeTaskRevealRequest() { return std::exchange(_state->reveal, false); }
std::optional<std::string> CriminalRecordPage::takeError() { return std::exchange(_state->error, {}); }
std::vector<std::shared_ptr<Button>> CriminalRecordPage::registrations() const {
    return _state->frame->controls.registrations();
}
} // namespace HackerElite
