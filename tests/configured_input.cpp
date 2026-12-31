// SPDX-License-Identifier: GPL-3.0-or-later

#include "content/content_set.h"
#include "ui/catalog_login.h"
#include "ui/login_input.h"
#include "resources/detail.h"
#include <SDL3/SDL_main.h>
#include <array>
#include <iostream>
#include <cstring>

namespace {
using namespace HackerElite;
void check(bool value) { if (!value) throw std::runtime_error(SDL_GetError()); }
void require(bool value,const char *why) { if (!value) throw std::runtime_error(why); }
struct SdlLifetime { ~SdlLifetime() { SDL_Quit(); } };
using Surface=std::unique_ptr<SDL_Surface,decltype(&SDL_DestroySurface)>;
void run(const std::filesystem::path &root,const IcuData &data,const ContentSet &content,const std::filesystem::path &fallback) {
    const auto &catalogs = content.catalogs();
    Resources resources;resources.load(root,ResourceVariant::MacOS);
    LoginAssets assets(resources,{Detail::readFile(fallback,Detail::maxResourceBytes)});
    assets.theme.load("NAME: Input\nAUTHOR: Original test\nCOMMENT: Distinct field colors\nBackground 0 0 0\nPasswordBoxBackground 0.5 0 0.75\nDefaultText 0 1 0\nTextBorder 1 0 0\n");
    const SdlLifetime sdl;check(SDL_SetHint(SDL_HINT_IME_IMPLEMENTED_UI,"composition"));check(SDL_Init(SDL_INIT_VIDEO));
    std::unique_ptr<SDL_Window,decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("Hacker Elite configured input",1024,768,0),SDL_DestroyWindow);check(bool(window));
    std::unique_ptr<SDL_Renderer,decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(),nullptr),SDL_DestroyRenderer);check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(),1024,768,SDL_LOGICAL_PRESENTATION_LETTERBOX));
    ButtonManager buttons;
    MessageBox messages(data,buttons,assets.fonts,content,"en",1024,768,false);
    auto name=buttons.add("draft_name",{270,140,170,20});
    auto password=buttons.add("draft_password",{270,170,170,20});
    auto confirm=buttons.add("draft_confirm",{270,200,170,20});
    for(const auto &field:{name,password,confirm})buttons.makeEditable(field->id());
    auto submit=buttons.add("draft_done",{270,400,100,20});
    int submissions=0;submit->on(PointerAction::Up,[&](Button &){++submissions;});
    const InputConfiguration configuration{{{name->id(),InputFieldStyle::Text},{password->id(),InputFieldStyle::Password},{confirm->id(),InputFieldStyle::Password}},submit->id()};
    auto input=std::make_unique<LoginInput>(*window,*renderer,data,assets.fonts,buttons,messages,catalogs,assets.theme,"en",true,configuration);
    const auto id=SDL_GetWindowID(window.get());
    const auto key=[&](SDL_Keycode code){SDL_Event event{};event.type=SDL_EVENT_KEY_DOWN;event.key.windowID=id;event.key.key=code;input->event(event);};
    const auto text=[&](const char *value){SDL_Event event{};event.type=SDL_EVENT_TEXT_INPUT;event.text.windowID=id;event.text.text=value;check(SDL_PushEvent(&event));while(SDL_PollEvent(&event))if(event.type==SDL_EVENT_TEXT_INPUT)input->event(event);};
    const auto editing=[&](const char *value){SDL_Event event{};event.type=SDL_EVENT_TEXT_EDITING;event.edit.windowID=id;event.edit.text=value;event.edit.start=0;event.edit.length=0;input->event(event);};
    const auto draw=[&] {
        check(SDL_SetRenderDrawColor(renderer.get(),20,30,40,255));check(SDL_RenderClear(renderer.get()));
        input->draw(100);Surface raw(SDL_RenderReadPixels(renderer.get(),nullptr),SDL_DestroySurface);check(bool(raw));
        Surface rgba(SDL_ConvertSurface(raw.get(),SDL_PIXELFORMAT_RGBA32),SDL_DestroySurface);check(bool(rgba));check(SDL_RenderPresent(renderer.get()));return rgba;
    };
    const auto color=[](SDL_Surface &frame,int x,int y,int r,int g,int b){
        const auto *pixel=static_cast<const std::uint8_t*>(frame.pixels)+y*frame.pitch+x*4;
        return pixel[0]==r && pixel[1]==g && pixel[2]==b;
    };
    const auto sameRegion=[](SDL_Surface &a,SDL_Surface &b,SDL_Rect bounds){
        for(int y=bounds.y;y<bounds.y+bounds.h;++y)
            if(std::memcmp(static_cast<const std::uint8_t*>(a.pixels)+y*a.pitch+bounds.x*4,
                static_cast<const std::uint8_t*>(b.pixels)+y*b.pitch+bounds.x*4,bounds.w*4))return false;
        return true;
    };
    auto blank=draw();require(!buttons.highlighted() && !SDL_TextInputActive(window.get()),"Configuration assigned initial focus");
    require(color(*blank,439,175,0,0,0),"Registration password left the final column uncleared");
    key(SDLK_TAB);text("A\u0301V");require(name->caption=="A\u0301V" && password->caption.empty(),"Configured text field lost committed Unicode");
    key(SDLK_BACKSPACE);key(SDLK_BACKSPACE);require(name->caption.empty(),"Configured text backspace split a grapheme");
    text("Agent");auto highlightedName=draw();require(color(*highlightedName,270,140,255,0,0),"Text field lost native TextBorder color");
    key(SDLK_TAB);text("A\u0301");require(password->caption=="A\u0301" && confirm->caption.empty() && !input->animating(),"Second configured field lost its independent masked value");
    auto mask=draw();require(color(*mask,270,170,255,255,255) && color(*mask,439,175,255,255,255),"Registration password border was themed or translucent");
    bool whiteInk=false;
    for(int y=171;y<189;++y)for(int x=271;x<439;++x) {
        whiteInk=whiteInk || color(*mask,x,y,255,255,255);
        require(!color(*mask,x,y,0,255,0),"Registration password glyph used themed DefaultText");
    }
    require(whiteInk,"Registration password produced no opaque white glyph");
    require(input->replace(password->id(),"V"),"Password replacement failed");auto one=draw();require(sameRegion(*mask,*one,password->bounds),"Password mask revealed glyphs or counted UTF-8 bytes");
    editing("A\u0301");auto preedit=draw();require(password->caption=="V" && submissions==0,"Password composition committed text or submitted");
    key(SDLK_RETURN);require(submissions==0,"Configured submit bypassed IME confirmation");
    editing("V");auto asciiPreedit=draw();require(sameRegion(*preedit,*asciiPreedit,password->bounds),"Password composition revealed source glyphs");
    key(SDLK_ESCAPE);require(password->caption=="V","Composition cancel changed committed password");
    key(SDLK_TAB);text("Confirm");require(confirm->caption=="Confirm" && password->caption=="V" && name->caption=="Agent","Third field reused another value");
    key(SDLK_ESCAPE);require(confirm->caption.empty() && password->caption=="V","Escape cleared a different field");
    key(SDLK_RETURN);key(SDLK_KP_ENTER);require(submissions==2,"Configured Enter target was not activated");
    key(SDLK_TAB);require(buttons.highlighted()==name,"Three-field Tab traversal did not wrap");
    bool rejected=false;try{input->animateFields("A","V",1,0);}catch(const std::logic_error &){rejected=true;}
    require(rejected && name->caption=="Agent" && password->caption=="V","Two-field animation indexed a three-field configuration");
    auto invalid=configuration;invalid.fields.push_back(invalid.fields[0]);rejected=false;
    try{LoginInput candidate(*window,*renderer,data,assets.fonts,buttons,messages,catalogs,assets.theme,"en",true,invalid);}catch(const std::invalid_argument &){rejected=true;}
    require(rejected && SDL_TextInputActive(window.get()) && buttons.highlighted()==name,"Rejected configuration disturbed another input owner");
    buttons.remove(confirm);buttons.highlightNextEditable();buttons.highlightNextEditable();require(buttons.highlighted()==name,"Removed configured field retained Tab registration");
    const std::array outgoing{name, password, submit};
    bool rolledBack = false;
    try {
        ButtonManager::Replacement replacement(buttons, outgoing);
        auto field = buttons.add(name->id(), name->bounds);
        buttons.makeEditable(field->id());
        buttons.add(submit->id(), submit->bounds);
        InputConfiguration bad{{{field->id(), InputFieldStyle::Text}, {field->id(), InputFieldStyle::Text}},
                               submit->id()};
        LoginInput candidate(*window, *renderer, data, assets.fonts, buttons, messages, catalogs, assets.theme, "en",
                             true, bad);
        replacement.commit();
    } catch (const std::invalid_argument &) {
        rolledBack = true;
    }
    require(rolledBack && buttons.get(name->id()) == name && buttons.editable(name->id()) &&
                buttons.highlighted() == name && SDL_TextInputActive(window.get()),
            "Failed editor preflight lost the old field, focus or SDL text input");
    key(SDLK_BACKSPACE);
    text("t");
    require(name->caption == "Agent", "Rolled-back editor could not resume editing its retained value");

    std::unique_ptr<LoginInput> nextInput;
    std::shared_ptr<Button> nextName, nextSubmit;
    {
        ButtonManager::Replacement replacement(buttons, outgoing);
        nextName = buttons.add(name->id(), name->bounds);
        nextName->caption = "Next";
        buttons.makeEditable(nextName->id());
        nextSubmit = buttons.add(submit->id(), submit->bounds);
        nextSubmit->on(PointerAction::Up, [&](Button &) { ++submissions; });
        nextInput = std::make_unique<LoginInput>(
            *window, *renderer, data, assets.fonts, buttons, messages, catalogs, assets.theme, "en", true,
            InputConfiguration{{{nextName->id(), InputFieldStyle::Text}}, nextSubmit->id()});
        nextInput->draw(100);
        require(buttons.highlighted() == name && SDL_TextInputActive(window.get()) && nextName->caption == "Next",
                "Candidate preflight acquired focus or changed the old input session");
        replacement.commit();
    }
    input.reset();
    for (const auto &control : outgoing)
        buttons.remove(control);
    require(!SDL_TextInputActive(window.get()) && !buttons.highlighted() && buttons.get(name->id()) == nextName &&
                buttons.editable(nextName->id()) && !buttons.editable(password->id()),
            "Old editor teardown damaged the replacement or retained platform input");
    input = std::move(nextInput);
    key(SDLK_TAB);
    text("A\u0301");
    require(SDL_TextInputActive(window.get()) && buttons.highlighted() == nextName &&
                nextName->caption == "NextA\u0301" && name->caption == "Agent",
            "Replacement did not acquire text input independently of its retired owner");
    std::array conflictingIds{ButtonManager::ControlId{nextName, nextSubmit->id()}};
    bool renameRejected = false;
    try {
        buttons.renameControls(conflictingIds);
    } catch (const std::runtime_error &) {
        renameRejected = true;
    }
    require(renameRejected && buttons.get(name->id()) == nextName && buttons.highlighted() == nextName,
            "A conflicting ID rename changed the accepted field or focus");

    std::array renamedIds{ButtonManager::ControlId{nextName, "renamed_field"},
                          ButtonManager::ControlId{nextSubmit, "renamed_submit"}};
    editing("draft");
    buttons.renameControls(renamedIds);
    key(SDLK_RETURN);
    require(submissions == 2 && input->composing() && buttons.editable(nextName->id()) && buttons.highlighted() == nextName,
            "Renaming controls lost focus, Tab registration or active composition");
    key(SDLK_ESCAPE);
    key(SDLK_RETURN);
    require(submissions == 3, "Replacement submit routed to a retired control or dispatched twice");
    key(SDLK_TAB);
    require(buttons.highlighted() == nextName, "Replacement Tab traversal retained an old editable slot");
    nextSubmit->on(PointerAction::Up, [&](Button &) { input.reset(); });
    key(SDLK_RETURN);
    require(!input && !SDL_TextInputActive(window.get()),"Configured callback could not destroy its input owner");
    buttons.remove(nextName); buttons.remove(nextSubmit);
    auto line = buttons.add("native_form", {100, 100, 200, 20}); line->caption = "Fill this in";
    buttons.makeEditable(line->id());
    input = std::make_unique<LoginInput>(*window, *renderer, data, assets.fonts, buttons, messages, catalogs,
        assets.theme, "en", true, InputConfiguration{{{line->id(), InputFieldStyle::Text}}, {}, InputReturnAction::Newline});
    key(SDLK_RETURN); require(line->caption == "Fill this in", "Unfocused form Return changed a caption");
    key(SDLK_TAB); text("A"); require(line->caption == "Fill this inA", "Form focus cleared the placeholder");
    key(SDLK_RETURN); key(SDLK_KP_ENTER);
    require(line->caption == "Fill this inA\n\n" && submissions == 3, "Form Return submitted or discarded its newline");
    draw(); key(SDLK_ESCAPE); text("A\u0301"); key(SDLK_BACKSPACE);
    require(line->caption.empty(), "Form newline policy broke UTF-8 editing or Escape clearing");
    input.reset(); require(!SDL_TextInputActive(window.get()), "Form editor retained platform input");
    buttons.remove(line);
    auto raw = buttons.add("passwordscreen_password", {206, 251, 145, 14});
    buttons.makeEditable(raw->id());
    input = std::make_unique<LoginInput>(*window, *renderer, data, assets.fonts, buttons, messages, catalogs,
        assets.theme, "en", true, InputConfiguration{{{raw->id(), InputFieldStyle::LoginCode}}, {}, InputReturnAction::Newline});
    key(SDLK_RETURN); require(raw->caption.empty(), "Unfocused password Return edited the field");
    key(SDLK_TAB); text("Raw"); key(SDLK_RETURN); key(SDLK_KP_ENTER);
    require(raw->caption == "Raw\n\n" && submissions == 3, "Masked password Return submitted or discarded LF");
    auto reveal=input->prepareReplacements({},InputFieldReveal{raw->id(),"Aé",200,100});
    require(reveal->current(),"Prepared single-field reveal lost its original registration");reveal->publish();
    input->updateCaptions(300);require(raw->caption=="Aé", "Single password field lost its completed UTF-8 reveal");
    auto empty=input->prepareReplacements({},InputFieldReveal{raw->id(),"",0,300});empty->publish();input->updateCaptions(301);
    require(raw->caption=="Aé", "Native zero-rate empty reveal replaced the original caption");
    draw(); key(SDLK_ESCAPE); require(raw->caption.empty(), "Password Escape did not clear the highlighted field");
    input.reset(); require(!SDL_TextInputActive(window.get()), "Password editor retained platform input");
    std::cout<<"Video: "<<SDL_GetCurrentVideoDriver()<<"; renderer: "<<SDL_GetRendererName(renderer.get())<<'\n';
    std::cout<<"Configured Unicode/IME, field rendering, submission, editor replacement and teardown passed\n";
}
}
int main(int argc,char *argv[]) {
    try{if(argc!=5)return 2;const auto path=[](const char *v){const std::string_view s(v);return std::filesystem::path(std::u8string(s.begin(),s.end()));};
        const IcuData data(path(argv[2]));const auto content=ContentSet::load({path(argv[3])},&data);run(path(argv[1]),data,content,path(argv[4]));return 0;
    }catch(const std::exception &error){std::cerr<<"Configured input: "<<error.what()<<'\n';return 1;}
}
