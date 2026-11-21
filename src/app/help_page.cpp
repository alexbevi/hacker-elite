// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/help_page.h"
#include "ui/caption_reveal.h"
#include "ui/public_server_controls.h"
#include "ui/remote_text.h"
#include <algorithm>
#include <array>
#include <span>
#include <utility>

namespace HackerElite {
namespace {
using Style = RemoteTextStyle;
constexpr std::string_view prefix = "org.hackerelite.base:remote.help.";
struct HelpSpec {
    int page;
    std::string_view id;
    int parent;
    std::span<const int> options;
    bool mail;
};
constexpr std::array options20{40, 21, 28, 35, 1};
constexpr std::array options21{22, 23, 24, 25, 26, 48, 27, 20};
constexpr std::array options28{29, 30, 31, 32, 20};
constexpr std::array options35{36, 37, 38, 49, 50, 51, 20};
constexpr std::array options40{41, 42, 43, 44, 45, 46, 47, 20};
constexpr std::array<HelpSpec, 29> pages{{
    {20, "root", -1, options20, false},
    {21, "connections", -1, options21, false},
    {22, "connections.introduction", 21, {}, false},
    {23, "connections.bouncing", 21, {}, false},
    {24, "connections.active-traces", 21, {}, false},
    {25, "connections.passive-traces", 21, {}, false},
    {26, "connections.trace-tracking", 21, {}, false},
    {27, "connections.passive-tips", 21, {}, false},
    {28, "gateways", -1, options28, false},
    {29, "gateways.introduction", 28, {}, false},
    {30, "gateways.purpose", 28, {}, false},
    {31, "gateways.specifications", 28, {}, false},
    {32, "gateways.upgrading", 28, {}, false},
    {35, "security", -1, options35, false},
    {36, "security.introduction", 35, {}, false},
    {37, "security.proxy", 35, {}, false},
    {38, "security.firewall", 35, {}, false},
    {40, "getting-started", -1, options40, false},
    {41, "getting-started.introduction", 40, {}, false},
    {42, "getting-started.tools", 40, {}, true},
    {43, "getting-started.connection", 40, {}, true},
    {44, "getting-started.passwords", 40, {}, true},
    {45, "getting-started.files", 40, {}, true},
    {46, "getting-started.tracks", 40, {}, true},
    {47, "getting-started.missions", 40, {}, true},
    {48, "connections.active-tips", 21, {}, false},
    {49, "security.monitor", 35, {}, false},
    {50, "security.voice", 35, {}, false},
    {51, "security.elliptic-curve", 35, {}, false},
}};
const HelpSpec &definition(int page) {
    const auto found = std::ranges::find_if(pages, [page](const auto &value) { return value.page == page; });
    if (found == pages.end()) throw std::invalid_argument("Unknown Help page");
    return *found;
}
void check(bool value) {
    if (!value) throw std::runtime_error(SDL_GetError());
}
bool reference(const CatalogSelection &value) {
    return value.provider == "org.hackerelite.base" && value.message.locale == "en" &&
           std::ranges::all_of(value.message.text, [](unsigned char c) { return c < 128; });
}
RemoteText positioned(RemoteText text, SDL_Rect bounds) {
    const int dx = bounds.x - text.bounds.x, dy = bounds.y - text.bounds.y;
    text.bounds = bounds;
    if (text.shaped) {
        text.shaped->bounds.x += dx;
        text.shaped->bounds.y += dy;
        if (text.shaped->baseline) *text.shaped->baseline += dy;
    }
    return text;
}
struct Label {
    std::shared_ptr<Button> control;
    RemoteText text;
    bool background;
};
struct MenuRow {
    std::shared_ptr<Button> icon, label;
    RemoteText text;
};
struct Frame {
    PublicServerControls controls;
    const HelpSpec *spec;
    std::vector<Label> labels;
    std::vector<MenuRow> rows;
    std::shared_ptr<Button> bodyControl;
    CatalogSelection body{};
    std::optional<RemoteText> full, shown;
    CaptionReveal caption;
    std::uint32_t started;
    bool localized;
    Frame(const CatalogLoginData &s, ButtonManager &buttons, MessageBox &messages, const HelpSpec &page,
          std::uint32_t now, bool local)
        : controls(s.data, s.content->catalogs(), s.assets->fonts, s.locale, s.localized, {&buttons, &messages}),
          spec(&page), caption(s.data), started(now), localized(local) {}
};
} // namespace
struct HelpPage::State {
    SDL_Renderer *renderer;
    const CatalogLoginData *shared;
    GameSession *session;
    ButtonManager *buttons;
    MessageBox *messages;
    RemoteTextPainter painter;
    ButtonBackgrounds backgrounds;
    std::array<std::unique_ptr<ImageTexture>, 3> icons;
    std::weak_ptr<State> self;
    std::unique_ptr<Frame> frame;
    std::vector<std::string> route;
    RemotePrincipal principal;
    AgentRegistration registration;
    std::uint64_t revision, access, generation = 0;
    std::uint32_t now;
    std::optional<std::string> error;
    std::optional<PreparedSessionCommand> mailRequest;
    std::uint64_t mailFrame = 0;
    bool started = false, returning = false;
    State(SDL_Renderer &r, const CatalogLoginData &s, ButtonManager &b, MessageBox &m, GameSession &game,
          std::uint32_t time)
        : renderer(&r), shared(&s), session(&game), buttons(&b), messages(&m),
          painter(r, s.assets->fonts, s.assets->theme), backgrounds(r, s.assets->theme), revision(game.revision()),
          access(game.remoteAccessEpoch()), now(time) {
        const auto *state = game.state();
        if (!state || !state->bootComplete || !game.usesGameplay(*s.content) || !state->connected ||
            state->route.size() < 2 || !state->isInternalServices(state->route.back()) ||
            !game.permitsRemote(RemoteOperation::ReadHelp))
            throw std::logic_error("Help requires current Internal Services access");
        const auto *active = game.remotePrincipal();
        if (!active) throw std::logic_error("Help access was cancelled");
        principal = *active;
        route = state->route;
        registration = state->profile.registration;
        constexpr std::array names{"menuscreenoption.tif", "menuscreenoption_h.tif", "menuscreenoption_c.tif"};
        for (unsigned i = 0; i < names.size(); ++i) {
            const auto path = "graphics/" + std::string(names[i]);
            auto image = decodeTiff(s.resources->read(path), path);
            image.setAlpha(.85f);
            icons[i] = std::make_unique<ImageTexture>(r, image);
        }
    }
    bool scope() const {
        const auto *state = session->state();
        const auto *active = session->remotePrincipal();
        return state && state->bootComplete && state->connected && session->revision() == revision &&
               session->remoteAccessEpoch() == access && state->route == route &&
               state->profile.registration == registration && active && *active == principal;
    }
    bool current() const {
        return scope() && frame && std::ranges::all_of(frame->controls.registrations(), [&](const auto &b) {
                   return buttons->contains(b);
               });
    }
    bool interactive() const { return started && current() && !messages->visible(); }
    CatalogSelection catalog(std::string_view key) const {
        return shared->content->catalogs().lookup(shared->locale, std::string(prefix) + std::string(key));
    }
    RemoteText text(const CatalogSelection &value, Style style, SDL_Rect bounds, bool local) const {
        return prepareRemoteText(shared->data, shared->assets->fonts, value, style, bounds, !local);
    }
    std::shared_ptr<Button> add(Frame &f, std::string id, SDL_Rect bounds) {
        auto control = f.controls.add(std::move(id), bounds);
        for (const auto action : {PointerAction::Move, PointerAction::Down, PointerAction::Up})
            control->on(action, {});
        return control;
    }
    void label(Frame &f, std::string id, RemoteText part, bool background = false) {
        auto control = add(f, std::move(id), part.bounds);
        control->caption = part.text;
        f.labels.push_back({std::move(control), std::move(part), background});
    }
    void action(const std::shared_ptr<Button> &b, std::uint64_t token, Button::Callback callback) {
        b->on(PointerAction::Up, std::move(callback));
        b->on(PointerAction::Down, [weak = self, token](Button &button) {
            if (auto s = weak.lock(); s && token == s->generation && s->interactive())
                s->buttons->press(s->buttons->get(button.id()));
        });
        b->on(PointerAction::Move, [weak = self, token](Button &button) {
            if (auto s = weak.lock(); s && token == s->generation && s->interactive())
                s->buttons->hover(s->buttons->get(button.id()), s->now);
        });
    }
    void go(int target, std::uint64_t token) {
        if (token != generation || !interactive()) return;
        if (target == 1) {
            mailRequest.reset();
            returning = true;
            return;
        }
        try {
            if (!session->permitsRemote(RemoteOperation::ReadHelp))
                throw std::runtime_error("Help permission was denied");
            prepare(target);
        } catch (const std::exception &why) {
            error = why.what();
        }
    }
    void mail(std::uint64_t token) {
        if (token != generation || !interactive() || !frame->spec->mail) return;
        mailRequest.reset();
        try {
            const auto base = std::string(prefix) + std::string(frame->spec->id);
            mailRequest.emplace(prepareSessionCommand(*session, RequestSessionDocument{base + ".subtitle", base + ".body"}));
            mailFrame = token;
        } catch (const std::exception &why) {
            error = why.what();
        }
    }
    int width(const CatalogSelection &value, int minimum) const {
        const auto measured = prepareTextLine(shared->data, value.message.text, value.message.locale, "help.footer",
                                              shared->assets->fonts, {0, 0, 640, 20}, FontRole::Small);
        if (measured.above + measured.below > 20) throw std::runtime_error("Help footer font is too tall");
        return std::max(minimum, measured.lines.front().right - measured.lines.front().left + 20);
    }
    void prepare(int page) {
        if (!scope()) throw std::logic_error("Help connection is stale");
        if (generation == UINT64_MAX) throw std::runtime_error("Help view generation exhausted");
        const auto token = generation + 1;
        const auto &spec = definition(page);
        bool local = shared->localized || shared->locale != "en";
        const auto lookup = [&](std::string_view key) {
            auto value = catalog(key);
            local = local || !reference(value);
            return value;
        };
        const auto base = std::string(spec.id) + ".";
        auto title = lookup(base + "title"), subtitle = lookup(base + "subtitle");
        std::vector<std::pair<CatalogSelection, CatalogSelection>> options;
        for (const auto destination : spec.options) {
            const auto id = destination == 1 ? "main-menu" : std::string(definition(destination).id);
            options.emplace_back(lookup(base + "option." + id + ".label"), lookup(base + "option." + id + ".tooltip"));
        }
        CatalogSelection body, back, mailLabel, mailTip;
        if (spec.options.empty()) {
            body = lookup(base + "body");
            back = lookup(base + "return");
            if (spec.mail) {
                mailLabel = lookup("mail.label");
                mailTip = lookup("mail.tooltip");
            }
        }
        auto removed = frame ? frame->controls.registrations() : std::vector<std::shared_ptr<Button>>{};
        ButtonManager::Replacement replacement(*buttons, removed);
        auto next = std::make_unique<Frame>(*shared, *buttons, *messages, spec, now, local);
        const bool menu = !spec.options.empty();
        label(*next, menu ? "menuscreen_maintitle" : "messagescreen_maintitle",
              text(title, Style::Title, {80, 60, local ? 620 : 350, 25}, local));
        label(*next, menu ? "menuscreen_subtitle" : "messagescreen_subtitle",
              text(subtitle, Style::Subtitle, {80, 80, local ? 620 : 350, 20}, local));
        if (menu) {
            add(*next, "menuscreeninterface", {0, 0, 0, 0});
            for (std::size_t i = 0; i < options.size(); ++i) {
                const auto suffix = std::to_string(i) + " " + std::to_string(spec.options[i]) + " " + route.back();
                auto icon = add(*next, "menuscreenimage " + suffix, {-350, 120 + 30 * int(i), 16, 16});
                auto part =
                    text(options[i].first, Style::MenuOption, {140, 125 + 30 * int(i), local ? 560 : 300, 32}, local);
                auto row = add(*next, "menuscreentext " + suffix, {-300, 115 + 30 * int(i), local ? 560 : 300, 32});
                row->caption = part.text;
                row->tooltip = icon->tooltip = options[i].second.message.text;
                buttons->validateTooltip(row->tooltip);
                for (const auto &control : {icon, row})
                    action(control, token, [weak = self, token, target = spec.options[i]](Button &) {
                        if (auto s = weak.lock()) s->go(target, token);
                    });
                next->rows.push_back({icon, row, std::move(part)});
            }
        } else {
            SDL_Rect bounds{50, 120, local ? 640 : 400, local ? 480 : 245};
            auto full = text(body, Style::Body, bounds, local);
            if (local) {
                const auto &box = *full.shaped;
                bounds.h = std::max(245, box.above + box.below + int(box.lines.size() - 1) * box.lineHeight + 4);
                full = text(body, Style::Body, bounds, true);
            }
            next->body = body;
            next->full = std::move(full);
            auto empty = body;
            empty.message.text.clear();
            next->shown = text(empty, Style::Body, bounds, local);
            if (local) next->shown->shaped->baseline = next->full->shaped->baseline;
            next->bodyControl = add(*next, "messagescreen_message", bounds);
            const int backWidth = local ? width(back, 80) : 80,
                      mailWidth = spec.mail ? (local ? width(mailLabel, 100) : 100) : 0;
            const int total = backWidth + (spec.mail ? mailWidth + 20 : 0);
            if (total > 650) throw std::runtime_error("Help footer exceeds its horizontal region");
            const int left = std::clamp(320 - backWidth / 2 - (spec.mail ? mailWidth + 20 : 0), 50, 700 - total);
            const int y = bounds.y + bounds.h + 5;
            const SDL_Rect backBounds{left + (spec.mail ? mailWidth + 20 : 0), y, backWidth, 20};
            const auto backId = "messagescreen_click " + std::to_string(spec.parent) + " " + route.back();
            label(*next, backId, text(back, Style::Button, backBounds, local), true);
            auto backControl = buttons->get(backId);
            backControl->tooltip = back.message.text;
            buttons->validateTooltip(backControl->tooltip);
            action(backControl, token, [weak = self, token, parent = spec.parent](Button &) {
                if (auto s = weak.lock()) s->go(parent, token);
            });
            if (spec.mail) {
                label(*next, "messagescreen_mailme", text(mailLabel, Style::Button, {left, y, mailWidth, 20}, local),
                      true);
                auto button = buttons->get("messagescreen_mailme");
                button->tooltip = mailTip.message.text;
                buttons->validateTooltip(button->tooltip);
                action(button, token, [weak = self, token](Button &) {
                    if (auto s = weak.lock()) s->mail(token);
                });
            }
            next->caption.start(body.message.text, now, 2000);
        }
        preflight(*next, true);
        preflight(*next, false);
        frame = std::move(next);
        mailRequest.reset();
        generation = token;
        replacement.commit(ButtonManager::Replacement::Interaction::Retain);
    }
    void render(const Frame &f, bool full) {
        for (const auto &label : f.labels) {
            if (label.background) {
                check(SDL_SetRenderClipRect(renderer, nullptr));
                backgrounds.button(label.control->bounds, buttons->state(label.control));
            }
            painter.draw(label.text);
        }
        for (std::size_t i = 0; i < f.rows.size(); ++i) {
            const auto &row = f.rows[i];
            const SDL_Rect icon = full ? SDL_Rect{100, 130 + 30 * int(i), 16, 16} : row.icon->bounds;
            auto label = full ? row.text : positioned(row.text, row.label->bounds);
            if (icon.x >= 0 && icon.y >= 0) {
                check(SDL_SetRenderClipRect(renderer, &icon));
                icons[unsigned(buttons->state(row.icon))]->draw(icon.x, icon.y, ImageDrawMode::Opaque);
            }
            if (label.bounds.x >= 0 && label.bounds.y >= 0) painter.draw(label);
        }
        if (f.full) painter.draw(full ? *f.full : *f.shown);
    }
    void preflight(const Frame &f, bool full) {
        const bool clipped = SDL_RenderClipEnabled(renderer);
        SDL_Rect previous{};
        SDL_BlendMode blend;
        Uint8 r, g, b, a;
        check(SDL_GetRenderClipRect(renderer, &previous));
        check(SDL_GetRenderDrawBlendMode(renderer, &blend));
        check(SDL_GetRenderDrawColor(renderer, &r, &g, &b, &a));
        struct Restore {
            SDL_Renderer *r;
            bool clipped;
            SDL_Rect clip;
            SDL_BlendMode blend;
            Uint8 red, green, blue, alpha;
            ~Restore() {
                SDL_SetRenderClipRect(r, clipped ? &clip : nullptr);
                SDL_SetRenderDrawBlendMode(r, blend);
                SDL_SetRenderDrawColor(r, red, green, blue, alpha);
            }
        } restore{renderer, clipped, previous, blend, r, g, b, a};
        render(f, full);
    }
    void update() {
        if (!started || !current()) return;
        try {
            for (std::size_t i = 0; i < frame->rows.size(); ++i) {
                const auto duration = static_cast<std::uint32_t>((i + 1) * (1000 / frame->rows.size()));
                const auto elapsed = now - frame->started;
                if (elapsed >= 0x80000000U) continue;
                const auto position = [&](int origin, int distance) {
                    return elapsed >= duration ? origin + distance
                                               : origin + int(double(elapsed) * float(double(distance) / duration));
                };
                auto &row = frame->rows[i];
                row.icon->bounds = {position(-350, 450), position(120 + 30 * int(i), 10), 16, 16};
                row.label->bounds = {position(-300, 440), position(115 + 30 * int(i), 10), frame->localized ? 560 : 300,
                                     32};
            }
            if (frame->full && frame->caption.active()) {
                frame->caption.update(now);
                auto value = frame->body;
                value.message.text = frame->caption.text();
                auto shown = text(value, Style::Body, frame->full->bounds, frame->localized);
                if (shown.shaped) {
                    const auto &full = *frame->full->shaped;
                    if (shown.shaped->above > full.above || shown.shaped->lineHeight > full.lineHeight ||
                        *full.baseline + int(shown.shaped->lines.size() - 1) * full.lineHeight + shown.shaped->below >
                            full.bounds.y + full.bounds.h)
                        throw std::runtime_error("Help caption prefix exceeds its accepted layout");
                    shown.shaped->baseline = full.baseline;
                    shown.shaped->lineHeight = full.lineHeight;
                }
                frame->shown = std::move(shown);
                frame->bodyControl->caption = frame->caption.text();
            }
        } catch (const std::exception &why) {
            if (frame) frame->caption.cancel();
            error = why.what();
        }
    }
};
HelpPage::HelpPage(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons, MessageBox &messages,
                   GameSession &session, std::uint32_t now)
    : _state(std::make_shared<State>(renderer, shared, buttons, messages, session, now)) {
    _state->self = _state;
    _state->prepare(20);
}
HelpPage::~HelpPage() = default;
void HelpPage::start() noexcept { _state->started = true; }
bool HelpPage::event(const SDL_Event &event, std::uint32_t now) {
    auto &s = *_state;
    s.now = now;
    if (!s.interactive() || event.type != SDL_EVENT_KEY_DOWN ||
        event.key.windowID != SDL_GetWindowID(SDL_GetRenderWindow(s.renderer)))
        return false;
    if ((event.key.key == SDLK_RETURN || event.key.key == SDLK_KP_ENTER) && s.frame->spec->options.empty()) {
        if (s.session->state()->speed) s.go(s.frame->spec->parent, s.generation);
        return true;
    }
    return false;
}
void HelpPage::update(std::uint32_t now) {
    _state->now = now;
    _state->update();
}
void HelpPage::draw() {
    if (_state->current()) _state->preflight(*_state->frame, false);
}
bool HelpPage::animating() const {
    const auto &s = *_state;
    return s.current() && (s.frame->caption.active() ||
                           (!s.frame->rows.empty() &&
                            s.now - s.frame->started < s.frame->rows.size() * (1000 / s.frame->rows.size())));
}
HelpPage::Kind HelpPage::kind() const {
    const auto &spec = *_state->frame->spec;
    return spec.page == 20 ? Kind::Root : spec.options.empty() ? Kind::Document : Kind::Menu;
}
bool HelpPage::takeMenuRequest() { return std::exchange(_state->returning, false); }
std::optional<PreparedSessionCommand> HelpPage::takeMailRequest() {
    if (!_state->interactive() || _state->mailFrame != _state->generation) {
        _state->mailRequest.reset();
        return {};
    }
    auto request = std::move(_state->mailRequest);
    _state->mailRequest.reset();
    return request;
}
std::optional<std::string> HelpPage::takeError() { return std::exchange(_state->error, {}); }
std::vector<std::shared_ptr<Button>> HelpPage::registrations() const {
    return _state->frame ? _state->frame->controls.registrations() : std::vector<std::shared_ptr<Button>>{};
}
} // namespace HackerElite
