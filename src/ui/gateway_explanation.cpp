// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/gateway_explanation.h"
#include <utility>

namespace HackerElite {
namespace {
constexpr auto prefix = "org.hackerelite.base:gateway.explanation.";
constexpr SDL_Rect titleBounds{80,60,350,25}, subtitleBounds{80,80,350,20}, bodyBounds{100,130,380,270};
constexpr SDL_Rect doneBounds{270,380,100,20}, serverBounds{490,320,100,100}, returnBounds{864,10,150,20};
struct Page { RemoteText title, subtitle, body, done; std::string tooltip; std::shared_ptr<const Image> server; };
void check(bool value) { if (!value) throw std::runtime_error(SDL_GetError()); }
}
struct GatewayExplanation::State {
    std::weak_ptr<State> self;
    IcuData data;
    const ContentSet *content;
    const FontSet *fonts;
    const Resources *resources;
    std::string locale;
    bool reference;
    ButtonManager *buttons;
    MessageBox *messages;
    RemoteText back;
    std::optional<Page> page;
    std::optional<std::string> error;
    std::string empty;
    std::uint32_t now = 0;
    bool failed = false, cancelled = false, returning = false, connection = false;
    State(const IcuData &runtime, const ContentSet &packs, const FontSet &faces, const Resources *mount,
        std::string language, bool force, ButtonManager &controls, MessageBox &dialogs)
        : data(runtime), content(&packs), fonts(&faces), resources(mount), locale(std::move(language)),
          reference(!force && locale=="en"), buttons(&controls), messages(&dialogs) {}
    bool stopped() const { return cancelled; }
    CatalogSelection lookup(std::string_view id) const { return content->catalogs().lookup(locale,std::string(prefix)+std::string(id)); }
    RemoteText prepare(std::string_view id, RemoteTextStyle style, SDL_Rect bounds) const {
        return prepareRemoteText(data,*fonts,lookup(id),style,bounds,reference);
    }
    void reject(const std::exception &failure) {
        if (stopped()) return;
        failed=true; error=failure.what();
        messages->showError(content->catalogs().lookup(locale,"org.hackerelite.base:ui.action.failed.title"),
            content->catalogs().lookup(locale,"org.hackerelite.base:ui.action.failed.body"),now);
    }
    void publish(Page next) {
        page=std::move(next);
        const auto passive=[&](const char *id, SDL_Rect bounds, std::string caption={}) {
            auto button=buttons->add(id,bounds); button->caption=std::move(caption);
            for (auto action:{PointerAction::Up,PointerAction::Down,PointerAction::Move}) button->on(action,{});
        };
        if (page->server) passive("start_target",serverBounds," ");
        passive("gateway_maintitle",titleBounds,page->title.text);
        passive("gateway_subtitle",subtitleBounds,page->subtitle.text);
        passive("gateway_explanation",bodyBounds,page->body.text);
        auto done=buttons->add("gateway_done",doneBounds); done->caption=page->done.text; done->tooltip=page->tooltip;
        done->on(PointerAction::Up,[weak=self](Button &) { if (auto state=weak.lock();state && !state->stopped() && !state->failed) state->connection=true; });
    }
    void start() {
        auto tooltip=lookup("done-tooltip").message.text; buttons->validateTooltip(tooltip);
        Page next{prepare("title",RemoteTextStyle::Title,titleBounds),prepare("subtitle",RemoteTextStyle::Subtitle,subtitleBounds),
            prepare("body",RemoteTextStyle::Body,bodyBounds),prepare("done",RemoteTextStyle::Button,doneBounds),std::move(tooltip),{}};
        if (!resources) throw std::runtime_error("Gateway server image requires selected retail resources");
        auto image=std::make_shared<Image>(decodeTiff(resources->read("graphics/start/publicaccessserver.tif"),"start/publicaccessserver.tif"));
        image->setAlpha(0.85f); next.server=std::move(image);
        publish(std::move(next));
    }
};
GatewayExplanation::GatewayExplanation(const IcuData &data, const ContentSet &content, std::string locale,
    const FontSet &fonts, bool force, const Resources *resources, std::uint32_t now)
    : messages(data,buttons,fonts,content.catalogs(),locale,1024,768,force) {
    _state=std::make_shared<State>(data,content,fonts,resources,locale,force,buttons,messages); _state->self=_state; _state->now=now;
    _state->back=prepareRemoteText(data,fonts,content.catalogs().lookup(locale,"org.hackerelite.base:onboarding.return.label"),RemoteTextStyle::Button,returnBounds,_state->reference);
    auto back=buttons.add("onboarding_return",returnBounds); back->caption=_state->back.text;
    back->tooltip=content.catalogs().lookup(locale,"org.hackerelite.base:onboarding.return.tooltip").message.text;
    buttons.enableTooltips(data,fonts,locale,768,_state->reference); buttons.validateTooltip(back->tooltip);
    const std::weak_ptr<State> weak=_state;
    back->on(PointerAction::Up,[weak](Button &) { if (auto state=weak.lock();state && !state->stopped()) state->returning=true; });
    try { _state->start(); }
    catch (const std::exception &failure) { _state->reject(failure); }
}
GatewayExplanation::~GatewayExplanation() { cancel(); }
void GatewayExplanation::event(SDL_Renderer &renderer,const SDL_Event &event,std::uint32_t now) {
    if (_state->stopped()) return;
    _state->now=now;
    if (event.type==SDL_EVENT_KEY_DOWN && event.key.windowID==SDL_GetWindowID(SDL_GetRenderWindow(&renderer))
        && (event.key.key==SDLK_RETURN || event.key.key==SDLK_KP_ENTER)) buttons.activate("gateway_done");
    else buttons.event(renderer,event);
}
void GatewayExplanation::update(std::uint32_t now) { if (!_state->stopped()) { _state->now=now; messages.update(now); buttons.updateTooltip(now); } }
void GatewayExplanation::cancel() {
    _state->cancelled=true;
    _state->connection=false; _state->returning=false; messages.close(); buttons.clear();
}
bool GatewayExplanation::animating() const { return !_state->stopped() && (messages.animating() || buttons.tooltipAnimating()); }
bool GatewayExplanation::takeReturnRequest() { return std::exchange(_state->returning,false) && !_state->stopped(); }
bool GatewayExplanation::takeConnectionRequest() { return std::exchange(_state->connection,false) && !_state->stopped(); }
std::optional<std::string> GatewayExplanation::takeError() { return std::exchange(_state->error,{}); }
const std::string &GatewayExplanation::text() const { return _state->page?_state->page->body.text:_state->empty; }
GatewayExplanationView::GatewayExplanationView(SDL_Renderer &renderer,const FontSet &fonts,const Theme &theme,const GatewayExplanation &page)
    : _renderer(&renderer), _fonts(&fonts), _background(theme.color("Background").rgb()),
      _image(page._state->page?page._state->page->server:nullptr), _server(_image?std::make_unique<ImageTexture>(renderer,*_image):nullptr),
      _text(renderer,fonts,theme), _buttons(renderer,theme), _tooltips(renderer,fonts,theme), _messages(renderer,fonts,theme) {}
void GatewayExplanationView::draw(const GatewayExplanation &page) {
    if (_fonts!=page._state->fonts) throw std::invalid_argument("Gateway explanation view requires its page's fonts");
    check(SDL_SetRenderClipRect(_renderer,nullptr)); check(SDL_SetRenderDrawBlendMode(_renderer,SDL_BLENDMODE_NONE));
    check(SDL_SetRenderDrawColor(_renderer,_background.r,_background.g,_background.b,255)); check(SDL_RenderClear(_renderer));
    if (_server && page.buttons.get("start_target")) { check(SDL_SetRenderClipRect(_renderer,&serverBounds)); _server->draw(serverBounds.x,serverBounds.y,ImageDrawMode::Opaque); }
    const auto action=[&](const char *id,const RemoteText &label) {
        if (auto button=page.buttons.get(id)) { check(SDL_SetRenderClipRect(_renderer,&button->bounds)); _buttons.button(button->bounds,page.buttons.state(button)); _text.draw(label); }
    };
    if (const auto &parts=page._state->page) { _text.draw(parts->title); _text.draw(parts->subtitle); _text.draw(parts->body); action("gateway_done",parts->done); }
    action("onboarding_return",page._state->back);
    check(SDL_SetRenderClipRect(_renderer,nullptr)); _tooltips.draw(page.buttons); _messages.draw(page.messages);
}
} // namespace HackerElite
