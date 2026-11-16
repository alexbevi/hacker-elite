// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/public_server_about.h"
#include "ui/remote_text.h"
#include <utility>

namespace HackerElite {
namespace {
constexpr SDL_Rect titleBounds{80,60,350,25}, subtitleBounds{80,80,350,20}, bodyBounds{50,120,400,245};
constexpr SDL_Rect okBounds{300,370,40,20}, returnBounds{864,10,150,20};
using Style = RemoteTextStyle;
using Part = RemoteText;
struct Page { Part title, subtitle, body, ok; CatalogSelection bodyMessage; std::string tooltip; };
void check(bool value) { if (!value) throw std::runtime_error(SDL_GetError()); }
}
struct PublicServerAbout::State {
    std::weak_ptr<State> self;
    IcuData data;
    const CatalogSet *catalogs;
    const FontSet *fonts;
    std::string locale;
    bool reference;
    PublicServerControls *controls = nullptr;
    ButtonManager *buttons;
    CaptionReveal caption;
    std::optional<Page> page;
    Part shown{{},Style::Body,FontRole::Small,bodyBounds,true,{},{}}, back;
    std::optional<std::string> error;
    bool cancelled = false, failed = false, returning = false, menu = false;
    State(const IcuData &runtime, const CatalogSet &text, const FontSet &faces, std::string language,
          bool force, ButtonManager &buttons)
        : data(runtime),catalogs(&text),fonts(&faces),locale(std::move(language)),reference(!force && locale=="en"),
          buttons(&buttons),caption(runtime),back{{},Style::Button,FontRole::Small,returnBounds,false,{},{}} {}
    bool stopped() const { return cancelled; }
    Part prepare(const CatalogSelection &selected, Style style, SDL_Rect bounds) const {
        return prepareRemoteText(data,*fonts,selected,style,bounds,reference);
    }
    CatalogSelection lookup(std::string_view id) const { return catalogs->lookup(locale,id); }
    void activate() { if (!stopped() && !failed) menu = true; }
    void present(std::uint32_t now) {
        const auto body = lookup("org.hackerelite.base:public-server.about.body");
        const auto tooltip = lookup("org.hackerelite.base:public-server.about.ok-tooltip").message.text;
        buttons->validateTooltip(tooltip);
        Page next{prepare(lookup("org.hackerelite.base:public-server.title"),Style::Title,titleBounds),
                  prepare(lookup("org.hackerelite.base:public-server.about.subtitle"),Style::Subtitle,subtitleBounds),
                  prepare(body,Style::Body,bodyBounds),
                  prepare(lookup("org.hackerelite.base:public-server.about.ok"),Style::Button,okBounds),body,tooltip};
        caption.start(next.body.text,now,2000); page=std::move(next);
        const auto passive=[&](const char *id,const Part &text) {
            auto button=controls->add(id,text.bounds); button->caption=text.text;
            for (const auto action:{PointerAction::Up,PointerAction::Down,PointerAction::Move}) button->on(action,{});
        };
        passive("publicserver_maintitle",page->title); passive("publicserver_subtitle",page->subtitle);
        passive("publicserver_message",page->body);
        buttons->get("publicserver_message")->caption=caption.text();
        auto ok=controls->add("publicserver_ok",okBounds); ok->caption=page->ok.text; ok->tooltip=page->tooltip;
        ok->on(PointerAction::Up,[weak=self](Button &){if(auto state=weak.lock())state->activate();});
    }
    void reject(const std::exception &failure,std::uint32_t now) {
        caption.cancel();
        if (stopped()) return;
        failed=true;error=failure.what();
        controls->showError(lookup("org.hackerelite.base:ui.action.failed.title"),
                       lookup("org.hackerelite.base:ui.action.failed.body"),now);
    }
};
PublicServerAbout::PublicServerAbout(const IcuData &data,const CatalogSet &catalogs,std::string locale,const FontSet &fonts,
    bool force,std::uint32_t now)
    : PublicServerAbout(data,catalogs,std::move(locale),fonts,force,now,{}) {}
PublicServerAbout::PublicServerAbout(const IcuData &data,const CatalogSet &catalogs,std::string locale,const FontSet &fonts,
    bool force,std::uint32_t now,ButtonManager &buttons,MessageBox &messages)
    : PublicServerAbout(data,catalogs,std::move(locale),fonts,force,now,{&buttons,&messages}) {}
PublicServerAbout::PublicServerAbout(const IcuData &data,const CatalogSet &catalogs,std::string locale,const FontSet &fonts,
    bool force,std::uint32_t now,PublicServerPageHost pageHost)
    : _controls(std::make_unique<PublicServerControls>(data,catalogs,fonts,locale,force,pageHost)),
      buttons(_controls->buttons()),messages(_controls->messages()) {
    _state=std::make_shared<State>(data,catalogs,fonts,locale,force,buttons);
    _state->self=_state; _state->controls = _controls.get();
    const std::weak_ptr<State> weak=_state;
    if (!_controls->embedded()) {
        const auto back=catalogs.lookup(locale,"org.hackerelite.base:onboarding.return.label");
        _state->back=_state->prepare(back,Style::Button,returnBounds);
        auto button=_controls->add("onboarding_return",returnBounds);button->caption=back.message.text;
        button->tooltip=catalogs.lookup(locale,"org.hackerelite.base:onboarding.return.tooltip").message.text;
        buttons.enableTooltips(data,fonts,locale,768,_state->reference);
        buttons.validateTooltip(button->tooltip);
        button->on(PointerAction::Up,[weak](Button &){if(auto state=weak.lock();state && !state->stopped())state->returning=true;});
    }
    try { _state->present(now); }
    catch (const std::exception &failure) {
        if (_controls->embedded()) throw;
        _state->reject(failure,now);
    }
}
const std::vector<std::shared_ptr<Button>> &PublicServerAbout::registrations() const { return _controls->registrations(); }
PublicServerAbout::~PublicServerAbout(){cancel();}
void PublicServerAbout::event(SDL_Renderer &renderer,SDL_Event event,std::uint32_t){
    if (_state->stopped())return;
    if(event.type==SDL_EVENT_KEY_DOWN && event.key.windowID==SDL_GetWindowID(SDL_GetRenderWindow(&renderer))
        && (event.key.key==SDLK_RETURN || event.key.key==SDLK_KP_ENTER)) _state->activate();
    else buttons.event(renderer,event);
}
void PublicServerAbout::update(std::uint32_t now){
    auto &state=*_state;if(state.stopped())return;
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
    if (!_controls->embedded()) { messages.update(now);buttons.updateTooltip(now); }
}
void PublicServerAbout::cancel(){_state->cancelled=true;_state->caption.cancel();_controls->cancel();_state->menu=false;_state->returning=false;}
bool PublicServerAbout::animating()const{return !_state->stopped() && (_state->caption.active() || messages.animating() || buttons.tooltipAnimating());}
bool PublicServerAbout::takeReturnRequest(){return std::exchange(_state->returning,false) && !_state->stopped();}
bool PublicServerAbout::takeMenuRequest(){return std::exchange(_state->menu,false) && !_state->stopped();}
std::optional<std::string> PublicServerAbout::takeError(){return std::exchange(_state->error,{});}
const std::string &PublicServerAbout::text()const{return _state->shown.text;}

PublicServerAboutView::PublicServerAboutView(SDL_Renderer &renderer,const FontSet &fonts,const Theme &theme)
    :_renderer(&renderer),_fonts(&fonts),_background(theme.color("Background").rgb()),_text(renderer,fonts,theme),
     _buttons(renderer,theme),_tooltips(renderer,fonts,theme),_messages(renderer,fonts,theme){}
void PublicServerAboutView::draw(const PublicServerAbout &page){
    if(_fonts!=page._state->fonts)throw std::invalid_argument("About view requires its page's fonts");
    check(SDL_SetRenderClipRect(_renderer,nullptr));check(SDL_SetRenderDrawBlendMode(_renderer,SDL_BLENDMODE_NONE));
    if (!page._controls->embedded()) { check(SDL_SetRenderDrawColor(_renderer,_background.r,_background.g,_background.b,255));check(SDL_RenderClear(_renderer)); }
    const auto &state=*page._state;
    if(state.page){_text.draw(state.page->title);_text.draw(state.page->subtitle);_text.draw(state.shown);
        if(auto ok=page.buttons.get("publicserver_ok")){check(SDL_SetRenderClipRect(_renderer,&okBounds));_buttons.button(okBounds,page.buttons.state(ok));_text.draw(state.page->ok);}}
    if(auto back=page.buttons.get("onboarding_return"); !page._controls->embedded() && back){check(SDL_SetRenderClipRect(_renderer,&returnBounds));_buttons.button(returnBounds,page.buttons.state(back));_text.draw(state.back);}
    check(SDL_SetRenderClipRect(_renderer,nullptr));if (!page._controls->embedded()) { _tooltips.draw(page.buttons);_messages.draw(page.messages); }
}
} // namespace HackerElite
