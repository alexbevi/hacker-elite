// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/public_server_membership.h"
#include <utility>
#include <variant>

namespace HackerElite {
namespace {
constexpr auto behavior = "org.hackerelite.base:onboarding.public-server-membership";
constexpr SDL_Rect titleBounds{80,60,350,25}, subtitleBounds{80,80,350,20}, bodyBounds{100,110,380,270};
constexpr SDL_Rect cancelBounds{160,380,100,20}, continueBounds{270,380,100,20}, returnBounds{864,10,150,20};
struct Page {
    RemoteText title, subtitle, body, cancel, next;
    std::string cancelTooltip, continueTooltip;
};
struct MembershipMessage { CatalogSelection title, body; };
using Effect = std::variant<Page,MembershipDestination,MembershipMessage>;
void check(bool value) { if (!value) throw std::runtime_error(SDL_GetError()); }
}

struct PublicServerMembership::State {
    std::weak_ptr<State> self;
    IcuData data;
    const ContentSet *content;
    const FontSet *fonts;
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
    std::optional<MembershipDestination> request;
    std::optional<std::string> error;
    std::string empty;
    std::uint32_t invocationTime = 0;
    bool invoking = false, cancelled = false, failed = false, returning = false;

    State(const IcuData &runtime, const ContentSet &packs, const FontSet &faces, std::string language,
        bool force, ButtonManager &controls, MessageBox &dialogs, ScriptCancellation token)
        : data(runtime), content(&packs), fonts(&faces), locale(std::move(language)),
          reference(!force && locale == "en"), buttons(&controls), messages(&dialogs), cancellation(std::move(token)),
          back{{},RemoteTextStyle::Button,FontRole::Small,returnBounds,false,{},{}} {}
    bool stopped() const { return cancelled || (cancellation && cancellation->load()); }
    CatalogSelection lookup(std::string_view id) const { return content->lookup(behavior,locale,id); }
    RemoteText prepare(std::string_view id, RemoteTextStyle style, SDL_Rect bounds) const {
        return prepareRemoteText(data,*fonts,lookup(id),style,bounds,reference);
    }
    void stage(Effect effect) {
        if (!invoking || stopped()) throw std::runtime_error("Membership hosts require an exported invocation");
        if (staged) throw std::runtime_error("Membership accepts one effect per invocation");
        staged = std::move(effect);
    }
    void invoke(std::string_view operation, std::vector<ScriptValue> args, std::uint32_t now) {
        if (stopped() || failed) return;
        if (invoking) throw std::logic_error("Membership script is already running");
        invoking = true; invocationTime = now; staged.reset();
        struct Invocation {
            State *state;
            explicit Invocation(State &value) : state(&value) {}
            Invocation(const Invocation &) = delete;
            Invocation &operator=(const Invocation &) = delete;
            ~Invocation() { state->invoking = false; state->staged.reset(); }
        } invocation(*this);
        try {
            instance->invoke(operation,args,cancellation);
            if (controls->embedded() && operation == "start" && (!staged || !std::holds_alternative<Page>(*staged)))
                throw std::runtime_error("Embedded public page start must present a page");
            if (stopped() || !staged) return;
            if (auto *next = std::get_if<Page>(&*staged)) {
                page = std::move(*next);
                const auto passive = [&](const char *id,const RemoteText &part) {
                    auto button = controls->add(id,part.bounds); button->caption = part.text;
                    for (auto action : {PointerAction::Up,PointerAction::Down,PointerAction::Move}) button->on(action,{});
                };
                passive("publicserver_maintitle",page->title);
                passive("publicserver_subtitle",page->subtitle);
                passive("publicserver_membership",page->body);
                const auto bind = [&](const char *id,const RemoteText &label,const std::string &tooltip,std::string action) {
                    auto button = controls->add(id,label.bounds); button->caption = label.text; button->tooltip = tooltip;
                    button->on(PointerAction::Up,[weak=self,action=std::move(action)](Button &) {
                        if (auto state=weak.lock()) state->invoke("activate",{action},state->invocationTime);
                    });
                };
                bind("publicserver_cancel",page->cancel,page->cancelTooltip,"cancel");
                bind("publicserver_continue",page->next,page->continueTooltip,"continue");
            } else if (auto *destination = std::get_if<MembershipDestination>(&*staged)) request = *destination;
            else {
                const auto &message = std::get<MembershipMessage>(*staged);
                controls->show(message.title,message.body,now);
            }
        } catch (const std::exception &failure) {
            if (controls->embedded() && operation == "start") { instance->cancel(); throw; }

            instance->cancel();
            if (stopped()) return;
            failed = true; error = failure.what();
            controls->show(content->catalogs().lookup(locale,"org.hackerelite.base:ui.action.failed.title"),
                content->catalogs().lookup(locale,"org.hackerelite.base:ui.action.failed.body"),now);
        }
    }
};

PublicServerMembership::PublicServerMembership(const IcuData &data,const ContentSet &content,std::string locale,const FontSet &fonts,
    bool force,std::uint32_t now,ScriptCancellation cancellation)
    : PublicServerMembership(data,content,std::move(locale),fonts,force,now,std::move(cancellation),{}) {}
PublicServerMembership::PublicServerMembership(const IcuData &data,const ContentSet &content,std::string locale,const FontSet &fonts,
    bool force,std::uint32_t now,ButtonManager &buttons,MessageBox &messages,ScriptCancellation cancellation)
    : PublicServerMembership(data,content,std::move(locale),fonts,force,now,std::move(cancellation),{&buttons,&messages}) {}
PublicServerMembership::PublicServerMembership(const IcuData &data,const ContentSet &content,std::string locale,const FontSet &fonts,
    bool force,std::uint32_t now,ScriptCancellation cancellation,PublicServerPageHost pageHost)
    : _controls(std::make_unique<PublicServerControls>(data,content.catalogs(),fonts,locale,force,pageHost)),
      buttons(_controls->buttons()),messages(_controls->messages()) {
    const auto selected = content.behavior(behavior);
    if (_controls->embedded() && (selected.declaration.stateSchema || !selected.requirements.contains("desktop-public-server-v1")))
        throw std::runtime_error("Embedded public page requires desktop-public-server-v1 and transient state");
    if (!selected.requirements.contains("public-server-membership-v1") || selected.declaration.exports.size()!=2)
        throw std::runtime_error("Membership provider requires public-server-membership-v1 and start/activate exports");
    for (const auto name : {"start","activate"}) {
        const auto found = selected.declaration.exports.find(name);
        const std::vector<ScriptKind> args = std::string_view(name)=="activate" ? std::vector{ScriptKind::String} : std::vector<ScriptKind>{};
        if (found==selected.declaration.exports.end() || found->second.arguments!=args || found->second.result!=ScriptKind::Nil)
            throw std::runtime_error("Membership provider requires start() -> nil and activate(string) -> nil");
    }
    _state = std::make_shared<State>(data,content,fonts,locale,force,buttons,messages,std::move(cancellation));
    _state->self = _state; _state->controls = _controls.get();
    const std::weak_ptr<State> weak=_state;
    if (!_controls->embedded()) {
        _state->back = prepareRemoteText(data,fonts,content.catalogs().lookup(locale,"org.hackerelite.base:onboarding.return.label"),RemoteTextStyle::Button,returnBounds,_state->reference);
        auto back = _controls->add("onboarding_return",returnBounds); back->caption = _state->back.text;
        back->tooltip = content.catalogs().lookup(locale,"org.hackerelite.base:onboarding.return.tooltip").message.text;
        buttons.enableTooltips(data,fonts,locale,768,_state->reference); buttons.validateTooltip(back->tooltip);
        back->on(PointerAction::Up,[weak](Button &) { if (auto state=weak.lock();state && !state->stopped()) state->returning=true; });
    }
    const auto owner = [weak] {
        auto state=weak.lock();
        if (!state || !state->invoking || state->stopped()) throw std::runtime_error("Membership host requires an exported invocation");
        return state;
    };
    std::vector<ScriptHostFunction> host{
        {"present",std::vector<ScriptKind>(7,ScriptKind::String),ScriptKind::Nil,[owner](std::span<const ScriptValue> args)->ScriptValue {
            auto state=owner();
            const auto id = [&](int i)->const std::string & { return std::get<std::string>(args[i]); };
            const auto cancelTip=state->lookup(id(4)).message.text, continueTip=state->lookup(id(6)).message.text;
            state->buttons->validateTooltip(cancelTip); state->buttons->validateTooltip(continueTip);
            state->stage(Page{state->prepare(id(0),RemoteTextStyle::Title,titleBounds),
                state->prepare(id(1),RemoteTextStyle::Subtitle,subtitleBounds),state->prepare(id(2),RemoteTextStyle::Body,bodyBounds),
                state->prepare(id(3),RemoteTextStyle::Button,cancelBounds),state->prepare(id(5),RemoteTextStyle::Button,continueBounds),cancelTip,continueTip});
            return {};
        }},
        {"request_menu",{},ScriptKind::Nil,[owner](std::span<const ScriptValue>)->ScriptValue { owner()->stage(MembershipDestination::Menu); return {}; }},
        {"request_registration",{},ScriptKind::Nil,[owner](std::span<const ScriptValue>)->ScriptValue { owner()->stage(MembershipDestination::Registration); return {}; }},
        {"show_message",{ScriptKind::String,ScriptKind::String},ScriptKind::Nil,[owner](std::span<const ScriptValue> args)->ScriptValue {
            auto state=owner(); state->stage(MembershipMessage{state->lookup(std::get<std::string>(args[0])),state->lookup(std::get<std::string>(args[1]))}); return {};
        }}
    };
    _state->instance = content.activate(behavior,std::move(host),_state->cancellation);
    _state->invoke("start",{},now);
}
void PublicServerMembership::setEventTime(std::uint32_t now) noexcept { _state->invocationTime = now; }
const std::vector<std::shared_ptr<Button>> &PublicServerMembership::registrations() const { return _controls->registrations(); }
PublicServerMembership::~PublicServerMembership() { cancel(); }
void PublicServerMembership::event(SDL_Renderer &renderer,const SDL_Event &event,std::uint32_t now) {
    if (_state->stopped()) return;
    _state->invocationTime = now;
    if (event.type==SDL_EVENT_KEY_DOWN && event.key.windowID==SDL_GetWindowID(SDL_GetRenderWindow(&renderer))
        && (event.key.key==SDLK_RETURN || event.key.key==SDLK_KP_ENTER)) buttons.activate("publicserver_continue");
    else buttons.event(renderer,event);
}
void PublicServerMembership::update(std::uint32_t now) {
    if (_state->stopped()) return;
    _state->invocationTime = now; if (!_controls->embedded()) { messages.update(now); buttons.updateTooltip(now); }
}
void PublicServerMembership::cancel() {
    _state->cancelled = true;
    if (_state->instance) _state->instance->cancel();
    _state->request.reset(); _state->returning = false; _controls->cancel();
}
bool PublicServerMembership::animating() const { return !_state->stopped() && (messages.animating() || buttons.tooltipAnimating()); }
bool PublicServerMembership::takeReturnRequest() { return std::exchange(_state->returning,false) && !_state->stopped(); }
std::optional<MembershipDestination> PublicServerMembership::takeRequest() { auto request=std::exchange(_state->request,{}); return _state->stopped()?std::nullopt:request; }
std::optional<std::string> PublicServerMembership::takeError() { return std::exchange(_state->error,{}); }
const std::string &PublicServerMembership::provider() const { return _state->instance->provider(); }
const std::string &PublicServerMembership::text() const { return _state->page?_state->page->body.text:_state->empty; }
PublicServerMembershipView::PublicServerMembershipView(SDL_Renderer &renderer,const FontSet &fonts,const Theme &theme)
    : _renderer(&renderer), _fonts(&fonts), _background(theme.color("Background").rgb()), _text(renderer,fonts,theme),
      _buttons(renderer,theme), _tooltips(renderer,fonts,theme), _messages(renderer,fonts,theme) {}
void PublicServerMembershipView::draw(const PublicServerMembership &page) {
    if (_fonts!=page._state->fonts) throw std::invalid_argument("Membership view requires its page's fonts");
    check(SDL_SetRenderClipRect(_renderer,nullptr)); check(SDL_SetRenderDrawBlendMode(_renderer,SDL_BLENDMODE_NONE));
    if (!page._controls->embedded()) { check(SDL_SetRenderDrawColor(_renderer,_background.r,_background.g,_background.b,255)); check(SDL_RenderClear(_renderer)); }
    const auto action = [&](const char *id,const RemoteText &label) {
        if (auto button=page.buttons.get(id)) {
            check(SDL_SetRenderClipRect(_renderer,&button->bounds)); _buttons.button(button->bounds,page.buttons.state(button)); _text.draw(label);
        }
    };
    if (const auto &parts=page._state->page) {
        _text.draw(parts->title); _text.draw(parts->subtitle); _text.draw(parts->body);
        action("publicserver_cancel",parts->cancel); action("publicserver_continue",parts->next);
    }
    if (!page._controls->embedded()) action("onboarding_return",page._state->back);
    check(SDL_SetRenderClipRect(_renderer,nullptr)); if (!page._controls->embedded()) { _tooltips.draw(page.buttons); _messages.draw(page.messages); }
}
} // namespace HackerElite
