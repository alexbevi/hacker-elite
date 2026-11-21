// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/hardware_market_page.h"
#include "ui/button_background.h"
#include "ui/public_server_controls.h"
#include "ui/remote_text.h"
#include <utility>

namespace HackerElite {
namespace {
constexpr SDL_Rect feedbackBounds{26, 487, 580, 30};
constexpr SDL_Rect orderBounds{26, 532, 150, 22};
constexpr SDL_Rect menuBounds{193, 532, 150, 22};
constexpr int listY = 160, rowHeight = 20, columnWidth = 194;
constexpr std::string_view prefix = "org.hackerelite.base:hardware.market.";

std::string_view outcomeKey(HardwarePurchaseOutcome outcome) {
    switch (outcome) {
    case HardwarePurchaseOutcome::Ordered: return "ui.ordered";
    case HardwarePurchaseOutcome::Credits: return "ui.credits";
    case HardwarePurchaseOutcome::Capacity: return "ui.capacity";
    case HardwarePurchaseOutcome::Denied: return "ui.denied";
    }
    throw std::logic_error("Unknown hardware order result");
}
}
struct HardwareMarketPage::State {
    struct Row {
        HardwareOrder offer;
        std::shared_ptr<Button> button;
        RemoteText text;
    };
    const CatalogLoginData &shared;
    GameSession &session;
    ButtonManager &buttons;
    PublicServerControls controls;
    ButtonBackgrounds backgrounds;
    RemoteTextPainter painter;
    std::function<void(SessionHardwarePurchase &)> publish;
    std::vector<RemoteText> labels;
    std::vector<Row> rows;
    std::vector<std::pair<std::shared_ptr<Button>, RemoteText>> actions;
    const std::uint64_t revision;
    std::optional<RemotePrincipal> principal;
    std::optional<std::size_t> selected;
    std::optional<RemoteText> feedback;
    std::optional<std::string> error;
    bool returning = false;

    State(SDL_Renderer &renderer, const CatalogLoginData &data, ButtonManager &manager, MessageBox &messages,
          GameSession &game, std::function<void(SessionHardwarePurchase &)> publication)
        : shared(data), session(game), buttons(manager),
          controls(data.data, data.content->catalogs(), data.assets->fonts, data.locale, data.localized, {&manager, &messages}),
          backgrounds(renderer, data.assets->theme), painter(renderer, data.assets->fonts, data.assets->theme),
          publish(std::move(publication)), revision(game.revision()) {
        if (!publish || !game.hasHardwareMarketAccess(*shared.content) || !game.remotePrincipal())
            throw std::logic_error("Hardware market requires current Internal Services access");
        principal = *game.remotePrincipal();
    }

    bool current() const {
        const auto *access = session.remotePrincipal();
        return session.revision() == revision && access && *access == *principal;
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

    void prepare(const std::weak_ptr<State> &weak) {
        const auto offers = hardwareOffers(*shared.content);
        labels.push_back(text(caption("ui.title"), RemoteTextStyle::Title, {26, 88, 580, 32}));
        int x = 26;
        for (const auto kind : {HardwareKind::Cpu, HardwareKind::Memory, HardwareKind::Modem}) {
            const std::string category(hardwareKindName(kind));
            labels.push_back(text(caption("ui." + category), RemoteTextStyle::Subtitle, {x, 132, columnWidth, 20}));
            int y = listY;
            for (const auto &offer : offers) {
                if (offer.kind != kind) continue;
                const auto item = caption(category, {{"amount", std::int64_t(offer.amount)}});
                const auto label = caption("ui.offer", {{"item", item.message.text}, {"price", std::int64_t(offer.price)}});
                const SDL_Rect bounds{x, y, columnWidth - 7, rowHeight - 2};
                auto button = controls.add("hardware_market_" + category + "_" + std::to_string(offer.amount), bounds);
                button->caption = label.message.text;
                const auto index = rows.size();
                button->on(PointerAction::Up, [weak, index](Button &button) {
                    if (auto s = weak.lock(); s && s->current() && s->buttons.get(button.id()).get() == &button) {
                        s->selected = index;
                        s->feedback.reset();
                    }
                });
                rows.push_back({offer, std::move(button), text(label, RemoteTextStyle::Button, bounds)});
                y += rowHeight;
            }
            x += columnWidth;
        }
        auto order = action("hardware_market_order", "ui.order", orderBounds);
        order->on(PointerAction::Up, [weak](Button &button) {
            if (auto s = weak.lock(); s && s->current() && s->buttons.get(button.id()).get() == &button)
                s->order();
        });
        auto menu = action("hardware_market_menu", "ui.menu", menuBounds);
        menu->on(PointerAction::Up, [weak](Button &button) {
            if (auto s = weak.lock(); s && s->current() && s->buttons.get(button.id()).get() == &button)
                s->returning = true;
        });
    }

    std::shared_ptr<Button> action(std::string id, std::string_view key, SDL_Rect bounds) {
        const auto label = caption(key);
        auto button = controls.add(std::move(id), bounds);
        button->caption = label.message.text;
        actions.emplace_back(button, text(label, RemoteTextStyle::Button, bounds));
        return button;
    }

    void order() {
        if (!selected || error) return;
        const auto &offer = rows[*selected].offer;
        try {
            auto purchase = session.prepareHardwarePurchase(offer.kind, offer.amount, *shared.content);
            auto message = text(caption(outcomeKey(purchase.outcome())), RemoteTextStyle::Text, feedbackBounds);
            publish(purchase);
            feedback = std::move(message);
        } catch (const std::exception &why) {
            error = why.what();
        }
    }
};

HardwareMarketPage::HardwareMarketPage(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons,
        MessageBox &messages, GameSession &session, std::function<void(SessionHardwarePurchase &)> publish)
    : _state(std::make_shared<State>(renderer, shared, buttons, messages, session, std::move(publish))) {
    _state->prepare(_state);
}
bool HardwareMarketPage::event(const SDL_Event &event) {
    if (event.type != SDL_EVENT_KEY_DOWN || event.key.repeat || event.key.key != SDLK_ESCAPE || !_state->current())
        return false;
    _state->returning = true;
    return true;
}
void HardwareMarketPage::draw() {
    auto &s = *_state;
    for (const auto &label : s.labels) s.painter.draw(label);
    for (std::size_t i = 0; i < s.rows.size(); ++i) {
        const auto &row = s.rows[i];
        s.backgrounds.button(row.button->bounds, s.selected == i ? ButtonState::Highlighted : s.buttons.state(row.button));
        s.painter.draw(row.text);
    }
    for (const auto &[button, label] : s.actions) {
        s.backgrounds.button(button->bounds, s.buttons.state(button));
        s.painter.draw(label, button->id() == "hardware_market_order" && !s.selected ? 128 : 255);
    }
    if (s.feedback) s.painter.draw(*s.feedback);
}
bool HardwareMarketPage::takeMenuRequest() { return std::exchange(_state->returning, false); }
std::optional<std::string> HardwareMarketPage::takeError() { return std::exchange(_state->error, {}); }
const std::vector<std::shared_ptr<Button>> &HardwareMarketPage::registrations() const {
    return _state->controls.registrations();
}
} // namespace HackerElite
