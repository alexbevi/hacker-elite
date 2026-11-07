// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/public_server_menu.h"
#include <algorithm>
#include <limits>
#include <utility>
#include <variant>

namespace HackerElite {
namespace {
constexpr auto behavior = "org.hackerelite.base:onboarding.public-server-menu";
constexpr SDL_Rect titleBounds{80,60,350,25}, subtitleBounds{80,80,350,20}, returnBounds{864,10,150,20};
using Images = PublicServerMenuImages;
struct Row {
    RemoteText label;
    std::string tooltip;
    std::uint32_t start, duration;
    float iconRateX, iconRateY, textRateX, textRateY;
    bool moving = true;
};
struct Page { RemoteText title, subtitle; std::array<Row,2> rows; std::shared_ptr<const Images> images; };
struct MenuMessage { CatalogSelection title, body; };
using Effect = std::variant<Page,PublicServerDestination,MenuMessage>;
std::string iconId(int row) { return "publicserver_icon" + std::to_string(row); }
std::string textId(int row) { return "publicserver_option" + std::to_string(row); }
void check(bool value) { if (!value) throw std::runtime_error(SDL_GetError()); }
RemoteText translated(RemoteText text, SDL_Rect bounds) {
    const int dx=bounds.x-text.bounds.x, dy=bounds.y-text.bounds.y;
    text.bounds=bounds;
    if(text.shaped) {
        text.shaped->bounds.x+=dx; text.shaped->bounds.y+=dy;
        if(text.shaped->baseline) *text.shaped->baseline+=dy;
    }
    return text;
}
}
struct PublicServerMenu::State {
    std::weak_ptr<State> self;
    IcuData data;
    const ContentSet *content;
    const FontSet *fonts;
    const Resources *resources;
    std::shared_ptr<const Images> cachedImages;
    std::string locale;
    bool reference;
    PublicServerControls *controls = nullptr;
    ButtonManager *buttons;
    MessageBox *messages;
    ScriptCancellation cancellation;
    std::unique_ptr<BehaviorInstance> instance;
    RemoteText back;
    std::optional<Page> page;
    std::optional<Effect> staged;
    std::optional<PublicServerDestination> request;
    std::optional<std::string> error;
    std::uint32_t invocationTime=0;
    bool invoking=false, cancelled=false, failed=false, returning=false;
    State(const IcuData &runtime, const ContentSet &packs, const FontSet &faces, const Resources *mount,
        std::string language, bool force, ButtonManager &controls, MessageBox &dialogs, ScriptCancellation token, std::shared_ptr<const Images> images)
        : data(runtime), content(&packs), fonts(&faces), resources(mount), cachedImages(std::move(images)), locale(std::move(language)),
          reference(!force && locale=="en"), buttons(&controls), messages(&dialogs), cancellation(std::move(token)),
          back{{},RemoteTextStyle::Button,FontRole::Small,returnBounds,false,{},{}} {}
    bool stopped() const { return cancelled || (cancellation && cancellation->load()); }
    CatalogSelection lookup(std::string_view id) const { return content->lookup(behavior,locale,id); }
    RemoteText prepare(std::string_view id, RemoteTextStyle style, SDL_Rect bounds) const {
        return prepareRemoteText(data,*fonts,lookup(id),style,bounds,reference);
    }
    std::shared_ptr<const Images> loadImages() const {
        if(page) return page->images;
        if(cachedImages) return cachedImages;
        if(!resources) throw std::runtime_error("Public-server menu requires the selected retail resources");
        Images images;
        const std::array paths{"menuscreenoption.tif","menuscreenoption_h.tif","menuscreenoption_c.tif"};
        for(std::size_t i=0;i<paths.size();++i) {
            auto image=std::make_shared<Image>(decodeTiff(resources->read("graphics/"+std::string(paths[i])),paths[i]));
            image->setAlpha(0.85f); images[i]=std::move(image);
        }
        return std::make_shared<const Images>(std::move(images));
    }
    void stage(Effect effect) {
        if(!invoking || stopped()) throw std::runtime_error("Menu hosts require an exported invocation");
        if(staged) throw std::runtime_error("Public-server menu accepts one effect per invocation");
        staged=std::move(effect);
    }
    void invoke(std::string_view operation, std::vector<ScriptValue> args, std::uint32_t now) {
        if(stopped() || failed) return;
        if(invoking) throw std::logic_error("Menu script is already running");
        invoking=true; invocationTime=now; staged.reset();
        struct Invocation {
            State *state;
            explicit Invocation(State &value):state(&value) {}
            Invocation(const Invocation &)=delete;
            Invocation &operator=(const Invocation &)=delete;
            ~Invocation(){state->invoking=false;state->staged.reset();}
        } invocation(*this);
        try {
            instance->invoke(operation,args,cancellation);
            if (controls->embedded() && operation == "start" && (!staged || !std::holds_alternative<Page>(*staged)))
                throw std::runtime_error("Embedded public page start must present a page");
            if(stopped() || !staged) return;
            if(auto *next=std::get_if<Page>(&*staged)) {
                page=std::move(*next);
                const auto passive=[&](const char *id,const RemoteText &text) {
                    auto button=controls->add(id,text.bounds);button->caption=text.text;
                    for(auto action:{PointerAction::Up,PointerAction::Down,PointerAction::Move})button->on(action,{});
                };
                passive("publicserver_maintitle",page->title);passive("publicserver_subtitle",page->subtitle);
                for(int i=0;i<2;++i) {
                    auto icon=controls->add(iconId(i),{-350,120+30*i,16,16});
                    auto text=controls->add(textId(i),{-300,115+30*i,300,32});
                    icon->bounds={-350,120+30*i,16,16};text->bounds={-300,115+30*i,300,32};
                    icon->tooltip=text->tooltip=page->rows[i].tooltip;text->caption=page->rows[i].label.text;
                    const std::string action=i==0?"about":"register";
                    for(const auto &button:{icon,text})button->on(PointerAction::Up,[weak=self,action](Button &){
                        if(auto state=weak.lock())state->invoke("activate",{action},state->invocationTime);
                    });
                }
            } else if(auto *destination=std::get_if<PublicServerDestination>(&*staged)) request=*destination;
            else {
                const auto &message=std::get<MenuMessage>(*staged);controls->show(message.title,message.body,now);
            }
        } catch(const std::exception &failure) {
            if (controls->embedded() && operation == "start") { instance->cancel(); throw; }

            instance->cancel();if(page)for(auto &row:page->rows)row.moving=false;
            if(stopped())return;
            failed=true;error=failure.what();
            controls->show(content->catalogs().lookup(locale,"org.hackerelite.base:ui.action.failed.title"),
                content->catalogs().lookup(locale,"org.hackerelite.base:ui.action.failed.body"),now);
        }
    }
};
PublicServerMenu::PublicServerMenu(const IcuData &data,const ContentSet &content,std::string locale,const FontSet &fonts,
    bool force,std::uint32_t now,const Resources *resources,ScriptCancellation cancellation,std::shared_ptr<const PublicServerMenuImages> images)
    : PublicServerMenu(data,content,std::move(locale),fonts,force,now,resources,std::move(cancellation),std::move(images),{}) {}
PublicServerMenu::PublicServerMenu(const IcuData &data,const ContentSet &content,std::string locale,const FontSet &fonts,
    bool force,std::uint32_t now,const Resources *resources,ButtonManager &buttons,MessageBox &messages,
    ScriptCancellation cancellation,std::shared_ptr<const PublicServerMenuImages> images)
    : PublicServerMenu(data,content,std::move(locale),fonts,force,now,resources,std::move(cancellation),std::move(images),{&buttons,&messages}) {}
PublicServerMenu::PublicServerMenu(const IcuData &data,const ContentSet &content,std::string locale,const FontSet &fonts,
    bool force,std::uint32_t now,const Resources *resources,ScriptCancellation cancellation,
    std::shared_ptr<const PublicServerMenuImages> images,PublicServerPageHost pageHost)
    : _controls(std::make_unique<PublicServerControls>(data,content.catalogs(),fonts,locale,force,pageHost)),
      buttons(_controls->buttons()),messages(_controls->messages()) {
    const auto selected=content.behavior(behavior);
    if (_controls->embedded() && (selected.declaration.stateSchema || !selected.requirements.contains("desktop-public-server-v1")))
        throw std::runtime_error("Embedded public page requires desktop-public-server-v1 and transient state");
    if(!selected.requirements.contains("public-server-menu-v1") || selected.declaration.exports.size()!=2)
        throw std::runtime_error("Menu provider requires public-server-menu-v1 and start/activate exports");
    for(const auto name:{"start","activate"}) {
        const auto found=selected.declaration.exports.find(name);
        const std::vector<ScriptKind> args=std::string_view(name)=="activate"?std::vector{ScriptKind::String}:std::vector<ScriptKind>{};
        if(found==selected.declaration.exports.end() || found->second.arguments!=args || found->second.result!=ScriptKind::Nil)
            throw std::runtime_error("Menu provider requires start() -> nil and activate(string) -> nil");
    }
    _state=std::make_shared<State>(data,content,fonts,resources,locale,force,buttons,messages,std::move(cancellation),std::move(images));_state->self=_state; _state->controls = _controls.get();
    const std::weak_ptr<State> weak=_state;
    if (!_controls->embedded()) {
        _state->back=prepareRemoteText(data,fonts,content.catalogs().lookup(locale,"org.hackerelite.base:onboarding.return.label"),RemoteTextStyle::Button,returnBounds,_state->reference);
        auto back=_controls->add("onboarding_return",returnBounds);back->caption=_state->back.text;
        back->tooltip=content.catalogs().lookup(locale,"org.hackerelite.base:onboarding.return.tooltip").message.text;
        buttons.enableTooltips(data,fonts,locale,768,_state->reference);buttons.validateTooltip(back->tooltip);
        back->on(PointerAction::Up,[weak](Button &){if(auto state=weak.lock();state && !state->stopped())state->returning=true;});
    }
    const auto owner=[weak]{auto state=weak.lock();if(!state || !state->invoking || state->stopped())throw std::runtime_error("Menu host requires an exported invocation");return state;};
    const std::vector<ScriptHostFunction> host{
        {"present",{ScriptKind::String,ScriptKind::String,ScriptKind::String,ScriptKind::String,ScriptKind::String,ScriptKind::String,ScriptKind::Integer,ScriptKind::Integer},ScriptKind::Nil,
            [owner](std::span<const ScriptValue> args)->ScriptValue {
                auto state=owner();
                const auto id=[&](int i)->const std::string &{return std::get<std::string>(args[i]);};
                Page page{state->prepare(id(0),RemoteTextStyle::Title,titleBounds),state->prepare(id(1),RemoteTextStyle::Subtitle,subtitleBounds),{},state->loadImages()};
                for(int i=0;i<2;++i) {
                    const auto duration=std::get<std::int64_t>(args[6+i]);
                    if(duration<0 || duration>std::numeric_limits<std::int32_t>::max())throw std::runtime_error("Menu movement duration must be 0..2147483647 milliseconds");
                    const auto ms=std::max<std::uint32_t>(1,static_cast<std::uint32_t>(duration));
                    const auto tooltip=state->lookup(id(3+2*i)).message.text;state->buttons->validateTooltip(tooltip);
                    page.rows[i]={state->prepare(id(2+2*i),RemoteTextStyle::MenuOption,{140,125+30*i,300,32}),tooltip,
                        state->invocationTime,ms,static_cast<float>(450.0/ms),static_cast<float>(10.0/ms),
                        static_cast<float>(440.0/ms),static_cast<float>(10.0/ms),true};
                }
                state->stage(std::move(page));return{};
            }},
        {"request_about",{},ScriptKind::Nil,[owner](std::span<const ScriptValue>)->ScriptValue{owner()->stage(PublicServerDestination::About);return{};}},
        {"request_membership",{},ScriptKind::Nil,[owner](std::span<const ScriptValue>)->ScriptValue{owner()->stage(PublicServerDestination::Membership);return{};}},
        {"show_message",{ScriptKind::String,ScriptKind::String},ScriptKind::Nil,[owner](std::span<const ScriptValue> args)->ScriptValue {
            auto state=owner();state->stage(MenuMessage{state->lookup(std::get<std::string>(args[0])),state->lookup(std::get<std::string>(args[1]))});return{};
        }}
    };
    _state->instance=content.activate(behavior,host,_state->cancellation);_state->invoke("start",{},now);
}
void PublicServerMenu::setEventTime(std::uint32_t now) noexcept { _state->invocationTime = now; }
const std::vector<std::shared_ptr<Button>> &PublicServerMenu::registrations() const { return _controls->registrations(); }
PublicServerMenu::~PublicServerMenu(){cancel();}
void PublicServerMenu::event(SDL_Renderer &renderer,const SDL_Event &event,std::uint32_t now) {
    if(_state->stopped())return;
    _state->invocationTime=now;buttons.event(renderer,event);
}
void PublicServerMenu::update(std::uint32_t now) {
    auto &state=*_state;if(state.stopped())return;state.invocationTime=now;
    if(state.page)for(int i=0;i<2;++i) {
        auto &row=state.page->rows[i];const auto elapsed=now-row.start;
        if(!row.moving || elapsed>=0x80000000U)continue;
        const bool done=elapsed>=row.duration;
        const auto position=[&](int origin,float rate,int target){return done?target:origin+static_cast<int>(static_cast<double>(elapsed)*rate);};
        if(auto icon=buttons.get(iconId(i)))icon->bounds={position(-350,row.iconRateX,100),position(120+30*i,row.iconRateY,130+30*i),16,16};
        if(auto text=buttons.get(textId(i)))text->bounds={position(-300,row.textRateX,140),position(115+30*i,row.textRateY,125+30*i),300,32};
        row.moving=!done;
    }
    if (!_controls->embedded()) { messages.update(now);buttons.updateTooltip(now); }
}
void PublicServerMenu::cancel(){_state->cancelled=true;if(_state->instance)_state->instance->cancel();if(_state->page)for(auto &row:_state->page->rows)row.moving=false;_state->request.reset();_state->returning=false;_controls->cancel();}
bool PublicServerMenu::animating() const {
    return !_state->stopped() && ((_state->page && std::any_of(_state->page->rows.begin(),_state->page->rows.end(),[](const auto &row){return row.moving;})) || messages.animating() || buttons.tooltipAnimating());
}
bool PublicServerMenu::takeReturnRequest(){return std::exchange(_state->returning,false) && !_state->stopped();}
std::optional<PublicServerDestination> PublicServerMenu::takeRequest(){auto request=std::exchange(_state->request,{});return _state->stopped()?std::nullopt:request;}
std::optional<std::string> PublicServerMenu::takeError(){return std::exchange(_state->error,{});}
const std::string &PublicServerMenu::provider() const{return _state->instance->provider();}
std::shared_ptr<const PublicServerMenuImages> PublicServerMenu::images() const {
    return _state->page?_state->page->images:_state->cachedImages;
}
PublicServerMenuView::PublicServerMenuView(SDL_Renderer &renderer,const FontSet &fonts,const Theme &theme,const PublicServerMenu &menu)
    :_renderer(&renderer),_fonts(&fonts),_background(theme.color("Background").rgb()),_text(renderer,fonts,theme),
     _buttons(renderer,theme),_tooltips(renderer,fonts,theme),_messages(renderer,fonts,theme){prepareImages(menu);}
void PublicServerMenuView::prepareImages(const PublicServerMenu &menu) {
    if(!menu._state->page)return;
    const auto &images=*menu._state->page->images;
    for(std::size_t i=0;i<images.size();++i)if(_images[i]!=images[i]) {
        auto texture=std::make_unique<ImageTexture>(*_renderer,*images[i]);_images[i]=images[i];_textures[i]=std::move(texture);
    }
}
void PublicServerMenuView::draw(const PublicServerMenu &menu) {
    if(_fonts!=menu._state->fonts)throw std::invalid_argument("Menu view requires its page's fonts");
    prepareImages(menu);check(SDL_SetRenderClipRect(_renderer,nullptr));check(SDL_SetRenderDrawBlendMode(_renderer,SDL_BLENDMODE_NONE));
    if (!menu._controls->embedded()) { check(SDL_SetRenderDrawColor(_renderer,_background.r,_background.g,_background.b,255));check(SDL_RenderClear(_renderer)); }
    if(const auto &page=menu._state->page) {
        _text.draw(page->title);_text.draw(page->subtitle);
        for(int i=0;i<2;++i) {
            if(auto icon=menu.buttons.get(iconId(i));icon && icon->bounds.x>=0 && icon->bounds.y>=0) {
                check(SDL_SetRenderClipRect(_renderer,&icon->bounds));
                _textures.at(static_cast<std::size_t>(menu.buttons.state(icon)))->draw(icon->bounds.x,icon->bounds.y,ImageDrawMode::Opaque);
            }
            if(auto text=menu.buttons.get(textId(i));text && text->bounds.x>=0 && text->bounds.y>=0)
                _text.draw(translated(page->rows[i].label,text->bounds));
        }
    }
    if(auto back=menu.buttons.get("onboarding_return"); !menu._controls->embedded() && back) {
        check(SDL_SetRenderClipRect(_renderer,&returnBounds));_buttons.button(returnBounds,menu.buttons.state(back));_text.draw(menu._state->back);
    }
    check(SDL_SetRenderClipRect(_renderer,nullptr));if (!menu._controls->embedded()) { _tooltips.draw(menu.buttons);_messages.draw(menu.messages); }
}
} // namespace HackerElite
