// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/file_server_page.h"
#include "app/remote_computer.h"
#include "app/view_list.h"
#include "content/view_action.h"
#include "ui/file_server_rows.h"
#include <algorithm>
#include <array>
#include <utility>

namespace HackerElite {
namespace {
struct Display {
    const ContentSet &content;
    std::string state;
    FileBank bank;
    std::vector<FileServerRow> rows;
    std::unique_ptr<ViewList> view;

    Display(const ContentSet &source, const FileBank &data)
        : content(source), state(content.invokeView(FileServerPage::target, "open", {}, {})),
          bank(data), rows(fileServerRows(bank)) {
        if (state.empty() || state.size() > 256) throw std::runtime_error("Invalid File Server state");
    }
    const FileInstance &file(int index) const {
        const auto *entry = bank.atMemory(rows.at(index - 1).memoryStart);
        if (!entry) throw std::runtime_error("Expected an occupied file row");
        return *entry;
    }
    std::int64_t number(int index, std::string_view field) const {
        if (field == "size") return rows.at(index - 1).size;
        const auto &data = file(index).data;
        if (field == "encrypted") return data.encrypted;
        if (field == "compressed") return data.compressed;
        throw std::runtime_error("Unknown file field");
    }
};
} // namespace
struct FileServerPage::State {
    SDL_Renderer *renderer;
    const CatalogLoginData *shared;
    GameSession *session;
    ButtonManager *buttons;
    MessageBox *messages;
    std::shared_ptr<Display> display;
    std::vector<std::string> route;
    std::optional<RemotePrincipal> principal;
    AgentRegistration registration;
    std::uint64_t revision, access;
    std::optional<std::uint64_t> lanConnection;
    std::optional<std::uint32_t> lanOwner;
    std::uint32_t now;
    std::optional<std::string> error;
    bool started = false, failed = false, returning = false;
    RemoteComputerKind kind;
    std::string company;
    State(SDL_Renderer &r, const CatalogLoginData &s, ButtonManager &b, MessageBox &m, GameSession &game,
          std::uint32_t time, const SessionAuthentication *pending, const RetainedLanMenuChoice *choice)
        : renderer(&r), shared(&s), session(&game), buttons(&b), messages(&m),
          revision(game.revision()), access(game.remoteAccessEpoch()), lanConnection(game.lanConnectionEpoch()),
          now(time), kind(RemoteComputerKind::TestMachine) {
        const auto *state = game.state();
        const bool permitted = choice ? !pending && game.permitsRetainedLanEntry(*choice, RemoteOperation::ListFiles) :
            pending ? game.permitsRemote(*pending, RemoteOperation::ListFiles) : game.permitsRemote(RemoteOperation::ListFiles);
        if (!state || !state->bootComplete || !game.usesGameplay(*s.content) || !state->connected ||
            state->route.size() < 2 || !permitted)
            throw std::logic_error("File server requires current remote access");
        const auto selected = connectedRemoteComputerKind(game, *state);
        if (!selected || (*selected != RemoteComputerKind::TestMachine && *selected != RemoteComputerKind::CompanyInternal &&
            *selected != RemoteComputerKind::FileServer && *selected != RemoteComputerKind::PlotPersonal && *selected != RemoteComputerKind::Mainframe &&
            *selected != RemoteComputerKind::LanMainServer &&
            (*selected != RemoteComputerKind::Uplink || pending || choice)))
            throw std::logic_error("Remote computer has no supported file-server screen");
        kind = *selected;
        if (const auto *owner = game.lanMainServerPage(); kind == RemoteComputerKind::LanMainServer && owner)
            lanOwner = owner->id;
        if (kind == RemoteComputerKind::CompanyInternal || kind == RemoteComputerKind::FileServer ||
            kind == RemoteComputerKind::Mainframe || kind == RemoteComputerKind::PlotPersonal)
            company = state->findComputer(state->route.back())->company;
        const auto *active = pending ? &pending->principal() : game.remotePrincipal();
        if (active) principal = *active;
        else if (!choice) throw std::logic_error("File-server access was cancelled");
        if (pending) ++access;
        route = state->route;
        registration = state->profile.registration;
    }
    const FileBank &bank() const {
        const auto *host = session->state()->findHost(session->state()->computerAddressAt(route.back()));
        if (!host || !host->files) throw std::logic_error("Remote file bank is unavailable");
        return *host->files;
    }
    bool attached() const {
        const auto *state = session->state();
        return state && state->bootComplete && state->connected && state->route == route &&
               session->revision() == revision && state->profile.registration == registration &&
               std::ranges::all_of(display->view->registrations(), [&](const auto &b) { return buttons->contains(b); });
    }
    bool current() const {
        const auto *active = session->remotePrincipal();
        return active && principal == *active && session->remoteAccessEpoch() == access && attached();
    }
    bool retainedOnLan() const {
        return lanOwner && lanConnection && session->lanConnectionEpoch() == lanConnection &&
               session->retainsLanPage(*lanOwner) && !session->remoteIdentity() && attached();
    }
    void failure(const std::exception &why) {
        if (!failed) error = why.what();
        failed = true;
    }

