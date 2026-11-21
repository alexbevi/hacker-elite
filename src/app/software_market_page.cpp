// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/software_market_page.h"
#include "game/player_financial.h"
#include "ui/caption_reveal.h"
#include "ui/legacy_text.h"
#include "ui/public_server_controls.h"
#include "ui/scroll_bar.h"
#include "ui/text_box.h"
#include "ui/text_renderer.h"
#include <algorithm>
#include <array>

namespace HackerElite {
namespace {
constexpr int rowCount = (768 - 245) / 20;
constexpr SDL_Rect detailsBounds{20, 570, 565, 110};
constexpr std::string_view prefix = "org.hackerelite.base:software.market.ui.";
constexpr std::array actionIds{"swsales_accept", "swsales_nextver", "swsales_prevver", "swsales_exit"};
void check(bool value) {
    if (!value) throw std::runtime_error(SDL_GetError());
}
struct RestoreClip {
    SDL_Renderer *renderer;
    bool clipped;
    SDL_Rect previous{};
    explicit RestoreClip(SDL_Renderer *r) : renderer(r), clipped(SDL_RenderClipEnabled(r)) {
        check(SDL_GetRenderClipRect(renderer, &previous));
    }
    RestoreClip(const RestoreClip &) = delete;
    RestoreClip &operator=(const RestoreClip &) = delete;
    ~RestoreClip() { SDL_SetRenderClipRect(renderer, clipped ? &previous : nullptr); }
};
struct Cell {
    CatalogSelection caption;
    SDL_Rect bounds;
    std::vector<std::string> lines;
    std::optional<TextBox> shaped;
    bool centered = false;
    bool paragraph = false;
};
struct Row {
    std::array<Cell, 4> cells;
    std::string caption;
    bool dimmed;
};
struct Page {
    std::vector<Row> rows;
    Cell details;
    std::string detailsCaption;
    int offset, selected, version;
    std::int32_t balance;
    std::vector<std::int32_t> memory;
    std::vector<std::string> upgrades;
    std::optional<std::int32_t> selectedPrice;
    std::optional<SessionFinancialWorld> financial;
};
} // namespace
struct SoftwareMarketPage::State {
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
    std::vector<std::shared_ptr<Button>> rowButtons;
    std::array<std::shared_ptr<Button>, 4> actions;
    std::vector<std::pair<std::shared_ptr<Button>, Cell>> staticText;
    std::shared_ptr<Button> details;
    std::unique_ptr<Page> page;
    std::unique_ptr<CaptionReveal> reveal;
    std::vector<std::string> route;
    RemotePrincipal principal;
    std::uint64_t revision;
    std::uint32_t now;
    SoundCommandQueue sounds;
    std::function<void(SessionSoftwarePurchase &)> publishPurchase;
    std::optional<std::string> error;
    bool started = false, failed = false, returning = false, publishing = false;
    State(SDL_Renderer &r, const CatalogLoginData &s, ButtonManager &b, MessageBox &m, GameSession &game,
          std::uint32_t time, std::function<void(SessionSoftwarePurchase &)> publication)
        : renderer(&r), shared(&s), session(&game), buttons(&b), messages(&m),
          controls(s.data, s.content->catalogs(), s.assets->fonts, s.locale, s.localized, {&b, &m}),
          backgrounds(r, s.assets->theme), glyphs(r, s.assets->fonts.cascade(FontRole::Small)),
          selectedBackground(r, makeButtonBackground(624, 17, s.assets->theme.color("PanelHighlightB"),
                                                     s.assets->theme.color("PanelHighlightA"))),
          revision(game.revision()), now(time), publishPurchase(std::move(publication)) {
        if (!publishPurchase) throw std::logic_error("Software market requires a publication owner");
        if (!game.state() || !game.state()->bootComplete || !game.usesGameplay(*s.content) ||
            !game.state()->connected || game.state()->route.size() < 2 || !game.state()->isInternalServices(game.state()->route.back()) ||
            !game.permitsRemote(RemoteOperation::PurchaseSoftware))
            throw std::logic_error("Software market requires current Internal Services access");
        route = game.state()->route;
        const auto *active = game.remotePrincipal();
        if (!active) throw std::runtime_error("Market access was cancelled during preparation");
        principal = *active;
    }
    CatalogSelection catalog(std::string_view key, const MessageArguments &arguments = {}) const {
        const auto id = std::string(prefix) + std::string(key);
        return arguments.empty() ? shared->content->catalogs().lookup(shared->locale, id)
                                 : shared->content->catalogs().format(shared->locale, id, arguments);
    }
    Cell text(CatalogSelection value, SDL_Rect bounds, bool paragraph = false, bool centered = false) const {
        Cell cell{std::move(value), bounds, {}, {}, centered, paragraph};
        const bool legacy = !shared->localized && shared->locale == "en" &&
                            cell.caption.provider == "org.hackerelite.base" && cell.caption.message.locale == "en" &&
                            std::ranges::all_of(cell.caption.message.text, [](unsigned char c) { return c < 128; });
        const auto &fonts = shared->assets->fonts;
        if (legacy) {
            if (!paragraph && cell.caption.message.text.find_first_of("\r\n\v\f") != std::string::npos)
                throw std::runtime_error("Market labels require one line");
            cell.lines = paragraph ? wrapLegacyText(cell.caption.message.text, bounds.w, fonts.get(FontRole::Small))
                                   : std::vector<std::string>{cell.caption.message.text};
            for (const auto &line : cell.lines)
                fonts.get(FontRole::Small).layoutLegacy(line);
        } else {
            const auto region = paragraph ? SDL_Rect{bounds.x + 10, bounds.y, bounds.w - 20, bounds.h} : bounds;
            cell.shaped = paragraph
                              ? prepareTextBox(shared->data, cell.caption.message.text, cell.caption.message.locale,
                                               "software.market", fonts, region, FontRole::Small, TextAlignment::Start)
                              : prepareTextLine(shared->data, cell.caption.message.text, cell.caption.message.locale,
                                                "software.market", fonts, bounds, FontRole::Small);
            if (!paragraph && cell.shaped->above + cell.shaped->below > bounds.h)
                throw std::runtime_error("Market font does not fit the control height");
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
                if (cell.centered) x += (cell.bounds.w - (line.right - line.left)) / 2;
                else if (line.rightToLeft) x = box.bounds.x + box.bounds.w - line.right;
                glyphs.drawShaped(line.shaped.runs, x, baseline, color);
                baseline += box.lineHeight;
            }
        }
    }
    bool current() const {
        const auto *state = session->state();
        return state && state->bootComplete && session->revision() == revision && state->connected &&
               state->route == route &&
               std::ranges::all_of(controls.registrations(), [&](const auto &b) { return buttons->contains(b); }) &&
               (!scroll ||
                std::ranges::all_of(scroll->registrations(), [&](const auto &b) { return buttons->contains(b); }));
    }
    bool interactive() {
        const auto *active = session->remotePrincipal();
        return started && !failed && current() && !messages->visible() && active && *active == principal;
    }
    void failure(const std::exception &why) {
        if (!failed) error = why.what();
        failed = true;
        sounds.discardStaged();
        if (reveal) reveal->cancel();
    }
    std::unique_ptr<Page> prepare(int offset, int selected, int version, const SessionState &state,
                                  CatalogSelection body) const {
        auto next = std::make_unique<Page>(
            Page{{}, text(std::move(body), detailsBounds, true), {}, offset, selected, version, state.account.balance,
                 state.gateway.files.memory(), state.gateway.upgrades, {}, state.financial});
        const auto balance = state.financial ? playerBalance(*shared->content, state) : state.account.balance;
        next->detailsCaption = next->details.caption.message.text;
        const auto &products = session->softwareCatalogue();
        if (page && selected == page->selected && version == page->version)
            next->selectedPrice = page->selectedPrice;
        for (int i = 0; i < rowCount && offset + i < int(products.size()); ++i) {
            const auto &product = products[offset + i];
            const auto &value = product.versions.at(offset + i == selected ? version : 0);
            const auto price = session->softwarePrice(product, value, state, *shared->content, balance);
            if (offset + i == selected) next->selectedPrice = price;
            const int y = 50 + 20 * i;
            Row row{
                {text(shared->content->lookup(softwareMarketTarget, shared->locale, product.name), {25, y, 230, 17}),
                 text(catalog("version", {{"version", std::int64_t(value.version)}}), {260, y, 28, 17}),
                 text(catalog("cost", {{"cost", std::int64_t(price)}}), {290, y, 60, 17}),
                 text(catalog("size", {{"size", std::int64_t(product.upgrade.empty() ? value.size : 0)}}),
                      {355, y, 57, 17})},
                {},
                price > balance};
            for (const auto &cell : row.cells) {
                if (!row.caption.empty()) row.caption += "    ";
                row.caption += cell.caption.message.text;
            }
            next->rows.push_back(std::move(row));
        }
        return next;
    }
    void border(SDL_Rect bounds) {
        const auto color = shared->assets->theme.color("PanelBorder").rgb();
        check(SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, 255));
        const SDL_FRect area{float(bounds.x), float(bounds.y), float(bounds.w), float(bounds.h)};
        check(SDL_RenderRect(renderer, &area));
    }
    void drawDetails(const Cell &cell, Rgb foreground) {
        check(SDL_SetRenderClipRect(renderer, nullptr));
        backgrounds.panel(detailsBounds);
        border(detailsBounds);
        paint(cell, foreground);
    }
    void preflight(const Page &value) {
        const RestoreClip clip(renderer);
        const auto foreground = shared->assets->theme.color("DefaultText").rgb();
        for (const auto &[control, cell] : staticText) {
            check(SDL_SetRenderClipRect(renderer, nullptr));
            backgrounds.button(control->bounds, buttons->state(control));
            paint(cell, foreground);
        }
        for (std::size_t i = 0; i < value.rows.size(); ++i) {
            const auto &control = rowButtons[i];
            check(SDL_SetRenderClipRect(renderer, nullptr));
            if (int(i) + value.offset == value.selected)
                selectedBackground.draw(20, 50 + int(i) * 20, ImageDrawMode::Opaque);
            if (int(i) + value.offset == value.selected || buttons->highlighted() == control) border(control->bounds);
            const auto color = shared->assets->theme.color(value.rows[i].dimmed ? "DimmedText" : "DefaultText").rgb();
            for (const auto &cell : value.rows[i].cells)
                paint(cell, color);
        }
        drawDetails(value.details, foreground);
        check(SDL_SetRenderClipRect(renderer, nullptr));
        if (scrollView) scrollView->draw(*scroll);
    }
    void preflightDetails(const Cell &cell) {
        const RestoreClip clip(renderer);
        drawDetails(cell, shared->assets->theme.color("DefaultText").rgb());
    }
    std::unique_ptr<CaptionReveal> prepareReveal(Page &next, std::uint32_t duration) {
        preflight(next);
        auto caption = std::make_unique<CaptionReveal>(shared->data, page->details.caption.message.text);
        caption->start(next.detailsCaption, now, duration);
        auto initial = std::move(next.details.caption);
        initial.message.text = page->details.caption.message.text;
        next.details = text(std::move(initial), detailsBounds, true);
        preflightDetails(next.details);
        next.detailsCaption = next.details.caption.message.text;
        return caption;
    }
    void publish(std::unique_ptr<Page> next) noexcept {
        page = std::move(next);
        for (std::size_t i = 0; i < rowButtons.size(); ++i) {
            if (i < page->rows.size()) rowButtons[i]->caption.swap(page->rows[i].caption);
            else rowButtons[i]->caption.clear();
        }
        details->caption.swap(page->detailsCaption);
    }
    void change(int selected, int version) {
        if (!interactive()) return;
        try {
            const auto &product = session->softwareCatalogue().at(selected);
            const auto &value = product.versions.at(version);
            auto target = shared->content->lookup(softwareMarketTarget, shared->locale, value.description);
            auto next = prepare(page->offset, selected, version, *session->state(), std::move(target));
            auto caption = prepareReveal(*next, 2000);
            publish(std::move(next));
            reveal = std::move(caption);
        } catch (const std::exception &why) {
            failure(why);
        }
    }
    void purchase() {
        if (!interactive() || page->selected < 0) return;
        try {
            const auto &product = session->softwareCatalogue().at(page->selected);
            const auto &version = product.versions.at(page->version);
            if (session->softwarePrice(product, version, *session->state(), *shared->content) != page->selectedPrice) {
                const bool visible = page->selected >= page->offset && page->selected < page->offset + rowCount;
                scroll->setIndex(visible ? page->offset : page->selected);
                return;
            }
            auto pending = session->prepareSoftwarePurchase(product.id, version.version,
                                                            *shared->content);
            constexpr std::array keys{"purchased", "memory", "credits", "connection-analysis", "lan-view", "denied"};
            auto target = catalog(std::string("feedback.") + keys.at(static_cast<unsigned>(pending.outcome())));
            const auto duration = static_cast<std::uint32_t>(target.message.text.size() * 50);
            auto next = prepare(page->offset, page->selected, page->version, *pending.state(),
                                std::move(target));
            auto caption = prepareReveal(*next, duration);
            if (pending.outcome() != SoftwarePurchaseOutcome::Purchased)
                sounds.stage(PlaySound{"sounds/failure.wav", .25f});
            sounds.preparePublication();
            publishPurchase(pending);
            publish(std::move(next));
            reveal = std::move(caption);
            sounds.publish();
        } catch (const std::exception &why) {
            failure(why);
        }
    }
    void offset(int value) {
        if (publishing) return;
        if (interactive()) {
            try {
                auto next = prepare(value, page->selected, page->version, *session->state(),
                                    page->details.caption);
                preflight(*next);
                publish(std::move(next));
                return;
            } catch (const std::exception &why) {
                failure(why);
            }
        }
        publishing = true;
        scroll->setIndex(page->offset);
        publishing = false;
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
SoftwareMarketPage::SoftwareMarketPage(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons,
                                       MessageBox &messages, GameSession &session, std::uint32_t now,
                                       std::function<void(SessionSoftwarePurchase &)> publishPurchase)
    : _state(std::make_shared<State>(renderer, shared, buttons, messages, session, now, std::move(publishPurchase))) {
    auto &s = *_state;
    s.self = _state;
    ButtonManager::Replacement replacement(buttons, std::span<const std::shared_ptr<Button>>{});
    constexpr std::array headerIds{"swsales_name", "swsales_version", "swsales_cost", "swsales_requires",
                                   "swsales_padding"};
    constexpr std::array headerKeys{"name", "version", "cost", "size", "padding"};
    constexpr std::array headerBounds{SDL_Rect{20, 30, 237, 15}, SDL_Rect{260, 30, 22, 15}, SDL_Rect{285, 30, 60, 15},
                                      SDL_Rect{350, 30, 57, 15}, SDL_Rect{412, 30, 249, 15}};
    for (unsigned i = 0; i < headerIds.size(); ++i) {
        auto control = s.add(headerIds[i], headerBounds[i]);
        auto cell = s.text(s.catalog(std::string("header.") + headerKeys[i]), headerBounds[i], false, true);
        control->caption = cell.caption.message.text;
        if (i < 4) control->tooltip = s.catalog(std::string("header.") + headerKeys[i] + ".tooltip").message.text;
        buttons.validateTooltip(control->tooltip);
        s.action(control, {});
        s.staticText.emplace_back(control, std::move(cell));
    }
    for (int i = 0; i < rowCount; ++i) {
        auto control = s.add("SWsale " + std::to_string(i), {20, 50 + 20 * i, 624, 17});
        control->tooltip = s.catalog("row.tooltip").message.text;
        buttons.validateTooltip(control->tooltip);
        s.action(control, [weak = s.self, i](Button &) {
            if (auto s = weak.lock(); s && i < int(s->page->rows.size())) s->change(s->page->offset + i, 0);
        });
        s.rowButtons.push_back(control);
    }
    s.details = s.add("swsales_details", detailsBounds);
    constexpr std::array keys{"purchase", "next", "previous", "exit"};
    constexpr std::array ys{570, 590, 610, 665};
    for (unsigned i = 0; i < keys.size(); ++i) {
        const auto label = s.catalog(std::string(keys[i]) + ".label");
        const bool reference = !shared.localized && shared.locale == "en" && label.provider == "org.hackerelite.base" &&
                               label.message.locale == "en" &&
                               std::ranges::all_of(label.message.text, [](unsigned char c) { return c < 128; });
        const SDL_Rect bounds{588, ys[i], reference ? 72 : 124, 15};
        s.actions[i] = s.add(actionIds[i], bounds);
        auto cell = s.text(label, bounds, false, true);
        s.actions[i]->caption = cell.caption.message.text;
        s.actions[i]->tooltip = s.catalog(std::string(keys[i]) + ".tooltip").message.text;
        buttons.validateTooltip(s.actions[i]->tooltip);
        s.staticText.emplace_back(s.actions[i], std::move(cell));
        s.action(s.actions[i], [weak = s.self, i](Button &) {
            if (auto s = weak.lock()) {
                if (i == 3) {
                    if (s->started && s->current() && !s->messages->visible()) s->returning = true;
                } else if (i == 0) s->purchase();
                else if (s->interactive() && s->page->selected >= 0) {
                    const int version = s->page->version + (i == 1 ? 1 : -1);
                    if (version >= 0 &&
                        version < int(s->session->softwareCatalogue().at(s->page->selected).versions.size()))
                        s->change(s->page->selected, version);
                }
            }
        });
    }
    auto images = std::make_shared<ScrollBarImages>();
    constexpr std::array suffixes{".tif", "_h.tif", "_c.tif"};
    for (unsigned i = 0; i < 3; ++i) {
        const auto up = "graphics/up" + std::string(suffixes[i]), down = "graphics/down" + std::string(suffixes[i]);
        images->up[i] = std::make_shared<Image>(decodeTiff(shared.resources->read(up), up));
        images->down[i] = std::make_shared<Image>(decodeTiff(shared.resources->read(down), down));
    }
    auto empty = s.catalog("header.padding");
    empty.message.text.clear();
    s.page = s.prepare(0, -1, 0, *session.state(), empty);
    s.publishing = true;
    s.scroll = std::make_unique<ScrollBar>(
        buttons, "swsales_scroll", SDL_Rect{646, 47, 15, 520}, rowCount, images,
        [weak = s.self](int offset) {
            if (auto s = weak.lock()) s->offset(offset);
        },
        ScrollBarText{s.catalog("scroll.up").message.text, s.catalog("scroll.track").message.text,
                      s.catalog("scroll.down").message.text});
    s.scroll->setNumItems(static_cast<int>(session.softwareCatalogue().size()));
    s.scrollView = std::make_unique<ScrollBarView>(renderer, shared.assets->theme, *s.scroll);
    s.publishing = false;
    s.preflight(*s.page);
    s.publish(std::move(s.page));
    s.sounds.stage(CacheSound{"sounds/failure.wav"});
    s.sounds.preparePublication();
    s.sounds.publish();
    replacement.commit(ButtonManager::Replacement::Interaction::Retain);
}
SoftwareMarketPage::~SoftwareMarketPage() = default;
void SoftwareMarketPage::start() noexcept { _state->started = true; }
bool SoftwareMarketPage::event(const SDL_Event &event, std::uint32_t now) {
    auto &s = *_state;
    s.now = now;
    if (!s.started || !s.current()) return false;
    if (!s.messages->visible() && event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_ESCAPE &&
        event.key.windowID == SDL_GetWindowID(SDL_GetRenderWindow(s.renderer))) {
        s.returning = true;
        return true;
    }
    if (!s.messages->visible()) s.scroll->event(*s.renderer, event);
    return false;
}
void SoftwareMarketPage::update(std::uint32_t now) {
    auto &s = *_state;
    s.now = now;
    if (!s.started || !s.current() || s.failed) return;
    try {
        const auto &state = *s.session->state();
        const bool pricesChanged = s.page->balance != state.account.balance ||
            s.page->financial != state.financial ||
            s.page->upgrades != state.gateway.upgrades || s.page->memory != state.gateway.files.memory();
        const bool revealing = s.reveal && s.reveal->active();
        if (!pricesChanged && !revealing) return;
        auto body = s.page->details.caption;
        if (revealing) {
            s.reveal->update(now);
            if (!pricesChanged && body.message.text == s.reveal->text()) return;
            body.message.text = s.reveal->text();
        }
        if (pricesChanged) {
            auto next = s.prepare(s.page->offset, s.page->selected, s.page->version, state, std::move(body));
            s.preflight(*next);
            s.publish(std::move(next));
        } else {
            auto details = s.text(std::move(body), detailsBounds, true);
            s.preflightDetails(details);
            auto caption = details.caption.message.text;
            s.page->details = std::move(details);
            s.details->caption.swap(caption);
        }
    } catch (const std::exception &why) {
        s.failure(why);
    }
}
void SoftwareMarketPage::draw() {
    if (_state->current()) _state->preflight(*_state->page);
}
bool SoftwareMarketPage::animating() const { return _state->reveal && _state->reveal->active(); }
bool SoftwareMarketPage::takeMenuRequest() { return std::exchange(_state->returning, false); }
std::optional<std::string> SoftwareMarketPage::takeError() { return std::exchange(_state->error, {}); }
std::vector<SoundCommand> SoftwareMarketPage::takeSoundCommands() { return _state->sounds.take(); }
std::vector<std::shared_ptr<Button>> SoftwareMarketPage::registrations() const {
    auto result = _state->controls.registrations();
    const auto &scroll = _state->scroll->registrations();
    result.insert(result.end(), scroll.begin(), scroll.end());
    return result;
}
} // namespace HackerElite
