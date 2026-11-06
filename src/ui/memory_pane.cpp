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

namespace HackerElite {
namespace {
constexpr auto behavior = "org.hackerelite.base:desktop.memory";
constexpr int rowCount = 48;
constexpr SDL_Rect panel{725, 187, 296, 533}, titleBounds{728, 190, 289, 15}, capacityBounds{728, 210, 289, 15};
SDL_Rect rowBounds(int index) { return {733, 237 + index * 10, 264, 10}; }
void check(bool ok) {
    if (!ok)
        throw std::runtime_error(SDL_GetError());
}
struct Row {
    int palette = -1, group = 0;
    bool first = false, last = false, supplied = false;
    std::optional<RemoteText> number, label, version, notice;
};
struct Page {
    std::optional<RemoteText> capacity;
    std::array<Row, rowCount> rows;
};
bool sameInventory(const SessionGateway &a, const SessionGateway &b) {
    return a.memory == b.memory && a.software.size() == b.software.size() &&
           std::equal(a.software.begin(), a.software.end(), b.software.begin(), [](const auto &a, const auto &b) {
               return a.title == b.title && a.slot == b.slot && a.size == b.size && a.version == b.version;
           });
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
    int queryOffset;
    ScriptCancellation cancellation;
    std::weak_ptr<State> self;
    std::unique_ptr<BehaviorInstance> instance;
    std::unique_ptr<ScrollBar> scroll;
    std::unique_ptr<ScrollBarView> scrollView;
    std::vector<std::shared_ptr<Button>> controls;
    std::optional<RemoteText> title;
    ScrollBarText scrollText;
    std::string closeTooltip;
    Page page, staged;
    ButtonBackgrounds backgrounds;
    RemoteTextPainter painter;
    std::array<std::array<std::unique_ptr<ImageTexture>, 2>, 4> bars;
    std::unique_ptr<ImageTexture> white;
    Rgb border;
    std::weak_ptr<Button> dialog;
    std::optional<std::string> error;
    std::uint32_t now;
    enum class Call { None, Start, Refresh, Activate } call = Call::None;
    std::optional<int> highlight;
    bool stagedClose = false, requested = false, failed = false, cancelled = false, publishing = false;
    State(SDL_Renderer &r, const IcuData &d, const ContentSet &c, const FontSet &f, const Theme &t, ButtonManager &b,
          MessageBox &m, GameSession &s, std::string language, MemoryViewState initial, std::uint32_t time, bool force,
          ScriptCancellation token)
        : renderer(&r), data(d), content(&c), fonts(&f), buttons(&b), messages(&m), session(&s),
          snapshot(s.state()->gateway), locale(std::move(language)), agent(s.state()->profile.registration.name),
          revision(s.revision()), reference(!force && locale == "en"), view(initial),
          queryOffset(std::clamp(initial.offset, 0, std::max(0, int(snapshot.memory) - rowCount))),
          cancellation(std::move(token)), backgrounds(r, t), painter(r, f, t), border(t.color("PanelBorder").rgb()),
          now(time) {}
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
        if (instance)
            instance->cancel();
        if (auto b = dialog.lock(); b && buttons->contains(b))
            messages->close();
        dialog.reset();
        scrollView.reset();
        scroll.reset();
        for (const auto &b : controls)
            buttons->remove(b);
    }
    void reading() const {
        if (!live() || failed || (call != Call::Start && call != Call::Refresh && call != Call::Activate))
            throw std::runtime_error("Memory host requires an active exported call");
    }
    void presenting() const {
        reading();
        if (call != Call::Start && call != Call::Refresh)
            throw std::runtime_error("Memory presentation requires start/refresh");
    }
    RemoteText text(CatalogSelection selection, RemoteTextStyle style, SDL_Rect bounds) {
        return prepareRemoteText(data, *fonts, selection, style, bounds, reference);
    }
    Row &row(std::int64_t index) {
        if (index < 1 || index > rowCount)
            throw std::runtime_error("Memory row index out of range");
        return staged.rows[std::size_t(index - 1)];
    }
    const SessionSoftware &software(std::int64_t index) const {
        if (index < 1 || static_cast<std::uint64_t>(index) > snapshot.software.size())
            throw std::runtime_error("Memory software index out of range");
        return snapshot.software[std::size_t(index - 1)];
    }
    void invoke(std::string_view operation, std::span<const ScriptValue> args = {}) {
        if (!live() || failed || (operation == "activate" && messages->visible()))
            return;
        if (call != Call::None)
            throw std::logic_error("Memory invocation is already active");
        call = operation == "start" ? Call::Start : operation == "refresh" ? Call::Refresh : Call::Activate;
        staged = {};
        highlight.reset();
        stagedClose = false;
        struct Invocation {
            State &s;
            explicit Invocation(State &owner) : s(owner) {}
            Invocation(const Invocation &) = delete;
            ~Invocation() {
                s.call = Call::None;
                s.staged = {};
                s.highlight.reset();
                s.stagedClose = false;
            }
        } invocation(*this);
        try {
            if (call != Call::Start && !registered())
                throw std::runtime_error("Memory registrations changed");
            instance->invoke(operation, args, cancellation);
            if (!live())
                throw std::runtime_error("Memory owner was cancelled");
            if (call == Call::Start || call == Call::Refresh) {
                if (!title || !staged.capacity ||
                    std::ranges::any_of(staged.rows, [](const auto &r) { return !r.supplied; }))
                    throw std::runtime_error("Memory presentation requires a title, capacity and every visible row");
                auto capacityCaption = staged.capacity->text;
                page = std::move(staged);
                if (controls.size() > 2)
                    controls[2]->caption.swap(capacityCaption);
            } else if (highlight)
                view.hoveredGroup = *highlight;
            else if (stagedClose)
                requested = true;
        } catch (const std::exception &why) {
            instance->cancel();
            requested = false;
            if (call == Call::Start)
                throw;
            failed = true;
            error = why.what();
            if (messages->show(content->catalogs().lookup(locale, "org.hackerelite.base:ui.action.failed.title"),
                               content->catalogs().lookup(locale, "org.hackerelite.base:ui.action.failed.body"), now))
                dialog = buttons->get("msgbox_title");
        }
    }
    void activate(std::string action, int index) {
        const std::array<ScriptValue, 2> args{std::move(action), std::int64_t(index)};
        invoke("activate", args);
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
        queryOffset = std::clamp(offset, 0, std::max(0, int(snapshot.memory) - rowCount));
        invoke("refresh");
        publishing = true;
        if (failed || !live()) {
            snapshot = std::move(old);
            queryOffset = view.offset;
        } else
            view.offset = queryOffset;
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
    const auto selected = content.behavior(behavior);
    if (!selected.requirements.contains("desktop-memory-v1") || selected.declaration.stateSchema ||
        selected.declaration.exports.size() != 3)
        throw std::runtime_error("Memory requires desktop-memory-v1 and transient start/refresh/activate exports");
    for (const auto name : {"start", "refresh", "activate"}) {
        const auto it = selected.declaration.exports.find(name);
        const auto args = name == std::string_view("activate") ? std::vector{ScriptKind::String, ScriptKind::Integer}
                                                               : std::vector<ScriptKind>{};
        if (it == selected.declaration.exports.end() || it->second.arguments != args ||
            it->second.result != ScriptKind::Nil)
            throw std::runtime_error("Memory requires start()/refresh()/activate(string,integer) -> nil");
    }
    _state = std::make_shared<State>(renderer, data, content, fonts, theme, buttons, messages, session,
                                     std::move(locale), initial, now, force, std::move(cancellation));
    auto &s = *_state;
    s.self = _state;
    const auto owner = [weak = s.self] {
        auto s = weak.lock();
        if (!s || !s->live())
            throw std::runtime_error("Memory owner is inactive");
        s->reading();
        return s;
    };
    std::vector<ScriptHostFunction> hosts{
        {"present",
         {ScriptKind::String, ScriptKind::String, ScriptKind::String, ScriptKind::String, ScriptKind::String},
         ScriptKind::Nil,
         [owner](std::span<const ScriptValue> a) -> ScriptValue {
             auto s = owner();
             if (s->call != State::Call::Start || s->title)
                 throw std::runtime_error("Memory title requires start, once");
             s->title = s->text(s->content->lookup(behavior, s->locale, std::get<std::string>(a[0])),
                                RemoteTextStyle::Button, titleBounds);
             std::array<std::string, 4> tips;
             for (unsigned i = 0; i < 4; ++i) {
                 tips[i] = s->content->lookup(behavior, s->locale, std::get<std::string>(a[i + 1])).message.text;
                 s->buttons->validateTooltip(tips[i]);
             }
             s->closeTooltip = std::move(tips[0]);
             s->scrollText = {std::move(tips[1]), std::move(tips[2]), std::move(tips[3])};
             return {};
         }},
        {"value",
         {ScriptKind::String},
         ScriptKind::Integer,
         [owner](std::span<const ScriptValue> a) -> ScriptValue {
             auto s = owner();
             const auto &field = std::get<std::string>(a[0]);
             if (field == "capacity")
                 return std::int64_t(s->snapshot.memory);
             if (field == "software-count")
                 return std::int64_t(s->snapshot.software.size());
             if (field == "rows")
                 return std::int64_t(rowCount);
             if (field == "offset")
                 return std::int64_t(s->queryOffset);
             throw std::runtime_error("Unknown memory field");
         }},
        {"software_title",
         {ScriptKind::Integer},
         ScriptKind::String,
         [owner](std::span<const ScriptValue> a) -> ScriptValue {
             return owner()->software(std::get<std::int64_t>(a[0])).title;
         }},
        {"software_version",
         {ScriptKind::Integer},
         ScriptKind::Number,
         [owner](std::span<const ScriptValue> a) -> ScriptValue {
             return double(owner()->software(std::get<std::int64_t>(a[0])).version);
         }},
        {"capacity",
         {ScriptKind::String, ScriptKind::Integer},
         ScriptKind::Nil,
         [owner](std::span<const ScriptValue> a) -> ScriptValue {
             auto s = owner();
             s->presenting();
             if (s->staged.capacity)
                 throw std::runtime_error("Memory capacity already supplied");
             s->staged.capacity = s->text(s->content->format(behavior, s->locale, std::get<std::string>(a[0]),
                                                             {{"memory", std::get<std::int64_t>(a[1])}}),
                                          RemoteTextStyle::LocalText, capacityBounds);
             return {};
         }},
        {"row",
         {ScriptKind::Integer, ScriptKind::String, ScriptKind::Integer, ScriptKind::Boolean, ScriptKind::Boolean,
          ScriptKind::String, ScriptKind::Integer},
         ScriptKind::Nil,
         [owner](std::span<const ScriptValue> a) -> ScriptValue {
             auto s = owner();
             s->presenting();
             const auto index = std::get<std::int64_t>(a[0]);
             auto &row = s->row(index);
             if (row.supplied)
                 throw std::runtime_error("Memory row already supplied");
             const auto &style = std::get<std::string>(a[1]);
             constexpr std::array<std::string_view, 5> styles{"hidden", "empty", "data", "program", "other"};
             const auto found = std::find(styles.begin(), styles.end(), style);
             if (found == styles.end())
                 throw std::runtime_error("Unknown memory style");
             const auto group = std::get<std::int64_t>(a[2]);
             if (group < 0 || group > 256)
                 throw std::runtime_error("Memory group out of range");
             row.palette = int(found - styles.begin()) - 1;
             row.group = int(group);
             row.first = std::get<bool>(a[3]);
             row.last = std::get<bool>(a[4]);
             const auto &id = std::get<std::string>(a[5]);
             const auto slot = std::get<std::int64_t>(a[6]);
             if (row.palette < 0) {
                 if (group || row.first || row.last || !id.empty() || slot)
                     throw std::runtime_error("Hidden memory row has unused arguments");
             } else {
                 if (slot < 0 || slot > 65535)
                     throw std::runtime_error("Memory slot number out of range");
                 auto b = rowBounds(int(index - 1));
                 b.w = 30;
                 b.h = 15;
                 row.number = s->text(s->content->format(behavior, s->locale, id, {{"slot", slot}}),
                                      RemoteTextStyle::MemoryIndex, b);
             }
             row.supplied = true;
             return {};
         }},
        {"label",
         {ScriptKind::Integer, ScriptKind::String, ScriptKind::String, ScriptKind::String, ScriptKind::Number},
         ScriptKind::Nil,
         [owner](std::span<const ScriptValue> a) -> ScriptValue {
             auto s = owner();
             s->presenting();
             const auto index = std::get<std::int64_t>(a[0]);
             auto &row = s->row(index);
             if (!row.supplied || row.palette < 0 || row.label)
                 throw std::runtime_error("Memory label requires one supplied visible row");
             auto b = rowBounds(int(index - 1));
             b.x += 30;
             b.w = 1024 - b.x;
             b.h = 15;
             row.label = s->text(s->content->format(behavior, s->locale, std::get<std::string>(a[1]),
                                                    {{"title", std::get<std::string>(a[2])}}),
                                 RemoteTextStyle::MemoryLabel, b);
             const auto &versionId = std::get<std::string>(a[3]);
             const auto version = std::get<double>(a[4]);
             if (!versionId.empty()) {
                 b.x = 974;
                 b.w = 50;
                 row.version = s->text(s->content->format(behavior, s->locale, versionId, {{"version", version}}),
                                       RemoteTextStyle::MemoryLabel, b);
             } else if (version != 0)
                 throw std::runtime_error("Unused memory version must be zero");
             return {};
         }},
        {"notice",
         {ScriptKind::Integer, ScriptKind::String},
         ScriptKind::Nil,
         [owner](std::span<const ScriptValue> a) -> ScriptValue {
             auto s = owner();
             s->presenting();
             const auto index = std::get<std::int64_t>(a[0]);
             auto &row = s->row(index);
             if (row.supplied)
                 throw std::runtime_error("Memory row already supplied");
             auto b = rowBounds(int(index - 1));
             b.w = 1024 - b.x;
             b.h = 15;
             row.notice = s->text(s->content->lookup(behavior, s->locale, std::get<std::string>(a[1])),
                                  RemoteTextStyle::MemoryLabel, b);
             row.supplied = true;
             return {};
         }},
        {"highlight",
         {ScriptKind::Integer},
         ScriptKind::Nil,
         [owner](std::span<const ScriptValue> a) -> ScriptValue {
             auto s = owner();
             const auto group = std::get<std::int64_t>(a[0]);
             if (s->call != State::Call::Activate || s->highlight || s->stagedClose || group < 0 || group > 256)
                 throw std::runtime_error("Memory highlight requires one active intent and group 0..256");
             s->highlight = int(group);
             return {};
         }},
        {"request_close", {}, ScriptKind::Nil, [owner](std::span<const ScriptValue>) -> ScriptValue {
             auto s = owner();
             if (s->call != State::Call::Activate || s->highlight || s->stagedClose)
                 throw std::runtime_error("Memory close requires one active intent");
             s->stagedClose = true;
             return {};
         }}};
    for (const auto field : {"slot", "size"})
        hosts.push_back({std::string("software_") + field,
                         {ScriptKind::Integer},
                         ScriptKind::Integer,
                         [owner, field](std::span<const ScriptValue> a) -> ScriptValue {
                             const auto &item = owner()->software(std::get<std::int64_t>(a[0]));
                             return std::int64_t(field == std::string_view("slot") ? item.slot : item.size);
                         }});
    s.instance = content.activate(behavior, std::move(hosts), s.cancellation);
    s.invoke("start");
    if (!s.live())
        throw std::runtime_error("Memory start cancelled");
    constexpr int width = 234;
    for (unsigned style = 0; style < 4; ++style)
        for (unsigned hover = 0; hover < 2; ++hover) {
            Image image{width, 10, std::vector<std::uint8_t>(width * 10 * 4)};
            const float lr = style == 0   ? .3f
                             : style == 1 ? .2f
                             : style == 2 ? .8f
                                          : .4f,
                        lg = style == 0   ? .3f
                             : style == 1 ? .8f
                             : style == 2 ? .2f
                                          : .4f,
                        lb = style == 0   ? .5f
                             : style == 1 ? .2f
                             : style == 2 ? .2f
                                          : .4f;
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
            s->activate("close", 0);
    });
    auto capacity = add("memory_capacity", capacityBounds);
    capacity->caption = s.page.capacity->text;
    for (auto action : {PointerAction::Move, PointerAction::Down, PointerAction::Up})
        capacity->on(action, {});
    for (int i = 0; i < rowCount; ++i) {
        auto row = add("memory_block " + std::to_string(i), rowBounds(i));
        row->on(PointerAction::Up, {});
        row->on(PointerAction::Move, [weak = s.self, i](Button &) {
            if (auto s = weak.lock(); s && s->live() && s->registered() && !s->messages->visible()) {
                s->buttons->highlight(s->controls[std::size_t(i) + 3]);
                s->activate("hover", i + 1);
            }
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
    s.scroll->setIndex(s.queryOffset);
    s.view.offset = s.queryOffset;
    s.scrollView = std::make_unique<ScrollBarView>(renderer, theme, *s.scroll);
    s.publishing = false;
    transaction.commit(ButtonManager::Replacement::Interaction::Retain);
}
MemoryPane::~MemoryPane() = default;
void MemoryPane::setEventTime(std::uint32_t now) noexcept { _state->now = now; }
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
