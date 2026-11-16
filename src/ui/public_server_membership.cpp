// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/public_server_membership.h"
#include <utility>

namespace HackerElite {
namespace {
constexpr SDL_Rect titleBounds{80,60,350,25}, subtitleBounds{80,80,350,20}, bodyBounds{100,110,380,270};
constexpr SDL_Rect cancelBounds{160,380,100,20}, continueBounds{270,380,100,20}, returnBounds{864,10,150,20};
struct Page {
    RemoteText title, subtitle, body, cancel, next;
    std::string cancelTooltip, continueTooltip;
};
void check(bool value) { if (!value) throw std::runtime_error(SDL_GetError()); }
}

struct PublicServerMembership::State {
    std::weak_ptr<State> self;
    IcuData data;
    const CatalogSet *catalogs;
    const FontSet *fonts;
    std::string locale;
    bool reference;
    PublicServerControls *controls = nullptr;
    ButtonManager *buttons;
    RemoteText back;
    std::optional<Page> page;
    std::optional<MembershipDestination> request;
    std::optional<std::string> error;
    std::string empty;
    bool cancelled = false, failed = false, returning = false;

    State(const IcuData &runtime, const CatalogSet &text, const FontSet &faces, std::string language,
        bool force, ButtonManager &buttons)
        : data(runtime), catalogs(&text), fonts(&faces), locale(std::move(language)),
          reference(!force && locale == "en"), buttons(&buttons),
          back{{},RemoteTextStyle::Button,FontRole::Small,returnBounds,false,{},{}} {}
    bool stopped() const { return cancelled; }
    CatalogSelection lookup(std::string_view id) const { return catalogs->lookup(locale,id); }
    RemoteText prepare(std::string_view id, RemoteTextStyle style, SDL_Rect bounds) const {
        return prepareRemoteText(data,*fonts,lookup(id),style,bounds,reference);
    }
    void activate(MembershipDestination destination) {
        if (!stopped() && !failed) request=destination;
    }
    void present() {
        const auto cancelTip=lookup("org.hackerelite.base:public-server.membership.cancel-tooltip").message.text;
        const auto continueTip=lookup("org.hackerelite.base:public-server.membership.continue-tooltip").message.text;
        buttons->validateTooltip(cancelTip); buttons->validateTooltip(continueTip);
        Page next{prepare("org.hackerelite.base:public-server.title",RemoteTextStyle::Title,titleBounds),
            prepare("org.hackerelite.base:public-server.membership.subtitle",RemoteTextStyle::Subtitle,subtitleBounds),
            prepare("org.hackerelite.base:public-server.membership.body",RemoteTextStyle::Body,bodyBounds),
            prepare("org.hackerelite.base:public-server.membership.cancel",RemoteTextStyle::Button,cancelBounds),
            prepare("org.hackerelite.base:public-server.membership.continue",RemoteTextStyle::Button,continueBounds),cancelTip,continueTip};
        page=std::move(next);
        const auto passive = [&](const char *id,const RemoteText &part) {
            auto button = controls->add(id,part.bounds); button->caption = part.text;
            for (auto action : {PointerAction::Up,PointerAction::Down,PointerAction::Move}) button->on(action,{});
        };
        passive("publicserver_maintitle",page->title);
        passive("publicserver_subtitle",page->subtitle);
        passive("publicserver_membership",page->body);
        const auto bind = [&](const char *id,const RemoteText &label,const std::string &tooltip,MembershipDestination destination) {
            auto button = controls->add(id,label.bounds); button->caption = label.text; button->tooltip = tooltip;
            button->on(PointerAction::Up,[weak=self,destination](Button &) {
                if (auto state=weak.lock()) state->activate(destination);
            });
        };
        bind("publicserver_cancel",page->cancel,page->cancelTooltip,MembershipDestination::Menu);
        bind("publicserver_continue",page->next,page->continueTooltip,MembershipDestination::Registration);
    }
    void reject(const std::exception &failure,std::uint32_t now) {
        if (stopped()) return;
        failed = true; error = failure.what();
        controls->showError(lookup("org.hackerelite.base:ui.action.failed.title"),
                       lookup("org.hackerelite.base:ui.action.failed.body"),now);
    }
};

PublicServerMembership::PublicServerMembership(const IcuData &data,const CatalogSet &catalogs,std::string locale,const FontSet &fonts,
    bool force,std::uint32_t now)
    : PublicServerMembership(data,catalogs,std::move(locale),fonts,force,now,{}) {}
PublicServerMembership::PublicServerMembership(const IcuData &data,const CatalogSet &catalogs,std::string locale,const FontSet &fonts,
    bool force,std::uint32_t now,ButtonManager &buttons,MessageBox &messages)
    : PublicServerMembership(data,catalogs,std::move(locale),fonts,force,now,{&buttons,&messages}) {}
PublicServerMembership::PublicServerMembership(const IcuData &data,const CatalogSet &catalogs,std::string locale,const FontSet &fonts,
    bool force,std::uint32_t now,PublicServerPageHost pageHost)
    : _controls(std::make_unique<PublicServerControls>(data,catalogs,fonts,locale,force,pageHost)),
      buttons(_controls->buttons()),messages(_controls->messages()) {
    _state = std::make_shared<State>(data,catalogs,fonts,locale,force,buttons);
    _state->self = _state; _state->controls = _controls.get();
    const std::weak_ptr<State> weak=_state;
    if (!_controls->embedded()) {
        _state->back = prepareRemoteText(data,fonts,catalogs.lookup(locale,"org.hackerelite.base:onboarding.return.label"),RemoteTextStyle::Button,returnBounds,_state->reference);
        auto back = _controls->add("onboarding_return",returnBounds); back->caption = _state->back.text;
        back->tooltip = catalogs.lookup(locale,"org.hackerelite.base:onboarding.return.tooltip").message.text;
        buttons.enableTooltips(data,fonts,locale,768,_state->reference); buttons.validateTooltip(back->tooltip);
        back->on(PointerAction::Up,[weak](Button &) { if (auto state=weak.lock();state && !state->stopped()) state->returning=true; });
    }
    try { _state->present(); }
    catch (const std::exception &failure) {
        if (_controls->embedded()) throw;
        _state->reject(failure,now);
    }
}
const std::vector<std::shared_ptr<Button>> &PublicServerMembership::registrations() const { return _controls->registrations(); }
PublicServerMembership::~PublicServerMembership() { cancel(); }
void PublicServerMembership::event(SDL_Renderer &renderer,const SDL_Event &event,std::uint32_t) {
    if (_state->stopped()) return;
    if (event.type==SDL_EVENT_KEY_DOWN && event.key.windowID==SDL_GetWindowID(SDL_GetRenderWindow(&renderer))
        && (event.key.key==SDLK_RETURN || event.key.key==SDLK_KP_ENTER)) buttons.activate("publicserver_continue");
    else buttons.event(renderer,event);
}
void PublicServerMembership::update(std::uint32_t now) {
    if (_state->stopped()) return;
    if (!_controls->embedded()) { messages.update(now); buttons.updateTooltip(now); }
}
void PublicServerMembership::cancel() {
    _state->cancelled = true;
    _state->request.reset(); _state->returning = false; _controls->cancel();
}
bool PublicServerMembership::animating() const { return !_state->stopped() && (messages.animating() || buttons.tooltipAnimating()); }
bool PublicServerMembership::takeReturnRequest() { return std::exchange(_state->returning,false) && !_state->stopped(); }
std::optional<MembershipDestination> PublicServerMembership::takeRequest() { auto request=std::exchange(_state->request,{}); return _state->stopped()?std::nullopt:request; }
std::optional<std::string> PublicServerMembership::takeError() { return std::exchange(_state->error,{}); }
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
