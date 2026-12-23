// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/news_page.h"
#include "app/view_list.h"
#include "content/view_action.h"
#include "game/game_date_text.h"
#include <algorithm>
#include <charconv>
#include <utility>

namespace HackerElite {
namespace {
constexpr std::string_view target = "hacker-elite:news";
}

struct NewsPage::State {
    const CatalogLoginData &shared;
    GameSession &session;
    ButtonManager &buttons;
    MessageBox &messages;
    const std::uint64_t revision, access;
    const std::vector<std::string> route;
    RemotePrincipal principal;
    std::unique_ptr<ViewList> view;
    std::map<int, SessionNews> visible;
    std::optional<SessionNews> selected;
    std::string page;
    std::uint32_t now = 0;
    int observedCount = -1;
    bool refreshFailed = false, started = false, returning = false;
    std::optional<std::string> error;

    State(const CatalogLoginData &s, ButtonManager &b, MessageBox &m, GameSession &game)
        : shared(s), session(game), buttons(b), messages(m), revision(game.revision()), access(game.remoteAccessEpoch()),
          route(game.state() ? game.state()->route : std::vector<std::string>{}) {
        const auto *active = game.remotePrincipal();
        const auto *state = game.state();
        if (!active || !state || !state->bootComplete || !state->connected || route.size() < 2 ||
            !state->isInternalServices(route.back()) || !game.usesGameplay(*s.content) ||
            !game.permitsRemote(RemoteOperation::ReadNews))
            throw std::logic_error("News requires current Internal Services access");
        principal = *active;
    }
    bool current() const {
        const auto *state = session.state();
        const auto *active = session.remotePrincipal();
        return started && state && state->bootComplete && state->connected && state->route == route &&
            revision == session.revision() && access == session.remoteAccessEpoch() &&
            active && *active == principal && std::ranges::all_of(view->registrations(), [&](const auto &button) {
                return buttons.contains(button);
            });
    }
    int count() const {
        const auto &news = session.state()->news;
        return news ? static_cast<int>(news->size()) : -1;
    }
    CatalogSelection caption(const SessionNewsText &value) const {
        if (const auto *recipe = std::get_if<SessionText>(&value))
            return formatSessionTextSelection(*shared.content, shared.locale, *recipe);
        return {{std::get<std::string>(value), shared.locale, false}, {}, {}};
    }
    std::optional<CatalogSelection> cell(const SessionNews &story, std::string_view field) const {
        if (field == "date")
            return formatGameDate(shared.content->catalogs(), shared.locale, GameDate(story.date)).shortText;
        if (field == "headline") return caption(story.headline);
        if (field == "details") {
            if (!story.details) return {};
            return caption(*story.details);
        }
        throw std::runtime_error("Unknown report field");
    }
    void compose(std::string next, std::optional<SessionNews> choice = {}) {
        if (next.empty() || next.size() > 256) throw std::runtime_error("Invalid News view state");
        std::map<int, SessionNews> displayed;
        const auto &selection = choice ? choice : selected;
        const auto &news = session.state()->news;
        const ViewList::Model model{
            count(), bool(selection), bool(choice),
            [&](int index) { return selection && *selection == news->at(index - 1); },
            [&](int index, std::string_view field) {
                if (index == 0) {
                    if (!selection) throw std::runtime_error("No selected report");
                    return cell(*selection, field);
                }
                auto [it, inserted] = displayed.try_emplace(index, news->at(index - 1));
                return cell(it->second, field);
            }};
        view->compose(next, route.back(), model, now);
        page = std::move(next);
        if (choice) selected = std::move(choice);
        visible = std::move(displayed);
        observedCount = model.count;
        refreshFailed = false;
    }
    bool dispatch(const std::string &action, int value) {
        if (!current() || messages.visible()) return false;
        try {
            const std::array<ScriptValue, 5> args{page, action, bool(session.state()->speed),
                                                  std::int64_t(value), std::int64_t(count())};
            auto [next, command] = handleView(*shared.content, target, args);
            if (command) {
                if (command->name == "close" && command->argument.empty()) {
                    returning = true;
                } else if (command->name == "select") {
                    const auto &id = command->argument;
                    int index = 0;
                    const auto end = id.data() + id.size();
                    const auto result = std::from_chars(id.data(), end, index);
                    if (result.ec != std::errc{} || result.ptr != end || !visible.contains(index))
                        throw std::runtime_error("Report is not visible");
                    compose(page, visible.at(index));
                } else {
                    throw std::runtime_error("Unknown News command");
                }
            } else if (next.empty()) {
                return false;
            } else if (next != page || action == "refresh") {
                compose(std::move(next));
            }
        } catch (const std::exception &why) {
            error = why.what();
            if (action == "refresh") {
                observedCount = count();
                refreshFailed = true;
            }
        }
        return true;
    }
    void update(std::uint32_t time) {
        now = time;
        if (!current()) return;
        try { view->update(now); }
        catch (const std::exception &why) { error = why.what(); }
        if (messages.visible()) return;
        const auto &news = session.state()->news;
        if (count() != observedCount || (!refreshFailed && std::ranges::any_of(visible, [&](const auto &entry) {
                return news->at(entry.first - 1) != entry.second;
            })))
            dispatch("refresh", 0);
    }
};

NewsPage::NewsPage(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons,
                   MessageBox &messages, GameSession &session)
    : _state(std::make_shared<State>(shared, buttons, messages, session)) {
    ButtonManager::Replacement replacement(buttons, {});
    _state->view = std::make_unique<ViewList>(renderer, shared, buttons, messages, std::string(target),
        [weak = std::weak_ptr(_state)](const std::string &event, int value) {
            if (auto owner = weak.lock()) owner->dispatch(event, value);
        });
    _state->compose(shared.content->invokeView(target, "open", {}, {}));
    _state->view->draw();
    replacement.commit(ButtonManager::Replacement::Interaction::Retain);
}
void NewsPage::start() noexcept { _state->started = true; }
bool NewsPage::event(const SDL_Event &event, std::uint32_t now) {
    _state->now = now;
    if (!_state->current() || _state->messages.visible()) return false;
    if (event.type == SDL_EVENT_KEY_DOWN) {
        if (event.key.key == SDLK_ESCAPE) return _state->dispatch("escape", 0);
        if (event.key.key == SDLK_RETURN || event.key.key == SDLK_KP_ENTER) return _state->dispatch("return", 0);
    }
    _state->view->event(event);
    return false;
}
void NewsPage::update(std::uint32_t now) { _state->update(now); }
bool NewsPage::animating() const { return _state->current() && _state->view->animating(); }
void NewsPage::draw() { if (_state->current()) _state->view->draw(); }
bool NewsPage::takeMenuRequest() { return std::exchange(_state->returning, false) && _state->current(); }
std::optional<std::string> NewsPage::takeError() { return std::exchange(_state->error, {}); }
std::vector<std::shared_ptr<Button>> NewsPage::registrations() const { return _state->view->registrations(); }
} // namespace HackerElite
