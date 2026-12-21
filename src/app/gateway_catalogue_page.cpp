// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/gateway_catalogue_page.h"
#include "game/gateway_catalogue.h"
#include "game/player_financial.h"
#include "i18n/utf8.h"
#include "ui/caption_reveal.h"
#include "ui/legacy_text.h"
#include "ui/public_server_controls.h"
#include "ui/remote_text.h"
#include "ui/scroll_bar.h"
#include <algorithm>
#include <array>
#include <tuple>
#include <utility>

namespace HackerElite {
namespace {
constexpr std::string_view prefix = "org.hackerelite.base:gateway.catalogue.ui.";
constexpr int rowCount = 10;
// Native UI state survives closing the page and replacing the session, not process exit.
int baseOffset = 0;
void check(bool value) {
    if (!value) throw std::runtime_error(SDL_GetError());
}
bool reference(const CatalogSelection &value) {
    return (value.provider.empty() || value.provider == "org.hackerelite.base") && value.message.locale == "en" &&
           std::ranges::all_of(value.message.text, [](unsigned char c) { return c < 128; });
}
enum class Kind { Name, Price, Body, Button };
struct Cell {
    CatalogSelection caption{};
    SDL_Rect bounds{};
    Kind kind = Kind::Body;
    std::vector<std::string> lines;
    std::optional<TextBox> shaped;
};
struct Row {
    Cell name, price;
    bool dimmed;
};
struct Frame {
    std::array<std::optional<Row>, rowCount> rows;
    std::array<Cell, 3> full, shown;
    std::shared_ptr<ImageTexture> picture;
    std::vector<std::int32_t> quotes;
    std::string currentGateway;
    std::array<std::string, rowCount> rowCaptions;
    std::array<std::string, 3> detailCaptions;
    int offset = 0, selected = 0;
    std::int32_t balance = 0;
    std::optional<std::int32_t> available;
};
struct Confirmation {
    std::string definition;
    std::optional<std::int32_t> quote;
    Cell body, shown;
    std::shared_ptr<Button> bodyControl;
    std::unique_ptr<CaptionReveal> reveal;
    std::vector<std::pair<std::shared_ptr<Button>, Cell>> actions;
};
} // namespace

struct GatewayCataloguePage::State {
    SDL_Renderer *renderer;
    const CatalogLoginData *shared;
    GameSession *session;
    ButtonManager *buttons;
    MessageBox *messages;
    PublicServerControls controls;
    ButtonBackgrounds backgrounds;
    RemoteTextPainter headings;
    TextRenderer glyphs;
    std::unique_ptr<GatewayCatalogue> catalogue;
    std::vector<std::pair<CatalogSelection, CatalogSelection>> entries;
    std::weak_ptr<State> self;
    std::unique_ptr<Frame> frame;
    std::unique_ptr<Confirmation> confirmation;
    GatewayCataloguePage::Purchase purchase;
    std::array<std::unique_ptr<CaptionReveal>, 3> reveals;
    std::array<std::unique_ptr<ImageTexture>, 2> rowBackgrounds;
    std::array<std::shared_ptr<Button>, rowCount> rows;
    std::array<std::shared_ptr<Button>, 3> details;
    std::shared_ptr<Button> picture;
    std::vector<std::pair<std::shared_ptr<Button>, RemoteText>> titles;
    std::vector<std::pair<std::shared_ptr<Button>, Cell>> labels;
    std::unique_ptr<ScrollBar> scroll;
    std::unique_ptr<ScrollBarView> scrollView;
    std::vector<std::string> route;
    RemotePrincipal principal;
    AgentRegistration registration;
    std::uint64_t revision, access;
    std::uint32_t now;
    SDL_Rect rowArea{20, 140, 220, 15}, pictureArea{245, 120, 200, 140};
    std::array<SDL_Rect, 3> detailAreas{{{245, 270, 110, 30}, {355, 270, 110, 30}, {245, 315, 200, 70}}};
    int pitch = 20, quoteWidth = 0;
    bool localized, started = false, returning = false, publishing = false, failed = false;
    std::optional<std::string> error;

