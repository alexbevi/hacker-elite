// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/public_server_about.h"
#include "ui/legacy_text.h"
#include <algorithm>
#include <limits>
#include <variant>
#include <utility>

namespace HackerElite {
namespace {
constexpr auto behavior = "org.hackerelite.base:onboarding.public-server-about";
constexpr SDL_Rect titleBounds{80,60,350,25}, subtitleBounds{80,80,350,20}, bodyBounds{50,120,400,245};
constexpr SDL_Rect okBounds{300,370,40,20}, returnBounds{864,10,150,20};
enum class Style { Title, Subtitle, Body, Button };
struct Part {
    std::string text;
    Style style;
    FontRole role;
    SDL_Rect bounds;
    bool legacy;
    std::vector<std::string> lines;
    std::optional<TextBox> shaped;
};
struct Page { Part title, subtitle, body, ok; CatalogSelection bodyMessage; std::string tooltip; std::uint32_t duration; };
struct MenuRequest {};
struct AboutMessage { CatalogSelection title, body; };
using Effect = std::variant<Page,MenuRequest,AboutMessage>;
void check(bool value) { if (!value) throw std::runtime_error(SDL_GetError()); }
}
struct PublicServerAbout::State {
    std::weak_ptr<State> self;
    IcuData data;
    const ContentSet *content;
    const FontSet *fonts;
    std::string locale;
    bool reference;
    ButtonManager *buttons;
    MessageBox *messages;
    ScriptCancellation cancellation;
    CaptionReveal caption;
    std::unique_ptr<BehaviorInstance> instance;
    std::optional<Page> page;
    std::optional<Effect> staged;
    Part shown{{},Style::Body,FontRole::Small,bodyBounds,true,{},{}}, back;
    std::optional<std::string> error;
    std::uint32_t invocationTime = 0;
    bool invoking = false, cancelled = false, failed = false, returning = false, menu = false;
    State(const IcuData &runtime, const ContentSet &packs, const FontSet &faces, std::string language,
          bool force, ButtonManager &controls, MessageBox &dialogs, ScriptCancellation token)
        : data(runtime),content(&packs),fonts(&faces),locale(std::move(language)),reference(!force && locale=="en"),
          buttons(&controls),messages(&dialogs),cancellation(std::move(token)),caption(runtime),back{{},Style::Button,FontRole::Small,returnBounds,false,{},{}} {}
    bool stopped() const { return cancelled || (cancellation && cancellation->load()); }
    Part prepare(const CatalogSelection &selected, Style style, SDL_Rect bounds) const {
        if (selected.message.text.size()>65536) throw std::runtime_error("Public-server text exceeds 65536 bytes");
        const auto role=style==Style::Title?FontRole::Large:style==Style::Subtitle?FontRole::Medium:FontRole::Small;
        const bool legacy=reference && selected.provider=="org.hackerelite.base" && selected.message.locale=="en"
            && std::all_of(selected.message.text.begin(),selected.message.text.end(),[](unsigned char c){return c<128;});
        Part value{selected.message.text,style,role,bounds,legacy,{},{}};
        if (legacy) {
            value.lines=style==Style::Body?wrapLegacyText(value.text,bounds.w,fonts->get(role)):std::vector<std::string>{value.text};
            for (const auto &line:value.lines) fonts->get(role).shapeRun(line,{TextDirection::LeftToRight,"Latn","en"});
        } else {
            const auto region=style==Style::Body?SDL_Rect{bounds.x+10,bounds.y+2,bounds.w-20,bounds.h-4}:bounds;
            value.shaped=prepareTextBox(data,value.text,selected.message.locale,"publicserver.about",*fonts,region,role,
                style==Style::Button?TextAlignment::Center:TextAlignment::Start);
            if (!textFits(*value.shaped)) throw std::runtime_error("Public-server text does not fit its region");
            if (style==Style::Body) value.shaped->baseline=region.y+value.shaped->above;
        }
        return value;
    }
    CatalogSelection lookup(std::string_view id) const { return content->lookup(behavior,locale,id); }
    void stage(Effect effect) {
        if (!invoking || stopped()) throw std::runtime_error("public-server-about-v1 requires an exported invocation");
        if (staged) throw std::runtime_error("Public-server About accepts one effect per invocation");
        staged=std::move(effect);
    }
    void invoke(std::string_view operation,std::uint32_t now) {
        if (stopped() || failed) return;
        if (invoking) throw std::logic_error("About script is already running");
        invoking=true; invocationTime=now; staged.reset();
        struct Invocation {
            State *state;
            explicit Invocation(State &value):state(&value) {}
            Invocation(const Invocation &)=delete;
            Invocation &operator=(const Invocation &)=delete;
            ~Invocation(){state->invoking=false;state->staged.reset();}
        } invocation(*this);
        try {
            instance->invoke(operation,{},cancellation);
            if (stopped() || !staged) return;
            if (auto *next=std::get_if<Page>(&*staged)) {
                caption.start(next->body.text,now,next->duration); page=std::move(*next);
                const auto passive=[&](const char *id,const Part &text) {
                    auto button=buttons->add(id,text.bounds); button->caption=text.text;
                    for (const auto action:{PointerAction::Up,PointerAction::Down,PointerAction::Move}) button->on(action,{});
                };
                passive("publicserver_maintitle",page->title); passive("publicserver_subtitle",page->subtitle);
                passive("publicserver_message",page->body);
                buttons->get("publicserver_message")->caption=caption.text();
                auto ok=buttons->add("publicserver_ok",okBounds); ok->caption=page->ok.text; ok->tooltip=page->tooltip;
                ok->on(PointerAction::Up,[weak=self](Button &){if(auto state=weak.lock())state->invoke("activate",state->invocationTime);});
            } else if (std::holds_alternative<MenuRequest>(*staged)) menu=true;
            else {
                const auto &message=std::get<AboutMessage>(*staged); messages->show(message.title,message.body,now);
            }
        } catch (const std::exception &failure) { reject(failure,now); }
    }
    void reject(const std::exception &failure,std::uint32_t now) {
        instance->cancel();caption.cancel();
        if (stopped()) return;
        failed=true;error=failure.what();
        messages->show(content->catalogs().lookup(locale,"org.hackerelite.base:ui.action.failed.title"),
            content->catalogs().lookup(locale,"org.hackerelite.base:ui.action.failed.body"),now);
    }
};
PublicServerAbout::PublicServerAbout(const IcuData &data,const ContentSet &content,std::string locale,const FontSet &fonts,
                                   bool force,std::uint32_t now,ScriptCancellation cancellation)
    :messages(data,buttons,fonts,content.catalogs(),locale,1024,768,force) {
    const auto selected=content.behavior(behavior);
    if (!selected.requirements.contains("public-server-about-v1") || selected.declaration.exports.size()!=2)
        throw std::runtime_error("About provider requires public-server-about-v1 and start/activate() -> nil");
    for (const auto name:{"start","activate"}) {
        const auto found=selected.declaration.exports.find(name);
        if (found==selected.declaration.exports.end() || !found->second.arguments.empty() || found->second.result!=ScriptKind::Nil)
            throw std::runtime_error("About provider requires start/activate() -> nil");
    }
    _state=std::make_shared<State>(data,content,fonts,locale,force,buttons,messages,std::move(cancellation));
    _state->self=_state;
    const auto back=content.catalogs().lookup(locale,"org.hackerelite.base:onboarding.return.label");
    _state->back=_state->prepare(back,Style::Button,returnBounds);
    auto button=buttons.add("onboarding_return",returnBounds);button->caption=back.message.text;
    button->tooltip=content.catalogs().lookup(locale,"org.hackerelite.base:onboarding.return.tooltip").message.text;
    buttons.enableTooltips(data,fonts,locale,768,_state->reference);
    buttons.validateTooltip(button->tooltip);
    const std::weak_ptr<State> weak=_state;
    button->on(PointerAction::Up,[weak](Button &){if(auto state=weak.lock();state && !state->stopped())state->returning=true;});
    const auto owner=[weak]{auto state=weak.lock();if(!state || !state->invoking || state->stopped())throw std::runtime_error("About host requires an exported invocation");return state;};
    std::vector<ScriptHostFunction> host{
        {"present",{ScriptKind::String,ScriptKind::String,ScriptKind::String,ScriptKind::String,ScriptKind::String,ScriptKind::Integer},ScriptKind::Nil,
            [owner](std::span<const ScriptValue> args)->ScriptValue{
                auto state=owner();const auto duration=std::get<std::int64_t>(args[5]);
                if(duration<0 || duration>std::numeric_limits<std::int32_t>::max())throw std::runtime_error("About duration must be 0..2147483647 milliseconds");
                const auto body=state->lookup(std::get<std::string>(args[2]));
                const auto tooltip=state->lookup(std::get<std::string>(args[4])).message.text;
                state->buttons->validateTooltip(tooltip);
                state->stage(Page{state->prepare(state->lookup(std::get<std::string>(args[0])),Style::Title,titleBounds),
                    state->prepare(state->lookup(std::get<std::string>(args[1])),Style::Subtitle,subtitleBounds),
                    state->prepare(body,Style::Body,bodyBounds),
                    state->prepare(state->lookup(std::get<std::string>(args[3])),Style::Button,okBounds),
                    body,tooltip,static_cast<std::uint32_t>(duration)});return{};
            }},
        {"request_menu",{},ScriptKind::Nil,[owner](std::span<const ScriptValue>)->ScriptValue{owner()->stage(MenuRequest{});return{};}},
        {"show_message",{ScriptKind::String,ScriptKind::String},ScriptKind::Nil,[owner](std::span<const ScriptValue> args)->ScriptValue{
            auto state=owner();state->stage(AboutMessage{state->lookup(std::get<std::string>(args[0])),state->lookup(std::get<std::string>(args[1]))});return{};
        }}
    };
    _state->instance=content.activate(behavior,std::move(host),_state->cancellation);_state->invoke("start",now);
}
PublicServerAbout::~PublicServerAbout(){cancel();}
void PublicServerAbout::event(SDL_Renderer &renderer,SDL_Event event,std::uint32_t now){
    if (_state->stopped())return;
    _state->invocationTime=now;
    if(event.type==SDL_EVENT_KEY_DOWN && event.key.windowID==SDL_GetWindowID(SDL_GetRenderWindow(&renderer))
        && (event.key.key==SDLK_RETURN || event.key.key==SDLK_KP_ENTER)) _state->invoke("activate",now);
    else buttons.event(renderer,event);
}
void PublicServerAbout::update(std::uint32_t now){
    auto &state=*_state;if(state.stopped())return;state.invocationTime=now;
    try {
        state.caption.update(now);
        if(state.page && state.shown.text!=state.caption.text()){
            auto selected=state.page->bodyMessage;selected.message.text=state.caption.text();
            auto shown=state.prepare(selected,Style::Body,bodyBounds);
            if(shown.shaped && state.page->body.shaped){
                const auto &full=*state.page->body.shaped;
                if(shown.shaped->above>full.above || shown.shaped->lineHeight>full.lineHeight
                    || *full.baseline+static_cast<int>(shown.shaped->lines.size()-1)*full.lineHeight+shown.shaped->below>full.bounds.y+full.bounds.h)
                    throw std::runtime_error("About prefix exceeds its accepted layout");
                shown.shaped->baseline=full.baseline;shown.shaped->lineHeight=full.lineHeight;
            }
            state.shown=std::move(shown);
            if(auto message=buttons.get("publicserver_message"))message->caption=state.caption.text();
        }
    }catch(const std::exception &failure){state.reject(failure,now);}
    messages.update(now);buttons.updateTooltip(now);
}
void PublicServerAbout::cancel(){_state->cancelled=true;_state->caption.cancel();if(_state->instance)_state->instance->cancel();messages.close();buttons.clear();_state->menu=false;_state->returning=false;}
bool PublicServerAbout::animating()const{return !_state->stopped() && (_state->caption.active() || messages.animating() || buttons.tooltipAnimating());}
bool PublicServerAbout::takeReturnRequest(){return std::exchange(_state->returning,false) && !_state->stopped();}
bool PublicServerAbout::takeMenuRequest(){return std::exchange(_state->menu,false) && !_state->stopped();}
std::optional<std::string> PublicServerAbout::takeError(){return std::exchange(_state->error,{});}
const std::string &PublicServerAbout::provider()const{return _state->instance->provider();}
const std::string &PublicServerAbout::text()const{return _state->shown.text;}
void PublicServerAbout::reportMenuUnavailable(std::uint32_t now){if(_state->stopped())return;messages.show(_state->content->catalogs().lookup(_state->locale,"org.hackerelite.base:ui.action.unavailable.title"),_state->content->catalogs().lookup(_state->locale,"org.hackerelite.base:public-server.menu.unavailable"),now);}

PublicServerAboutView::PublicServerAboutView(SDL_Renderer &renderer,const FontSet &fonts,const Theme &theme)
    :_renderer(&renderer),_fonts(&fonts),_background(theme.color("Background").rgb()),_foreground(theme.color("DefaultText").rgb()),_menuText(theme.color("MenuText").rgb()),
     _small(renderer,fonts.cascade(FontRole::Small)),_medium(renderer,fonts.cascade(FontRole::Medium)),_large(renderer,fonts.cascade(FontRole::Large)),
     _buttons(renderer,theme),_tooltips(renderer,fonts,theme),_messages(renderer,fonts,theme){}
void PublicServerAboutView::draw(const PublicServerAbout &page){
    if(_fonts!=page._state->fonts)throw std::invalid_argument("About view requires its page's fonts");
    check(SDL_SetRenderClipRect(_renderer,nullptr));check(SDL_SetRenderDrawBlendMode(_renderer,SDL_BLENDMODE_NONE));
    check(SDL_SetRenderDrawColor(_renderer,_background.r,_background.g,_background.b,255));check(SDL_RenderClear(_renderer));
    const auto draw=[&](const Part &part){
        auto &text=part.role==FontRole::Large?_large:part.role==FontRole::Medium?_medium:_small;
        const auto color=part.style==Style::Title?_menuText:_foreground;
        check(SDL_SetRenderClipRect(_renderer,&part.bounds));
        if(part.legacy){
            int baseline=part.style==Style::Body?part.bounds.y+10:part.style==Style::Button?part.bounds.y+part.bounds.h/2+2:part.bounds.y+5+part.bounds.h/2;
            for(const auto &line:part.lines){
                const int x=part.style==Style::Body?part.bounds.x+10:part.style==Style::Button?part.bounds.x+(part.bounds.w-_fonts->get(part.role).layoutLegacy(line).width)/2:part.bounds.x;
                text.drawLegacy(line,x,baseline,color);baseline+=15;
            }
        }else if(part.shaped){
            const auto &box=*part.shaped;int baseline=box.baseline.value_or(box.bounds.y+(box.bounds.h-box.above-box.below-static_cast<int>(box.lines.size()-1)*box.lineHeight)/2+box.above);
            check(SDL_SetRenderClipRect(_renderer,&box.bounds));
            for(const auto &line:box.lines){
                int x=box.bounds.x-line.left;
                if(box.alignment==TextAlignment::Center)x+=(box.bounds.w-(line.right-line.left))/2;
                else if(line.rightToLeft)x=box.bounds.x+box.bounds.w-line.right;
                text.drawShaped(line.shaped.runs,x,baseline,color);baseline+=box.lineHeight;
            }
        }
    };
    const auto &state=*page._state;
    if(state.page){draw(state.page->title);draw(state.page->subtitle);draw(state.shown);
        if(auto ok=page.buttons.get("publicserver_ok")){check(SDL_SetRenderClipRect(_renderer,&okBounds));_buttons.button(okBounds,page.buttons.state(ok));draw(state.page->ok);}}
    if(auto back=page.buttons.get("onboarding_return")){check(SDL_SetRenderClipRect(_renderer,&returnBounds));_buttons.button(returnBounds,page.buttons.state(back));draw(state.back);}
    check(SDL_SetRenderClipRect(_renderer,nullptr));_tooltips.draw(page.buttons);_messages.draw(page.messages);
}
} // namespace HackerElite
