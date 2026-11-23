// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/hardware_market_page.h"
#include "game/player_financial.h"
#include "ui/button_background.h"
#include "ui/caption_reveal.h"
#include "ui/public_server_controls.h"
#include "ui/remote_text.h"
#include <algorithm>
#include <array>
#include <utility>

namespace HackerElite {
namespace {
constexpr int rowCount = 12;
constexpr int firstRowY = 50;
constexpr int rowPitch = 20;
constexpr int rowHeight = 17;
constexpr SDL_Rect nameHeader{20, 30, 330, 15};
constexpr SDL_Rect costHeader{354, 30, 72, 15};
constexpr int listWidth = costHeader.x + costHeader.w - nameHeader.x;
constexpr SDL_Rect detailsBounds{nameHeader.x, firstRowY + rowCount * rowPitch, nameHeader.w, 110};
constexpr SDL_Rect orderBounds{360, detailsBounds.y, 88, 18};
constexpr SDL_Rect listBackBounds{orderBounds.x, detailsBounds.y + detailsBounds.h - orderBounds.h, 88, 18};
constexpr SDL_Rect upBounds{430, firstRowY, 18, 16};
constexpr SDL_Rect downBounds{upBounds.x, detailsBounds.y - 21, upBounds.w, upBounds.h};
constexpr SDL_Rect scrollTrack{upBounds.x, firstRowY + 18, upBounds.w, downBounds.y - firstRowY - 20};
constexpr std::uint32_t detailsDuration = 2000;
constexpr std::string_view prefix = "org.hackerelite.base:hardware.market.";

struct Category {
    std::string_view id;
    HardwareKind kind;
    SDL_Rect icon;
};
constexpr std::array categories{
    Category{"cpu", HardwareKind::Cpu, {80, 180, 32, 32}},
    Category{"memory", HardwareKind::Memory, {280, 180, 32, 32}},
    Category{"modem", HardwareKind::Modem, {80, 230, 32, 32}},
    Category{"security", HardwareKind::Security, {280, 230, 32, 32}},
};
constexpr SDL_Rect selectorBackBounds{280, 320, 32, 32};

std::string_view outcomeKey(HardwarePurchaseOutcome outcome) {
    switch (outcome) {
    case HardwarePurchaseOutcome::Ordered: return "ui.ordered";
    case HardwarePurchaseOutcome::Credits: return "ui.credits";
    case HardwarePurchaseOutcome::Capacity: return "ui.capacity";
    case HardwarePurchaseOutcome::Denied: return "ui.denied";
    case HardwarePurchaseOutcome::SecuritySlot: return "ui.security.slot";
    case HardwarePurchaseOutcome::DriverSpace: return "ui.security.driver-space";
    }
    throw std::logic_error("Unknown hardware order result");
}
}
struct HardwareMarketPage::State : std::enable_shared_from_this<State> {
    using IconImages = std::array<std::unique_ptr<ImageTexture>, 3>;

    struct Control {
        std::shared_ptr<Button> button;
        RemoteText label;
    };
    struct SelectorOption {
        std::shared_ptr<Button> icon;
        RemoteText label;
        const IconImages &images;
    };
    struct Row {
        std::shared_ptr<Button> button;
        HardwareOrder offer;
        RemoteText name, cost;
    };
    struct Rows {
        PublicServerControls controls;
        std::vector<Row> visible;
        Rows(const CatalogLoginData &shared, ButtonManager &buttons, MessageBox &messages)
            : controls(shared.data, shared.content->catalogs(), shared.assets->fonts, shared.locale, shared.localized,
                       {&buttons, &messages}) {}
    };
    struct Sales {
        std::array<RemoteText, 2> headers;
        std::shared_ptr<Button> up, down;
        std::shared_ptr<Button> detailsControl;
        std::unique_ptr<Rows> rows;
        std::vector<HardwareOrder> offers;
        std::optional<HardwareOrder> selected;
        std::optional<RemoteText> details;
        std::optional<CatalogSelection> target;
        CaptionReveal reveal;
        std::optional<SessionFinancialWorld> financial;
        std::int32_t accountBalance = 0, balance = 0;
        int offset = 0;

        Sales(const IcuData &icu, std::array<RemoteText, 2> headings)
            : headers(std::move(headings)), reveal(icu) {}
    };
    struct View {
        PublicServerControls controls;
        const Category *category;
        std::vector<SelectorOption> options;
        std::vector<Control> buttons;
        std::unique_ptr<Sales> sales;

