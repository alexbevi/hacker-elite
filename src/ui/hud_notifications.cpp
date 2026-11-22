// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/hud_notifications.h"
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
std::string controlId(NotificationIdentity entry) {
    return std::string(entry.kind == NotificationKind::Message ? "hud_message " : "hud_mission ") +
           std::to_string(entry.index);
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
    int origin = 222, target = 222;
    std::uint32_t start = 0, duration = 1;
    float rate = 0;
    bool active = false;
    bool awaitingUpdate = false;
};
struct Row {
    NotificationIdentity entry;
    std::shared_ptr<Button> button;
    Motion motion;
};
} // namespace
struct HudNotifications::State {
    const ContentSet *content;
    std::string locale;
    HudNotificationState published;
    ButtonManager *buttons;
    MessageBox *messages;
    int width, height;
    ScriptCancellation cancellation;
    std::array<std::array<Image, 3>, 2> images;
    std::vector<Row> rows;
    std::weak_ptr<Button> ownedDialog;
    std::optional<NotificationIdentity> selected;
    std::vector<SoundCommand> sounds;
    std::optional<NotificationRequest> request;
    std::optional<std::string> error;
    std::uint32_t now;
    bool started = false, updated = false, failed = false, cancelled = false;
    State(const ContentSet &packs, std::string language, ButtonManager &manager, MessageBox &dialogs,
          HudNotificationState initial, int w, int h, std::uint32_t time, ScriptCancellation token)
        : content(&packs), locale(std::move(language)), published(std::move(initial)), buttons(&manager),
          messages(&dialogs), width(w), height(h), cancellation(std::move(token)), now(time) {}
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
        if (messages->showError(content->catalogs().lookup(locale, "org.hackerelite.base:ui.action.failed.title"),
                           content->catalogs().lookup(locale, "org.hackerelite.base:ui.action.failed.body"), now))
            ownedDialog = buttons->get("msgbox_title");
    }
    std::string tooltip(const HudNotificationState &model, NotificationIdentity entry) const {
        std::string result;
        if (entry.kind == NotificationKind::Message) {
            const auto &message = model.messages.at(entry.index);
            result = content->catalogs()
                         .format(locale, "org.hackerelite.base:hud.notification.message.hover",
                                 {{"subject", formatSessionText(*content, locale, message.subject)},
                                  {"sender", formatSessionText(*content, locale, message.from)}})
                         .message.text;
        } else
            result = formatSessionText(*content, locale, model.missions.at(entry.index).description);
        buttons->validateTooltip(result);
        return result;
    }
    void hover(NotificationIdentity entry, const std::shared_ptr<Button> &button) {
        if (!started || stopped() || failed || messages->visible() || !buttons->contains(button))
            return;
        if (!current(entry))
            return;
        try {
            auto text = tooltip(published, entry);
            button->tooltip = text;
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
        request = NotificationRequest{entry, selected == entry};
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
    int targetX(NotificationIdentity entry, std::size_t messageCount) const {
        const auto offset = entry.kind == NotificationKind::Mission ? messageCount : 0;
        return width - 30 - static_cast<int>(entry.index + offset) * 30;
    }
    bool needsLayout() const {
        return std::any_of(rows.begin(), rows.end(), [&](const Row &row) {
            return !buttons->contains(row.button) ||
                   (row.entry.kind == NotificationKind::Mission && !row.motion.active &&
                    row.button->bounds.x != targetX(row.entry, published.messages.size()));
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
        for (const auto kind : {NotificationKind::Message, NotificationKind::Mission}) {
            std::set<std::uint32_t> ids;
            const auto count = kind == NotificationKind::Message ? model.messages.size() : model.missions.size();
            for (std::uint32_t index = 0; index < count; ++index) {
                const auto id = kind == NotificationKind::Message ? model.messages[index].id : model.missions[index].id;
                if (!id || !ids.insert(id).second)
                    throw std::runtime_error("Invalid notification identity");
                const NotificationIdentity entry{kind, index, id};
                auto old = std::find_if(rows.begin(), rows.end(),
                                        [&](const Row &r) { return r.entry.kind == kind && r.entry.index == index; });
                const auto existing = buttons->get(controlId(entry));
                if (existing && (old == rows.end() || existing != old->button))
                    throw std::runtime_error("Notification control is already registered");
                Row row{entry, existing, {}};
                std::string tip;
                const int target = targetX(entry, model.messages.size());
                if (!existing) {
                    // Preflight every new row before publishing any registration.
                    (void)tooltip(model, entry);
                    tip = content->catalogs()
                              .lookup(locale, kind == NotificationKind::Message
                                                  ? "org.hackerelite.base:hud.notification.message.tooltip"
                                                  : "org.hackerelite.base:hud.notification.mission.tooltip")
                              .message.text;
                    buttons->validateTooltip(tip);
                    row.motion = movement(222, target, 1000, time);
                    row.motion.awaitingUpdate = deferMotionStart;
                    nextSounds.emplace_back(PlaySound{"sounds/newmail.wav", 0.25f});
                } else {
                    if (old->entry != entry ||
                        (kind == NotificationKind::Message &&
                         (published.messages[index].subject != model.messages[index].subject ||
                          published.messages[index].from != model.messages[index].from)) ||
                        (kind == NotificationKind::Mission &&
                         published.missions[index].description != model.missions[index].description))
                        (void)tooltip(model, entry);
                    row.motion = old->motion;
                    if (kind == NotificationKind::Mission && !row.motion.active && existing->bounds.x != target) {
                        row.motion = movement(existing->bounds.x, target, 300, time);
                        row.motion.awaitingUpdate = deferMotionStart;
                    }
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
                row.button = buttons->add(controlId(row.entry), {222, height - 41, 24, 24});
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
            HE_DEBUG(2, Debug::Component::Ui, "Notification arrivals published count=%zu rows=%zu cue=sounds/newmail.wav",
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
    if (width < 24 || height < 41)
        throw std::invalid_argument("Notification screen is too small");
    _state = std::make_shared<State>(content, std::move(locale), buttons, messages, std::move(initial), width, height,
                                     now, std::move(cancellation));
    const std::weak_ptr<State> weak = _state;
    for (unsigned i = 0; i < 2; ++i)
        for (unsigned j = 0; j < 3; ++j) {
            const auto path = std::string("graphics/hud/") + std::array{"email", "mission"}[i] +
                              std::array{".tif", "_h.tif", "_c.tif"}[j];
            _state->images[i][j] = decodeTiff(resources.read(path), path);
            _state->images[i][j].setAlpha(0.85f);
        }
    _state->refresh(_state->published, weak);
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
    for (unsigned i = 0; i < 2; ++i)
        for (unsigned j = 0; j < 3; ++j)
            _images[i][j] = std::make_unique<ImageTexture>(renderer, notifications._state->images[i][j]);
}
void HudNotificationsView::preflight(const HudNotifications::Change &change) {
    const bool clipped = SDL_RenderClipEnabled(_renderer);
    SDL_Rect previous{};
    check(SDL_GetRenderClipRect(_renderer, &previous));
    struct Restore {
        SDL_Renderer *renderer;
        bool enabled;
        SDL_Rect rect;
        ~Restore() { SDL_SetRenderClipRect(renderer, enabled ? &rect : nullptr); }
    } restore{_renderer, clipped, previous};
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
    const bool clipped = SDL_RenderClipEnabled(_renderer);
    SDL_Rect previous{};
    check(SDL_GetRenderClipRect(_renderer, &previous));
    struct Clip {
        SDL_Renderer *renderer;
        bool enabled;
        SDL_Rect bounds;
        ~Clip() { SDL_SetRenderClipRect(renderer, enabled ? &bounds : nullptr); }
    } restore{_renderer, clipped, previous};
    for (const auto &row : state.rows)
        if (state.buttons->contains(row.button)) {
            auto appearance = static_cast<unsigned>(state.buttons->state(row.button));
            if (state.selected == row.entry && state.current(row.entry))
                appearance = appearance == 2 ? 0 : 2;
            check(SDL_SetRenderClipRect(_renderer, &row.button->bounds));
            _images[static_cast<unsigned>(row.entry.kind)][appearance]->draw(row.button->bounds.x, row.button->bounds.y,
                                                                             ImageDrawMode::Opaque);
        }
}
} // namespace HackerElite
