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
constexpr int visibleStories = 6;
constexpr SDL_Rect titleBounds{24, 53, 611, 32};
constexpr SDL_Rect columnsBounds{24, 94, 611, 23};
constexpr SDL_Rect listBounds{24, 120, 611, 258};
constexpr SDL_Rect articleBounds{24, 393, 611, 128};
constexpr SDL_Rect exitBounds{505, 535, 130, 25};
constexpr int dateWidth = 140;
constexpr int rowPitch = listBounds.h / visibleStories;

SDL_Rect rowBounds(int index) {
    return {listBounds.x, listBounds.y + rowPitch * index, listBounds.w - 20, rowPitch - 3};
}
} // namespace

struct NewsPage::State {
    struct Report {
        SessionNews story;
        RemoteText date, headline;
        std::optional<RemoteText> preview;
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
    std::array<std::shared_ptr<Button>, visibleStories> headlines;
    std::vector<Report> reports;
    std::shared_ptr<Button> exit;
    std::optional<SessionNews> selected;
    RemoteText title, exitLabel;
    std::array<RemoteText, 2> columns;
    std::unique_ptr<ScrollBar> archive;
    std::unique_ptr<ScrollBarView> archiveView;
    std::unique_ptr<ScrollText> article;
    int offset = 0, observedCount = 0;
    bool observedHistory = false, refreshFailed = false, started = false, returning = false;
    std::optional<std::string> error;

