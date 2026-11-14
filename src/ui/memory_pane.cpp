/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#include "ui/memory_pane.h"
#include <algorithm>
#include <cmath>
#include <utility>
#include <type_traits>

namespace HackerElite {
namespace {
constexpr int rowCount = 48;
constexpr SDL_Rect panel{725, 187, 296, 533}, titleBounds{728, 190, 289, 15}, capacityBounds{728, 210, 289, 15};
SDL_Rect rowBounds(int index) { return {733, 237 + index * 10, 264, 10}; }
void check(bool ok) {
    if (!ok)
        throw std::runtime_error(SDL_GetError());
}
struct Row {
    int palette = -1, group = 0;
    bool first = false, last = false;
    std::optional<RemoteText> number, label, version, notice;
};
struct Page {
    std::optional<RemoteText> capacity;
    std::array<Row, rowCount> rows;
};
bool sameInventory(const SessionGateway &a, const SessionGateway &b) {
    return a.memory == b.memory && a.files == b.files;
}
} // namespace
struct MemoryPane::State {
    SDL_Renderer *renderer;
    IcuData data;
    const ContentSet *content;
    const FontSet *fonts;
    ButtonManager *buttons;
    MessageBox *messages;
    GameSession *session;
    SessionGateway snapshot;
    std::string locale, agent;
    std::uint64_t revision;
    bool reference;
    MemoryViewState view;
    ScriptCancellation cancellation;
    std::weak_ptr<State> self;
    std::unique_ptr<ScrollBar> scroll;
    std::unique_ptr<ScrollBarView> scrollView;
    std::vector<std::shared_ptr<Button>> controls;
    std::optional<RemoteText> title;
    ScrollBarText scrollText;
    std::string closeTooltip;
    Page page;
    ButtonBackgrounds backgrounds;
    RemoteTextPainter painter;
    std::array<std::array<std::unique_ptr<ImageTexture>, 2>, 4> bars;
    std::unique_ptr<ImageTexture> white;
    Rgb border;
    std::weak_ptr<Button> dialog;
    std::optional<std::string> error;
    std::uint32_t now;
    bool requested = false, failed = false, cancelled = false, publishing = false;
    State(SDL_Renderer &r, const IcuData &d, const ContentSet &c, const FontSet &f, const Theme &t, ButtonManager &b,
          MessageBox &m, GameSession &s, std::string language, MemoryViewState initial, std::uint32_t time, bool force,
          ScriptCancellation token)
        : renderer(&r), data(d), content(&c), fonts(&f), buttons(&b), messages(&m), session(&s),
          snapshot(s.state()->gateway), locale(std::move(language)), agent(s.state()->profile.registration.name),
          revision(s.revision()), reference(!force && locale == "en"), view(initial),
          cancellation(std::move(token)), backgrounds(r, t), painter(r, f, t), border(t.color("PanelBorder").rgb()),
          now(time) {
        view.offset = std::clamp(view.offset, 0, std::max(0, int(snapshot.memory) - rowCount));
    }
    ~State() { cancel(); }
    bool live() const {
        const auto *s = session->state();
        return !cancelled && !(cancellation && cancellation->load()) && s && s->bootComplete &&
               session->revision() == revision && s->profile.registration.name == agent;
    }
    bool registered() const {
        return std::ranges::all_of(controls, [&](const auto &b) { return buttons->contains(b); }) &&
               (!scroll ||
                std::ranges::all_of(scroll->registrations(), [&](const auto &b) { return buttons->contains(b); }));
    }
    void cancel() {
        cancelled = true;
        requested = false;
        if (auto b = dialog.lock(); b && buttons->contains(b))
            messages->close();
        dialog.reset();
        scrollView.reset();
        scroll.reset();
        for (const auto &b : controls)
            buttons->remove(b);
    }
    CatalogSelection catalog(std::string_view key, const MessageArguments &arguments = {}) const {
        const auto id = "org.hackerelite.base:desktop.memory." + std::string(key);
        return arguments.empty() ? content->catalogs().lookup(locale, id)
                                 : content->catalogs().format(locale, id, arguments);
    }
    RemoteText text(CatalogSelection selection, RemoteTextStyle style, SDL_Rect bounds) {
        return prepareRemoteText(data, *fonts, selection, style, bounds, reference);
    }
    static int groupAt(const SessionGateway &inventory, int slot) {
        if (slot < 0 || slot >= int(inventory.memory)) return 0;
        return inventory.files.memory()[slot] + 1;
    }
    int groupAt(int slot) const { return groupAt(snapshot, slot); }
    Page prepare(int offset, const SessionGateway &inventory) {
        Page candidate;
        candidate.capacity = text(catalog("capacity", {{"memory", std::int64_t(inventory.memory)}}),
                                  RemoteTextStyle::LocalText, capacityBounds);
        for (int index = 0; index < rowCount; ++index) {
            auto &row = candidate.rows[std::size_t(index)];
            auto b = rowBounds(index);
            const auto slot = offset + index;
            if (slot >= int(inventory.memory)) {
                if (slot == int(inventory.memory) * 5) {
                    b.w = 1024 - b.x;
                    b.h = 15;
                    row.notice = text(catalog("ruined"), RemoteTextStyle::MemoryLabel, b);
                }
                continue;
            }
            row.group = groupAt(inventory, slot);
            const auto *stored = inventory.files.at(row.group - 1);
            row.palette = !stored ? 0 : stored->data.type == 2 ? 1 : stored->data.type == 1 ? 2 : 3;
            row.first = row.group && groupAt(inventory, slot - 1) != row.group;
            row.last = row.group && groupAt(inventory, slot + 1) != row.group;
            b.w = 30;
            b.h = 15;
            row.number = text(catalog("slot", {{"slot", std::int64_t(slot)}}), RemoteTextStyle::MemoryIndex, b);
            if (row.first) {
                const auto &file = stored->data;
                b.x += 30;
                b.w = 1024 - b.x;
                row.label = text(catalog("file", {{"title", file.title}}), RemoteTextStyle::MemoryLabel, b);
                b.x = 974;
                b.w = 50;
                if (file.type == 2)
                    row.version = text(catalog("version", {{"version", double(file.version)}}),
                                       RemoteTextStyle::MemoryLabel, b);
            }
        }
        return candidate;
    }
    void failure(const std::exception &why) {
        if (failed)
            return;
        failed = true;
        requested = false;
        error = why.what();
        if (messages->show(content->catalogs().lookup(locale, "org.hackerelite.base:ui.action.failed.title"),
                           content->catalogs().lookup(locale, "org.hackerelite.base:ui.action.failed.body"), now))
            dialog = buttons->get("msgbox_title");
    }
    bool inputReady() const { return live() && !failed && !requested && !messages->visible(); }
    void preflight(const Page &candidate) {
        const bool clipped = SDL_RenderClipEnabled(renderer);
        SDL_Rect clip{};
        check(SDL_GetRenderClipRect(renderer, &clip));
        struct Restore {
            SDL_Renderer *renderer;
            bool clipped;
            SDL_Rect clip;
            ~Restore() { SDL_SetRenderClipRect(renderer, clipped ? &clip : nullptr); }
        } restore{renderer, clipped, clip};
        painter.draw(*candidate.capacity);
        for (const auto &row : candidate.rows)
            for (const auto *value : {&row.number, &row.label, &row.version, &row.notice})
                if (*value) painter.draw(**value);
    }
    void click(int index) {
        if (!inputReady()) return;
        try {
            if (!registered()) throw std::runtime_error("Memory registrations changed");
            if (!sameInventory(snapshot, session->state()->gateway)) {
                refresh(view.offset);
                return;
            }
            const auto slot = view.offset + index;
            const auto *file = snapshot.files.atMemory(slot);
            const auto bounds = rowBounds(index);
            auto pending = session->prepareGatewayFileTarget(
                {file ? std::optional(file->id) : std::nullopt, slot, FileTargetPosition{bounds.x, bounds.y, bounds.h}});
            if (const auto *bank = pending.bankAfter()) {
                auto next = snapshot;
                next.files = *bank;
                auto candidate = prepare(view.offset, next);
                auto caption = candidate.capacity->text;
                preflight(candidate);
                if (!live() || !registered()) throw std::runtime_error("Memory target preparation is stale");
                session->commitFileTarget(pending);
                static_assert(std::is_nothrow_move_assignable_v<Page> &&
                              std::is_nothrow_move_assignable_v<SessionGateway>);
                snapshot = std::move(next);
                page = std::move(candidate);
                controls[2]->caption.swap(caption);
            } else session->commitFileTarget(pending);
        } catch (const std::exception &why) {
            failure(why);
        }
    }
    void close() {
        if (!inputReady())
            return;
        try {
            if (!registered())
                throw std::runtime_error("Memory registrations changed");
            requested = true;
        } catch (const std::exception &why) {
            failure(why);
        }
    }
    void hover(int index) {
        if (!inputReady())
            return;
        try {
            if (!registered())
                throw std::runtime_error("Memory registrations changed");
            buttons->highlight(controls[std::size_t(index) + 3]);
            view.hoveredGroup = groupAt(view.offset + index);
        } catch (const std::exception &why) {
            failure(why);
        }
    }
    void refresh(int offset) {
        if (publishing)
            return;
        if (!live() || failed) {
            if (scroll) {
                publishing = true;
                scroll->setIndex(view.offset);
                publishing = false;
            }
            return;
        }
        auto old = std::move(snapshot);
        snapshot = session->state()->gateway;
        const auto nextOffset = std::clamp(offset, 0, std::max(0, int(snapshot.memory) - rowCount));
        try {
            if (!registered())
                throw std::runtime_error("Memory registrations changed");
            auto candidate = prepare(nextOffset, snapshot);
            if (!live())
                throw std::runtime_error("Memory owner was cancelled");
            auto caption = candidate.capacity->text;
            page = std::move(candidate);
            controls[2]->caption.swap(caption);
            view.offset = nextOffset;
        } catch (const std::exception &why) {
            snapshot = std::move(old);
            failure(why);
        }
        publishing = true;
        scroll->setNumItems(int(snapshot.memory));
        scroll->setIndex(view.offset);
        publishing = false;
    }
};
MemoryPane::MemoryPane(SDL_Renderer &renderer, const IcuData &data, const ContentSet &content, std::string locale,
                       const FontSet &fonts, const Theme &theme, ButtonManager &buttons, MessageBox &messages,
                       GameSession &session, const Resources &resources, MemoryViewState initial, std::uint32_t now,
                       bool force, ScriptCancellation cancellation) {
    if (!session.state() || !session.state()->bootComplete)
        throw std::runtime_error("Memory requires a live session");
    _state = std::make_shared<State>(renderer, data, content, fonts, theme, buttons, messages, session,
                                     std::move(locale), initial, now, force, std::move(cancellation));
    auto &s = *_state;
    s.self = _state;
    s.title = s.text(s.catalog("title"), RemoteTextStyle::Button, titleBounds);
    s.closeTooltip = s.catalog("close.tooltip").message.text;
    s.scrollText = {s.catalog("scroll.up").message.text, s.catalog("scroll.track").message.text,
                    s.catalog("scroll.down").message.text};
    for (const auto *tip : {&s.closeTooltip, &s.scrollText.up, &s.scrollText.track, &s.scrollText.down})
        buttons.validateTooltip(*tip);
    s.page = s.prepare(s.view.offset, s.snapshot);
    if (!s.live())
        throw std::runtime_error("Memory was cancelled during preparation");
    constexpr int width = 234;
    constexpr std::array leftColors{std::array{.3f, .3f, .5f}, std::array{.8f, .2f, .2f},
                                    std::array{.2f, .8f, .2f}, std::array{.4f, .4f, .4f}};
    for (unsigned style = 0; style < 4; ++style)
        for (unsigned hover = 0; hover < 2; ++hover) {
            Image image{width, 10, std::vector<std::uint8_t>(width * 10 * 4)};
            const auto [lr, lg, lb] = leftColors[style];
            for (int x = 0; x < width; ++x) {
                const float w = (x + .125f) / width, right = hover ? .6f : .3f;
                for (int y = 0; y < 10; ++y) {
                    auto *p = image.rgba.data() + (y * width + x) * 4;
                    p[0] = std::uint8_t((lr + (right - lr) * w) * 255 + .5f);
                    p[1] = std::uint8_t((lg + (right - lg) * w) * 255 + .5f);
                    p[2] = std::uint8_t((lb + (.8f - lb) * w) * 255 + .5f);
                    p[3] = 217;
                }
            }
            s.bars[style][hover] = std::make_unique<ImageTexture>(renderer, image);
        }
    s.white = std::make_unique<ImageTexture>(renderer, Image{1, 1, {255, 255, 255, 217}});
    auto images = std::make_shared<ScrollBarImages>();
    constexpr std::array suffixes{"", "_h", "_c"};
    for (unsigned i = 0; i < 3; ++i)
        for (unsigned direction = 0; direction < 2; ++direction) {
            const auto path = std::string("graphics/") + (direction ? "down" : "up") + suffixes[i] + ".tif";
            (direction ? images->down : images->up)[i] =
                std::make_shared<const Image>(decodeTiff(resources.read(path), path));
        }
    ButtonManager::Replacement transaction(buttons, {});
    const auto add = [&](std::string id, SDL_Rect bounds) {
        if (buttons.get(id))
            throw std::runtime_error("Memory control is already owned");
        auto b = buttons.add(std::move(id), bounds);
        s.controls.push_back(b);
        return b;
    };
    auto background = add("memory_background", panel);
    for (auto action : {PointerAction::Move, PointerAction::Down, PointerAction::Up})
        background->on(action, {});
    auto title = add("memory_title", titleBounds);
    title->caption = s.title->text;
    title->tooltip = s.closeTooltip;
    title->on(PointerAction::Up, [weak = s.self](Button &) {
        if (auto s = weak.lock())
            s->close();
    });
    auto capacity = add("memory_capacity", capacityBounds);
    capacity->caption = s.page.capacity->text;
    for (auto action : {PointerAction::Move, PointerAction::Down, PointerAction::Up})
        capacity->on(action, {});
    for (int i = 0; i < rowCount; ++i) {
        auto row = add("memory_block " + std::to_string(i), rowBounds(i));
        row->on(PointerAction::Up, [weak = s.self, i](Button &) {
            if (auto s = weak.lock()) s->click(i);
        });
        row->on(PointerAction::Move, [weak = s.self, i](Button &) {
            if (auto s = weak.lock())
                s->hover(i);
        });
    }
    s.publishing = true;
    s.scroll = std::make_unique<ScrollBar>(
        buttons, "memory_scroll", SDL_Rect{1002, 237, 15, 480}, rowCount, images,
        [weak = s.self](int offset) {
            if (auto s = weak.lock())
                s->refresh(offset);
        },
        s.scrollText);
    s.scroll->setNumItems(int(s.snapshot.memory));
    s.scroll->setIndex(s.view.offset);
    s.scrollView = std::make_unique<ScrollBarView>(renderer, theme, *s.scroll);
    s.publishing = false;
    transaction.commit(ButtonManager::Replacement::Interaction::Retain);
}
MemoryPane::~MemoryPane() = default;
void MemoryPane::setEventTime(std::uint32_t now) noexcept { _state->now = now; }
void MemoryPane::publishWorld(const SessionState &preview, const std::function<void()> &publish) {
    auto &s = *_state;
    if (!s.live() || !s.registered() || s.failed) throw std::logic_error("World update has a stale Memory pane");
    if (sameInventory(s.snapshot, preview.gateway)) { publish(); return; }
    auto inventory = preview.gateway;
    auto page = s.prepare(s.view.offset, inventory);
    auto caption = page.capacity->text;
    s.preflight(page);
    if (!s.live() || !s.registered()) throw std::logic_error("Memory world preparation is stale");
    publish();
    static_assert(std::is_nothrow_move_assignable_v<Page> && std::is_nothrow_move_assignable_v<SessionGateway>);
    s.snapshot = std::move(inventory); s.page = std::move(page); s.controls[2]->caption.swap(caption);
}
void MemoryPane::update(std::uint32_t now) {
    _state->now = now;
    if (_state->live() && !_state->failed && !sameInventory(_state->snapshot, _state->session->state()->gateway))
        _state->refresh(_state->view.offset);
}
void MemoryPane::event(const SDL_Event &event) {
    if (_state->live() && ((!_state->failed && !_state->messages->visible()) ||
                          event.type == SDL_EVENT_MOUSE_BUTTON_UP || event.type == SDL_EVENT_WINDOW_FOCUS_LOST))
        _state->scroll->event(*_state->renderer, event);
}
bool MemoryPane::takeCloseRequest() { return _state->live() && std::exchange(_state->requested, false); }
std::optional<std::string> MemoryPane::takeError() { return std::exchange(_state->error, {}); }
void MemoryPane::cancel() { _state->cancel(); }
MemoryViewState MemoryPane::viewState() const { return _state->view; }
std::vector<std::shared_ptr<Button>> MemoryPane::registrations() const {
    auto result = _state->controls;
    const auto &scroll = _state->scroll->registrations();
    result.insert(result.end(), scroll.begin(), scroll.end());
    return result;
}
void MemoryPane::draw() {
    auto &s = *_state;
    if (!s.live() || !s.registered())
        return;
    const bool clipped = SDL_RenderClipEnabled(s.renderer);
    SDL_Rect previous{};
    check(SDL_GetRenderClipRect(s.renderer, &previous));
    SDL_BlendMode blend;
    check(SDL_GetRenderDrawBlendMode(s.renderer, &blend));
    struct Restore {
        SDL_Renderer *r;
        bool enabled;
        SDL_Rect clip;
        SDL_BlendMode blend;
        ~Restore() {
            SDL_SetRenderClipRect(r, enabled ? &clip : nullptr);
            SDL_SetRenderDrawBlendMode(r, blend);
        }
    } restore{s.renderer, clipped, previous, blend};
    check(SDL_SetRenderClipRect(s.renderer, nullptr));
    check(SDL_SetRenderDrawBlendMode(s.renderer, SDL_BLENDMODE_NONE));
    s.backgrounds.panel(panel);
    check(SDL_SetRenderDrawColor(s.renderer, s.border.r, s.border.g, s.border.b, 255));
    const SDL_FRect frame{float(panel.x), float(panel.y), float(panel.w), float(panel.h)};
    check(SDL_RenderRect(s.renderer, &frame));
    s.backgrounds.button(titleBounds, s.buttons->state(s.controls[1]));
    s.painter.draw(*s.title);
    s.painter.draw(*s.page.capacity);
    for (int i = 0; i < rowCount; ++i) {
        const auto &row = s.page.rows[i];
        const auto b = rowBounds(i);
        if (row.notice) {
            s.painter.draw(*row.notice);
            continue;
        }
        if (row.palette < 0)
            continue;
        s.painter.draw(*row.number);
        check(SDL_SetRenderClipRect(s.renderer, nullptr));
        s.bars[std::size_t(row.palette)][s.buttons->state(s.controls[std::size_t(i) + 3]) == ButtonState::Highlighted]
            ->draw(b.x + 30, b.y, ImageDrawMode::Blend);
        if (row.group && row.group == s.view.hoveredGroup) {
            s.white->draw(b.x + 30, b.y, 1, 10, ImageDrawMode::Blend);
            s.white->draw(b.x + b.w - 1, b.y, 1, 10, ImageDrawMode::Blend);
            if (row.first)
                s.white->draw(b.x + 30, b.y, b.w - 31, 1, ImageDrawMode::Blend);
            if (row.last)
                s.white->draw(b.x + 30, b.y + 9, b.w - 31, 1, ImageDrawMode::Blend);
        }
        if (row.label)
            s.painter.draw(*row.label, 217);
        if (row.version)
            s.painter.draw(*row.version, 217);
    }
    s.scrollView->draw(*s.scroll);
}
} // namespace HackerElite
