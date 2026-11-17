// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/mission_contact_page.h"
#include "ui/caption_reveal.h"
#include "ui/public_server_controls.h"
#include "ui/remote_text.h"
#include <algorithm>
#include <array>
#include <deque>
#include <utility>

namespace HackerElite {
namespace {
constexpr std::string_view prefix="org.hackerelite.base:remote.contact.";
void check(bool value) { if (!value) throw std::runtime_error(SDL_GetError()); }
constexpr SDL_Rect transcript{20,45,405,220};
constexpr std::array<std::string_view,8> choiceKeys{"money-reason","target","security","more-money","half-upfront","all-upfront","agree","refuse"};
}
struct MissionContactPage::State {
    SDL_Renderer *renderer;
    const CatalogLoginData *shared;
    GameSession *session;
    ButtonManager *buttons;
    MessageBox *messages;
    PublicServerControls controls;
    RemoteTextPainter painter;
    ButtonBackgrounds backgrounds;
    std::array<std::unique_ptr<ImageTexture>,3> icons;
    std::array<std::shared_ptr<Button>,14> rowButtons;
    std::array<CatalogSelection,14> visible;
    std::vector<RemoteText> rows, labels;
    std::vector<std::pair<std::shared_ptr<Button>,unsigned>> choices;
    std::vector<std::shared_ptr<Button>> choiceLabels;
    std::array<CatalogSelection,8> captions;
    std::deque<CatalogSelection> queued;
    std::unique_ptr<CaptionReveal> reveal;
    CatalogSelection activeLine;
    std::weak_ptr<State> self;
    std::uint64_t revision, access, epoch=0;
    std::uint32_t id, now;
    std::optional<MissionContactQuestion> request;
    std::optional<std::string> error;
    bool started=false,failed=false;
    State(SDL_Renderer &r,const CatalogLoginData &s,ButtonManager &b,MessageBox &m,GameSession &game,
          std::uint32_t mission,std::uint32_t time)
        :renderer(&r),shared(&s),session(&game),buttons(&b),messages(&m),
         controls(s.data,s.content->catalogs(),s.assets->fonts,s.locale,s.localized,{&b,&m}),
         painter(r,s.assets->fonts,s.assets->theme),backgrounds(r,s.assets->theme),revision(game.revision()),
         access(game.remoteAccessEpoch()),id(mission),now(time) {}
    CatalogSelection catalog(std::string_view key) const { return shared->content->catalogs().lookup(shared->locale,std::string(prefix)+std::string(key)); }
    CatalogSelection format(std::string_view key,const MessageArguments &arguments) const {
        return shared->content->catalogs().format(shared->locale,std::string(prefix)+std::string(key),arguments);
    }
    RemoteText text(const CatalogSelection &selected,SDL_Rect bounds) const {
        return prepareRemoteText(shared->data,shared->assets->fonts,selected,RemoteTextStyle::ClippedText,bounds,
                                 !shared->localized && shared->locale=="en");
    }
    SDL_Rect bounds(unsigned row) const { return {22,50+15*int(row),400,15}; }
    bool bound() const {
        return session->state() && session->revision()==revision && session->remoteAccessEpoch()==access &&
            session->missionContactEpoch()==epoch && session->missionContactId()==id &&
            session->state()->connected && session->state()->route.size()>=2 && session->state()->isInternalServices(session->state()->route.back());
    }
    bool current() const { return bound() && std::ranges::all_of(controls.registrations(),[&](const auto &b) {return buttons->contains(b);}); }
    bool interactive() const { return started && !failed && current() && !messages->visible(); }
    void failure(const std::exception &why) { if (!failed) error=why.what(); failed=true; }
    std::vector<RemoteText> prepareRows(const std::array<CatalogSelection,14> &lines) {
        std::vector<RemoteText> result; result.reserve(14);
        for (unsigned i=0;i<14;++i) result.push_back(text(lines[i],bounds(i)));
        return result;
    }
    void publishRows(std::array<CatalogSelection,14> lines,std::vector<RemoteText> prepared) {
        std::array<std::string,14> captions;
        for (unsigned i=0;i<14;++i) captions[i]=lines[i].message.text;
        visible.swap(lines); rows.swap(prepared);
        for (unsigned i=0;i<14;++i) rowButtons[i]->caption.swap(captions[i]);
    }
    void preflight(const CatalogSelection &line) { painter.draw(text(line,bounds(13))); }
    void enqueue(std::deque<CatalogSelection> &target,CatalogSelection line) {
        preflight(line); target.push_back(std::move(line));
    }
    void action(const std::shared_ptr<Button> &button,unsigned question) {
        button->on(PointerAction::Up,[weak=self,question](Button &) {
            if (auto s=weak.lock();s && s->interactive()) s->request=static_cast<MissionContactQuestion>(question);
        });
        button->on(PointerAction::Down,[weak=self](Button &b) {
            if (auto s=weak.lock();s && s->interactive()) s->buttons->press(s->buttons->get(b.id()));
        });
        button->on(PointerAction::Move,[weak=self](Button &b) {
            if (auto s=weak.lock();s && s->interactive()) s->buttons->hover(s->buttons->get(b.id()),s->now);
        });
    }
};
MissionContactPage::MissionContactPage(SDL_Renderer &renderer,const CatalogLoginData &shared,ButtonManager &buttons,
    MessageBox &messages,GameSession &session,std::uint32_t id,MissionContactOutcome eligibility,std::uint32_t now)
    :_state(std::make_shared<State>(renderer,shared,buttons,messages,session,id,now)) {
    auto &s=*_state; s.self=_state;
    if (!session.state() || !session.usesGameplay(*shared.content) || !session.state()->connected ||
        (eligibility!=MissionContactOutcome::Eligible && eligibility!=MissionContactOutcome::CriminalRefusal))
        throw std::logic_error("Contact page requires an admitted start");
    ButtonManager::Replacement replacement(buttons,std::span<const std::shared_ptr<Button>>{});
    const auto title=s.controls.add("contact_title",{20,30,405,15}); title->caption=s.catalog("title").message.text;
    s.labels.push_back(prepareRemoteText(shared.data,shared.assets->fonts,s.catalog("title"),RemoteTextStyle::Button,
                                       title->bounds,!shared.localized && shared.locale=="en"));
    s.controls.add("contact_border",transcript);
    auto empty=s.catalog("empty");
    for (unsigned i=0;i<14;++i) { s.visible[i]=empty; s.rowButtons[i]=s.controls.add("contact_text "+std::to_string(i),s.bounds(i)); }
    s.rows=s.prepareRows(s.visible);
    for (unsigned i=0;i<8;++i) s.captions[i]=s.catalog("choice."+std::string(choiceKeys[i]));
    if (eligibility==MissionContactOutcome::CriminalRefusal) s.captions[7]=s.catalog("choice.criminal-refusal");
    constexpr std::array names{"menuscreenoption.tif","menuscreenoption_h.tif","menuscreenoption_c.tif"};
    for (unsigned i=0;i<3;++i) { const auto path="graphics/"+std::string(names[i]); s.icons[i]=std::make_unique<ImageTexture>(renderer,decodeTiff(shared.resources->read(path),path)); }
    for (unsigned i=0;i<8;++i) {
        if (eligibility==MissionContactOutcome::CriminalRefusal && i!=7) continue;
        const int x=i<5 ? 20 : 230,y=i<5 ? 300+20*int(i) : 200+20*int(i);
        auto icon=s.controls.add("contact_questionb "+std::to_string(i),{x,y,16,16});
        auto label=s.controls.add("contact_question "+std::to_string(i),{x+15,y,185,15});
        icon->caption=label->caption=s.captions[i].message.text;
        icon->tooltip=label->tooltip=s.catalog("choice.tooltip").message.text; buttons.validateTooltip(label->tooltip);
        s.labels.push_back(s.text(s.captions[i],label->bounds));
        s.action(icon,i);s.action(label,i);s.choices.emplace_back(icon,i);s.choiceLabels.push_back(label);
    }
    for (const auto key : {"system.channel","system.version","system.online","space"}) s.enqueue(s.queued,s.catalog(key));
    s.enqueue(s.queued,s.format("entered",{{"user",session.state()->profile.registration.name}}));
    const auto anonymous=s.catalog("anonymous").message.text;
    s.enqueue(s.queued,s.format("entered",{{"user",anonymous}}));
    s.enqueue(s.queued,s.catalog("space"));
    s.enqueue(s.queued,s.format("speaker",{{"user",anonymous},{"message",s.catalog(eligibility==MissionContactOutcome::Eligible ? "greeting" : "criminal.first").message.text}}));
    s.enqueue(s.queued,s.catalog(eligibility==MissionContactOutcome::Eligible ? "greeting.help" : "criminal.second"));
    draw(); replacement.commit(ButtonManager::Replacement::Interaction::Retain);
}
MissionContactPage::~MissionContactPage() {
    if (_state->started && _state->bound()) _state->session->interruptMissionContact();
}
void MissionContactPage::start() noexcept { _state->epoch=_state->session->missionContactEpoch();_state->started=true; }
void MissionContactPage::setEventTime(std::uint32_t now) noexcept { _state->now=now; }
std::vector<std::shared_ptr<Button>> MissionContactPage::registrations() const { return _state->controls.registrations(); }
std::optional<MissionContactQuestion> MissionContactPage::takeQuestionRequest() { return std::exchange(_state->request,{}); }
std::optional<std::string> MissionContactPage::takeError() { return std::exchange(_state->error,{}); }
bool MissionContactPage::animating() const { return !_state->failed && (_state->reveal || !_state->queued.empty()); }
void MissionContactPage::answer(MissionContactQuestion question,SessionContactChange &change,const std::function<void()> &publish) {
    auto &s=*_state; if (!s.interactive()) return;
    auto queue=s.queued;
    s.enqueue(queue,s.format("speaker",{{"user",s.session->state()->profile.registration.name},
                                       {"message",s.captions.at(static_cast<unsigned>(question)).message.text}}));
    if (change.outcome()==MissionContactOutcome::Unavailable) {
        s.enqueue(queue,s.format("speaker",{{"user",s.catalog("anonymous").message.text},{"message",s.catalog("unavailable").message.text}}));
    } else {
        if (change.replies().empty() && (change.outcome()==MissionContactOutcome::Unsupported || change.outcome()==MissionContactOutcome::Denied))
            s.enqueue(queue,s.format("speaker",{{"user",s.catalog("anonymous").message.text},
                {"message",s.catalog(change.outcome()==MissionContactOutcome::Unsupported ? "unsupported" : "denied").message.text}}));
        for (unsigned i=0;i<change.replies().size();++i) {
            auto reply=formatSessionTextSelection(*s.shared->content,s.shared->locale,change.replies()[i]);
            if (!i) reply=s.format("speaker",{{"user",s.catalog("anonymous").message.text},{"message",reply.message.text}});
            s.enqueue(queue,std::move(reply));
        }
        s.enqueue(queue,s.catalog("space"));
    }
    publish(); s.queued.swap(queue); s.epoch=s.session->missionContactEpoch();
}
void MissionContactPage::update(std::uint32_t now) {
    auto &s=*_state;s.now=now;if (!s.started || s.failed || !s.current()) return;
    try {
        if (s.reveal) {
            const auto done=s.reveal->update(now);
            auto lines=s.visible;lines[13]=s.activeLine;lines[13].message.text=s.reveal->text();
            s.publishRows(lines,s.prepareRows(lines));
            if (done) s.reveal.reset();
            return;
        }
        if (s.queued.empty()) return;
        auto lines=s.visible;std::rotate(lines.begin(),lines.begin()+1,lines.end());
        auto next=s.queued.front(); auto caption=std::make_unique<CaptionReveal>(s.shared->data,s.visible[13].message.text);
        caption->start(next.message.text,now,std::max<std::uint32_t>(1,next.message.text.size()*5));
        lines[13]=next;lines[13].message.text=caption->text();
        s.publishRows(lines,s.prepareRows(lines));s.activeLine=std::move(next);s.reveal=std::move(caption);s.queued.pop_front();
    } catch (const std::exception &why) { s.failure(why); }
}
void MissionContactPage::draw() {
    auto &s=*_state;
    const bool clipped=SDL_RenderClipEnabled(s.renderer);
    SDL_Rect previous{};check(SDL_GetRenderClipRect(s.renderer,&previous));
    struct Clip {
        SDL_Renderer *renderer;
        bool enabled;
        SDL_Rect bounds;
        ~Clip() {SDL_SetRenderClipRect(renderer,enabled ? &bounds : nullptr);}
    } restore{s.renderer,clipped,previous};
    check(SDL_SetRenderClipRect(s.renderer,nullptr));
    s.backgrounds.button({20,30,405,15},ButtonState::Normal);
    const auto background=s.shared->assets->theme.color("Background").rgb();
    check(SDL_SetRenderDrawColor(s.renderer,background.r,background.g,background.b,255));
    for (unsigned i=0;i<14;++i) { SDL_FRect rect{float(s.bounds(i).x),float(s.bounds(i).y),400,15};check(SDL_RenderFillRect(s.renderer,&rect)); }
    check(SDL_SetRenderDrawColor(s.renderer,255,255,255,255));
    const SDL_FRect rect{float(transcript.x),float(transcript.y),float(transcript.w),float(transcript.h)};check(SDL_RenderRect(s.renderer,&rect));
    for (const auto &line:s.rows) s.painter.draw(line);
    s.painter.draw(s.labels.front());
    for (std::size_t i=0;i<s.choices.size();++i) {
        const auto &button=s.choices[i].first;
        const auto state=s.buttons->state(button);
        check(SDL_SetRenderClipRect(s.renderer,&button->bounds));
        s.icons[state==ButtonState::Pressed ? 2 : state==ButtonState::Highlighted ? 1 : 0]->draw(button->bounds.x,button->bounds.y,ImageDrawMode::Opaque);
        const auto &label=s.choiceLabels[i];
        const auto &b=label->bounds;const SDL_FRect outline{float(b.x),float(b.y),float(b.w),float(b.h)};
        check(SDL_SetRenderClipRect(s.renderer,&b));
        check(SDL_SetRenderDrawColor(s.renderer,background.r,background.g,background.b,255));
        check(SDL_RenderFillRect(s.renderer,&outline));
        s.painter.draw(s.labels[i+1]);
        if (s.buttons->state(label)!=ButtonState::Normal) {
            check(SDL_SetRenderClipRect(s.renderer,&b));
            const auto color=s.shared->assets->theme.color("TextBorder").rgb();
            check(SDL_SetRenderDrawColor(s.renderer,color.r,color.g,color.b,255));
            check(SDL_RenderRect(s.renderer,&outline));
        }
    }
}
} // namespace HackerElite
