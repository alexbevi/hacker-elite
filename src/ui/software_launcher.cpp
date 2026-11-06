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

#include "ui/software_launcher.h"
#include "audio/resource_key.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <map>
#include <utility>

namespace HackerElite {
namespace {
constexpr auto behavior = "org.hackerelite.base:desktop.software";
using Kind = ScriptKind;
enum class MenuKind { Category, Program, Version };
struct Row {
    std::int64_t key = 0;
    std::string identity, tooltip, mode;
    float version = 0, selection = 0;
    RemoteText label;
    std::optional<RemoteText> suffix;
    SDL_Rect origin;
    int targetY;
    float rate;
    std::uint32_t start, duration;
    std::shared_ptr<Button> control;
};
struct Menu {
    MenuKind kind;
    std::vector<Row> rows;
};
struct Anchor {
    int row;
    bool watch;
};
struct Notice {
    CatalogSelection title, body;
};
struct Stage {
    std::optional<Menu> menu;
    std::optional<Anchor> anchor;
    std::optional<std::int64_t> category;
    std::optional<Notice> notice;
    bool close = false;
};
void check(bool ok) {
    if (!ok)
        throw std::runtime_error(SDL_GetError());
}
std::string id(MenuKind kind, std::int64_t key) {
    return std::string(kind == MenuKind::Category  ? "hud_swmenu "
                       : kind == MenuKind::Program ? "hud_software "
                                                   : "hud_version ") +
           std::to_string(key);
}
void translate(RemoteText &text, int dy) {
    text.bounds.y += dy;
    if (text.shaped) {
        text.shaped->bounds.y += dy;
        if (text.shaped->baseline)
            *text.shaped->baseline += dy;
    }
}
float displayedVersion(const Message &format, float value) {
    // Native selection reparses the one-decimal caption into a float. Keep that
    // protocol independent of translated labels and locale-specific numerals.
    const auto bytes = format.format({{"version", double(value)}});
    unsigned tenths = 0;
    for (const auto c : bytes) {
        if (c >= '0' && c <= '9')
            tenths = tenths * 10 + static_cast<unsigned>(c - '0');
        else if (c != '.')
            throw std::runtime_error("Cannot normalize software version");
    }
    return static_cast<float>(double(tenths) / 10.0);
}
} // namespace
struct SoftwareLauncher::State : std::enable_shared_from_this<State> {
    SDL_Renderer *renderer;
    const IcuData *data;
    const ContentSet *content;
    const FontSet *fonts;
    ButtonManager *buttons;
    MessageBox *messages;
    GameSession *session;
    std::string locale, agent;
    std::uint64_t revision;
    bool reference, cancelled = false, failed = false;
    ScriptCancellation cancellation;
    std::unique_ptr<BehaviorInstance> instance;
    ButtonBackgrounds backgrounds;
    RemoteTextPainter text;
    Message canonicalVersion;
    std::vector<Row> categories, programs, versions;
    std::vector<SessionSoftware> items;
    std::optional<Stage> staged;
    SoundCommandQueue sounds;
    std::optional<std::string> error;
    std::weak_ptr<Button> dialog;
    std::string call, browseKind;
    std::int64_t selectedCategory = 0;
    int currentProgram = -1;
    bool watching = false;
    std::uint32_t now, watchStarted = 0;
    SDL_Rect anchor{};
    State(SDL_Renderer &r, const IcuData &d, const ContentSet &c, std::string language, const FontSet &f,
          const Theme &theme, ButtonManager &b, MessageBox &m, GameSession &s, std::uint32_t time, bool localized,
          ScriptCancellation token)
        : renderer(&r), data(&d), content(&c), fonts(&f), buttons(&b), messages(&m), session(&s),
          locale(std::move(language)), agent(s.state()->profile.registration.name), revision(s.revision()),
          reference(!localized && locale == "en"), cancellation(std::move(token)), backgrounds(r, theme),
          text(r, f, theme), canonicalVersion(d, "en", "{version,number,::.0 rounding-mode-half-even group-off}",
                                              {{"version", ArgumentType::Number}}),
          now(time) {}
    ~State() { cancel(); }
    bool live() const {
        const auto *model = session->state();
        return !cancelled && !(cancellation && cancellation->load()) && model && model->bootComplete &&
               session->revision() == revision && model->profile.registration.name == agent;
    }
    std::vector<std::shared_ptr<Button>> registrations() const {
        std::vector<std::shared_ptr<Button>> result;
        for (const auto *rows : {&categories, &programs, &versions})
            for (const auto &row : *rows)
                result.push_back(row.control);
        return result;
    }
    bool registered() const {
        for (const auto *rows : {&categories, &programs, &versions})
            for (const auto &row : *rows)
                if (!buttons->contains(row.control))
                    return false;
        return true;
    }
    void remove(std::vector<Row> &rows) {
        for (const auto &row : rows)
            buttons->remove(row.control);
        rows.clear();
    }
    void close() {
        watching = false;
        currentProgram = -1;
        selectedCategory = 0;
        remove(versions);
        remove(programs);
        remove(categories);
    }
    void cancel() {
        cancelled = true;
        close();
        sounds.clear();
        if (instance)
            instance->cancel();
        if (auto owned = dialog.lock(); owned && buttons->contains(owned))
            messages->close();
        dialog.reset();
    }
    void guard(std::string_view required = {}) const {
        if (!live() || failed || !staged || (!required.empty() && call != required))
            throw std::runtime_error("Software host requires its active exported call");
    }
    const SessionSoftware &item(std::int64_t index) const {
        guard();
        if (index < 0 || static_cast<std::uint64_t>(index) >= items.size())
            throw std::runtime_error("Software snapshot index is out of range");
        return items[static_cast<std::size_t>(index)];
    }
    CatalogSelection lookup(std::string_view name) const { return content->lookup(behavior, locale, name); }
    RemoteText prepare(CatalogSelection value, RemoteTextStyle style, SDL_Rect rect) const {
        return prepareRemoteText(*data, *fonts, value, style, rect, reference);
    }
    void fail(const std::exception &why) {
        failed = true;
        watching = false;
        sounds.discardStaged();
        instance->cancel();
        error = why.what();
        if (messages->show(content->catalogs().lookup(locale, "org.hackerelite.base:ui.action.failed.title"),
                           content->catalogs().lookup(locale, "org.hackerelite.base:ui.action.failed.body"), now))
            dialog = buttons->get("msgbox_title");
    }
    void appendRow(Row row, std::int64_t duration, std::string_view labelId, std::string_view versionId = {}) {
        auto &menu = *staged->menu;
        if (duration < 0 || duration > std::numeric_limits<std::int32_t>::max())
            throw std::runtime_error("Software motion must be 0..2147483647 ms");
        const auto index = menu.rows.size();
        if (index >= (menu.kind == MenuKind::Category ? 7u : 256u))
            throw std::runtime_error("Software menu exceeds its row limit");
        if (menu.kind != MenuKind::Category)
            row.key = static_cast<std::int64_t>(index);
        else if (std::ranges::any_of(menu.rows, [&](const Row &old) { return old.key == row.key; }))
            throw std::runtime_error("Duplicate software category");
        row.origin = menu.kind == MenuKind::Category
                         ? SDL_Rect{3, 678, 100, 15}
                         : SDL_Rect{anchor.x + anchor.w + 2, anchor.y, menu.kind == MenuKind::Program ? 140 : 120, 15};
        row.targetY = menu.kind == MenuKind::Category ? 576 + static_cast<int>(index) * 17
                                                      : anchor.y - static_cast<int>(index) * 17;
        row.start = now;
        row.duration = static_cast<std::uint32_t>(duration);
        row.rate = duration ? static_cast<float>(row.targetY - row.origin.y) / static_cast<float>(duration) : 0;
        buttons->validateTooltip(row.tooltip);
        // Text is prepared at the anchor and translated with the moving control.
        const int x = row.origin.x, y = row.origin.y;
        row.label = prepare(lookup(labelId),
                            menu.kind == MenuKind::Category ? RemoteTextStyle::Button : RemoteTextStyle::SoftwareLabel,
                            menu.kind == MenuKind::Category ? row.origin : SDL_Rect{x + 5, y, row.origin.w - 35, 15});
        if (!versionId.empty()) {
            const auto value = content->format(behavior, locale, versionId, {{"version", double(row.version)}});
            row.suffix = prepare(value, RemoteTextStyle::SoftwareLabel, {x + row.origin.w - 30, y, 30, 15});
        }
        menu.rows.push_back(std::move(row));
    }
    void publishMenu(Menu menu) {
        std::vector<std::shared_ptr<Button>> removed;
        const auto collect = [&](const auto &rows) {
            for (const auto &row : rows)
                removed.push_back(row.control);
        };
        if (menu.kind == MenuKind::Category)
            collect(categories);
        if (menu.kind != MenuKind::Version)
            collect(programs);
        collect(versions);
        ButtonManager::Replacement replacement(*buttons, removed);
        const auto weak = weak_from_this();
        for (auto &row : menu.rows) {
            const auto name = id(menu.kind, row.key);
            if (buttons->get(name))
                throw std::runtime_error("Software control is already owned");
            row.control = buttons->add(name, row.origin);
            row.control->caption = row.label.text + (row.suffix ? row.suffix->text : "");
            row.control->tooltip = row.tooltip;
            const auto kind = menu.kind;
            const auto key = row.key;
            const std::weak_ptr<Button> control = row.control;
            if (kind == MenuKind::Category) {
                row.control->on(PointerAction::Up, {});
                if (row.mode != "click")
                    row.control->on(PointerAction::Down, {});
            } else
                row.control->on(PointerAction::Up, [weak, kind, key, control](Button &) {
                    if (auto s = weak.lock())
                        s->activate(kind, key, control.lock());
                });
            if (kind != MenuKind::Version)
                row.control->on(PointerAction::Move, [weak, kind, key, control](Button &) {
                    if (auto s = weak.lock())
                        s->browse(kind, key, control.lock());
                });
        }
        if (menu.kind == MenuKind::Category) {
            categories = std::move(menu.rows);
            programs.clear();
            versions.clear();
        } else if (menu.kind == MenuKind::Program) {
            programs = std::move(menu.rows);
            versions.clear();
        } else
            versions = std::move(menu.rows);
        replacement.commit(ButtonManager::Replacement::Interaction::Retain);
    }
    void invoke(std::string operation, std::span<const ScriptValue> args) {
        if (!live() || failed)
            return;
        if (staged)
            throw std::logic_error("Software invocation is already active");
        call = std::move(operation);
        staged.emplace();
        sounds.discardStaged();
        struct Invocation {
            State &s;
            explicit Invocation(State &state) : s(state) {}
            Invocation(const Invocation &) = delete;
            ~Invocation() {
                s.staged.reset();
                s.call.clear();
                s.items.clear();
                s.sounds.discardStaged();
            }
        } invocation(*this);
        try {
            if (!registered())
                throw std::runtime_error("Software registrations changed");
            session->state()->validate(*content);
            items = session->state()->gateway.software;
            std::ranges::sort(items, {}, &SessionSoftware::slot);
            instance->invoke(call, args, cancellation);
            if (!live()) {
                cancel();
                return;
            }
            if (call == "start" && (!staged->menu || staged->menu->rows.empty()) && !staged->notice)
                throw std::runtime_error("Software start requires categories or a notice");
            if (staged->close && (staged->menu || staged->anchor || staged->category))
                throw std::runtime_error("Software close conflicts with presentation");
            if (staged->menu && staged->menu->kind == MenuKind::Program &&
                (!staged->anchor || staged->anchor->row != -1 || !staged->category))
                throw std::runtime_error(
                    "A new software program menu requires category selection and a cleared anchor");
            sounds.preparePublication();
            if (staged->notice) {
                if (staged->menu || staged->anchor || staged->category ||
                    !messages->show(staged->notice->title, staged->notice->body, now))
                    throw std::runtime_error("Software notice could not publish");
                dialog = buttons->get("msgbox_title");
            }
            if (staged->menu)
                publishMenu(std::move(*staged->menu));
            if (staged->category)
                selectedCategory = *staged->category;
            if (staged->anchor) {
                currentProgram = staged->anchor->row;
                watching = staged->anchor->watch;
                if (watching)
                    watchStarted = now;
            }
            if (staged->close)
                close();
            sounds.publish();
        } catch (const std::exception &why) {
            if (call == "start")
                throw;
            fail(why);
        }
    }
    void browse(MenuKind kind, std::int64_t key, const std::shared_ptr<Button> &control) {
        if (!live() || failed || messages->visible() || !buttons->contains(control))
            return;
        browseKind = kind == MenuKind::Category ? "category" : "program";
        anchor = control->bounds;
        const auto title =
            kind == MenuKind::Program ? programs.at(static_cast<std::size_t>(key)).identity : std::string{};
        const std::array<ScriptValue, 3> args{browseKind, key, title};
        invoke("browse", args);
        if (!failed && live() && buttons->contains(control))
            buttons->hover(control, now);
    }
    void activate(MenuKind kind, std::int64_t key, const std::shared_ptr<Button> &control) {
        if (!live() || failed || messages->visible() || !buttons->contains(control))
            return;
        const auto &row = (kind == MenuKind::Program ? programs : versions).at(static_cast<std::size_t>(key));
        const std::array<ScriptValue, 2> args{row.identity, double(row.selection)};
        invoke("activate", args);
    }
};

SoftwareLauncher::SoftwareLauncher(SDL_Renderer &renderer, const IcuData &data, const ContentSet &content,
                                   std::string locale, const FontSet &fonts, const Theme &theme, ButtonManager &buttons,
                                   MessageBox &messages, GameSession &session, std::uint32_t now, bool localized,
                                   ScriptCancellation cancellation) {
    if (!session.state() || !session.state()->bootComplete)
        throw std::runtime_error("Software requires a booted session");
    if (!SDL_GetRenderWindow(&renderer))
        throw std::invalid_argument("Software requires a window renderer");
    const auto selected = content.behavior(behavior);
    const std::map<std::string, std::vector<Kind>> exports{{"start", {}},
                                                           {"browse", {Kind::String, Kind::Integer, Kind::String}},
                                                           {"advance", {Kind::Integer, Kind::Boolean, Kind::String}},
                                                           {"activate", {Kind::String, Kind::Number}},
                                                           {"dismiss", {Kind::String}}};
    if (!selected.requirements.contains("desktop-software-v1") || selected.declaration.stateSchema ||
        selected.declaration.exports.size() != exports.size())
        throw std::runtime_error("Software requires desktop-software-v1 and transient exports");
    for (const auto &[name, arguments] : exports) {
        const auto op = selected.declaration.exports.find(name);
        if (op == selected.declaration.exports.end() || op->second.arguments != arguments ||
            op->second.result != Kind::Nil)
            throw std::runtime_error("Invalid software export signature");
    }
    _state = std::make_shared<State>(renderer, data, content, std::move(locale), fonts, theme, buttons, messages,
                                     session, now, localized, std::move(cancellation));
    const auto owner = [weak = std::weak_ptr<State>(_state)] {
        auto s = weak.lock();
        if (!s)
            throw std::runtime_error("Software owner is inactive");
        s->guard();
        return s;
    };
    std::vector<ScriptHostFunction> hosts{
        {"count",
         {},
         Kind::Integer,
         [owner](std::span<const ScriptValue>) -> ScriptValue { return std::int64_t(owner()->items.size()); }},
        {"title",
         {Kind::Integer},
         Kind::String,
         [owner](std::span<const ScriptValue> a) -> ScriptValue {
             auto s = owner();
             return s->item(std::get<std::int64_t>(a[0])).title;
         }},
        {"version",
         {Kind::Integer},
         Kind::Number,
         [owner](std::span<const ScriptValue> a) -> ScriptValue {
             auto s = owner();
             return double(s->item(std::get<std::int64_t>(a[0])).version);
         }},
        {"menu",
         {Kind::String},
         Kind::Nil,
         [owner](std::span<const ScriptValue> a) -> ScriptValue {
             auto s = owner();
             const auto &kind = std::get<std::string>(a[0]);
             if (s->staged->menu || s->staged->notice || s->staged->close)
                 throw std::runtime_error("Software accepts one menu per call");
             MenuKind type;
             if (kind == "category" && s->call == "start")
                 type = MenuKind::Category;
             else if (kind == "program" && s->call == "browse" && s->browseKind == "category")
                 type = MenuKind::Program;
             else if (kind == "version" &&
                      (s->call == "advance" || (s->call == "browse" && s->browseKind == "program")))
                 type = MenuKind::Version;
             else
                 throw std::runtime_error("Software menu is invalid in this phase");
             s->staged->menu = Menu{type, {}};
             return {};
         }},
        {"category",
         {Kind::Integer, Kind::String, Kind::String, Kind::String, Kind::Integer},
         Kind::Nil,
         [owner](std::span<const ScriptValue> a) -> ScriptValue {
             auto s = owner();
             s->guard("start");
             const auto key = std::get<std::int64_t>(a[0]);
             const auto &mode = std::get<std::string>(a[3]);
             if (!s->staged->menu || s->staged->menu->kind != MenuKind::Category || key < 1 || key > 65535 ||
                 (mode != "no-press" && mode != "click"))
                 throw std::runtime_error("Invalid software category");
             Row row{};
             row.key = key;
             row.mode = mode;
             row.tooltip = s->lookup(std::get<std::string>(a[2])).message.text;
             s->appendRow(std::move(row), std::get<std::int64_t>(a[4]), std::get<std::string>(a[1]));
             return {};
         }},
        {"entry",
         {Kind::Integer, Kind::String, Kind::String, Kind::String, Kind::Integer},
         Kind::Nil,
         [owner](std::span<const ScriptValue> a) -> ScriptValue {
             auto s = owner();
             if (!s->staged->menu || s->staged->menu->kind == MenuKind::Category)
                 throw std::runtime_error("Software entry requires a staged program/version menu");
             const auto &item = s->item(std::get<std::int64_t>(a[0]));
             Row row{};
             row.identity = item.title;
             row.version = item.version;
             row.selection = displayedVersion(s->canonicalVersion, item.version);
             row.tooltip = s->lookup(std::get<std::string>(a[3])).message.text;
             s->appendRow(std::move(row), std::get<std::int64_t>(a[4]), std::get<std::string>(a[1]),
                          std::get<std::string>(a[2]));
             return {};
         }},
        {"select_category",
         {Kind::Integer},
         Kind::Nil,
         [owner](std::span<const ScriptValue> a) -> ScriptValue {
             auto s = owner();
             s->guard("browse");
             const auto key = std::get<std::int64_t>(a[0]);
             if (s->browseKind != "category" || !s->staged->menu || s->staged->menu->kind != MenuKind::Program ||
                 s->staged->category ||
                 (key != 0 && !std::ranges::any_of(s->categories, [&](const auto &row) { return row.key == key; })))
                 throw std::runtime_error("Invalid software category selection");
             s->staged->category = key;
             return {};
         }},
        {"anchor",
         {Kind::Integer, Kind::Boolean},
         Kind::Nil,
         [owner](std::span<const ScriptValue> a) -> ScriptValue {
             auto s = owner();
             const auto row = std::get<std::int64_t>(a[0]);
             const auto watch = std::get<bool>(a[1]);
             if ((s->call != "browse" && s->call != "advance") || s->staged->anchor || row < -1 ||
                 row >= static_cast<std::int64_t>(s->programs.size()) || (row == -1 && watch))
                 throw std::runtime_error("Invalid software anchor");
             s->staged->anchor = Anchor{static_cast<int>(row), watch};
             return {};
         }},
        {"close",
         {},
         Kind::Nil,
         [owner](std::span<const ScriptValue>) -> ScriptValue {
             auto s = owner();
             if ((s->call != "dismiss" && s->call != "activate") || s->staged->close || s->staged->notice)
                 throw std::runtime_error("Invalid software close");
             s->staged->close = true;
             return {};
         }},
        {"notice",
         {Kind::String, Kind::String, Kind::String},
         Kind::Nil,
         [owner](std::span<const ScriptValue> a) -> ScriptValue {
             auto s = owner();
             s->guard("start");
             if (s->staged->menu || s->staged->notice)
                 throw std::runtime_error("Software notice conflicts with presentation");
             s->staged->notice = Notice{s->lookup(std::get<std::string>(a[0])),
                                        s->content->format(behavior, s->locale, std::get<std::string>(a[1]),
                                                           {{"program", std::get<std::string>(a[2])}})};
             return {};
         }},
        {"unavailable",
         {Kind::String, Kind::Number, Kind::String, Kind::String, Kind::String},
         Kind::Nil,
         [owner](std::span<const ScriptValue> a) -> ScriptValue {
             auto s = owner();
             s->guard("activate");
             const auto &title = std::get<std::string>(a[0]);
             const auto version = std::get<double>(a[1]);
             if (s->staged->close || s->staged->notice ||
                 !std::ranges::any_of(s->session->state()->gateway.software, [&](const auto &item) {
                     return item.title == title && double(item.version) == version;
                 }))
                 throw std::runtime_error("Software launch no longer matches installed inventory");
             const auto label = s->lookup(std::get<std::string>(a[2])).message.text;
             s->staged->notice = Notice{s->lookup(std::get<std::string>(a[3])),
                                        s->content->format(behavior, s->locale, std::get<std::string>(a[4]),
                                                           {{"program", label}, {"version", version}})};
             s->staged->close = true;
             return {};
         }},
        {"play_sound", {Kind::String, Kind::Number}, Kind::Nil, [owner](std::span<const ScriptValue> a) -> ScriptValue {
             auto s = owner();
             const auto gain = std::get<double>(a[1]);
             if (!s->staged->menu || !std::isfinite(gain) || gain < 0 || gain > 1)
                 throw std::runtime_error("Software sound requires a staged menu and gain 0..1");
             s->sounds.stage(
                 PlaySound{Detail::audioResourceKey(std::get<std::string>(a[0])), static_cast<float>(gain)});
             return {};
         }}};
    _state->instance = content.activate(behavior, std::move(hosts), _state->cancellation);
    _state->invoke("start", {});
}
SoftwareLauncher::~SoftwareLauncher() = default;
void SoftwareLauncher::setEventTime(std::uint32_t now) noexcept { _state->now = now; }
bool SoftwareLauncher::visible() const { return _state->live() && !_state->categories.empty(); }
void SoftwareLauncher::event(const SDL_Event &source, std::uint32_t now) {
    auto &s = *_state;
    s.now = now;
    if (!visible() || s.failed || s.messages->visible() || source.type != SDL_EVENT_MOUSE_BUTTON_UP ||
        source.button.button != SDL_BUTTON_LEFT ||
        source.button.windowID != SDL_GetWindowID(SDL_GetRenderWindow(s.renderer)))
        return;
    auto e = source;
    check(SDL_ConvertEventToRenderCoordinates(s.renderer, &e));
    const auto x = std::floor(double(e.button.x)), y = std::floor(double(e.button.y));
    if (!std::isfinite(x) || !std::isfinite(y) || x < std::numeric_limits<int>::min() ||
        x > std::numeric_limits<int>::max() || y < std::numeric_limits<int>::min() ||
        y > std::numeric_limits<int>::max())
        throw std::runtime_error("Software pointer exceeds logical range");
    if (x < 0 || y < 0 || x >= 1024 || y >= 768 || !s.buttons->findAt({static_cast<int>(x), static_cast<int>(y)})) {
        const std::array<ScriptValue, 1> args{std::string("blank")};
        s.invoke("dismiss", args);
    }
}
void SoftwareLauncher::update(std::uint32_t now) {
    auto &s = *_state;
    s.now = now;
    if (!s.live()) {
        s.cancel();
        return;
    }
    if (s.failed)
        return;
    try {
        if (!s.registered())
            throw std::runtime_error("Software registrations changed");
        for (auto *rows : {&s.categories, &s.programs, &s.versions})
            for (auto &row : *rows) {
                const auto elapsed = now - row.start;
                if (elapsed >= 0x80000000u)
                    continue;
                const int y =
                    elapsed >= row.duration ? row.targetY : row.origin.y + static_cast<int>(double(elapsed) * row.rate);
                const int dy = y - row.control->bounds.y;
                translate(row.label, dy);
                if (row.suffix)
                    translate(*row.suffix, dy);
                row.control->bounds.y = y;
            }
        if (s.watching && s.session->state()->speed && now - s.watchStarted < 0x80000000u) {
            const auto &row = s.programs.at(static_cast<std::size_t>(s.currentProgram));
            s.anchor = row.control->bounds;
            const std::array<ScriptValue, 3> args{std::int64_t(now - s.watchStarted),
                                                  s.buttons->getCurrentButton() == row.control, row.identity};
            s.invoke("advance", args);
        }
    } catch (const std::exception &why) {
        if (!s.failed)
            s.fail(why);
    }
}
void SoftwareLauncher::draw() {
    auto &s = *_state;
    if (!s.live() || !s.registered())
        return;
    const bool clipped = SDL_RenderClipEnabled(s.renderer);
    SDL_Rect previous{};
    check(SDL_GetRenderClipRect(s.renderer, &previous));
    struct Clip {
        SDL_Renderer *r;
        bool enabled;
        SDL_Rect rect;
        ~Clip() { SDL_SetRenderClipRect(r, enabled ? &rect : nullptr); }
    } restore{s.renderer, clipped, previous};
    for (const auto *rows : {&s.categories, &s.programs, &s.versions})
        for (const auto &row : *rows) {
            const auto bounds = row.control->bounds;
            if (bounds.x < 0 || bounds.y < 0)
                continue;
            check(SDL_SetRenderClipRect(s.renderer, nullptr));
            auto state = s.buttons->state(row.control);
            const bool category = rows == &s.categories;
            if (category && row.key == s.selectedCategory && state == ButtonState::Normal)
                state = ButtonState::Highlighted;
            s.backgrounds.button(bounds, state);
            const auto opacity =
                category || state != ButtonState::Normal || (rows == &s.programs && row.key == s.currentProgram) ? 255
                                                                                                                 : 217;
            s.text.draw(row.label, static_cast<std::uint8_t>(opacity));
            if (row.suffix)
                s.text.draw(*row.suffix, static_cast<std::uint8_t>(opacity));
        }
}
std::optional<std::string> SoftwareLauncher::takeError() { return std::exchange(_state->error, {}); }
void SoftwareLauncher::raise() {
    auto &s = *_state;
    if (!s.live())
        return;
    for (const auto *rows : {&s.categories, &s.programs, &s.versions})
        for (const auto &row : *rows)
            if (s.buttons->contains(row.control))
                s.buttons->bringToFront(row.control->id());
}
bool SoftwareLauncher::animating() const {
    const auto &s = *_state;
    if (!s.live() || s.failed)
        return false;
    for (const auto *rows : {&s.categories, &s.programs, &s.versions})
        for (const auto &row : *rows)
            if (s.now - row.start < row.duration)
                return true;
    return false;
}
std::vector<SoundCommand> SoftwareLauncher::takeSoundCommands() {
    auto result = _state->sounds.take();
    return _state->live() ? std::move(result) : std::vector<SoundCommand>{};
}
void SoftwareLauncher::cancel() { _state->cancel(); }
} // namespace HackerElite
