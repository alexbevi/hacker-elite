// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/log_screen_page.h"
#include "app/remote_computer.h"
#include "debug/log.h"
#include "game/game_date_text.h"
#include "ui/access_log_rows.h"
#include "ui/public_server_controls.h"
#include "ui/remote_text.h"
#include "ui/scroll_bar.h"
#include <algorithm>
#include <array>
#include <utility>

namespace HackerElite {
namespace {
constexpr int visibleRows = 15;
constexpr std::string_view prefix = "org.hackerelite.base:remote.logs.";
using LogData = std::variant<AccessLogBank, SessionAccountLogBank>;
void check(bool value) { if (!value) throw std::runtime_error(SDL_GetError()); }
struct LogPage {
    LogData logs;
    AccessLogSpan span;
    int base = -1, index = 0;
    std::array<std::optional<std::array<RemoteText, 2>>, visibleRows> rows;
};
} // namespace
struct LogScreenPage::State {
    SDL_Renderer *renderer;
    const CatalogLoginData *shared;
    GameSession *session;
    ButtonManager *buttons;
    MessageBox *messages;
    PublicServerControls controls;
    RemoteTextPainter painter;
    ButtonBackgrounds backgrounds;
    std::array<ImageTexture, 2> rowBackgrounds;
    std::array<std::unique_ptr<ImageTexture>, 3> closeImages;
    std::shared_ptr<const ScrollBarImages> scrollImages;
    std::weak_ptr<State> self;
    std::array<RemoteText, 2> titles;
    std::array<RemoteText, 2> headings;
    std::vector<std::shared_ptr<Button>> rows, headerControls;
    std::shared_ptr<Button> close;
    std::unique_ptr<ScrollBar> scroll;
    std::unique_ptr<ScrollBarView> scrollView;
    std::unique_ptr<LogPage> page;
    std::string address, title;
    std::optional<FinancialAccountReference> account;
    std::optional<LogData> initialLogs;
    std::vector<std::string> route;
    AgentRegistration registration;
    std::optional<RemotePrincipal> principal;
    std::uint64_t revision, access;
    std::optional<std::uint64_t> lanConnection;
    std::optional<std::uint32_t> lanOwner;
    bool lanLogServer;
    std::uint32_t now;
    bool started = false, failed = false, returning = false, preparing = false;
    std::optional<std::string> error;

