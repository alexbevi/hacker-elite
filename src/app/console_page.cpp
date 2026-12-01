// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/console_page.h"
#include "ui/access_log_rows.h"
#include "ui/login_input.h"
#include "ui/public_server_controls.h"
#include "ui/remote_text.h"
#include <algorithm>
#include <array>
#include <deque>
#include <utility>

namespace HackerElite {
namespace {
constexpr std::size_t rowCount = 21;
constexpr std::string_view prefix = "org.hackerelite.base:remote.console.";
enum class Kind { Text, Echo, Help, Directory, ChangeDirectory, Delete, EraseUser, EraseLogs, EraseSystem,
                  Shutdown, Exit, Disconnect, Run, Execute };
struct Command {
    Kind kind;
    std::string value{};
    std::uint32_t delay = 0;
};
std::string lower(std::string value) {
    for (auto &c : value) if (c >= 'A' && c <= 'Z') c += 'a' - 'A';
    return value;
}
Command parse(std::string input) {
    auto value = lower(std::move(input));
    for (const auto &[word, kind] : std::array<std::pair<std::string_view,Kind>,8>{{
             {"help",Kind::Help}, {"dir",Kind::Directory}, {"cd ",Kind::ChangeDirectory},
             {"delete",Kind::Delete}, {"run ",Kind::Run}, {"exit",Kind::Exit},
             {"shutdown",Kind::Shutdown}, {"disconnect",Kind::Disconnect}}}) {
        if (value.find(word) == value.npos) continue;
        return {kind, kind == Kind::ChangeDirectory ? value.substr(3) : kind == Kind::Run ? value.substr(4) : std::string{}};
    }
    return {Kind::Text,{}};
}
void check(bool value) { if (!value) throw std::runtime_error(SDL_GetError()); }
} // namespace
struct ConsolePage::State {
    SDL_Renderer *renderer;
    const CatalogLoginData *shared;
    GameSession *session;
    ButtonManager *buttons;
    MessageBox *messages;
    PublicServerControls controls;
    RemoteTextPainter painter;
    ButtonBackgrounds backgrounds;
    std::weak_ptr<State> self;
    std::unique_ptr<LoginInput> input;
    std::array<std::shared_ptr<Button>,rowCount> rows;
    std::array<std::string,rowCount> output{};
    std::shared_ptr<Button> title, border, field, post;
    std::deque<Command> queue;
    CaptionReveal reveal;
    ConsoleDirectory directory = ConsoleDirectory::Root;
    bool systemFilesDeleted = false, started = false, failed = false;
    std::optional<std::uint32_t> deadline;
    std::optional<ConsoleNavigation> request;
    std::optional<SessionConsoleChange> disconnection;
    std::optional<std::string> error;
    std::vector<std::string> route;
    AgentRegistration registration;
    std::optional<RemotePrincipal> principal;
    std::uint64_t revision, access;
    std::optional<std::uint64_t> lanConnection;
    std::optional<std::uint32_t> lanOwner;
    std::uint32_t now;

