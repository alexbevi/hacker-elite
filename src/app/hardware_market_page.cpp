// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/hardware_market_page.h"
#include "ui/button_background.h"
#include "ui/public_server_controls.h"
#include "ui/remote_text.h"
#include <array>
#include <utility>

namespace HackerElite {
namespace {
constexpr SDL_Rect titleBounds{26, 88, 480, 32};
constexpr SDL_Rect feedbackBounds{26, 487, 550, 42};
constexpr SDL_Rect orderBounds{26, 540, 150, 26};
constexpr SDL_Rect listBackBounds{192, 540, 150, 26};
constexpr std::string_view prefix = "org.hackerelite.base:hardware.market.";

struct Category {
    std::string_view id;
    std::optional<HardwareKind> kind;
};
constexpr std::array categories{
    Category{"cpu", HardwareKind::Cpu},
    Category{"memory", HardwareKind::Memory},
    Category{"modem", HardwareKind::Modem},
    Category{"security", std::nullopt},
};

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
struct HardwareMarketPage::State : std::enable_shared_from_this<State> {
    struct Control {
        std::shared_ptr<Button> button;
        RemoteText label;
        std::optional<HardwareOrder> offer;
    };
    struct View {
        PublicServerControls controls;
        const Category *category;
        RemoteText title;
        std::vector<Control> buttons;
        std::optional<HardwareOrder> selected;
        std::optional<RemoteText> feedback;

        View(const CatalogLoginData &shared, ButtonManager &buttons, MessageBox &messages, const Category *category,
             RemoteText title)
            : controls(shared.data, shared.content->catalogs(), shared.assets->fonts, shared.locale, shared.localized,
                       {&buttons, &messages}),
              category(category), title(std::move(title)) {}
    };
    const CatalogLoginData &shared;
    GameSession &session;
    ButtonManager &buttons;
    MessageBox &messages;
    ButtonBackgrounds backgrounds;
    RemoteTextPainter painter;
    std::function<void(SessionHardwarePurchase &)> publish;
    const std::uint64_t revision;
    RemotePrincipal principal;
    std::unique_ptr<View> view;
    std::optional<std::string> error;
    bool returning = false;