    State(SDL_Renderer &r, const CatalogLoginData &s, ButtonManager &b, MessageBox &m, GameSession &game,
          std::uint32_t time, LogScreenSource source, const SessionAuthentication *pending,
          const RetainedLanMenuChoice *choice)
        : renderer(&r), shared(&s), session(&game), buttons(&b), messages(&m),
          controls(s.data, s.content->catalogs(), s.assets->fonts, s.locale, s.localized, {&b, &m}),
          painter(r, s.assets->fonts, s.assets->theme), backgrounds(r, s.assets->theme),
          rowBackgrounds{{
              {r, makeButtonBackground(400, 14, {8.f/255,20.f/255,0}, {8.f/255,20.f/255,80.f/255})},
              {r, makeButtonBackground(400, 14, {8.f/255,20.f/255,80.f/255}, {8.f/255,20.f/255,0})}}},
          revision(game.revision()), access(game.remoteAccessEpoch()), lanConnection(game.lanConnectionEpoch()),
          lanLogServer(source == LogScreenSource::Computer && game.lanLogServerPage()),
          now(time) {
        if (!game.usesGameplay(*s.content)) throw std::logic_error("Logs require the active content selection");
        if (source == LogScreenSource::BankStatement) {
            if (choice) throw std::logic_error("A retained LAN menu cannot open a bank statement");
            auto snapshot = game.remoteBankStatement();
            if (!snapshot) throw std::logic_error("Statement requires an authenticated account");
            address = snapshot->reference.bank; title = std::move(snapshot->company);
            account = snapshot->reference; initialLogs = std::move(snapshot->logs);
        } else {
            const auto *owner = lanLogServer ? game.lanLogServerPage() : game.lanMainServerPage();
            if (owner) lanOwner = owner->id;
            auto snapshot = game.remoteComputerLogs(pending, choice);
            if (!snapshot) throw std::logic_error("Logs require an authenticated computer bank");
            address = std::move(snapshot->address); title = std::move(snapshot->title);
            const auto kind = connectedRemoteComputerKind(game, *game.state());
            if (kind == RemoteComputerKind::CompanyInternal || kind == RemoteComputerKind::Mainframe)
                title = game.state()->findComputer(address)->company;
            else if (kind == RemoteComputerKind::Uplink)
                title = s.content->catalogs().lookup(s.locale, "org.hackerelite.base:remote.internal.title").message.text;
            initialLogs = std::move(snapshot->logs);
        }
        const auto *active = pending ? &pending->principal() : game.remotePrincipal();
        if (active) principal = *active;
        else if (!choice) throw std::logic_error("Logs require a current authenticated principal");
        route = game.state()->route; registration = game.state()->profile.registration;
    }
    ~State() { for (const auto &row : rows) buttons->remove(row); }
    CatalogSelection catalog(std::string_view key, const MessageArguments &arguments = {}) const {
        const auto id = std::string(prefix) + std::string(key);
        return arguments.empty() ? shared->content->catalogs().lookup(shared->locale, id)
            : shared->content->catalogs().format(shared->locale, id, arguments);
    }
    RemoteText text(CatalogSelection value, RemoteTextStyle style, SDL_Rect bounds) const {
        if (style == RemoteTextStyle::Button && value.message.text.find_first_of("\r\n\v\f") != std::string::npos)
            throw std::runtime_error("Log headings require one line");
        return prepareRemoteText(shared->data, shared->assets->fonts, value, style, bounds,
                                 !shared->localized && shared->locale == "en");
    }
    bool attached() const {
        const auto *state = session->state();
        const auto owned = [&](const auto &list) {
            return std::ranges::all_of(list, [&](const auto &b) { return buttons->contains(b); });
        };
        return state && state->bootComplete && state->connected && state->route == route &&
            state->profile.registration == registration && session->revision() == revision &&
            owned(controls.registrations()) && owned(rows) && (!scroll || owned(scroll->registrations()));
    }
    bool current() const {
        const auto *identity = session->remotePrincipal();
        return identity && principal == *identity && session->remoteAccessEpoch() == access && attached();
    }
    bool retainedOnLan() const {
        return lanOwner && lanConnection && session->lanConnectionEpoch() == lanConnection &&
               session->retainsLanPage(*lanOwner) && !session->remoteIdentity() && attached();
    }
    bool interactive() const { return started && !failed && !messages->visible() && (current() || retainedOnLan()); }
    void failure(const std::exception &why) { if (!failed) error = why.what(); failed = true; }
    void pick(int row) {
        if (!interactive()) return;
        try {
            const LogBankReference reference=account ? LogBankReference(*account) : LogBankReference(ComputerLogReference{address});
            const auto &bounds=rows[row]->bounds;
            auto pending=session->prepareRemoteLogTarget(reference,{page->base-row,LogTargetPosition{bounds.x,bounds.y}},
                                                        current() ? std::nullopt : lanOwner);
            if (pending.outcome()==LogTargetOutcome::ProxyDenied || pending.outcome()==LogTargetOutcome::UnsupportedBank)
                controls.showError(catalog("denied.title"),catalog(pending.outcome()==LogTargetOutcome::ProxyDenied ? "denied.body" : "unsupported.body"),now);
            const auto publish=[&] { session->commitLogTarget(pending); };
            if (const auto *after=pending.stateAfter()) {
                auto data=preview(*after);
                if (data!=page->logs) rebuild(std::move(data),{},publish);
                else { preflight(*page,rows,scroll.get(),scrollView.get()); publish(); }
            } else { preflight(*page,rows,scroll.get(),scrollView.get()); publish(); }
        } catch (const std::exception &why) { failure(why); }
    }
    void action(const std::shared_ptr<Button> &control, Button::Callback callback) {
        control->on(PointerAction::Up, std::move(callback));
        control->on(PointerAction::Down, [weak=self](Button &b) {
            if (auto s=weak.lock(); s && s->interactive()) s->buttons->press(s->buttons->get(b.id()));
        });
        control->on(PointerAction::Move, [weak=self](Button &b) {
            if (auto s=weak.lock(); s && s->interactive()) s->buttons->hover(s->buttons->get(b.id()),s->now);
        });
    }
    LogData read() const {
        if (retainedOnLan()) return preview(*session->state());
        if (account) {
            auto snapshot = session->remoteBankStatement();
            if (!snapshot || snapshot->reference != *account)
                throw std::logic_error("Statement lost its captured account authority");
            return std::move(snapshot->logs);
        }
        auto snapshot = session->remoteComputerLogs();
        if (!snapshot || snapshot->address != address)
            throw std::logic_error("Logs lost their captured computer authority");
        return std::move(snapshot->logs);
    }
    LogData preview(const SessionState &model) const {
        if (account) {
            const auto *bank = model.findFinancialBank(account->bank);
            const auto *entry = bank ? bank->find(account->number) : nullptr;
            if (!entry || !model.financialAccount(*account))
                throw std::logic_error("World publication lost its statement account");
            if (const auto *owned = std::get_if<OwnedFinancialAccount>(&entry->value)) return owned->logs;
            if (const auto *player = std::get_if<PlayerFinancialAccount>(&entry->value)) return player->logs;
            return model.account.logs;
        }
        const auto *computer = model.findComputer(address);
        if (!computer || !computer->logs) throw std::logic_error("World publication lost its computer logs");
        return *computer->logs;
    }
    std::optional<AccessLog> row(const LogData &data, int slot) const {
        if (slot < 0) return {};
        if (const auto *bank = std::get_if<AccessLogBank>(&data))
            return slot < static_cast<int>(bank->entries().size()) ? bank->entries()[slot].visible : std::nullopt;
        const auto &entries = std::get<SessionAccountLogBank>(data).entries();
        if (slot >= static_cast<int>(entries.size()) || !entries[slot].visible) return {};
        const auto &value = *entries[slot].visible;
        if (const auto *raw = std::get_if<AccessLog>(&value)) return *raw;
        const auto &recipe = std::get<SessionAccountLog>(value);
        // The saved recipe supplies data1; the shared row adds the From wrapper.
        return AccessLog{recipe.date, recipe.source, recipe.owner, recipe.type, recipe.suspicious,
                         {formatSessionText(*shared->content, shared->locale, recipe.description), {}, {}}};
    }
    std::unique_ptr<LogPage> prepare(LogData data, std::optional<int> selected) const {
        auto next = std::make_unique<LogPage>();
        next->logs = std::move(data);
        next->span = std::visit([](const auto &bank) { return accessLogSpan(bank); }, next->logs);
        const int maximum = std::max(0, next->span.count() - visibleRows);
        if (selected) {
            next->index = std::clamp(*selected, 0, maximum); next->base = next->span.last - next->index;
        } else if (page && page->span.count() == next->span.count()) {
            next->index = page->index; next->base = page->base;
        } else if (page && scroll && next->span.count() >= visibleRows) {
            next->index = std::min(page->index, maximum);
            next->base = page->index > maximum ? next->span.last - next->index : std::min(page->base, next->span.last);
        } else next->base = next->span.last;
        for (int row = 0; row < visibleRows; ++row) {
            const int slot = next->base - row;
            const auto visible = this->row(next->logs, slot);
            if (!visible) continue;
            const auto &log = *visible;
            const int y = 140 + 15*row;
            next->rows[row] = std::array{
                text(formatGameDate(shared->content->catalogs(), shared->locale, GameDate(log.date)).shortText,
                     RemoteTextStyle::ClippedText, {15,y,96,14}),
                text(accessLogDescription(shared->content->catalogs(), shared->locale, log),
                     RemoteTextStyle::ClippedText, {105,y,310,14})};
        }
        return next;
    }
    void render(const LogPage &value, const std::vector<std::shared_ptr<Button>> &rowControls,
                const ScrollBar *bar, ScrollBarView *view) {
        for (const auto &title : titles) painter.draw(title);
        for (unsigned i=0; i<2; ++i) {
            check(SDL_SetRenderClipRect(renderer,nullptr));
            backgrounds.button(headerControls[i]->bounds, buttons->state(headerControls[i])); painter.draw(headings[i]);
        }
        const auto color = shared->assets->theme.color("Background").rgb();
        for (int row=0; row<visibleRows; ++row) {
            const auto &bounds = rowControls[row]->bounds; check(SDL_SetRenderClipRect(renderer,nullptr));
            if (value.rows[row]) {
                rowBackgrounds[(value.base-row)&1].draw(bounds.x,bounds.y,ImageDrawMode::Opaque);
                for (const auto &cell : *value.rows[row]) painter.draw(cell);
                if (buttons->state(rowControls[row]) == ButtonState::Highlighted) {
                    check(SDL_SetRenderClipRect(renderer,nullptr)); check(SDL_SetRenderDrawColor(renderer,255,255,255,255));
                    const SDL_FRect border{float(bounds.x),float(bounds.y),float(bounds.w),float(bounds.h)};
                    check(SDL_RenderRect(renderer,&border));
                }
            } else {
                check(SDL_SetRenderDrawColor(renderer,color.r,color.g,color.b,255));
                const SDL_FRect blank{float(bounds.x),float(bounds.y),float(bounds.w),float(bounds.h)};
                check(SDL_RenderFillRect(renderer,&blank));
            }
        }
        check(SDL_SetRenderClipRect(renderer,nullptr));
        closeImages[static_cast<unsigned>(buttons->state(close))]->draw(421,121,ImageDrawMode::Blend);
        if (bar && view) view->draw(*bar);
    }
    void preflight(const LogPage &value, const std::vector<std::shared_ptr<Button>> &rowControls,
                   const ScrollBar *bar, ScrollBarView *view) {
        struct Restore {
            SDL_Renderer *renderer; bool clipped; SDL_Rect clip; Uint8 r,g,b,a; SDL_BlendMode blend;
            ~Restore() { SDL_SetRenderClipRect(renderer,clipped?&clip:nullptr); SDL_SetRenderDrawColor(renderer,r,g,b,a);
                         SDL_SetRenderDrawBlendMode(renderer,blend); }
        } restore{renderer,SDL_RenderClipEnabled(renderer),{},{},{},{},{},{}};
        check(SDL_GetRenderClipRect(renderer,&restore.clip));
        check(SDL_GetRenderDrawColor(renderer,&restore.r,&restore.g,&restore.b,&restore.a));
        check(SDL_GetRenderDrawBlendMode(renderer,&restore.blend));
        render(value,rowControls,bar,view);
    }
    void prepareImages() {
        if (scrollImages) return;
        auto images = std::make_shared<ScrollBarImages>();
        constexpr std::array suffixes{".tif","_h.tif","_c.tif"};
        for (unsigned i=0; i<3; ++i) {
            const auto up="graphics/up"+std::string(suffixes[i]), down="graphics/down"+std::string(suffixes[i]);
            images->up[i]=std::make_shared<Image>(decodeTiff(shared->resources->read(up),up));
            images->down[i]=std::make_shared<Image>(decodeTiff(shared->resources->read(down),down));
        }
        scrollImages=std::move(images);
    }
    void rebuild(LogData data, std::optional<int> selected = {}, const std::function<void()> &publish = {}) {
        auto next = prepare(std::move(data),selected);
        std::array<std::string,visibleRows> captions;
        for (int row=0; row<visibleRows; ++row)
            if (next->rows[row]) captions[row]=(*next->rows[row])[0].text+"    "+(*next->rows[row])[1].text;
        const bool needsScroll = next->span.count() >= visibleRows;
        std::vector<std::shared_ptr<Button>> removed;
        if (scroll && !needsScroll) removed=scroll->registrations();
        ButtonManager::Replacement replacement(*buttons,removed);
        preparing=true;
        struct Preparing { bool &value; ~Preparing() { value=false; } } scope{preparing};
        std::unique_ptr<ScrollBar> nextScroll; std::unique_ptr<ScrollBarView> nextView;
        if (needsScroll && !scroll) {
            prepareImages();
            nextScroll=std::make_unique<ScrollBar>(*buttons,"logscreen_scroll",SDL_Rect{420,140,15,225},visibleRows,scrollImages,
                [weak=self](int index) {
                    if (auto s=weak.lock(); s && !s->preparing && s->interactive()) {
                        try { s->rebuild(s->page->logs,index); } catch (const std::exception &why) { s->failure(why); }
                    }
                },ScrollBarText{catalog("scroll.up").message.text,catalog("scroll.track").message.text,catalog("scroll.down").message.text});
            nextScroll->setNumItems(next->span.count()); nextScroll->setIndex(next->index);
            nextView=std::make_unique<ScrollBarView>(*renderer,shared->assets->theme,*nextScroll);
        }
        preflight(*next,rows,needsScroll ? (scroll?scroll.get():nextScroll.get()) : nullptr,
                  needsScroll ? (scrollView?scrollView.get():nextView.get()) : nullptr);
        if (publish) publish();
        for (int row=0; row<visibleRows; ++row) rows[row]->caption.swap(captions[row]);
        page=std::move(next);
        if (!needsScroll) { scrollView.reset(); scroll.reset(); }
        else if (nextScroll) { scrollView=std::move(nextView); scroll=std::move(nextScroll); }
        else {
            // Validated scalar changes retain the native thumb grab and controls.
            scroll->setNumItems(page->span.count()); scroll->setIndex(page->index);
        }
        replacement.commit(ButtonManager::Replacement::Interaction::Retain);
    }
};
LogScreenPage::LogScreenPage(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons,
                           MessageBox &messages, GameSession &session, std::uint32_t now, LogScreenSource source,
                           const SessionAuthentication *pending, const RetainedLanMenuChoice *choice)
    : _state(std::make_shared<State>(renderer,shared,buttons,messages,session,now,source,pending,choice)) {
    auto &s=*_state; s.self=_state;
    ButtonManager::Replacement replacement(buttons,std::span<const std::shared_ptr<Button>>{});
    const auto &snapshot=*session.state();
    const bool interNic=!s.account && snapshot.initializedWorld &&
        snapshot.initializedWorld->role(s.address)==InitializedComputerRole::InterNic;
    constexpr std::array ids{"logscreen_maintitle","logscreen_subtitle"};
    constexpr std::array boxes{SDL_Rect{80,60,350,25},SDL_Rect{80,80,350,20}};
    for (unsigned i=0; i<2; ++i) {
        auto control=s.controls.add(ids[i],boxes[i]);
        const auto label = !i && s.lanLogServer
            ? shared.content->catalogs().lookup(shared.locale, "org.hackerelite.base:remote.lan-log-server.title")
            : !i && !s.account && session.lanMainServerPage()
            ? shared.content->catalogs().lookup(shared.locale, "org.hackerelite.base:remote.lan-main-server.logs.title")
            : i?(interNic?shared.content->catalogs().lookup(shared.locale,
            "org.hackerelite.base:public-service.internic.logs.subtitle"):s.catalog(s.account?"statement.subtitle":"subtitle")):
            s.catalog("title",{{"name",s.title}});
        control->caption=label.message.text;
        s.titles[i]=s.text(label,i?RemoteTextStyle::Subtitle:RemoteTextStyle::Title,boxes[i]);
    }
    constexpr std::array headerIds{"logscreen_datetitle","logscreen_actiontitle"};
    constexpr std::array headerKeys{"header.date","header.action"};
    constexpr std::array headerBoxes{SDL_Rect{15,120,96,15},SDL_Rect{115,120,300,15}};
    for (unsigned i=0; i<2; ++i) {
        auto control=s.controls.add(headerIds[i],headerBoxes[i]); const auto label=s.catalog(headerKeys[i]);
        control->caption=label.message.text; s.headings[i]=s.text(label,RemoteTextStyle::Button,headerBoxes[i]);
        s.action(control,{});
        s.headerControls.push_back(std::move(control));
    }
    s.close=s.controls.add("logscreen_close",{421,121,13,13});
    s.close->tooltip=s.catalog("close.tooltip").message.text; buttons.validateTooltip(s.close->tooltip);
    if (!s.lanLogServer)
        s.action(s.close,[weak=s.self](Button &) {
            if (auto s=weak.lock(); s && s->started && !s->failed && !s->messages->visible() &&
                (s->current() || (s->retainedOnLan() && s->session->lanMainServerPage()))) s->returning=true;
        });
    constexpr std::array suffixes{".tif","_h.tif","_c.tif"};
    for (unsigned i=0; i<3; ++i) {
        const auto path="graphics/close"+std::string(suffixes[i]);
        s.closeImages[i]=std::make_unique<ImageTexture>(renderer,decodeTiff(shared.resources->read(path),path));
    }
    for (int row=0; row<visibleRows; ++row) {
        auto control=buttons.add("logscreen_log "+std::to_string(row),{15,140+15*row,400,14});
        control->tooltip=s.catalog("row.tooltip").message.text; buttons.validateTooltip(control->tooltip);
        s.action(control,[weak=s.self,row](Button &) {
            if (auto s=weak.lock()) s->pick(row);
        });
        s.rows.push_back(std::move(control));
    }
    s.rebuild(std::move(*s.initialLogs)); s.initialLogs.reset();
    replacement.commit(ButtonManager::Replacement::Interaction::Retain);
}
LogScreenPage::~LogScreenPage() = default;
void LogScreenPage::start() noexcept {
    _state->access = _state->session->remoteAccessEpoch();
    _state->started = true;
}
bool LogScreenPage::event(const SDL_Event &event, std::uint32_t now) {
    auto &s=*_state; s.now=now;
    if (!s.interactive()) return false;
    if (event.type==SDL_EVENT_KEY_DOWN && event.key.key==SDLK_ESCAPE &&
        event.key.windowID==SDL_GetWindowID(SDL_GetRenderWindow(s.renderer))) {
        if (s.current() && !s.lanLogServer) s.returning = true;
        return true;
    }
    if (s.scroll) s.scroll->event(*s.renderer,event);
    return false;
}
void LogScreenPage::update(std::uint32_t now) {
    auto &s=*_state; s.now=now;
    if (!s.started || s.failed || (!s.current() && !s.retainedOnLan())) return;
    try {
        auto data=s.read();
        if (data!=s.page->logs) s.rebuild(std::move(data));
    } catch (const std::exception &why) { s.failure(why); }
}
void LogScreenPage::publishWorld(const SessionState &preview, const std::function<void()> &publish) {
    auto &s=*_state;
    if ((!s.current() && !s.retainedOnLan()) || s.failed || !preview.connected || preview.route!=s.route)
        throw std::logic_error("World publication has stale Logs");
    auto data=s.preview(preview);
    if (data!=s.page->logs) s.rebuild(std::move(data),{},publish); else publish();
}
void LogScreenPage::draw() {
    auto &s=*_state;
    if (s.current() || s.retainedOnLan()) s.preflight(*s.page,s.rows,s.scroll.get(),s.scrollView.get());
}
bool LogScreenPage::takeMenuRequest() { return std::exchange(_state->returning,false); }
bool LogScreenPage::isStatement() const noexcept { return _state->account.has_value(); }
std::optional<std::string> LogScreenPage::takeError() { return std::exchange(_state->error,{}); }
std::vector<std::shared_ptr<Button>> LogScreenPage::registrations() const {
    auto result=_state->controls.registrations(); result.insert(result.end(),_state->rows.begin(),_state->rows.end());
    if (_state->scroll) { const auto &bar=_state->scroll->registrations(); result.insert(result.end(),bar.begin(),bar.end()); }
    return result;
}
} // namespace HackerElite