    State(SDL_Renderer &r, const CatalogLoginData &s, ButtonManager &b, MessageBox &m, GameSession &game,
          std::uint32_t time, const RetainedLanMenuChoice *choice)
        : renderer(&r), shared(&s), session(&game), buttons(&b), messages(&m),
          controls(s.data,s.content->catalogs(),s.assets->fonts,s.locale,s.localized,{&b,&m}),
          painter(r,s.assets->fonts,s.assets->theme), backgrounds(r,s.assets->theme), reveal(s.data),
          revision(game.revision()), access(game.remoteAccessEpoch()), now(time) {
        const bool permitted = choice ? game.permitsRetainedLanEntry(*choice, RemoteOperation::OpenConsole) :
            game.permitsRemote(RemoteOperation::OpenConsole);
        const auto *identity = game.remotePrincipal();
        if (!game.usesGameplay(*s.content) || !permitted || (!identity && !choice))
            throw std::logic_error("Console requires its current remote authority");
        if (identity) principal = *identity;
        route = game.state()->route;
        registration = game.state()->profile.registration;
        if (const auto *owner = game.lanMainServerPage()) {
            lanOwner = owner->id;
            lanConnection = game.lanConnectionEpoch();
        }
    }
    CatalogSelection catalog(std::string_view key, const MessageArguments &args = {}) const {
        const auto id = std::string(prefix)+std::string(key);
        return args.empty() ? shared->content->catalogs().lookup(shared->locale,id)
                            : shared->content->catalogs().format(shared->locale,id,args);
    }
    std::string text(std::string_view key, const MessageArguments &args = {}) const { return catalog(key,args).message.text; }
    RemoteText line(std::string value, SDL_Rect bounds, RemoteTextStyle style = RemoteTextStyle::ConsoleText) const {
        auto selected = catalog("blank"); selected.message.text = std::move(value);
        return prepareRemoteText(shared->data,shared->assets->fonts,selected,style,bounds,!shared->localized && shared->locale=="en");
    }
    std::string prompt() const { return std::string(consoleDirectoryName(directory))+":>"; }
    bool attached() const {
        const auto *state = session->state();
        return state && state->bootComplete && state->connected && state->route == route &&
            state->profile.registration == registration && session->revision() == revision &&
            std::ranges::all_of(controls.registrations(), [&](const auto &button) { return buttons->contains(button); });
    }
    bool current() const {
        const auto *identity = session->remotePrincipal();
        return identity && principal == *identity && session->remoteAccessEpoch() == access && attached();
    }
    bool retainedOnLan() const {
        return lanOwner && lanConnection && session->lanConnectionEpoch() == lanConnection &&
            session->retainsLanPage(*lanOwner) && !session->remoteIdentity() && attached();
    }
    bool interactive() const {
        return started && !failed && !request && !disconnection && !messages->visible() &&
            (current() || retainedOnLan());
    }
    SessionConsoleChange prepare(ConsoleRequest command) {
        return session->prepareConsole(std::move(command), {}, current() ? std::nullopt : lanOwner);
    }
    void failure(const std::exception &why) {
        if (!failed) error = why.what();
        failed = true; queue.clear(); reveal.cancel(); deadline.reset();
    }
    Command message(std::string_view key, std::uint32_t delay = 0, const MessageArguments &args = {}) const {
        return {Kind::Text,text(key,args),delay};
    }
    void preflight(const std::vector<Command> &commands) {
        struct Restore {
            SDL_Renderer *renderer; bool clipped; SDL_Rect clip; Uint8 r,g,b,a; SDL_BlendMode blend;
            ~Restore() { SDL_SetRenderClipRect(renderer,clipped?&clip:nullptr); SDL_SetRenderDrawColor(renderer,r,g,b,a);
                         SDL_SetRenderDrawBlendMode(renderer,blend); }
        } restore{renderer,SDL_RenderClipEnabled(renderer),{},{},{},{},{},{}};
        check(SDL_GetRenderClipRect(renderer,&restore.clip));
        check(SDL_GetRenderDrawColor(renderer,&restore.r,&restore.g,&restore.b,&restore.a));
        check(SDL_GetRenderDrawBlendMode(renderer,&restore.blend));
        for (const auto &command : commands)
            if (command.kind == Kind::Text) painter.draw(line(command.value,{22,350,390,15}));
    }
    void prepend(std::vector<Command> commands, SessionConsoleChange *change = nullptr) {
        preflight(commands);
        auto next = queue;
        next.insert(next.begin(),std::make_move_iterator(commands.begin()),std::make_move_iterator(commands.end()));
        if (change) session->commitConsole(*change);
        queue.swap(next);
    }
    void postCommand() {
        if (!interactive()) return;
        try {
            const auto caption = field->caption;
            const auto marker = caption.find('>');
            const auto value = marker == caption.npos ? caption : caption.substr(marker+1);
            auto command = marker == caption.npos ? Command{Kind::Text,{}} : parse(value);
            if (command.kind == Kind::Text) command.value = text("unknown-command");
            auto next = queue;
            next.push_back({marker == caption.npos ? Kind::Text : Kind::Echo,value});
            next.push_back(std::move(command)); next.push_back(message("blank"));
            if (!input->replace("console_typehere",prompt())) throw std::runtime_error("Console prompt publication failed");
            queue.swap(next);
        } catch (const std::exception &why) { failure(why); }
    }
    void changeDirectory(const std::string &name) {
        auto next = directory;
        bool found = false;
        for (unsigned i=0; i<6; ++i) if (name == consoleDirectoryName(static_cast<ConsoleDirectory>(i))) {
            next = static_cast<ConsoleDirectory>(i); found = true;
        }
        if (name=="." || name=="..") { next=ConsoleDirectory::Root; found=true; }
        auto pending = queue;
        if (!found) pending.push_back(message("unknown-directory"));
        if (!input->replace("console_typehere",std::string(consoleDirectoryName(next))+":>"))
            throw std::runtime_error("Console directory prompt failed");
        directory=next; queue.swap(pending);
    }
    const FileBank &files() const {
        const auto *host=session->state()->findHost(session->state()->computerAddressAt(route.back()));
        if (!host || !host->files) throw std::logic_error("Console file bank is unavailable");
        return *host->files;
    }
    const AccessLogBank &logs() const {
        const auto *computer=session->state()->computerAt(route.back());
        if (!computer || !computer->logs) throw std::logic_error("Console log bank is unavailable");
        return *computer->logs;
    }
    void listDirectory() {
        std::vector<Command> next;
        if (directory == ConsoleDirectory::Root) {
            for (const auto dir : {"sys","rec","log","usr","pub"}) next.push_back(message(std::string("directory.")+dir));
        } else if (directory == ConsoleDirectory::System) {
            if (systemFilesDeleted) next.push_back(message("empty"));
            else for (const auto key : {"listing.sys","file.kernel","file.os","file.boot"}) next.push_back(message(key));
        } else if (directory == ConsoleDirectory::User) {
            const auto &entries=files().entries();
            if (entries.empty()) next.push_back(message("empty"));
            else {
                next.push_back(message("listing.usr"));
                for (auto i=entries.size(); i>0; --i) if (const auto &f=entries[i-1])
                    next.push_back(message("file",0,{{"name",f->data.title},{"size",std::int64_t(f->data.size)}}));
            }
        } else if (directory == ConsoleDirectory::Logs) {
            const auto &entries=logs().entries();
            if (std::ranges::none_of(entries,[](const auto &p){return p.visible.has_value();})) next.push_back(message("empty"));
            else {
                next.push_back(message("listing.log"));
                for (auto i=entries.size(); i>0; --i) if (const auto &log=entries[i-1].visible)
                    next.push_back({Kind::Text,accessLogDescription(shared->content->catalogs(),shared->locale,*log).message.text});
            }
        } else {
            next.push_back(message(directory==ConsoleDirectory::Public ? "listing.pub" : "listing.rec"));
            next.push_back(message("inaccessible"));
        }
        prepend(std::move(next));
    }
    void deleteAll() {
        auto change=prepare({ConsoleAction::Delete,directory,systemFilesDeleted});
        std::vector<Command> next;
        const auto outcome=change.outcome();
        if (outcome==ConsoleOutcome::Proxy) next.push_back(message("proxy"));
        else if (directory==ConsoleDirectory::System && (outcome==ConsoleOutcome::Ready || outcome==ConsoleOutcome::ReadyFormat)) {
            next={message("delete.boot"),message("delete.kernel",5000),message("delete.os",5000),{Kind::EraseSystem,{},5000}};
            if (outcome==ConsoleOutcome::ReadyFormat) next.push_back({Kind::EraseUser});
        } else if (directory==ConsoleDirectory::Root) {
            next.push_back(message("invalid-directory"));
        } else {
            auto dir=std::string(consoleDirectoryName(directory)); for (auto &c:dir) if (c>='a'&&c<='z') c+='A'-'a';
            next.push_back(message("delete.directory",0,{{"directory",dir}}));
            if (outcome==ConsoleOutcome::Firewall) next.push_back(message("firewall"));
            else if (outcome==ConsoleOutcome::Inaccessible) next.push_back(message("inaccessible"));
            else if (directory==ConsoleDirectory::User) {
                const auto &entries=files().entries();
                const auto count=std::ranges::count_if(entries,[](const auto &f){return f.has_value();});
                for (auto i=count; i>0; --i) if (const auto &f=entries[std::size_t(i-1)])
                    next.push_back(message("delete.file",std::uint32_t(f->data.size)*150,{{"name",f->data.title}}));
                next.push_back(message("deleted",100)); next.push_back({Kind::EraseUser});
            } else if (directory==ConsoleDirectory::Logs) {
                const auto &entries=logs().entries();
                for (auto i=entries.size(); i>0; --i) if (const auto &log=entries[i-1].visible)
                    next.push_back(message("delete.log",300,{{"description",accessLogDescription(shared->content->catalogs(),shared->locale,*log).message.text}}));
                next.push_back(message("deleted",100)); next.push_back({Kind::EraseLogs});
            } else next.push_back(message("inaccessible"));
        }
        prepend(std::move(next),&change);
    }
    void shutdown() {
        auto change=prepare({ConsoleAction::Shutdown,directory,systemFilesDeleted});
        if (change.outcome()==ConsoleOutcome::Proxy) {
            controls.showError(catalog("error.title"),catalog("proxy"),now);
            session->commitConsole(change); return;
        }
        std::vector<Command> next{message("shutdown.start",500),message("shutdown.complete",500),
                                  message("shutdown.reboot",2000),message("shutdown.kernel",4000)};
        if (change.outcome()==ConsoleOutcome::KernelMissing) {
            next.push_back(message("shutdown.failed",5000)); next.push_back(message("shutdown.disconnect",2000));
            next.push_back({Kind::Disconnect,{},3000});
        } else {
            next.push_back(message("shutdown.os",2000)); next.push_back(message("shutdown.user",2000));
            next.push_back(message("shutdown.console",2000)); next.push_back(message("shutdown.done",2000));
        }
        prepend(std::move(next),&change);
    }
    void run(const std::string &name) {
        if (directory != ConsoleDirectory::User) {
            prepend({message("invalid-directory")});
            return;
        }
        const auto *file = findConsoleFile(files(), name);
        if (!file || file->data.type != 2) {
            prepend({message(file ? "run.not-executable" : "run.missing")});
            return;
        }
        prepend({message("run.start", 0, {{"name", file->data.title}}), message("run.started"),
                 {Kind::Execute, name, 1000}});
    }
    void execute(Command command) {
        switch (command.kind) {
        case Kind::Echo: command.value=prompt()+command.value; [[fallthrough]];
        case Kind::Text: {
            preflight({command});
            reveal.start(command.value,now,200);
            for (std::size_t i=1; i<rowCount; ++i) output[i-1]=output[i];
            for (std::size_t i=0; i+1<rowCount; ++i) rows[i]->caption=output[i];
            break;
        }
        case Kind::Help: {
            std::vector<Command> next;
            for (const auto key : {"help.kernel","help.available","help.help","help.dir","help.cd","help.run",
                                   "help.delete","help.shutdown","help.disconnect","help.exit"}) next.push_back(message(key));
            prepend(std::move(next)); break;
        }
        case Kind::Directory: listDirectory(); break;
        case Kind::ChangeDirectory: changeDirectory(command.value); break;
        case Kind::Delete: deleteAll(); break;
        case Kind::EraseUser: case Kind::EraseLogs: {
            auto change=prepare({ConsoleAction::Erase,command.kind==Kind::EraseUser ? ConsoleDirectory::User : ConsoleDirectory::Logs});
            prepend(change.outcome()==ConsoleOutcome::Declined ? std::vector{message("declined")} : std::vector<Command>{},&change);
            break;
        }
        case Kind::EraseSystem: systemFilesDeleted=true; break;
        case Kind::Shutdown: shutdown(); break;
        case Kind::Exit: request=ConsoleNavigation::Menu; break;
        case Kind::Disconnect: request=ConsoleNavigation::Disconnect; break;
        case Kind::Run: run(command.value); break;
        case Kind::Execute: {
            auto change = prepare({.action = ConsoleAction::Run, .directory = directory, .program = command.value});
            if (change.outcome() == ConsoleOutcome::Applied) session->commitConsole(change);
            else if (change.outcome() == ConsoleOutcome::Disconnected) disconnection.emplace(std::move(change));
            else if (change.outcome() == ConsoleOutcome::TracerInstalled)
                prepend({message("tracer.concealing", 1000), message("tracer.installed"),
                         message("tracer.hidden"), message("tracer.listening")}, &change);
            else if (change.outcome() == ConsoleOutcome::FaithSucceeded)
                prepend({message("faith.success"), message("faith.cleared")}, &change);
            else if (change.outcome() == ConsoleOutcome::FaithFailed)
                prepend({message("faith.failure"), message("faith.active")}, &change);
            break;
        }
        }
    }
    void action(const std::shared_ptr<Button> &control, Button::Callback callback) {
        control->on(PointerAction::Up,std::move(callback));
        control->on(PointerAction::Down,[weak=self](Button &b){if(auto s=weak.lock();s&&s->interactive())s->buttons->press(s->buttons->get(b.id()));});
        control->on(PointerAction::Move,[weak=self](Button &b){if(auto s=weak.lock();s&&s->interactive())s->buttons->hover(s->buttons->get(b.id()),s->now);});
    }
    void render() {
        check(SDL_SetRenderClipRect(renderer,nullptr)); backgrounds.panel(title->bounds);
        painter.draw(line(title->caption,title->bounds,RemoteTextStyle::Button));
        const auto color=shared->assets->theme.color("TextBorder").rgb();
        check(SDL_SetRenderClipRect(renderer,nullptr)); check(SDL_SetRenderDrawColor(renderer,color.r,color.g,color.b,255));
        const SDL_FRect box{20,45,405,325}; check(SDL_RenderRect(renderer,&box));
        for (std::size_t i=0; i<rowCount; ++i) painter.draw(line(output[i],rows[i]->bounds));
        check(SDL_SetRenderClipRect(renderer,nullptr)); backgrounds.button(post->bounds,buttons->state(post));
        painter.draw(line(post->caption,post->bounds,RemoteTextStyle::Button));
        check(SDL_SetRenderClipRect(renderer,nullptr)); input->draw(now/1000);
    }
};
ConsolePage::ConsolePage(SDL_Renderer &renderer,const CatalogLoginData &shared,ButtonManager &buttons,
                         MessageBox &messages,GameSession &session,std::uint32_t now,const RetainedLanMenuChoice *choice)
    : _state(std::make_shared<State>(renderer,shared,buttons,messages,session,now,choice)) {
    auto &s=*_state; s.self=_state;
    ButtonManager::Replacement replacement(buttons,std::span<const std::shared_ptr<Button>>{});
    s.title=s.controls.add("console_title",{20,30,405,15}); s.title->caption=s.text("title");
    s.border=s.controls.add("console_border",{20,45,405,325});
    for (std::size_t i=0; i<rowCount; ++i) s.rows[i]=s.controls.add("console_text "+std::to_string(i),{22,50+15*int(i),390,15});
    s.field=s.controls.add("console_typehere",{20,371,355,15}); s.field->caption=s.prompt();
    buttons.makeEditable("console_typehere");
    s.action(s.field,[weak=s.self](Button &){if(auto s=weak.lock();s&&s->interactive())s->buttons->highlight(s->field);});
    s.post=s.controls.add("console_post",{375,371,50,15}); s.post->caption=s.text("post");
    s.post->tooltip=s.text("post.tooltip"); buttons.validateTooltip(s.post->tooltip);
    s.action(s.post,[weak=s.self](Button &){if(auto s=weak.lock())s->postCommand();});
    s.input=std::make_unique<LoginInput>(*SDL_GetRenderWindow(&renderer),renderer,shared.data,shared.assets->fonts,
        buttons,messages,shared.content->catalogs(),shared.assets->theme,shared.locale,!shared.localized&&shared.locale=="en",
        InputConfiguration{{{"console_typehere",InputFieldStyle::Text}},"console_post"});
    s.queue.push_back(s.message("started"));
    s.queue.push_back(s.message("user", 0, {{"name", s.principal ? s.principal->name : s.text("guest-name")}}));
    replacement.commit(ButtonManager::Replacement::Interaction::Retain);
}
ConsolePage::~ConsolePage() = default;
void ConsolePage::start() noexcept { _state->started=true; }
bool ConsolePage::event(const SDL_Event &event,std::uint32_t now) {
    auto &s=*_state; s.now=now;
    return s.interactive() && s.input->event(event);
}
void ConsolePage::update(std::uint32_t now) {
    auto &s=*_state; s.now=now;
    if (!s.interactive()) {
        if (s.started && !s.current() && !s.retainedOnLan()) { s.queue.clear(); s.reveal.cancel(); s.deadline.reset(); }
        return;
    }
    try {
        if (s.reveal.active()) {
            s.reveal.update(now); s.output.back()=s.reveal.text(); s.rows.back()->caption=s.output.back(); return;
        }
        if (s.deadline) {
            const auto elapsed=now-*s.deadline;
            if (!elapsed || elapsed>=0x80000000U) return;
            s.deadline.reset();
        }
        if (s.queue.empty()) return;
        auto command=std::move(s.queue.front()); s.queue.pop_front();
        if (command.delay) {
            s.deadline=now+command.delay; command.delay=0; s.queue.push_front(std::move(command)); return;
        }
        s.execute(std::move(command));
    } catch (const std::exception &why) { s.failure(why); }
}
void ConsolePage::draw() {
    auto &s = *_state;
    if (s.current() || s.retainedOnLan()) s.render();
}
bool ConsolePage::animating() const { const auto &s=*_state; return s.interactive() && (!s.queue.empty() || s.reveal.active() || s.deadline || s.input->animating()); }
std::optional<ConsoleNavigation> ConsolePage::takeRequest() { return std::exchange(_state->request,{}); }
std::optional<SessionConsoleChange> ConsolePage::takeDisconnection() {
    auto change = std::move(_state->disconnection);
    _state->disconnection.reset();
    return change;
}
std::optional<std::string> ConsolePage::takeError() { return std::exchange(_state->error,{}); }
std::vector<std::shared_ptr<Button>> ConsolePage::registrations() const { return _state->controls.registrations(); }
} // namespace HackerElite
