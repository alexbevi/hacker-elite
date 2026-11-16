// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/person_record_page.h"
#include "ui/image_texture.h"
#include "ui/login_input.h"
#include "ui/public_server_controls.h"
#include "ui/remote_text.h"
#include <algorithm>
#include <array>
#include <ctime>
#include <iterator>
#include <utility>
#include <type_traits>

namespace HackerElite {
namespace {
struct FieldSpec {
    const char *id, *key, *heading, *catalog;
    SDL_Rect bounds;
    InputFieldStyle style;
};
constexpr std::array academicFields{
    FieldSpec{"academic_collegequals","College","academic_collegequalstitle","record.college",{180,165,200,105},InputFieldStyle::TextArea},
    FieldSpec{"academic_uniquals","University","academic_uniqualstitle","record.university",{180,285,200,30},InputFieldStyle::TextArea},
    FieldSpec{"academic_otherquals","Other","academic_otherqualstitle","record.other",{180,340,200,30},InputFieldStyle::TextArea}};
constexpr std::array socialFields{
    FieldSpec{"ss_num","Social Security","ss_numtitle","record.number",{180,185,200,15},InputFieldStyle::BoxedText},
    FieldSpec{"ss_dob","D.O.B","ss_dobtitle","record.date-of-birth",{180,225,200,15},InputFieldStyle::BoxedText},
    FieldSpec{"ss_marital","Marital Status","ss_maritaltitle","record.marital-status",{180,265,200,15},InputFieldStyle::BoxedText},
    FieldSpec{"ss_personal","Personal Status","ss_personaltitle","record.personal-status",{180,305,200,15},InputFieldStyle::BoxedText}};
void check(bool ok) { if (!ok) throw std::runtime_error(SDL_GetError()); }
struct DrawState {
    SDL_Renderer *renderer;
    bool clipped;
    SDL_Rect clip{};
    SDL_BlendMode blend;
    Uint8 r,g,b,a;
    explicit DrawState(SDL_Renderer &value) : renderer(&value), clipped(SDL_RenderClipEnabled(&value)) {
        check(SDL_GetRenderClipRect(renderer,&clip)); check(SDL_GetRenderDrawBlendMode(renderer,&blend));
        check(SDL_GetRenderDrawColor(renderer,&r,&g,&b,&a));
    }
    ~DrawState() {
        SDL_SetRenderClipRect(renderer,clipped ? &clip : nullptr); SDL_SetRenderDrawBlendMode(renderer,blend);
        SDL_SetRenderDrawColor(renderer,r,g,b,a);
    }
};
struct Label { std::shared_ptr<Button> control; RemoteText text; bool background = false; };
struct Frame {
    PublicServerControls controls;
    std::vector<Label> labels;
    std::vector<std::shared_ptr<Button>> borders;
    std::unique_ptr<LoginInput> input;
    std::unique_ptr<ImageTexture> photo;
    Frame(const CatalogLoginData &s, ButtonManager &b, MessageBox &m)
        : controls(s.data, s.content->catalogs(), s.assets->fonts, s.locale, s.localized, {&b,&m}) {}
};
std::string lower(std::string value) {
    for (auto &c : value) if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
    return value;
}
}
struct PersonRecordPage::State {
    SDL_Renderer *renderer;
    const CatalogLoginData *shared;
    ButtonManager *buttons;
    MessageBox *messages;
    GameSession *session;
    RemoteTextPainter painter;
    ButtonBackgrounds backgrounds;
    std::weak_ptr<State> self;
    std::unique_ptr<Frame> frame;
    std::vector<std::string> route;
    RemotePrincipal principal;
    std::uint64_t revision, access, generation = 0;
    std::uint32_t now, *scanTick;
    PersonRecordKind kind;
    std::span<const FieldSpec> fields;
    RecordBank captured;
    std::optional<RecordId> cursor;
    std::optional<std::string> query;
    std::optional<std::string> error;
    bool started = false, returning = false, failed = false;
    State(SDL_Renderer &r, const CatalogLoginData &s, ButtonManager &b, MessageBox &m, GameSession &game,
          PersonRecordKind type, std::uint32_t time, std::uint32_t &tick)
        : renderer(&r), shared(&s), buttons(&b), messages(&m), session(&game),
          painter(r,s.assets->fonts,s.assets->theme), backgrounds(r,s.assets->theme),
          revision(game.revision()), access(game.remoteAccessEpoch()), now(time), scanTick(&tick), kind(type),
          fields(type==PersonRecordKind::Academic ? std::span<const FieldSpec>(academicFields) : std::span<const FieldSpec>(socialFields)) {
        const auto *state=game.state();
        const auto *account=game.remotePrincipal();
        if (!state || !state->bootComplete || !game.usesGameplay(*s.content) || !state->connected || state->route.size()<2 ||
            !role(*state) || role(*state)!=state->route.back() || !account ||
            !game.permitsRemote(RemoteOperation::ReadRecords))
            throw std::logic_error("Person record page requires its current role and access");
        route=state->route; principal=*account;
    }
    bool social() const {return kind==PersonRecordKind::SocialSecurity;}
    std::optional<std::string> role(const SessionState &state) const {
        if(social())return state.socialSecurity ? state.socialSecurity->host : std::nullopt;
        return state.population ? state.population->academicHost : std::nullopt;
    }
    std::string id(std::string_view suffix) const {return std::string(social()?"ss_":"academic_")+std::string(suffix);}
    const char *submit() const {return social()?"OK 17 -1":"OK 16 -1";}
    SDL_Rect nameBounds() const {return {180,social()?145:130,200,15};}
    RecordEditAccess editAccess() const {
        return social()?session->socialSecurityEditAccess(*shared->content,SocialSecurityAction::Edit)
                       :session->academicEditAccess(*shared->content,AcademicAction::Edit);
    }
    bool scope() {
        const auto *state=session->state();
        const auto *account=session->remotePrincipal();
        return state && account && *account==principal && revision==session->revision() && access==session->remoteAccessEpoch() &&
            state->connected && state->route==route && role(*state)==route.back();
    }
    bool live() { return started && !returning && scope() && frame &&
        std::ranges::all_of(frame->controls.registrations(),[&](const auto &b){return buttons->contains(b);}); }
    bool interactive() { return live() && !messages->visible(); }
    const RecordBank &bank() const {
        const auto *computer=session->state()->findComputer(route.back());
        if (!computer) throw std::logic_error("Person record bank is unavailable");
        return computer->records;
    }
    CatalogSelection catalog(std::string_view key, const MessageArguments &args = {}) const {
        const auto id=std::string(social()?"org.hackerelite.base:remote.social-security.":"org.hackerelite.base:remote.academic.")+std::string(key);
        return args.empty() ? shared->content->catalogs().lookup(shared->locale,id)
                            : shared->content->catalogs().format(shared->locale,id,args);
    }
    bool reference() const { return !shared->localized && shared->locale=="en"; }
    RemoteText text(const CatalogSelection &value, RemoteTextStyle style, SDL_Rect bounds) const {
        return prepareRemoteText(shared->data,shared->assets->fonts,value,style,bounds,reference());
    }
    std::shared_ptr<Button> label(Frame &f, std::string id, const CatalogSelection &value, RemoteTextStyle style,
                                  SDL_Rect bounds, bool background=false) {
        auto prepared=text(value,style,bounds);
        auto b=f.controls.add(std::move(id),bounds); b->caption=prepared.text;
        for (const auto action : {PointerAction::Up,PointerAction::Down,PointerAction::Move}) b->on(action,{});
        f.labels.push_back({b,std::move(prepared),background});
        return b;
    }
    void tip(const std::shared_ptr<Button> &button,std::string_view key) {
        button->tooltip=catalog(key).message.text; buttons->validateTooltip(button->tooltip);
    }
    void action(const std::shared_ptr<Button> &button, std::uint64_t token, Button::Callback callback) {
        button->on(PointerAction::Up,std::move(callback));
        button->on(PointerAction::Down,[weak=self,token](Button &b) {
            if (auto s=weak.lock(); s && token==s->generation && s->interactive()) s->buttons->press(s->buttons->get(b.id()));
        });
        button->on(PointerAction::Move,[weak=self,token](Button &b) {
            if (auto s=weak.lock(); s && token==s->generation && s->interactive()) s->buttons->hover(s->buttons->get(b.id()),s->now);
        });
    }
    void input(Frame &f, InputConfiguration config) {
        f.input=std::make_unique<LoginInput>(*SDL_GetRenderWindow(renderer),*renderer,shared->data,shared->assets->fonts,
            *buttons,*messages,shared->content->catalogs(),shared->assets->theme,shared->locale,reference(),std::move(config));
    }
    std::optional<RecordId> next(const RecordBank &value, std::optional<RecordId> after) const {
        bool eligible=!after;
        for (const auto &record : value.entries()) {
            if (!eligible) { if (record.id==after) eligible=true; continue; }
            const auto *name=record.field("Name");
            if (!name) throw std::runtime_error("Person record search encountered a record without Name");
            if (*name!="admin" && *name!="readwrite" && *name!="readonly") return record.id;
        }
        return {};
    }
    std::unique_ptr<ImageTexture> photo(std::int32_t index) {
        const auto path="graphics/photos/image"+std::to_string(index)+".tif";
        return std::make_unique<ImageTexture>(*renderer,decodeTiff(shared->resources->read(path),path));
    }
    void render(Frame &f) {
        DrawState restore(*renderer);
        for (const auto &border : f.borders) { check(SDL_SetRenderClipRect(renderer,&border->bounds)); backgrounds.button(border->bounds,ButtonState::Normal); }
        for (const auto &part : f.labels) {
            check(SDL_SetRenderClipRect(renderer,&part.control->bounds));
            if (part.background) backgrounds.button(part.control->bounds,buttons->state(part.control));
            painter.draw(part.text);
            if (part.control->id()==id("name")) {
                check(SDL_SetRenderClipRect(renderer,&part.control->bounds));
                const auto color=shared->assets->theme.color("TextBorder").rgb();
                check(SDL_SetRenderDrawColor(renderer,color.r,color.g,color.b,255));
                const auto &b=part.control->bounds; const SDL_FRect bounds{float(b.x),float(b.y),float(b.w),float(b.h)};
                check(SDL_RenderRect(renderer,&bounds));
            }
        }
        if (f.photo) { const SDL_Rect region{30,130,128,160}; check(SDL_SetRenderClipRect(renderer,&region)); f.photo->draw(30,130,ImageDrawMode::Opaque); }
        check(SDL_SetRenderClipRect(renderer,nullptr));
        f.input->draw(std::time(nullptr));
    }
    void prepare(bool search) {
        if (generation==UINT64_MAX || !scope()) throw std::logic_error("Person record page replacement is stale");
        const auto token=generation+1;
        ButtonManager::Replacement replacement(*buttons,frame ? frame->controls.registrations() : std::vector<std::shared_ptr<Button>>{});
        auto f=std::make_unique<Frame>(*shared,*buttons,*messages);
        const auto title=social()?catalog("title"):catalog("title",{{"computer",session->state()->findComputer(route.back())->name}});
        label(*f,search ? "dialogscreen_maintitle" : id("maintitle"),title,RemoteTextStyle::Title,{80,60,350,25});
        label(*f,search ? "dialogscreen_subtitle" : id("subtitle"),catalog(search ? "search.subtitle" : "record.subtitle"),
              RemoteTextStyle::Subtitle,{80,80,350,20});
        if (search) {
            const std::array<SDL_Rect,4> bounds{{{120,170,260,4},{120,266,260,4},{120,170,4,100},{380,170,4,100}}};
            for (std::size_t i=0;i<bounds.size();++i) {
                auto border=f->controls.add("border"+std::to_string(i+1)+" 0 0",bounds[i]);
                for (const auto action : {PointerAction::Up,PointerAction::Down,PointerAction::Move}) border->on(action,{});
                f->borders.push_back(std::move(border));
            }
            auto field=f->controls.add("name 0 0",{150,200,200,15}); field->caption=catalog("search.placeholder").message.text;
            field->tooltip=catalog("search.tooltip").message.text; buttons->validateTooltip(field->tooltip); buttons->makeEditable(field->id());
            auto ok=label(*f,submit(),catalog("search.ok"),RemoteTextStyle::Button,{150,240,80,15},true);
            tip(ok,"search.ok.tooltip");
            action(ok,token,[weak=self,token](Button &) { if (auto s=weak.lock(); s && token==s->generation && s->interactive()) s->search(); });
            auto cancel=label(*f,"Cancel 2 -1",catalog("search.cancel"),RemoteTextStyle::Button,{270,240,80,15},true);
            tip(cancel,"search.cancel.tooltip");
            action(cancel,token,[weak=self,token](Button &) { if (auto s=weak.lock(); s && token==s->generation && s->interactive()) s->returning=true; });
            input(*f,{{{"name 0 0",InputFieldStyle::Text}},submit()});
        } else {
            auto image=f->controls.add(id("photo"),{30,130,128,160});
            image->tooltip=catalog("record.photo.tooltip").message.text; buttons->validateTooltip(image->tooltip);
            action(image,token,{});
            f->photo=photo(0);
            if(social())label(*f,"ss_nametitle",catalog("record.name"),RemoteTextStyle::Button,{180,130,200,15},true);
            label(*f,id("name"),catalog(social()?"record.loading":"record.name"),RemoteTextStyle::ClippedText,nameBounds());
            InputConfiguration config{{},id("noop")};
            for (const auto &spec:fields) {
                auto heading=label(*f,spec.heading,catalog(spec.catalog),RemoteTextStyle::Button,
                    {spec.bounds.x,spec.bounds.y-15,spec.bounds.w,15},true);
                action(heading,token,{});
                auto field=f->controls.add(spec.id,spec.bounds);buttons->makeEditable(field->id());
                if(social())field->caption=catalog("record.loading").message.text;
                config.fields.push_back({spec.id,spec.style});action(field,token,{});
            }
            if (editAccess()==RecordEditAccess::Allowed) {
                auto commit=label(*f,id("commit"),catalog("record.commit"),RemoteTextStyle::Button,{30,335,128,15},true);
                tip(commit,"record.commit.tooltip");
                action(commit,token,[weak=self,token](Button &) { if (auto s=weak.lock(); s && token==s->generation && s->interactive()) s->commit(); });
            }
            auto done=label(*f,id("close"),catalog("record.done"),RemoteTextStyle::Button,{30,355,128,15},true);
            tip(done,"record.done.tooltip");
            action(done,token,[weak=self,token](Button &) { if (auto s=weak.lock(); s && token==s->generation && s->interactive()) s->returning=true; });
            input(*f,std::move(config));
        }
        render(*f);
        frame=std::move(f); generation=token;
        replacement.commit();
    }
    void search() {
        try {
            if (!session->permitsRemote(RemoteOperation::ReadRecords)) throw std::runtime_error("Person record search denied");
            auto value=buttons->get("name 0 0")->caption;
            if (value.size()>127) {
                const TextBuffer validated(shared->data,value);
                const auto &ends=validated.byteOffsets();
                value.resize(*std::prev(std::upper_bound(ends.begin(),ends.end(),std::size_t(127))));
            }
            auto capturedBank=bank(); auto first=next(capturedBank,{}); auto requested=lower(std::move(value));
            prepare(false);
            captured=std::move(capturedBank); cursor=first; query=first ? std::optional(std::move(requested)) : std::nullopt;
        } catch (...) { error="Person record search preparation failed"; }
    }
    void update() {
        if (!live() || !query) return;
        const auto elapsed=now-*scanTick;
        if (elapsed<=100 || elapsed>=0x80000000U) return;
        try {
            DrawState restore(*renderer);
            if (bank()!=captured) throw std::runtime_error("Person record search bank changed");
            if (!cursor) { query.reset(); return; }
            const auto *record=captured.find(*cursor); const auto *name=record ? record->field("Name") : nullptr;
            if (!name) throw std::runtime_error("Person record search record changed");
            const std::vector<SessionPerson> empty;
            const auto &people=session->state()->population ? session->state()->population->people : empty;
            const auto person=std::ranges::find(people,*name,&SessionPerson::name);
            auto image=photo(person==people.end() ? 0 : person->photo);
            std::unique_ptr<InputFieldPublication> edit;
            std::optional<RemoteText> shownName;
            std::string caption;
            if (person!=people.end()) {
                caption=*name;
                shownName=text(catalog("value",{{"value",caption}}),RemoteTextStyle::ClippedText,nameBounds());
                std::vector<InputFieldReplacement> values;
                for(const auto &spec:fields)values.push_back({spec.id,record->field(spec.key)?*record->field(spec.key):std::string{}});
                edit=frame->input->prepareReplacements(values);
                if (!edit->current()) throw std::runtime_error("Person record fields changed during preparation");
            }
            auto following=*query==lower(*name) ? cursor : next(captured,cursor);
            if (shownName) {
                auto &label=*std::ranges::find_if(frame->labels,[&](const auto &part) { return part.control->id()==id("name"); });
                label.control->caption.swap(caption); std::swap(label.text,*shownName); edit->publish();
            }
            frame->photo=std::move(image);
            if (*query==lower(*name)) query.reset();
            cursor=following; *scanTick=now;
        } catch (...) { failed=true; query.reset(); error="Person record scan presentation failed"; }
    }
    void commit() {
        if (!cursor || failed) return;
        bool opened=false;
        try {
            DrawState restore(*renderer);
            if (bank()!=captured) throw std::runtime_error("Person record form bank changed");
            const auto present=[&](auto &edit) {
                auto accepted=edit.state()->findComputer(route.back())->records;
                const auto key=edit.outcome()==RecordEditAccess::Allowed ? "updated" : edit.outcome()==RecordEditAccess::ProxyDenied ? "proxy" : "denied";
                ButtonManager::Replacement modal(*buttons,std::span<const std::shared_ptr<Button>>{});
                const auto title=catalog(std::string(key)+".title"), body=catalog(std::string(key)+".body");
                if(edit.outcome()==RecordEditAccess::Allowed) frame->controls.show(title,body,now);
                else frame->controls.showError(title,body,now);
                opened=messages->visible();
                if(!opened)throw std::runtime_error("Record result modal was unavailable");
                MessageBoxView view(*renderer,shared->assets->fonts,shared->assets->theme);view.draw(*messages);
                if(edit.outcome()==RecordEditAccess::Allowed) {
                    if constexpr(std::is_same_v<std::remove_cvref_t<decltype(edit)>,SessionAcademicEdit>)
                        session->commitAcademicEdit(edit,*shared->content);
                    else session->commitSocialSecurityEdit(edit,*shared->content);
                    std::swap(captured,accepted);
                }
                modal.commit(ButtonManager::Replacement::Interaction::Retain);
            };
            const auto value=[&](std::size_t i){return buttons->get(fields[i].id)->caption;};
            if(social()) {
                auto edit=session->prepareSocialSecurityEdit(*cursor,{value(0),value(1),value(2),value(3)},*shared->content);present(edit);
            } else {
                auto edit=session->prepareAcademicEdit(*cursor,{value(0),value(1),value(2)},*shared->content);present(edit);
            }
        } catch (...) { if (opened) messages->close(); error="Person record commit preparation failed"; }
    }
};
PersonRecordPage::PersonRecordPage(SDL_Renderer &renderer,const CatalogLoginData &shared,ButtonManager &buttons,MessageBox &messages,
                           GameSession &session,PersonRecordKind kind,std::uint32_t now,std::uint32_t &scanTick)
    : _state(std::make_shared<State>(renderer,shared,buttons,messages,session,kind,now,scanTick)) {
    _state->self=_state; _state->prepare(true);
}
PersonRecordPage::~PersonRecordPage() = default;
PersonRecordKind PersonRecordPage::kind() const {return _state->kind;}
void PersonRecordPage::start() noexcept { _state->started=true; }
bool PersonRecordPage::event(const SDL_Event &event,std::uint32_t now) {
    auto &s=*_state; s.now=now;
    if (!s.live()) return false;
    if (s.frame->input->event(event)) return true;
    if (event.type==SDL_EVENT_KEY_DOWN && event.key.windowID==SDL_GetWindowID(SDL_GetRenderWindow(s.renderer)) && event.key.key==SDLK_ESCAPE) {
        if (auto focus=s.buttons->highlighted(); focus && s.buttons->editable(focus->id())) return false;
        s.returning=true; return true;
    }
    return false;
}
void PersonRecordPage::update(std::uint32_t now) { _state->now=now; _state->update(); }
void PersonRecordPage::draw() { auto &s=*_state; if (s.scope()) s.render(*s.frame); }
bool PersonRecordPage::animating() const { auto &s=*_state; return s.live() && (s.query || s.frame->input->animating()); }
bool PersonRecordPage::takeMenuRequest() { return std::exchange(_state->returning,false); }
std::optional<std::string> PersonRecordPage::takeError() { return std::exchange(_state->error,{}); }
std::vector<std::shared_ptr<Button>> PersonRecordPage::registrations() const { return _state->frame->controls.registrations(); }
} // namespace HackerElite