    State(SDL_Renderer &r, const CatalogLoginData &s, ButtonManager &b, MessageBox &m, GameSession &game)
        : renderer(r), shared(s), session(game),
          controls(s.data, s.content->catalogs(), s.assets->fonts, s.locale, s.localized, {&b, &m}),
          painter(r, s.assets->fonts, s.assets->theme), backgrounds(r, s.assets->theme),
          revision(game.revision()), access(game.remoteAccessEpoch()),
          route(game.state() ? game.state()->route : std::vector<std::string>{}),
          title(text(catalog("title"), Style::Subtitle, titleBounds)),
          exitLabel(text(catalog("return"), Style::Button, exitBounds)),
          columns{text(catalog("date"), Style::ClippedText,
                       {columnsBounds.x, columnsBounds.y + 5, dateWidth, 18}),
                  text(catalog("subject"), Style::ClippedText,
                       {columnsBounds.x + dateWidth, columnsBounds.y + 5, columnsBounds.w - dateWidth, 18})} {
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
        for (int i = 0; i < visibleStories; ++i) {
            headlines[i] = controls.add("news_item_" + std::to_string(i), rowBounds(i));
            headlines[i]->on(PointerAction::Up, [weak, i](Button &) {
                if (auto s = weak.lock()) s->perform([&] { s->open(i); });
            });
        }
        exit = controls.add("news_exit", exitBounds);
        exit->caption = exitLabel.text;
        exit->on(PointerAction::Up, [weak](Button &) {
            if (auto s = weak.lock()) s->perform([&] { s->returning = true; });
        });
        const auto scroll = [&](std::string_view key) { return catalog(key).message.text; };
        archive = std::make_unique<ScrollBar>(controls.buttons(), "news_scroll",
            SDL_Rect{listBounds.x + listBounds.w - 15, listBounds.y, 15, listBounds.h},
            visibleStories, loadScrollBarImages(*shared.resources), [weak](int index) {
                if (auto s = weak.lock(); s && index != s->offset) {
                    s->perform([&] { s->show(index); });
                    if (index != s->offset) s->archive->setIndex(s->offset);
                }
            }, ScrollBarText{scroll("archive.up"), scroll("archive.track"), scroll("archive.down")});
        archiveView = std::make_unique<ScrollBarView>(renderer, shared.assets->theme, *archive);
        article = std::make_unique<ScrollText>(renderer, shared.data, shared.assets->fonts, shared.assets->theme,
            controls.buttons(), *shared.resources, "news_details", articleBounds,
            wrappedTextInput(catalog("select"), reference()),
            ScrollBarText{scroll("scroll.up"), scroll("scroll.track"), scroll("scroll.down")});
        show(0);
    }
    template<class F> void perform(F operation) {
        if (!current() || controls.messages().visible()) return;
        try { operation(); }
        catch (const std::exception &why) { error = why.what(); }
    }
    void show(int first) {
        const auto &news = session.state()->news;
        const int count = news ? static_cast<int>(news->size()) : 0;
        first = std::clamp(first, 0, std::max(0, count - visibleStories));
        std::vector<Report> next;
        for (int i = 0; i < visibleStories && first + i < count; ++i) {
            const auto &story = (*news)[first + i];
            const auto bounds = rowBounds(i);
            const int subjectX = bounds.x + dateWidth;
            const int subjectWidth = bounds.w - dateWidth;
            auto headline = caption(story.headline);
            if (headline.message.text.empty()) headline = catalog("untitled");
            auto date = formatGameDate(shared.content->catalogs(), shared.locale, GameDate(story.date)).shortText;
            std::optional<RemoteText> preview;
            if (story.details) {
                auto details = caption(*story.details);
                const auto end = details.message.text.find('\n');
                if (end != std::string::npos && end > 0) {
                    details.message.text.resize(end);
                    preview = text(details, Style::ClippedText, {subjectX, bounds.y + 22, subjectWidth, 18});
                }
            }
            next.push_back({story, text(date, Style::ClippedText, {bounds.x, bounds.y + 6, dateWidth, 18}),
                text(headline, Style::ClippedText, {subjectX, bounds.y + 6, subjectWidth, 18}), std::move(preview)});
        }
        if (!selected) {
            const auto instruction = catalog(count ? "select" : news ? "empty" : "unknown");
            article->setText(wrappedTextInput(instruction, reference()));
        }
        for (std::size_t i = 0; i < headlines.size(); ++i) {
            headlines[i]->caption = i < next.size() ? next[i].headline.text : std::string{};
            headlines[i]->bounds = i < next.size() ? rowBounds(static_cast<int>(i)) : SDL_Rect{-2,-2,0,0};
        }
        reports = std::move(next);
        offset = first;
        observedCount = count;
        observedHistory = bool(news);
        refreshFailed = false;
        archive->setNumItems(count);
    }
    void open(std::size_t index) {
        if (index >= reports.size()) return;
        auto story = reports[index].story;
        article->setText(wrappedTextInput(story.details ? caption(*story.details) : catalog("no-details"), reference()));
        article->scrollToTop();
        selected = std::move(story);
    }
    void update() {
        if (!current()) return;
        const auto &news = session.state()->news;
        const int count = news ? static_cast<int>(news->size()) : 0;
        if (observedHistory == bool(news) && observedCount == count &&
            (!news || refreshFailed ||
             (offset <= count && reports.size() <= static_cast<std::size_t>(count - offset) &&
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
        if (!SDL_SetRenderClipRect(&renderer, nullptr)) throw std::runtime_error(SDL_GetError());
        backgrounds.panel(columnsBounds);
        for (const auto &column : columns) painter.draw(column);
        for (std::size_t i = 0; i < reports.size(); ++i) {
            const auto &entry = reports[i];
            if (!SDL_SetRenderClipRect(&renderer, nullptr)) throw std::runtime_error(SDL_GetError());
            backgrounds.button(headlines[i]->bounds, selected == entry.story ?
                ButtonState::Highlighted : controls.buttons().state(headlines[i]));
            painter.draw(entry.date);
            painter.draw(entry.headline);
            if (entry.preview) painter.draw(*entry.preview, 175);
        }
        if (!SDL_SetRenderClipRect(&renderer, nullptr)) throw std::runtime_error(SDL_GetError());
        archiveView->draw(*archive);
        backgrounds.button(exit->bounds, controls.buttons().state(exit));
        painter.draw(exitLabel);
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
    _state->archive->event(_state->renderer, event);
    _state->article->event(event);
    return false;
}
void NewsPage::update() { _state->update(); }
void NewsPage::draw() { _state->draw(); }
bool NewsPage::takeMenuRequest() { return std::exchange(_state->returning, false) && _state->current(); }
std::optional<std::string> NewsPage::takeError() { return std::exchange(_state->error, {}); }
std::vector<std::shared_ptr<Button>> NewsPage::registrations() const {
    auto values = _state->article->registrations();
    const auto &archive = _state->archive->registrations();
    values.insert(values.end(), archive.begin(), archive.end());
    const auto &buttons = _state->controls.registrations();
    values.insert(values.end(), buttons.begin(), buttons.end());
    return values;
}
} // namespace HackerElite
