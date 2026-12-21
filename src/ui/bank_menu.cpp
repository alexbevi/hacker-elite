// SPDX-License-Identifier: GPL-3.0-or-later
// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/bank_menu.h"
#include <algorithm>
#include <utility>

namespace HackerElite {
namespace {
constexpr std::string_view prefix = "org.hackerelite.base:desktop.bank.menu.";
constexpr SDL_Rect titleBounds{80, 60, 350, 25}, subtitleBounds{80, 80, 350, 20};
struct BankOption {
    BankAction action;
    std::string_view catalogKey;
};
constexpr std::array options{
    BankOption{BankAction::Account, "account"},
    BankOption{BankAction::Statement, "statement"},
    BankOption{BankAction::Transfer, "transfer"},
    BankOption{BankAction::LoansUnavailable, "loans"},
    BankOption{BankAction::Leave, "done"},
};
void check(bool ok) {
    if (!ok)
        throw std::runtime_error(SDL_GetError());
}
struct BankRow {
    std::string tooltip;
    RemoteText label;
    std::uint32_t duration;
    float iconX, textX, rateY;
    bool moving = true;
};
struct BankPage {
    RemoteText title, subtitle;
    std::vector<BankRow> rows;
};
RemoteText translated(RemoteText text, SDL_Rect bounds) {
    const auto dx = bounds.x - text.bounds.x, dy = bounds.y - text.bounds.y;
    text.bounds = bounds;
    if (text.shaped) {
        text.shaped->bounds.x += dx;
        text.shaped->bounds.y += dy;
        if (text.shaped->baseline)
            *text.shaped->baseline += dy;
    }
    return text;
}
} // namespace
struct BankMenu::State {
    const IcuData *data;
    const ContentSet *content;
    const FontSet *fonts;
    ButtonManager *buttons;
    PublicServerControls controls;
    std::string locale, bank;
    bool reference, cancelled = false, failed = false;
    ScriptCancellation cancellation;
    std::weak_ptr<State> self;
    std::unique_ptr<BankPage> page;
    std::shared_ptr<const BankMenuImages> images;
    std::optional<BankAction> request;
    std::optional<std::string> error;
    std::uint32_t now, start;
    BankMenuAccess access;
    bool started = false;
    State(const IcuData &d, const ContentSet &c, const FontSet &f, ButtonManager &b, MessageBox &m,
          std::string language, const SessionText &owner, std::uint32_t time, bool localized,
          ScriptCancellation token, BankMenuAccess permissions)
        : data(&d), content(&c), fonts(&f), buttons(&b),
          controls(d, c.catalogs(), f, language, localized, {&b, &m}), locale(std::move(language)),
          bank(formatSessionText(c, locale, owner)), reference(!localized && locale == "en"),
          cancellation(std::move(token)), now(time), start(time), access(std::move(permissions)) {}
    ~State() { cancel(); }
    bool stopped() const { return cancelled || (cancellation && cancellation->load()); }
    bool registered() const {
        return std::ranges::all_of(controls.registrations(),
                                   [&](const auto &b) { return buttons->contains(b); });
    }
    void cancel() {
        cancelled = true;
        request.reset();
        controls.cancel();
    }
    CatalogSelection lookup(std::string_view suffix) const {
        return content->catalogs().lookup(locale, std::string(prefix) + std::string(suffix));
    }
    RemoteText prepare(const CatalogSelection &value, RemoteTextStyle style, SDL_Rect area) const {
        return prepareRemoteText(*data, *fonts, value, style, area, reference);
    }
    void present() {
        auto next = std::make_unique<BankPage>();
        next->title =
            prepare(content->catalogs().format(locale, std::string(prefix) + "title", {{"bank", bank}}),
                    RemoteTextStyle::Title, titleBounds);
        next->subtitle = prepare(lookup("subtitle"), RemoteTextStyle::Subtitle, subtitleBounds);
        for (unsigned i = 0; i < options.size(); ++i) {
            const std::string key(options[i].catalogKey);
            const auto duration = (i + 1) * 200;
            const auto tip = lookup(key + ".tooltip").message.text;
            buttons->validateTooltip(tip);
            next->rows.push_back({tip,
                                  prepare(lookup(key + ".label"),
                                          access.permitted[i] ? RemoteTextStyle::MenuOption
                                                              : RemoteTextStyle::DimmedMenuOption,
                                          {140, 125 + static_cast<int>(i) * 30, 300, 32}),
                                  duration, static_cast<float>(450.0 / duration),
                                  static_cast<float>(440.0 / duration), static_cast<float>(10.0 / duration),
                                  true});
        }
        page = std::move(next);
    }
    void fail(const char *why) {
        if (failed || stopped())
            return;
        failed = true;
        error = why;
        request.reset();
        for (auto &row : page->rows)
            row.moving = false;
        controls.showError(content->catalogs().lookup(locale, "org.hackerelite.base:ui.action.failed.title"),
                      content->catalogs().lookup(locale, "org.hackerelite.base:ui.action.failed.body"), now);
    }
    void activate(BankAction action) {
        if (access.current && (!started || !access.current()))
            return;
        if (stopped() || failed || controls.messages().visible() || request)
            return;
        if (!registered()) {
            fail("Bank registrations changed");
            return;
        }
        request = action;
    }
};
BankMenu::BankMenu(const IcuData &data, const ContentSet &content, std::string locale, const FontSet &fonts,
                   ButtonManager &buttons, MessageBox &messages, const Resources &resources,
                   const SessionText &owner, std::uint32_t now, bool localized,
                   std::shared_ptr<const BankMenuImages> images, ScriptCancellation token,
                   BankMenuAccess access) {
    _state = std::make_shared<State>(data, content, fonts, buttons, messages, std::move(locale), owner, now,
                                     localized, std::move(token), std::move(access));
    auto &s = *_state;
    s.self = _state;
    if (s.stopped())
        throw std::runtime_error("Bank preparation was cancelled");
    s.present();
    if (!images) {
        BankMenuImages loaded;
        const std::array paths{"menuscreenoption.tif", "menuscreenoption_h.tif", "menuscreenoption_c.tif"};
        for (unsigned i = 0; i < paths.size(); ++i) {
            auto image = std::make_shared<Image>(
                decodeTiff(resources.read("graphics/" + std::string(paths[i])), paths[i]));
            image->setAlpha(.85f);
            loaded[i] = std::move(image);
        }
        images = std::make_shared<const BankMenuImages>(std::move(loaded));
    }
    s.images = std::move(images);
    if (s.stopped())
        throw std::runtime_error("Bank preparation was cancelled");
    if (!std::ranges::all_of(*s.images, [](const auto &image) { return bool(image); }))
        throw std::runtime_error("Bank menu requires three prepared images");
    ButtonManager::Replacement replacement(buttons, std::span<const std::shared_ptr<Button>>{});
    const auto passive = [&](const char *id, const RemoteText &text) {
        auto b = s.controls.add(id, text.bounds);
        b->caption = text.text;
        for (auto event : {PointerAction::Up, PointerAction::Down, PointerAction::Move})
            b->on(event, {});
    };
    passive("bank_maintitle", s.page->title);
    passive("bank_subtitle", s.page->subtitle);
    for (unsigned i = 0; i < s.page->rows.size(); ++i) {
        const auto &row = s.page->rows[i];
        auto icon =
            s.controls.add("bank_icon" + std::to_string(i), {-350, 120 + 30 * static_cast<int>(i), 16, 16});
        auto text = s.controls.add("bank_option" + std::to_string(i),
                                   {-300, 115 + 30 * static_cast<int>(i), 300, 32});
        text->caption = row.label.text;
        icon->tooltip = text->tooltip = row.tooltip;
        if (!s.access.permitted[i]) {
            for (const auto &b : {icon, text})
                for (auto event : {PointerAction::Up, PointerAction::Down, PointerAction::Move})
                    b->on(event, {});
            continue;
        }
        for (const auto &b : {icon, text})
            b->on(PointerAction::Up, [weak = s.self, action = options[i].action](Button &) {
                if (auto s = weak.lock()) {
                    s->activate(action);
                }
            });
    }
    replacement.commit(ButtonManager::Replacement::Interaction::Retain);
}
BankMenu::~BankMenu() = default;
void BankMenu::start() noexcept { _state->started = true; }
void BankMenu::showMessage(const CatalogSelection &title, const CatalogSelection &body, std::uint32_t now) {
    _state->controls.showError(title, body, now);
}
void BankMenu::setEventTime(std::uint32_t now) noexcept { _state->now = now; }
void BankMenu::update(std::uint32_t now) {
    auto &s = *_state;
    s.now = now;
    if (s.stopped() || s.failed || (s.access.current && (!s.started || !s.access.current())))
        return;
    if (!s.registered()) {
        s.fail("Bank registrations changed");
        return;
    }
    const auto elapsed = now - s.start;
    if (elapsed >= 0x80000000U)
        return;
    for (unsigned i = 0; i < s.page->rows.size(); ++i) {
        auto &row = s.page->rows[i];
        if (!row.moving)
            continue;
        const bool done = elapsed >= row.duration;
        const auto position = [&](int origin, float rate, int target) {
            return done ? target : origin + static_cast<int>(static_cast<double>(elapsed) * rate);
        };
        const auto &controls = s.controls.registrations();
        controls[2 + 2 * i]->bounds = {position(-350, row.iconX, 100),
                                       position(120 + 30 * i, row.rateY, 130 + 30 * i), 16, 16};
        controls[3 + 2 * i]->bounds = {position(-300, row.textX, 140),
                                       position(115 + 30 * i, row.rateY, 125 + 30 * i), 300, 32};
        row.moving = !done;
    }
}
bool BankMenu::animating() const {
    return !_state->stopped() && !_state->failed &&
           std::ranges::any_of(_state->page->rows, [](const auto &r) { return r.moving; });
}
std::optional<BankAction> BankMenu::takeRequest() {
    if (_state->access.current && (!_state->started || !_state->access.current()))
        return {};
    return _state->stopped() ? std::nullopt : std::exchange(_state->request, {});
}
std::optional<std::string> BankMenu::takeError() { return std::exchange(_state->error, {}); }
const std::vector<std::shared_ptr<Button>> &BankMenu::registrations() const {
    return _state->controls.registrations();
}
std::shared_ptr<const BankMenuImages> BankMenu::images() const { return _state->images; }
void BankMenu::cancel() { _state->cancel(); }
BankMenuView::BankMenuView(SDL_Renderer &renderer, const FontSet &fonts, const Theme &theme,
                           const BankMenu &menu)
    : _renderer(&renderer), _fonts(&fonts), _text(renderer, fonts, theme) {
    for (unsigned i = 0; i < _icons.size(); ++i)
        _icons[i] = std::make_unique<ImageTexture>(renderer, *menu._state->images->at(i));
    auto dimmed = *menu._state->images->at(0);
    dimmed.setAlpha(.5f);
    _dimmed = std::make_unique<ImageTexture>(renderer, dimmed);
}
void BankMenuView::draw(const BankMenu &menu) {
    const auto &s = *menu._state;
    if (s.stopped() || !s.registered() || (s.started && s.access.current && !s.access.current()))
        return;
    if (_fonts != s.fonts)
        throw std::runtime_error("Bank view requires its page's fonts");
    const bool clipped = SDL_RenderClipEnabled(_renderer);
    SDL_Rect clip{};
    check(SDL_GetRenderClipRect(_renderer, &clip));
    struct Restore {
        SDL_Renderer *r;
        bool enabled;
        SDL_Rect clip;
        ~Restore() { SDL_SetRenderClipRect(r, enabled ? &clip : nullptr); }
    } restore{_renderer, clipped, clip};
    _text.draw(s.page->title);
    _text.draw(s.page->subtitle);
    const auto &controls = s.controls.registrations();
    for (unsigned i = 0; i < s.page->rows.size(); ++i) {
        const auto icon = controls[2 + i * 2], text = controls[3 + i * 2];
        if (icon->bounds.x >= 0 && icon->bounds.y >= 0) {
            check(SDL_SetRenderClipRect(_renderer, &icon->bounds));
            (s.access.permitted[i] ? _icons[static_cast<unsigned>(s.buttons->state(icon))].get()
                                   : _dimmed.get())
                ->draw(icon->bounds.x, icon->bounds.y, ImageDrawMode::Opaque);
        }
        if (text->bounds.x >= 0 && text->bounds.y >= 0)
            _text.draw(translated(s.page->rows[i].label, text->bounds));
    }
}
} // namespace HackerElite
