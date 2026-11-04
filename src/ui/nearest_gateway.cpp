// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/nearest_gateway.h"
#include "game/gateway_locations.h"
#include <array>
#include <limits>
#include <utility>
#include <variant>

namespace HackerElite {
namespace {
constexpr auto behavior = "org.hackerelite.base:onboarding.gateway-selection";
constexpr SDL_Rect mapBounds{23,50,978,519}, helpBounds{50,589,400,70}, returnBounds{864,10,150,20};
struct Location { SDL_Rect marker; RemoteText label; std::string tooltip; };
struct GatewayPage { RemoteText title, help; CatalogSelection helpMessage; std::uint32_t duration; std::shared_ptr<const Image> image; };
struct GatewayMessage { CatalogSelection title, body; };
using Effect = std::variant<GatewaySelection,GatewayMessage>;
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
    ScriptCancellation cancellation;
    std::unique_ptr<BehaviorInstance> instance;
    CaptionReveal caption;
    RemoteText back, shown;
    std::optional<GatewayPage> page, pending;
    std::array<std::optional<Location>,8> locations, pendingLocations;
    std::optional<std::array<WorldPoint,8>> worldPoints;
    std::optional<Effect> staged;
    std::optional<GatewaySelection> request;
    std::optional<std::string> error;
    std::uint32_t now = 0;
    bool invoking = false, starting = false, failed = false, cancelled = false, returning = false, selected = false, retryExplanation = false;
    State(const IcuData &runtime, const ContentSet &packs, const FontSet &faces, const Resources *mount,
        std::string language, bool force, GatewayMapVariant selected, ButtonManager &controls, MessageBox &dialogs, ScriptCancellation token)
        : data(runtime), content(&packs), fonts(&faces), resources(mount), locale(std::move(language)),
          reference(!force && locale=="en"), variant(selected), buttons(&controls), messages(&dialogs),
          cancellation(std::move(token)), caption(runtime," ") {}
    bool stopped() const { return cancelled || (cancellation && cancellation->load()); }
    CatalogSelection lookup(std::string_view id) const { return content->lookup(behavior,locale,id); }
    RemoteText prepare(const CatalogSelection &selected, RemoteTextStyle style, SDL_Rect bounds) const {
        return prepareRemoteText(data,*fonts,selected,style,bounds,reference);
    }
    void stage(Effect effect) {
        if (starting || staged) throw std::runtime_error("Gateway activate accepts one effect");
        staged = std::move(effect);
    }
    void reject(const std::exception &failure) {
        instance->cancel(); caption.cancel();
        if (stopped()) return;
        failed=true; error=failure.what();
        messages->show(content->catalogs().lookup(locale,"org.hackerelite.base:ui.action.failed.title"),
            content->catalogs().lookup(locale,"org.hackerelite.base:ui.action.failed.body"),now);
    }
    void publish() {
        page=std::move(pending); locations=std::move(pendingLocations);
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
                if (auto state=weak.lock()) state->invoke("activate",{static_cast<std::int64_t>(i)},state->now);
            });
        }
        auto initial=page->helpMessage; initial.message.text=" ";
        shown=prepare(initial,RemoteTextStyle::Body,helpBounds);
        passive("nearestgateway_helptext",helpBounds," ");
        buttons->get("nearestgateway_helptext")->tooltip=" ";
        caption.start(page->help.text,now,page->duration);
    }
    void invoke(std::string_view operation, std::vector<ScriptValue> args, std::uint32_t time) {
        if (stopped() || failed || (selected && operation == "activate")) return;
        if (invoking) throw std::logic_error("Gateway script is already running");
        invoking=true; starting=operation=="start"; now=time;
        struct Invocation {
            State *state;
            explicit Invocation(State &owner) : state(&owner) {}
            Invocation(const Invocation &)=delete;
            Invocation &operator=(const Invocation &)=delete;
            ~Invocation() { state->invoking=false; state->starting=false; state->pending.reset(); state->pendingLocations={}; state->staged.reset(); }
        } invocation(*this);
        try {
            instance->invoke(operation,args,cancellation);
            if (stopped()) return;
            if (starting) {
                for (const auto &location : pendingLocations) if (location && !pending)
                    throw std::runtime_error("Gateway locations require a presented map");
                if (pending) publish();
            } else if (staged) {
                if (auto *selection=std::get_if<GatewaySelection>(&*staged)) request=*selection;
                else { const auto &message=std::get<GatewayMessage>(*staged); messages->show(message.title,message.body,now); }
            }
        } catch (const std::exception &failure) { reject(failure); }
    }
};
NearestGateway::NearestGateway(const IcuData &data, const ContentSet &content, std::string locale, const FontSet &fonts,
    bool force, GatewayMapVariant variant, const Resources *resources, std::uint32_t now, ScriptCancellation cancellation)
    : messages(data,buttons,fonts,content.catalogs(),locale,1024,768,force) {
    if (variant!=GatewayMapVariant::Defcon && variant!=GatewayMapVariant::Original) throw std::invalid_argument("Unknown gateway map variant");
    const auto selected=content.behavior(behavior);
    if (!selected.requirements.contains("gateway-selection-v1") || selected.declaration.exports.size()!=2)
        throw std::runtime_error("Gateway provider requires gateway-selection-v1 and start/activate exports");
    for (const auto operation : {"start","activate"}) {
        const auto found=selected.declaration.exports.find(operation);
        const auto args=std::string_view(operation)=="activate"?std::vector{ScriptKind::Integer}:std::vector<ScriptKind>{};
        if (found==selected.declaration.exports.end() || found->second.arguments!=args || found->second.result!=ScriptKind::Nil)
            throw std::runtime_error("Gateway provider requires start() -> nil and activate(integer) -> nil");
    }
    _state=std::make_shared<State>(data,content,fonts,resources,std::move(locale),force,variant,buttons,messages,std::move(cancellation));
    _state->self=_state;
    _state->back=prepareRemoteText(data,fonts,content.catalogs().lookup(_state->locale,"org.hackerelite.base:onboarding.return.label"),RemoteTextStyle::Button,returnBounds,_state->reference);
    buttons.enableTooltips(data,fonts,_state->locale,768,_state->reference);
    auto back=buttons.add("onboarding_return",returnBounds); back->caption=_state->back.text;
    back->tooltip=content.catalogs().lookup(_state->locale,"org.hackerelite.base:onboarding.return.tooltip").message.text; buttons.validateTooltip(back->tooltip);
    const std::weak_ptr<State> weak=_state;
    back->on(PointerAction::Up,[weak](Button &) { if (auto state=weak.lock();state && !state->stopped()) state->returning=true; });
    const auto owner=[weak] {
        auto state=weak.lock();
        if (!state || !state->invoking || state->stopped()) throw std::runtime_error("Gateway hosts require an exported invocation");
        return state;
    };
    std::vector<ScriptHostFunction> host{
        {"coordinate",{ScriptKind::Integer,ScriptKind::String},ScriptKind::Integer,[owner](std::span<const ScriptValue> args)->ScriptValue {
            auto state=owner(); const auto index=std::get<std::int64_t>(args[0]); const auto &axis=std::get<std::string>(args[1]);
            if(index<0 || index>=8 || (axis!="x" && axis!="y")) throw std::runtime_error("Gateway coordinate requires index 0..7 and x/y axis");
            if(!state->worldPoints) state->worldPoints=resolveGatewayLocations(*state->content,state->variant==GatewayMapVariant::Defcon,state->cancellation);
            const auto &point=(*state->worldPoints)[index]; return std::int64_t(axis=="x"?point.x:point.y);
        }},
        {"defcon_map",{},ScriptKind::Boolean,[owner](std::span<const ScriptValue>)->ScriptValue { return owner()->variant==GatewayMapVariant::Defcon; }},
        {"present",{ScriptKind::String,ScriptKind::String,ScriptKind::Integer},ScriptKind::Nil,[owner](std::span<const ScriptValue> args)->ScriptValue {
            auto state=owner(); const auto duration=std::get<std::int64_t>(args[2]);
            if (!state->starting || state->pending || duration<0 || duration>std::numeric_limits<std::int32_t>::max())
                throw std::runtime_error("Gateway present requires start, one map and a 0..2147483647-ms duration");
            const auto help=state->lookup(std::get<std::string>(args[1]));
            auto title=state->prepare(state->lookup(std::get<std::string>(args[0])),RemoteTextStyle::Title,{40,10,350,25});
            auto body=state->prepare(help,RemoteTextStyle::Body,helpBounds);
            if (!state->resources) throw std::runtime_error("Gateway map requires selected retail resources");
            const auto path=state->variant==GatewayMapVariant::Defcon?"graphics/worldmaplarge_defcon.tif":"graphics/worldmaplarge.tif";
            auto image=std::make_shared<const Image>(decodeTiff(state->resources->read(path),path));
            state->pending=GatewayPage{std::move(title),std::move(body),help,static_cast<std::uint32_t>(duration),std::move(image)};
            return {};
        }},
        {"location",{ScriptKind::Integer,ScriptKind::Integer,ScriptKind::Integer,ScriptKind::String,ScriptKind::String},ScriptKind::Nil,
            [owner](std::span<const ScriptValue> args)->ScriptValue {
                auto state=owner(); const auto index=std::get<std::int64_t>(args[0]), x=std::get<std::int64_t>(args[1]), y=std::get<std::int64_t>(args[2]);
                if (!state->starting || index<0 || index>7 || state->pendingLocations[index] || x<0 || x>594 || y<0 || y>315)
                    throw std::runtime_error("Gateway location requires start, unique index 0..7 and a point within 594x315");
                const SDL_Rect marker{23+static_cast<int>(x*978/594),50+static_cast<int>(y*519/315),7,7};
                const auto label=state->lookup(std::get<std::string>(args[3]));
                auto tooltip=state->content->format(behavior,state->locale,std::get<std::string>(args[4]),{{"city",label.message.text}}).message.text;
                state->buttons->validateTooltip(tooltip);
                state->pendingLocations[index]=Location{marker,state->prepare(label,RemoteTextStyle::Location,{marker.x-10,marker.y+8,1024-marker.x+10,20}),std::move(tooltip)};
                return {};
            }},
        {"request_gateway",{ScriptKind::Integer},ScriptKind::Nil,[owner](std::span<const ScriptValue> args)->ScriptValue {
            auto state=owner(); const auto index=std::get<std::int64_t>(args[0]);
            if (index<0 || index>7 || !state->locations[index]) throw std::runtime_error("Gateway request requires a visible location 0..7");
            state->stage(GatewaySelection{static_cast<unsigned>(index),state->variant==GatewayMapVariant::Defcon}); return {};
        }},
        {"show_message",{ScriptKind::String,ScriptKind::String},ScriptKind::Nil,[owner](std::span<const ScriptValue> args)->ScriptValue {
            auto state=owner(); state->stage(GatewayMessage{state->lookup(std::get<std::string>(args[0])),state->lookup(std::get<std::string>(args[1]))}); return {};
        }}
    };
    _state->instance=content.activate(behavior,std::move(host),_state->cancellation); _state->invoke("start",{},now);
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
    _state->cancelled=true; _state->caption.cancel(); if (_state->instance) _state->instance->cancel();
    _state->request.reset(); _state->returning=false; _state->retryExplanation=false; messages.close(); buttons.clear();
}
bool NearestGateway::animating() const { return !_state->stopped() && (_state->caption.active() || messages.animating() || buttons.tooltipAnimating()); }
bool NearestGateway::takeReturnRequest() { return std::exchange(_state->returning,false) && !_state->stopped(); }
std::optional<GatewaySelection> NearestGateway::takeRequest() { auto request=std::exchange(_state->request,{}); return _state->stopped()?std::nullopt:request; }
std::optional<std::string> NearestGateway::takeError() { return std::exchange(_state->error,{}); }
const std::string &NearestGateway::provider() const { return _state->instance->provider(); }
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
