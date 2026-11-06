// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/hud_notifications.h"
#include "audio/resource_key.h"
#include <cmath>
#include <algorithm>
#include <limits>
#include <set>
#include <utility>
#include <variant>

namespace HackerElite {
namespace {
// One cue per new row, bounded by the two 256-entry session lists.
constexpr std::size_t maxPendingArrivalSounds = 512;
constexpr auto behavior = "org.hackerelite.base:desktop.notifications";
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
bool matches(const SessionState &model, NotificationIdentity entry) {
    name(entry.kind);
    if (entry.kind == NotificationKind::Message)
        return entry.index < model.messages.size() && entry.id == model.messages[entry.index].id;
    return entry.index < model.missions.size() && entry.id == model.missions[entry.index].id;
}
void check(bool ok) {
    if (!ok)
        throw std::runtime_error(SDL_GetError());
}
struct Notice {
    CatalogSelection title, body;
};
using Effect = std::variant<bool, Notice>;
struct Motion {
    int origin = 222, target = 222;
    std::uint32_t start = 0, duration = 1;
    float rate = 0;
    bool active = false;
};
struct Row {
    NotificationIdentity entry;
    std::shared_ptr<Button> button;
    Motion motion;
};
} // namespace
struct HudNotifications::State {
    const ContentSet *content;
    std::string locale, agent;
    std::uint64_t revision = 0;
    ButtonManager *buttons;
    MessageBox *messages;
    GameSession *session;
    int width, height;
    ScriptCancellation cancellation;
    std::unique_ptr<BehaviorInstance> instance;
    std::array<std::array<Image, 3>, 2> images;
    std::vector<Row> rows;
    std::weak_ptr<Button> ownedDialog;
    std::optional<NotificationIdentity> selected, invoking;
    std::optional<Effect> staged;
    std::optional<PlaySound> stagedSound;
    std::vector<SoundCommand> sounds;
    bool arriving = false;
    std::optional<NotificationRequest> request;
    std::optional<std::string> error;
    std::uint32_t now;
    bool started = false, updated = false, failed = false, cancelled = false;
    State(const ContentSet &packs, std::string language, ButtonManager &manager, MessageBox &dialogs,
          GameSession &owner, const SessionState &initial, int w, int h, std::uint32_t time, ScriptCancellation token)
        : content(&packs), locale(std::move(language)), agent(initial.profile.registration.name), buttons(&manager),
          messages(&dialogs), session(&owner), width(w), height(h), cancellation(std::move(token)), now(time) {}
    ~State() {
        closeOwned();
        for (const auto &row : rows)
            buttons->remove(row.button);
    }
    bool stopped() const { return cancelled || (cancellation && cancellation->load()); }
    const SessionState *live() const {
        const auto *model = session->state();
        return started && model && model->profile.registration.name == agent && session->revision() == revision
                   ? model
                   : nullptr;
    }
    bool current(NotificationIdentity entry) const {
        const auto *model = live();
        return !stopped() && model && matches(*model, entry);
    }
    void closeOwned() {
        if (auto title = ownedDialog.lock(); title && buttons->contains(title))
            messages->close();
        ownedDialog.reset();
    }
    void failure(const std::exception &why) {
        instance->cancel();
        sounds.clear();
        request.reset();
        if (stopped())
            return;
        failed = true;
        error = why.what();
        closeOwned();
        if (messages->show(content->catalogs().lookup(locale, "org.hackerelite.base:ui.action.failed.title"),
                           content->catalogs().lookup(locale, "org.hackerelite.base:ui.action.failed.body"), now))
            ownedDialog = buttons->get("msgbox_title");
    }
    void stage(Effect effect) {
        if (staged)
            throw std::runtime_error("Notifications accept one effect per activation");
        staged = std::move(effect);
    }
    std::string tooltip(const SessionState &model, NotificationIdentity entry) const {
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
    void stale(NotificationIdentity entry, const std::shared_ptr<Button> &button) {
        if (buttons->contains(button)) {
            buttons->remove(button);
            error = "Notification no longer matches its session entry";
        }
        if (selected == entry)
            selected.reset();
    }
    void hover(NotificationIdentity entry, const std::shared_ptr<Button> &button) {
        if (!started || stopped() || failed || messages->visible() || !buttons->contains(button))
            return;
        if (!current(entry)) {
            stale(entry, button);
            return;
        }
        try {
            auto text = tooltip(*live(), entry);
            button->tooltip = text;
            buttons->hover(button, now);
        } catch (const std::exception &why) {
            failure(why);
        }
    }
    void activate(NotificationIdentity entry, const std::shared_ptr<Button> &button) {
        if (!started || stopped() || failed || request || messages->visible() || !buttons->contains(button))
            return;
        if (!current(entry)) {
            stale(entry, button);
            return;
        }
        if (invoking)
            throw std::logic_error("Notification activation is already running");
        invoking = entry;
        struct Invocation {
            State &state;
            explicit Invocation(State &s) : state(s) {}
            Invocation(const Invocation &) = delete;
            Invocation &operator=(const Invocation &) = delete;
            ~Invocation() {
                state.invoking.reset();
                state.staged.reset();
            }
        } call(*this);
        try {
            const std::array<ScriptValue, 4> args{std::string(name(entry.kind)), std::int64_t(entry.index),
                                                  std::int64_t(entry.id), selected == entry};
            instance->invoke("activate", args, cancellation);
            if (stopped() || !staged || !current(entry))
                return;
            if (const auto *close = std::get_if<bool>(&*staged))
                request = NotificationRequest{entry, *close};
            else {
                const auto &notice = std::get<Notice>(*staged);
                if (messages->show(notice.title, notice.body, now))
                    ownedDialog = buttons->get("msgbox_title");
            }
        } catch (const std::exception &why) {
            failure(why);
        }
    }
    std::optional<PlaySound> arrival(NotificationIdentity entry) {
        if (arriving || invoking)
            throw std::logic_error("Notification arrival is already running");
        arriving = true;
        stagedSound.reset();
        struct Invocation {
            State &state;
            explicit Invocation(State &s) : state(s) {}
            Invocation(const Invocation &) = delete;
            ~Invocation() {
                state.arriving = false;
                state.stagedSound.reset();
            }
        } call(*this);
        const std::array<ScriptValue, 3> args{std::string(name(entry.kind)), std::int64_t(entry.index),
                                              std::int64_t(entry.id)};
        instance->invoke("arrive", args, cancellation);
        if (stopped())
            throw std::runtime_error("Notification arrival preparation cancelled");
        return std::move(stagedSound);
    }
    Motion movement(NotificationIdentity entry, int origin, int target, std::string_view phase) {
        const std::array<ScriptValue, 2> args{std::string(name(entry.kind)), std::string(phase)};
        const auto value = std::get<std::int64_t>(instance->invoke("duration", args, cancellation));
        if (value < 0 || value > std::numeric_limits<std::int32_t>::max())
            throw std::runtime_error("Notification duration must be 0..2147483647 milliseconds");
        const auto duration = std::max(std::uint32_t{1}, static_cast<std::uint32_t>(value));
        return {origin, target, now, duration, static_cast<float>(static_cast<double>(target - origin) / duration),
                true};
    }
    void refresh(const SessionState &model, const std::weak_ptr<State> &weak) {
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
                const int target =
                    width - 30 -
                    static_cast<int>(index + (kind == NotificationKind::Mission ? model.messages.size() : 0)) * 30;
                if (!existing) {
                    // Preflight every new row before publishing any registration.
                    (void)tooltip(model, entry);
                    tip = content->catalogs()
                              .lookup(locale, kind == NotificationKind::Message
                                                  ? "org.hackerelite.base:hud.notification.message.tooltip"
                                                  : "org.hackerelite.base:hud.notification.mission.tooltip")
                              .message.text;
                    buttons->validateTooltip(tip);
                    row.motion = movement(entry, 222, target, "arrival");
                    if (auto cue = arrival(entry))
                        nextSounds.emplace_back(std::move(*cue));
                } else {
                    row.motion = old->motion;
                    if (kind == NotificationKind::Mission && !row.motion.active && existing->bounds.x != target)
                        row.motion = movement(entry, existing->bounds.x, target, "reflow");
                }
                next.push_back({std::move(row), std::move(tip), !existing || old->entry != entry});
            }
        }
        if (stopped())
            throw std::runtime_error("Notification preparation cancelled");
        // Keep old slots/geometry on compaction; callbacks capture the refreshed ID.
        if (sounds.size() + nextSounds.size() > maxPendingArrivalSounds)
            throw std::runtime_error("Notification sound queue is full");
        sounds.reserve(sounds.size() + nextSounds.size());
        std::vector<Row> accepted;
        accepted.reserve(next.size());
        ButtonManager::Replacement transaction(*buttons, {});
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
            row.button->on(PointerAction::Up, [weak, entry, button](Button &) {
                if (auto state = weak.lock())
                    if (auto control = button.lock())
                        state->activate(entry, control);
            });
            row.button->on(PointerAction::Move, [weak, entry, button](Button &) {
                if (auto state = weak.lock())
                    if (auto control = button.lock())
                        state->hover(entry, control);
            });
        }
        for (const auto &old : rows)
            if (std::none_of(next.begin(), next.end(), [&](const Prepared &p) { return old.button == p.row.button; }))
                buttons->remove(old.button);
        for (auto &p : next)
            accepted.push_back(std::move(p.row));
        rows = std::move(accepted);
        for (auto &cue : nextSounds)
            sounds.push_back(std::move(cue));
        transaction.commit(ButtonManager::Replacement::Interaction::Retain);
        if (selected && !matches(model, *selected))
            selected.reset();
    }
};
HudNotifications::HudNotifications(const ContentSet &content, std::string locale, ButtonManager &buttons,
                                   MessageBox &messages, GameSession &session, const SessionState &initial,
                                   const Resources &resources, int width, int height, std::uint32_t now,
                                   ScriptCancellation cancellation) {
    if (width < 24 || height < 41)
        throw std::invalid_argument("Notification screen is too small");
    const auto selected = content.behavior(behavior);
    const auto duration = selected.declaration.exports.find("duration"),
               activate = selected.declaration.exports.find("activate"),
               arrive = selected.declaration.exports.find("arrive");
    if (!selected.requirements.contains("desktop-notifications-v1") ||
        !selected.requirements.contains("desktop-notifications-sounds-v1") || selected.declaration.stateSchema ||
        selected.declaration.exports.size() != 3 || duration == selected.declaration.exports.end() ||
        duration->second.arguments != std::vector{ScriptKind::String, ScriptKind::String} ||
        duration->second.result != ScriptKind::Integer || activate == selected.declaration.exports.end() ||
        activate->second.arguments !=
            std::vector{ScriptKind::String, ScriptKind::Integer, ScriptKind::Integer, ScriptKind::Boolean} ||
        activate->second.result != ScriptKind::Nil || arrive == selected.declaration.exports.end() ||
        arrive->second.arguments != std::vector{ScriptKind::String, ScriptKind::Integer, ScriptKind::Integer} ||
        arrive->second.result != ScriptKind::Nil)
        throw std::runtime_error(
            "Notifications require desktop-notifications-v1, sound support and transient duration/activate/arrive exports");
    _state = std::make_shared<State>(content, std::move(locale), buttons, messages, session, initial, width, height,
                                     now, std::move(cancellation));
    const std::weak_ptr<State> weak = _state;
    const auto owner = [weak] {
        auto state = weak.lock();
        if (!state || state->stopped() || !state->invoking)
            throw std::runtime_error("Notification hosts require an active activate call");
        return state;
    };
    _state->instance = content.activate(
        behavior,
        {{"play_sound",
          {ScriptKind::String, ScriptKind::Number},
          ScriptKind::Nil,
          [weak](std::span<const ScriptValue> args) -> ScriptValue {
              auto state = weak.lock();
              if (!state || state->stopped() || !state->arriving)
                  throw std::runtime_error("Notification sound requires an active arrive call");
              const auto gain = std::get<double>(args[1]);
              if (state->stagedSound || !std::isfinite(gain) || gain < 0 || gain > 1)
                  throw std::runtime_error("Notification arrival accepts one cue with finite gain within 0..1");
              state->stagedSound = PlaySound{Detail::audioResourceKey(std::get<std::string>(args[0])), float(gain)};
              return {};
          }},
         {"open",
          {},
          ScriptKind::Nil,
          [owner](std::span<const ScriptValue>) -> ScriptValue {
              owner()->stage(false);
              return {};
          }},
         {"close",
          {},
          ScriptKind::Nil,
          [owner](std::span<const ScriptValue>) -> ScriptValue {
              owner()->stage(true);
              return {};
          }},
         {"show_message",
          {ScriptKind::String, ScriptKind::String},
          ScriptKind::Nil,
          [owner](std::span<const ScriptValue> args) -> ScriptValue {
              auto state = owner();
              state->stage(Notice{state->content->lookup(behavior, state->locale, std::get<std::string>(args[0])),
                                  state->content->lookup(behavior, state->locale, std::get<std::string>(args[1]))});
              return {};
          }}},
        _state->cancellation);
    for (unsigned i = 0; i < 2; ++i)
        for (unsigned j = 0; j < 3; ++j) {
            const auto path = std::string("graphics/hud/") + std::array{"email", "mission"}[i] +
                              std::array{".tif", "_h.tif", "_c.tif"}[j];
            _state->images[i][j] = decodeTiff(resources.read(path), path);
            _state->images[i][j].setAlpha(0.85f);
        }
    _state->refresh(initial, weak);
}
void HudNotifications::start() noexcept {
    if (!_state->stopped() && !_state->started) {
        _state->revision = _state->session->revision();
        _state->started = true;
    }
}
HudNotifications::~HudNotifications() { cancel(); }
void HudNotifications::cancel() {
    _state->cancelled = true;
    _state->request.reset();
    _state->sounds.clear();
    _state->instance->cancel();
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
void HudNotifications::update(std::uint32_t now, bool animations) {
    auto &state = *_state;
    if (state.stopped() || !state.live())
        return;
    state.updated = true;
    state.now = now;
    for (auto &row : state.rows)
        if (row.motion.active) {
            auto &m = row.motion;
            const auto elapsed = now - m.start;
            if (animations && elapsed >= 0x80000000U)
                continue;
            const bool done = !animations || elapsed >= m.duration;
            if (state.buttons->contains(row.button))
                row.button->bounds.x =
                    done ? m.target : m.origin + static_cast<int>(static_cast<double>(elapsed) * m.rate);
            m.active = !done;
        }
    if (state.failed)
        return;
    if (const auto *model = state.live(); model && model->speed) {
        try {
            state.refresh(*model, _state);
        } catch (const std::exception &why) {
            state.failure(why);
        }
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
    return !_state->stopped() && _state->live() &&
           std::any_of(_state->rows.begin(), _state->rows.end(), [](const auto &row) { return row.motion.active; });
}
std::optional<NotificationRequest> HudNotifications::takeRequest() {
    auto request = std::exchange(_state->request, {});
    return request && current(request->entry) ? request : std::nullopt;
}
std::optional<std::string> HudNotifications::takeError() { return std::exchange(_state->error, {}); }
std::vector<SoundCommand> HudNotifications::takeSoundCommands() {
    auto &s = *_state;
    if (s.stopped() || s.failed || (s.started && !s.live())) {
        s.sounds.clear();
        return {};
    }
    return s.live() ? std::exchange(s.sounds, {}) : std::vector<SoundCommand>{};
}
HudNotificationsView::HudNotificationsView(SDL_Renderer &renderer, const HudNotifications &notifications)
    : _renderer(&renderer) {
    for (unsigned i = 0; i < 2; ++i)
        for (unsigned j = 0; j < 3; ++j)
            _images[i][j] = std::make_unique<ImageTexture>(renderer, notifications._state->images[i][j]);
}
void HudNotificationsView::draw(const HudNotifications &notifications) {
    const auto &state = *notifications._state;
    if (state.stopped() || (state.started && !state.live()))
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