        View(const CatalogLoginData &shared, ButtonManager &buttons, MessageBox &messages, const Category *category)
            : controls(shared.data, shared.content->catalogs(), shared.assets->fonts, shared.locale, shared.localized,
                       {&buttons, &messages}),
              category(category) {}
    };
    SDL_Renderer &renderer;
    const CatalogLoginData &shared;
    GameSession &session;
    ButtonManager &buttons;
    MessageBox &messages;
    ButtonBackgrounds backgrounds;
    RemoteTextPainter painter;
    std::function<void(SessionHardwarePurchase &)> publish;
    const std::uint64_t revision;
    RemotePrincipal principal;
    std::array<IconImages, categories.size()> categoryImages;
    IconImages exitImages;
    std::unique_ptr<View> view;
    std::optional<std::string> error;
    bool returning = false;
    std::uint32_t now = 0;

    State(SDL_Renderer &renderer, const CatalogLoginData &data, ButtonManager &manager, MessageBox &messages,
          GameSession &game, std::function<void(SessionHardwarePurchase &)> publication)
        : renderer(renderer), shared(data), session(game), buttons(manager), messages(messages),
          backgrounds(renderer, data.assets->theme),
          painter(renderer, data.assets->fonts, data.assets->theme), publish(std::move(publication)),
          revision(game.revision()) {
        if (!publish || !game.hasHardwareMarketAccess(*shared.content) || !game.remotePrincipal())
            throw std::logic_error("Hardware market requires current Internal Services access");
        principal = *game.remotePrincipal();
        if (!shared.resources) throw std::logic_error("Hardware selector requires the selected resources");
        for (std::size_t i = 0; i < categories.size(); ++i)
            categoryImages[i] = loadIcon(categories[i].id);
        exitImages = loadIcon("exit");
    }

    IconImages loadIcon(std::string_view asset) {
        constexpr std::array suffixes{".tif", "_h.tif", "_c.tif"};
        IconImages appearances;
        for (std::size_t i = 0; i < appearances.size(); ++i) {
            const auto path = "graphics/upgrades/" + std::string(asset) + suffixes[i];
            appearances[i] = std::make_unique<ImageTexture>(renderer, decodeTiff(shared.resources->read(path), path));
        }
        return appearances;
    }

    bool current() const {
        const auto *access = session.remotePrincipal();
        return session.revision() == revision && access && *access == principal;
    }

    CatalogSelection caption(std::string_view key, const MessageArguments &args = {}) const {
        const auto id = std::string(prefix) + std::string(key);
        const auto &catalog = shared.content->catalogs();
        return args.empty() ? catalog.lookup(shared.locale, id) : catalog.format(shared.locale, id, args);
    }

    RemoteText text(const CatalogSelection &label, RemoteTextStyle style, SDL_Rect bounds) const {
        return prepareRemoteText(shared.data, shared.assets->fonts, label, style, bounds,
                                 !shared.localized && label.provider == "org.hackerelite.base" && shared.locale == "en");
    }

    void onClick(Button &button, std::function<void(State &)> click) {
        button.on(PointerAction::Up, [weak = weak_from_this(), click = std::move(click)](Button &button) {
            if (auto state = weak.lock(); state && state->current() && state->buttons.get(button.id()).get() == &button)
                click(*state);
        });
    }

    void onHover(Button &button) {
        button.on(PointerAction::Move, [weak = weak_from_this()](Button &button) {
            if (auto state = weak.lock(); state && state->current()) {
                auto active = state->buttons.get(button.id());
                if (active.get() == &button) state->buttons.hover(active, state->now);
            }
        });
    }

    void control(View &next, std::string id, std::string_view key, SDL_Rect bounds,
                 std::function<void(State &)> click) {
        const auto label = caption(key);
        auto prepared = text(label, RemoteTextStyle::Button, bounds);
        auto tooltip = caption(std::string(key) + ".tooltip").message.text;
        buttons.validateTooltip(tooltip);
        auto button = next.controls.add(std::move(id), bounds);
        button->caption = label.message.text;
        button->tooltip = std::move(tooltip);
        onHover(*button);
        onClick(*button, std::move(click));
        next.buttons.push_back({std::move(button), std::move(prepared)});
    }