    State(SDL_Renderer &r, const CatalogLoginData &s, ButtonManager &b, MessageBox &m, GameSession &game,
          const GatewayDefinitions &definitions, std::uint32_t time, GatewayCataloguePage::Purchase submit)
        : renderer(&r), shared(&s), session(&game), buttons(&b), messages(&m),
          controls(s.data, s.content->catalogs(), s.assets->fonts, s.locale, s.localized, {&b, &m}),
          backgrounds(r, s.assets->theme), headings(r, s.assets->fonts, s.assets->theme),
          glyphs(r, s.assets->fonts.cascade(FontRole::Small)), purchase(std::move(submit)), revision(game.revision()),
          access(game.remoteAccessEpoch()), now(time), localized(s.localized || s.locale != "en") {
        const auto *world = game.state();
        if (!world || !world->bootComplete || !game.usesGameplay(*s.content) || !world->connected ||
            world->route.size() < 2 || !world->isInternalServices(world->route.back()) ||
            !game.permitsRemote(RemoteOperation::ExchangeGateway))
            throw std::logic_error("Gateway catalogue requires current Internal Services access");
        const auto *active = game.remotePrincipal();
        if (!active) throw std::logic_error("Gateway catalogue access was cancelled");
        principal = *active;
        route = world->route;
        registration = world->profile.registration;
        catalogue = std::make_unique<GatewayCatalogue>(*s.content, definitions);
        const auto current = catalogue->find(world->gateway.definition);
        if (!world->gateway.snapshot &&
            (!current || catalogue->definition(*current).cpus.empty() || catalogue->definition(*current).memory.empty()))
            throw std::runtime_error("Current gateway definition is missing or unusable");
        for (const auto &offer : catalogue->offers()) {
            const auto &definition = catalogue->definition(offer.definitionIndex);
            const auto caption = [&](const std::string &id, const std::string &bytes) {
                if (!id.empty()) return s.content->lookup(gatewayCatalogueTarget, s.locale, id);
                return CatalogSelection{{legacyResourceText(bytes), "en", false}, {}, {}};
            };
            auto name = caption(offer.name, definition.name);
            auto description = caption(offer.description, definition.description);
            localized = localized || !reference(name) || !reference(description);
            entries.emplace_back(std::move(name), std::move(description));
        }
        for (const auto key : {"title", "subtitle", "list.heading", "row.tooltip", "upgrade.label", "upgrade.tooltip",
                               "close.label", "close.tooltip", "accessing"})
            localized = localized || !reference(catalog(key));
        localized = localized || !reference(catalog("price", {{"cost", std::int64_t{0}}})) ||
                    !reference(catalog("stats.left", {{"cpus", std::int64_t{0}}, {"memory", std::int64_t{0}}})) ||
                    !reference(catalog("stats.right", {{"security", std::int64_t{0}}, {"bandwidth", std::int64_t{0}}}));
    }
    ~State() {
        if (confirmation) {
            buttons->remove(confirmation->bodyControl);
            for (const auto &[button, cell] : confirmation->actions) buttons->remove(button);
        }
    }
    CatalogSelection catalog(std::string_view key, const MessageArguments &arguments = {}) const {
        const auto id = std::string(prefix) + std::string(key);
        return arguments.empty() ? shared->content->catalogs().lookup(shared->locale, id)
                                 : shared->content->catalogs().format(shared->locale, id, arguments);
    }
    bool scope() const {
        const auto *world = session->state();
        const auto *active = session->remotePrincipal();
        return world && world->bootComplete && world->connected && session->revision() == revision &&
               session->remoteAccessEpoch() == access && world->route == route &&
               world->profile.registration == registration && active && *active == principal;
    }
    std::vector<std::shared_ptr<Button>> registrations() const {
        if (confirmation) {
            std::vector<std::shared_ptr<Button>> active;
            for (const auto &[button, title] : titles) active.push_back(button);
            active.push_back(confirmation->bodyControl);
            for (const auto &[button, cell] : confirmation->actions) active.push_back(button);
            return active;
        }
        auto active = controls.registrations();
        if (scroll) {
            const auto &parts = scroll->registrations();
            active.insert(active.end(), parts.begin(), parts.end());
        }
        return active;
    }
    bool current() const {
        if (!scope()) return false;
        const auto owns = [&](const auto &b) { return buttons->contains(b); };
        if (confirmation)
            return owns(confirmation->bodyControl) &&
                   std::ranges::all_of(titles, owns, &std::pair<std::shared_ptr<Button>, RemoteText>::first) &&
                   std::ranges::all_of(confirmation->actions, owns, &std::pair<std::shared_ptr<Button>, Cell>::first);
        return std::ranges::all_of(controls.registrations(), owns) &&
               (!scroll || std::ranges::all_of(scroll->registrations(), owns));
    }
    bool interactive() const { return started && !failed && current() && !messages->visible(); }
    void permitted() {
        if (!session->permitsRemote(RemoteOperation::ExchangeGateway) || !scope())
            throw std::runtime_error("Gateway catalogue permission was denied");
    }
    std::shared_ptr<Button> add(std::string id, SDL_Rect bounds) {
        auto control = controls.add(std::move(id), bounds);
        for (const auto action : {PointerAction::Move, PointerAction::Down, PointerAction::Up})
            control->on(action, {});
        return control;
    }
    void action(const std::shared_ptr<Button> &button, Button::Callback callback) {
        button->on(PointerAction::Up, std::move(callback));
        button->on(PointerAction::Down, [weak = self](Button &b) {
            if (auto s = weak.lock(); s && s->interactive()) s->buttons->press(s->buttons->get(b.id()));
        });
        button->on(PointerAction::Move, [weak = self](Button &b) {
            if (auto s = weak.lock(); s && s->interactive()) s->buttons->hover(s->buttons->get(b.id()), s->now);
        });
    }
    Cell text(CatalogSelection value, SDL_Rect bounds, Kind kind) const {
        Cell result{std::move(value), bounds, kind, {}, {}};
        const auto &fonts = shared->assets->fonts;
        const auto &caption = result.caption.message;
        if (kind != Kind::Body && caption.text.find_first_of("\r\n\f\v") != std::string::npos)
            throw std::runtime_error("Gateway labels require a single line");
        if (!localized && reference(result.caption)) {
            result.lines = kind == Kind::Body ? wrapLegacyText(caption.text, bounds.w, fonts.get(FontRole::Small))
                                              : std::vector<std::string>{caption.text};
            for (const auto &line : result.lines)
                fonts.get(FontRole::Small).layoutLegacy(line);
        } else {
            const auto region =
                kind == Kind::Body ? SDL_Rect{bounds.x + 10, bounds.y, bounds.w - 20, bounds.h} : bounds;
            result.shaped = kind == Kind::Body
                                ? prepareTextBox(shared->data, caption.text, caption.locale, "gateway.catalogue", fonts,
                                                 region, FontRole::Small, TextAlignment::Start)
                                : prepareTextLine(shared->data, caption.text, caption.locale, "gateway.catalogue",
                                                  fonts, region, FontRole::Small);
            const auto &box = *result.shaped;
            const int height = std::max(10, box.above) + box.below +
                               (box.lines.empty() ? 0 : static_cast<int>(box.lines.size() - 1) * box.lineHeight);
            if (!textFits(box) || (kind != Kind::Button && height > bounds.h))
                throw std::runtime_error("Gateway text does not fit at " + std::to_string(bounds.x) + "," +
                                         std::to_string(bounds.y) + " (" + std::to_string(bounds.w) + "x" +
                                         std::to_string(bounds.h) + ")");
        }
        return result;
    }
    Cell revealText(const Cell &full, std::string caption) const {
        auto selected = full.caption;
        selected.message.text = std::move(caption);
        auto result = text(std::move(selected), full.bounds, full.kind);
        if (result.shaped && full.shaped) {
            result.shaped->above = full.shaped->above;
            result.shaped->below = full.shaped->below;
            result.shaped->lineHeight = full.shaped->lineHeight;
        }
        return result;
    }
    void paint(const Cell &cell, Rgb color) {
        check(SDL_SetRenderClipRect(renderer, !localized && cell.kind != Kind::Body ? nullptr : &cell.bounds));
        if (!cell.shaped) {
            int y = cell.bounds.y + (cell.kind == Kind::Button ? cell.bounds.h / 2 + 2 : 10);
            for (const auto &line : cell.lines) {
                const auto width = shared->assets->fonts.get(FontRole::Small).layoutLegacy(line).width;
                const int x = cell.bounds.x + (cell.kind == Kind::Body     ? 10
                                               : cell.kind == Kind::Price  ? cell.bounds.w - width
                                               : cell.kind == Kind::Button ? (cell.bounds.w - width) / 2
                                                                           : 0);
                glyphs.drawLegacy(line, x, y, color);
                y += 15;
            }
        } else {
            const auto &box = *cell.shaped;
            int y = cell.kind == Kind::Button ? cell.bounds.y + (cell.bounds.h - box.above - box.below) / 2 + box.above
                                              : cell.bounds.y + std::max(10, box.above);
            for (const auto &line : box.lines) {
                int x = box.bounds.x - line.left;
                if (cell.kind == Kind::Price || line.rightToLeft)
                    x += box.bounds.w - (line.right - line.left);
                else if (cell.kind == Kind::Button)
                    x += (box.bounds.w - (line.right - line.left)) / 2;
                glyphs.drawShaped(line.shaped.runs, x, y, color);
                y += box.lineHeight;
            }
        }
    }
    void clear(SDL_Rect bounds) {
        const auto c = shared->assets->theme.color("Background").rgb();
        check(SDL_SetRenderDrawColor(renderer, c.r, c.g, c.b, 255));
        const SDL_FRect area{float(bounds.x), float(bounds.y), float(bounds.w), float(bounds.h)};
        check(SDL_RenderFillRect(renderer, &area));
    }
    void border(SDL_Rect bounds, Rgb color) {
        check(SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, 255));
        const SDL_FRect area{float(bounds.x), float(bounds.y), float(bounds.w), float(bounds.h)};
        check(SDL_RenderRect(renderer, &area));
    }
    void render(const Frame &value, bool full) {
        const auto &theme = shared->assets->theme;
        for (const auto &title : titles)
            headings.draw(title.second);
        for (const auto &[control, cell] : labels) {
            check(SDL_SetRenderClipRect(renderer, nullptr));
            backgrounds.button(control->bounds, buttons->state(control));
            paint(cell, theme.color("DefaultText").rgb());
        }
        for (int i = 0; i < rowCount; ++i) {
            const auto &control = rows[i];
            check(SDL_SetRenderClipRect(renderer, nullptr));
            if (!value.rows[i]) {
                clear(control->bounds);
                continue;
            }
            rowBackgrounds[(i + value.offset) & 1]->draw(control->bounds.x, control->bounds.y, ImageDrawMode::Opaque);
            if (buttons->highlighted() == control)
                border(control->bounds, theme.color("PanelHighlightBorder").rgb());
            else if (i + value.offset == value.selected)
                border(control->bounds, theme.color("PanelBorder").rgb());
            const auto color = theme.color(value.rows[i]->dimmed ? "DimmedText" : "DefaultText").rgb();
            paint(value.rows[i]->name, color);
            paint(value.rows[i]->price, color);
        }
        check(SDL_SetRenderClipRect(renderer, &pictureArea));
        clear(pictureArea);
        value.picture->draw(pictureArea.x, pictureArea.y, ImageDrawMode::Opaque);
        check(SDL_SetRenderClipRect(renderer, nullptr));
        border(pictureArea, {255, 255, 255});
        for (unsigned i = 0; i < details.size(); ++i) {
            check(SDL_SetRenderClipRect(renderer, &detailAreas[i]));
            clear(detailAreas[i]);
            paint(full ? value.full[i] : value.shown[i], theme.color("DefaultText").rgb());
            if (i == 2) border(detailAreas[i], theme.color("TextBorder").rgb());
        }
        check(SDL_SetRenderClipRect(renderer, nullptr));
        if (scrollView) scrollView->draw(*scroll);
    }
    void preflight(const Frame &value, bool full = false, const Confirmation *confirm = nullptr) {
        const bool clipped = SDL_RenderClipEnabled(renderer);
        SDL_Rect previous{};
        check(SDL_GetRenderClipRect(renderer, &previous));
        struct Clip {
            SDL_Renderer *renderer;
            bool enabled;
            SDL_Rect bounds;
            ~Clip() { SDL_SetRenderClipRect(renderer, enabled ? &bounds : nullptr); }
        } restore{renderer, clipped, previous};
        if (!confirm) {
            render(value, full);
            return;
        }
        for (const auto &[control, title] : titles) headings.draw(title);
        const auto color = shared->assets->theme.color("DefaultText").rgb();
        paint(full ? confirm->body : confirm->shown, color);
        for (const auto &[button, cell] : confirm->actions) {
            check(SDL_SetRenderClipRect(renderer, nullptr));
            backgrounds.button(button->bounds, buttons->state(button));
            paint(cell, color);
        }
    }
    std::shared_ptr<ImageTexture> thumbnail(const std::string &path) const {
        return std::make_shared<ImageTexture>(*renderer, decodeTiff(shared->resources->read(path), path));
    }
    std::int32_t balance(const SessionState &state) const {
        return state.financial && state.financial->playerAccounts ? playerBalance(*shared->content, state) :
                                                                    state.account.balance;
    }
    void rowsFor(Frame &next, const SessionState *preview = nullptr) const {
        const auto &world = preview ? *preview : *session->state();
        if (next.currentGateway != world.gateway.definition) {
            next.currentGateway = world.gateway.definition;
            next.quotes.clear();
            for (std::size_t i = 0; i < entries.size(); ++i)
                next.quotes.push_back(catalogue->quote(i, next.currentGateway, world.gateway.snapshot ? &*world.gateway.snapshot : nullptr));
        }
        if (preview || !next.available || next.balance != world.account.balance) {
            next.balance = world.account.balance;
            next.available = balance(world);
        }
        for (int i = 0; i < rowCount; ++i) {
            const int index = next.offset + i;
            next.rows[i].reset();
            next.rowCaptions[i].clear();
            if (index < 0 || index >= int(entries.size())) continue;
            const auto bounds = rows[i]->bounds;
            SDL_Rect name{bounds.x + 5, bounds.y, bounds.w - 15, bounds.h}, price = name;
            if (localized) {
                name.w -= quoteWidth + 10;
                price.x = bounds.x + bounds.w - 10 - quoteWidth;
                price.w = quoteWidth;
            }
            next.rows[i] = Row{text(entries[index].first, name, Kind::Name),
                               text(catalog("price", {{"cost", std::int64_t(next.quotes[index])}}), price, Kind::Price),
                               *next.available < next.quotes[index]};
            next.rowCaptions[i] = entries[index].first.message.text;
        }
        for (unsigned i = 0; i < details.size(); ++i)
            next.detailCaptions[i] = next.shown[i].caption.message.text;
    }
    void publish(std::unique_ptr<Frame> next) noexcept {
        frame = std::move(next);
        for (int i = 0; i < rowCount; ++i)
            rows[i]->caption.swap(frame->rowCaptions[i]);
        for (unsigned i = 0; i < details.size(); ++i)
            details[i]->caption.swap(frame->detailCaptions[i]);
    }
    void report(const std::exception &why) {
        error = why.what();
        if (!catalogue->checkActive()) failed = true;
    }
    void select(int selected, bool opening = false) {
        if (!opening && !interactive()) return;
        try {
            permitted();
            auto next = std::make_unique<Frame>(*frame);
            next->selected = selected;
            std::array<std::unique_ptr<CaptionReveal>, 3> captions;
            const bool valid = selected >= 0 && selected < int(entries.size());
            if (valid) {
                const auto &definition = catalogue->definition(catalogue->offers()[selected].definitionIndex);
                const std::array targets{
                    catalog("stats.left", {{"cpus", std::int64_t(definition.cpus.size())},
                                           {"memory", std::int64_t(definition.memory.size() * 8)}}),
                    catalog("stats.right", {{"security", std::int64_t(definition.security.size())},
                                            {"bandwidth", std::int64_t(definition.bandwidth)}}),
                    entries[selected].second};
                next->picture = thumbnail(definition.thumbnailPath());
                for (unsigned i = 0; i < details.size(); ++i) {
                    next->full[i] = text(targets[i], detailAreas[i], Kind::Body);
                    captions[i] = std::make_unique<CaptionReveal>(shared->data, frame->shown[i].caption.message.text);
                    captions[i]->start(targets[i].message.text, now,
                                       i == 2 ? 1500 : static_cast<std::uint32_t>(targets[i].message.text.size() * 50));
                    next->shown[i] = revealText(next->full[i], captions[i]->text());
                }
            }
            rowsFor(*next);
            preflight(*next, true);
            preflight(*next);
            publish(std::move(next));
            if (valid) reveals = std::move(captions);
        } catch (const std::exception &why) {
            if (opening) throw;
            report(why);
        }
    }
    void offset(int value) {
        if (publishing || !frame) return;
        if (interactive()) {
            try {
                permitted();
                auto next = std::make_unique<Frame>(*frame);
                next->offset = value;
                rowsFor(*next);
                preflight(*next);
                publish(std::move(next));
                baseOffset = value;
                return;
            } catch (const std::exception &why) {
                report(why);
            }
        }
        publishing = true;
        scroll->setIndex(frame->offset);
        publishing = false;
    }
    void close() {
        if (started && current() && !messages->visible()) returning = true;
    }
    void beginConfirmation() {
        if (!interactive() || confirmation) return;
        try {
            permitted();
            const auto selected = frame->selected;
            if (selected < 0 || std::size_t(selected) >= entries.size()) return;
            const auto &world = *session->state();
            const auto quote = catalogue->quote(selected, world.gateway.definition,
                                                world.gateway.snapshot ? &*world.gateway.snapshot : nullptr);
            if (quote > balance(world)) return;
            auto next = std::make_unique<Confirmation>();
            CatalogSelection body;
            const auto *pending = pendingGatewayExchange(world);
            if (pending) {
                body = catalog("pending", {{"gateway", legacyResourceText(pending->definition)}});
            } else {
                next->definition = catalogue->definition(catalogue->offers()[selected].definitionIndex).name;
                next->quote = quote;
                const auto &name = entries[selected].first.message.text;
                body = catalog(quote > 0 ? "confirm.cost" : "confirm.credit",
                               {{"gateway", name}, {"amount", quote > 0 ? std::int64_t(quote) : -std::int64_t(quote)}});
                if (quote < 0) body.message.text += catalog("confirm.downgrade").message.text;
            }
            const auto withButtons = registrations();
            ButtonManager::Replacement replacement(*buttons, withButtons);
            for (const auto &[control, title] : titles) replacement.attach(std::span(&control,1));
            const auto addAction = [&](std::string id, std::string_view key, SDL_Rect bounds, bool proceed) {
                auto cell = text(catalog(std::string(key) + ".label"), bounds, Kind::Button);
                auto button = buttons->add(std::move(id), bounds);
                button->caption = cell.caption.message.text;
                button->tooltip = catalog(std::string(key) + ".tooltip").message.text;
                buttons->validateTooltip(button->tooltip);
                action(button, [weak = self, proceed](Button &) {
                    if (auto s = weak.lock()) s->finishConfirmation(proceed);
                });
                next->actions.emplace_back(std::move(button), std::move(cell));
            };
            if (!pending) addAction("changegateway_buy", "proceed", {130,380,100,15}, true);
            addAction("changegateway_close", "cancel", {pending ? 215 : 300,380,100,15}, false);
            next->body = text(std::move(body), {40,130,400,250}, Kind::Body);
            next->bodyControl = buttons->add("changegateway_text", next->body.bounds);
            next->reveal = std::make_unique<CaptionReveal>(shared->data, "");
            next->reveal->start(next->body.caption.message.text, now, pending ? 2000 : 8000);
            next->shown = revealText(next->body, next->reveal->text());
            preflight(*frame, true, next.get());
            preflight(*frame, false, next.get());
            confirmation = std::move(next);
            replacement.commit();
        } catch (const std::exception &why) { report(why); }
    }
    void finishConfirmation(bool proceed) {
        if (!interactive() || !confirmation) return;
        try {
            std::optional<SessionGatewayPurchase> candidate;
            if (proceed && confirmation->quote)
                candidate.emplace(session->prepareGatewayPurchase(confirmation->definition, *confirmation->quote, *shared->content));
            const auto active = registrations();
            ButtonManager::Replacement replacement(*buttons, active);
            replacement.attach(controls.registrations());
            if (scroll) replacement.attach(scroll->registrations());
            auto next = std::make_unique<Frame>(*frame);
            rowsFor(*next, candidate ? &candidate->state() : nullptr);
            preflight(*next);
            const auto outcome = candidate ? candidate->outcome() : GatewayPurchaseOutcome::Ordered;
            if (candidate && outcome == GatewayPurchaseOutcome::Ordered) purchase(*candidate);
            confirmation.reset();
            publish(std::move(next));
            replacement.commit();
            if (outcome == GatewayPurchaseOutcome::Credits)
                controls.showError(catalog("purchase.title"), catalog("purchase.credits"), now);
            else if (outcome == GatewayPurchaseOutcome::QuoteChanged)
                controls.showError(catalog("purchase.title"), catalog("purchase.quote"), now);
            else if (outcome == GatewayPurchaseOutcome::Denied)
                controls.showError(catalog("purchase.title"), catalog("purchase.denied"), now);
            else if (outcome == GatewayPurchaseOutcome::Pending) beginConfirmation();
        } catch (const std::exception &why) { report(why); }
    }
};