    State(SDL_Renderer &renderer, const CatalogLoginData &data, ButtonManager &manager, MessageBox &messages,
          GameSession &game, std::function<void(SessionHardwarePurchase &)> publication)
        : shared(data), session(game), buttons(manager), messages(messages), backgrounds(renderer, data.assets->theme),
          painter(renderer, data.assets->fonts, data.assets->theme), publish(std::move(publication)),
          revision(game.revision()) {
        if (!publish || !game.hasHardwareMarketAccess(*shared.content) || !game.remotePrincipal())
            throw std::logic_error("Hardware market requires current Internal Services access");
        principal = *game.remotePrincipal();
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

    void control(View &next, std::string id, const CatalogSelection &label, SDL_Rect bounds,
                 std::function<void(State &)> click, std::optional<HardwareOrder> offer = {}) {
        auto prepared = text(label, RemoteTextStyle::Button, bounds);
        auto button = next.controls.add(std::move(id), bounds);
        button->caption = label.message.text;
        button->on(PointerAction::Up, [weak = weak_from_this(), click = std::move(click)](Button &button) {
            if (auto state = weak.lock(); state && state->current() && state->buttons.get(button.id()).get() == &button)
                click(*state);
        });
        next.buttons.push_back({std::move(button), std::move(prepared), offer});
    }

    void replace(const Category *category) {
        const auto old = view ? std::span<const std::shared_ptr<Button>>(view->controls.registrations())
                              : std::span<const std::shared_ptr<Button>>{};
        ButtonManager::Replacement replacement(buttons, old);
        const auto heading = caption(category ? "ui." + std::string(category->id) : "ui.title");
        auto next = std::make_unique<View>(shared, buttons, messages, category,
            text(heading, RemoteTextStyle::Title, titleBounds));
        if (!category) {
            prepareSelector(*next);
        } else {
            if (category->kind) prepareOffers(*next, *category);
            else next->feedback = text(caption("ui.security.unavailable"), RemoteTextStyle::Text, {26, 150, 450, 42});
            control(*next, "hardware_market_back", caption("ui.categories"), listBackBounds,
                    [](State &state) { state.back(); });
        }
        view = std::move(next);
        replacement.commit(ButtonManager::Replacement::Interaction::Retain);
    }

    void prepareSelector(View &next) {
        int y = 144;
        for (const auto &category : categories) {
            const std::string id(category.id);
            control(next, "hardware_market_category_" + id, caption("ui." + id), {26, y, 272, 34},
                    [category = &category](State &state) { state.open(category); });
            y += 44;
        }
        control(next, "hardware_market_menu", caption("ui.menu"), {26, y + 12, 150, 26},
                [](State &state) { state.back(); });
    }

    void prepareOffers(View &next, const Category &category) {
        const auto offers = hardwareOffers(*shared.content);
        int y = 138;
        for (const auto &offer : offers) {
            if (offer.kind != *category.kind) continue;
            const auto item = caption(category.id, {{"amount", std::int64_t(offer.amount)}});
            const auto label = caption("ui.offer", {{"item", item.message.text}, {"price", std::int64_t(offer.price)}});
            control(next, "hardware_market_" + std::string(category.id) + "_" + std::to_string(offer.amount),
                    label, {26, y, 332, 18}, [offer](State &state) {
                        state.view->selected = offer;
                        state.view->feedback.reset();
                    }, offer);
            y += 20;
        }
        if (next.buttons.empty()) {
            next.feedback = text(caption("ui.empty"), RemoteTextStyle::Text, {26, 150, 450, 42});
            return;
        }
        control(next, "hardware_market_order", caption("ui.order"), orderBounds,
                [](State &state) { state.order(); });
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
        if (!view->selected || error) return;
        const auto &offer = *view->selected;
        try {
            auto purchase = session.prepareHardwarePurchase(offer.kind, offer.amount, *shared.content);
            auto message = text(caption(outcomeKey(purchase.outcome())), RemoteTextStyle::Text, feedbackBounds);
            publish(purchase);
            view->feedback = std::move(message);
        } catch (const std::exception &why) {
            error = why.what();
        }
    }
};

HardwareMarketPage::HardwareMarketPage(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons,
        MessageBox &messages, GameSession &session, std::function<void(SessionHardwarePurchase &)> publish)
    : _state(std::make_shared<State>(renderer, shared, buttons, messages, session, std::move(publish))) {
    _state->replace(nullptr);
}
bool HardwareMarketPage::event(const SDL_Event &event) {
    if (event.type != SDL_EVENT_KEY_DOWN || event.key.repeat || event.key.key != SDLK_ESCAPE || !_state->current())
        return false;
    _state->back();
    return true;
}
void HardwareMarketPage::draw() {
    auto &s = *_state;
    const auto &view = *s.view;
    s.painter.draw(view.title);
    for (const auto &[button, label, offer] : view.buttons) {
        const bool selected = offer && offer == view.selected;
        s.backgrounds.button(button->bounds, selected ? ButtonState::Highlighted : s.buttons.state(button));
        s.painter.draw(label, button->id() == "hardware_market_order" && !view.selected ? 128 : 255);
    }
    if (view.feedback) s.painter.draw(*view.feedback);
}
bool HardwareMarketPage::takeMenuRequest() { return std::exchange(_state->returning, false); }
std::optional<std::string> HardwareMarketPage::takeError() { return std::exchange(_state->error, {}); }
const std::vector<std::shared_ptr<Button>> &HardwareMarketPage::registrations() const {
    return _state->view->controls.registrations();
}
} // namespace HackerElite
