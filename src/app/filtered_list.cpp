// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/filtered_list.h"
#include "ui/remote_text.h"
#include "ui/button_background.h"
#include "ui/login_input.h"
#include "ui/scroll_bar.h"
#include <algorithm>
#include <ctime>
#include <limits>
#include <map>
#include <set>
#include <utility>

namespace HackerElite {
namespace {
constexpr std::array rowRoles{"row", "action", "status"};
constexpr std::array viewportRoles{"corner", "key", "value", "filter", "input"};

struct Box {
    SDL_Rect bounds;
    std::string key, tip, id;
    SDL_Rect at(int offset) const { return {bounds.x, bounds.y + offset, bounds.w, bounds.h}; }
};
struct Layout {
    std::map<std::string, Box> boxes;
    std::map<SDL_Keycode, bool> filterKeys{{SDLK_RETURN, false}, {SDLK_KP_ENTER, false}};
    int capacity = 0, pitch = 0, keyX = 0, nameX = 0;
    bool prefix = false, headers = false, hideMarked = false;
    std::array<std::string, 3> tips;
    std::string alternate, missingKey;
    int legacyLimit = 0;

    void compose(const ContentSet &views, std::string_view target, const std::string &page,
                 const std::string &source, int height) {
        using enum ScriptKind;
        using Args = std::span<const ScriptValue>;
        constexpr std::array required{"title", "subtitle", "row", "action", "corner", "key", "value",
                                      "filter", "input", "scroll"};
        std::set<std::string> ids;
        bool customFilterKeys = false;
        const int width = std::max(1024, height * 4 / 3);
        const auto number = [](const ScriptValue &value, int low, int high) {
            const auto n = std::get<std::int64_t>(value);
            if (n < low || n > high) throw std::runtime_error("Invalid list geometry");
            return int(n);
        };
        const std::array<ScriptValue, 3> args{page, source, std::int64_t(height)};
        const auto result = views.invokeView(target, "compose", args, {
            {"rows", {Integer, Integer, Integer, Integer, String, Boolean, Boolean, Integer, String}, Nil, [&](Args a) -> ScriptValue {
                if (capacity) throw std::runtime_error("Duplicate list rows");
                capacity = number(a[0], 1, height / 10);
                pitch = number(a[1], 10, height / capacity);
                keyX = number(a[2], 0, 16384);
                nameX = number(a[3], keyX + 1, 16384);
                const auto &filter = std::get<std::string>(a[4]);
                headers = std::get<bool>(a[5]);
                hideMarked = std::get<bool>(a[6]);
                legacyLimit = number(a[7], 1, 65536);
                missingKey = std::get<std::string>(a[8]);
                prefix = filter == "canonical-prefix";
                if (!prefix && filter != "display-contains") throw std::runtime_error("Unknown list filter");
                return {};
            }},
            {"status_icons", {String, String, String, String}, Nil, [&](Args a) -> ScriptValue {
                if (!alternate.empty()) throw std::runtime_error("Duplicate status icons");
                alternate = std::get<std::string>(a[0]);
                if (alternate.empty()) throw std::runtime_error("Missing status icon");
                for (unsigned i = 0; i < tips.size(); ++i) tips[i] = std::get<std::string>(a[i + 1]);
                return {};
            }},
            {"filter_key", {String, Boolean}, Nil, [&](Args a) -> ScriptValue {
                const auto &name = std::get<std::string>(a[0]);
                const auto key = name.find('\0') == std::string::npos ? SDL_GetKeyFromName(name.c_str()) : SDLK_UNKNOWN;
                if (!customFilterKeys) {
                    filterKeys.clear();
                    customFilterKeys = true;
                }
                if (key == SDLK_UNKNOWN || filterKeys.size() == 8 ||
                    !filterKeys.emplace(key, std::get<bool>(a[1])).second)
                    throw std::runtime_error("Invalid or duplicate list filter key");
                return {};
            }},
            {"box", {String, Integer, Integer, Integer, Integer, String, String, String}, Nil, [&](Args a) -> ScriptValue {
                const int x = number(a[1], 0, width), y = number(a[2], 0, height);
                const SDL_Rect bounds{x, y, number(a[3], 1, width - x), number(a[4], 1, height - y)};
                Box box{bounds, std::get<std::string>(a[5]), std::get<std::string>(a[6]), std::get<std::string>(a[7])};
                const auto &role = std::get<std::string>(a[0]);
                if (box.id.empty() || box.id.size() > 128 || !ids.insert(box.id).second ||
                    (role != "close" && role != "status" && std::ranges::find(required, role) == required.end()) ||
                    !boxes.emplace(role, std::move(box)).second)
                    throw std::runtime_error("Invalid or duplicate list control");
                return {};
            }}
        });
        if (result != page || !capacity || boxes.contains("status") != !alternate.empty() ||
            !std::ranges::all_of(required, [&](auto role) { return boxes.contains(role); }) ||
            nameX >= boxes.at("row").bounds.w)
            throw std::runtime_error("Incomplete list layout");
        for (const auto role : rowRoles) {
            if (!boxes.contains(role)) continue;
            const auto r = boxes.at(role).at((capacity - 1) * pitch);
            if (r.h > pitch || r.y + r.h > height) throw std::runtime_error("List rows exceed viewport");
        }
    }
};
struct Row {
    std::size_t sourceIndex;
    std::string key, name;
    std::optional<TextBox> shaped, keyShaped;
    unsigned status;
    bool marked;
};
unsigned char foldAscii(unsigned char byte) { return byte >= 'A' && byte <= 'Z' ? byte + 32 : byte; }
bool matches(std::string_view name, std::string_view pattern) {
    return pattern.empty() || std::search(name.begin(), name.end(), pattern.begin(), pattern.end(),
        [](unsigned char a, unsigned char b) { return foldAscii(a) == foldAscii(b); }) != name.end();
}
void check(bool ok) {
    if (!ok)
        throw std::runtime_error(SDL_GetError());
}
}
struct FilteredList::State final : Publication, std::enable_shared_from_this<FilteredList::State> {
    SDL_Renderer *renderer;
    const Theme *theme;
    const Resources *resources;
    IcuData data;
    const ContentSet *content;
    const FontSet *fonts;
    ButtonManager *buttons;
    MessageBox *messages;
    std::string locale;
    std::shared_ptr<const ContentSet> retained;
    GameEntry::Form form;
    std::string source;
    std::unique_ptr<Source> model;
    Layout layout;
    bool reference, started = false, failed = false, cancelled = false;
    std::uint32_t now = 0;
    ScriptCancellation cancellation;
    std::array<RemoteText, 2> headings;
    RemoteTextPainter painter;
    ButtonBackgrounds backgrounds;
    TextRenderer legacy, shaped;
    std::array<std::array<std::unique_ptr<ImageTexture>, 3>, 3> icons;
    std::array<std::unique_ptr<ImageTexture>, 2> bands;
    Rgb background, foreground, border;
    std::array<std::shared_ptr<Button>, 2> headingControls;
    std::vector<std::array<std::shared_ptr<Button>, 3>> controls;
    std::vector<Row> rows;
    using Indices = std::vector<std::size_t>;
    Keys full;
    Indices filtered;
    std::string pattern;
    int offset = 0, thumbIndex = 0;
    std::array<std::shared_ptr<Button>, 5> extraControls;
    std::array<RemoteText, 3> extraText;
    std::unique_ptr<ScrollBar> scroll;
    std::unique_ptr<ScrollBarView> scrollView;
    std::unique_ptr<LoginInput> input;
    std::array<std::string, 3> statusTips;
    std::string rowTip, actionTip;
    std::weak_ptr<Button> ownedDialog;
    std::optional<Selection> pending;
    std::optional<std::size_t> activating;
    std::optional<std::string> error;
    bool closing = false;
    std::shared_ptr<Button> close;
    RemoteText closeText;
    State(SDL_Renderer &render, const Theme &colors, const Resources &assets, const IcuData &runtime,
          const ContentSet &packs, std::string language, const FontSet &faces, ButtonManager &manager,
          MessageBox &dialogs, bool force, ScriptCancellation token, GameEntry::Form view,
          std::string name, std::unique_ptr<Source> items, std::shared_ptr<const ContentSet> owner)
        : renderer(&render), theme(&colors), resources(&assets), data(runtime), content(&packs), fonts(&faces),
          buttons(&manager), messages(&dialogs), locale(std::move(language)), retained(std::move(owner)),
          form(std::move(view)),
          source(std::move(name)), model(std::move(items)), reference(!force && locale == "en"),
          cancellation(std::move(token)), painter(render, faces, colors), backgrounds(render, colors),
          legacy(render, faces.get(FontRole::Small)), shaped(render, faces.cascade(FontRole::Small)),
          background(colors.color("Background").rgb()), foreground(colors.color("DefaultText").rgb()),
          border(colors.color("PanelHighlightBorder").rgb()) {}
    ~State() { retire(); }
    void retire() {
        if (cancelled) return;
        cancelled = true;
        pending.reset();
        retireViewport();
        closeOwned();
        for (const auto &button : headingControls)
            buttons->remove(button);
        for (const auto &row : controls)
            for (const auto &button : row)
                buttons->remove(button);
        buttons->remove(close);
    }
    const Box &box(const char *role) const { return layout.boxes.at(role); }
    CatalogSelection text(const std::string &key, const MessageArguments &args = {}) const {
        return form.content.viewText(form.target, locale, key, args);
    }
    std::string tip(const char *role) const {
        auto value = text(box(role).tip).message.text;
        buttons->validateTooltip(value);
        return value;
    }
    bool stopped() const { return cancelled || (cancellation && cancellation->load()); }
    bool live() const { return !stopped() && started && model->live(); }
    bool current(const Selection &item) const { return live() && model->current(item); }
    void closeOwned() {
        if (auto title = ownedDialog.lock(); title && buttons->contains(title))
            messages->close();
        ownedDialog.reset();
    }
    void fail(const std::exception &why) {
        pending.reset();
        if (stopped())
            return;
        failed = true;
        error = why.what();
        closeOwned();
        if (messages->showError(content->catalogs().lookup(locale, "hacker-elite:ui.action.failed.title"),
                           content->catalogs().lookup(locale, "hacker-elite:ui.action.failed.body"), now))
            ownedDialog = buttons->get("msgbox_title");
    }
    std::vector<Row> prepareRows(const Indices &items, int start, const Keys &keys, const Read &read = {}) const {
        std::vector<Row> result;
        for (std::size_t i = 0; i < static_cast<std::size_t>(layout.capacity) && std::size_t(start) + i < items.size();
             ++i) {
            const auto index = items[std::size_t(start) + i];
            const auto &key = keys.at(index);
            auto item = read ? read(key) : model->read(key);
            if (item.status > 2) throw std::runtime_error("Invalid list item");
            auto selected = item.label ? std::move(*item.label) : text(layout.missingKey);
            auto name = std::move(selected.message.text);
            if (name.size() > 65536 || name.find_first_of("\r\n\v\f") != name.npos)
                throw std::runtime_error("List names must be bounded single lines");
            const bool legacy = reference && selected.provider == "hacker-elite" &&
                                selected.message.locale == "en" &&
                                std::all_of(name.begin(), name.end(), [](unsigned char c) { return c < 128; });
            if (legacy)
                name.resize(std::min<std::size_t>(layout.legacyLimit, name.size()));
            Row row{index, key, std::move(name), {}, {}, item.status, item.marked};
            const auto bounds = box("row").at(int(i) * layout.pitch);
            if (std::all_of(key.begin(), key.end(), [](unsigned char c) { return c < 128; }))
                fonts->get(FontRole::Small).layoutLegacy(key);
            else if (i < rows.size() && rows[i].key == key && rows[i].keyShaped)
                row.keyShaped = rows[i].keyShaped;
            else
                row.keyShaped = prepareTextLine(data, key, locale, "list.key", *fonts,
                                                    {bounds.x + layout.keyX, bounds.y,
                                                     layout.nameX - layout.keyX, bounds.h}, FontRole::Small);
            if (legacy)
                fonts->get(FontRole::Small).layoutLegacy(row.name);
            else {
                if (i < rows.size() && rows[i].key == row.key && rows[i].name == row.name && rows[i].shaped)
                    row.shaped = rows[i].shaped;
                else
                    row.shaped =
                        prepareTextLine(data, row.name, selected.message.locale, "list.name", *fonts,
                                        {bounds.x + layout.nameX, bounds.y, bounds.w - layout.nameX, bounds.h}, FontRole::Small);
                if (row.shaped->lines.size() != 1)
                    throw std::runtime_error("List names must be single lines");
            }
            result.push_back(std::move(row));
        }
        return result;
    }
    bool ready() const { return live() && !failed && !pending && !messages->visible(); }
    bool available() const { return ready() && !model->blocked(); }
    bool canRequestClose() const { return ready() && !model->blocksClose(); }
    Indices filter(const Keys &keys, std::string_view pattern) const {
        if (keys.size() > std::size_t(std::numeric_limits<int>::max()))
            throw std::runtime_error("List exceeds scrollbar count");
        std::set<std::string_view> seen;
        Indices result;
        for (std::size_t index = 0; index < keys.size(); ++index) {
            const auto &key = keys[index];
            if (!seen.insert(key).second) throw std::runtime_error("Duplicate list key");
            const auto name = model->search(key, layout.prefix);
            if (name && (name->size() > 65536 || name->find_first_of("\r\n\v\f") != name->npos))
                throw std::runtime_error("Expected a bounded single-line name");
            if (pattern.empty() || (name && matches(layout.prefix ? std::string_view(*name).substr(0, pattern.size())
                                                                   : std::string_view(*name), pattern)))
                result.push_back(index);
        }
        return result;
    }
    void retireViewport() {
        input.reset();
        scrollView.reset();
        scroll.reset();
        for (const auto &b : extraControls)
            buttons->remove(b);
    }
    void ensureScroll(std::size_t count, bool retain = false) {
        if (scroll || extraControls[1]) return;
        const bool large = retain || count >= std::size_t(layout.capacity);
        if (!large && !layout.headers) return;

        ButtonManager::Replacement transaction(*buttons, {});
        std::array<std::shared_ptr<Button>, 5> controls;
        for (unsigned i = 0; i < viewportRoles.size(); ++i) {
            if (!large && i != 1 && i != 2) continue;
            const auto &spec = box(viewportRoles[i]);
            if (buttons->get(spec.id)) throw std::runtime_error("List control is already registered");
            auto b = buttons->add(spec.id, spec.bounds);
            if (i) b->tooltip = tip(viewportRoles[i]);
            if (i && i < 4) {
                extraText[i - 1] = prepareRemoteText(data, *fonts, text(spec.key), RemoteTextStyle::Button,
                                                     spec.bounds, reference);
                b->caption = extraText[i - 1].text;
            }
            controls[i] = std::move(b);
        }
        if (!large) {
            extraControls = std::move(controls);
            transaction.commit(ButtonManager::Replacement::Interaction::Retain);
            return;
        }
        const auto weak = weak_from_this();
        auto nextScroll = std::make_unique<ScrollBar>(*buttons, box("scroll").id, box("scroll").bounds,
            layout.capacity, loadScrollBarImages(*resources), [weak](int value) {
                if (auto s = weak.lock()) s->scrollChanged(value);
            });
        auto nextView = std::make_unique<ScrollBarView>(*renderer, *theme, *nextScroll);
        controls[0]->on(PointerAction::Up, {});
        controls[4]->on(PointerAction::Up, {});
        controls[3]->on(PointerAction::Up, [weak](Button &) {
            if (auto s = weak.lock())
                s->dispatch("filter");
        });
        buttons->makeEditable(box("input").id);
        auto nextInput = std::make_unique<LoginInput>(
            *SDL_GetRenderWindow(renderer), *renderer, data, *fonts, *buttons, *messages, content->catalogs(), *theme,
            locale, reference, InputConfiguration{{{box("input").id, InputFieldStyle::Text}}, box("filter").id});
        if (stopped())
            throw std::runtime_error("List preparation cancelled");
        extraControls = std::move(controls);
        scroll = std::move(nextScroll);
        scrollView = std::move(nextView);
        input = std::move(nextInput);
        transaction.commit(ButtonManager::Replacement::Interaction::Retain);
    }
    int clampedIndex(std::size_t count, int value) const {
        return std::min(value, std::max(0, static_cast<int>(count) - layout.capacity));
    }
    void publish(Keys keys, Indices selected, std::string value, int rowOffset,
                 int index, std::vector<Row> prepared, const Commit &commit = {}) {
        auto captions = prepareCaptions(prepared);
        ensureScroll(keys.size());
        if (!live()) return;
        if (commit) commit();
        if (scroll) scroll->publishRange(static_cast<int>(selected.size()), index);
        installRows(std::move(prepared), std::move(captions));
        full.swap(keys);
        filtered.swap(selected);
        pattern.swap(value);
        offset = rowOffset;
        thumbIndex = index;
    }
    void dispatch(std::string role, std::optional<std::size_t> index = {}) {
        const bool closeControl = !index && role == "close";
        if (!(closeControl ? canRequestClose() : available()) || closing || activating ||
            (index && *index >= rows.size())) return;
        try {
            const auto *row = index ? &rows[*index] : nullptr;
            Selection item;
            if (row) {
                item = {row->sourceIndex, row->key};
                if (!model->current(item, true)) return;
            }
            const auto value = row ? std::optional(model->read(item.key)) : std::nullopt;
            const auto result = form.dispatch({"action", std::move(role)}, value && value->marked, false,
                source, std::int64_t(value ? value->status : 0), row && current(item));
            if (!result.command) return;
            const auto &command = *result.command;
            if (model->blocked() && command.name != "close") return;
            if (command.name == "filter" && input && command.argument.empty()) {
                apply(extraControls[4]->caption);
            } else if (command.name == "close" && close && command.argument.empty()) {
                closing = true;
            } else if (index) {
                activating = index;
                model->execute(command, item, *this);
                activating.reset();
            } else throw std::runtime_error("Invalid list command");
        } catch (const std::exception &why) {
            activating.reset();
            fail(why);
        }
    }
    void apply(std::string value) {
        auto keys = model->keys();
        auto selected = filter(keys, value);
        const int index = clampedIndex(selected.size(), thumbIndex);
        const int rowOffset = index != thumbIndex ? index : 0;
        auto prepared = prepareRows(selected, rowOffset, keys);
        publish(std::move(keys), std::move(selected), std::move(value), rowOffset, index, std::move(prepared));
    }
    void select(Selection item) override { pending = std::move(item); }
    void refresh(const Read &read, const Commit &commit) override {
        auto prepared = prepareRows(filtered, offset, full, read);
        auto captions = prepareCaptions(prepared);
        commit();
        installRows(std::move(prepared), std::move(captions));
    }
    void remove(Keys keys, const Commit &commit) override {
        const int firstIndex = clampedIndex(keys.size(), thumbIndex);
        auto value = input ? extraControls[4]->caption : std::string();
        auto selected = filter(keys, value);
        const int index = clampedIndex(selected.size(), firstIndex);
        const int rowOffset = input ? offset : 0;
        auto prepared = prepareRows(selected, rowOffset, keys);
        publish(std::move(keys), std::move(selected), std::move(value), rowOffset, index, std::move(prepared), commit);
    }
    void mark(unsigned status, const Commit &commit) override {
        const auto index = activating.value();
        auto tip = statusTips.at(status);
        if (!controls[index][2]) throw std::runtime_error("Missing status control");
        buttons->requestTooltip(tip, now);
        commit();
        controls[index][2]->tooltip.swap(tip);
        rows[index].status = status;
    }
    void scrollChanged(int value) {
        const auto restore = [&] { scroll->publishRange(static_cast<int>(filtered.size()), thumbIndex); };
        if (!available()) {
            restore();
            return;
        }
        try {
            auto prepared = prepareRows(filtered, value, full);
            installRows(std::move(prepared));
            offset = thumbIndex = value;
        } catch (const std::exception &why) {
            restore();
            fail(why);
        }
    }
    std::vector<std::string> prepareCaptions(const std::vector<Row> &next) const {
        std::vector<std::string> captions(controls.size());
        for (std::size_t i = 0; i < next.size(); ++i)
            captions[i] = next[i].key;
        return captions;
    }
    void installRows(std::vector<Row> next) {
        auto captions = prepareCaptions(next);
        installRows(std::move(next), std::move(captions));
    }
    void installRows(std::vector<Row> next, std::vector<std::string> captions) {
        for (std::size_t i = 0; i < controls.size(); ++i)
            if (buttons->contains(controls[i][0]))
                controls[i][0]->caption.swap(captions[i]);
        rows = std::move(next);
    }
    void pointer(std::size_t index, unsigned kind, PointerAction action) {
        if (!live() || messages->visible() || !buttons->contains(controls[index][kind]))
            return;
        const bool valid = index < rows.size() && current({rows[index].sourceIndex, rows[index].key});
        if (kind == 0 && !valid)
            return;
        if (kind == 2 && index < rows.size() && !valid)
            return;
        if (layout.hideMarked && kind == 1 && (!valid || rows[index].marked))
            return;
        if (action == PointerAction::Down)
            buttons->press(controls[index][kind]);
        else if (action == PointerAction::Move) {
            const auto tip = kind == 0   ? rowTip
                             : kind == 1 ? actionTip
                             : valid     ? statusTips[rows[index].status]
                                         : "";
            controls[index][kind]->tooltip = tip;
            buttons->hover(controls[index][kind], now);
        } else dispatch(rowRoles[kind], index);
    }
};
FilteredList::FilteredList(SDL_Renderer &renderer, const Theme &theme, const IcuData &data, const ContentSet &content,
    std::string locale, const FontSet &fonts, ButtonManager &buttons, MessageBox &messages, const Resources &resources,
    int height, bool force, ScriptCancellation cancellation, GameEntry::Form form, std::string source,
    std::unique_ptr<Source> model, const MessageArguments &args, const FilteredList *previous,
    std::shared_ptr<const ContentSet> retained) {
    if (!SDL_GetRenderWindow(&renderer))
        throw std::invalid_argument("List requires a window renderer");
    if (height < 310 || height > 16384)
        throw std::invalid_argument("Unsupported List screen height");
    _state = std::make_shared<State>(renderer, theme, resources, data, content, std::move(locale), fonts, buttons,
                                     messages, force, std::move(cancellation), std::move(form),
                                     std::move(source), std::move(model), std::move(retained));
    auto &state = *_state;
    state.layout.compose(state.form.content, state.form.target, state.form.page, state.source, height);
    if (previous) {
        const auto &old = *previous->_state;
        if (old.form.operation != state.form.operation || !old.available() || old.closing || old.activating ||
            (old.input && old.input->composing())) throw std::runtime_error("List is busy");
        state.pattern = old.pattern;
        state.thumbIndex = old.thumbIndex;
        state.offset = old.offset;
    }
    state.full = state.model->keys();
    const auto &title = state.box("title");
    const auto &subtitle = state.box("subtitle");
    state.headings[0] = prepareRemoteText(data, fonts, state.text(title.key, args), RemoteTextStyle::Title,
                                          title.bounds, state.reference);
    state.headings[1] = prepareRemoteText(data, fonts, state.text(subtitle.key), RemoteTextStyle::Subtitle,
                                          subtitle.bounds, state.reference);
    state.rowTip = state.tip("row");
    state.actionTip = state.tip("action");
    if (state.layout.boxes.contains("status")) {
        for (unsigned i = 0; i < state.statusTips.size(); ++i) {
            state.statusTips[i] = state.text(state.layout.tips[i]).message.text;
            buttons.validateTooltip(state.statusTips[i]);
        }
    }
    const std::array suffixes{"", "_h", "_c"};
    const auto loadIcon = [&](unsigned kind, const std::string &stem) {
        if (stem.empty() || stem.size() > 64 || stem.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789_-") != stem.npos)
            throw std::runtime_error("Invalid list image");
        for (unsigned mode = 0; mode < 3; ++mode) {
            const auto path = "graphics/" + stem + suffixes[mode] + ".tif";
            state.icons[kind][mode] = std::make_unique<ImageTexture>(renderer, decodeTiff(resources.read(path), path));
        }
    };
    loadIcon(0, state.box("action").key);
    if (state.layout.boxes.contains("status")) {
        loadIcon(1, state.box("status").key);
        loadIcon(2, state.layout.alternate);
    }
    const auto bounds = state.box("row").bounds;
    for (unsigned i = 0; i < 2; ++i)
        state.bands[i] = std::make_unique<ImageTexture>(renderer,
            makeButtonBackground(bounds.w, bounds.h, theme.color(i ? "DarkPanelB" : "DarkPanelA"),
                                  theme.color(i ? "DarkPanelA" : "DarkPanelB")));
    const std::weak_ptr<State> weak = _state;
    state.filtered = state.filter(state.full, state.pattern);
    state.thumbIndex = state.clampedIndex(state.filtered.size(), state.thumbIndex);
    if (previous && previous->_state->layout.capacity != state.layout.capacity)
        state.offset = state.clampedIndex(state.filtered.size(), state.offset);
    state.rows = state.prepareRows(state.filtered, state.offset, state.full);
    if (state.stopped())
        throw std::runtime_error("List preparation cancelled");
    for (unsigned i = 0; i < 2; ++i) {
        const auto &id = i ? subtitle.id : title.id;
        if (buttons.get(id)) throw std::runtime_error("List heading already registered");
        auto b = buttons.add(id, state.headings[i].bounds);
        state.headingControls[i] = b;
        b->caption = state.headings[i].text;
        for (auto action : {PointerAction::Move, PointerAction::Down, PointerAction::Up})
            b->on(action, {});
    }
    state.controls.resize(state.layout.capacity);
    for (std::size_t i = 0; i < state.controls.size(); ++i) {
        for (unsigned kind = 0; kind < rowRoles.size(); ++kind) {
            if (!state.layout.boxes.contains(rowRoles[kind])) continue;
            const auto name = state.box(rowRoles[kind]).id + std::to_string(i);
            if (buttons.get(name)) throw std::runtime_error("List row already registered");
            auto b = buttons.add(name, state.box(rowRoles[kind]).at(int(i) * state.layout.pitch));
            state.controls[i][kind] = b;
            for (auto action : {PointerAction::Move, PointerAction::Down, PointerAction::Up})
                b->on(action, [weak, i, kind, action](Button &) {
                    if (auto s = weak.lock())
                        s->pointer(i, kind, action);
                });
        }
    }
    state.ensureScroll(state.full.size(), previous && previous->_state->input);
    if (state.layout.boxes.contains("close")) {
        const auto &close = state.box("close");
        if (buttons.get(close.id)) throw std::runtime_error("Close already registered");
        state.closeText = prepareRemoteText(data, fonts, state.text(close.key), RemoteTextStyle::Button,
                                             close.bounds, state.reference);
        state.close = buttons.add(close.id, close.bounds);
        state.close->caption = state.closeText.text;
        state.close->tooltip = state.tip("close");
        state.close->on(PointerAction::Up, [weak](Button &) {
            if (auto s = weak.lock()) s->dispatch("close");
        });
        state.close->on(PointerAction::Down, [weak](Button &) {
            if (auto s = weak.lock(); s && s->available()) s->buttons->press(s->close);
        });
        state.close->on(PointerAction::Move, [weak](Button &) {
            if (auto s = weak.lock(); s && s->available()) s->buttons->hover(s->close, s->now);
        });
    }
    state.installRows(std::move(state.rows));
    if (state.scroll) state.scroll->publishRange(static_cast<int>(state.filtered.size()), state.thumbIndex);
    if (previous && previous->_state->input) {
        const auto &draft = previous->_state->extraControls[4]->caption;
        if (!state.input || !state.input->replace(state.box("input").id, draft))
            throw std::runtime_error("Cannot restore the List filter");
    }
    if (state.stopped())
        throw std::runtime_error("List preparation cancelled");
}
FilteredList::~FilteredList() { cancel(); }
std::vector<std::shared_ptr<Button>> FilteredList::registrations() const {
    std::vector<std::shared_ptr<Button>> result;
    for (const auto &entry : _state->buttons->drawing()) {
        const auto control = _state->buttons->get(entry.button->id());
        const bool heading = std::ranges::find(_state->headingControls, control) != _state->headingControls.end();
        const bool row = std::ranges::any_of(_state->controls, [&](const auto &buttons) {
            return std::ranges::find(buttons, control) != buttons.end();
        });
        const bool extra = std::ranges::find(_state->extraControls, control) != _state->extraControls.end();
        const bool scroll = _state->scroll && std::ranges::find(_state->scroll->registrations(), control) !=
                                                  _state->scroll->registrations().end();
        if (heading || row || extra || scroll || control == _state->close)
            result.push_back(control);
    }
    return result;
}
void FilteredList::start() noexcept {
    if (!_state->stopped() && !_state->started) {
        _state->model->start();
        _state->started = true;
    }
}
void FilteredList::cancel() { _state->retire(); }
void FilteredList::setEventTime(std::uint32_t now) noexcept { _state->now = now; }
void FilteredList::event(const SDL_Event &event, std::uint32_t now) {
    auto &renderer = *_state->renderer;
    if (_state->live()) {
        _state->now = now;
        auto &s = *_state;
        observeScrollInput(event);
        const bool windowEvent = event.type >= SDL_EVENT_WINDOW_FIRST && event.type <= SDL_EVENT_WINDOW_LAST;
        if (s.input && (s.available() || windowEvent)) {
            s.input->event(event, [&s](const SDL_KeyboardEvent &key) -> std::optional<bool> {
                if (const auto binding = s.layout.filterKeys.find(key.key); binding != s.layout.filterKeys.end()) {
                    if (binding->second || s.model->running()) s.buttons->activate(s.box("filter").id);
                    return true;
                }
                if (key.key == SDLK_RETURN || key.key == SDLK_KP_ENTER) return true;
                return {};
            });
        } else
            s.buttons->event(renderer, event);
    }
}
void FilteredList::observeScrollInput(const SDL_Event &event) {
    auto &s = *_state;
    if (s.live() && s.scroll &&
        (s.available() || event.type == SDL_EVENT_MOUSE_BUTTON_UP || event.type == SDL_EVENT_WINDOW_FOCUS_LOST))
        s.scroll->event(*s.renderer, event);
}
void FilteredList::update(std::uint32_t now) {
    auto &s = *_state;
    if (!s.live() || s.failed)
        return;
    s.now = now;
    try {
        if (s.full != s.model->keys()) s.apply(s.pattern);
        else s.installRows(s.prepareRows(s.filtered, s.offset, s.full));
    } catch (const std::exception &why) {
        s.fail(why);
    }
}
bool FilteredList::animating() const { return _state->available() && _state->input && _state->input->animating(); }
std::optional<FilteredList::Selection> FilteredList::takeRequest() {
    auto pending = std::exchange(_state->pending, {});
    if (pending && !_state->model->blocked() && _state->current(*pending)) return pending;
    return {};
}
std::optional<std::string> FilteredList::takeError() { return std::exchange(_state->error, {}); }
bool FilteredList::accepts(const Selection &request) const { return _state->current(request); }
bool FilteredList::takeCloseRequest() { return std::exchange(_state->closing, false) && _state->canRequestClose(); }
const GameEntry::Form &FilteredList::form() const { return _state->form; }
const FilteredList::Keys &FilteredList::keys() const { return _state->full; }
bool FilteredList::filterFocused() const {
    return _state->input && _state->buttons->highlighted() == _state->extraControls[4];
}
void FilteredList::focusFilter() { _state->buttons->highlight(_state->extraControls[4]); }
void FilteredList::draw() {
    auto &s = *_state;
    auto *renderer = s.renderer;
    if (s.stopped() || (s.started && !s.live()))
        return;
    const bool clipped = SDL_RenderClipEnabled(renderer);
    SDL_Rect old{};
    check(SDL_GetRenderClipRect(renderer, &old));
    SDL_BlendMode blend;
    check(SDL_GetRenderDrawBlendMode(renderer, &blend));
    struct Restore {
        SDL_Renderer *r;
        bool clipped;
        SDL_Rect clip;
        SDL_BlendMode blend;
        ~Restore() {
            SDL_SetRenderClipRect(r, clipped ? &clip : nullptr);
            SDL_SetRenderDrawBlendMode(r, blend);
        }
    } restore{renderer, clipped, old, blend};
    check(SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_NONE));
    for (unsigned i = 0; i < 2; ++i)
        if (s.buttons->contains(s.headingControls[i]))
            s.painter.draw(s.headings[i]);
    for (std::size_t i = 0; i < s.controls.size(); ++i) {
        for (unsigned kind = 0; kind < 3; ++kind) {
            const auto &b = s.controls[i][kind];
            if (!b || !s.buttons->contains(b))
                continue;
            check(SDL_SetRenderClipRect(renderer, nullptr));
            check(SDL_SetRenderDrawColor(renderer, s.background.r, s.background.g, s.background.b, 255));
            const SDL_FRect bounds{float(b->bounds.x), float(b->bounds.y), float(b->bounds.w), float(b->bounds.h)};
            check(SDL_RenderFillRect(renderer, &bounds));
            if (i >= s.rows.size())
                continue;
            const auto &row = s.rows[i];
            const auto state = s.buttons->state(b);
            if (kind == 0) {
                s.bands[(i + s.offset) % 2]->draw(b->bounds.x, b->bounds.y, ImageDrawMode::Opaque);
                const auto text = [&](const std::string &value, const std::optional<TextBox> &shaped, int x) {
                    const int baseline = b->bounds.y + 10;
                    check(SDL_SetRenderClipRect(renderer, nullptr));
                    if (!shaped)
                        s.legacy.drawLegacy(value, x, baseline, s.foreground);
                    else {
                        const auto &box = *shaped;
                        const auto &line = box.lines.front();
                        const SDL_Rect clip{box.bounds.x, baseline - box.above, box.bounds.w, box.above + box.below};
                        check(SDL_SetRenderClipRect(renderer, &clip));
                        const int pen =
                            line.rightToLeft ? box.bounds.x + box.bounds.w - line.right : box.bounds.x - line.left;
                        s.shaped.drawShaped(line.shaped.runs, pen, baseline, s.foreground);
                    }
                };
                text(row.key, row.keyShaped, b->bounds.x + s.layout.keyX);
                text(row.name, row.shaped, b->bounds.x + s.layout.nameX);
                if (state == ButtonState::Highlighted) {
                    check(SDL_SetRenderClipRect(renderer, nullptr));
                    check(SDL_SetRenderDrawColor(renderer, s.border.r, s.border.g, s.border.b, 255));
                    const auto r = b->bounds;
                    const std::array edges{SDL_FRect{float(r.x), float(r.y), float(r.w), 1},
                                           SDL_FRect{float(r.x), float(r.y + r.h - 1), float(r.w), 1},
                                           SDL_FRect{float(r.x), float(r.y), 1, float(r.h)},
                                           SDL_FRect{float(r.x + r.w - 1), float(r.y), 1, float(r.h)}};
                    check(SDL_RenderFillRects(renderer, edges.data(), edges.size()));
                }
            } else if ((kind == 1 || row.status) && !(s.layout.hideMarked && row.marked)) {
                check(SDL_SetRenderClipRect(renderer, &b->bounds));
                const unsigned image = kind == 1 ? 0 : row.status == 1 ? 1 : 2;
                s.icons[image][state == ButtonState::Pressed       ? 2
                              : state == ButtonState::Highlighted ? 1
                                                                  : 0]
                    ->draw(b->bounds.x, b->bounds.y, ImageDrawMode::Opaque);
            }
        }
    }
    if (s.extraControls[1]) {
        for (unsigned i = 0; i < s.extraControls.size(); ++i) {
            const auto &b = s.extraControls[i];
            if (!b || !s.buttons->contains(b))
                continue;
            check(SDL_SetRenderClipRect(renderer, nullptr));
            if (i < 4)
                s.backgrounds.button(b->bounds, s.buttons->state(b));
            if (i && i < 4)
                s.painter.draw(s.extraText[i - 1]);
        }
        check(SDL_SetRenderClipRect(renderer, nullptr));
        if (s.input) s.input->draw(std::time(nullptr));
        if (s.extraControls[4] && s.buttons->contains(s.extraControls[4])) {
            check(SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255));
            const auto r = s.extraControls[4]->bounds;
            const SDL_FRect border{float(r.x), float(r.y), float(r.w), float(r.h)};
            check(SDL_RenderRect(renderer, &border));
        }
        if (s.scroll) s.scrollView->draw(*s.scroll);
    }
    if (s.close) {
        check(SDL_SetRenderClipRect(renderer,&s.close->bounds));
        s.backgrounds.button(s.close->bounds, s.buttons->state(s.close));
        s.painter.draw(s.closeText);
    }
}
}
