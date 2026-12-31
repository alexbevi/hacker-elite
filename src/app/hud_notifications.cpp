// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/hud_notifications.h"
#include "app/game_entry.h"
#include "app/view_audio.h"
#include "app/view_text.h"
#include "ui/restore_clip.h"
#include "ui/view_image.h"
#include "content/content_set.h"
#include "debug/log.h"
#include <algorithm>
#include <set>
#include <utility>

namespace HackerElite {
namespace {
// One cue per new row, bounded by the two 256-entry session lists.
constexpr std::size_t maxPendingArrivalSounds = 512;
std::string_view name(NotificationKind kind) {
    switch (kind) {
    case NotificationKind::Message:
        return "message";
    case NotificationKind::Mission:
        return "mission";
    }
    throw std::invalid_argument("Unknown notification kind");
}
NotificationKind notificationKind(std::string_view key) {
    if (key == "message") return NotificationKind::Message;
    if (key == "mission") return NotificationKind::Mission;
    throw std::runtime_error("Unknown notification list");
}
std::size_t listSize(const HudNotificationState &model, NotificationKind kind) {
    return kind == NotificationKind::Message ? model.messages.size() : model.missions.size();
}
struct Strip {
    NotificationKind kind;
    std::string prefix, tip, hover;
    SDL_Rect origin;
    int first, step;
    std::optional<NotificationKind> offsetList;
    std::uint32_t arrival = 0, reflow = 0;
    std::optional<PlaySound> sound;
    std::array<Image, 3> images;
    std::array<std::array<std::size_t, 3>, 2> appearances{};

