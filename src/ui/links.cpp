// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/links.h"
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
constexpr std::array prefixes{"linksscreen_link ", "linksscreen_deletelink ", "linksscreen_showlink "};
constexpr std::array headingIds{"linksscreen_maintitle", "linksscreen_subtitle"};
constexpr std::array extraIds{"linksscreen_topright", "linksscreen_iptitle", "linksscreen_comptitle",
                              "linksscreen_filter", "linksscreen_filtertext"};
constexpr std::array rowRoles{"link", "action", "display"};
constexpr std::array viewportRoles{"corner", "address", "name", "filter", "input"};
constexpr std::string_view savedLayout = "hacker-elite:links";

struct Box {
    SDL_Rect bounds;
    std::string key, tip;
    SDL_Rect at(int offset) const { return {bounds.x, bounds.y + offset, bounds.w, bounds.h}; }
};
struct Layout {
    std::map<std::string, Box> boxes;
    int capacity = 0, pitch = 0, addressX = 0, nameX = 0;
    bool prefix = false;

    void compose(const ContentSet &views, std::string_view target, const std::string &page,
                 const std::string &source, int height) {
        using enum ScriptKind;
        using Args = std::span<const ScriptValue>;
        const std::array roles{"title", "subtitle", "link", "action", source == "saved" ? "display" : "close",
                               "corner", "address", "name", "filter", "input", "scroll"};
        const int width = std::max(1024, height * 4 / 3);
        const auto number = [](const ScriptValue &value, int low, int high) {
            const auto n = std::get<std::int64_t>(value);
            if (n < low || n > high) throw std::runtime_error("Invalid Links geometry");
            return int(n);
        };
        const std::array<ScriptValue, 3> args{page, source, std::int64_t(height)};
        const auto result = views.invokeView(target, "compose", args, {
            {"rows", {Integer, Integer, Integer, Integer, String}, Nil, [&](Args a) -> ScriptValue {
                if (capacity) throw std::runtime_error("Duplicate Links rows");
                capacity = number(a[0], 1, height / 10);
                pitch = number(a[1], 10, height / capacity);
                addressX = number(a[2], 0, 16384);
                nameX = number(a[3], addressX + 1, 16384);
                const auto &filter = std::get<std::string>(a[4]);
                prefix = filter == "canonical-prefix";
                if (!prefix && filter != "display-contains") throw std::runtime_error("Unknown Links filter");
                return {};
            }},
            {"box", {String, Integer, Integer, Integer, Integer, String, String}, Nil, [&](Args a) -> ScriptValue {
                const int x = number(a[1], 0, width), y = number(a[2], 0, height);
                const SDL_Rect bounds{x, y, number(a[3], 1, width - x), number(a[4], 1, height - y)};
                Box box{bounds, std::get<std::string>(a[5]), std::get<std::string>(a[6])};
                const auto &role = std::get<std::string>(a[0]);
                if (std::ranges::find(roles, role) == roles.end() || !boxes.emplace(role, std::move(box)).second)
                    throw std::runtime_error("Unknown or duplicate Links control");
                return {};
            }}
        });
        if (result != page || !capacity || boxes.size() != roles.size() || nameX >= boxes.at("link").bounds.w)
            throw std::runtime_error("Incomplete Links layout");
        for (unsigned i = 0; i < (source == "saved" ? 3u : 2u); ++i) {
            const auto r = boxes.at(rowRoles[i]).at((capacity - 1) * pitch);
            if (r.h > pitch || r.y + r.h > height) throw std::runtime_error("Links rows exceed viewport");
        }
    }
};
struct Row {
    std::size_t savedIndex;
    std::string address, name;
    std::optional<TextBox> shaped, addressShaped;
    unsigned display;
    bool saved;
};
enum class LinkAction { Connect, Remove, Display, Store };
constexpr std::array actions{LinkAction::Connect, LinkAction::Remove, LinkAction::Display};
unsigned char foldAscii(unsigned char byte) { return byte >= 'A' && byte <= 'Z' ? byte + 32 : byte; }
bool matches(std::string_view name, std::string_view pattern) {
    return pattern.empty() || std::search(name.begin(), name.end(), pattern.begin(), pattern.end(),
        [](unsigned char a, unsigned char b) { return foldAscii(a) == foldAscii(b); }) != name.end();
}
struct Invocation {
    std::size_t index;
    std::string address;
};
void check(bool ok) {
    if (!ok)
        throw std::runtime_error(SDL_GetError());
}
std::string id(unsigned kind, std::size_t row, bool remote) {
    return std::string(remote && kind == 1 ? "linksscreen_addlink " : prefixes[kind]) + std::to_string(row);
}
}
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
    Source source;
    std::vector<std::string> route;
    std::uint64_t epoch = 0;
    std::uint64_t revision = 0;
    std::optional<Browser> browser;
    Layout layout;
    bool reference, started = false, failed = false, cancelled = false;
    std::uint32_t now = 0;
    ScriptCancellation cancellation;
    std::array<RemoteText, 2> headings;
    std::array<std::array<Image, 3>, 3> images;
    std::array<std::shared_ptr<Button>, 2> headingControls;
    std::vector<std::array<std::shared_ptr<Button>, 3>> controls;
    std::vector<Row> rows;
    std::vector<std::string> full, filtered;
    std::string pattern;
    int offset = 0, thumbIndex = 0;
    std::array<std::shared_ptr<Button>, 5> extraControls;
    std::array<RemoteText, 3> extraText;
    std::unique_ptr<ScrollBar> scroll;
    std::unique_ptr<ScrollBarView> scrollView;
    std::unique_ptr<LoginInput> input;
    std::array<std::string, 3> displayTips;
    std::string connectTip, removeTip;
    std::weak_ptr<Button> ownedDialog;
    std::optional<Invocation> invoking, pending;
    std::optional<std::string> error;
    bool closing = false;
    std::shared_ptr<Button> close;
    RemoteText closeText;
    State(SDL_Renderer &render, const Theme &colors, const Resources &assets, const IcuData &runtime,
          const ContentSet &packs, std::string language, const FontSet &faces, ButtonManager &manager,
          MessageBox &dialogs, GameSession &owner, const SessionState &initial, bool force,
          ScriptCancellation token, Source sourceKind, std::optional<Browser> presentation)
        : renderer(&render), theme(&colors), resources(&assets), data(runtime), content(&packs), fonts(&faces),
          buttons(&manager), messages(&dialogs), session(&owner), locale(std::move(language)),
          agent(initial.profile.registration.name), gateway(initial.profile.gateway), source(sourceKind), route(initial.route),
          browser(std::move(presentation)), reference(!force && locale == "en"),
          cancellation(std::move(token)) {}
    ~State() {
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
        const auto &views = browser ? browser->views : *content;
        const std::string_view target = browser ? std::string_view(browser->target) : savedLayout;
        return views.viewText(target, locale, key.find(':') == key.npos ? "hacker-elite:" + key : key, args);
    }
    std::string tip(const char *role) const {
        auto value = text(box(role).tip).message.text;
        buttons->validateTooltip(value);
        return value;
    }
    bool stopped() const { return cancelled || (cancellation && cancellation->load()); }
    bool remote() const { return source != Source::Saved; }
    const SessionState *live() const {
        if (stopped() || !started)
            return nullptr;
        const auto *model = session->state();
        return model && session->revision() == revision && model->profile.registration.name == agent &&
                       model->profile.gateway == gateway && (source == Source::Saved ||
                           (model->connected && !model->obituary && model->route == route && session->remoteAccessEpoch() == epoch))
                   ? model
                   : nullptr;
    }
    bool current(const Invocation &entry, bool allowExpired = false) const {
        const auto *model = live();
        if (!model)
            return false;
        const auto &addresses = remote() ? full : model->links;
        if (entry.index >= addresses.size() || addresses[entry.index] != entry.address)
            return false;

        const auto *host = model->findHost(entry.address);
        if (!host)
            return allowExpired && !remote();
        return host->display <= 2 && (source != Source::Directory || host->listed);
    }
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
    std::vector<Row> prepareRows(const SessionState &model, const std::vector<std::string> &addresses, int start,
                                 const std::vector<std::string> &saved) const {
        std::vector<Row> result;
        std::set<std::string_view> seen;
        for (std::size_t i = 0; i < static_cast<std::size_t>(layout.capacity) && std::size_t(start) + i < addresses.size();
             ++i) {
            const auto &address = addresses[std::size_t(start) + i];
            if (address.empty() || address.size() > 23 || address.find('\0') != address.npos ||
                address.find_first_of("\r\n\v\f") != address.npos)
                throw std::runtime_error("Link addresses must be bounded single lines");
            const auto *host = model.findHost(address);
            if (!seen.insert(address).second || (host ? host->display > 2 : remote()))
                throw std::runtime_error("Links requires unique addresses and supported host display states");
            const auto selected = host ? content->format(host->name.behavior, locale, host->name.key, host->name.arguments)
                                       : content->catalogs().lookup(locale, "hacker-elite:links.expired");
            auto name = selected.message.text;
            if (name.size() > 65536 || name.find_first_of("\r\n\v\f") != name.npos)
                throw std::runtime_error("Link names must be bounded single lines");
            const bool legacy = reference && selected.provider == "hacker-elite" &&
                                selected.message.locale == "en" &&
                                std::all_of(name.begin(), name.end(), [](unsigned char c) { return c < 128; });
            if (legacy)
                name.resize(std::min<std::size_t>(63, name.size()));
            const auto found = std::ranges::find(saved, address);
            if (found == saved.end())
                throw std::runtime_error("Filtered link is outside its captured source");
            Row row{std::size_t(found - saved.begin()), address, std::move(name), {}, {}, host ? host->display : 0,
                std::ranges::find(model.links,address)!=model.links.end()};
            const auto bounds = box("link").at(int(i) * layout.pitch);
            if (std::all_of(address.begin(), address.end(), [](unsigned char c) { return c < 128; }))
                fonts->get(FontRole::Small).layoutLegacy(address);
            else if (i < rows.size() && rows[i].address == address && rows[i].addressShaped)
                row.addressShaped = rows[i].addressShaped;
            else
                row.addressShaped = prepareTextLine(data, address, locale, "links.address", *fonts,
                                                    {bounds.x + layout.addressX, bounds.y,
                                                     layout.nameX - layout.addressX, bounds.h}, FontRole::Small);
            if (legacy)
                fonts->get(FontRole::Small).layoutLegacy(row.name);
            else {
                if (i < rows.size() && rows[i].address == row.address && rows[i].name == row.name && rows[i].shaped)
                    row.shaped = rows[i].shaped;
                else
                    row.shaped =
                        prepareTextLine(data, row.name, selected.message.locale, "links.name", *fonts,
                                        {bounds.x + layout.nameX, bounds.y, bounds.w - layout.nameX, bounds.h}, FontRole::Small);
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
        std::set<std::string_view> seen;
        std::vector<std::string> result;
        for (const auto &address : saved) {
            const auto *host = model.findHost(address);
            if (address.empty() || address.size() > 23 || address.find('\0') != address.npos ||
                address.find_first_of("\r\n\v\f") != address.npos || (host ? host->display > 2 : remote()) ||
                !seen.insert(address).second)
                throw std::runtime_error("Invalid Links address or host");
            if (!host) {
                if (value.empty())
                    result.push_back(address);
            } else if (layout.prefix) {
                const auto *computer = model.findComputer(address);
                if (!computer) throw std::runtime_error("Company link has lost its canonical computer");
                if (matchesCompanyLinkName(computer->name, value)) result.push_back(address);
            } else {
                const auto name = content->format(host->name.behavior, locale, host->name.key, host->name.arguments).message.text;
                if (name.size() > 65536 || name.find_first_of("\r\n\v\f") != name.npos)
                    throw std::runtime_error("Link names must be bounded single lines");
                if (matches(name, value)) result.push_back(address);
            }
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
        if (scroll || extraControls[1]) return;
        const bool large = count >= std::size_t(layout.capacity);
        if (!large && !remote()) return;

        ButtonManager::Replacement transaction(*buttons, {});
        std::array<std::shared_ptr<Button>, 5> controls;
        for (unsigned i = 0; i < viewportRoles.size(); ++i) {
            if (!large && i != 1 && i != 2) continue;
            if (buttons->get(extraIds[i])) throw std::runtime_error("Links control is already registered");
            const auto &spec = box(viewportRoles[i]);
            auto b = buttons->add(extraIds[i], spec.bounds);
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
        auto nextScroll = std::make_unique<ScrollBar>(*buttons, "linksscreen_scroll", box("scroll").bounds,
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
        buttons->makeEditable(extraIds[4]);
        auto nextInput = std::make_unique<LoginInput>(
            *SDL_GetRenderWindow(renderer), *renderer, data, *fonts, *buttons, *messages, content->catalogs(), *theme,
            locale, reference, InputConfiguration{{{extraIds[4], InputFieldStyle::Text}}, extraIds[3]});
        if (stopped())
            throw std::runtime_error("Links preparation cancelled");
        extraControls = std::move(controls);
        scroll = std::move(nextScroll);
        scrollView = std::move(nextView);
        input = std::move(nextInput);
        transaction.commit(ButtonManager::Replacement::Interaction::Retain);
    }
    int clampedIndex(std::size_t count, int value) const {
        return std::min(value, std::max(0, static_cast<int>(count) - layout.capacity));
    }
    void publish(std::vector<std::string> saved, std::vector<std::string> selected, std::string value, int rowOffset,
                 int index, std::vector<Row> prepared, SessionLinkRemoval *removal = nullptr) {
        auto captions = prepareCaptions(prepared);
        ensureScroll(saved.size());
        if (!live()) return;
        if (removal) session->commitLinkRemoval(*removal);
        if (scroll) scroll->publishRange(static_cast<int>(selected.size()), index);
        installRows(std::move(prepared), std::move(captions));
        full.swap(saved);
        filtered.swap(selected);
        pattern.swap(value);
        offset = rowOffset;
        thumbIndex = index;
    }
    void dispatch(std::string role, std::optional<std::size_t> index = {}) {
        if (!available() || closing) return;
        try {
            const bool stored = index && rows.at(*index).saved;
            const auto command = browser ? browser->command(std::move(role), stored) : role;
            if (command.empty()) return;
            if (command == "filter" && input) apply();
            else if (command == "close" && browser) closing = true;
            else if (command == "dial" && index) activate(*index, LinkAction::Connect);
            else if (command == "store" && index) {
                if (!stored) activate(*index, LinkAction::Store);
            } else throw std::runtime_error("Invalid Links command");
        } catch (const std::exception &why) {
            fail(why);
        }
    }
    void apply() {
        auto value = extraControls[4]->caption;
        auto saved = remote() ? full : live()->links;
        auto selected = select(*live(), saved, value);
        const int index = clampedIndex(selected.size(), thumbIndex);
        const int rowOffset = index != thumbIndex ? index : 0;
        auto prepared = prepareRows(*live(), selected, rowOffset, saved);
        publish(std::move(saved), std::move(selected), std::move(value), rowOffset, index, std::move(prepared));
    }
    void scrollChanged(int value) {
        const auto restore = [&] { scroll->publishRange(static_cast<int>(filtered.size()), thumbIndex); };
        if (!available()) {
            restore();
            return;
        }
        try {
            auto prepared = prepareRows(*live(), filtered, value, remote() ? full : live()->links);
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
    void activate(std::size_t index, LinkAction action) {
        if (!live() || failed || pending || messages->visible() || buttons->get("worldmap_largemap") ||
            index >= rows.size())
            return;
        const Invocation clicked{rows[index].savedIndex, rows[index].address};
        if (!current(clicked, action == LinkAction::Remove))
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
            }
        } call(*this);
        try {
            const auto *host = live()->findHost(clicked.address);
            const auto &model = *live();
            if (action == LinkAction::Connect)
                pending = clicked;
            else if (action == LinkAction::Store) {
                auto change = source == Source::Company ? session->prepareCompanyLink(clicked.address,*content) :
                                                           session->prepareDirectoryLink(clicked.address,*content);
                auto prepared = prepareRows(change.state(),filtered,offset,full);
                auto captions = prepareCaptions(prepared);
                if (!current(clicked)) throw std::runtime_error("Remote Links source changed during link preparation");
                session->commitLinkDiscovery(change,*content);
                installRows(std::move(prepared),std::move(captions));
            }
            else if (action == LinkAction::Remove) {
                auto removal = session->prepareLinkRemoval(clicked.index, clicked.address);
                if (!removal || !current(clicked, true))
                    return;
                auto addresses = removal->links();
                auto unfiltered = select(model, addresses, "");
                const int firstIndex = clampedIndex(unfiltered.size(), thumbIndex);
                auto value = input ? extraControls[4]->caption : std::string();
                auto selected = select(model, addresses, value);
                const int index = clampedIndex(selected.size(), firstIndex);
                const int rowOffset = input ? offset : 0;
                auto prepared = prepareRows(model, selected, rowOffset, addresses);
                if (!current(clicked, true))
                    return;
                publish(std::move(addresses), std::move(selected), std::move(value), rowOffset, index,
                        std::move(prepared), &*removal);
            } else if (action == LinkAction::Display) {
                const auto expectedDisplay = host->display;
                const auto display = (expectedDisplay + 1) % 3;
                auto tip = displayTips[display];
                buttons->requestTooltip(tip, now);
                session->setHostDisplay(clicked.address, revision, expectedDisplay, display);
                controls[index][2]->tooltip.swap(tip);
                rows[index].display = display;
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
        if (kind == 2 && index < rows.size() && !valid)
            return;
        if (remote() && kind == 1 && (!valid || rows[index].saved))
            return;
        if (action == PointerAction::Down)
            buttons->press(controls[index][kind]);
        else if (action == PointerAction::Move) {
            const auto tip = kind == 0   ? connectTip
                             : kind == 1 ? removeTip
                             : valid     ? displayTips[live()->findHost(rows[index].address)->display]
                                         : "";
            controls[index][kind]->tooltip = tip;
            buttons->hover(controls[index][kind], now);
        } else if (remote()) {
            dispatch(rowRoles[kind], index);
        } else {
            activate(index, actions[kind]);
        }
    }
};
Links::Links(SDL_Renderer &renderer, const Theme &theme, const IcuData &data, const ContentSet &content,
             std::string locale, const FontSet &fonts, ButtonManager &buttons, MessageBox &messages,
             GameSession &session, const SessionState &initial, const Resources &resources, int height, bool force,
             ScriptCancellation cancellation, Source source, std::optional<Browser> browser,
             const Links *previous) {
    if (!SDL_GetRenderWindow(&renderer))
        throw std::invalid_argument("Links requires a window renderer");
    if (height < 310 || height > 16384)
        throw std::invalid_argument("Unsupported Links screen height");
    _state = std::make_shared<State>(renderer, theme, resources, data, content, std::move(locale), fonts, buttons,
                                     messages, session, initial, force, std::move(cancellation), source, std::move(browser));
    auto &state = *_state;
    const bool directory = source == Source::Directory;
    const bool company = source == Source::Company;
    const bool remote = state.remote();
    if (directory && (!initial.connected || initial.route.size()<2 ||
        (initial.initializedWorld ? initial.initializedWorld->role(initial.route.back())!=InitializedComputerRole::InterNic :
            initial.route.back()!="458.615.48.651")))
        throw std::runtime_error("Directory Links requires InterNIC");
    if (company && (&initial != session.state() || !session.usesGameplay(content)))
        throw std::runtime_error("Company Links requires the live host world");
    if (remote != bool(state.browser)) throw std::logic_error("Expected a browser for remote Links");
    if (previous) {
        const auto &old = *previous->_state;
        if (!remote || old.source != source || !old.available() || old.closing || (old.input && old.input->composing()))
            throw std::runtime_error("Links is busy");
        state.full = old.full;
        state.pattern = old.pattern;
        state.thumbIndex = old.thumbIndex;
        state.offset = old.offset;
    } else if (directory) {
        for (const auto &host : initial.hosts) if (host.listed) state.full.push_back(host.address);
    } else if (company) state.full = session.remoteCompanyLinks();
    else state.full = initial.links;

    if (state.browser) {
        const auto &view = *state.browser;
        state.layout.compose(view.views, view.target, view.page, directory ? "directory" : "company", height);
    } else {
        const auto page = content.invokeView(savedLayout, "open", {}, {});
        state.layout.compose(content, savedLayout, page, "saved", height);
    }
    const auto &title = state.box("title");
    const auto &subtitle = state.box("subtitle");
    MessageArguments args;
    if (company) args.emplace("company", initial.findComputer(initial.route.back())->company);
    state.headings[0] = prepareRemoteText(data, fonts, state.text(title.key, args), RemoteTextStyle::Title,
                                          title.bounds, state.reference);
    state.headings[1] = prepareRemoteText(data, fonts, state.text(subtitle.key), RemoteTextStyle::Subtitle,
                                          subtitle.bounds, state.reference);
    state.connectTip = state.tip("link");
    state.removeTip = state.tip("action");
    if (!remote) {
        const std::array keys{"links.display.hidden.tooltip", "links.display.normal.tooltip",
                              "links.display.coloured.tooltip"};
        for (unsigned i = 0; i < keys.size(); ++i) {
            state.displayTips[i] = state.text(keys[i]).message.text;
            buttons.validateTooltip(state.displayTips[i]);
        }
    }
    const std::array suffixes{"", "_h", "_c"};
    const auto loadIcon = [&](unsigned kind, const std::string &stem) {
        if (stem.empty() || stem.size() > 64 || stem.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789_-") != stem.npos)
            throw std::runtime_error("Invalid Links image");
        for (unsigned mode = 0; mode < 3; ++mode) {
            const auto path = "graphics/" + stem + suffixes[mode] + ".tif";
            state.images[kind][mode] = decodeTiff(resources.read(path), path);
        }
    };
    if (remote) {
        loadIcon(2, state.box("action").key);
    } else {
        loadIcon(0, state.box("action").key);
        loadIcon(1, state.box("display").key);
        loadIcon(2, "add");
    }
    const std::weak_ptr<State> weak = _state;
    state.filtered = state.select(initial, state.full, state.pattern);
    state.thumbIndex = state.clampedIndex(state.filtered.size(), state.thumbIndex);
    state.offset = state.clampedIndex(state.filtered.size(), state.offset);
    state.rows = state.prepareRows(initial, state.filtered, state.offset, state.full);
    if (state.stopped())
        throw std::runtime_error("Links preparation cancelled");
    for (unsigned i = 0; i < 2; ++i) {
        if (buttons.get(headingIds[i])) throw std::runtime_error("Links heading already registered");
        auto b = buttons.add(headingIds[i], state.headings[i].bounds);
        state.headingControls[i] = b;
        b->caption = state.headings[i].text;
        for (auto action : {PointerAction::Move, PointerAction::Down, PointerAction::Up})
            b->on(action, {});
    }
    state.controls.resize(state.layout.capacity);
    for (std::size_t i = 0; i < state.controls.size(); ++i) {
        for (unsigned kind = 0; kind < (remote ? 2u : 3u); ++kind) {
            const auto name = id(kind, i, remote);
            if (buttons.get(name)) throw std::runtime_error("Links row already registered");
            auto b = buttons.add(name, state.box(rowRoles[kind]).at(int(i) * state.layout.pitch));
            state.controls[i][kind] = b;
            for (auto action : {PointerAction::Move, PointerAction::Down, PointerAction::Up})
                b->on(action, [weak, i, kind, action](Button &) {
                    if (auto s = weak.lock())
                        s->pointer(i, kind, action);
                });
        }
    }
    state.ensureScroll(state.full.size());
    if (remote) {
        if (buttons.get("linksscreen_close")) throw std::runtime_error("Links Close already registered");
        const auto &close = state.box("close");
        state.closeText = prepareRemoteText(data, fonts, state.text(close.key), RemoteTextStyle::Button,
                                             close.bounds, state.reference);
        state.close = buttons.add("linksscreen_close", close.bounds);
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
        if (!state.input || !state.input->replace(extraIds[4], draft))
            throw std::runtime_error("Cannot restore the Links filter");
    }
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
        if (heading || row || extra || scroll || control == _state->close)
            result.push_back(control);
    }
    return result;
}
void Links::start() noexcept {
    if (!_state->stopped() && !_state->started) {
        _state->revision = _state->session->revision();
        _state->epoch = _state->session->remoteAccessEpoch();
        _state->started = true;
    }
}
void Links::cancel() {
    _state->cancelled = true;
    _state->pending.reset();
    _state->closeOwned();
    _state->retireViewport();
    for (const auto &b : _state->headingControls)
        _state->buttons->remove(b);
    for (const auto &row : _state->controls)
        for (const auto &b : row)
            _state->buttons->remove(b);
    _state->buttons->remove(_state->close);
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
        if (s.source == Source::Saved && s.full != s.live()->links) {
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
bool Links::accepts(const LinkRequest &request) const { return _state->current({request.index,request.address}); }
bool Links::takeCloseRequest() { return std::exchange(_state->closing,false) && _state->available(); }
Links::Source Links::source() const { return _state->source; }
TutorialRemotePage Links::observation() const {
    return _state->browser ? _state->browser->observation : TutorialRemotePage::None;
}
bool Links::filterFocused() const {
    return _state->input && _state->buttons->highlighted() == _state->extraControls[4];
}
void Links::focusFilter() { _state->buttons->highlight(_state->extraControls[4]); }
LinksView::LinksView(SDL_Renderer &renderer, const FontSet &fonts, const Theme &theme, const Links &links)
    : _renderer(&renderer), _fonts(&fonts), _headings(renderer, fonts, theme), _backgrounds(renderer, theme),
      _legacy(renderer, fonts.get(FontRole::Small)), _shaped(renderer, fonts.cascade(FontRole::Small)),
      _background(theme.color("Background").rgb()), _foreground(theme.color("DefaultText").rgb()),
      _border(theme.color("PanelHighlightBorder").rgb()) {
    if (links._state->renderer != &renderer || links._state->theme != &theme || links._state->fonts != &fonts)
        throw std::invalid_argument("Links view requires its preparation renderer, theme and fonts");
    const auto bounds = links._state->box("link").bounds;
    for (unsigned i = links._state->remote() ? 2 : 0; i < 3; ++i)
        for (unsigned j = 0; j < 3; ++j)
            _icons[i][j] = std::make_unique<ImageTexture>(renderer, links._state->images[i][j]);
    for (unsigned i = 0; i < 2; ++i)
        _rows[i] = std::make_unique<ImageTexture>(
            renderer, makeButtonBackground(bounds.w, bounds.h, theme.color(i ? "DarkPanelB" : "DarkPanelA"),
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
            if (!b || !s.buttons->contains(b))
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
                text(row.address, row.addressShaped, b->bounds.x + s.layout.addressX);
                text(row.name, row.shaped, b->bounds.x + s.layout.nameX);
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
            } else if ((kind == 1 || row.display) && !(s.remote() && row.saved)) {
                check(SDL_SetRenderClipRect(_renderer, &b->bounds));
                const unsigned image = s.remote() ? 2 : kind == 1 ? 0 : row.display == 1 ? 1 : 2;
                _icons[image][state == ButtonState::Pressed       ? 2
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
            check(SDL_SetRenderClipRect(_renderer, nullptr));
            if (i < 4)
                _backgrounds.button(b->bounds, s.buttons->state(b));
            if (i && i < 4)
                _headings.draw(s.extraText[i - 1]);
        }
        check(SDL_SetRenderClipRect(_renderer, nullptr));
        if (s.input) s.input->draw(std::time(nullptr));
        if (s.extraControls[4] && s.buttons->contains(s.extraControls[4])) {
            check(SDL_SetRenderDrawColor(_renderer, 255, 255, 255, 255));
            const auto r = s.extraControls[4]->bounds;
            const SDL_FRect border{float(r.x), float(r.y), float(r.w), float(r.h)};
            check(SDL_RenderRect(_renderer, &border));
        }
        if (s.scroll) s.scrollView->draw(*s.scroll);
    }
    if (s.close) {
        check(SDL_SetRenderClipRect(_renderer,&s.close->bounds));
        _backgrounds.button(s.close->bounds,s.buttons->state(s.close));_headings.draw(s.closeText);
    }
}
}