    void present(const ContentSet &content, const FileBank &data, int offset,
                 const std::function<void()> &publish = {}, bool reload = false) {
        std::span<const std::shared_ptr<Button>> previous;
        if (display) previous = display->view->registrations();
        ButtonManager::Replacement replacement(*buttons, previous);
        auto next = std::make_shared<Display>(content, data);
        next->view = std::make_unique<ViewList>(*renderer, ViewSource(*shared, content), *buttons, *messages,
            std::string(target), [this, weak = std::weak_ptr(next)](const std::string &action, int index) {
                if (auto live = weak.lock(); live && live == display) activate(action, index);
            });
        ViewList::Model model{
            int(next->rows.size()), false, false,
            [&](int index) { return next->rows.at(index - 1).file.has_value(); },
            [&](int index, std::string_view field) -> CatalogSelection {
                if (field != "name") throw std::runtime_error("Unknown file label");
                return {{next->file(index).data.title, shared->locale, false}, {}, "hacker-elite"};
            },
            [&](int index, std::string_view field) { return next->number(index, field); },
            {remoteSiteName(kind), company, std::int64_t(offset)}};
        model.layout = ViewList::Layout::Sparse;
        model.bindings.push_back(next->view->feedbackBinding());
        next->view->compose(next->state, route.back(), model, now);
        if (reload && (next->view->offset() != offset || next->view->capacity() != display->view->capacity()))
            throw std::runtime_error("File Server reload changed the visible window");
        if (publish) publish();
        display = std::move(next);
        replacement.commit(ButtonManager::Replacement::Interaction::Retain);
    }

    void refresh(const FileBank &data, const std::function<void()> &publish = {}) {
        present(display->content, data, display->view->offset(), publish);
    }

    void pick(int slot) {
        const auto &view = *display->view;
        if (slot < 1 || slot > view.capacity()) throw std::runtime_error("Invalid file slot");
        const bool changed = bank() != display->bank;
        const int index = view.offset() + slot - 1;
        std::optional<FileSelection> selection;
        if (!changed && index < int(display->rows.size())) {
            const auto &row = display->rows[index];
            const auto bounds = view.slotBounds(slot);
            selection = FileSelection{row.file, row.memoryStart, FileTargetPosition{bounds.x, bounds.y, bounds.h}, index};
        }
        auto pending = session->prepareRemoteFileTarget(selection, current() ? std::nullopt : lanOwner);
        const auto publish = [&] { session->commitFileTarget(pending); };
        if (pending.outcome() == FileTargetOutcome::FirewallDenied)
            display->view->showFeedback("denied", now);
        else if (changed) return refresh(bank(), publish);
        else if (const auto *after = pending.bankAfter()) return refresh(*after, publish);
        else display->view->draw();
        publish();
    }