    std::vector<std::shared_ptr<Button>> registrations() const {
        if (!view) return {};
        auto result = view->controls.registrations();
        if (view->sales && view->sales->rows) {
            const auto &rows = view->sales->rows->controls.registrations();
            result.insert(result.end(), rows.begin(), rows.end());
        }
        return result;
    }

    void replace(const Category *category) {
        const auto old = registrations();
        ButtonManager::Replacement replacement(buttons, old);
        auto next = std::make_unique<View>(shared, buttons, messages, category);
        if (!category) {
            prepareSelector(*next);
        } else {
            prepareMarket(*next, *category);
            control(*next, "hardware_market_back", "ui.categories", listBackBounds,
                    [](State &state) { state.back(); });
        }
        view = std::move(next);
        replacement.commit(ButtonManager::Replacement::Interaction::Retain);
    }

    void addSelectorOption(View &next, const std::string &id, const std::string &key, SDL_Rect bounds,
                           const IconImages &images, std::function<void(State &)> click) {
        const SDL_Rect labelBounds{bounds.x + bounds.w + 10, bounds.y, 146, 24};
        auto label = text(caption(key), RemoteTextStyle::ClippedTitle, labelBounds);
        auto captionControl = next.controls.add(id + "_caption", labelBounds);
        captionControl->caption = label.text;
        captionControl->on(PointerAction::Down, {});
        captionControl->on(PointerAction::Move, {});

        auto icon = next.controls.add(id, bounds);
        icon->tooltip = caption(key + ".tooltip").message.text;
        buttons.validateTooltip(icon->tooltip);
        onClick(*icon, std::move(click));
        onHover(*icon);
        next.options.push_back({std::move(icon), std::move(label), images});
    }

    void prepareSelector(View &next) {
        for (std::size_t i = 0; i < categories.size(); ++i) {
            const auto *category = &categories[i];
            const std::string id(category->id);
            addSelectorOption(next, "hardware_market_category_" + id, "ui." + id, category->icon, categoryImages[i],
                              [category](State &state) { state.open(category); });
        }
        addSelectorOption(next, "hardware_market_menu", "ui.menu", selectorBackBounds, exitImages,
                          [](State &state) { state.back(); });
    }

    void refreshBalance(Sales &sales) {
        const auto &state = *session.state();
        if (state.account.balance == sales.accountBalance && state.financial == sales.financial) return;
        const auto balance = state.financial ? playerBalance(*shared.content, state) : state.account.balance;
        sales.financial = state.financial;
        sales.accountBalance = state.account.balance;
        sales.balance = balance;
    }

    void showDetails(Sales &sales, const CatalogSelection &caption) {
        auto content = text(caption, RemoteTextStyle::Body, detailsBounds);
        auto visible = content.text;
        sales.details = std::move(content);
        sales.detailsControl->caption.swap(visible);
    }

    std::unique_ptr<Rows> makeRows(const Sales &sales, std::string_view category, int offset) {
        auto rows = std::make_unique<Rows>(shared, buttons, messages);
        const auto tooltip = caption("ui.details.tooltip").message.text;
        buttons.validateTooltip(tooltip);
        for (int i = 0; i < rowCount && i + offset < static_cast<int>(sales.offers.size()); ++i) {
            const auto offer = sales.offers[i + offset];
            const auto item = caption(category, {{"amount", std::int64_t(offer.amount)}});
            const auto cost = caption("ui.price", {{"price", std::int64_t(offer.price)}});
            const int y = firstRowY + i * rowPitch;
            auto button = rows->controls.add("hardware_market_" + std::string(category) + "_" +
                                             std::to_string(offer.amount), {nameHeader.x, y, listWidth, rowHeight});
            button->caption = item.message.text + "  " + cost.message.text;
            button->tooltip = tooltip;
            onHover(*button);
            onClick(*button, [offer](State &state) { state.select(offer); });
            rows->visible.push_back({std::move(button), offer,
                text(item, RemoteTextStyle::ClippedText, {nameHeader.x, y, nameHeader.w, rowHeight}),
                text(cost, RemoteTextStyle::ClippedText, {costHeader.x - 5, y, costHeader.w + 5, rowHeight})});
        }
        return rows;
    }

