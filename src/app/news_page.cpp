// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/news_page.h"
#include "game/game_date_text.h"
#include "ui/public_server_controls.h"
#include "ui/scroll_text.h"
#include <algorithm>
#include <array>
#include <utility>

namespace HackerElite {
namespace {
using Style = RemoteTextStyle;
constexpr std::size_t pageSize = 6;
constexpr SDL_Rect titleBounds{24, 53, 611, 32};
constexpr SDL_Rect storyTitleBounds{247, 93, 388, 43};
constexpr SDL_Rect articleBounds{247, 144, 388, 369};

SDL_Rect rowBounds(std::size_t index) { return {24, 93 + 66 * static_cast<int>(index), 211, 58}; }
} // namespace

struct NewsPage::State {
    struct Report {
        SessionNews story;
        RemoteText headline, date;
    };
    struct Action {
        std::shared_ptr<Button> button;
        RemoteText text;
    };

    SDL_Renderer &renderer;
    const CatalogLoginData &shared;
    GameSession &session;
    PublicServerControls controls;
    RemoteTextPainter painter;
    ButtonBackgrounds backgrounds;
    const std::uint64_t revision, access;
    const std::vector<std::string> route;
    RemotePrincipal principal;
    std::array<std::shared_ptr<Button>, pageSize> headlines;
    std::vector<Report> reports;
    std::vector<Action> actions;
    std::optional<SessionNews> selected;
    RemoteText title, storyTitle;
    std::unique_ptr<ScrollText> article;
    std::size_t offset = 0, observedCount = 0;
    bool observedHistory = false, refreshFailed = false, started = false, returning = false;
    std::optional<std::string> error;

    State(SDL_Renderer &r, const CatalogLoginData &s, ButtonManager &b, MessageBox &m, GameSession &game)
        : renderer(r), shared(s), session(game),
          controls(s.data, s.content->catalogs(), s.assets->fonts, s.locale, s.localized, {&b, &m}),
          painter(r, s.assets->fonts, s.assets->theme), backgrounds(r, s.assets->theme),
          revision(game.revision()), access(game.remoteAccessEpoch()),
          route(game.state() ? game.state()->route : std::vector<std::string>{}),
          title(text(catalog("title"), Style::Subtitle, titleBounds)),
          storyTitle(text(catalog("select"), Style::ClippedBody, storyTitleBounds)) {
        const auto *active = game.remotePrincipal();
        const auto *state = game.state();
        if (!active || !state || !state->bootComplete || !state->connected || route.size() < 2 ||
            !state->isInternalServices(route.back()) || !game.usesGameplay(*s.content) ||
            !game.permitsRemote(RemoteOperation::ReadNews))
            throw std::logic_error("News requires current Internal Services access");
        principal = *active;
    }

