// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/mission_board_page.h"
#include "game/game_date.h"
#include "ui/caption_reveal.h"
#include "ui/legacy_text.h"
#include "ui/public_server_controls.h"
#include "ui/scroll_bar.h"
#include "ui/text_box.h"
#include "ui/text_renderer.h"
#include <algorithm>
#include <array>
#include <utility>

namespace HackerElite {
namespace {
constexpr int rowCount = (768 - 245) / 20;
constexpr SDL_Rect detailsBounds{20, 570, 565, 110};
constexpr std::string_view prefix = "org.hackerelite.base:mission.board.ui.";
void check(bool value) {
    if (!value) throw std::runtime_error(SDL_GetError());
}
struct Cell {
    CatalogSelection caption;
    SDL_Rect bounds;
    std::vector<std::string> lines;
    std::optional<TextBox> shaped;
    bool centered = false;
    bool paragraph = false;
};
struct Row {
    std::uint32_t id;
    std::array<Cell, 2> cells;
    std::string caption;
    float intensity;
};
struct Page {
    SessionMissionBoard bank;
    unsigned rank;
    int offset;
    std::optional<std::uint32_t> selected;
    std::vector<Row> rows;
    Cell details;
    std::string detailsCaption;
};
} // namespace
struct MissionBoardPage::State {
    SDL_Renderer *renderer;
    const CatalogLoginData *shared;
    GameSession *session;
    ButtonManager *buttons;
    MessageBox *messages;
    PublicServerControls controls;
    ButtonBackgrounds backgrounds;
    TextRenderer glyphs;
    ImageTexture selectedBackground;
    std::weak_ptr<State> self;
    std::unique_ptr<ScrollBar> scroll;
    std::unique_ptr<ScrollBarView> scrollView;
    std::shared_ptr<const ScrollBarImages> scrollImages;
    std::vector<std::shared_ptr<Button>> rowButtons;
    std::vector<std::pair<std::shared_ptr<Button>, Cell>> staticText;
    std::shared_ptr<Button> details;
    std::unique_ptr<Page> page;
    std::unique_ptr<CaptionReveal> reveal;
    std::vector<std::string> route;
    RemotePrincipal principal;
    AgentRegistration registration;
    std::uint64_t revision, access, generation = 0;
    std::uint32_t now;
    std::optional<std::string> error;
    std::optional<std::uint32_t> acceptRequest;
    std::optional<std::uint32_t> contactRequest;
    bool started = false, failed = false, returning = false, preparing = false;
    State(SDL_Renderer &r, const CatalogLoginData &s, ButtonManager &b, MessageBox &m, GameSession &game,
          std::uint32_t time)
        : renderer(&r), shared(&s), session(&game), buttons(&b), messages(&m),
          controls(s.data, s.content->catalogs(), s.assets->fonts, s.locale, s.localized, {&b, &m}),
          backgrounds(r, s.assets->theme), glyphs(r, s.assets->fonts.cascade(FontRole::Small)),
          selectedBackground(r, makeButtonBackground(620, 17, s.assets->theme.color("PanelHighlightB"),
                                                     s.assets->theme.color("PanelHighlightA"))),
          revision(game.revision()), access(game.remoteAccessEpoch()), now(time) {
        const auto *state = game.state();
        if (!state || !state->bootComplete || !state->missionBoard || !game.usesGameplay(*s.content) ||
            !state->connected || state->route.size() < 2 || !state->isInternalServices(state->route.back()) ||
            !game.permitsRemote(RemoteOperation::ListMissions))
            throw std::logic_error("Mission board requires current Internal Services access");
        const auto *active = game.remotePrincipal();
        if (!active) throw std::logic_error("Mission-board access was cancelled");
        principal = *active;
        route = state->route;
        registration = state->profile.registration;
    }
    CatalogSelection catalog(std::string_view key) const {
        return shared->content->catalogs().lookup(shared->locale, std::string(prefix) + std::string(key));
    }
    CatalogSelection recipe(const SessionText &value) const {
        return formatSessionTextSelection(*shared->content, shared->locale, value);
    }
    Cell text(CatalogSelection value, SDL_Rect bounds, bool paragraph = false, bool centered = false) const {
        Cell cell{std::move(value), bounds, {}, {}, centered, paragraph};
        const bool legacy = !shared->localized && shared->locale == "en" &&
                            cell.caption.provider == "org.hackerelite.base" && cell.caption.message.locale == "en" &&
                            std::ranges::all_of(cell.caption.message.text, [](unsigned char c) { return c < 128; });
        const auto &fonts = shared->assets->fonts;
        if (legacy) {
            if (!paragraph && cell.caption.message.text.find_first_of("\r\n\v\f") != std::string::npos)
                throw std::runtime_error("Board labels require one line");
            cell.lines = paragraph ? wrapLegacyText(cell.caption.message.text, bounds.w, fonts.get(FontRole::Small))
                                   : std::vector<std::string>{cell.caption.message.text};
            for (const auto &line : cell.lines)
                fonts.get(FontRole::Small).layoutLegacy(line);
        } else {
            const auto region = paragraph ? SDL_Rect{bounds.x + 10, bounds.y, bounds.w - 20, bounds.h} : bounds;
            cell.shaped = paragraph
                              ? prepareTextBox(shared->data, cell.caption.message.text, cell.caption.message.locale,
                                               "mission.board", fonts, region, FontRole::Small, TextAlignment::Start)
                              : prepareTextLine(shared->data, cell.caption.message.text, cell.caption.message.locale,
                                                "mission.board", fonts, bounds, FontRole::Small);
            if (!paragraph && cell.shaped->above + cell.shaped->below > bounds.h)
                throw std::runtime_error("Board font does not fit the control height");
        }
        return cell;
    }
    void paint(const Cell &cell, Rgb color) {
        check(SDL_SetRenderClipRect(renderer, &cell.bounds));
        if (!cell.shaped) {
            int baseline = cell.bounds.y + (cell.centered ? cell.bounds.h / 2 + 2 : 10);
            for (const auto &line : cell.lines) {
                const int x =
                    cell.bounds.x + (cell.paragraph ? 10 : 0) +
                    (cell.centered
                         ? cell.bounds.w / 2 - shared->assets->fonts.get(FontRole::Small).layoutLegacy(line).width / 2
                         : 0);
                glyphs.drawLegacy(line, x, baseline, color);
                baseline += 15;
            }
        } else {
            const auto &box = *cell.shaped;
            int baseline = cell.bounds.y + std::max(10, box.above);
            for (const auto &line : box.lines) {
                int x = box.bounds.x - line.left;
                if (cell.centered)
                    x += (cell.bounds.w - (line.right - line.left)) / 2;
                else if (line.rightToLeft)
                    x = box.bounds.x + box.bounds.w - line.right;
                glyphs.drawShaped(line.shaped.runs, x, baseline, color);
                baseline += box.lineHeight;
            }
        }
    }
    bool current() const {
        const auto *state = session->state();
        const auto *active = session->remotePrincipal();
        return state && state->bootComplete && state->connected && state->missionBoard &&
               session->revision() == revision && session->remoteAccessEpoch() == access && state->route == route &&
               state->profile.registration == registration && active && *active == principal &&
               std::ranges::all_of(controls.registrations(), [&](const auto &b) { return buttons->contains(b); }) &&
               (!scroll ||
                std::ranges::all_of(scroll->registrations(), [&](const auto &b) { return buttons->contains(b); }));
    }
    bool interactive() const { return started && !failed && current() && !messages->visible(); }
    void failure(const std::exception &why) {
        if (!failed) error = why.what();
        failed = true;
        if (reveal) reveal->cancel();
    }
    std::unique_ptr<Page> prepare(int offset, std::optional<std::uint32_t> selected, Cell body,
                                  const SessionState *preview = nullptr) {
        const auto &state = preview ? *preview : *session->state();
        const auto &bank = *state.missionBoard;
        auto next = std::make_unique<Page>(Page{bank,
                                                state.uplinkRating,
                                                std::clamp(offset, 0, std::max(0, int(bank.offers.size()) - 12)),
                                                selected,
                                                {},
                                                std::move(body),
                                                {}});
        next->detailsCaption = next->details.caption.message.text;
        for (int i = 0; i < rowCount && next->offset + i < int(bank.offers.size()); ++i) {
            const auto &offer = bank.offers[next->offset + i];
            const bool visible = session->missionOfferVisible(offer.mission.id, preview);
            auto date = catalog("unknown"), subject = catalog("encrypted");
            if (visible) {
                const auto fields = GameDate(offer.date).fields();
                date = shared->content->catalogs().format(shared->locale, "org.hackerelite.base:calendar.short",
                                                          {{"hour", std::int64_t(fields.hour)},
                                                           {"minute", std::int64_t(fields.minute)},
                                                           {"day", std::int64_t(fields.day)},
                                                           {"month", std::int64_t(fields.month)},
                                                           {"year", std::int64_t(fields.year)}});
                subject = recipe(offer.mission.description);
            }
            const int y = 50 + 20 * i;
            const float intensity =
                visible ? std::clamp(1.f - .1f * (int(state.uplinkRating) - offer.minimumRating), .5f, 1.f) : .2f;
            Row row{offer.mission.id,
                    {text(date, {25, y, 615, 17}), text(subject, {130, y, 510, 17})},
                    date.message.text + "    " + subject.message.text,
                    intensity};
            next->rows.push_back(std::move(row));
        }
        return next;
    }
    void border(SDL_Rect bounds, std::string_view key) {
        const auto color = shared->assets->theme.color(key).rgb();
        check(SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, 255));
        const SDL_FRect area{float(bounds.x), float(bounds.y), float(bounds.w), float(bounds.h)};
        check(SDL_RenderRect(renderer, &area));
    }
    void render(const Page &value, const ScrollBar *bar, ScrollBarView *view) {
        const auto foreground = shared->assets->theme.color("DefaultText").rgb();
        for (const auto &[control, cell] : staticText) {
            check(SDL_SetRenderClipRect(renderer, nullptr));
            backgrounds.button(control->bounds, buttons->state(control));
            paint(cell, foreground);
        }
        const auto background = shared->assets->theme.color("Background").rgb();
        check(SDL_SetRenderClipRect(renderer, nullptr));
        check(SDL_SetRenderDrawColor(renderer, background.r, background.g, background.b, 255));
        const SDL_FRect blank{20, 50, 620, 520};
        check(SDL_RenderFillRect(renderer, &blank));
        for (std::size_t i = 0; i < value.rows.size(); ++i) {
            const auto &row = value.rows[i];
            const auto &control = rowButtons[i];
            check(SDL_SetRenderClipRect(renderer, nullptr));
            if (row.id == value.selected) selectedBackground.draw(20, control->bounds.y, ImageDrawMode::Opaque);
            if (buttons->state(control) == ButtonState::Highlighted) border(control->bounds, "PanelHighlightBorder");
            const auto shade = static_cast<std::uint8_t>(row.intensity * 255);
            // Native draws Subject before Date within the whole-row scissor.
            paint(row.cells[1], {shade, shade, shade});
            paint(row.cells[0], {shade, shade, shade});
        }
        check(SDL_SetRenderClipRect(renderer, nullptr));
        backgrounds.panel(detailsBounds);
        border(detailsBounds, "PanelBorder");
        paint(value.details, foreground);
        check(SDL_SetRenderClipRect(renderer, nullptr));
        if (bar && view) view->draw(*bar);
    }
    void preflight(const Page &value, const ScrollBar *bar, ScrollBarView *view) {
        const bool clipped = SDL_RenderClipEnabled(renderer);
        SDL_Rect previous{};
        Uint8 r, g, b, a;
        SDL_BlendMode blend;
        check(SDL_GetRenderClipRect(renderer, &previous));
        check(SDL_GetRenderDrawColor(renderer, &r, &g, &b, &a));
        check(SDL_GetRenderDrawBlendMode(renderer, &blend));
        struct Restore {
            SDL_Renderer *r;
            bool clipped;
            SDL_Rect clip;
            Uint8 red, green, blue, alpha;
            SDL_BlendMode blend;
            ~Restore() {
                SDL_SetRenderClipRect(r, clipped ? &clip : nullptr);
                SDL_SetRenderDrawColor(r, red, green, blue, alpha);
                SDL_SetRenderDrawBlendMode(r, blend);
            }
        } restore{renderer, clipped, previous, r, g, b, a, blend};
        render(value, bar, view);
    }
    void publish(std::unique_ptr<Page> next, const std::function<void()> &beforePublish = {}) {
        if (generation == UINT64_MAX) throw std::runtime_error("Mission-board view generation exhausted");
        const auto token = generation + 1;
        std::vector<Button::PreparedCallback> callbacks;
        callbacks.reserve(rowButtons.size());
        for (int i = 0; i < int(rowButtons.size()); ++i)
            callbacks.push_back(Button::prepareCallback(PointerAction::Up, [weak = self, i, token](Button &) {
                if (auto s = weak.lock()) s->click(i, token);
            }));
        preflight(*next, scroll.get(), scrollView.get());
        if (beforePublish) beforePublish();
        page = std::move(next);
        generation = token;
        for (std::size_t i = 0; i < rowButtons.size(); ++i) {
            rowButtons[i]->publishCallback(std::move(callbacks[i]));
            if (i < page->rows.size())
                rowButtons[i]->caption.swap(page->rows[i].caption);
            else
                rowButtons[i]->caption.clear();
        }
        details->caption.swap(page->detailsCaption);
    }
    bool changed() const {
        return *session->state()->missionBoard != page->bank || session->state()->uplinkRating != page->rank;
    }
    void rebuild(int offset, const SessionState *preview = nullptr, const std::function<void()> &beforePublish = {}) {
        const auto &state = preview ? *preview : *session->state();
        auto body = page ? page->details : text(catalog("blank"), detailsBounds, true);
        auto selected = page ? page->selected : std::optional<std::uint32_t>{};
        if (selected && std::ranges::none_of(state.missionBoard->offers,
                                             [&](const auto &offer) { return offer.mission.id == *selected; })) {
            selected.reset();
            body = text(catalog("blank"), detailsBounds, true);
        }
        auto next = prepare(offset, selected, std::move(body), preview);
        std::vector<std::shared_ptr<Button>> removed;
        if (scroll) removed = scroll->registrations();
        ButtonManager::Replacement replacement(*buttons, removed);
        preparing = true;
        struct Flag {
            bool &value;
            ~Flag() { value = false; }
        } reset{preparing};
        auto bar = std::make_unique<ScrollBar>(
            *buttons, "bbs_scroll", SDL_Rect{642, 47, 15, 520}, 12, scrollImages,
            [weak = self](int value) {
                if (auto s = weak.lock()) s->offset(value);
            },
            ScrollBarText{catalog("scroll.up").message.text, catalog("scroll.track").message.text,
                          catalog("scroll.down").message.text});
        bar->setNumItems(int(next->bank.offers.size()));
        bar->setIndex(next->offset);
        auto view = std::make_unique<ScrollBarView>(*renderer, shared->assets->theme, *bar);
        preflight(*next, bar.get(), view.get());
        publish(std::move(next), beforePublish);
        if (!selected && reveal) reveal->cancel();
        replacement.commit(ButtonManager::Replacement::Interaction::Retain);
        scrollView = std::move(view);
        scroll = std::move(bar);
    }
    void offset(int value) {
        if (preparing || !interactive()) return;
        try {
            rebuild(value);
        } catch (const std::exception &why) {
            failure(why);
        }
    }
    void click(int index, std::uint64_t token) {
        if (!interactive() || token != generation) return;
        try {
            if (changed()) {
                rebuild(page->offset);
                return;
            }
            if (index >= int(page->rows.size())) return;
            const auto id = page->rows[index].id;
            const auto &offers = session->state()->missionBoard->offers;
            const auto offer = std::ranges::find_if(offers, [id](const auto &value) { return value.mission.id == id; });
            if (offer == offers.end()) return;
            auto target = session->missionOfferVisible(id) ? recipe(offer->publicDetails) : catalog("denied");
            auto full = prepare(page->offset, id, text(target, detailsBounds, true));
            preflight(*full, scroll.get(), scrollView.get());
            auto caption = std::make_unique<CaptionReveal>(shared->data, page->details.caption.message.text);
            caption->start(target.message.text, now, 2000);
            target.message.text = page->details.caption.message.text;
            publish(prepare(page->offset, id, text(target, detailsBounds, true)));
            reveal = std::move(caption);
        } catch (const std::exception &why) {
            failure(why);
        }
    }
    void admit(std::uint32_t id, const std::function<void(SessionMissionAdmission &)> &publication) {
        if (!interactive() || page->selected != id) return;
        try {
            if (changed()) {
                rebuild(page->offset);
                return;
            }
            auto pending = session->prepareMissionAdmission(id, *shared->content);
            if (pending.outcome() == MissionAdmissionOutcome::Unsupported) {
                controls.showError(catalog("unsupported.title"), catalog("unsupported.body"), now);
                return;
            }
            const auto publishWorld = [&] { publication(pending); };
            if (pending.outcome() == MissionAdmissionOutcome::Accepted) {
                rebuild(page->offset, &pending.state(), publishWorld);
                return;
            }
            constexpr std::array keys{"", "accept.contact-required", "accept.insufficient-rating", "accept.denied"};
            auto target = catalog(keys.at(static_cast<unsigned>(pending.outcome())));
            auto full = prepare(page->offset, id, text(target, detailsBounds, true));
            preflight(*full, scroll.get(), scrollView.get());
            auto caption = std::make_unique<CaptionReveal>(shared->data, page->details.caption.message.text);
            caption->start(target.message.text, now, static_cast<std::uint32_t>(target.message.text.size() * 50));
            target.message.text = page->details.caption.message.text;
            publish(prepare(page->offset, id, text(target, detailsBounds, true)), publishWorld);
            reveal = std::move(caption);
        } catch (const std::exception &why) {
            failure(why);
        }
    }
    std::shared_ptr<Button> add(std::string id, SDL_Rect bounds) {
        auto control = controls.add(std::move(id), bounds);
        for (const auto action : {PointerAction::Move, PointerAction::Down, PointerAction::Up})
            control->on(action, {});
        return control;
    }
    void action(const std::shared_ptr<Button> &control, Button::Callback callback) {
        control->on(PointerAction::Up, std::move(callback));
        control->on(PointerAction::Down, [weak = self](Button &button) {
            if (auto s = weak.lock(); s && s->interactive()) s->buttons->press(s->buttons->get(button.id()));
        });
        control->on(PointerAction::Move, [weak = self](Button &button) {
            if (auto s = weak.lock(); s && s->interactive()) s->buttons->hover(s->buttons->get(button.id()), s->now);
        });
    }
};
MissionBoardPage::MissionBoardPage(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons,
                                   MessageBox &messages, GameSession &session, std::uint32_t now)
    : _state(std::make_shared<State>(renderer, shared, buttons, messages, session, now)) {
    auto &s = *_state;
    s.self = _state;
    ButtonManager::Replacement replacement(buttons, std::span<const std::shared_ptr<Button>>{});
    constexpr std::array ids{"bbs_date", "bbs_subject", "bbs_accept", "bbs_contact", "bbs_exit"};
    constexpr std::array keys{"date", "subject", "accept", "contact", "exit"};
    constexpr std::array boxes{SDL_Rect{20, 30, 100, 15}, SDL_Rect{125, 30, 532, 15}, SDL_Rect{588, 570, 70, 15},
                               SDL_Rect{588, 590, 70, 15}, SDL_Rect{588, 665, 70, 15}};
    for (unsigned i = 0; i < ids.size(); ++i) {
        auto bounds = boxes[i];
        const auto caption = s.catalog(std::string(keys[i]) + ".label");
        if (i >= 2 && (shared.localized || shared.locale != "en" || caption.provider != "org.hackerelite.base"))
            bounds.w = 124;
        auto control = s.add(ids[i], bounds);
        control->caption = caption.message.text;
        control->tooltip = s.catalog(std::string(keys[i]) + ".tooltip").message.text;
        buttons.validateTooltip(control->tooltip);
        s.staticText.emplace_back(control, s.text(caption, bounds, false, true));
        s.action(control, [weak = s.self, i](Button &) {
            if (auto s = weak.lock()) {
                if (i == 4) {
                    if (s->started && s->current() && !s->messages->visible()) s->returning = true;
                } else if (i >= 2 && s->interactive() && s->page->selected) {
                    try {
                        if (s->changed()) {
                            s->rebuild(s->page->offset);
                            return;
                        }
                        if (i == 2) s->acceptRequest = s->page->selected;
                        else s->contactRequest = s->page->selected;
                    } catch (const std::exception &why) {
                        s->failure(why);
                    }
                }
            }
        });
    }
    for (int i = 0; i < rowCount; ++i) {
        auto control = s.add("BBmessage " + std::to_string(i), {20, 50 + 20 * i, 620, 17});
        control->tooltip = s.catalog("row.tooltip").message.text;
        buttons.validateTooltip(control->tooltip);
        s.action(control, {});
        s.rowButtons.push_back(control);
    }
    s.details = s.add("bbs_details", detailsBounds);
    auto images = std::make_shared<ScrollBarImages>();
    constexpr std::array suffixes{".tif", "_h.tif", "_c.tif"};
    for (unsigned i = 0; i < 3; ++i) {
        const auto up = "graphics/up" + std::string(suffixes[i]), down = "graphics/down" + std::string(suffixes[i]);
        images->up[i] = std::make_shared<Image>(decodeTiff(shared.resources->read(up), up));
        images->down[i] = std::make_shared<Image>(decodeTiff(shared.resources->read(down), down));
    }
    s.scrollImages = std::move(images);
    s.rebuild(0);
    replacement.commit(ButtonManager::Replacement::Interaction::Retain);
}
MissionBoardPage::~MissionBoardPage() = default;
std::optional<std::uint32_t> MissionBoardPage::takeAcceptRequest() {
    auto request = std::exchange(_state->acceptRequest, {});
    return _state->interactive() ? request : std::nullopt;
}
std::optional<std::uint32_t> MissionBoardPage::takeContactRequest() {
    auto request=std::exchange(_state->contactRequest,{});
    return _state->interactive() ? request : std::nullopt;
}
void MissionBoardPage::showContactOutcome(MissionContactOutcome outcome) {
    auto &s=*_state;if (!s.interactive() || !s.page->selected) return;
    try {
        if (outcome==MissionContactOutcome::Unsupported) {
            s.controls.showError(s.catalog("unsupported.title"),s.catalog("unsupported.body"),s.now);return;
        }
        auto target=s.catalog(outcome==MissionContactOutcome::InsufficientRating ? "contact.insufficient-rating" : "contact.denied");
        auto full=s.prepare(s.page->offset,s.page->selected,s.text(target,detailsBounds,true));
        s.preflight(*full,s.scroll.get(),s.scrollView.get());
        auto caption=std::make_unique<CaptionReveal>(s.shared->data,s.page->details.caption.message.text);
        caption->start(target.message.text,s.now,static_cast<std::uint32_t>(target.message.text.size()*50));
        target.message.text=s.page->details.caption.message.text;
        s.publish(s.prepare(s.page->offset,s.page->selected,s.text(target,detailsBounds,true)));
        s.reveal=std::move(caption);
    } catch (const std::exception &why) { s.failure(why); }
}
void MissionBoardPage::accept(std::uint32_t id, const std::function<void(SessionMissionAdmission &)> &publish) {
    _state->admit(id, publish);
}
void MissionBoardPage::start() noexcept { _state->started = true; }
bool MissionBoardPage::event(const SDL_Event &event, std::uint32_t now) {
    auto &s = *_state;
    s.now = now;
    if (!s.started || !s.current() || s.messages->visible()) return false;
    if (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_ESCAPE &&
        event.key.windowID == SDL_GetWindowID(SDL_GetRenderWindow(s.renderer))) {
        if (s.session->state()->speed) s.returning = true;
        return true;
    }
    if (s.scroll) s.scroll->event(*s.renderer, event);
    return false;
}
void MissionBoardPage::update(std::uint32_t now) {
    auto &s = *_state;
    s.now = now;
    if (!s.started || !s.current() || s.failed) return;
    try {
        if (s.changed()) s.rebuild(s.page->offset);
        if (s.reveal && s.reveal->active()) {
            s.reveal->update(now);
            auto target = s.page->details.caption;
            target.message.text = s.reveal->text();
            auto cell = s.text(std::move(target), detailsBounds, true);
            auto next = *s.page;
            next.details = std::move(cell);
            s.preflight(next, s.scroll.get(), s.scrollView.get());
            s.page->details = std::move(next.details);
            s.details->caption = s.reveal->text();
        }
    } catch (const std::exception &why) {
        s.failure(why);
    }
}
void MissionBoardPage::publishWorld(const SessionState &preview, const std::function<void()> &publish) {
    auto &s = *_state;
    if (!s.current() || s.failed || !preview.missionBoard)
        throw std::logic_error("World update has a stale mission-board page");
    if (*preview.missionBoard != s.page->bank || preview.uplinkRating != s.page->rank)
        s.rebuild(s.page->offset, &preview, publish);
    else publish();
}
void MissionBoardPage::draw() {
    auto &s = *_state;
    if (s.current()) s.preflight(*s.page, s.scroll.get(), s.scrollView.get());
}
bool MissionBoardPage::animating() const { return _state->reveal && _state->reveal->active(); }
bool MissionBoardPage::takeMenuRequest() { return std::exchange(_state->returning, false); }
std::optional<std::string> MissionBoardPage::takeError() { return std::exchange(_state->error, {}); }
std::vector<std::shared_ptr<Button>> MissionBoardPage::registrations() const {
    auto result = _state->controls.registrations();
    if (_state->scroll) {
        const auto &bar = _state->scroll->registrations();
        result.insert(result.end(), bar.begin(), bar.end());
    }
    return result;
}
} // namespace HackerElite
