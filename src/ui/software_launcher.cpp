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
#include <algorithm>
#include <cmath>
#include <limits>
#include <map>
#include <set>
#include <utility>

namespace HackerElite {
namespace {
enum class Operation { Start, Browse, Advance, Activate, Dismiss };
struct ProgramDescription {
    std::string_view identity, label;
};
// Known software captions are catalog-owned; canonical titles remain matching values.
constexpr std::array programDescriptions{
    ProgramDescription{"File_Copier", "program.file_copier"},
    ProgramDescription{"File_Deleter", "program.file_deleter"},
    ProgramDescription{"Proxy_Disable", "program.proxy_disable"},
    ProgramDescription{"Tutorial", "program.tutorial"}};
constexpr std::array<int, 7> categoryKeys{1, 2, 3, 4, 5, 6, 10};
constexpr std::array<std::string_view, 7> categoryNames{"files", "drivers", "security", "crackers", "bypassers", "lan", "other"};
const ProgramDescription *describe(std::string_view identity) {
    const auto found = std::ranges::find(programDescriptions, identity, &ProgramDescription::identity);
    return found == programDescriptions.end() ? nullptr : &*found;
}
enum class MenuKind { Category, Program, Version };
struct Row {
    std::int64_t key = 0;
    std::string identity, tooltip;
    bool pressable = false;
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
    std::optional<SoftwareLauncher::Selection> launch;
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
    Launch launch;
    ButtonBackgrounds backgrounds;
    RemoteTextPainter text;
    Message canonicalVersion;
    std::vector<Row> categories, programs, versions;
    std::vector<FileData> items;
    std::optional<Stage> staged;
    SoundCommandQueue sounds;
    std::optional<std::string> error;
    std::weak_ptr<Button> dialog;
    std::set<int> available;
    std::int64_t selectedCategory = 0;
    int currentProgram = -1;
    bool watching = false;
    std::uint32_t now, watchStarted = 0;
    SDL_Rect anchor{};
    State(SDL_Renderer &r, const IcuData &d, const ContentSet &c, std::string language, const FontSet &f,
          const Theme &theme, ButtonManager &b, MessageBox &m, GameSession &s, std::uint32_t time, bool localized,
          ScriptCancellation token, Launch startSoftware)
        : renderer(&r), data(&d), content(&c), fonts(&f), buttons(&b), messages(&m), session(&s),
          locale(std::move(language)), agent(s.state()->profile.registration.name), revision(s.revision()),
          reference(!localized && locale == "en"), cancellation(std::move(token)), launch(std::move(startSoftware)),
          backgrounds(r, theme),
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
        if (auto owned = dialog.lock(); owned && buttons->contains(owned))
            messages->close();
        dialog.reset();
    }
    CatalogSelection catalog(std::string_view key, const MessageArguments &arguments = {}) const {
        const auto name = "org.hackerelite.base:desktop.software." + std::string(key);
        return arguments.empty() ? content->catalogs().lookup(locale, name)
                                 : content->catalogs().format(locale, name, arguments);
    }
    CatalogSelection programCaption(std::string_view title) const {
        const auto &products = session->softwareCatalogue();
        const auto product = std::ranges::find(products, title, &SoftwareProduct::title);
        if (product != products.end()) return content->lookup(softwareMarketTarget, locale, product->name);
        if (const auto *description = describe(title)) return catalog(description->label);
        return CatalogSelection{{std::string(title), locale, false}, {}, "org.hackerelite.base"};
    }
    RemoteText prepare(CatalogSelection value, RemoteTextStyle style, SDL_Rect rect) const {
        return prepareRemoteText(*data, *fonts, value, style, rect, reference);
    }
    void fail(const std::exception &why) {
        if (failed)
            return;
        failed = true;
        watching = false;
        sounds.discardStaged();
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
        const auto caption = menu.kind == MenuKind::Category ? catalog(labelId) : programCaption(row.identity);
        const auto suffix = versionId.empty() ? std::optional<CatalogSelection>{}
                                              : catalog(versionId, {{"version", double(row.version)}});
        const auto localizedWidth = [&](const CatalogSelection &value, int minimum) {
            if (reference && value.provider == "org.hackerelite.base" && value.message.locale == "en" &&
                std::ranges::all_of(value.message.text, [](unsigned char c) { return c < 128; }))
                return minimum;
            const auto line = prepareTextLine(*data, value.message.text, value.message.locale, "software.label", *fonts,
                                              {x, y, 1024 - x, 15}, FontRole::Small);
            // RemoteText's wrapped layout reserves four pixels inside the field.
            return std::max(minimum, line.lines.front().right - line.lines.front().left + 4);
        };
        const int suffixWidth = suffix ? localizedWidth(*suffix, 30) : 30;
        if (menu.kind != MenuKind::Category) {
            row.origin.w = localizedWidth(caption, row.origin.w - 35) + suffixWidth + 5;
            if (row.origin.w > 1024 - x) throw std::runtime_error("Software label exceeds the available menu width");
        }
        row.label = prepare(std::move(caption),
                            menu.kind == MenuKind::Category ? RemoteTextStyle::Button : RemoteTextStyle::SoftwareLabel,
                            menu.kind == MenuKind::Category ? row.origin
                                                            : SDL_Rect{x + 5, y, row.origin.w - suffixWidth - 5, 15});
        if (suffix) {
            row.suffix =
                prepare(*suffix, RemoteTextStyle::SoftwareLabel, {x + row.origin.w - suffixWidth, y, suffixWidth, 15});
        }
        menu.rows.push_back(std::move(row));
    }
    void publishMenu(Menu menu) {
        std::vector<std::shared_ptr<Button>> removed;
        const auto collect = [&](const auto &rows) {
            for (const auto &row : rows)
                removed.push_back(row.control);
        };
        if (menu.kind == MenuKind::Category) collect(categories);
        if (menu.kind != MenuKind::Version) collect(programs);
        collect(versions);
        ButtonManager::Replacement replacement(*buttons, removed);
        const auto weak = weak_from_this();
        for (auto &row : menu.rows) {
            const auto name = id(menu.kind, row.key);
            if (buttons->get(name)) throw std::runtime_error("Software control is already owned");
            row.control = buttons->add(name, row.origin);
            row.control->caption = row.label.text + (row.suffix ? row.suffix->text : "");
            row.control->tooltip = row.tooltip;
            const auto kind = menu.kind;
            const auto key = row.key;
            const std::weak_ptr<Button> control = row.control;
            if (kind == MenuKind::Category) {
                row.control->on(PointerAction::Up, {});
                if (!row.pressable)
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
    template <typename Prepare> void apply(Operation operation, Prepare prepare) {
        if (!live() || failed)
            return;
        if (staged)
            throw std::logic_error("Software invocation is already active");
        staged.emplace();
        sounds.discardStaged();
        struct Invocation {
            State &s;
            explicit Invocation(State &state) : s(state) {}
            Invocation(const Invocation &) = delete;
            ~Invocation() {
                s.staged.reset();
                s.items.clear();
                s.sounds.discardStaged();
            }
        } invocation(*this);
        try {
            if (!registered())
                throw std::runtime_error("Software registrations changed");
            session->state()->validate(*content);
            for (const auto &file : session->state()->gateway.files.entries())
                if (file && file->data.type == 2) items.push_back(file->data);
            prepare();
            if (!live()) {
                cancel();
                return;
            }
            if (operation == Operation::Start && (!staged->menu || staged->menu->rows.empty()) && !staged->notice)
                throw std::runtime_error("Software start requires categories or a notice");
            if (staged->close && (staged->menu || staged->anchor || staged->category))
                throw std::runtime_error("Software close conflicts with presentation");
            if (staged->menu && staged->menu->kind == MenuKind::Program &&
                (!staged->anchor || staged->anchor->row != -1 || !staged->category))
                throw std::runtime_error(
                    "A new software program menu requires category selection and a cleared anchor");
            sounds.preparePublication();
            if (staged->launch && (!launch || !launch(*staged->launch))) {
                const auto &selection = *staged->launch;
                staged->notice = Notice{catalog("unavailable.title"),
                                        catalog("unavailable.body", {{"program", programCaption(selection.title).message.text},
                                                                      {"version", double(selection.version)}})};
            }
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
            if (operation == Operation::Start)
                throw;
            fail(why);
        }
    }
    void entries(std::span<const std::size_t> indices) {
        const auto step = indices.empty() ? 500 : 500 / indices.size();
        for (std::size_t rowIndex = 0; rowIndex < indices.size(); ++rowIndex) {
            const auto &item = items.at(indices[rowIndex]);
            const auto *description = describe(item.title);
            Row row{};
            row.identity = item.title;
            row.version = item.version;
            row.selection = displayedVersion(canonicalVersion, item.version);
            row.tooltip = catalog("run.tooltip").message.text;
            appendRow(std::move(row), static_cast<std::int64_t>(rowIndex * step), description ? description->label : "", "version");
        }
        sounds.stage(PlaySound{"sounds/softwaremenu.wav", 1});
    }
    void start() {
        for (const auto &item : items) available.insert(item.softwareType);
        staged->menu = Menu{MenuKind::Category, {}};
        for (std::size_t index = 0; index < categoryKeys.size(); ++index) {
            Row row{};
            row.key = categoryKeys[index];
            row.pressable = available.contains(categoryKeys[index]) && row.key != 1;
            const auto label = "category." + std::string(categoryNames[index]);
            row.tooltip = catalog(label + ".tooltip").message.text;
            appendRow(std::move(row), static_cast<std::int64_t>((6 - index) * 83), label);
        }
        sounds.stage(PlaySound{"sounds/softwaremenu.wav", 1});
    }
    void browse(MenuKind kind, std::int64_t key, const std::shared_ptr<Button> &control) {
        if (!live() || failed || messages->visible() || !buttons->contains(control))
            return;
        anchor = control->bounds;
        apply(Operation::Browse, [&] {
            if (kind == MenuKind::Category) {
                const bool present = available.contains(static_cast<int>(key));
                if (!present || selectedCategory != key || programs.empty()) {
                    staged->menu = Menu{MenuKind::Program, {}};
                    std::vector<std::size_t> chosen;
                    std::map<std::string, std::size_t> positions;
                    for (std::size_t i = 0; i < items.size(); ++i) {
                        const auto &item = items[i];
                        if (!present || item.softwareType != key)
                            continue;
                        const auto [position, added] = positions.emplace(item.title, chosen.size());
                        if (added)
                            chosen.push_back(i);
                        else if (item.version > items[chosen[position->second]].version)
                            chosen[position->second] = i;
                    }
                    if (present) {
                        entries(chosen);
                        staged->category = key;
                    } else
                        staged->category = programs.empty() ? selectedCategory : 0;
                }
                staged->anchor = Anchor{-1, false};
            } else if (currentProgram != key) {
                staged->menu = Menu{MenuKind::Version, {}};
                staged->anchor = Anchor{static_cast<int>(key), true};
            }
        });
        if (!failed && live() && buttons->contains(control))
            buttons->hover(control, now);
    }
    void advance() {
        apply(Operation::Advance, [&] {
            if (now - watchStarted <= 1000)
                return;
            staged->anchor = Anchor{currentProgram, false};
            const auto &row = programs.at(static_cast<std::size_t>(currentProgram));
            if (buttons->getCurrentButton() != row.control)
                return;
            std::vector<std::size_t> copies;
            for (std::size_t i = 0; i < items.size(); ++i)
                if (items[i].title == row.identity)
                    copies.push_back(i);
            if (copies.size() > 1) {
                staged->menu = Menu{MenuKind::Version, {}};
                entries(copies);
            }
        });
    }
    void activate(MenuKind kind, std::int64_t key, const std::shared_ptr<Button> &control) {
        if (!live() || failed || messages->visible() || !buttons->contains(control))
            return;
        const auto &row = (kind == MenuKind::Program ? programs : versions).at(static_cast<std::size_t>(key));
        apply(Operation::Activate, [&] {
            const auto matching = [&](const auto &item) {
                return item.title == row.identity && item.version == row.selection;
            };
            if (std::ranges::any_of(items, matching)) {
                if (!std::ranges::any_of(session->state()->gateway.files.entries(), [&](const auto &file) {
                        return file && file->data.type == 2 && matching(file->data);
                    }))
                    throw std::runtime_error("Software launch no longer matches installed inventory");
                staged->launch = Selection{row.identity, row.selection};
            }
            staged->close = true;
        });
    }
    void dismiss() { apply(Operation::Dismiss, [&] { staged->close = true; }); }
};

SoftwareLauncher::SoftwareLauncher(SDL_Renderer &renderer, const IcuData &data, const ContentSet &content,
                                   std::string locale, const FontSet &fonts, const Theme &theme, ButtonManager &buttons,
                                   MessageBox &messages, GameSession &session, std::uint32_t now, bool localized,
                                   ScriptCancellation cancellation, Launch launch) {
    if (!session.state() || !session.state()->bootComplete)
        throw std::runtime_error("Software requires a booted session");
    if (!SDL_GetRenderWindow(&renderer))
        throw std::invalid_argument("Software requires a window renderer");
    _state = std::make_shared<State>(renderer, data, content, std::move(locale), fonts, theme, buttons, messages,
                                     session, now, localized, std::move(cancellation), std::move(launch));
    _state->apply(Operation::Start, [&] { _state->start(); });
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
        s.dismiss();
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
            s.advance();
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
