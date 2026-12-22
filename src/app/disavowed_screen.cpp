// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/disavowed_screen.h"
#include "ui/caption_reveal.h"
#include "ui/image_texture.h"
#include "ui/remote_text.h"
#include "ui/tooltip.h"
#include <array>
#include <utility>

namespace HackerElite {
namespace {
constexpr SDL_Rect returnBounds{984,728,32,32};
SDL_Rect narrativeBounds(DisavowedScreen::Kind kind) {
    using Kind = DisavowedScreen::Kind;
    switch (kind) {
    case Kind::ConnectionLost: return {220, 230, 450, 200};
    case Kind::GrandTourVictory: return {180, 130, 450, 350};
    case Kind::AuthoredCampaign: return {248, 210, 528, 300};
    case Kind::Disavowed:
    case Kind::ArcDefeat: return {120, 130, 450, 200};
    }
    throw std::logic_error("Unknown terminal presentation");
}
void check(bool value) { if (!value) throw std::runtime_error(SDL_GetError()); }
}
struct DisavowedScreen::State {
    SDL_Renderer *renderer;
    const CatalogLoginData *shared;
    ButtonManager *buttons;
    MessageBox *messages;
    ImageTexture logo;
    RemoteTextPainter painter;
    const Kind kind;
    const RemoteTextStyle bodyStyle;
    const SDL_Rect bodyBounds;
    CatalogSelection target;
    RemoteText shown;
    CaptionReveal reveal;
    std::shared_ptr<Button> body, returningButton;
    std::array<std::unique_ptr<ImageTexture>,3> icons;
    TooltipView tooltips;
    MessageBoxView dialogs;
    QuicksaveBar quicksaves;
    std::weak_ptr<State> self;
    enum class Phase { Blank, Narrative, Return } phase = Phase::Blank;
    std::uint32_t phaseStart, now;
    bool returning = false, cancelled = false;
    bool reference() const { return !shared->localized && shared->locale == "en"; }
    State(SDL_Renderer &r, const CatalogLoginData &s, ButtonManager &b, MessageBox &m, std::uint32_t time,
          std::optional<CatalogSelection> campaignNarrative, Kind presentation)
        : renderer(&r), shared(&s), buttons(&b), messages(&m), logo(r,s.assets->images[0]),
          painter(r,s.assets->fonts,s.assets->theme),
          kind(presentation),
          bodyStyle(kind == Kind::ConnectionLost ? RemoteTextStyle::Button : RemoteTextStyle::ClippedBody),
          bodyBounds(narrativeBounds(kind)),
          target(campaignNarrative ? std::move(*campaignNarrative)
                          : s.content->catalogs().lookup(s.locale,kind == Kind::ConnectionLost ? "org.hackerelite.base:connection-lost.body"
                                                                                         : "org.hackerelite.base:disavowed.body")),
          shown(prepareRemoteText(s.data,s.assets->fonts,target,bodyStyle,bodyBounds,reference())),
          reveal(s.data," "), tooltips(r,s.assets->fonts,s.assets->theme),
          dialogs(r,s.assets->fonts,s.assets->theme), quicksaves(r,s,b,m,QuicksaveBar::Placement::Recovery),
          phaseStart(time), now(time) {
        if (!s.resources) throw std::runtime_error("Disavowed resources are unavailable");
        auto blank = target; blank.message.text = " ";
        shown = prepareRemoteText(s.data,s.assets->fonts,blank,bodyStyle,bodyBounds,reference());
        body = b.add(kind == Kind::ConnectionLost ? "connection_lost" : "disavowed",bodyBounds); body->caption = " ";
        const auto tooltip = s.content->catalogs().lookup(s.locale,"org.hackerelite.base:obituary.return.tooltip").message.text;
        b.enableTooltips(s.data,s.assets->fonts,s.locale,768,reference());
        b.validateTooltip(tooltip);
        for (std::size_t i=0;i<icons.size();++i) {
            const auto path = "graphics/mainmenu/exitgame" + std::string(i==0 ? "" : i==1 ? "_h" : "_c") + ".tif";
            auto pixels = decodeTiff(s.resources->read(path),path); pixels.setAlpha(.85f);
            icons[i] = std::make_unique<ImageTexture>(r,pixels);
        }
        ButtonManager::Replacement preparation(b,{});
        returningButton = b.add(kind == Kind::ConnectionLost ? "connection_lost_mainmenu" : "disavowed_mainmenu",returnBounds);
        returningButton->tooltip = tooltip;
    }
    void bind() {
        returningButton->on(PointerAction::Up,[weak=self](Button &) {
            if (auto s=weak.lock();s && !s->cancelled) s->returning=true;
        });
    }
    void update(std::uint32_t time) {
        now=time;
        // Native time() compares whole seconds strictly beyond start+4.
        const auto seconds=(std::uint64_t(std::uint32_t(now-phaseStart))+phaseStart%1000)/1000;
        if (phase != Phase::Return && seconds>4) {
            if (phase==Phase::Blank) {
                reveal.start(target.message.text,now,std::uint32_t(target.message.text.size()*50));
                phase=Phase::Narrative; phaseStart=now;
            } else {
                ButtonManager::Replacement publication(*buttons,{});
                const std::array controls{returningButton}; publication.attach(controls); publication.commit();
                phase=Phase::Return;
            }
        }
        reveal.update(now);
        if (shown.text != reveal.text()) {
            auto prefix=target; prefix.message.text=reveal.text();
            auto next=prepareRemoteText(shared->data,shared->assets->fonts,prefix,bodyStyle,
                                        bodyBounds,reference());
            shown=std::move(next); body->caption=shown.text;
        }
        messages->update(now); buttons->updateTooltip(now);
    }
    void draw() {
        const auto background=shared->assets->theme.color("Background").rgb();
        check(SDL_SetRenderClipRect(renderer,nullptr));
        check(SDL_SetRenderDrawBlendMode(renderer,SDL_BLENDMODE_NONE));
        check(SDL_SetRenderDrawColor(renderer,background.r,background.g,background.b,255));
        check(SDL_RenderClear(renderer));
        if (kind == Kind::Disavowed) logo.draw(342,75,425,60,ImageDrawMode::Blend);
        painter.draw(shown);
        if (buttons->state(body)!=ButtonState::Normal) {
            const auto color=shared->assets->theme.color("TextBorder").rgb();
            check(SDL_SetRenderDrawColor(renderer,color.r,color.g,color.b,255));
            const SDL_FRect bounds{float(bodyBounds.x),float(bodyBounds.y),float(bodyBounds.w),float(bodyBounds.h)};
            check(SDL_RenderRect(renderer,&bounds));
        }
        check(SDL_SetRenderClipRect(renderer,nullptr));
        if (phase==Phase::Return) {
            const auto state=buttons->state(returningButton);
            icons[state==ButtonState::Pressed?2:state==ButtonState::Highlighted?1:0]->draw(
                returnBounds.x,returnBounds.y,returnBounds.w,returnBounds.h,ImageDrawMode::Blend);
        }
        if (kind != Kind::ConnectionLost) quicksaves.draw();
        tooltips.draw(*buttons); dialogs.draw(*messages);
    }
};
DisavowedScreen::DisavowedScreen(SDL_Renderer &r,const CatalogLoginData &s,std::uint32_t now,
                                 std::optional<CatalogSelection> campaignNarrative, Kind presentation)
    : messages(s.data,buttons,s.assets->fonts,s.content->catalogs(),s.locale,1024,768,s.localized),
      _state(std::make_shared<State>(r,s,buttons,messages,now,std::move(campaignNarrative),presentation)) {
    _state->self=_state;
    _state->bind();
}
DisavowedScreen::~DisavowedScreen() { cancel(); }
DisavowedScreen::Kind DisavowedScreen::kind() const { return _state->kind; }
void DisavowedScreen::start(std::uint32_t now) noexcept { _state->phaseStart=_state->now=now; }
void DisavowedScreen::event(const SDL_Event &event,std::uint32_t now) {
    if (_state->cancelled) return; _state->now=now; buttons.event(*_state->renderer,event);
}
void DisavowedScreen::update(std::uint32_t now) { if (!_state->cancelled) _state->update(now); }
void DisavowedScreen::draw() { if (!_state->cancelled) _state->draw(); }
bool DisavowedScreen::animating() const {
    return !_state->cancelled && (_state->phase!=State::Phase::Return || _state->reveal.active() ||
                                 messages.animating() || buttons.tooltipAnimating());
}
bool DisavowedScreen::takeReturnRequest() { return std::exchange(_state->returning,false) && !_state->cancelled; }
void DisavowedScreen::setQuicksaves(const QuicksaveSlots &slots) { _state->quicksaves.setSlots(slots); }
std::optional<QuicksaveBar::RecoverySlot> DisavowedScreen::takeQuicksaveRequest() {
    return _state->cancelled ? std::nullopt : _state->quicksaves.takeRecoveryRequest();
}
void DisavowedScreen::cancel() { _state->cancelled=true; _state->returning=false; _state->reveal.cancel(); messages.close(); buttons.clear(); }
}