    std::string controlId(std::uint32_t index) const { return prefix + std::to_string(index); }
};

void composeAppearances(const ContentSet &content, std::span<Strip> strips) {
    constexpr std::array<std::string_view, 3> states{"normal", "highlighted", "pressed"};
    const auto view = content.activateView("hacker-elite:hud-notification-appearance");
    for (auto &strip : strips) {
        for (std::size_t selected = 0; selected < strip.appearances.size(); ++selected) {
            for (std::size_t pointer = 0; pointer < states.size(); ++pointer) {
                const std::array<ScriptValue, 3> facts{
                    std::string(name(strip.kind)), std::string(states[pointer]), bool(selected)};
                const auto value = view->invoke("select", facts);
                const auto *result = std::get_if<std::string>(&value);
                if (!result) throw std::runtime_error("Invalid notification appearance");
                const auto texture = std::ranges::find(states, *result);
                if (texture == states.end()) throw std::runtime_error("Invalid notification appearance");
                strip.appearances[selected][pointer] = std::size_t(texture - states.begin());
            }
        }
    }
}

std::array<Strip, 2> compose(const GameEntry::Form &form, const Resources &resources, int width, int height) {
    using enum ScriptKind;
    using ViewArguments::number;
    using ViewArguments::string;
    std::array<Strip, 2> strips{};
    std::size_t count = 0, bytes = 0;
    const std::array<ScriptValue, 3> args{form.page, std::int64_t(width), std::int64_t(height)};
    auto image = [&](auto a) -> ScriptValue {
        if (count == strips.size() || (count && !strips[count - 1].arrival))
            throw std::runtime_error("Unexpected notification image");
        auto &strip = strips[count++];
        strip.kind = notificationKind(string(a[9]));
        strip.prefix = string(a[0]);
        if (strip.prefix.empty() || strip.prefix.size() > 128 ||
            (count == 2 && (strip.kind == strips.front().kind || strip.prefix.starts_with(strips.front().prefix) ||
                            strips.front().prefix.starts_with(strip.prefix))))
            throw std::runtime_error("Invalid or overlapping notification strips");
        strip.origin = ViewArguments::region(a.subspan(4));
        if (strip.origin.x + strip.origin.w > width || strip.origin.y + strip.origin.h > height)
            throw std::runtime_error("Notification origin outside viewport");
        const int opacity = number(a[8], 0, 100);
        for (std::size_t i = 0; i < strip.images.size(); ++i)
            strip.images[i] = loadViewImage(resources, string(a[i + 1]), opacity, i, bytes);
        strip.tip = string(a[10]);
        return {};
    };
    auto flow = [&](auto a, std::optional<NotificationKind> offsetList) -> ScriptValue {
        if (!count || strips[count - 1].arrival) throw std::runtime_error("Unexpected notification layout");
        auto &strip = strips[count - 1];
        strip.offsetList = offsetList;
        strip.first = number(a[0], 0, width - strip.origin.w);
        strip.step = number(a[1], -1024, 1024);
        strip.arrival = number(a[2], 1, 60000);
        strip.reflow = number(a[3], 0, 60000);
        strip.hover = string(a[4]);
        if (strip.hover == "description" && strip.kind != NotificationKind::Mission)
            throw std::runtime_error("Only missions have descriptions");
        return {};
    };
    auto sound = [&](auto a) -> ScriptValue {
        if (!count || strips[count - 1].sound) throw std::runtime_error("Unexpected notification cue");
        strips[count - 1].sound = PlaySound{ViewAudio::sample(a[0]), number(a[1], 0, 100) / 100.f};
        return {};
    };
    if (form.content.invokeView(form.target, "compose", args, {
            {"image", {String, String, String, String, Integer, Integer, Integer, Integer, Integer, String, String}, Nil, image},
            {"flow", {Integer, Integer, Integer, Integer, String}, Nil, [&](auto a) {
                return flow(a, count == 2 ? std::optional{strips.front().kind} : std::nullopt);
            }},
            {"flow_from", {Integer, Integer, Integer, Integer, String, String}, Nil, [&](auto a) {
                const auto &list = string(a[5]);
                return flow(a, list.empty() ? std::nullopt : std::optional{notificationKind(list)});
            }},
            {"sound", {String, Integer}, Nil, sound}}) != "form" || count != strips.size() || !strips.back().arrival)
        throw std::runtime_error("Incomplete notification layout");
    composeAppearances(form.content, strips);
    return strips;
}

bool matches(const HudNotificationState &model, NotificationIdentity entry) {
    name(entry.kind);
    if (entry.kind == NotificationKind::Message)
        return entry.index < model.messages.size() && entry.id == model.messages[entry.index].id;
    return entry.index < model.missions.size() && entry.id == model.missions[entry.index].id;
}
void check(bool ok) {
    if (!ok)
        throw std::runtime_error(SDL_GetError());
}
struct Motion {
    int origin = 0, target = 0;
    std::uint32_t start = 0, duration = 1;
    float rate = 0;
    bool active = false;
    bool awaitingUpdate = false;
};
struct Row {
    NotificationIdentity entry;
    std::shared_ptr<Button> button;
    Motion motion;
    std::string hoverText;
};
} // namespace
struct HudNotifications::State {
    GameEntry::Form form;
    std::string locale;
    HudNotificationState published;
    ButtonManager *buttons;
    MessageBox *messages;
    ScriptCancellation cancellation;
    std::array<Strip, 2> strips;
    std::vector<Row> rows;
    std::weak_ptr<Button> ownedDialog;
    std::optional<NotificationIdentity> selected;
    std::vector<SoundCommand> sounds;
    std::optional<NotificationRequest> request;
    std::optional<std::string> error;
    int width, height;
    std::uint32_t now;
    bool started = false, updated = false, failed = false, cancelled = false;
    State(const ContentSet &packs, std::string language, ButtonManager &manager, MessageBox &dialogs,
          HudNotificationState initial, const Resources &resources, int w, int h, std::uint32_t time, ScriptCancellation token)
        : form(packs, HudNotifications::operation, "", "HUD notifications"), locale(std::move(language)),
          published(std::move(initial)), buttons(&manager), messages(&dialogs), cancellation(std::move(token)),
          strips(compose(form, resources, w, h)), width(w), height(h), now(time) {}
    const Strip &stripFor(NotificationKind kind) const {
        return strips.front().kind == kind ? strips.front() : strips.back();
    }
    ~State() {
        closeOwned();
        for (const auto &row : rows)
            buttons->remove(row.button);
    }
    bool stopped() const { return cancelled || (cancellation && cancellation->load()); }
    bool current(NotificationIdentity entry) const {
        return !stopped() && started && matches(published, entry);
    }
    void closeOwned() {
        if (auto title = ownedDialog.lock(); title && buttons->contains(title))
            messages->close();
        ownedDialog.reset();
    }
    void failure(const std::exception &why) {
        sounds.clear();
        request.reset();
        if (stopped())
            return;
        failed = true;
        error = why.what();
        closeOwned();
        if (messages->showError(form.content.catalogs().lookup(locale, "hacker-elite:ui.action.failed.title"),
                           form.content.catalogs().lookup(locale, "hacker-elite:ui.action.failed.body"), now))
            ownedDialog = buttons->get("msgbox_title");
    }
    std::string composeTooltip(const HudNotificationState &model, NotificationIdentity entry) const {
        using enum ScriptKind;
        using ViewArguments::string;
        const std::array<ScriptValue, 4> args{form.page, std::int64_t(width), std::int64_t(height),
                                               std::string(name(entry.kind))};
        return composeViewText(form, locale, args, {
            {"value", {String}, String, [&](auto values) -> ScriptValue {
                const auto &field = string(values[0]);
                if (entry.kind == NotificationKind::Message) {
                    const auto &message = model.messages.at(entry.index);
                    if (field == "subject") return formatSessionText(form.content, locale, message.subject);
                    if (field == "sender") return formatSessionText(form.content, locale, message.from);
                } else if (field == "description") {
                    return formatSessionText(form.content, locale, model.missions.at(entry.index).description);
                }
                throw std::runtime_error("Unknown notification tooltip field");
            }}
        });
    }
    std::string tooltip(const HudNotificationState &model, NotificationIdentity entry) const {
        const auto &strip = stripFor(entry.kind);
        if (strip.hover == "script") return composeTooltip(model, entry);
        if (strip.hover.empty()) return form.content.viewText(form.target, locale, strip.tip).message.text;
        if (strip.hover == "description")
            return formatSessionText(form.content, locale, model.missions.at(entry.index).description);
        MessageArguments arguments;
        if (entry.kind == NotificationKind::Message) {
            const auto &message = model.messages.at(entry.index);
            arguments = {{"subject", formatSessionText(form.content, locale, message.subject)},
                         {"sender", formatSessionText(form.content, locale, message.from)}};
        }
        return form.content.viewText(form.target, locale, strip.hover, arguments).message.text;
    }
    void hover(NotificationIdentity entry, const std::shared_ptr<Button> &button) {
        if (!started || stopped() || failed || messages->visible() || !buttons->contains(button))
            return;
        if (!current(entry))
            return;
        const auto row = std::ranges::find(rows, entry, &Row::entry);
        if (row == rows.end() || row->button != button) return;
        try {
            button->tooltip = row->hoverText;
            buttons->hover(button, now);
        } catch (const std::exception &why) {
            failure(why);
        }
    }
    void activate(NotificationIdentity entry, const std::shared_ptr<Button> &button) {
        if (!started || stopped() || failed || request || messages->visible() || !buttons->contains(button))
            return;
        if (!current(entry))
            return;
        try {
            const auto kind = name(entry.kind);
            auto command = form.dispatch({"action", std::string(kind)}, selected == entry).command;
            if (!command || stopped()) return;
            const bool close = command->name == "close";
            if ((!close && command->name != "open") || command->argument.size() > 257)
                throw std::runtime_error("Invalid notification command");
            if (command->argument.empty())
                command->argument = close ? "close" : kind;
            request = NotificationRequest{entry, close, std::move(command->argument)};
        } catch (const std::exception &why) {
            failure(why);
        }
    }
    Motion movement(int origin, int target, std::uint32_t duration, std::uint32_t time) const {
        return {origin, target, time, duration, static_cast<float>(static_cast<double>(target - origin) / duration),
                true};
    }
    struct PreparedRows {
        struct Binding {
            std::shared_ptr<Button> button;
            Button::PreparedCallback up, move;
        };
        std::vector<Row> rows;
        std::vector<Binding> bindings;
        std::vector<SoundCommand> sounds;
        std::optional<NotificationIdentity> selected;
        std::unique_ptr<ButtonManager::Replacement> transaction;
        std::uint32_t time;
        std::size_t arrivals = 0;
    };
    int targetX(NotificationIdentity entry, const HudNotificationState &model) const {
        const auto &strip = stripFor(entry.kind);
        const auto slot = entry.index + (strip.offsetList ? listSize(model, *strip.offsetList) : 0);
        return strip.first + static_cast<int>(slot) * strip.step;
    }
    bool needsLayout() const {
        return std::any_of(rows.begin(), rows.end(), [&](const Row &row) {
            return !buttons->contains(row.button) ||
                   (stripFor(row.entry.kind).reflow && !row.motion.active &&
                    row.button->bounds.x != targetX(row.entry, published));
        });
    }
    std::unique_ptr<PreparedRows> prepareRows(const HudNotificationState &model, const std::weak_ptr<State> &weak,
                                              std::uint32_t time, bool deferMotionStart = false) {
        if (model.messages.size() > 256 || model.missions.size() > 256)
            throw std::runtime_error("Too many notification entries");
        struct Prepared {
            Row row;
            std::string tip;
            bool bind;
        };
        std::vector<Prepared> next;
        next.reserve(model.messages.size() + model.missions.size());
        std::vector<SoundCommand> nextSounds;
        nextSounds.reserve(next.capacity());
        for (const auto &strip : strips) {
            const auto kind = strip.kind;
            std::set<std::uint32_t> ids;
            const auto count = listSize(model, kind);
            for (std::uint32_t index = 0; index < count; ++index) {
                const auto id = kind == NotificationKind::Message ? model.messages[index].id : model.missions[index].id;
                if (!id || !ids.insert(id).second)
                    throw std::runtime_error("Invalid notification identity");
                const NotificationIdentity entry{kind, index, id};
                auto old = std::find_if(rows.begin(), rows.end(),
                                        [&](const Row &r) { return r.entry.kind == kind && r.entry.index == index; });
                const auto existing = buttons->get(strip.controlId(index));
                if (existing && (old == rows.end() || existing != old->button))
                    throw std::runtime_error("Notification control is already registered");
                Row row{entry, existing, {}, {}};
                std::string tip;
                const int target = targetX(entry, model);
                if (!existing) {
                    // Preflight every new row before publishing any registration.
                    tip = form.content.viewText(form.target, locale, strip.tip).message.text;
                    buttons->validateTooltip(tip);
                    row.motion = movement(strip.origin.x, target, strip.arrival, time);
                    row.motion.awaitingUpdate = deferMotionStart;
                    if (strip.sound) nextSounds.emplace_back(*strip.sound);
                } else {
                    row.motion = old->motion;
                    if (strip.reflow && !row.motion.active && existing->bounds.x != target) {
                        row.motion = movement(existing->bounds.x, target, strip.reflow, time);
                        row.motion.awaitingUpdate = deferMotionStart;
                    }
                }
                const bool changed = !existing || old->entry != entry ||
                    (kind == NotificationKind::Message &&
                     (published.messages[index].subject != model.messages[index].subject ||
                      published.messages[index].from != model.messages[index].from)) ||
                    (kind == NotificationKind::Mission &&
                     published.missions[index].description != model.missions[index].description);
                if (changed) {
                    row.hoverText = tooltip(model, entry);
                    buttons->validateTooltip(row.hoverText);
                } else {
                    row.hoverText = old->hoverText;
                }
                next.push_back({std::move(row), std::move(tip), !existing || old->entry != entry});
            }
        }
        if (stopped())
            throw std::runtime_error("Notification preparation cancelled");
        // Keep old slots/geometry on compaction; callbacks capture the refreshed ID.
        if (sounds.size() + nextSounds.size() > maxPendingArrivalSounds)
            throw std::runtime_error("Notification sound queue is full");
        auto result = std::make_unique<PreparedRows>();
        result->time = time;
        result->arrivals = nextSounds.size();
        result->selected = selected && matches(model, *selected) ? selected : std::nullopt;
        result->rows.reserve(next.size());
        result->bindings.reserve(next.size());
        result->sounds = sounds;
        result->sounds.reserve(sounds.size() + nextSounds.size());
        for (auto &cue : nextSounds)
            result->sounds.push_back(std::move(cue));
        result->transaction =
            std::make_unique<ButtonManager::Replacement>(*buttons, std::span<const std::shared_ptr<Button>>{});
        for (auto &prepared : next) {
            auto &row = prepared.row;
            if (!row.button) {
                const auto &strip = stripFor(row.entry.kind);
                row.button = buttons->add(strip.controlId(row.entry.index), strip.origin);
                row.button->tooltip = std::move(prepared.tip);
            }
            if (!prepared.bind)
                continue;
            const auto entry = row.entry;
            const std::weak_ptr<Button> button = row.button;
            auto up = Button::prepareCallback(PointerAction::Up, [weak, entry, button](Button &) {
                if (auto state = weak.lock())
                    if (auto control = button.lock()) state->activate(entry, control);
            });
            auto move = Button::prepareCallback(PointerAction::Move, [weak, entry, button](Button &) {
                if (auto state = weak.lock())
                    if (auto control = button.lock()) state->hover(entry, control);
            });
            result->bindings.push_back({row.button, std::move(up), std::move(move)});
        }
        for (auto &prepared : next)
            result->rows.push_back(std::move(prepared.row));
        return result;
    }
    void publishRows(PreparedRows &next) noexcept {
        for (auto &binding : next.bindings) {
            binding.button->publishCallback(std::move(binding.up));
            binding.button->publishCallback(std::move(binding.move));
        }
        for (const auto &old : rows)
            if (std::none_of(next.rows.begin(), next.rows.end(),
                             [&](const Row &row) { return old.button == row.button; }))
                buttons->remove(old.button);
        rows.swap(next.rows);
        sounds.swap(next.sounds);
        selected = next.selected;
        now = next.time;
        next.transaction->commit(ButtonManager::Replacement::Interaction::Retain);
        if (next.arrivals && started)
            HE_DEBUG(2, Debug::Component::Ui, "Notification arrival cues published count=%zu rows=%zu",
                     next.arrivals, rows.size());
    }
    void refresh(const HudNotificationState &model, const std::weak_ptr<State> &weak) {
        auto next = prepareRows(model, weak, now);
        publishRows(*next);
    }
};
struct HudNotifications::Change::Data {
    std::shared_ptr<State> owner;
    HudNotificationState next;
    std::unique_ptr<State::PreparedRows> rows;
};
HudNotifications::Change::Change(std::unique_ptr<Data> data) : _data(std::move(data)) {}
HudNotifications::Change::Change(Change &&) noexcept = default;
HudNotifications::Change::~Change() = default;
void HudNotifications::Change::select(std::optional<NotificationIdentity> entry) {
    if (!_data || (entry && !matches(_data->next, *entry)))
        throw std::invalid_argument("Cannot select a stale proposed notification");
    _data->rows->selected = entry;
}
const HudNotificationState &HudNotifications::published() const noexcept { return _state->published; }
HudNotifications::Change HudNotifications::prepareChange(HudNotificationState next, std::uint32_t now) {
    if (_state->stopped() || !_state->started || _state->failed)
        throw std::runtime_error("Notifications are inactive");
    auto data = std::make_unique<Change::Data>();
    data->owner = _state;
    data->next = std::move(next);
    data->rows = _state->prepareRows(data->next, _state, now, true);
    return Change(std::move(data));
}
void HudNotifications::publishChange(Change &change) noexcept {
    auto &data = *change._data;
    data.owner->published = std::move(data.next);
    data.owner->publishRows(*data.rows);
    change._data.reset();
}
HudNotifications::HudNotifications(const ContentSet &content, std::string locale, ButtonManager &buttons,
                                   MessageBox &messages, HudNotificationState initial,
                                   const Resources &resources, int width, int height, std::uint32_t now,
                                   ScriptCancellation cancellation) {
    _state = std::make_shared<State>(content, std::move(locale), buttons, messages, std::move(initial), resources,
                                     width, height, now, std::move(cancellation));
    const std::weak_ptr<State> weak = _state;
    _state->refresh(_state->published, weak);
}
std::vector<std::shared_ptr<Button>> HudNotifications::registrations() const {
    std::vector<std::shared_ptr<Button>> controls;
    controls.reserve(_state->rows.size());
    for (const auto &row : _state->rows)
        controls.push_back(row.button);
    return controls;
}
std::unique_ptr<HudNotifications> HudNotifications::prepareReload(const ContentSet &content, const Resources &resources,
                                                                  std::uint32_t now) const {
    const auto &old = *_state;
    if (old.stopped() || !old.started || old.request)
        throw std::runtime_error("HUD notifications are changing");
    auto next = std::make_unique<HudNotifications>(content, old.locale, *old.buttons, *old.messages, old.published,
                                                    resources, old.width, old.height, now, old.cancellation);
    next->_state->selected = old.selected;
    next->_state->sounds = old.sounds;
    next->start();
    next->update(now, false, {}, false);
    return next;
}
void HudNotifications::start() noexcept {
    if (!_state->stopped())
        _state->started = true;
}
HudNotifications::~HudNotifications() { cancel(); }
void HudNotifications::cancel() {
    _state->cancelled = true;
    _state->request.reset();
    _state->sounds.clear();
    _state->closeOwned();
    for (const auto &row : _state->rows)
        _state->buttons->remove(row.button);
}
void HudNotifications::setEventTime(std::uint32_t now) noexcept { _state->now = now; }
void HudNotifications::event(SDL_Renderer &renderer, const SDL_Event &event, std::uint32_t now) {
    if (!_state->stopped() && _state->started) {
        _state->now = now;
        _state->buttons->event(renderer, event);
    }
}
void HudNotifications::update(std::uint32_t now, bool running, std::optional<HudNotificationState> next,
                              bool animations) {
    auto &state = *_state;
    if (state.stopped() || !state.started)
        return;
    state.updated = true;
    state.now = now;
    for (auto &row : state.rows)
        if (row.motion.active) {
            auto &m = row.motion;
            if (m.awaitingUpdate) {
                // Native HUD movement starts after the world mutation, not at the input event.
                const auto queued = now - m.start;
                if (animations && queued >= 0x80000000U)
                    continue;
                m.start = now;
                m.awaitingUpdate = false;
                HE_DEBUG(2, Debug::Component::Ui,
                         "Notification motion started kind=%s slot=%u id=%u from=%d to=%d duration-ms=%u queued-ms=%u",
                         name(row.entry.kind).data(), row.entry.index, row.entry.id, m.origin, m.target, m.duration, queued);
            }
            const auto elapsed = now - m.start;
            if (animations && elapsed >= 0x80000000U)
                continue;
            const bool done = !animations || elapsed >= m.duration;
            if (state.buttons->contains(row.button))
                row.button->bounds.x =
                    done ? m.target : m.origin + static_cast<int>(static_cast<double>(elapsed) * m.rate);
            m.active = !done;
            if (done)
                HE_DEBUG(3, Debug::Component::Ui, "Notification motion finished kind=%s slot=%u id=%u elapsed-ms=%u target=%d",
                         name(row.entry.kind).data(), row.entry.index, row.entry.id, elapsed, m.target);
        }
    if (state.failed || !running)
        return;
    try {
        if (next) {
            state.refresh(*next, _state);
            state.published = std::move(*next);
        } else if (state.needsLayout()) {
            state.refresh(state.published, _state);
        }
    } catch (const std::exception &why) {
        state.failure(why);
    }
}
void HudNotifications::rebaseClock(std::uint32_t now) noexcept {
    if (!_state->stopped() && !_state->updated) {
        _state->now = now;
        for (auto &row : _state->rows)
            row.motion.start = now;
    }
}
void HudNotifications::setSelection(std::optional<NotificationIdentity> entry) {
    if (entry && !current(*entry))
        throw std::invalid_argument("Cannot select a stale notification");
    if (!_state->stopped())
        _state->selected = entry;
}
bool HudNotifications::current(NotificationIdentity entry) const { return _state->current(entry); }
bool HudNotifications::animating() const {
    return !_state->stopped() && _state->started &&
           std::any_of(_state->rows.begin(), _state->rows.end(), [](const auto &row) { return row.motion.active; });
}
std::optional<NotificationRequest> HudNotifications::takeRequest() {
    auto request = std::exchange(_state->request, {});
    return request && current(request->entry) ? request : std::nullopt;
}
std::optional<std::string> HudNotifications::takeError() { return std::exchange(_state->error, {}); }
std::vector<SoundCommand> HudNotifications::takeSoundCommands() {
    auto &s = *_state;
    if (s.stopped() || s.failed) {
        s.sounds.clear();
        return {};
    }
    return s.started ? std::exchange(s.sounds, {}) : std::vector<SoundCommand>{};
}
HudNotificationsView::HudNotificationsView(SDL_Renderer &renderer, const HudNotifications &notifications)
    : _renderer(&renderer) {
    for (const auto &strip : notifications._state->strips)
        for (unsigned j = 0; j < strip.images.size(); ++j)
            _images[static_cast<unsigned>(strip.kind)][j] = std::make_unique<ImageTexture>(renderer, strip.images[j]);
}
void HudNotificationsView::preflight(const HudNotifications::Change &change) {
    const RestoreClip restore(_renderer);
    for (const auto &row : change._data->rows->rows) {
        check(SDL_SetRenderClipRect(_renderer, &row.button->bounds));
        _images[static_cast<unsigned>(row.entry.kind)][0]->draw(row.button->bounds.x, row.button->bounds.y,
                                                                ImageDrawMode::Opaque);
    }
}
void HudNotificationsView::draw(const HudNotifications &notifications) {
    const auto &state = *notifications._state;
    if (state.stopped())
        return;
    const RestoreClip restore(_renderer);
    for (const auto &row : state.rows)
        if (state.buttons->contains(row.button)) {
            const auto &strip = state.stripFor(row.entry.kind);
            const auto pointer = static_cast<std::size_t>(state.buttons->state(row.button));
            const bool selected = state.selected == row.entry && state.current(row.entry);
            const auto appearance = strip.appearances[selected][pointer];
            check(SDL_SetRenderClipRect(_renderer, &row.button->bounds));
            _images[static_cast<unsigned>(row.entry.kind)][appearance]->draw(row.button->bounds.x, row.button->bounds.y,
                                                                             ImageDrawMode::Opaque);
        }
}
} // namespace HackerElite