    void activate(const std::string &action, int index) {
        if (!started || messages->visible() || (!current() && !retainedOnLan())) return;
        try {
            const bool canClose = kind != RemoteComputerKind::FileServer;
            const std::array<ScriptValue, 6> args{display->state, action, canClose, std::int64_t(index),
                                                  std::int64_t(display->rows.size()), current()};
            const auto [state, command] = handleView(display->content, target, args);
            if (!command) return;
            if (!command->argument.empty()) throw std::runtime_error("Unexpected File Server argument");
            if (command->name == "close" && canClose) returning = true;
            else if (failed) return;
            else if (command->name == "scroll" && current()) present(display->content, bank(), index);
            else if (command->name == "target") pick(index);
            else throw std::runtime_error("Invalid File Server action");
        } catch (const std::exception &why) { failure(why); }
    }
};

FileServerPage::FileServerPage(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons,
                               MessageBox &messages, GameSession &session, std::uint32_t now,
                               const SessionAuthentication *pending, const RetainedLanMenuChoice *choice,
                               const ContentSet *views)
    : _state(std::make_unique<State>(renderer, shared, buttons, messages, session, now, pending, choice)) {
    _state->present(views ? *views : *shared.content, _state->bank(), 0);
}
FileServerPage::~FileServerPage() = default;
void FileServerPage::start() noexcept { _state->started = true; }
void FileServerPage::reload(const ContentSet &content, std::uint32_t now) {
    auto &s = *_state;
    if (!s.started || s.failed || s.messages->visible() || (!s.current() && !s.retainedOnLan()) ||
        s.bank() != s.display->bank)
        throw std::logic_error("File Server is unavailable");
    s.now = now;
    s.present(content, s.display->bank, s.display->view->offset(), {}, true);
}
bool FileServerPage::event(const SDL_Event &event, std::uint32_t now) {
    auto &s = *_state;
    s.now = now;
    if (!s.started || !s.current() || s.messages->visible()) return false;
    if (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_ESCAPE &&
        event.key.windowID == SDL_GetWindowID(SDL_GetRenderWindow(s.renderer))) {
        s.activate("escape", 0);
        return true;
    }
    auto active = s.display;
    active->view->event(event);
    return false;
}
void FileServerPage::publishWorld(const SessionState &preview, const std::function<void()> &publish) {
    auto &s = *_state;
    if (s.retainedOnLan()) return publish();
    const auto *host = preview.connected && !preview.route.empty() ? preview.findHost(preview.computerAddressAt(preview.route.back())) : nullptr;
    if (!s.current() || s.failed || !host || !host->files)
        throw std::logic_error("World update has a stale file-server page");
    if (*host->files != s.display->bank) s.refresh(*host->files, publish);
    else publish();
}
void FileServerPage::publishFileBank(std::string_view address, const FileBank &preview,
                                     const std::function<void()> &publish) {
    auto &s = *_state;
    if (s.retainedOnLan()) return publish();
    if (!s.current() || s.failed) throw std::logic_error("File update has a stale file-server page");
    const auto &state = *s.session->state();
    if (address == state.computerAddressAt(state.route.back()) && preview != s.display->bank)
        s.refresh(preview, publish);
    else publish();
}
void FileServerPage::update(std::uint32_t now) {
    auto &s = *_state;
    s.now = now;
    if (!s.started || s.failed || !s.current()) return;
    try {
        if (s.bank() != s.display->bank) s.refresh(s.bank());
        s.display->view->update(now);
    } catch (const std::exception &why) {
        s.failure(why);
    }
}
void FileServerPage::draw() {
    auto &s = *_state;
    if (!s.started || s.current() || s.retainedOnLan())
        s.display->view->draw();
}
bool FileServerPage::takeMenuRequest() {
    auto &s = *_state;
    return std::exchange(s.returning, false) && (s.current() || s.retainedOnLan());
}
std::optional<std::string> FileServerPage::takeError() { return std::exchange(_state->error, {}); }
std::vector<std::shared_ptr<Button>> FileServerPage::registrations() const {
    return _state->display->view->registrations();
}
} // namespace HackerElite