    CatalogSelection catalog(std::string_view key) const {
        return shared.content->catalogs().lookup(shared.locale, "org.hackerelite.base:remote.news." + std::string(key));
    }
    CatalogSelection caption(const SessionNewsText &value) const {
        if (const auto *recipe = std::get_if<SessionText>(&value))
            return formatSessionTextSelection(*shared.content, shared.locale, *recipe);
        return {{std::get<std::string>(value), shared.locale, false}, {}, {}};
    }
    RemoteText text(const CatalogSelection &value, Style style, SDL_Rect bounds) const {
        return prepareRemoteText(shared.data, shared.assets->fonts, value, style, bounds, reference());
    }
    bool reference() const { return !shared.localized && shared.locale == "en"; }
    bool current() const {
        const auto *state = session.state();
        const auto *active = session.remotePrincipal();
        return started && state && state->bootComplete && state->connected && state->route == route &&
            revision == session.revision() && access == session.remoteAccessEpoch() &&
            active && *active == principal && controlsRegistered();
    }
    bool controlsRegistered() const {
        return std::ranges::all_of(controls.registrations(), [&](const auto &b) { return controls.buttons().contains(b); });
    }
    void prepare(const std::shared_ptr<State> &owner) {
        const auto weak = std::weak_ptr(owner);
        for (std::size_t i = 0; i < headlines.size(); ++i) {
            headlines[i] = controls.add("news_item_" + std::to_string(i), rowBounds(i));
            headlines[i]->on(PointerAction::Up, [weak, i](Button &) {
                if (auto s = weak.lock()) s->perform([&] { s->open(i); });
            });
        }
        addAction("news_newer", "newer", {24, 496, 100, 25}, weak, [](State &s) {
            s.show(s.offset < pageSize ? 0 : s.offset - pageSize);
        });
        addAction("news_older", "older", {135, 496, 100, 25}, weak, [](State &s) {
            if (s.offset + pageSize < s.observedCount) s.show(s.offset + pageSize);
        });
        addAction("news_exit", "return", {505, 535, 130, 25}, weak, [](State &s) { s.returning = true; });
        const auto scroll = [&](std::string_view key) {
            return catalog("scroll." + std::string(key)).message.text;
        };
        article = std::make_unique<ScrollText>(renderer, shared.data, shared.assets->fonts, shared.assets->theme,
            controls.buttons(), *shared.resources, "news_details", articleBounds,
            wrappedTextInput(catalog("select"), reference()), ScrollBarText{scroll("up"), scroll("track"), scroll("down")});
        show(0);
    }
    void addAction(std::string id, std::string_view key, SDL_Rect bounds, std::weak_ptr<State> weak,
                   void (*action)(State &)) {
        auto label = text(catalog(key), Style::Button, bounds);
        auto control = controls.add(std::move(id), bounds);
        control->caption = label.text;
        control->on(PointerAction::Up, [weak, action](Button &) {
            if (auto s = weak.lock()) s->perform([&] { action(*s); });
        });
        actions.push_back({std::move(control), std::move(label)});
    }
    template<class F> void perform(F operation) {
        if (!current() || controls.messages().visible()) return;
        try { operation(); }
        catch (const std::exception &why) { error = why.what(); }
    }
    void show(std::size_t first) {
        const auto &news = session.state()->news;
        const auto count = news ? news->size() : 0;
        first = count ? std::min(first, ((count - 1) / pageSize) * pageSize) : 0;
        std::vector<Report> next;
        for (std::size_t i = 0; i < pageSize && first + i < count; ++i) {
            const auto &story = (*news)[first + i];
            const auto bounds = rowBounds(i);
            auto headline = caption(story.headline);
            if (headline.message.text.empty()) headline = catalog("untitled");
            auto date = formatGameDate(shared.content->catalogs(), shared.locale, GameDate(story.date)).shortText;
            next.push_back({story,
                text(headline, Style::ClippedText, {bounds.x, bounds.y + 29, bounds.w, 24}),
                text(date, Style::ClippedText, {bounds.x, bounds.y + 10, bounds.w, 18})});
        }
        if (!selected) {
            const auto instruction = catalog(count ? "select" : news ? "empty" : "unknown");
            article->setText(wrappedTextInput(instruction, reference()));
        }
        for (std::size_t i = 0; i < headlines.size(); ++i) {
            headlines[i]->caption = i < next.size() ? next[i].headline.text : std::string{};
            headlines[i]->bounds = i < next.size() ? rowBounds(i) : SDL_Rect{-2,-2,0,0};
        }
        reports = std::move(next);
        offset = first;
        observedCount = count;
        observedHistory = bool(news);
        refreshFailed = false;
    }
    void open(std::size_t index) {
        if (index >= reports.size()) return;
        auto story = reports[index].story;
        auto headline = caption(story.headline);
        if (headline.message.text.empty()) headline = catalog("untitled");
        auto next = text(headline, Style::ClippedBody, storyTitleBounds);
        article->setText(wrappedTextInput(story.details ? caption(*story.details) : catalog("no-details"), reference()));
        article->scrollToTop();
        storyTitle = std::move(next);
        selected = std::move(story);
    }
    void update() {
        if (!current()) return;
        const auto &news = session.state()->news;
        const auto count = news ? news->size() : 0;
        if (observedHistory == bool(news) && observedCount == count &&
            (!news || refreshFailed ||
             (offset <= count && reports.size() <= count - offset &&
              std::equal(reports.begin(), reports.end(), news->begin() + offset,
                         [](const Report &report, const SessionNews &story) { return report.story == story; })))) return;
        try { show(offset); }
        catch (const std::exception &why) {
            error = why.what();
            observedHistory = bool(news);
            observedCount = count;
            refreshFailed = true;
        }
    }
    void draw() {
        const bool clipped = SDL_RenderClipEnabled(&renderer);
        SDL_Rect previous{};
        if (!SDL_GetRenderClipRect(&renderer, &previous)) throw std::runtime_error(SDL_GetError());
        struct Restore {
            SDL_Renderer &renderer;
            bool clipped;
            SDL_Rect bounds;
            ~Restore() { SDL_SetRenderClipRect(&renderer, clipped ? &bounds : nullptr); }
        } restore{renderer, clipped, previous};
        if (!SDL_SetRenderClipRect(&renderer, nullptr)) throw std::runtime_error(SDL_GetError());
        backgrounds.panel(titleBounds);
        painter.draw(title);
        for (std::size_t i = 0; i < reports.size(); ++i) {
            const auto &entry = reports[i];
            if (!SDL_SetRenderClipRect(&renderer, nullptr)) throw std::runtime_error(SDL_GetError());
            backgrounds.button(headlines[i]->bounds, selected == entry.story ?
                ButtonState::Highlighted : controls.buttons().state(headlines[i]));
            painter.draw(entry.date);
            painter.draw(entry.headline);
        }
        for (const auto &action : actions) {
            if (!SDL_SetRenderClipRect(&renderer, nullptr)) throw std::runtime_error(SDL_GetError());
            backgrounds.button(action.button->bounds, controls.buttons().state(action.button));
            painter.draw(action.text);
        }
        if (selected) painter.draw(storyTitle);
        if (!SDL_SetRenderClipRect(&renderer, nullptr)) throw std::runtime_error(SDL_GetError());
        article->draw();
    }
};

NewsPage::NewsPage(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons,
                   MessageBox &messages, GameSession &session)
    : _state(std::make_shared<State>(renderer, shared, buttons, messages, session)) {
    ButtonManager::Replacement replacement(buttons, {});
    _state->prepare(_state);
    replacement.commit(ButtonManager::Replacement::Interaction::Retain);
}
void NewsPage::start() noexcept { _state->started = true; }
bool NewsPage::event(const SDL_Event &event) {
    if (!_state->current() || _state->controls.messages().visible()) return false;
    if (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_ESCAPE) {
        _state->returning = true;
        return true;
    }
    _state->article->event(event);
    return false;
}
void NewsPage::update() { _state->update(); }
void NewsPage::draw() { _state->draw(); }
bool NewsPage::takeMenuRequest() { return std::exchange(_state->returning, false) && _state->current(); }
std::optional<std::string> NewsPage::takeError() { return std::exchange(_state->error, {}); }
std::vector<std::shared_ptr<Button>> NewsPage::registrations() const {
    auto values = _state->article->registrations();
    const auto &buttons = _state->controls.registrations();
    values.insert(values.end(), buttons.begin(), buttons.end());
    return values;
}
} // namespace HackerElite
