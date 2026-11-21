// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/host_record_page.h"
#include "ui/remote_text.h"
#include <algorithm>
#include <array>
#include <utility>

namespace HackerElite {
namespace {
struct DrawState {
    SDL_Renderer &renderer;
    SDL_Rect clip;
    bool clipped;
    explicit DrawState(SDL_Renderer &r) : renderer(r), clipped(SDL_RenderClipEnabled(&r)) {
        if (!SDL_GetRenderClipRect(&r,&clip)) throw std::runtime_error(SDL_GetError());
    }
    DrawState(const DrawState &) = delete;
    DrawState &operator=(const DrawState &) = delete;
    ~DrawState() { SDL_SetRenderClipRect(&renderer,clipped ? &clip : nullptr); }
};
} // namespace
struct HostRecordPage::State {
    SDL_Renderer &renderer;
    const CatalogLoginData &shared;
    ButtonManager &buttons;
    GameSession &session;
    PublicServerControls controls;
    RemoteTextPainter painter;
    ButtonBackgrounds backgrounds;
    std::weak_ptr<State> self;
    HostRecordView view;
    std::vector<RemoteText> fixed, cells;
    std::vector<std::shared_ptr<Button>> fields;
    Rgb background, border;
    std::vector<std::string> route;
    RemotePrincipal principal;
    std::uint64_t revision, access;
    std::uint32_t now;
    bool started = false, failed = false, returning = false;
    std::optional<std::string> error;

