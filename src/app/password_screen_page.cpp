// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/password_screen_page.h"
#include "game/high_security.h"
#include "ui/image_texture.h"
#include "ui/login_input.h"
#include "ui/public_server_controls.h"
#include "ui/remote_text.h"
#include <algorithm>
#include <ctime>
#include <utility>

namespace HackerElite {
namespace {
constexpr auto fieldId = "passwordscreen_password";
std::optional<std::string_view> firstQuoted(std::string_view value) {
    const auto first = value.find('\'');
    if (first == value.npos) return {};
    const auto last = value.find('\'', first + 1);
    if (last == value.npos) return {};
    return value.substr(first + 1, last - first - 1);
}
}
struct PasswordScreenPage::State final : PasswordTargetPresentation {
    struct Source final : HighSecurityPresentation {
        std::weak_ptr<State> owner;
        explicit Source(std::weak_ptr<State> value):owner(std::move(value)){}
        bool active() const noexcept override {const auto s=owner.lock();return s && s->active();}
        bool belongsTo(const GameSession &g) const noexcept override {const auto s=owner.lock();return s && &s->session==&g;}
        std::optional<SecurityChallengeKind> challenge() const noexcept override {return SecurityChallengeKind::Password;}
    };
    SDL_Renderer &renderer;
    const CatalogLoginData &shared;
    ButtonManager &buttons;
    GameSession &session;
    PublicServerControls controls;
    RemoteTextPainter painter;
    std::weak_ptr<State> self;
    std::vector<std::string> route;
    std::optional<SessionInitializedWorld> roles;
    SessionPasswordChallenge challenge;
    std::optional<std::vector<SessionSecurityChallenge>> requirements;
    std::shared_ptr<HighSecurityPresentation> source;
    std::string company;
    bool bank = false, lan = false, lanAuthentication = false, plotPersonal = false;
    std::optional<InitializedComputerRole> siteRole;
    std::optional<LanNodeKind> lanPassword;
    std::optional<std::uint32_t> lanPasswordNodeId;
    std::uint64_t revision, access = 0;
    std::optional<std::uint64_t> lanConnection;
    std::uint32_t now;
    bool started = false, failed = false, reference, poll = false;
    std::vector<RemoteText> text;
    std::unique_ptr<ImageTexture> panel;
    std::unique_ptr<LoginInput> input;
    std::optional<PasswordTarget> target;
    std::optional<std::string> known, error;
    State(SDL_Renderer &r, const CatalogLoginData &s, ButtonManager &b, MessageBox &m, GameSession &game,
          const SessionState &snapshot, std::uint32_t time, Entry entry)
        : renderer(r), shared(s), buttons(b), session(game),
          controls(s.data,s.content->catalogs(),s.assets->fonts,s.locale,s.localized,{&b,&m}),
          painter(r,s.assets->fonts,s.assets->theme), route(snapshot.route), roles(snapshot.initializedWorld),
          revision(game.revision()), now(time), reference(!s.localized && s.locale == "en") {
        const auto *computer = route.empty() ? nullptr : snapshot.computerAt(route.back());
        const bool reset = entry == Entry::LanReset;
        const bool direct = entry == Entry::Direct;
        const bool logServer = entry == Entry::LanLogServer;
        const auto role = roles && computer ? roles->role(computer->address) : std::nullopt;
        plotPersonal = computer && computer->layout == ComputerLayout::PlotPersonal;
        if (plotPersonal) reference = false;
        if (isScopedPasswordRole(role)) {
            siteRole = role;
            reference = false;
        }
        if (direct && role != InitializedComputerRole::Protovision && !plotPersonal)
            throw std::logic_error("Direct password entry requires a standalone site");
        bank=computer && hasBankAdministration(snapshot,computer->address);
        const auto *mainServer = direct || reset ? nullptr : game.lanMainServerPage();
        const auto *authenticationNode = direct || reset ? nullptr : game.lanAuthenticationPage();
        lan = mainServer != nullptr;
        lanAuthentication = authenticationNode != nullptr;
        const auto *node = direct ? nullptr : reset ? game.lanEntryNode() :
            logServer ? game.lanLogServerPage() : game.lanPasswordNode();
        if (node) lanPassword = node->kind;
        if (reset && (!node || node->kind != LanNodeKind::Modem || !node->passwordChallenge))
            throw std::logic_error("LAN reset requires its dialled modem challenge");
        if (logServer && !node)
            throw std::logic_error("LAN log-server entry requires its welcome");
        if (node) lanPasswordNodeId = node->id;
        else if (authenticationNode) lanPasswordNodeId = authenticationNode->id;
        else if (mainServer) lanPasswordNodeId = mainServer->id;
        const auto *captured = direct ? (computer && computer->passwordChallenge ? &*computer->passwordChallenge : nullptr)
            : node ? &*node->passwordChallenge : game.passwordScreenChallenge();
        const auto *parent = direct || lanPassword ? nullptr : game.highSecurityRequirements(snapshot);
        const bool standalone = computer && !computer->highSecurity &&
            (siteRole || plotPersonal || role == InitializedComputerRole::InterNic);
        const bool protectedSite = bank || lan || lanAuthentication;
        const bool parentPassword = parent && std::ranges::any_of(*parent,
            [](const auto &requirement) { return requirement.kind == SecurityChallengeKind::Password; });
        if (!snapshot.connected || route.size() < 2 || !computer || !captured ||
            (!lanPassword && !(protectedSite ? parentPassword : standalone)))
            throw std::logic_error("Password screen requires its known captured challenge");
        challenge = *captured;
        if (parent) requirements = *parent;
        company = computer->company;
        const auto key = direct || reset || logServer ? std::string_view(route.back()) : game.passwordScreenKey();
        const auto nodeScope = direct || reset ? std::nullopt : game.passwordScreenNodeScope();
        const auto code = std::ranges::find_if(snapshot.codes, [&](const SessionCode &saved) {
            return saved.address == key && saved.lanNode == nodeScope;
        });
        if (code != snapshot.codes.end()) known = code->value;
    }
    bool registered() const {
        return std::ranges::all_of(controls.registrations(),[&](const auto &button){return buttons.contains(button);});
    }
    bool attached() const {
        const auto *state = session.state();
        return state && state->bootComplete && state->connected && state->route == route &&
            session.revision() == revision && state->initializedWorld == roles;
    }
    bool retainedOnLan() const {
        const auto *node = session.currentLanNode();
        return lanConnection && session.lanConnectionEpoch() == lanConnection &&
            node && node->kind == LanNodeKind::FileServer && attached();
    }
    bool valid() const {
        if (!attached() || (session.remoteAccessEpoch() != access && (!lanPasswordNodeId || !retainedOnLan()))) return false;
        const auto *state = session.state();
        const auto *computer = state->computerAt(route.back());
        const auto *captured = session.passwordScreenChallenge();
        const auto *node = lan ? session.lanMainServerPage() :
            lanAuthentication ? session.lanAuthenticationPage() : session.lanPasswordNode();
        const auto *parent = lanPassword ? nullptr : session.highSecurityRequirements(*state);
        return computer && captured && *captured == challenge &&
            (!plotPersonal || computer->layout == ComputerLayout::PlotPersonal) &&
            (parent ? requirements && *parent == *requirements : !requirements) &&
            (!bank || hasBankAdministration(*state, computer->address)) &&
            (!lanPassword || (node && node->kind == *lanPassword)) &&
            (!lanPasswordNodeId || (node && node->id == *lanPasswordNodeId));
    }
    bool active() const noexcept override { return started && !failed && input && registered() && valid(); }
    CatalogSelection lookup(std::string_view key) const {
        return shared.content->catalogs().lookup(shared.locale,"org.hackerelite.base:remote.password."+std::string(key));
    }
    void label(std::string id, CatalogSelection value, RemoteTextStyle style, SDL_Rect bounds) {
        auto prepared = prepareRemoteText(shared.data,shared.assets->fonts,value,style,bounds,reference);
        controls.add(std::move(id),bounds)->caption=prepared.text; text.push_back(std::move(prepared));
    }
    void prefill() {
        if (!active() || controls.messages().visible() || !session.state()->speed || !known) return;
        if (const auto code = firstQuoted(*known)) {
            auto pending=input->prepareReplacements({},InputFieldReveal{fieldId,std::string(*code),
                static_cast<std::uint32_t>(code->size()*50),now});
            if (!active() || !pending->current()) throw std::runtime_error("Password prefill became stale");
            pending->publish();
        }
    }
    std::unique_ptr<PasswordPresentationCommit> prepare(std::optional<std::string_view> name,
                                                       std::optional<std::string_view> code) override {
        if (!active() || name) throw std::runtime_error("Password-only field is no longer current");
        std::optional<InputFieldReveal> reveal;
        if (code) reveal=InputFieldReveal{fieldId,std::string(*code),static_cast<std::uint32_t>(code->size()*50),now};
        struct Commit final : PasswordPresentationCommit {
            std::unique_ptr<InputFieldPublication> value;
            explicit Commit(std::unique_ptr<InputFieldPublication> v):value(std::move(v)){}
            void publish() noexcept override { value->publish(); }
        };
        return std::make_unique<Commit>(input->prepareReplacements({},std::move(reveal)));
    }
    void targetSelected() {
        if (!active() || controls.messages().visible() || !session.state()->speed || !session.tasks()) return;
        const auto selected=session.tasks()->selected();
        if (!session.passwordBreaker(selected)) return;
        if (!target) target.emplace(session.openPasswordScreenTarget(self.lock(),source));
        session.targetPasswordBreaker(selected,*target);
    }
    void pointerFeedback(const std::shared_ptr<Button> &button) {
        button->on(PointerAction::Down,[weak=self](Button &b){if(const auto s=weak.lock();s && s->active())s->buttons.press(s->buttons.get(b.id()));});
        button->on(PointerAction::Move,[weak=self](Button &b){if(const auto s=weak.lock();s && s->active())s->buttons.hover(s->buttons.get(b.id()),s->now);});
    }
    void present() {
        const auto heading=lookup("panel.heading");
        reference=reference && heading.provider=="org.hackerelite.base" && heading.message.locale=="en";
        label("passwordscreen_maintitle", plotPersonal ? shared.content->catalogs().format(shared.locale,
              "org.hackerelite.base:public-service.plot-personal.title", {{"owner", company}}) : lanPassword ?
              shared.content->catalogs().lookup(shared.locale, *lanPassword == LanNodeKind::Terminal
                  ? "org.hackerelite.base:remote.lan-terminal.title" : *lanPassword == LanNodeKind::LogServer
                  ? "org.hackerelite.base:remote.lan-log-server.title" : "org.hackerelite.base:remote.lan-modem.title") : lanAuthentication ?
              shared.content->catalogs().lookup(shared.locale, "org.hackerelite.base:remote.lan-authentication.title") : lan ?
              shared.content->catalogs().lookup(shared.locale, "org.hackerelite.base:remote.lan-main-server.title") : bank?shared.content->catalogs().format(shared.locale,"org.hackerelite.base:public-service.bank.title",{{"company",company}}):
              shared.content->catalogs().lookup(shared.locale,siteRole
                  ? "org.hackerelite.base:public-service." + std::string(initializedComputerRoleName(*siteRole)) + ".title"
                  : "org.hackerelite.base:public-service.internic.title"),
              RemoteTextStyle::Title,{150,120,350,25});
        const auto subtitle = (lan || lanAuthentication || lanPassword) ? shared.content->catalogs().lookup(shared.locale,
            "org.hackerelite.base:remote.lan-main-server.password.subtitle") :
            siteRole == InitializedComputerRole::Protovision ? shared.content->catalogs().lookup(shared.locale,
                "org.hackerelite.base:public-service.protovision.password.subtitle") : lookup("subtitle");
        label("passwordscreen_subtitle", subtitle, RemoteTextStyle::Subtitle, {150,140,350,20});
        controls.add("passwordscreen_message",{168,185,220,110});
        if(reference) panel=std::make_unique<ImageTexture>(renderer,decodeTiff(shared.resources->read("graphics/passwordscreen.tif"),"passwordscreen.tif"));
        else label("passwordscreen_panel_heading",heading,RemoteTextStyle::Subtitle,{160,205,280,25});
        auto field=controls.add(fieldId,{206,251,145,14});field->tooltip=lookup("field.tooltip").message.text;
        buttons.validateTooltip(field->tooltip);buttons.makeEditable(fieldId);
        pointerFeedback(field);
        field->on(PointerAction::Up,[weak=self](Button &){if(const auto s=weak.lock())try{s->targetSelected();}catch(...){s->error="Password targeting failed";}});
        input=std::make_unique<LoginInput>(*SDL_GetRenderWindow(&renderer),renderer,shared.data,shared.assets->fonts,buttons,
            controls.messages(),shared.content->catalogs(),shared.assets->theme,shared.locale,reference,
            InputConfiguration{{{fieldId,InputFieldStyle::LoginCode}},{},InputReturnAction::Newline});
        if (known) {
            label("passwordscreen_codestitle",lookup("known.label"),RemoteTextStyle::ClippedText,{200,310,250,15});
            label("passwordscreen_codes",shared.content->catalogs().format(shared.locale,
                "org.hackerelite.base:remote.password.known.value",{{"code",*known}}),RemoteTextStyle::ClippedText,{200,330,250,15});
            auto button=buttons.get("passwordscreen_codes");button->tooltip=lookup("known.tooltip").message.text;buttons.validateTooltip(button->tooltip);
            pointerFeedback(button);
            button->on(PointerAction::Up,[weak=self](Button &){if(const auto s=weak.lock())try{s->prefill();}catch(...){s->error="Password prefill failed";}});
        }
    }
};
PasswordScreenPage::PasswordScreenPage(SDL_Renderer &r,const CatalogLoginData &s,ButtonManager &b,MessageBox &m,
    GameSession &game,const SessionState &snapshot,std::uint32_t now, Entry entry)
    : _state(std::make_shared<State>(r,s,b,m,game,snapshot,now,entry)) {
    _state->self=_state;
    if (_state->bank || _state->lan || _state->lanAuthentication || _state->lanPassword || _state->siteRole || _state->plotPersonal)
        _state->source=std::make_shared<State::Source>(_state);
    ButtonManager::Replacement replacement(b,std::span<const std::shared_ptr<Button>>{});
    _state->present();replacement.commit(ButtonManager::Replacement::Interaction::Retain);
}
PasswordScreenPage::~PasswordScreenPage(){_state->started=false;}
void PasswordScreenPage::start() noexcept {
    _state->access = _state->session.remoteAccessEpoch();
    _state->lanConnection = _state->session.lanConnectionEpoch();
    _state->started = true;
}
bool PasswordScreenPage::current() const noexcept {return _state->active();}
std::shared_ptr<HighSecurityPresentation> PasswordScreenPage::presentation() const {return _state->source;}
bool PasswordScreenPage::event(const SDL_Event &event,std::uint32_t now) {
    auto &s=*_state;s.now=now;return s.active() && s.session.state()->speed && s.input->event(event);
}
void PasswordScreenPage::update(std::uint32_t now) {
    auto &s=*_state;s.now=now;if(!s.active())return;
    try{s.input->updateCaptions(now);s.poll=true;}catch(...){s.failed=true;s.error="Password presentation failed";}
}
std::optional<std::string> PasswordScreenPage::takeAttempt() {
    auto &s=*_state;
    if(!s.active() || !s.poll || s.controls.messages().visible() || !s.session.state()->speed)return{};
    s.poll=false;const auto &value=s.buttons.get(fieldId)->caption;
    return value;
}
std::optional<std::string> PasswordScreenPage::takeError() {
    auto &s=*_state;if(s.error)s.controls.showError(s.shared.content->catalogs().lookup(s.shared.locale,"org.hackerelite.base:ui.action.failed.title"),
        s.shared.content->catalogs().lookup(s.shared.locale,"org.hackerelite.base:ui.action.failed.body"),s.now);
    return std::exchange(s.error,{});
}
bool PasswordScreenPage::animating() const {return _state->active() && _state->input->animating();}
const std::vector<std::shared_ptr<Button>> &PasswordScreenPage::registrations() const {return _state->controls.registrations();}
void PasswordScreenPage::draw() {
    auto &s=*_state;
    if (!s.registered() || (s.started && !s.valid() && !s.retainedOnLan())) return;
    const bool clipped=SDL_RenderClipEnabled(&s.renderer);SDL_Rect old{};
    if (!SDL_GetRenderClipRect(&s.renderer,&old)) throw std::runtime_error(SDL_GetError());
    struct Restore {SDL_Renderer &renderer;bool clipped;SDL_Rect old;~Restore(){SDL_SetRenderClipRect(&renderer,clipped?&old:nullptr);}} restore{s.renderer,clipped,old};
    s.painter.draw(s.text[0]);s.painter.draw(s.text[1]);
    if (!SDL_SetRenderClipRect(&s.renderer,nullptr)) throw std::runtime_error(SDL_GetError());
    if(s.panel) s.panel->draw(168,185,ImageDrawMode::Opaque);
    else {
        const auto color=s.shared.assets->theme.color("PasswordBoxBackground").rgb();
        const SDL_FRect panel{150,185,300,110};
        if(!SDL_SetRenderDrawColor(&s.renderer,color.r,color.g,color.b,255) || !SDL_RenderFillRect(&s.renderer,&panel))
            throw std::runtime_error(SDL_GetError());
    }
    s.input->draw(std::time(nullptr));
    for(std::size_t i=2;i<s.text.size();++i)s.painter.draw(s.text[i]);
}
} // namespace HackerElite
