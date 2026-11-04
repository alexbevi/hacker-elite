// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/links.h"
#include "ui/button_background.h"
#include <algorithm>
#include <set>
#include <utility>
#include <variant>

namespace HackerElite {
namespace {
constexpr auto behavior = "org.hackerelite.base:desktop.links";
constexpr std::array prefixes{"linksscreen_link ", "linksscreen_deletelink ", "linksscreen_showlink "};
constexpr std::array headingIds{"linksscreen_maintitle", "linksscreen_subtitle"};
constexpr std::array headingBounds{SDL_Rect{80, 60, 350, 25}, SDL_Rect{80, 80, 350, 20}};
struct Row {
    std::string address, name;
    std::optional<TextBox> shaped, addressShaped;
    unsigned display;
};
struct Connect {};
struct Remove {};
struct Display {
    unsigned value;
};
struct Notice {
    CatalogSelection title, body;
};
using Effect = std::variant<Connect, Remove, Display, Notice>;
struct Invocation {
    std::size_t index;
    std::string address;
};
void check(bool ok) {
    if (!ok)
        throw std::runtime_error(SDL_GetError());
}
std::string id(unsigned kind, std::size_t row) { return prefixes[kind] + std::to_string(row); }
} // namespace
struct Links::State {
    IcuData data;
    const ContentSet *content;
    const FontSet *fonts;
    ButtonManager *buttons;
    MessageBox *messages;
    GameSession *session;
    std::string locale, agent;
    GatewaySelection gateway;
    std::uint64_t revision = 0;
    int capacity, width;
    bool reference, started = false, failed = false, cancelled = false;
    std::uint32_t now = 0;
    ScriptCancellation cancellation;
    std::unique_ptr<BehaviorInstance> instance;
    std::array<RemoteText, 2> headings;
    std::array<std::array<Image, 3>, 3> images;
    std::array<std::shared_ptr<Button>, 2> headingControls;
    std::vector<std::array<std::shared_ptr<Button>, 3>> controls;
    std::vector<Row> rows;
    std::array<std::string, 3> displayTips;
    std::string connectTip, removeTip;
    std::weak_ptr<Button> ownedDialog;
    std::optional<Invocation> invoking, pending;
    std::optional<Effect> staged;
    std::optional<std::string> error;
    State(const IcuData &runtime, const ContentSet &packs, std::string language, const FontSet &faces,
          ButtonManager &manager, MessageBox &dialogs, GameSession &owner, const SessionState &initial, int height,
          bool force, ScriptCancellation token)
        : data(runtime), content(&packs), fonts(&faces), buttons(&manager), messages(&dialogs), session(&owner),
          locale(std::move(language)), agent(initial.profile.registration.name), gateway(initial.profile.gateway),
          capacity((height - 265) / 15), width(static_cast<int>(375.L * (height / 480.f))),
          reference(!force && locale == "en"), cancellation(std::move(token)) {}
    ~State() {
        closeOwned();
        for (const auto &button : headingControls)
            buttons->remove(button);
        for (const auto &row : controls)
            for (const auto &button : row)
                buttons->remove(button);
    }
    bool stopped() const { return cancelled || (cancellation && cancellation->load()); }
    SessionState *live() const {
        if (stopped() || !started)
            return nullptr;
        auto *model = session->state();
        return model && session->revision() == revision && model->profile.registration.name == agent &&
                       model->profile.gateway == gateway
                   ? model
                   : nullptr;
    }
    bool current(const Invocation &entry) const {
        const auto *model = live();
        const auto *host = model ? model->findHost(entry.address) : nullptr;
        return model && host && host->display <= 2 && model->links.size() < static_cast<std::size_t>(capacity) &&
               entry.index < model->links.size() && model->links[entry.index] == entry.address;
    }
    void closeOwned() {
        if (auto title = ownedDialog.lock(); title && buttons->contains(title))
            messages->close();
        ownedDialog.reset();
    }
    void fail(const std::exception &why) {
        instance->cancel();
        pending.reset();
        if (stopped())
            return;
        failed = true;
        error = why.what();
        closeOwned();
        if (messages->show(content->catalogs().lookup(locale, "org.hackerelite.base:ui.action.failed.title"),
                           content->catalogs().lookup(locale, "org.hackerelite.base:ui.action.failed.body"), now))
            ownedDialog = buttons->get("msgbox_title");
    }
    std::vector<Row> prepareRows(const SessionState &model, const std::vector<std::string> &addresses) const {
        if (addresses.size() >= static_cast<std::size_t>(capacity))
            throw std::runtime_error("Links filtering/scrolling is not implemented for this list size");
        std::vector<Row> result;
        std::set<std::string_view> seen;
        for (std::size_t i = 0; i < addresses.size(); ++i) {
            const auto &address = addresses[i];
            if (address.empty() || address.size() > 23 || address.find('\0') != address.npos ||
                address.find_first_of("\r\n\v\f") != address.npos)
                throw std::runtime_error("Link addresses must be bounded single lines");
            const auto *host = model.findHost(address);
            if (!host || !seen.insert(address).second || host->display > 2)
                throw std::runtime_error("Links requires unique known hosts and supported display states");
            const auto selected = content->format(host->name.behavior, locale, host->name.key, host->name.arguments);
            auto name = selected.message.text;
            if (name.size() > 65536 || name.find_first_of("\r\n\v\f") != name.npos)
                throw std::runtime_error("Link names must be bounded single lines");
            const bool legacy = reference && selected.provider == "org.hackerelite.base" &&
                                selected.message.locale == "en" &&
                                std::all_of(name.begin(), name.end(), [](unsigned char c) { return c < 128; });
            if (legacy)
                name.resize(std::min<std::size_t>(63, name.size()));
            Row row{address, std::move(name), {}, {}, host->display};
            if (std::all_of(address.begin(), address.end(), [](unsigned char c) { return c < 128; }))
                fonts->get(FontRole::Small).layoutLegacy(address);
            else if (i < rows.size() && rows[i].address == address && rows[i].addressShaped)
                row.addressShaped = rows[i].addressShaped;
            else
                row.addressShaped = prepareTextLine(data, address, locale, "links.address", *fonts,
                                                    {40, 145 + static_cast<int>(i) * 15, 110, 14}, FontRole::Small);
            if (legacy)
                fonts->get(FontRole::Small).layoutLegacy(row.name);
            else {
                if (i < rows.size() && rows[i].address == row.address && rows[i].name == row.name && rows[i].shaped)
                    row.shaped = rows[i].shaped;
                else
                    row.shaped =
                        prepareTextLine(data, row.name, selected.message.locale, "links.name", *fonts,
                                        {150, 145 + static_cast<int>(i) * 15, width - 120, 14}, FontRole::Small);
                if (row.shaped->lines.size() != 1)
                    throw std::runtime_error("Link names must be single lines");
            }
            result.push_back(std::move(row));
        }
        return result;
    }
    void installRows(std::vector<Row> next) {
        // Allocate every caption before changing visible rows or the live saved list.
        std::vector<std::string> captions(controls.size());
        for (std::size_t i = 0; i < next.size(); ++i)
            captions[i] = next[i].address;
        for (std::size_t i = 0; i < controls.size(); ++i)
            if (buttons->contains(controls[i][0]))
                controls[i][0]->caption.swap(captions[i]);
        rows = std::move(next);
    }
    void stage(Effect effect) {
        if (staged)
            throw std::runtime_error("Links accepts one effect per activation");
        staged = std::move(effect);
    }
    void activate(std::size_t index, std::string_view action) {
        if (!live() || failed || pending || messages->visible() || buttons->get("worldmap_largemap") ||
            index >= rows.size())
            return;
        const Invocation clicked{index, rows[index].address};
        if (!current(clicked))
            return;
        if (invoking)
            throw std::logic_error("Links activation is already running");
        invoking = clicked;
        struct Call {
            State &state;
            explicit Call(State &s) : state(s) {}
            Call(const Call &) = delete;
            Call &operator=(const Call &) = delete;
            ~Call() {
                state.invoking.reset();
                state.staged.reset();
            }
        } call(*this);
        try {
            const auto *host = live()->findHost(clicked.address);
            if (!host || host->display > 2)
                throw std::runtime_error("Clicked link host is unavailable");
            const std::array<ScriptValue, 3> args{std::string(action), clicked.address, std::int64_t(host->display)};
            instance->invoke("activate", args, cancellation);
            if (!current(clicked) || stopped() || !staged)
                return;
            auto &model = *live();
            if (std::holds_alternative<Connect>(*staged))
                pending = clicked;
            else if (std::holds_alternative<Remove>(*staged)) {
                auto addresses = model.links;
                addresses.erase(addresses.begin() + static_cast<std::ptrdiff_t>(index));
                auto next = prepareRows(model, addresses);
                installRows(std::move(next));
                model.links.swap(addresses);
            } else if (auto *display = std::get_if<Display>(&*staged)) {
                auto host = std::find_if(model.hosts.begin(), model.hosts.end(),
                                         [&](const auto &h) { return h.address == clicked.address; });
                const auto tip = displayTips[display->value];
                controls[index][2]->tooltip = tip;
                buttons->requestTooltip(tip, now);
                host->display = display->value;
                rows[index].display = display->value;
            } else {
                const auto &notice = std::get<Notice>(*staged);
                if (messages->show(notice.title, notice.body, now))
                    ownedDialog = buttons->get("msgbox_title");
            }
        } catch (const std::exception &why) {
            fail(why);
        }
    }
    void pointer(std::size_t index, unsigned kind, PointerAction action) {
        if (!live() || messages->visible() || !buttons->contains(controls[index][kind]))
            return;
        const bool valid = index < rows.size() && current({index, rows[index].address});
        if (kind == 0 && !valid)
            return;
        if (action == PointerAction::Down)
            buttons->press(controls[index][kind]);
        else if (action == PointerAction::Move) {
            buttons->highlight(controls[index][kind]);
            const auto tip = kind == 0   ? connectTip
                             : kind == 1 ? removeTip
                             : valid     ? displayTips[live()->findHost(rows[index].address)->display]
                                         : "";
            controls[index][kind]->tooltip = tip;
            buttons->requestTooltip(tip, now);
        } else
            activate(index, kind == 0 ? "connect" : kind == 1 ? "remove" : "display");
    }
};
Links::Links(const IcuData &data, const ContentSet &content, std::string locale, const FontSet &fonts,
             ButtonManager &buttons, MessageBox &messages, GameSession &session, const SessionState &initial,
             const Resources &resources, int height, bool force, ScriptCancellation cancellation) {
    if (height < 310 || height > 16384)
        throw std::invalid_argument("Unsupported Links screen height");
    const auto selected = content.behavior(behavior);
    const auto found = selected.declaration.exports.find("activate");
    if (selected.declaration.stateSchema || !selected.requirements.contains("desktop-links-v1") ||
        selected.declaration.exports.size() != 1 || found == selected.declaration.exports.end() ||
        found->second.arguments != std::vector{ScriptKind::String, ScriptKind::String, ScriptKind::Integer} ||
        found->second.result != ScriptKind::Nil)
        throw std::runtime_error("Links requires desktop-links-v1 and activate(string,string,integer) -> nil");
    _state = std::make_shared<State>(data, content, std::move(locale), fonts, buttons, messages, session, initial,
                                     height, force, std::move(cancellation));
    auto &state = *_state;
    for (auto name : headingIds)
        if (buttons.get(name))
            throw std::runtime_error("Links heading is already registered");
    for (int i = 0; i < state.capacity; ++i)
        for (unsigned kind = 0; kind < 3; ++kind)
            if (buttons.get(id(kind, i)))
                throw std::runtime_error("Links row is already registered");
    state.rows = state.prepareRows(initial, initial.links);
    const std::array headingKeys{"links.title", "links.subtitle"};
    for (unsigned i = 0; i < 2; ++i)
        state.headings[i] = prepareRemoteText(
            data, fonts, content.catalogs().lookup(state.locale, std::string("org.hackerelite.base:") + headingKeys[i]),
            i ? RemoteTextStyle::Subtitle : RemoteTextStyle::Title, headingBounds[i], state.reference);
    const auto text = [&](std::string_view key) {
        return content.catalogs()
            .lookup(state.locale, std::string("org.hackerelite.base:") + std::string(key))
            .message.text;
    };
    state.connectTip = text("links.connect.tooltip");
    state.removeTip = text("links.remove.tooltip");
    const std::array tipKeys{"links.display.hidden.tooltip", "links.display.normal.tooltip",
                             "links.display.coloured.tooltip"};
    buttons.validateTooltip(state.connectTip);
    buttons.validateTooltip(state.removeTip);
    for (unsigned i = 0; i < 3; ++i) {
        state.displayTips[i] = text(tipKeys[i]);
        buttons.validateTooltip(state.displayTips[i]);
    }
    const std::array stems{"close", "link", "add"};
    const std::array suffixes{"", "_h", "_c"};
    for (unsigned kind = 0; kind < 3; ++kind)
        for (unsigned mode = 0; mode < 3; ++mode) {
            const auto path = std::string("graphics/") + stems[kind] + suffixes[mode] + ".tif";
            state.images[kind][mode] = decodeTiff(resources.read(path), path);
        }
    const std::weak_ptr<State> weak = _state;
    const auto owner = [weak] {
        auto s = weak.lock();
        if (!s || !s->invoking || !s->current(*s->invoking))
            throw std::runtime_error("Links hosts require a current activate call");
        return s;
    };
    state.instance = content.activate(
        behavior,
        {{"request_connect",
          {},
          ScriptKind::Nil,
          [owner](std::span<const ScriptValue>) -> ScriptValue {
              owner()->stage(Connect{});
              return {};
          }},
         {"remove",
          {},
          ScriptKind::Nil,
          [owner](std::span<const ScriptValue>) -> ScriptValue {
              owner()->stage(Remove{});
              return {};
          }},
         {"set_display",
          {ScriptKind::Integer},
          ScriptKind::Nil,
          [owner](std::span<const ScriptValue> args) -> ScriptValue {
              const auto value = std::get<std::int64_t>(args[0]);
              if (value < 0 || value > 2)
                  throw std::runtime_error("Link display must be 0..2");
              owner()->stage(Display{static_cast<unsigned>(value)});
              return {};
          }},
         {"show_message",
          {ScriptKind::String, ScriptKind::String},
          ScriptKind::Nil,
          [owner](std::span<const ScriptValue> args) -> ScriptValue {
              auto s = owner();
              s->stage(Notice{s->content->lookup(behavior, s->locale, std::get<std::string>(args[0])),
                              s->content->lookup(behavior, s->locale, std::get<std::string>(args[1]))});
              return {};
          }}},
        state.cancellation);
    if (state.stopped())
        throw std::runtime_error("Links preparation cancelled");
    for (unsigned i = 0; i < 2; ++i) {
        auto b = buttons.add(headingIds[i], headingBounds[i]);
        state.headingControls[i] = b;
        b->caption = state.headings[i].text;
        for (auto action : {PointerAction::Move, PointerAction::Down, PointerAction::Up})
            b->on(action, {});
    }
    state.controls.resize(state.capacity);
    for (std::size_t i = 0; i < state.controls.size(); ++i) {
        const int y = 145 + static_cast<int>(i) * 15;
        const std::array bounds{SDL_Rect{30, y, state.width, 14}, SDL_Rect{15, y, 13, 13},
                                SDL_Rect{state.width + 34, y, 13, 13}};
        for (unsigned kind = 0; kind < 3; ++kind) {
            auto b = buttons.add(id(kind, i), bounds[kind]);
            state.controls[i][kind] = b;
            for (auto action : {PointerAction::Move, PointerAction::Down, PointerAction::Up})
                b->on(action, [weak, i, kind, action](Button &) {
                    if (auto s = weak.lock())
                        s->pointer(i, kind, action);
                });
        }
    }
    state.installRows(std::move(state.rows));
}
Links::~Links() { cancel(); }
std::vector<std::shared_ptr<Button>> Links::registrations() const {
    std::vector<std::shared_ptr<Button>> result;
    for (const auto &entry : _state->buttons->drawing()) {
        const auto control = _state->buttons->get(entry.button->id());
        const bool heading = std::ranges::find(_state->headingControls, control) != _state->headingControls.end();
        const bool row = std::ranges::any_of(_state->controls, [&](const auto &buttons) {
            return std::ranges::find(buttons, control) != buttons.end();
        });
        if (heading || row)
            result.push_back(control);
    }
    return result;
}
void Links::start() noexcept {
    if (!_state->stopped() && !_state->started) {
        _state->revision = _state->session->revision();
        _state->started = true;
    }
}
void Links::cancel() {
    _state->cancelled = true;
    _state->pending.reset();
    _state->instance->cancel();
    _state->closeOwned();
    for (const auto &b : _state->headingControls)
        _state->buttons->remove(b);
    for (const auto &row : _state->controls)
        for (const auto &b : row)
            _state->buttons->remove(b);
}
void Links::setEventTime(std::uint32_t now) noexcept { _state->now = now; }
void Links::event(SDL_Renderer &renderer, const SDL_Event &event, std::uint32_t now) {
    if (_state->live()) {
        _state->now = now;
        _state->buttons->event(renderer, event);
    }
}
void Links::update(std::uint32_t now) {
    auto &s = *_state;
    if (!s.live() || s.failed)
        return;
    s.now = now;
    try {
        s.installRows(s.prepareRows(*s.live(), s.live()->links));
    } catch (const std::exception &why) {
        s.fail(why);
    }
}
std::optional<LinkRequest> Links::takeRequest() {
    auto pending = std::exchange(_state->pending, {});
    return pending && !_state->buttons->get("worldmap_largemap") && _state->current(*pending)
               ? std::optional(LinkRequest{pending->index, std::move(pending->address)})
               : std::nullopt;
}
std::optional<std::string> Links::takeError() { return std::exchange(_state->error, {}); }
LinksView::LinksView(SDL_Renderer &renderer, const FontSet &fonts, const Theme &theme, const Links &links)
    : _renderer(&renderer), _fonts(&fonts), _headings(renderer, fonts, theme),
      _legacy(renderer, fonts.get(FontRole::Small)), _shaped(renderer, fonts.cascade(FontRole::Small)),
      _background(theme.color("Background").rgb()), _foreground(theme.color("DefaultText").rgb()),
      _border(theme.color("PanelHighlightBorder").rgb()) {
    for (unsigned i = 0; i < 3; ++i)
        for (unsigned j = 0; j < 3; ++j)
            _icons[i][j] = std::make_unique<ImageTexture>(renderer, links._state->images[i][j]);
    for (unsigned i = 0; i < 2; ++i)
        _rows[i] = std::make_unique<ImageTexture>(
            renderer, makeButtonBackground(links._state->width, 14, theme.color(i ? "DarkPanelB" : "DarkPanelA"),
                                           theme.color(i ? "DarkPanelA" : "DarkPanelB")));
}
void LinksView::draw(const Links &links) {
    const auto &s = *links._state;
    if (s.fonts != _fonts)
        throw std::invalid_argument("Links view requires its preparation's fonts");
    if (s.stopped() || (s.started && !s.live()))
        return;
    const bool clipped = SDL_RenderClipEnabled(_renderer);
    SDL_Rect old{};
    check(SDL_GetRenderClipRect(_renderer, &old));
    SDL_BlendMode blend;
    check(SDL_GetRenderDrawBlendMode(_renderer, &blend));
    struct Restore {
        SDL_Renderer *r;
        bool clipped;
        SDL_Rect clip;
        SDL_BlendMode blend;
        ~Restore() {
            SDL_SetRenderClipRect(r, clipped ? &clip : nullptr);
            SDL_SetRenderDrawBlendMode(r, blend);
        }
    } restore{_renderer, clipped, old, blend};
    check(SDL_SetRenderDrawBlendMode(_renderer, SDL_BLENDMODE_NONE));
    for (unsigned i = 0; i < 2; ++i)
        if (s.buttons->contains(s.headingControls[i]))
            _headings.draw(s.headings[i]);
    for (std::size_t i = 0; i < s.controls.size(); ++i) {
        for (unsigned kind = 0; kind < 3; ++kind) {
            const auto &b = s.controls[i][kind];
            if (!s.buttons->contains(b))
                continue;
            check(SDL_SetRenderClipRect(_renderer, nullptr));
            check(SDL_SetRenderDrawColor(_renderer, _background.r, _background.g, _background.b, 255));
            const SDL_FRect bounds{float(b->bounds.x), float(b->bounds.y), float(b->bounds.w), float(b->bounds.h)};
            check(SDL_RenderFillRect(_renderer, &bounds));
            if (i >= s.rows.size())
                continue;
            const auto &row = s.rows[i];
            const auto state = s.buttons->state(b);
            if (kind == 0) {
                _rows[i % 2]->draw(b->bounds.x, b->bounds.y, ImageDrawMode::Opaque);
                const auto text = [&](const std::string &value, const std::optional<TextBox> &shaped, int x) {
                    const int baseline = b->bounds.y + 10;
                    check(SDL_SetRenderClipRect(_renderer, nullptr));
                    if (!shaped)
                        _legacy.drawLegacy(value, x, baseline, _foreground);
                    else {
                        const auto &box = *shaped;
                        const auto &line = box.lines.front();
                        const SDL_Rect clip{box.bounds.x, baseline - box.above, box.bounds.w, box.above + box.below};
                        check(SDL_SetRenderClipRect(_renderer, &clip));
                        const int pen =
                            line.rightToLeft ? box.bounds.x + box.bounds.w - line.right : box.bounds.x - line.left;
                        _shaped.drawShaped(line.shaped.runs, pen, baseline, _foreground);
                    }
                };
                text(row.address, row.addressShaped, b->bounds.x + 10);
                text(row.name, row.shaped, b->bounds.x + 120);
                if (state == ButtonState::Highlighted) {
                    check(SDL_SetRenderClipRect(_renderer, nullptr));
                    check(SDL_SetRenderDrawColor(_renderer, _border.r, _border.g, _border.b, 255));
                    const auto r = b->bounds;
                    const std::array edges{SDL_FRect{float(r.x), float(r.y), float(r.w), 1},
                                           SDL_FRect{float(r.x), float(r.y + r.h - 1), float(r.w), 1},
                                           SDL_FRect{float(r.x), float(r.y), 1, float(r.h)},
                                           SDL_FRect{float(r.x + r.w - 1), float(r.y), 1, float(r.h)}};
                    check(SDL_RenderFillRects(_renderer, edges.data(), edges.size()));
                }
            } else if (kind == 1 || row.display) {
                check(SDL_SetRenderClipRect(_renderer, &b->bounds));
                const unsigned image = kind == 1 ? 0 : row.display == 1 ? 1 : 2;
                _icons[image][state == ButtonState::Pressed       ? 2
                              : state == ButtonState::Highlighted ? 1
                                                                  : 0]
                    ->draw(b->bounds.x, b->bounds.y, ImageDrawMode::Opaque);
            }
        }
    }
}
} // namespace HackerElite
