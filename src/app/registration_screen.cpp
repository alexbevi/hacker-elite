// SPDX-License-Identifier: GPL-3.0-or-later

#include "app/registration_screen.h"
#include <algorithm>
#include <array>
#include <utility>

namespace HackerElite {
namespace {
constexpr auto prefix = "org.hackerelite.base:registration.";
constexpr SDL_Rect returnBounds{864,10,150,20};
constexpr std::array<const char *,3> fieldIds{"registration_name","registration_password","registration_password2"};
constexpr std::array<const char *,3> fieldNames{"name","password","confirmation"};
struct Field { RemoteText label; std::string labelTip, inputTip, initial; };
struct Page { RemoteText title, subtitle, body, done; std::string doneTip; };
void check(bool value) { if (!value) throw std::runtime_error(SDL_GetError()); }
}
struct RegistrationScreen::State {
    std::weak_ptr<State> self;
    const CatalogLoginData *shared;
    ButtonManager *buttons;
    MessageBox *messages;
    std::optional<Page> page;
    std::array<std::optional<Field>,3> fields;
    std::optional<AgentRegistration> registration;
    std::optional<std::string> error;
    RemoteText back;
    std::string placeholder;
    std::uint32_t now = 0;
    bool cancelled = false, failed = false, returning = false, accepted;
    State(const CatalogLoginData &services,ButtonManager &controls,MessageBox &dialogs,bool already)
        : shared(&services), buttons(&controls), messages(&dialogs), accepted(already) {}
    bool stopped() const { return cancelled; }
    bool reference() const { return !shared->localized && shared->locale == "en"; }
    CatalogSelection lookup(std::string_view id) const {
        return shared->content->catalogs().lookup(shared->locale,std::string(prefix)+std::string(id));
    }
    RemoteText prepare(std::string_view id,RemoteTextStyle style,SDL_Rect bounds) const {
        return prepareRemoteText(shared->data,shared->assets->fonts,lookup(id),style,bounds,reference());
    }
    std::string bounded(std::string_view text,std::size_t limit) const {
        const TextBuffer valid(shared->data,std::string(text));
        const auto end=std::upper_bound(valid.byteOffsets().begin(),valid.byteOffsets().end(),limit);
        return std::string(text.substr(0,*std::prev(end)));
    }
    NewAgentStatus preflight(std::string_view name) const {
        return shared->profiles ? shared->profiles->checkNewAgent(name) : NewAgentStatus::Io;
    }
    const char *validationError(const AgentRegistration &draft,std::string_view confirmation) const {
        if (accepted) return "registered";
        if (draft.name==bounded(placeholder,63)) return "username";
        if (draft.name.find_first_of(R"(:/\?.,"<>|*)")!=std::string::npos) return "characters";
        if (draft.name=="admin" || draft.name=="readwrite" || draft.name=="readonly") return "reserved";
        if (draft.password.empty()) return "password";
        if (draft.password!=confirmation) return "mismatch";
        switch (preflight(draft.name)) {
        case NewAgentStatus::Available: return nullptr;
        case NewAgentStatus::InvalidName: return "invalid-name";
        case NewAgentStatus::Duplicate: return "duplicate";
        case NewAgentStatus::Io: return "io";
        }
        return "io";
    }
    void validate(const AgentRegistration &draft) const {
        const TextBuffer name(shared->data,draft.name), password(shared->data,draft.password);
        if (accepted || draft.password.empty() || draft.password.size() > 32 || preflight(draft.name) != NewAgentStatus::Available)
            throw std::runtime_error("Registration draft failed integrity checks");
    }
    void reject(const std::exception &failure) {
        if (stopped()) return;
        failed=true; error=failure.what();
        messages->showError(shared->content->catalogs().lookup(shared->locale,"org.hackerelite.base:ui.action.failed.title"),
            shared->content->catalogs().lookup(shared->locale,"org.hackerelite.base:ui.action.failed.body"),now);
    }
    void submit() {
        if (stopped() || failed) return;
        try {
            std::array<std::string,3> values;
            for (std::size_t i=0;i<fieldIds.size();++i) {
                auto field=buttons->get(fieldIds[i]);
                if (!field) return;
                values[i]=bounded(field->caption,i==0?63:32);
            }
            AgentRegistration draft{std::move(values[0]),std::move(values[1])};
            if (const auto issue=validationError(draft,values[2])) {
                messages->showError(lookup("error.title"),lookup(std::string("error.")+issue),now);
                return;
            }
            validate(draft);
            registration=std::move(draft); accepted=true;
        } catch (const std::exception &failure) { reject(failure); }
    }
    void publish(Page next,std::array<std::optional<Field>,3> nextFields) {
        page = std::move(next); fields = std::move(nextFields);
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
        done->on(PointerAction::Up,[weak=self](Button &) { if (auto state=weak.lock()) state->submit(); });
    }
    void start() {
        placeholder=lookup("name.placeholder").message.text;
        const TextBuffer valid(shared->data,placeholder);
        auto tip=lookup("done-tooltip").message.text; buttons->validateTooltip(tip);
        Page next{prepare("title",RemoteTextStyle::Title,{80,60,350,25}),prepare("subtitle",RemoteTextStyle::Subtitle,{80,80,350,20}),
            prepare("body",RemoteTextStyle::Body,{80,270,360,100}),prepare("done",RemoteTextStyle::Button,{270,400,100,20}),std::move(tip)};
        std::array<std::optional<Field>,3> nextFields;
        for (std::size_t i=0;i<fieldNames.size();++i) {
            const std::string name=fieldNames[i];
            auto labelTip=lookup(name+".tooltip").message.text, inputTip=lookup(name+".input-tooltip").message.text;
            buttons->validateTooltip(labelTip); buttons->validateTooltip(inputTip);
            nextFields[i]=Field{prepare(name+".label",RemoteTextStyle::Button,{80,140+static_cast<int>(i)*30,170,20}),
                std::move(labelTip),std::move(inputTip),i==0?placeholder:std::string{}};
        }
        publish(std::move(next),std::move(nextFields));
    }
};
RegistrationScreen::RegistrationScreen(SDL_Window &window,SDL_Renderer &renderer,const CatalogLoginData &shared,
    bool already,std::uint32_t now)
    : messages(shared.data,buttons,shared.assets->fonts,shared.content->catalogs(),shared.locale,1024,768,shared.localized),
      _renderer(&renderer), _background(shared.assets->theme.color("Background").rgb()), _text(renderer,shared.assets->fonts,shared.assets->theme),
      _buttons(renderer,shared.assets->theme), _tooltips(renderer,shared.assets->fonts,shared.assets->theme), _messages(renderer,shared.assets->fonts,shared.assets->theme) {
    _state=std::make_shared<State>(shared,buttons,messages,already); _state->self=_state; _state->now=now;
    _state->back=prepareRemoteText(shared.data,shared.assets->fonts,shared.content->catalogs().lookup(shared.locale,"org.hackerelite.base:onboarding.return.label"),RemoteTextStyle::Button,returnBounds,_state->reference());
    buttons.enableTooltips(shared.data,shared.assets->fonts,shared.locale,768,_state->reference());
    auto back=buttons.add("onboarding_return",returnBounds); back->caption=_state->back.text;
    back->tooltip=shared.content->catalogs().lookup(shared.locale,"org.hackerelite.base:onboarding.return.tooltip").message.text;
    buttons.validateTooltip(back->tooltip);
    const std::weak_ptr<State> weak=_state;
    back->on(PointerAction::Up,[weak](Button &){if(auto state=weak.lock();state && !state->stopped())state->returning=true;});
    try { _state->start(); }
    catch (const std::exception &failure) { _state->reject(failure); }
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
    _state->registration.reset(); _state->returning=false; messages.close(); buttons.clear();
}
bool RegistrationScreen::animating() const { return !_state->stopped() && ((_input && _input->animating()) || messages.animating() || buttons.tooltipAnimating()); }
bool RegistrationScreen::takeReturnRequest() { return std::exchange(_state->returning,false) && !_state->stopped(); }
std::optional<AgentRegistration> RegistrationScreen::takeRegistration() { auto draft=std::exchange(_state->registration,{}); return _state->stopped()?std::nullopt:std::move(draft); }
std::optional<std::string> RegistrationScreen::takeError() { return std::exchange(_state->error,{}); }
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