    State(SDL_Renderer &r, const CatalogLoginData &s, ButtonManager &b, MessageBox &m, GameSession &g,
          HostRecordView v, std::uint32_t time)
        : renderer(r), shared(s), buttons(b), session(g),
          controls(s.data, s.content->catalogs(), s.assets->fonts, s.locale, s.localized, {&b,&m}),
          painter(r,s.assets->fonts,s.assets->theme), backgrounds(r,s.assets->theme), view(std::move(v)),
          background(s.assets->theme.color("Background").rgb()), border(s.assets->theme.color("TextBorder").rgb()),
          revision(g.revision()), access(g.remoteAccessEpoch()), now(time) {
        const auto *identity = g.remotePrincipal();
        if (!identity || !g.state() || !g.usesGameplay(*s.content) || !g.permitsRemote(RemoteOperation::ReadRecords) ||
            g.state()->route.back() != view.address())
            throw std::logic_error("Host record page requires current records permission");
        principal = *identity; route = g.state()->route;
    }
    ~State() { for (const auto &field : fields) buttons.remove(field); }
    CatalogSelection catalog(std::string_view key, const MessageArguments &args = {}) const {
        const auto id = "org.hackerelite.base:remote.bank-records." + std::string(key);
        return args.empty() ? shared.content->catalogs().lookup(shared.locale,id) :
                              shared.content->catalogs().format(shared.locale,id,args);
    }
    RemoteText text(CatalogSelection selected, RemoteTextStyle style, SDL_Rect bounds) const {
        return prepareRemoteText(shared.data,shared.assets->fonts,selected,style,bounds,
                                 !shared.localized && shared.locale == "en");
    }
    bool current() const {
        const auto *state = session.state(); const auto *identity = session.remotePrincipal();
        const auto owned = [&](const auto &values) {
            return std::ranges::all_of(values,[&](const auto &b) { return buttons.contains(b); });
        };
        return state && state->bootComplete && state->connected && state->route == route &&
            session.revision() == revision && session.remoteAccessEpoch() == access && identity &&
            *identity == principal && owned(controls.registrations()) && owned(fields);
    }
    bool interactive() { return started && !failed && current() && !controls.messages().visible(); }
    void failure(const std::exception &why) { if (!failed) error = why.what(); failed = true; }
    void action(const std::shared_ptr<Button> &b, Button::Callback callback) {
        if (callback) b->on(PointerAction::Up,std::move(callback));
        b->on(PointerAction::Down,[weak=self](Button &b) {
            if (auto s=weak.lock(); s && s->interactive()) s->buttons.press(s->buttons.get(b.id()));
        });
        b->on(PointerAction::Move,[weak=self](Button &b) {
            if (auto s=weak.lock(); s && s->interactive()) s->buttons.hover(s->buttons.get(b.id()),s->now);
        });
    }
    void label(std::string id, RemoteText value) {
        auto b = controls.add(std::move(id),value.bounds); b->caption = value.text; fixed.push_back(std::move(value));
    }
    std::vector<RemoteText> prepare(const HostRecordView &next) const {
        std::vector<RemoteText> values;
        int y = 150;
        for (const auto &field : next.fields()) {
            const auto key = field.key == "Name" ? "name" : field.key == "Account Number" ? "account-number" :
                             field.key == "Password" ? "password" : field.key == "Security" ? "security" : "";
            const auto label = *key ? catalog("field." + std::string(key)) : catalog("value",{{"value",field.key}});
            const int height = 15 * field.lines;
            values.push_back(text(label,RemoteTextStyle::ClippedBody,{20,y,120,height}));
            values.push_back(text(catalog("value",{{"value",field.value}}),RemoteTextStyle::ClippedBody,{140,y,300,height}));
            y += height + 5;
        }
        return values;
    }
    std::vector<std::shared_ptr<Button>> createFields(const std::vector<RemoteText> &values) {
        std::vector<std::shared_ptr<Button>> result;
        for (std::size_t i=0; i<values.size(); ++i) {
            auto b = buttons.add(std::string(i%2 ? "recordscreen_value " : "recordscreen_title ") +
                                 std::to_string(i/2),values[i].bounds);
            b->caption = values[i].text;
            if (i%2) action(b,{});
            result.push_back(std::move(b));
        }
        return result;
    }
    void render(const std::vector<RemoteText> &values, const std::vector<std::shared_ptr<Button>> &rows) {
        DrawState restore(renderer);
        for (const auto &part : fixed) if (part.style != RemoteTextStyle::Button) painter.draw(part);
        for (std::size_t i=0; i<values.size(); ++i) {
            if (!SDL_SetRenderClipRect(&renderer,nullptr)) throw std::runtime_error(SDL_GetError());
            const auto &bounds = rows[i]->bounds;
            const SDL_FRect rectangle{float(bounds.x),float(bounds.y),float(bounds.w),float(bounds.h)};
            if (!SDL_SetRenderDrawColor(&renderer,background.r,background.g,background.b,255) ||
                !SDL_RenderFillRect(&renderer,&rectangle)) throw std::runtime_error(SDL_GetError());
            painter.draw(values[i]);
            if (i%2 && buttons.state(rows[i]) != ButtonState::Normal) {
                if (!SDL_SetRenderClipRect(&renderer,nullptr) ||
                    !SDL_SetRenderDrawColor(&renderer,border.r,border.g,border.b,255) ||
                    !SDL_RenderRect(&renderer,&rectangle)) throw std::runtime_error(SDL_GetError());
            }
        }
        for (const auto &part : fixed) {
            if (part.style == RemoteTextStyle::Button) {
                if (!SDL_SetRenderClipRect(&renderer,nullptr)) throw std::runtime_error(SDL_GetError());
                const auto &all = controls.registrations();
                const auto b = std::ranges::find_if(all,[&](const auto &b) {
                    return b->bounds.x == part.bounds.x && b->bounds.y == part.bounds.y;
                });
                backgrounds.button(part.bounds,buttons.state(*b));
                painter.draw(part);
            }
        }
    }
    void browse(bool next) {
        if (!interactive()) return;
        if (next ? view.ordinal()+1 >= view.count() : view.ordinal() == 0) return;
        try {
            auto candidate = session.remoteHostRecord(next ? view.ordinal()+1 : view.ordinal()-1);
            if (!candidate) throw std::runtime_error("Host record browse authority changed");
            auto prepared = prepare(*candidate);
            ButtonManager::Replacement replacement(buttons,fields);
            auto rows = createFields(prepared); render(prepared,rows);
            fields.swap(rows); cells.swap(prepared); view = std::move(*candidate);
            for (const auto &b : controls.registrations()) buttons.bringToFront(b->id());
            replacement.commit();
        } catch (const std::exception &why) { failure(why); }
    }
    void commit() {
        if (!interactive()) return;
        try {
            auto change = session.prepareHostRecordCommit(view,*shared.content);
            if (change.outcome() != RecordEditAccess::Allowed) {
                controls.showError(catalog("error.title"),catalog(change.outcome() == RecordEditAccess::ProxyDenied ?
                    "proxy.body" : "access.body"),now); return;
            }
            auto accepted = change.view(); render(cells,fields);
            session.commitHostRecords(change,*shared.content); view = std::move(accepted);
        } catch (const std::exception &why) { failure(why); }
    }
    void present() {
        label("recordscreen_maintitle",text(shared.content->catalogs().format(shared.locale,
            view.isCompany() ? "org.hackerelite.base:remote.company.title" : "org.hackerelite.base:public-service.bank.title",
            {{"company",view.title()}}),RemoteTextStyle::Title,{80,60,350,25}));
        const auto subtitle = view.isCompany() ?
            shared.content->catalogs().lookup(shared.locale,"org.hackerelite.base:remote.company.records.subtitle") :
            catalog("subtitle");
        label("recordscreen_subtitle",text(subtitle,RemoteTextStyle::Subtitle,{80,80,350,20}));
        const std::array names{"prev","next","commit","close"};
        const std::array ids{"recordscreen_scrollleft","recordscreen_scrollright","recordscreen_commit","recordscreen_click 16 "};
        const std::array<SDL_Rect,4> bounds{{{20,370,50,20},{75,370,50,20},{230,370,80,20},{320,370,80,20}}};
        for (std::size_t i=0; i<names.size(); ++i) {
            const auto id = i!=3 ? std::string(ids[i]) :
                std::string(view.isCompany() ? "recordscreen_click 1 " : ids[i]) + view.address();
            label(id,text(catalog(names[i]),RemoteTextStyle::Button,bounds[i]));
            auto b = controls.registrations().back(); b->tooltip = catalog(std::string(names[i])+".tooltip").message.text;
            buttons.validateTooltip(b->tooltip);
            action(b,[weak=self,i](Button &) {
                if (auto s=weak.lock(); s && s->interactive()) {
                    if (i<2) s->browse(i==1);
                    else if (i==2) s->commit();
                    else s->returning=true;
                }
            });
        }
        cells = prepare(view); fields = createFields(cells);
        for (const auto &b : controls.registrations()) buttons.bringToFront(b->id());
    }
};
HostRecordPage::HostRecordPage(SDL_Renderer &r,const CatalogLoginData &s,ButtonManager &b,MessageBox &m,
                             GameSession &g,HostRecordView v,std::uint32_t now)
    : _state(std::make_shared<State>(r,s,b,m,g,std::move(v),now)) {
    _state->self = _state;
    ButtonManager::Replacement replacement(b,std::span<const std::shared_ptr<Button>>{});
    _state->present(); replacement.commit(ButtonManager::Replacement::Interaction::Retain);
}
HostRecordPage::~HostRecordPage() { _state->started = false; }
void HostRecordPage::start() noexcept { _state->started = true; }
void HostRecordPage::update(std::uint32_t now) { _state->now = now; }
void HostRecordPage::draw() { if (_state->current()) _state->render(_state->cells,_state->fields); }
bool HostRecordPage::takeMenuRequest() { return std::exchange(_state->returning,false); }
std::optional<std::string> HostRecordPage::takeError() { return std::exchange(_state->error,{}); }
std::vector<std::shared_ptr<Button>> HostRecordPage::registrations() const {
    auto values = _state->controls.registrations(); values.insert(values.end(),_state->fields.begin(),_state->fields.end());
    return values;
}
} // namespace HackerElite
