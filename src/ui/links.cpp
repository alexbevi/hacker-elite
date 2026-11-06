// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/links.h"
#include "ui/button_background.h"
#include "ui/login_input.h"
#include "ui/scroll_bar.h"
#include <algorithm>
#include <ctime>
#include <limits>
#include <set>
#include <utility>
#include <variant>

namespace HackerElite {
namespace {
constexpr auto behavior = "org.hackerelite.base:desktop.links";
constexpr std::array prefixes{"linksscreen_link ", "linksscreen_deletelink ", "linksscreen_showlink "};
constexpr std::array headingIds{"linksscreen_maintitle", "linksscreen_subtitle"};
constexpr std::array headingBounds{SDL_Rect{80, 60, 350, 25}, SDL_Rect{80, 80, 350, 20}};
constexpr std::array extraIds{"linksscreen_topright", "linksscreen_iptitle", "linksscreen_comptitle",
                              "linksscreen_filter", "linksscreen_filtertext"};
struct Row {
    std::size_t savedIndex;
    std::string address, name;
    std::optional<TextBox> shaped, addressShaped;
    unsigned display;
};
struct Connect {};
struct Remove {};
struct ApplyFilter {};
struct Display {
    unsigned value;
};
struct Notice {
    CatalogSelection title, body;
};
using Effect = std::variant<Connect, Remove, Display, Notice, ApplyFilter>;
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
struct Links::State : std::enable_shared_from_this<Links::State> {
    SDL_Renderer *renderer;
    const Theme *theme;
    const Resources *resources;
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
    std::vector<std::string> full, filtered;
    std::string pattern;
    int offset = 0, thumbIndex = 0;
    bool publishing = false, filtering = false, matching = false;
    std::array<std::shared_ptr<Button>, 5> extraControls;
    std::array<RemoteText, 3> extraText;
    std::unique_ptr<ScrollBar> scroll;
    std::unique_ptr<ScrollBarView> scrollView;
    std::unique_ptr<LoginInput> input;
    std::array<std::string, 3> displayTips;
    std::string connectTip, removeTip;
    std::weak_ptr<Button> ownedDialog;
    std::optional<Invocation> invoking, pending;
    std::optional<Effect> staged;
    std::optional<std::string> error;
    State(SDL_Renderer &render, const Theme &colors, const Resources &assets, const IcuData &runtime,
          const ContentSet &packs, std::string language, const FontSet &faces, ButtonManager &manager,
          MessageBox &dialogs, GameSession &owner, const SessionState &initial, int height, bool force,
          ScriptCancellation token)
        : renderer(&render), theme(&colors), resources(&assets), data(runtime), content(&packs), fonts(&faces),
          buttons(&manager), messages(&dialogs), session(&owner), locale(std::move(language)),
          agent(initial.profile.registration.name), gateway(initial.profile.gateway), capacity((height - 265) / 15),
          width(static_cast<int>(375.L * (height / 480.f))), reference(!force && locale == "en"),
          cancellation(std::move(token)) {}
    ~State() {
        retireViewport();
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
        return model && host && host->display <= 2 && entry.index < model->links.size() &&
               model->links[entry.index] == entry.address;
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
    std::vector<Row> prepareRows(const SessionState &model, const std::vector<std::string> &addresses, int start,
                                 const std::vector<std::string> &saved) const {
        std::vector<Row> result;
        std::set<std::string_view> seen;
        for (std::size_t i = 0; i < static_cast<std::size_t>(capacity) && std::size_t(start) + i < addresses.size();
             ++i) {
            const auto &address = addresses[std::size_t(start) + i];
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
            const auto found = std::ranges::find(saved, address);
            if (found == saved.end())
                throw std::runtime_error("Filtered link is not saved");
            Row row{std::size_t(found - saved.begin()), address, std::move(name), {}, {}, host->display};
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
    bool available() const {
        return live() && !failed && !pending && !messages->visible() && !buttons->get("worldmap_largemap");
    }
    std::vector<std::string> select(const SessionState &model, const std::vector<std::string> &saved,
                                    std::string_view value) {
        if (saved.size() > std::size_t(std::numeric_limits<int>::max()))
            throw std::runtime_error("Links list exceeds the scrollbar count range");
        matching = true;
        struct Reset {
            bool &flag;
            ~Reset() { flag = false; }
        } reset{matching};
        std::set<std::string_view> seen;
        std::vector<std::string> result;
        for (const auto &address : saved) {
            const auto *host = model.findHost(address);
            if (address.empty() || address.size() > 23 || address.find('\0') != address.npos ||
                address.find_first_of("\r\n\v\f") != address.npos || !host || host->display > 2 ||
                !seen.insert(address).second)
                throw std::runtime_error("Links requires bounded unique saved addresses and known hosts");
            const auto name =
                content->format(host->name.behavior, locale, host->name.key, host->name.arguments).message.text;
            if (name.size() > 65536 || name.find_first_of("\r\n\v\f") != name.npos)
                throw std::runtime_error("Link names must be bounded single lines");
            const std::array<ScriptValue, 2> args{name, std::string(value)};
            if (std::get<bool>(instance->invoke("matches", args, cancellation)))
                result.push_back(address);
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
    void ensureScroll(std::size_t count) {
        if (scroll || count < std::size_t(capacity))
            return;
        for (const auto name : extraIds)
            if (buttons->get(name))
                throw std::runtime_error("Links filter control is already registered");
        const int bottom = capacity * 15 + 150;
        const std::array bounds{SDL_Rect{width + 50, 125, 15, 15}, SDL_Rect{15, 125, 135, 15},
                                SDL_Rect{155, 125, width - 107, 15}, SDL_Rect{15, bottom, 135, 15},
                                SDL_Rect{155, bottom, width - 90, 15}};
        const std::array keys{"links.header.address", "links.header.name", "links.filter"};
        std::array<RemoteText, 3> text;
        std::array<std::string, 4> tips;
        for (unsigned i = 0; i < text.size(); ++i) {
            const auto key = std::string("org.hackerelite.base:") + keys[i];
            text[i] = prepareRemoteText(data, *fonts, content->catalogs().lookup(locale, key + ".label"),
                                        RemoteTextStyle::Button, bounds[i + 1], reference);
            tips[i] = content->catalogs().lookup(locale, key + ".tooltip").message.text;
            buttons->validateTooltip(tips[i]);
        }
        tips[3] = content->catalogs().lookup(locale, "org.hackerelite.base:links.filter.input.tooltip").message.text;
        buttons->validateTooltip(tips[3]);
        auto images = std::make_shared<ScrollBarImages>();
        const std::array suffixes{"", "_h", "_c"};
        for (unsigned mode = 0; mode < 3; ++mode)
            for (unsigned direction = 0; direction < 2; ++direction) {
                const auto path = std::string("graphics/") + (direction ? "down" : "up") + suffixes[mode] + ".tif";
                (direction ? images->down : images->up)[mode] =
                    std::make_shared<const Image>(decodeTiff(resources->read(path), path));
            }
        ButtonManager::Replacement transaction(*buttons, {});
        const auto weak = weak_from_this();
        auto nextScroll =
            std::make_unique<ScrollBar>(*buttons, "linksscreen_scroll", SDL_Rect{width + 50, 145, 15, capacity * 15},
                                        capacity, images, [weak](int value) {
                                            if (auto s = weak.lock())
                                                s->scrollChanged(value);
                                        });
        auto nextView = std::make_unique<ScrollBarView>(*renderer, *theme, *nextScroll);
        std::array<std::shared_ptr<Button>, 5> controls;
        for (unsigned i = 0; i < controls.size(); ++i) {
            controls[i] = buttons->add(extraIds[i], bounds[i]);
            if (i)
                controls[i]->tooltip = tips[i - 1];
            if (i && i < 4)
                controls[i]->caption = text[i - 1].text;
        }
        controls[0]->on(PointerAction::Up, {});
        controls[4]->on(PointerAction::Up, {});
        controls[3]->on(PointerAction::Up, [weak](Button &) {
            if (auto s = weak.lock())
                s->apply();
        });
        buttons->makeEditable(extraIds[4]);
        auto nextInput = std::make_unique<LoginInput>(
            *SDL_GetRenderWindow(renderer), *renderer, data, *fonts, *buttons, *messages, content->catalogs(), *theme,
            locale, reference, InputConfiguration{{{extraIds[4], InputFieldStyle::Text}}, extraIds[3]});
        if (stopped())
            throw std::runtime_error("Links preparation cancelled");
        extraControls = std::move(controls);
        extraText = std::move(text);
        scroll = std::move(nextScroll);
        scrollView = std::move(nextView);
        input = std::move(nextInput);
        transaction.commit(ButtonManager::Replacement::Interaction::Retain);
    }
    int clampedIndex(std::size_t count, int value) const {
        return std::min(value, std::max(0, static_cast<int>(count) - capacity));
    }
    void publish(std::vector<std::string> saved, std::vector<std::string> selected, std::string value, int rowOffset,
                 int index, std::vector<Row> prepared, SessionState *modelToUpdate = nullptr) {
        auto captions = prepareCaptions(prepared);
        std::vector<std::string> modelLinks;
        if (modelToUpdate)
            modelLinks = saved;
        ensureScroll(saved.size());
        const auto currentModel = live();
        if (!currentModel || (modelToUpdate && modelToUpdate != currentModel))
            return;
        // After the last cancellation check, publication only swaps prepared data and updates bounded widget state.
        publishing = true;
        struct Reset {
            bool &flag;
            ~Reset() { flag = false; }
        } reset{publishing};
        if (scroll) {
            scroll->setNumItems(static_cast<int>(selected.size()));
            if (scroll->index() != index)
                scroll->setIndex(index);
        }
        installRows(std::move(prepared), std::move(captions));
        full.swap(saved);
        filtered.swap(selected);
        pattern.swap(value);
        offset = rowOffset;
        thumbIndex = index;
        if (modelToUpdate)
            modelToUpdate->links.swap(modelLinks);
    }
    void apply() {
        if (!available() || !input)
            return;
        filtering = true;
        struct Reset {
            State &s;
            ~Reset() {
                s.filtering = false;
                s.staged.reset();
            }
        } reset{*this};
        try {
            auto value = extraControls[4]->caption;
            const std::array<ScriptValue, 1> args{value};
            instance->invoke("filter", args, cancellation);
            filtering = false;
            if (stopped() || !staged)
                return;
            auto saved = live()->links;
            auto selected = select(*live(), saved, value);
            const int index = clampedIndex(selected.size(), thumbIndex);
            const int rowOffset = index != thumbIndex ? index : 0;
            auto prepared = prepareRows(*live(), selected, rowOffset, saved);
            publish(std::move(saved), std::move(selected), std::move(value), rowOffset, index, std::move(prepared));
        } catch (const std::exception &why) {
            fail(why);
        }
    }
    void scrollChanged(int value) {
        if (publishing)
            return;
        const auto restore = [&] {
            publishing = true;
            scroll->setIndex(thumbIndex);
            publishing = false;
        };
        if (!available()) {
            restore();
            return;
        }
        try {
            auto prepared = prepareRows(*live(), filtered, value, live()->links);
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
            captions[i] = next[i].address;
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
    void stage(Effect effect) {
        if (staged)
            throw std::runtime_error("Links accepts one effect per activation");
        staged = std::move(effect);
    }
    void activate(std::size_t index, std::string_view action) {
        if (!live() || failed || pending || messages->visible() || buttons->get("worldmap_largemap") ||
            index >= rows.size())
            return;
        const Invocation clicked{rows[index].savedIndex, rows[index].address};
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
                addresses.erase(addresses.begin() + static_cast<std::ptrdiff_t>(clicked.index));
                auto unfiltered = select(model, addresses, "");
                const int firstIndex = clampedIndex(unfiltered.size(), thumbIndex);
                auto value = input ? extraControls[4]->caption : std::string();
                auto selected = select(model, addresses, value);
                const int index = clampedIndex(selected.size(), firstIndex);
                const int rowOffset = input ? offset : 0;
                auto prepared = prepareRows(model, selected, rowOffset, addresses);
                if (!current(clicked))
                    return;
                publish(std::move(addresses), std::move(selected), std::move(value), rowOffset, index,
                        std::move(prepared), &model);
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
        const bool valid = index < rows.size() && current({rows[index].savedIndex, rows[index].address});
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
Links::Links(SDL_Renderer &renderer, const Theme &theme, const IcuData &data, const ContentSet &content,
             std::string locale, const FontSet &fonts, ButtonManager &buttons, MessageBox &messages,
             GameSession &session, const SessionState &initial, const Resources &resources, int height, bool force,
             ScriptCancellation cancellation) {
    if (!SDL_GetRenderWindow(&renderer))
        throw std::invalid_argument("Links requires a window renderer");
    if (height < 310 || height > 16384)
        throw std::invalid_argument("Unsupported Links screen height");
    const auto selected = content.behavior(behavior);
    const auto found = selected.declaration.exports.find("activate");
    const auto matches = selected.declaration.exports.find("matches");
    const auto filter = selected.declaration.exports.find("filter");
    if (selected.declaration.stateSchema || !selected.requirements.contains("desktop-links-filter-v1") ||
        selected.declaration.exports.size() != 3 || found == selected.declaration.exports.end() ||
        found->second.arguments != std::vector{ScriptKind::String, ScriptKind::String, ScriptKind::Integer} ||
        found->second.result != ScriptKind::Nil || matches == selected.declaration.exports.end() ||
        matches->second.arguments != std::vector{ScriptKind::String, ScriptKind::String} ||
        matches->second.result != ScriptKind::Boolean || filter == selected.declaration.exports.end() ||
        filter->second.arguments != std::vector{ScriptKind::String} || filter->second.result != ScriptKind::Nil)
        throw std::runtime_error("Links requires desktop-links-filter-v1 and activate/filter/matches exports");
    _state = std::make_shared<State>(renderer, theme, resources, data, content, std::move(locale), fonts, buttons,
                                     messages, session, initial, height, force, std::move(cancellation));
    auto &state = *_state;
    for (auto name : headingIds)
        if (buttons.get(name))
            throw std::runtime_error("Links heading is already registered");
    for (int i = 0; i < state.capacity; ++i)
        for (unsigned kind = 0; kind < 3; ++kind)
            if (buttons.get(id(kind, i)))
                throw std::runtime_error("Links row is already registered");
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
        if (!s || s->matching || !s->invoking || !s->current(*s->invoking))
            throw std::runtime_error("Links hosts require a current activate call");
        return s;
    };
    state.instance = content.activate(
        behavior,
        {{"apply_filter",
          {},
          ScriptKind::Nil,
          [weak](std::span<const ScriptValue>) -> ScriptValue {
              const auto s = weak.lock();
              if (!s || !s->filtering || s->matching || !s->available())
                  throw std::runtime_error("apply_filter requires a current filter call");
              s->stage(ApplyFilter{});
              return {};
          }},
         {"request_connect",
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
    state.full = initial.links;
    state.filtered = state.select(initial, state.full, "");
    state.rows = state.prepareRows(initial, state.filtered, 0, state.full);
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
    state.ensureScroll(state.full.size());
    state.installRows(std::move(state.rows));
    if (state.scroll)
        state.scroll->setNumItems(static_cast<int>(state.filtered.size()));
    if (state.stopped())
        throw std::runtime_error("Links preparation cancelled");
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
        const bool extra = std::ranges::find(_state->extraControls, control) != _state->extraControls.end();
        const bool scroll = _state->scroll && std::ranges::find(_state->scroll->registrations(), control) !=
                                                  _state->scroll->registrations().end();
        if (heading || row || extra || scroll)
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
    _state->retireViewport();
    for (const auto &b : _state->headingControls)
        _state->buttons->remove(b);
    for (const auto &row : _state->controls)
        for (const auto &b : row)
            _state->buttons->remove(b);
}
void Links::setEventTime(std::uint32_t now) noexcept { _state->now = now; }
void Links::event(const SDL_Event &event, std::uint32_t now) {
    auto &renderer = *_state->renderer;
    if (_state->live()) {
        _state->now = now;
        auto &s = *_state;
        if (s.scroll &&
            (s.available() || event.type == SDL_EVENT_MOUSE_BUTTON_UP || event.type == SDL_EVENT_WINDOW_FOCUS_LOST))
            s.scroll->event(renderer, event);
        const bool windowEvent = event.type >= SDL_EVENT_WINDOW_FIRST && event.type <= SDL_EVENT_WINDOW_LAST;
        if (s.input && (s.available() || windowEvent)) {
            if (event.type == SDL_EVENT_KEY_DOWN && !s.live()->speed &&
                (event.key.key == SDLK_RETURN || event.key.key == SDLK_KP_ENTER))
                return;
            s.input->event(event);
        } else
            s.buttons->event(renderer, event);
    }
}
void Links::update(std::uint32_t now) {
    auto &s = *_state;
    if (!s.live() || s.failed)
        return;
    s.now = now;
    try {
        if (s.full != s.live()->links) {
            auto saved = s.live()->links;
            auto selected = s.select(*s.live(), saved, s.pattern);
            const int index = s.clampedIndex(selected.size(), s.thumbIndex);
            const int rowOffset = index != s.thumbIndex ? index : 0;
            auto prepared = s.prepareRows(*s.live(), selected, rowOffset, saved);
            s.publish(std::move(saved), std::move(selected), s.pattern, rowOffset, index, std::move(prepared));
        } else
            s.installRows(s.prepareRows(*s.live(), s.filtered, s.offset, s.full));
    } catch (const std::exception &why) {
        s.fail(why);
    }
}
bool Links::animating() const { return _state->available() && _state->input && _state->input->animating(); }
std::optional<LinkRequest> Links::takeRequest() {
    auto pending = std::exchange(_state->pending, {});
    return pending && !_state->buttons->get("worldmap_largemap") && _state->current(*pending)
               ? std::optional(LinkRequest{pending->index, std::move(pending->address)})
               : std::nullopt;
}
std::optional<std::string> Links::takeError() { return std::exchange(_state->error, {}); }
LinksView::LinksView(SDL_Renderer &renderer, const FontSet &fonts, const Theme &theme, const Links &links)
    : _renderer(&renderer), _fonts(&fonts), _headings(renderer, fonts, theme), _backgrounds(renderer, theme),
      _legacy(renderer, fonts.get(FontRole::Small)), _shaped(renderer, fonts.cascade(FontRole::Small)),
      _background(theme.color("Background").rgb()), _foreground(theme.color("DefaultText").rgb()),
      _border(theme.color("PanelHighlightBorder").rgb()) {
    if (links._state->renderer != &renderer || links._state->theme != &theme || links._state->fonts != &fonts)
        throw std::invalid_argument("Links view requires its preparation renderer, theme and fonts");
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
                _rows[(i + s.offset) % 2]->draw(b->bounds.x, b->bounds.y, ImageDrawMode::Opaque);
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
    if (s.scroll) {
        for (unsigned i = 0; i < s.extraControls.size(); ++i) {
            const auto &b = s.extraControls[i];
            if (!s.buttons->contains(b))
                continue;
            check(SDL_SetRenderClipRect(_renderer, nullptr));
            if (i < 4)
                _backgrounds.button(b->bounds, s.buttons->state(b));
            if (i && i < 4)
                _headings.draw(s.extraText[i - 1]);
        }
        check(SDL_SetRenderClipRect(_renderer, nullptr));
        s.input->draw(std::time(nullptr));
        if (s.buttons->contains(s.extraControls[4])) {
            check(SDL_SetRenderDrawColor(_renderer, 255, 255, 255, 255));
            const auto r = s.extraControls[4]->bounds;
            const SDL_FRect border{float(r.x), float(r.y), float(r.w), float(r.h)};
            check(SDL_RenderRect(_renderer, &border));
        }
        s.scrollView->draw(*s.scroll);
    }
}
} // namespace HackerElite
