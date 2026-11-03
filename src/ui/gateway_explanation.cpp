// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/gateway_explanation.h"
#include <utility>
#include <variant>

namespace HackerElite {
namespace {
constexpr auto behavior = "org.hackerelite.base:onboarding.gateway-explanation";
constexpr SDL_Rect titleBounds{80,60,350,25}, subtitleBounds{80,80,350,20}, bodyBounds{100,130,380,270};
constexpr SDL_Rect doneBounds{270,380,100,20}, serverBounds{490,320,100,100}, returnBounds{864,10,150,20};
struct Page { RemoteText title, subtitle, body, done; std::string tooltip; std::shared_ptr<const Image> server; };
struct ConnectionRequest {};
struct ExplanationMessage { CatalogSelection title, body; };
using Effect = std::variant<Page,ConnectionRequest,ExplanationMessage>;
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
    ScriptCancellation cancellation;
    std::unique_ptr<BehaviorInstance> instance;
    RemoteText back;
    std::optional<Page> page;
    std::optional<Effect> staged;
    std::optional<std::string> error;
    std::string empty;
    std::uint32_t now = 0;
    bool invoking = false, starting = false, failed = false, cancelled = false, returning = false, connection = false;
    State(const IcuData &runtime, const ContentSet &packs, const FontSet &faces, const Resources *mount,
        std::string language, bool force, ButtonManager &controls, MessageBox &dialogs, ScriptCancellation token)
        : data(runtime), content(&packs), fonts(&faces), resources(mount), locale(std::move(language)),
          reference(!force && locale=="en"), buttons(&controls), messages(&dialogs), cancellation(std::move(token)) {}
    bool stopped() const { return cancelled || (cancellation && cancellation->load()); }
    CatalogSelection lookup(std::string_view id) const { return content->lookup(behavior,locale,id); }
    RemoteText prepare(std::string_view id, RemoteTextStyle style, SDL_Rect bounds) const {
        return prepareRemoteText(data,*fonts,lookup(id),style,bounds,reference);
    }
    void stage(Effect effect) {
        if (staged) throw std::runtime_error("Gateway explanation accepts one effect per invocation");
        staged=std::move(effect);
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
        done->on(PointerAction::Up,[weak=self](Button &) { if (auto state=weak.lock()) state->invoke("activate",state->now); });
    }
    void invoke(std::string_view operation, std::uint32_t time) {
        if (stopped() || failed) return;
        if (invoking) throw std::logic_error("Gateway explanation is already running");
        invoking=true; starting=operation=="start"; now=time;
        struct Invocation {
            State *state;
            explicit Invocation(State &value) : state(&value) {}
            Invocation(const Invocation &)=delete;
            Invocation &operator=(const Invocation &)=delete;
            ~Invocation() { state->invoking=false; state->starting=false; state->staged.reset(); }
        } invocation(*this);
        try {
            instance->invoke(operation,{},cancellation);
            if (stopped() || !staged) return;
            if (auto *next=std::get_if<Page>(&*staged)) publish(std::move(*next));
            else if (std::holds_alternative<ConnectionRequest>(*staged)) connection=true;
            else { const auto &message=std::get<ExplanationMessage>(*staged); messages->show(message.title,message.body,now); }
        } catch (const std::exception &failure) {
            instance->cancel();
            if (stopped()) return;
            failed=true; error=failure.what();
            messages->show(content->catalogs().lookup(locale,"org.hackerelite.base:ui.action.failed.title"),
                content->catalogs().lookup(locale,"org.hackerelite.base:ui.action.failed.body"),now);
        }
    }
};
GatewayExplanation::GatewayExplanation(const IcuData &data, const ContentSet &content, std::string locale,
    const FontSet &fonts, bool force, const Resources *resources, std::uint32_t now, ScriptCancellation cancellation)
    : messages(data,buttons,fonts,content.catalogs(),locale,1024,768,force) {
    const auto selected=content.behavior(behavior);
    if (!selected.requirements.contains("gateway-explanation-v1") || selected.declaration.exports.size()!=2)
        throw std::runtime_error("Gateway explanation requires gateway-explanation-v1 and start/activate exports");
    for (const auto name:{"start","activate"}) {
        const auto found=selected.declaration.exports.find(name);
        if (found==selected.declaration.exports.end() || !found->second.arguments.empty() || found->second.result!=ScriptKind::Nil)
            throw std::runtime_error("Gateway explanation requires start() -> nil and activate() -> nil");
    }
    _state=std::make_shared<State>(data,content,fonts,resources,locale,force,buttons,messages,std::move(cancellation)); _state->self=_state;
    _state->back=prepareRemoteText(data,fonts,content.catalogs().lookup(locale,"org.hackerelite.base:onboarding.return.label"),RemoteTextStyle::Button,returnBounds,_state->reference);
    auto back=buttons.add("onboarding_return",returnBounds); back->caption=_state->back.text;
    back->tooltip=content.catalogs().lookup(locale,"org.hackerelite.base:onboarding.return.tooltip").message.text;
    buttons.enableTooltips(data,fonts,locale,768,_state->reference); buttons.validateTooltip(back->tooltip);
    const std::weak_ptr<State> weak=_state;
    back->on(PointerAction::Up,[weak](Button &) { if (auto state=weak.lock();state && !state->stopped()) state->returning=true; });
    const auto owner=[weak] {
        auto state=weak.lock();
        if (!state || state->stopped() || !state->invoking) throw std::runtime_error("Gateway explanation hosts require an exported invocation");
        return state;
    };
    std::vector<ScriptHostFunction> host{
        {"present",{ScriptKind::String,ScriptKind::String,ScriptKind::String,ScriptKind::String,ScriptKind::String,ScriptKind::Boolean},ScriptKind::Nil,
            [owner](std::span<const ScriptValue> args)->ScriptValue {
                auto state=owner(); if (!state->starting) throw std::runtime_error("Gateway explanation presentation is start-only");
                const auto id=[&](int i)->const std::string & { return std::get<std::string>(args[i]); };
                const auto tooltip=state->lookup(id(4)).message.text; state->buttons->validateTooltip(tooltip);
                Page page{state->prepare(id(0),RemoteTextStyle::Title,titleBounds),state->prepare(id(1),RemoteTextStyle::Subtitle,subtitleBounds),
                    state->prepare(id(2),RemoteTextStyle::Body,bodyBounds),state->prepare(id(3),RemoteTextStyle::Button,doneBounds),tooltip,{}};
                if (std::get<bool>(args[5])) {
                    if (!state->resources) throw std::runtime_error("Gateway server image requires selected retail resources");
                    auto image=std::make_shared<Image>(decodeTiff(state->resources->read("graphics/start/publicaccessserver.tif"),"start/publicaccessserver.tif"));
                    image->setAlpha(0.85f); page.server=std::move(image);
                }
                state->stage(std::move(page)); return {};
            }},
        {"request_connection",{},ScriptKind::Nil,[owner](std::span<const ScriptValue>)->ScriptValue {
            auto state=owner(); if (state->starting) throw std::runtime_error("Gateway connection requires activate");
            state->stage(ConnectionRequest{}); return {};
        }},
        {"show_message",{ScriptKind::String,ScriptKind::String},ScriptKind::Nil,[owner](std::span<const ScriptValue> args)->ScriptValue {
            auto state=owner(); if (state->starting) throw std::runtime_error("Gateway explanation messages require activate");
            state->stage(ExplanationMessage{state->lookup(std::get<std::string>(args[0])),state->lookup(std::get<std::string>(args[1]))}); return {};
        }}
    };
    _state->instance=content.activate(behavior,std::move(host),_state->cancellation); _state->invoke("start",now);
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
    _state->cancelled=true; if (_state->instance) _state->instance->cancel();
    _state->connection=false; _state->returning=false; messages.close(); buttons.clear();
}
bool GatewayExplanation::animating() const { return !_state->stopped() && (messages.animating() || buttons.tooltipAnimating()); }
bool GatewayExplanation::takeReturnRequest() { return std::exchange(_state->returning,false) && !_state->stopped(); }
bool GatewayExplanation::takeConnectionRequest() { return std::exchange(_state->connection,false) && !_state->stopped(); }
std::optional<std::string> GatewayExplanation::takeError() { return std::exchange(_state->error,{}); }
const std::string &GatewayExplanation::provider() const { return _state->instance->provider(); }
const std::string &GatewayExplanation::text() const { return _state->page?_state->page->body.text:_state->empty; }
void GatewayExplanation::reportConnectionUnavailable(std::uint32_t now) {
    if (!_state->stopped()) messages.show(_state->content->catalogs().lookup(_state->locale,"org.hackerelite.base:ui.action.unavailable.title"),
        _state->content->catalogs().lookup(_state->locale,"org.hackerelite.base:gateway.connection.unavailable"),now);
}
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