GatewayCataloguePage::GatewayCataloguePage(SDL_Renderer &renderer, const CatalogLoginData &shared,
                                           ButtonManager &buttons, MessageBox &messages, GameSession &session,
                                           const GatewayDefinitions &definitions, std::uint32_t now, Purchase purchase)
    : _state(std::make_shared<State>(renderer, shared, buttons, messages, session, definitions, now, std::move(purchase))) {
    auto &s = *_state;
    s.self = _state;
    ButtonManager::Replacement replacement(buttons, std::span<const std::shared_ptr<Button>>{});
    if (s.localized) {
        s.rowArea.w = 330;
        const auto probe = prepareTextLine(shared.data, s.catalog("close.label").message.text, shared.locale,
                                           "gateway.catalogue", shared.assets->fonts, {0, 0, 330, 40}, FontRole::Small);
        s.rowArea.h = std::max(17, probe.above + probe.below + 2);
        int nameWidth = 0;
        for (std::size_t i = 0; i < s.entries.size(); ++i) {
            const auto price = s.catalog(
                "price", {{"cost", std::int64_t(s.catalogue->quote(i, session.state()->gateway.definition,
                    session.state()->gateway.snapshot ? &*session.state()->gateway.snapshot : nullptr))}});
            const auto line =
                prepareTextLine(shared.data, price.message.text, price.message.locale, "gateway.catalogue",
                                shared.assets->fonts, {0, 0, 330, 40}, FontRole::Small);
            s.quoteWidth = std::max(s.quoteWidth, line.lines.front().right - line.lines.front().left);
            s.rowArea.h = std::max(s.rowArea.h, std::max(10, line.above) + line.below + 2);
            const auto &name = s.entries[i].first.message;
            const auto measured = prepareTextLine(shared.data, name.text, name.locale, "gateway.catalogue",
                                                  shared.assets->fonts, {0, 0, 1024, 40}, FontRole::Small);
            nameWidth = std::max(nameWidth, measured.lines.front().right - measured.lines.front().left);
            s.rowArea.h = std::max(s.rowArea.h, std::max(10, measured.above) + measured.below + 2);
        }
        s.pitch = std::max(20, s.rowArea.h + 5);
        if (s.rowArea.y + s.pitch * (rowCount + 1) + 10 + s.rowArea.h > 690)
            throw std::runtime_error("Gateway rows exceed the desktop");
        s.quoteWidth = std::max(40, s.quoteWidth);
        s.rowArea.w = std::max(330, nameWidth + s.quoteWidth + 25);
        if (s.rowArea.w > 455) throw std::runtime_error("Gateway names and quotes exceed the desktop");
        s.pictureArea.x = s.rowArea.x + s.rowArea.w + 25;
        const int width = 700 - s.pictureArea.x;
        s.detailAreas = {
            {{s.pictureArea.x, 270, width, 60}, {s.pictureArea.x, 335, width, 60}, {s.pictureArea.x, 410, width, 240}}};
    }
    for (const auto &[id, key, style, bounds] :
         std::array{std::tuple{"changegateway_maintitle", "title", RemoteTextStyle::Title,
                               SDL_Rect{80, 60, s.localized ? 600 : 350, s.localized ? 30 : 25}},
                    std::tuple{"changegateway_subtitle", "subtitle", RemoteTextStyle::Subtitle,
                               SDL_Rect{80, s.localized ? 90 : 80, s.localized ? 600 : 350, s.localized ? 25 : 20}}}) {
        auto part = prepareRemoteText(shared.data, shared.assets->fonts, s.catalog(key), style, bounds, !s.localized);
        auto control = s.add(id, bounds);
        control->caption = part.text;
        s.titles.emplace_back(control, std::move(part));
    }
    const auto label = [&](const char *id, const char *key, SDL_Rect bounds) {
        auto cell = s.text(s.catalog(std::string(key) + ".label"), bounds, Kind::Button);
        auto button = s.add(id, bounds);
        button->caption = cell.caption.message.text;
        button->tooltip = s.catalog(std::string(key) + ".tooltip").message.text;
        buttons.validateTooltip(button->tooltip);
        s.labels.emplace_back(button, std::move(cell));
        return button;
    };
    auto title = s.add("changegateway_title", {20, 120, s.rowArea.w, s.localized ? 20 : 15});
    auto titleText = s.text(s.catalog("list.heading"), title->bounds, Kind::Button);
    title->caption = titleText.caption.message.text;
    s.labels.emplace_back(title, std::move(titleText));
    for (int i = 0; i < rowCount; ++i) {
        auto bounds = s.rowArea;
        bounds.y += s.pitch * i;
        s.rows[i] = s.add("changegateway_title " + std::to_string(i), bounds);
        s.rows[i]->tooltip = s.catalog("row.tooltip").message.text;
        buttons.validateTooltip(s.rows[i]->tooltip);
        s.action(s.rows[i], [weak = s.self, i](Button &) {
            if (auto s = weak.lock(); s && s->frame) s->select(s->frame->offset + i);
        });
    }
    const auto &theme = shared.assets->theme;
    for (unsigned i = 0; i < 2; ++i)
        s.rowBackgrounds[i] = std::make_unique<ImageTexture>(
            renderer, makeButtonBackground(s.rowArea.w, s.rowArea.h, theme.color(i ? "DarkPanelB" : "DarkPanelA"),
                                           theme.color(i ? "DarkPanelA" : "DarkPanelB")));
    s.picture = s.add("changegateway_picture", s.pictureArea);
    constexpr std::array detailIds{"changegateway_stats1", "changegateway_stats2", "changegateway_text"};
    for (unsigned i = 0; i < detailIds.size(); ++i)
        s.details[i] = s.add(detailIds[i], s.detailAreas[i]);
    const int upgradeY = s.localized ? s.rowArea.y + s.pitch * rowCount + 10 : 350;
    auto upgrade = label("changegateway_buy", "upgrade", {20, upgradeY, s.rowArea.w, s.localized ? s.rowArea.h : 15});
    s.action(upgrade, [weak = s.self](Button &) {
        if (auto s = weak.lock()) s->beginConfirmation();
    });
    auto close = label("changegateway_close", "close",
                       {20, s.localized ? upgradeY + s.pitch : 370, s.rowArea.w, s.localized ? s.rowArea.h : 15});
    s.action(close, [weak = s.self](Button &) {
        if (auto s = weak.lock()) s->close();
    });
    auto initial = std::make_unique<Frame>();
    initial->offset = baseOffset;
    initial->picture = s.thumbnail(definitions.entries().front().thumbnailPath());
    for (unsigned i = 0; i < s.details.size(); ++i)
        initial->full[i] = initial->shown[i] = s.text(s.catalog("accessing"), s.detailAreas[i], Kind::Body);
    s.rowsFor(*initial);
    s.frame = std::move(initial);
    if (s.entries.size() > rowCount) {
        auto images = std::make_shared<ScrollBarImages>();
        constexpr std::array suffixes{".tif", "_h.tif", "_c.tif"};
        for (unsigned i = 0; i < suffixes.size(); ++i) {
            for (auto [name, target] :
                 std::array{std::pair{"up", &images->up[i]}, std::pair{"down", &images->down[i]}}) {
                const auto path = "graphics/" + std::string(name) + suffixes[i];
                *target = std::make_shared<Image>(decodeTiff(shared.resources->read(path), path));
            }
        }
        s.publishing = true;
        s.scroll = std::make_unique<ScrollBar>(
            buttons, "changegatewayscroll", SDL_Rect{5, s.rowArea.y, 15, s.pitch * rowCount}, rowCount, images,
            [weak = s.self](int value) {
                if (auto s = weak.lock()) s->offset(value);
            },
            ScrollBarText{s.catalog("scroll.up").message.text, s.catalog("scroll.track").message.text,
                          s.catalog("scroll.down").message.text});
        s.scroll->setNumItems(static_cast<int>(s.entries.size()));
        s.scroll->setIndex(baseOffset);
        s.scrollView = std::make_unique<ScrollBarView>(renderer, theme, *s.scroll);
        s.publishing = false;
    }
    bool selectedCurrent = false;
    for (std::size_t i = 0; i < s.entries.size(); ++i)
        if (s.catalogue->definition(s.catalogue->offers()[i].definitionIndex).name ==
            session.state()->gateway.definition) {
            s.select(static_cast<int>(i), true);
            selectedCurrent = true;
            break;
        }
    if (!selectedCurrent) {
        s.preflight(*s.frame, true);
        s.preflight(*s.frame);
        s.publish(std::move(s.frame));
    }
    replacement.commit(ButtonManager::Replacement::Interaction::Retain);
}
GatewayCataloguePage::~GatewayCataloguePage() = default;
void GatewayCataloguePage::start() noexcept { _state->started = true; }
bool GatewayCataloguePage::event(const SDL_Event &event, std::uint32_t now) {
    auto &s = *_state;
    s.now = now;
    if (!s.started || !s.current() || s.messages->visible()) return false;
    if (event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_ESCAPE && s.session->state()->speed > 0 &&
        event.key.windowID == SDL_GetWindowID(SDL_GetRenderWindow(s.renderer))) {
        s.close();
        return true;
    }
    if (s.interactive() && s.scroll && !s.confirmation) s.scroll->event(*s.renderer, event);
    return false;
}
void GatewayCataloguePage::update(std::uint32_t now) {
    auto &s = *_state;
    s.now = now;
    if (!s.started || !s.current() || s.failed) return;
    try {
        if (s.confirmation) {
            if (s.confirmation->reveal->active()) {
                s.confirmation->reveal->update(now);
                s.confirmation->shown = s.revealText(s.confirmation->body, s.confirmation->reveal->text());
                s.confirmation->bodyControl->caption = s.confirmation->shown.caption.message.text;
            }
            return;
        }
        auto next = std::make_unique<Frame>(*s.frame);
        bool changed = next->balance != s.session->state()->account.balance ||
                       next->currentGateway != s.session->state()->gateway.definition;
        for (unsigned i = 0; i < s.reveals.size(); ++i)
            if (s.reveals[i] && s.reveals[i]->active()) {
                s.reveals[i]->update(now);
                next->shown[i] = s.revealText(next->full[i], s.reveals[i]->text());
                changed = true;
            }
        if (changed) {
            s.rowsFor(*next);
            s.preflight(*next);
            s.publish(std::move(next));
        }
    } catch (const std::exception &why) {
        s.report(why);
        s.failed = true;
    }
}
void GatewayCataloguePage::draw() {
    if (_state->current()) _state->preflight(*_state->frame, false, _state->confirmation.get());
}
bool GatewayCataloguePage::animating() const {
    if (_state->confirmation) return !_state->failed && _state->confirmation->reveal->active();
    return !_state->failed && std::ranges::any_of(_state->reveals, [](const auto &r) { return r && r->active(); });
}
bool GatewayCataloguePage::takeMenuRequest() {
    return std::exchange(_state->returning, false) && _state->started && _state->current() &&
           !_state->messages->visible();
}
std::optional<std::string> GatewayCataloguePage::takeError() { return std::exchange(_state->error, {}); }
std::vector<std::shared_ptr<Button>> GatewayCataloguePage::registrations() const {
    return _state->registrations();
}
} // namespace HackerElite