    void prepareMarket(View &next, const Category &category) {
        next.sales = std::make_unique<Sales>(shared.data, std::array{
            text(caption("ui.name"), RemoteTextStyle::Button, nameHeader),
            text(caption("ui.cost"), RemoteTextStyle::Button, costHeader)});
        auto &sales = *next.sales;
        sales.up = next.controls.add("hardware_market_scroll_up", upBounds);
        sales.down = next.controls.add("hardware_market_scroll_down", downBounds);
        sales.up->tooltip = caption("ui.scroll.up").message.text;
        sales.down->tooltip = caption("ui.scroll.down").message.text;
        buttons.validateTooltip(sales.up->tooltip);
        buttons.validateTooltip(sales.down->tooltip);
        onClick(*sales.up, [](State &state) { state.scroll(-1); });
        onClick(*sales.down, [](State &state) { state.scroll(1); });
        sales.detailsControl = next.controls.add("hardware_market_details", detailsBounds);
        for (const auto &offer : hardwareOffers(*shared.content))
            if (offer.kind == category.kind) sales.offers.push_back(offer);
        if (sales.offers.empty()) {
            showDetails(sales, caption("ui.empty"));
            return;
        }
        refreshBalance(sales);
        sales.rows = makeRows(sales, category.id, 0);
        control(next, "hardware_market_order", "ui.order", orderBounds,
                [](State &state) { state.order(); });
    }

    void scroll(int step) {
        auto &sales = *view->sales;
        const int offset = std::clamp(sales.offset + step, 0, std::max(0, static_cast<int>(sales.offers.size()) - rowCount));
        if (sales.offset == offset) return;
        try {
            ButtonManager::Replacement replacement(buttons, sales.rows->controls.registrations());
            auto rows = makeRows(sales, view->category->id, offset);
            sales.rows = std::move(rows);
            sales.offset = offset;
            replacement.commit(ButtonManager::Replacement::Interaction::Retain);
        } catch (const std::exception &why) {
            error = why.what();
        }
    }

    void select(const HardwareOrder &offer) {
        auto &sales = *view->sales;
        try {
            const auto category = view->category->id;
            const auto amount = std::int64_t(offer.amount);
            auto item = caption(category, {{"amount", amount}});
            MessageArguments arguments{{"item", std::move(item.message.text)}};
            if (offer.kind == HardwareKind::Memory)
                arguments.emplace("amount", amount);
            else
                arguments.emplace("model", std::to_string(amount));
            auto details = caption("ui.details." + std::string(category), arguments);
            (void)text(details, RemoteTextStyle::Body, detailsBounds);
            CaptionReveal reveal(shared.data, sales.details ? sales.details->text : "");
            reveal.start(details.message.text, now, detailsDuration);
            sales.reveal = std::move(reveal);
            sales.target = std::move(details);
            sales.selected = offer;
        } catch (const std::exception &why) {
            error = why.what();
        }
    }

    void open(const Category *category) {
        try {
            replace(category);
        } catch (const std::exception &why) {
            error = why.what();
        }
    }

    void back() {
        if (view->category) open(nullptr);
        else returning = true;
    }

    void order() {
        auto &sales = *view->sales;
        if (!sales.selected || error) return;
        const auto &offer = *sales.selected;
        try {
            auto purchase = session.prepareHardwarePurchase(offer.kind, offer.amount, *shared.content);
            auto message = text(caption(outcomeKey(purchase.outcome())), RemoteTextStyle::Body, detailsBounds);
            auto visible = message.text;
            publish(purchase);
            sales.reveal.cancel();
            sales.details = std::move(message);
            sales.detailsControl->caption.swap(visible);
        } catch (const std::exception &why) {
            error = why.what();
        }
    }

    void update() {
        if (!current() || !view->sales) return;
        auto &sales = *view->sales;
        try {
            if (sales.rows) refreshBalance(sales);
            if (sales.reveal.active()) {
                sales.reveal.update(now);
                if (sales.reveal.text() == sales.detailsControl->caption) return;
                auto caption = *sales.target;
                caption.message.text = sales.reveal.text();
                showDetails(sales, caption);
            }
        } catch (const std::exception &why) {
            error = why.what();
            sales.reveal.cancel();
        }
    }

    void background(SDL_Rect bounds, ButtonState state) {
        if (!SDL_SetRenderClipRect(&renderer, nullptr)) throw std::runtime_error(SDL_GetError());
        backgrounds.button(bounds, state);
    }

    void border(SDL_Rect bounds, std::string_view key) {
        const auto color = shared.assets->theme.color(key).rgb();
        const SDL_FRect area{float(bounds.x), float(bounds.y), float(bounds.w), float(bounds.h)};
        if (!SDL_SetRenderDrawColor(&renderer, color.r, color.g, color.b, 255) || !SDL_RenderRect(&renderer, &area))
            throw std::runtime_error(SDL_GetError());
    }

