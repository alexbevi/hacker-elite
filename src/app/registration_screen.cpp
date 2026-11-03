// SPDX-License-Identifier: GPL-3.0-or-later

#include "app/registration_screen.h"
#include <algorithm>
#include <array>
#include <utility>
#include <variant>

namespace HackerElite {
namespace {
constexpr auto behavior = "org.hackerelite.base:onboarding.registration";
constexpr SDL_Rect returnBounds{864,10,150,20};
constexpr std::array<const char *,3> fieldIds{"registration_name","registration_password","registration_password2"};
struct Field { RemoteText label; std::string labelTip, inputTip, initial; };
struct Page { RemoteText title, subtitle, body, done; std::string doneTip; };
struct RegistrationMessage { CatalogSelection title, body; };
using Effect = std::variant<RegistrationMessage,AgentRegistration>;
void check(bool value) { if (!value) throw std::runtime_error(SDL_GetError()); }
}
struct RegistrationScreen::State {
    std::weak_ptr<State> self;
    const CatalogLoginData *shared;
    ButtonManager *buttons;
    MessageBox *messages;
    ScriptCancellation cancellation;
    std::unique_ptr<BehaviorInstance> instance;
    std::optional<Page> page, pendingPage;
    std::array<std::optional<Field>,3> fields, pendingFields;
    std::optional<Effect> staged;
    std::optional<AgentRegistration> registration;
    std::optional<std::string> error;
    RemoteText back;
    std::uint32_t now = 0;
    bool invoking = false, starting = false, cancelled = false, failed = false, returning = false, accepted;
    State(const CatalogLoginData &services,ButtonManager &controls,MessageBox &dialogs,bool already,ScriptCancellation token)
        : shared(&services), buttons(&controls), messages(&dialogs), cancellation(std::move(token)), accepted(already) {}
    bool stopped() const { return cancelled || (cancellation && cancellation->load()); }
    bool reference() const { return !shared->localized && shared->locale == "en"; }
    CatalogSelection lookup(std::string_view id) const { return shared->content->lookup(behavior,shared->locale,id); }
    RemoteText prepare(std::string_view id,RemoteTextStyle style,SDL_Rect bounds) const {
        return prepareRemoteText(shared->data,shared->assets->fonts,lookup(id),style,bounds,reference());
    }
    void stage(Effect effect) {
        if (starting || staged) throw std::runtime_error("Registration submit accepts one effect");
        staged = std::move(effect);
    }
    NewAgentStatus preflight(std::string_view name) const {
        return shared->profiles ? shared->profiles->checkNewAgent(name) : NewAgentStatus::Io;
    }
    void validate(const AgentRegistration &draft) const {
        const TextBuffer name(shared->data,draft.name), password(shared->data,draft.password);
        if (accepted || draft.password.empty() || draft.password.size() > 32 || preflight(draft.name) != NewAgentStatus::Available)
            throw std::runtime_error("Registration draft failed integrity checks");
    }
    void publish() {
        page = std::move(pendingPage); fields = std::move(pendingFields);
        const auto passive = [&](const char *id,const RemoteText &part,std::string tip = {}) {
            auto button = buttons->add(id,part.bounds); button->caption = part.text; button->tooltip = std::move(tip);
            for (auto action : {PointerAction::Up,PointerAction::Down,PointerAction::Move}) button->on(action,{});
        };
        passive("registration_maintitle",page->title); passive("registration_subtitle",page->subtitle);
        passive("registration_moretext",page->body);
        for (std::size_t i=0;i<fields.size();++i) {
            const auto &field = *fields[i];
            passive((std::string(fieldIds[i])+"_label").c_str(),field.label,field.labelTip);
            auto button = buttons->add(fieldIds[i],{270,140+static_cast<int>(i)*30,170,20});
            button->caption = field.initial; button->tooltip = field.inputTip; buttons->makeEditable(button->id());
        }
        auto done = buttons->add("registration_done",page->done.bounds); done->caption = page->done.text; done->tooltip = page->doneTip;
        done->on(PointerAction::Up,[weak=self](Button &) {
            if (auto state=weak.lock();state && !state->stopped()) {
                std::vector<ScriptValue> args;
                for (auto id : fieldIds) {
                    auto field = state->buttons->get(id);
                    if (!field) return;
                    args.push_back(field->caption);
                }
                state->invoke("submit",std::move(args),state->now);
            }
        });
    }
    void invoke(std::string_view operation,std::vector<ScriptValue> args,std::uint32_t time) {
        if (stopped() || failed) return;
        if (invoking) throw std::logic_error("Registration script is already running");
        invoking = true; starting = operation == "start"; now = time;
        struct Invocation {
            State *state;
            explicit Invocation(State &value) : state(&value) {}
            Invocation(const Invocation &) = delete;
            Invocation &operator=(const Invocation &) = delete;
            ~Invocation() { state->invoking=false; state->starting=false; state->staged.reset(); state->pendingPage.reset(); state->pendingFields={}; }
        } invocation(*this);
        try {
            instance->invoke(operation,args,cancellation);
            if (stopped()) return;
            if (starting) {
                const bool any = pendingPage || std::any_of(pendingFields.begin(),pendingFields.end(),[](const auto &field){return bool(field);});
                if (any) {
                    if (!pendingPage || !std::all_of(pendingFields.begin(),pendingFields.end(),[](const auto &field){return bool(field);}))
                        throw std::runtime_error("Registration requires one page and three fields");
                    publish();
                }
            } else if (staged) {
                if (auto *draft=std::get_if<AgentRegistration>(&*staged)) {
                    validate(*draft); registration=std::move(*draft); accepted=true;
                } else {
                    const auto &message=std::get<RegistrationMessage>(*staged); messages->show(message.title,message.body,now);
                }
            }
        } catch (const std::exception &failure) {
            instance->cancel();
            if (stopped()) return;
            failed=true; error=failure.what();
            messages->show(shared->content->catalogs().lookup(shared->locale,"org.hackerelite.base:ui.action.failed.title"),
                shared->content->catalogs().lookup(shared->locale,"org.hackerelite.base:ui.action.failed.body"),now);
        }
    }
};
RegistrationScreen::RegistrationScreen(SDL_Window &window,SDL_Renderer &renderer,const CatalogLoginData &shared,
    bool already,std::uint32_t now,ScriptCancellation cancellation)
    : messages(shared.data,buttons,shared.assets->fonts,shared.content->catalogs(),shared.locale,1024,768,shared.localized),
      _renderer(&renderer), _background(shared.assets->theme.color("Background").rgb()), _text(renderer,shared.assets->fonts,shared.assets->theme),
      _buttons(renderer,shared.assets->theme), _tooltips(renderer,shared.assets->fonts,shared.assets->theme), _messages(renderer,shared.assets->fonts,shared.assets->theme) {
    const auto selected=shared.content->behavior(behavior);
    if (!selected.requirements.contains("registration-v1") || selected.declaration.exports.size()!=2)
        throw std::runtime_error("Registration requires registration-v1 and start/submit exports");
    for (const auto name : {"start","submit"}) {
        const auto found=selected.declaration.exports.find(name);
        const auto args=std::string_view(name)=="submit"?std::vector<ScriptKind>(3,ScriptKind::String):std::vector<ScriptKind>{};
        if (found==selected.declaration.exports.end() || found->second.arguments!=args || found->second.result!=ScriptKind::Nil)
            throw std::runtime_error("Registration requires start() -> nil and submit(string,string,string) -> nil");
    }
    _state=std::make_shared<State>(shared,buttons,messages,already,std::move(cancellation)); _state->self=_state;
    _state->back=prepareRemoteText(shared.data,shared.assets->fonts,shared.content->catalogs().lookup(shared.locale,"org.hackerelite.base:onboarding.return.label"),RemoteTextStyle::Button,returnBounds,_state->reference());
    buttons.enableTooltips(shared.data,shared.assets->fonts,shared.locale,768,_state->reference());
    auto back=buttons.add("onboarding_return",returnBounds); back->caption=_state->back.text;
    back->tooltip=shared.content->catalogs().lookup(shared.locale,"org.hackerelite.base:onboarding.return.tooltip").message.text;
    buttons.validateTooltip(back->tooltip);
    const std::weak_ptr<State> weak=_state;
    back->on(PointerAction::Up,[weak](Button &){if(auto state=weak.lock();state && !state->stopped())state->returning=true;});
    const auto owner=[weak] {
        auto state=weak.lock();
        if (!state || !state->invoking || state->stopped()) throw std::runtime_error("Registration hosts require an exported invocation");
        return state;
    };
    std::vector<ScriptHostFunction> host{
        {"text",{ScriptKind::String},ScriptKind::String,[owner](std::span<const ScriptValue> args)->ScriptValue {
            return owner()->lookup(std::get<std::string>(args[0])).message.text;
        }},
        {"present",std::vector<ScriptKind>(5,ScriptKind::String),ScriptKind::Nil,[owner](std::span<const ScriptValue> args)->ScriptValue {
            auto state=owner();
            if (!state->starting || state->pendingPage) throw std::runtime_error("Registration presents once during start");
            const auto id=[&](int i)->const std::string & {return std::get<std::string>(args[i]);};
            auto tip=state->lookup(id(4)).message.text; state->buttons->validateTooltip(tip);
            state->pendingPage=Page{state->prepare(id(0),RemoteTextStyle::Title,{80,60,350,25}),state->prepare(id(1),RemoteTextStyle::Subtitle,{80,80,350,20}),
                state->prepare(id(2),RemoteTextStyle::Body,{80,270,360,100}),state->prepare(id(3),RemoteTextStyle::Button,{270,400,100,20}),std::move(tip)};
            return {};
        }},
        {"field",{ScriptKind::Integer,ScriptKind::String,ScriptKind::String,ScriptKind::String,ScriptKind::String},ScriptKind::Nil,[owner](std::span<const ScriptValue> args)->ScriptValue {
            auto state=owner(); const auto slot=std::get<std::int64_t>(args[0]);
            if (!state->starting || slot<0 || slot>2 || state->pendingFields[slot]) throw std::runtime_error("Registration fields require unique slots 0..2 during start");
            const auto id=[&](int i)->const std::string & {return std::get<std::string>(args[i]);};
            auto tip=state->lookup(id(2)).message.text, inputTip=state->lookup(id(3)).message.text;
            state->buttons->validateTooltip(tip); state->buttons->validateTooltip(inputTip);
            const TextBuffer valid(state->shared->data,id(4));
            state->pendingFields[slot]=Field{state->prepare(id(1),RemoteTextStyle::Button,{80,140+static_cast<int>(slot)*30,170,20}),std::move(tip),std::move(inputTip),id(4)};
            return {};
        }},
        {"prefix",{ScriptKind::String,ScriptKind::Integer},ScriptKind::String,[owner](std::span<const ScriptValue> args)->ScriptValue {
            auto state=owner(); const auto &text=std::get<std::string>(args[0]); const auto limit=std::get<std::int64_t>(args[1]);
            if (limit<0) throw std::runtime_error("Prefix byte limit must be nonnegative");
            const TextBuffer valid(state->shared->data,text);
            const auto end=std::upper_bound(valid.byteOffsets().begin(),valid.byteOffsets().end(),static_cast<std::uint64_t>(limit));
            return text.substr(0,*std::prev(end));
        }},
        {"already_registered",{},ScriptKind::Boolean,[owner](std::span<const ScriptValue>)->ScriptValue { return owner()->accepted; }},
        {"check_name",{ScriptKind::String},ScriptKind::String,[owner](std::span<const ScriptValue> args)->ScriptValue {
            return std::string(newAgentStatusCode(owner()->preflight(std::get<std::string>(args[0]))));
        }},
        {"accept",{ScriptKind::String,ScriptKind::String},ScriptKind::Nil,[owner](std::span<const ScriptValue> args)->ScriptValue {
            auto state=owner(); AgentRegistration draft{std::get<std::string>(args[0]),std::get<std::string>(args[1])};
            state->validate(draft); state->stage(std::move(draft)); return {};
        }},
        {"show_message",{ScriptKind::String,ScriptKind::String},ScriptKind::Nil,[owner](std::span<const ScriptValue> args)->ScriptValue {
            auto state=owner(); state->stage(RegistrationMessage{state->lookup(std::get<std::string>(args[0])),state->lookup(std::get<std::string>(args[1]))}); return {};
        }}
    };
    _state->instance=shared.content->activate(behavior,std::move(host),_state->cancellation);
    _state->invoke("start",{},now);
    if (_state->page) _input=std::make_unique<LoginInput>(window,renderer,shared.data,shared.assets->fonts,buttons,messages,shared.content->catalogs(),
        shared.assets->theme,shared.locale,_state->reference(),InputConfiguration{{{fieldIds[0],InputFieldStyle::Text},{fieldIds[1],InputFieldStyle::Password},{fieldIds[2],InputFieldStyle::Password}},"registration_done"});
}
RegistrationScreen::~RegistrationScreen() { cancel(); }
void RegistrationScreen::event(const SDL_Event &event,std::uint32_t now) {
    if (_state->stopped()) return;
    _state->now=now;
    if (_input) _input->event(event); else buttons.event(*_renderer,event);
}
void RegistrationScreen::update(std::uint32_t now) {
    if (_state->stopped()) return;
    _state->now=now; messages.update(now); buttons.updateTooltip(now);
}
void RegistrationScreen::cancel() {
    _input.reset(); _state->cancelled=true;
    if (_state->instance) _state->instance->cancel();
    _state->registration.reset(); _state->returning=false; messages.close(); buttons.clear();
}
bool RegistrationScreen::animating() const { return !_state->stopped() && ((_input && _input->animating()) || messages.animating() || buttons.tooltipAnimating()); }
bool RegistrationScreen::takeReturnRequest() { return std::exchange(_state->returning,false) && !_state->stopped(); }
std::optional<AgentRegistration> RegistrationScreen::takeRegistration() { auto draft=std::exchange(_state->registration,{}); return _state->stopped()?std::nullopt:std::move(draft); }
std::optional<std::string> RegistrationScreen::takeError() { return std::exchange(_state->error,{}); }
const std::string &RegistrationScreen::provider() const { return _state->instance->provider(); }
void RegistrationScreen::draw(std::int64_t unixSeconds) {
    check(SDL_SetRenderClipRect(_renderer,nullptr)); check(SDL_SetRenderDrawBlendMode(_renderer,SDL_BLENDMODE_NONE));
    check(SDL_SetRenderDrawColor(_renderer,_background.r,_background.g,_background.b,255)); check(SDL_RenderClear(_renderer));
    const auto action=[&](const char *id,const RemoteText &text) {
        if (auto button=buttons.get(id)) { check(SDL_SetRenderClipRect(_renderer,&button->bounds)); _buttons.button(button->bounds,buttons.state(button)); _text.draw(text); }
    };
    if (_state->page) {
        _text.draw(_state->page->title); _text.draw(_state->page->subtitle); _text.draw(_state->page->body);
        for(std::size_t i=0;i<_state->fields.size();++i) action((std::string(fieldIds[i])+"_label").c_str(),_state->fields[i]->label);
        action("registration_done",_state->page->done);
    }
    action("onboarding_return",_state->back);
    check(SDL_SetRenderClipRect(_renderer,nullptr));
    if (_input) _input->draw(unixSeconds);
    check(SDL_SetRenderClipRect(_renderer,nullptr)); _tooltips.draw(buttons); _messages.draw(messages);
}
} // namespace HackerElite
