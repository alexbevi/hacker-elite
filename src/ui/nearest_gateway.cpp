// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/nearest_gateway.h"
#include "game/gateway_locations.h"
#include <array>
#include <utility>

namespace HackerElite {
namespace {
constexpr auto prefix = "org.hackerelite.base:gateway.";
constexpr std::array cities{"london","tokyo","los-angeles","new-york","chicago","moscow","hong-kong","sydney"};
constexpr SDL_Rect mapBounds{23,50,978,519}, helpBounds{50,589,400,70}, returnBounds{864,10,150,20};
struct Location { SDL_Rect marker; RemoteText label; std::string tooltip; };
struct GatewayPage { RemoteText title, help; CatalogSelection helpMessage; std::shared_ptr<const Image> image; };
std::string locationId(unsigned index) { return "nearestgateway_location " + std::to_string(index); }
void check(bool success) { if (!success) throw std::runtime_error(SDL_GetError()); }
}
struct NearestGateway::State {
    std::weak_ptr<State> self;
    IcuData data;
    const ContentSet *content;
    const FontSet *fonts;
    const Resources *resources;
    std::string locale;
    bool reference;
    GatewayMapVariant variant;
    ButtonManager *buttons;
    MessageBox *messages;
    CaptionReveal caption;
    RemoteText back, shown;
    std::optional<GatewayPage> page;
    std::array<std::optional<Location>,8> locations;
    std::optional<GatewaySelection> request;
    std::optional<std::string> error;
    std::uint32_t now = 0;
    bool failed = false, cancelled = false, returning = false, selected = false, retryExplanation = false;
    State(const IcuData &runtime, const ContentSet &packs, const FontSet &faces, const Resources *mount,
        std::string language, bool force, GatewayMapVariant selected, ButtonManager &controls, MessageBox &dialogs)
        : data(runtime), content(&packs), fonts(&faces), resources(mount), locale(std::move(language)),
          reference(!force && locale=="en"), variant(selected), buttons(&controls), messages(&dialogs),
          caption(runtime," ") {}
    bool stopped() const { return cancelled; }
    CatalogSelection lookup(std::string_view id) const { return content->catalogs().lookup(locale,std::string(prefix)+std::string(id)); }
    RemoteText prepare(const CatalogSelection &selected, RemoteTextStyle style, SDL_Rect bounds) const {
        return prepareRemoteText(data,*fonts,selected,style,bounds,reference);
    }
    void reject(const std::exception &failure) {
        caption.cancel();
        if (stopped()) return;
        failed=true; error=failure.what();
        messages->showError(content->catalogs().lookup(locale,"org.hackerelite.base:ui.action.failed.title"),
            content->catalogs().lookup(locale,"org.hackerelite.base:ui.action.failed.body"),now);
    }
    void publish(GatewayPage next,std::array<std::optional<Location>,8> nextLocations,RemoteText initial) {
        page=std::move(next); locations=std::move(nextLocations); shown=std::move(initial);
        const auto passive=[&](const char *id, SDL_Rect bounds, std::string caption={}) {
            auto button=buttons->add(id,bounds); button->caption=std::move(caption);
            for (auto action : {PointerAction::Up,PointerAction::Down,PointerAction::Move}) button->on(action,{});
        };
        passive("nearestgateway_maintitle",page->title.bounds,page->title.text);
        passive("nearestgateway_black",{470,280,140,140});
        passive("nearestgateway_largemap",mapBounds);
        for (unsigned i=0;i<locations.size();++i) if (locations[i]) {
            const auto &location=*locations[i];
            auto button=buttons->add(locationId(i),location.marker); button->caption=location.label.text; button->tooltip=location.tooltip;
            button->on(PointerAction::Up,[weak=self,i](Button &) {
                if (auto state=weak.lock();state && !state->stopped() && !state->failed && !state->selected)
                    state->request=GatewaySelection{i,state->variant==GatewayMapVariant::Defcon};
            });
        }
        passive("nearestgateway_helptext",helpBounds," ");
        buttons->get("nearestgateway_helptext")->tooltip=" ";
        caption.start(page->help.text,now,2000);
    }
    void start() {
        const auto help=lookup("help");
        auto title=prepare(lookup("title"),RemoteTextStyle::Title,{40,10,350,25});
        auto body=prepare(help,RemoteTextStyle::Body,helpBounds);
        if (!resources) throw std::runtime_error("Gateway map requires selected retail resources");
        const auto path=variant==GatewayMapVariant::Defcon?"graphics/worldmaplarge_defcon.tif":"graphics/worldmaplarge.tif";
        auto image=std::make_shared<const Image>(decodeTiff(resources->read(path),path));
        const auto points=resolveGatewayLocations(*content,variant==GatewayMapVariant::Defcon);
        std::array<std::optional<Location>,8> nextLocations;
        for (unsigned i=0;i<points.size();++i) {
            const auto &point=points[i];
            const SDL_Rect marker{23+point.x*978/594,50+point.y*519/315,7,7};
            const auto label=lookup(std::string("city.")+cities[i]);
            auto tooltip=content->catalogs().format(locale,std::string(prefix)+"location-tooltip",{{"city",label.message.text}}).message.text;
            buttons->validateTooltip(tooltip);
            nextLocations[i]=Location{marker,prepare(label,RemoteTextStyle::Location,{marker.x-10,marker.y+8,1024-marker.x+10,20}),std::move(tooltip)};
        }
        auto initial=help; initial.message.text=" ";
        auto shown=prepare(initial,RemoteTextStyle::Body,helpBounds);
        publish(GatewayPage{std::move(title),std::move(body),help,std::move(image)},std::move(nextLocations),std::move(shown));
    }
};
NearestGateway::NearestGateway(const IcuData &data, const ContentSet &content, std::string locale, const FontSet &fonts,
    bool force, GatewayMapVariant variant, const Resources *resources, std::uint32_t now)
    : messages(data,buttons,fonts,content.catalogs(),locale,1024,768,force) {
    if (variant!=GatewayMapVariant::Defcon && variant!=GatewayMapVariant::Original) throw std::invalid_argument("Unknown gateway map variant");
    _state=std::make_shared<State>(data,content,fonts,resources,std::move(locale),force,variant,buttons,messages);
    _state->self=_state; _state->now=now;
    _state->back=prepareRemoteText(data,fonts,content.catalogs().lookup(_state->locale,"org.hackerelite.base:onboarding.return.label"),RemoteTextStyle::Button,returnBounds,_state->reference);
    buttons.enableTooltips(data,fonts,_state->locale,768,_state->reference);
    auto back=buttons.add("onboarding_return",returnBounds); back->caption=_state->back.text;
    back->tooltip=content.catalogs().lookup(_state->locale,"org.hackerelite.base:onboarding.return.tooltip").message.text; buttons.validateTooltip(back->tooltip);
    const std::weak_ptr<State> weak=_state;
    back->on(PointerAction::Up,[weak](Button &) { if (auto state=weak.lock();state && !state->stopped()) state->returning=true; });
    try { _state->start(); }
    catch (const std::exception &failure) { _state->reject(failure); }
}
NearestGateway::~NearestGateway() { cancel(); }
void NearestGateway::event(SDL_Renderer &renderer,const SDL_Event &event,std::uint32_t now) {
    if (_state->stopped()) return;
    _state->now=now; buttons.event(renderer,event);
}
void NearestGateway::update(std::uint32_t now) {
    auto &state=*_state; if (state.stopped()) return; state.now=now;
    if (!state.failed) {
        try {
            state.caption.update(now);
            if (state.page && state.shown.text!=state.caption.text()) {
                auto prefix=state.page->helpMessage; prefix.message.text=state.caption.text();
                auto shown=state.prepare(prefix,RemoteTextStyle::Body,helpBounds);
                if (shown.shaped && state.page->help.shaped) {
                    const auto &full=*state.page->help.shaped;
                    if (shown.shaped->above>full.above || shown.shaped->lineHeight>full.lineHeight
                        || *full.baseline+static_cast<int>(shown.shaped->lines.size()-1)*full.lineHeight+shown.shaped->below>full.bounds.y+full.bounds.h)
                        throw std::runtime_error("Gateway help prefix exceeds accepted layout");
                    shown.shaped->baseline=full.baseline; shown.shaped->lineHeight=full.lineHeight;
                }
                state.shown=std::move(shown); buttons.get("nearestgateway_helptext")->caption=state.caption.text();
            }
        } catch (const std::exception &failure) { state.reject(failure); }
    }
    messages.update(now); buttons.updateTooltip(now);
}
void NearestGateway::cancel() {
    _state->cancelled=true; _state->caption.cancel();
    _state->request.reset(); _state->returning=false; _state->retryExplanation=false; messages.close(); buttons.clear();
}
bool NearestGateway::animating() const { return !_state->stopped() && (_state->caption.active() || messages.animating() || buttons.tooltipAnimating()); }
bool NearestGateway::takeReturnRequest() { return std::exchange(_state->returning,false) && !_state->stopped(); }
std::optional<GatewaySelection> NearestGateway::takeRequest() { auto request=std::exchange(_state->request,{}); return _state->stopped()?std::nullopt:request; }
std::optional<std::string> NearestGateway::takeError() { return std::exchange(_state->error,{}); }
const std::string &NearestGateway::text() const { return _state->shown.text; }
void NearestGateway::commitSelection() { _state->selected=true; _state->request.reset(); }
bool NearestGateway::takeExplanationRetry() { return std::exchange(_state->retryExplanation,false) && !_state->stopped(); }
void NearestGateway::reportExplanationFailure(std::uint32_t now) {
    if (_state->stopped()) return;
    const std::weak_ptr<State> weak=_state;
    messages.showYesNo(_state->content->catalogs().lookup(_state->locale,"org.hackerelite.base:ui.action.failed.title"),
        _state->content->catalogs().lookup(_state->locale,"org.hackerelite.base:gateway.explanation.failed"),now,
        [weak] { if (auto state=weak.lock();state && !state->stopped()) { state->messages->close(); state->retryExplanation=true; } },
        [weak] { if (auto state=weak.lock();state && !state->stopped()) { state->messages->close(); state->returning=true; } });
}
NearestGatewayView::NearestGatewayView(SDL_Renderer &renderer,const FontSet &fonts,const Theme &theme,const NearestGateway &page)
    : _renderer(&renderer), _fonts(&fonts), _background(theme.color("Background").rgb()),
      _image(page._state->page?page._state->page->image:nullptr), _map(_image?std::make_unique<ImageTexture>(renderer,*_image,ImageSampling::Linear):nullptr),
      _text(renderer,fonts,theme), _buttons(renderer,theme), _tooltips(renderer,fonts,theme), _messages(renderer,fonts,theme) {}
void NearestGatewayView::draw(const NearestGateway &page) {
    const auto &state=*page._state;
    if (_fonts!=state.fonts || _image!=(state.page?state.page->image:nullptr)) throw std::invalid_argument("Gateway view requires its accepted page resources");
    check(SDL_SetRenderClipRect(_renderer,nullptr)); check(SDL_SetRenderDrawBlendMode(_renderer,SDL_BLENDMODE_NONE));
    check(SDL_SetRenderDrawColor(_renderer,_background.r,_background.g,_background.b,255)); check(SDL_RenderClear(_renderer));
    if (state.page) {
        _text.draw(state.page->title);
        check(SDL_SetRenderClipRect(_renderer,&mapBounds)); _map->draw(mapBounds.x,mapBounds.y,mapBounds.w,mapBounds.h,ImageDrawMode::Opaque);
        check(SDL_SetRenderDrawColor(_renderer,81,138,215,255)); const SDL_FRect border{23,50,978,519}; check(SDL_RenderRect(_renderer,&border));
        for (const auto &location : state.locations) if (location) {
            check(SDL_SetRenderClipRect(_renderer,nullptr)); check(SDL_SetRenderDrawBlendMode(_renderer,SDL_BLENDMODE_NONE));
            check(SDL_SetRenderDrawColor(_renderer,255,255,255,255));
            const SDL_FRect marker{static_cast<float>(location->marker.x),static_cast<float>(location->marker.y),7,7}; check(SDL_RenderFillRect(_renderer,&marker));
            _text.draw(location->label);
        }
        _text.draw(state.shown);
    }
    check(SDL_SetRenderClipRect(_renderer,&returnBounds)); _buttons.button(returnBounds,page.buttons.state(page.buttons.get("onboarding_return"))); _text.draw(state.back);
    check(SDL_SetRenderClipRect(_renderer,nullptr)); _tooltips.draw(page.buttons); _messages.draw(page.messages);
}
} // namespace HackerElite