    void drawOption(const SelectorOption &option) {
        const auto bounds = option.icon->bounds;
        const auto state = buttons.state(option.icon);
        if (!SDL_SetRenderClipRect(&renderer, nullptr)) throw std::runtime_error(SDL_GetError());
        if (state == ButtonState::Normal)
            backgrounds.panel(bounds);
        else
            backgrounds.button(bounds, state);
        constexpr int inset = 2;
        option.images[static_cast<std::size_t>(state)]->draw(bounds.x + inset, bounds.y + inset,
            bounds.w - 2 * inset, bounds.h - 2 * inset, ImageDrawMode::Opaque);
        border(bounds, state == ButtonState::Normal ? "PanelBorder" : "PanelHighlightBorder");
        painter.draw(option.label);
    }

    void drawArrow(const std::shared_ptr<Button> &arrow, bool up) {
        const auto bounds = arrow->bounds;
        background(bounds, buttons.state(arrow));
        const auto color = shared.assets->theme.color("PanelBorder").rgb();
        const float x = bounds.x + bounds.w / 2.f;
        const float y = bounds.y + bounds.h / 2.f;
        const float rise = up ? 3.f : -3.f;
        const SDL_FPoint chevron[]{{x - 4.f, y + rise}, {x, y - rise}, {x + 4.f, y + rise}};
        if (!SDL_SetRenderDrawColor(&renderer, color.r, color.g, color.b, 255) || !SDL_RenderLines(&renderer, chevron, 3))
            throw std::runtime_error(SDL_GetError());
    }

    void drawMarket(const Sales &sales) {
        for (const auto &header : sales.headers) {
            background(header.bounds, ButtonState::Normal);
            painter.draw(header);
        }
        if (sales.rows) for (const auto &row : sales.rows->visible) {
            const bool selected = sales.selected == row.offer;
            const auto state = selected ? ButtonState::Highlighted : buttons.state(row.button);
            if (state != ButtonState::Normal) background(row.button->bounds, state);
            const auto opacity = sales.balance < row.offer.price ? 128 : 255;
            painter.draw(row.name, opacity);
            painter.draw(row.cost, opacity);
        }
        if (!SDL_SetRenderClipRect(&renderer, nullptr)) throw std::runtime_error(SDL_GetError());
        backgrounds.panel(detailsBounds);
        border(detailsBounds, "PanelBorder");
        if (sales.details) painter.draw(*sales.details);
        drawArrow(sales.up, true);
        backgrounds.panel(scrollTrack);
        border(scrollTrack, "PanelBorder");
        drawArrow(sales.down, false);
    }

};

HardwareMarketPage::HardwareMarketPage(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons,
        MessageBox &messages, GameSession &session, std::function<void(SessionHardwarePurchase &)> publish)
    : _state(std::make_shared<State>(renderer, shared, buttons, messages, session, std::move(publish))) {
    _state->replace(nullptr);
}
bool HardwareMarketPage::event(const SDL_Event &event, std::uint32_t now) {
    _state->now = now;
    if (event.type != SDL_EVENT_KEY_DOWN || event.key.repeat || event.key.key != SDLK_ESCAPE || !_state->current())
        return false;
    _state->back();
    return true;
}
void HardwareMarketPage::update(std::uint32_t now) {
    _state->now = now;
    _state->update();
}
void HardwareMarketPage::draw() {
    auto &s = *_state;
    const auto &view = *s.view;
    for (const auto &option : view.options) s.drawOption(option);
    if (view.sales) s.drawMarket(*view.sales);
    for (const auto &control : view.buttons) {
        s.background(control.button->bounds, s.buttons.state(control.button));
        s.painter.draw(control.label);
    }
    if (!SDL_SetRenderClipRect(&s.renderer, nullptr)) throw std::runtime_error(SDL_GetError());
}
bool HardwareMarketPage::animating() const { return _state->view->sales && _state->view->sales->reveal.active(); }
bool HardwareMarketPage::takeMenuRequest() { return std::exchange(_state->returning, false); }
std::optional<std::string> HardwareMarketPage::takeError() { return std::exchange(_state->error, {}); }
std::vector<std::shared_ptr<Button>> HardwareMarketPage::registrations() const { return _state->registrations(); }
} // namespace HackerElite
