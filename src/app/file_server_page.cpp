// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/file_server_page.h"
#include "app/remote_computer.h"
#include "ui/file_server_rows.h"
#include "ui/public_server_controls.h"
#include "ui/remote_text.h"
#include "ui/scroll_bar.h"
#include <algorithm>
#include <array>
#include <utility>

namespace HackerElite {
namespace {
constexpr int visibleRows = 15;
constexpr std::string_view prefix = "org.hackerelite.base:remote.files.";
void check(bool ok) {
    if (!ok) throw std::runtime_error(SDL_GetError());
}
struct Line {
    std::string text;
    SDL_Rect bounds;
    std::optional<TextBox> shaped;
    bool centered = false;
};
struct Row {
    FileServerRow target;
    std::array<Line, 4> cells;
};
struct Page {
    FileBank bank;
    int offset, count;
    std::vector<Row> rows;
};
} // namespace
struct FileServerPage::State {
    SDL_Renderer *renderer;
    const CatalogLoginData *shared;
    GameSession *session;
    ButtonManager *buttons;
    MessageBox *messages;
    PublicServerControls controls;
    RemoteTextPainter painter;
    TextRenderer glyphs;
    ButtonBackgrounds backgrounds;
    std::array<ImageTexture, 2> rowBackgrounds;
    std::array<std::unique_ptr<ImageTexture>, 3> closeImages;
    std::shared_ptr<const ScrollBarImages> scrollImages;
    std::weak_ptr<State> self;
    std::unique_ptr<ScrollBar> scroll;
    std::unique_ptr<ScrollBarView> scrollView;
    std::vector<std::shared_ptr<Button>> rows;
    std::vector<std::pair<std::shared_ptr<Button>, Line>> headers;
    std::array<RemoteText, 2> titles;
    std::shared_ptr<Button> close;
    std::unique_ptr<Page> page;
    std::vector<std::string> route;
    std::optional<RemotePrincipal> principal;
    AgentRegistration registration;
    std::uint64_t revision, access, generation = 0;
    std::optional<std::uint64_t> lanConnection;
    std::optional<std::uint32_t> lanOwner;
    std::uint32_t now;
    std::optional<std::string> error;
    bool started = false, failed = false, returning = false, preparing = false;
    RemoteComputerKind kind;
    std::string company;
    State(SDL_Renderer &r, const CatalogLoginData &s, ButtonManager &b, MessageBox &m, GameSession &game,
          std::uint32_t time, const SessionAuthentication *pending, const RetainedLanMenuChoice *choice)
        : renderer(&r), shared(&s), session(&game), buttons(&b), messages(&m),
          controls(s.data, s.content->catalogs(), s.assets->fonts, s.locale, s.localized, {&b, &m}),
          painter(r, s.assets->fonts, s.assets->theme), glyphs(r, s.assets->fonts.cascade(FontRole::Small)),
          backgrounds(r, s.assets->theme),
          rowBackgrounds{
              {{r, makeButtonBackground(400, 14, {8.f / 255, 20.f / 255, 0}, {8.f / 255, 20.f / 255, 80.f / 255})},
               {r, makeButtonBackground(400, 14, {8.f / 255, 20.f / 255, 80.f / 255}, {8.f / 255, 20.f / 255, 0})}}},
          revision(game.revision()), access(game.remoteAccessEpoch()), lanConnection(game.lanConnectionEpoch()),
          now(time), kind(RemoteComputerKind::TestMachine) {
        const auto *state = game.state();
        const bool permitted = choice ? !pending && game.permitsRetainedLanEntry(*choice, RemoteOperation::ListFiles) :
            pending ? game.permitsRemote(*pending, RemoteOperation::ListFiles) : game.permitsRemote(RemoteOperation::ListFiles);
        if (!state || !state->bootComplete || !game.usesGameplay(*s.content) || !state->connected ||
            state->route.size() < 2 || !permitted)
            throw std::logic_error("File server requires current remote access");
        const auto selected = connectedRemoteComputerKind(game, *state);
        if (!selected || (*selected != RemoteComputerKind::TestMachine && *selected != RemoteComputerKind::CompanyInternal &&
            *selected != RemoteComputerKind::FileServer && *selected != RemoteComputerKind::PlotPersonal && *selected != RemoteComputerKind::Mainframe &&
            *selected != RemoteComputerKind::LanMainServer &&
            (*selected != RemoteComputerKind::Uplink || pending || choice)))
            throw std::logic_error("Remote computer has no supported file-server screen");
        kind = *selected;
        if (const auto *owner = game.lanMainServerPage(); kind == RemoteComputerKind::LanMainServer && owner)
            lanOwner = owner->id;
        if (kind == RemoteComputerKind::CompanyInternal || kind == RemoteComputerKind::FileServer ||
            kind == RemoteComputerKind::Mainframe || kind == RemoteComputerKind::PlotPersonal)
            company = state->findComputer(state->route.back())->company;
        const auto *active = pending ? &pending->principal() : game.remotePrincipal();
        if (active) principal = *active;
        else if (!choice) throw std::logic_error("File-server access was cancelled");
        if (pending) ++access;
        route = state->route;
        registration = state->profile.registration;
        (void)bank();
    }
    ~State() {
        for (const auto &row : rows)
            buttons->remove(row);
    }
    const FileBank &bank() const {
        const auto *host = session->state()->findHost(session->state()->computerAddressAt(route.back()));
        if (!host || !host->files) throw std::logic_error("Remote file bank is unavailable");
        return *host->files;
    }
    CatalogSelection catalog(std::string_view key, const MessageArguments &arguments = {}) const {
        const auto id = std::string(prefix) + std::string(key);
        return arguments.empty() ? shared->content->catalogs().lookup(shared->locale, id)
                                 : shared->content->catalogs().format(shared->locale, id, arguments);
    }
    Line line(CatalogSelection selected, SDL_Rect bounds, bool centered = false) const {
        if (selected.message.text.find_first_of("\r\n\v\f") != std::string::npos)
            throw std::runtime_error("File-server labels require one line");
        Line value{selected.message.text, bounds, {}, centered};
        const bool legacy = !shared->localized && shared->locale == "en" &&
                            selected.provider == "org.hackerelite.base" && selected.message.locale == "en" &&
                            std::ranges::all_of(value.text, [](unsigned char c) { return c < 128; });
        if (legacy) shared->assets->fonts.get(FontRole::Small).layoutLegacy(value.text);
        else {
            value.shaped = prepareTextLine(shared->data, value.text, selected.message.locale, "remote.files",
                                           shared->assets->fonts, bounds, FontRole::Small);
            if (value.shaped->above + value.shaped->below > bounds.h)
                throw std::runtime_error("File-server font does not fit its row");
        }
        return value;
    }
    bool attached() const {
        const auto *state = session->state();
        return state && state->bootComplete && state->connected && state->route == route &&
               session->revision() == revision && state->profile.registration == registration &&
               std::ranges::all_of(controls.registrations(), [&](const auto &b) { return buttons->contains(b); }) &&
               std::ranges::all_of(rows, [&](const auto &b) { return buttons->contains(b); }) &&
               (!scroll ||
                std::ranges::all_of(scroll->registrations(), [&](const auto &b) { return buttons->contains(b); }));
    }
    bool current() const {
        const auto *active = session->remotePrincipal();
        return active && principal == *active && session->remoteAccessEpoch() == access && attached();
    }
    bool retainedOnLan() const {
        return lanOwner && lanConnection && session->lanConnectionEpoch() == lanConnection &&
               session->retainsLanPage(*lanOwner) && !session->remoteIdentity() && attached();
    }
    bool interactive(bool retainedRow = false) const {
        return started && !failed && !messages->visible() && (current() || (retainedRow && retainedOnLan()));
    }
    void failure(const std::exception &why) {
        if (!failed) error = why.what();
        failed = true;
    }
    void paint(const Line &value) {
        check(SDL_SetRenderClipRect(renderer, nullptr));
        if (!value.shaped) {
            const int x =
                value.bounds.x +
                (value.centered ? value.bounds.w / 2 -
                                      shared->assets->fonts.get(FontRole::Small).layoutLegacy(value.text).width / 2
                                : 0);
            glyphs.drawLegacy(value.text, x, value.bounds.y + (value.centered ? value.bounds.h / 2 + 2 : 10),
                              {255, 255, 255});
        } else {
            const auto &box = *value.shaped;
            check(SDL_SetRenderClipRect(renderer, &value.bounds));
            const auto &text = box.lines.front();
            const int x = value.centered ? value.bounds.x + (value.bounds.w - (text.right - text.left)) / 2 - text.left
                          : text.rightToLeft ? value.bounds.x + value.bounds.w - text.right
                                             : value.bounds.x - text.left;
            const int baseline = value.centered
                                     ? std::clamp(value.bounds.h / 2 + 2, box.above, value.bounds.h - box.below)
                                     : std::max(10, box.above);
            glyphs.drawShaped(text.shaped.runs, x, value.bounds.y + baseline, {255, 255, 255});
        }
    }
    void render(const Page &value, const std::vector<std::shared_ptr<Button>> &rowControls, const ScrollBar *bar,
                ScrollBarView *view) {
        for (const auto &title : titles)
            painter.draw(title);
        for (const auto &[control, caption] : headers) {
            check(SDL_SetRenderClipRect(renderer, nullptr));
            backgrounds.button(control->bounds, buttons->state(control));
            paint(caption);
        }
        check(SDL_SetRenderClipRect(renderer, nullptr));
        const auto background = shared->assets->theme.color("Background").rgb();
        check(SDL_SetRenderDrawColor(renderer, background.r, background.g, background.b, 255));
        const SDL_FRect emptyRows{15, 140, 400, 225};
        check(SDL_RenderFillRect(renderer, &emptyRows));
        for (int i = 0; i < int(value.rows.size()); ++i) {
            const auto &row = value.rows[i];
            const auto &b = rowControls[i]->bounds;
            check(SDL_SetRenderClipRect(renderer, nullptr));
            if (row.target.file) rowBackgrounds[(value.offset + i) % 2].draw(b.x, b.y, ImageDrawMode::Opaque);
            if (buttons->state(rowControls[i]) == ButtonState::Highlighted) {
                check(SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255));
                const SDL_FRect border{float(b.x), float(b.y), float(b.w), float(b.h)};
                check(SDL_RenderRect(renderer, &border));
            }
            for (const auto &cell : row.cells)
                paint(cell);
        }
        check(SDL_SetRenderClipRect(renderer, nullptr));
        closeImages[static_cast<unsigned>(buttons->state(close))]->draw(421, 121, ImageDrawMode::Blend);
        if (bar && view) view->draw(*bar);
    }
    void preflight(const Page &value, const std::vector<std::shared_ptr<Button>> &rowControls, const ScrollBar *bar,
                   ScrollBarView *view) {
        const bool clipped = SDL_RenderClipEnabled(renderer);
        SDL_Rect clip{};
        Uint8 r, g, b, a;
        SDL_BlendMode blend;
        check(SDL_GetRenderClipRect(renderer, &clip));
        check(SDL_GetRenderDrawColor(renderer, &r, &g, &b, &a));
        check(SDL_GetRenderDrawBlendMode(renderer, &blend));
        struct Restore {
            SDL_Renderer *r;
            bool clipped;
            SDL_Rect clip;
            Uint8 red, green, blue, alpha;
            SDL_BlendMode blend;
            ~Restore() {
                SDL_SetRenderClipRect(r, clipped ? &clip : nullptr);
                SDL_SetRenderDrawColor(r, red, green, blue, alpha);
                SDL_SetRenderDrawBlendMode(r, blend);
            }
        } restore{renderer, clipped, clip, r, g, b, a, blend};
        render(value, rowControls, bar, view);
    }
    void action(const std::shared_ptr<Button> &control, Button::Callback callback, bool retainedRow = false) {
        control->on(PointerAction::Up, std::move(callback));
        control->on(PointerAction::Down, [weak = self, retainedRow](Button &button) {
            if (auto s = weak.lock(); s && s->interactive(retainedRow)) s->buttons->press(s->buttons->get(button.id()));
        });
        control->on(PointerAction::Move, [weak = self, retainedRow](Button &button) {
            if (auto s = weak.lock(); s && s->interactive(retainedRow))
                s->buttons->hover(s->buttons->get(button.id()), s->now);
        });
    }
    std::unique_ptr<Page> prepare(FileBank bank, int offset) {
        auto next = std::make_unique<Page>(Page{std::move(bank), 0, 0, {}});
        const auto all = fileServerRows(next->bank);
        next->count = static_cast<int>(all.size());
        next->offset = std::clamp(offset, 0, std::max(0, next->count - visibleRows));
        for (int i = 0; i < visibleRows && next->offset + i < next->count; ++i) {
            const auto target = all[next->offset + i];
            const int y = 140 + 15 * i;
            const auto *file = target.file ? next->bank.find(*target.file) : nullptr;
            auto name = catalog("free-space");
            if (file) {
                constexpr std::array names{"Uplink test data", "Random file", "Sample program"};
                constexpr std::array keys{"name.test-data", "name.random-file", "name.sample-program"};
                const auto alias = std::ranges::find(names, file->data.title);
                if (kind == RemoteComputerKind::TestMachine && alias != names.end()) name = catalog(keys[alias - names.begin()]);
                else name.message.text = file->data.title;
            }
            auto encrypted = catalog("level", {{"level", std::int64_t(file ? file->data.encrypted : 0)}});
            auto compressed = catalog("level", {{"level", std::int64_t(file ? file->data.compressed : 0)}});
            if (!file || !file->data.encrypted) encrypted.message.text.clear();
            if (!file || !file->data.compressed) compressed.message.text.clear();
            next->rows.push_back({target,
                                  {line(name, {15, y, 144, 14}),
                                   line(catalog("size", {{"size", std::int64_t(target.size)}}), {165, y, 96, 14}),
                                   line(encrypted, {265, y, 76, 14}), line(compressed, {345, y, 70, 14})}});
        }
        return next;
    }
    void prepareScrollImages() {
        if (!scrollImages) {
            auto images = std::make_shared<ScrollBarImages>();
            constexpr std::array suffixes{".tif", "_h.tif", "_c.tif"};
            for (unsigned i = 0; i < 3; ++i) {
                const auto up = "graphics/up" + std::string(suffixes[i]),
                           down = "graphics/down" + std::string(suffixes[i]);
                images->up[i] = std::make_shared<Image>(decodeTiff(shared->resources->read(up), up));
                images->down[i] = std::make_shared<Image>(decodeTiff(shared->resources->read(down), down));
            }
            scrollImages = std::move(images);
        }
    }
    void rebuild(int offset, const FileBank *preview = nullptr, const std::function<void()> &beforePublish = {}) {
        if (generation == UINT64_MAX) throw std::runtime_error("File-server row generation exhausted");
        const auto token = generation + 1;
        auto next = prepare(preview ? *preview : bank(), offset);
        auto removed = rows;
        if (scroll) removed.insert(removed.end(), scroll->registrations().begin(), scroll->registrations().end());
        ButtonManager::Replacement replacement(*buttons, removed);
        std::vector<std::shared_ptr<Button>> added;
        const auto tooltip = catalog("row.tooltip").message.text;
        buttons->validateTooltip(tooltip);
        for (int i = 0; i < visibleRows; ++i) {
            auto control = buttons->add("fileserverscreen_file " + std::to_string(i), {15, 140 + 15 * i, 400, 14});
            control->tooltip = tooltip;
            if (i < int(next->rows.size())) {
                const auto &row = next->rows[i];
                control->caption = row.cells[0].text + "    " + row.cells[1].text + "    " + row.cells[2].text +
                                   "    " + row.cells[3].text;
            }
            action(control, [weak = self, i, token](Button &) {
                if (auto s = weak.lock()) s->click(i, token);
            }, true);
            added.push_back(std::move(control));
        }
        std::unique_ptr<ScrollBar> nextScroll;
        std::unique_ptr<ScrollBarView> nextView;
        preparing = true;
        struct Preparing {
            bool &value;
            ~Preparing() { value = false; }
        } preparingScope{preparing};
        if (next->count >= visibleRows) {
            prepareScrollImages();
            nextScroll = std::make_unique<ScrollBar>(
                *buttons, "fileserverscreen_scroll", SDL_Rect{420, 140, 15, 225}, visibleRows, scrollImages,
                [weak = self, token](int index) {
                    if (auto s = weak.lock(); s && !s->preparing && token == s->generation && s->interactive()) {
                        try {
                            s->rebuild(index);
                        } catch (const std::exception &why) {
                            s->failure(why);
                        }
                    }
                });
            nextScroll->setNumItems(next->count);
            nextScroll->setIndex(next->offset);
            nextView = std::make_unique<ScrollBarView>(*renderer, shared->assets->theme, *nextScroll);
        }
        preflight(*next, added, nextScroll.get(), nextView.get());
        if (beforePublish) beforePublish();
        replacement.commit(ButtonManager::Replacement::Interaction::Retain);
        rows = std::move(added);
        scrollView = std::move(nextView);
        scroll = std::move(nextScroll);
        page = std::move(next);
        generation = token;
    }
    void click(int index, std::uint64_t token) {
        if (!interactive(true) || token != generation) return;
        try {
            const bool changed = bank() != page->bank;
            std::optional<FileSelection> selection;
            if (!changed && index < int(page->rows.size())) {
                const auto &row = page->rows[index];
                const auto &bounds = rows[index]->bounds;
                selection =
                    FileSelection{row.target.file, row.target.memoryStart, FileTargetPosition{bounds.x, bounds.y, bounds.h},
                                  page->offset + index};
            }
            auto pending = session->prepareRemoteFileTarget(selection, current() ? std::nullopt : lanOwner);
            if (pending.outcome() == FileTargetOutcome::FirewallDenied)
                controls.showError(catalog("denied.title"), catalog("denied.body"), now);
            else if (changed) rebuild(page->offset);
            else if (const auto *after = pending.bankAfter()) {
                auto candidate = prepare(*after, page->offset);
                if (candidate->count >= visibleRows) prepareScrollImages();
                preflight(*candidate, rows, scroll.get(), scrollView.get());
            } else preflight(*page, rows, scroll.get(), scrollView.get());
            session->commitFileTarget(pending);
        } catch (const std::exception &why) {
            failure(why);
        }
    }
};
FileServerPage::FileServerPage(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons,
                               MessageBox &messages, GameSession &session, std::uint32_t now, const SessionAuthentication *pending,
                               const RetainedLanMenuChoice *choice)
    : _state(std::make_shared<State>(renderer, shared, buttons, messages, session, now, pending, choice)) {
    auto &s = *_state;
    s.self = _state;
    ButtonManager::Replacement replacement(buttons, std::span<const std::shared_ptr<Button>>{});
    constexpr std::array titleIds{"fileserverscreen_maintitle", "fileserverscreen_subtitle"};
    constexpr std::array titleKeys{"title", "subtitle"};
    constexpr std::array titleBounds{SDL_Rect{80, 60, 350, 25}, SDL_Rect{80, 80, 350, 20}};
    for (unsigned i = 0; i < 2; ++i) {
        auto control = s.controls.add(titleIds[i], titleBounds[i]);
        const auto label = s.kind == RemoteComputerKind::PlotPersonal
            ? (i ? shared.content->catalogs().lookup(shared.locale, "org.hackerelite.base:public-service.plot-personal.topic.files.title")
                 : shared.content->catalogs().format(shared.locale, "org.hackerelite.base:public-service.plot-personal.title", {{"owner", s.company}}))
            : s.kind == RemoteComputerKind::Uplink
            ? shared.content->catalogs().lookup(shared.locale,
                i ? "org.hackerelite.base:remote.files.subtitle" : "org.hackerelite.base:remote.internal.title")
            : s.kind == RemoteComputerKind::LanMainServer
            ? shared.content->catalogs().lookup(shared.locale,
                i ? "org.hackerelite.base:remote.company.files.subtitle" : "org.hackerelite.base:remote.lan-main-server.title")
            : s.kind == RemoteComputerKind::CompanyInternal || s.kind == RemoteComputerKind::FileServer || s.kind == RemoteComputerKind::Mainframe
            ? (i ? shared.content->catalogs().lookup(shared.locale, s.kind == RemoteComputerKind::FileServer ?
                    "org.hackerelite.base:remote.files.subtitle" : "org.hackerelite.base:remote.company.files.subtitle")
                 : shared.content->catalogs().format(shared.locale, "org.hackerelite.base:remote.company.title", {{"company", s.company}}))
            : s.catalog(titleKeys[i]);
        control->caption = label.message.text;
        s.titles[i] = prepareRemoteText(shared.data, shared.assets->fonts, label,
                                        i ? RemoteTextStyle::Subtitle : RemoteTextStyle::Title, titleBounds[i],
                                        !shared.localized && shared.locale == "en");
        for (auto action : {PointerAction::Move, PointerAction::Down, PointerAction::Up})
            control->on(action, {});
    }
    constexpr std::array ids{"fileserverscreen_filenametitle", "fileserverscreen_sizetitle",
                             "fileserverscreen_encryption", "fileserverscreen_compression"};
    constexpr std::array keys{"header.filename", "header.size", "header.encryption", "header.compression"};
    constexpr std::array boxes{SDL_Rect{15, 120, 144, 15}, SDL_Rect{162, 120, 96, 15}, SDL_Rect{261, 120, 76, 15},
                               SDL_Rect{340, 120, 75, 15}};
    for (unsigned i = 0; i < 4; ++i) {
        auto control = s.controls.add(ids[i], boxes[i]);
        auto label = s.catalog(keys[i]);
        control->caption = label.message.text;
        s.headers.emplace_back(control, s.line(label, boxes[i], true));
        s.action(control, {});
    }
    s.close = s.controls.add("fileserverscreen_click " +
        std::to_string(s.kind == RemoteComputerKind::FileServer ? -1 :
            (s.kind == RemoteComputerKind::Mainframe || s.kind == RemoteComputerKind::LanMainServer) ? 3 :
            s.kind == RemoteComputerKind::CompanyInternal ? 1 : 2) + " " + s.route.back(), {421, 121, 13, 13});
    s.close->tooltip = s.catalog("close.tooltip").message.text;
    buttons.validateTooltip(s.close->tooltip);
    s.action(s.close, [weak = s.self](Button &) {
        if (auto s = weak.lock(); s && s->started && (s->current() || s->retainedOnLan()) && !s->messages->visible() &&
            s->kind != RemoteComputerKind::FileServer) s->returning = true;
    });
    constexpr std::array suffixes{".tif", "_h.tif", "_c.tif"};
    for (unsigned i = 0; i < 3; ++i) {
        const auto member = "graphics/close" + std::string(suffixes[i]);
        s.closeImages[i] = std::make_unique<ImageTexture>(renderer, decodeTiff(shared.resources->read(member), member));
    }
    s.rebuild(0);
    replacement.commit(ButtonManager::Replacement::Interaction::Retain);
}
FileServerPage::~FileServerPage() = default;
void FileServerPage::start() noexcept { _state->started = true; }
bool FileServerPage::event(const SDL_Event &event, std::uint32_t now) {
    auto &s = *_state;
    s.now = now;
    if (!s.started || !s.current() || s.messages->visible()) return false;
    if (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_ESCAPE &&
        event.key.windowID == SDL_GetWindowID(SDL_GetRenderWindow(s.renderer))) {
        if (s.kind != RemoteComputerKind::FileServer) s.returning = true;
        return true;
    }
    if (s.scroll) s.scroll->event(*s.renderer, event);
    return false;
}
void FileServerPage::publishWorld(const SessionState &preview, const std::function<void()> &publish) {
    auto &s = *_state;
    if (s.retainedOnLan()) return publish();
    const auto *host = preview.connected && !preview.route.empty() ? preview.findHost(preview.computerAddressAt(preview.route.back())) : nullptr;
    if (!s.current() || s.failed || !host || !host->files)
        throw std::logic_error("World update has a stale file-server page");
    if (*host->files != s.page->bank) s.rebuild(s.page->offset, &*host->files, publish);
    else publish();
}
void FileServerPage::publishFileBank(std::string_view address, const FileBank &preview,
                                     const std::function<void()> &publish) {
    auto &s = *_state;
    if (s.retainedOnLan()) return publish();
    if (!s.current() || s.failed) throw std::logic_error("File update has a stale file-server page");
    const auto &state = *s.session->state();
    if (address == state.computerAddressAt(state.route.back()) && preview != s.page->bank)
        s.rebuild(s.page->offset, &preview, publish);
    else publish();
}
void FileServerPage::update(std::uint32_t now) {
    auto &s = *_state;
    s.now = now;
    if (!s.started || s.failed || !s.current()) return;
    try {
        if (s.bank() != s.page->bank) s.rebuild(s.page->offset);
    } catch (const std::exception &why) {
        s.failure(why);
    }
}
void FileServerPage::draw() {
    auto &s = *_state;
    if (!s.started || s.current() || s.retainedOnLan())
        s.preflight(*s.page, s.rows, s.scroll.get(), s.scrollView.get());
}
bool FileServerPage::takeMenuRequest() {
    auto &s = *_state;
    return std::exchange(s.returning, false) && (s.current() || s.retainedOnLan());
}
std::optional<std::string> FileServerPage::takeError() { return std::exchange(_state->error, {}); }
std::vector<std::shared_ptr<Button>> FileServerPage::registrations() const {
    auto result = _state->controls.registrations();
    result.insert(result.end(), _state->rows.begin(), _state->rows.end());
    if (_state->scroll) {
        const auto &bar = _state->scroll->registrations();
        result.insert(result.end(), bar.begin(), bar.end());
    }
    return result;
}
} // namespace HackerElite
