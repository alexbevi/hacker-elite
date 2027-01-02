// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/password_breaker_window.h"
#include "app/task_panel.h"
#include "app/view_arguments.h"
#include "game/game_session.h"
#include "app/view_audio.h"
#include "ui/restore_clip.h"
#include "i18n/text_buffer.h"
#include <algorithm>

namespace HackerElite {
namespace {
void check(bool result) {
    if (!result) throw std::runtime_error(SDL_GetError());
}
struct Commit final : PasswordPresentationCommit {
    std::function<void()> operation;
    explicit Commit(std::function<void()> value) : operation(std::move(value)) {}
    void publish() noexcept override { operation(); }
};
enum Role : std::size_t { Body, Heading, Dismiss, ControlCount };
constexpr std::array<std::string_view, ControlCount> roles{"body", "title", "close"};

std::size_t roleIndex(const ScriptValue &value) {
    const auto found = std::ranges::find(roles, ViewArguments::string(value));
    if (found == roles.end()) throw std::runtime_error("Unknown password panel role");
    return std::size_t(found - roles.begin());
}

struct TextPlacement {
    int x, baseline, width;
};

struct PanelLayout {
    bool targeted;
    int count, slots;
    std::array<SDL_Rect, ControlCount> bounds{};
    std::optional<TextPlacement> label;
    std::vector<TextPlacement> glyphs;
};

enum class PanelUpdate : std::size_t { Attach, Target, Work, ReloadWaiting, ReloadVisible };
enum class PanelDisplay { Waiting, Retain, Reflow, Dictionary, Guess };
constexpr std::array<std::string_view, 5> updateKinds{"attach", "target", "work", "reload-waiting", "reload-visible"};
constexpr std::array<std::string_view, 5> displayKinds{"waiting", "retain", "reflow", "dictionary", "guess"};

std::array<PanelDisplay, updateKinds.size() * 2> selectDisplays(const ContentSet &content, bool dictionary) {
    auto policy = content.activateView("hacker-elite:password-panel-display");
    std::array<PanelDisplay, updateKinds.size() * 2> modes{};
    for (std::size_t i = 0; i < modes.size(); ++i) {
        const bool targeted = i % 2 != 0;
        const auto update = static_cast<PanelUpdate>(i / 2);
        const std::array<ScriptValue, 3> facts{std::string(updateKinds[i / 2]), dictionary, targeted};
        const auto choice = std::get<std::string>(policy->invoke("select", facts));
        const auto found = std::ranges::find(displayKinds, choice);
        if (found == displayKinds.end()) throw std::runtime_error("Unknown password panel display");
        const auto display = static_cast<PanelDisplay>(found - displayKinds.begin());
        if ((display == PanelDisplay::Dictionary && (!targeted || !dictionary)) ||
            (display == PanelDisplay::Guess && (!targeted || dictionary)) ||
            (display == PanelDisplay::Retain && update != PanelUpdate::Target && update != PanelUpdate::Work) ||
            (display == PanelDisplay::Reflow && update != PanelUpdate::ReloadVisible))
            throw std::runtime_error("Unavailable password panel display");
        modes[i] = display;
    }
    return modes;
}

enum Release : std::size_t { FocusRelease = 1, CloseRelease = 2 };
using ReleaseCommands = std::array<std::optional<TaskWindowAction>, 4>;

ReleaseCommands selectReleaseCommands(const ContentSet &content) {
    auto policy = content.activateView("hacker-elite:password-panel-input");
    ReleaseCommands commands{};
    for (std::size_t mask = 1; mask < commands.size(); ++mask) {
        const std::array<ScriptValue, 2> facts{bool(mask & FocusRelease), bool(mask & CloseRelease)};
        const auto command = std::get<std::string>(policy->invoke("select", facts));
        if (command == "focus") commands[mask] = TaskWindowAction::Select;
        else if (command == "close") commands[mask] = TaskWindowAction::Close;
        else if (!command.empty()) throw std::runtime_error("Unknown password panel input command");
    }
    return commands;
}

} // namespace
struct PasswordBreakerWindow::State final : PasswordTaskPresentation, std::enable_shared_from_this<State> {
    SDL_Renderer &renderer;
    const CatalogLoginData &shared;
    const IcuData &data;
    const ContentSet &base;
    std::shared_ptr<const ContentSet> accepted;
    std::string locale, target, viewState;
    const FontSet &fonts;
    ButtonManager &buttons;
    MessageBox &messages;
    GameSession &session;
    TaskHandle handle;
    std::vector<SoundCommand> &sounds;
    TaskWindowActionHandler routeAction;
    const std::uint64_t revision;
    bool dictionary;
    bool reference, displayingWaiting = true, cancelled = false;
    std::shared_ptr<TaskControlInput> input;
    ReleaseCommands releaseCommands;
    std::unique_ptr<ViewCanvas> canvas;
    std::array<std::shared_ptr<Button>, ControlCount> controls;
    RemoteText title;
    std::vector<RemoteText> cells;
    std::shared_ptr<const ImageTexture> panel;
    ButtonBackgrounds backgrounds;
    CatalogSelection titleText, waiting;
    std::string progressKey;
    Rgb top{}, bottom{}, outline{};
    std::optional<PlaySound> cue;
    std::shared_ptr<const PanelLayout> layout;
    std::array<PanelDisplay, updateKinds.size() * 2> displays{};
    State(SDL_Renderer &r, const CatalogLoginData &login, ButtonManager &b, MessageBox &m, GameSession &game,
          TaskHandle task, std::vector<SoundCommand> &audio, std::string view, TaskWindowActionHandler route,
          std::shared_ptr<const ContentSet> selection)
        : renderer(r), shared(login), data(login.data), base(*login.content), accepted(std::move(selection)),
          locale(login.locale), target(std::move(view)), fonts(login.assets->fonts), buttons(b), messages(m),
          session(game), handle(task), sounds(audio), routeAction(std::move(route)), revision(game.revision()),
          dictionary(game.passwordBreaker(task) && game.passwordBreaker(task)->dictionaryPercent.has_value()),
          reference(!login.localized && locale == "en"), backgrounds(r, login.assets->theme) {}
    ~State() { retire(); }
    const ContentSet &content() const { return accepted ? *accepted : base; }
    void compose();
    bool active() const noexcept override {
        return !cancelled && session.revision() == revision && session.tasks() && session.tasks()->active() &&
               session.passwordBreaker(handle) &&
               std::ranges::all_of(controls, [&](const auto &b) { return b && buttons.contains(b); });
    }
    void retire() noexcept {
        if (cancelled) return;
        cancelled = true;
        if (canvas) canvas->cancelControls();
    }
    RemoteText prepareCell(std::string text, TextPlacement placement, FontRole role, bool legacy) {
        const auto [x, baseline, width] = placement;
        RemoteText line{std::move(text), RemoteTextStyle::Text, role, {x, baseline - 18, width, 30}, legacy, {}, {}};
        line.ink = Rgb{255, 255, 255};
        line.linePlacement = RemoteText::LinePlacement{{x, baseline}, std::nullopt};
        if (legacy) {
            fonts.get(role).layoutLegacy(line.text);
        } else {
            line.shaped = prepareTextLine(data, line.text, locale, "password-breaker", fonts, line.bounds, role);
            if (line.shaped->lines.size() != 1) throw std::runtime_error("Password character must fit one cell");
            line.shaped->alignment = TextAlignment::PenOrigin;
        }
        canvas->drawText(line, {}, nullptr, 0);
        return line;
    }
    bool nativeText(const CatalogSelection &text) const {
        return reference && referenceText(text);
    }
    std::shared_ptr<const PanelLayout> prepareLayout(bool targeted, int count, int slots) {
        if (layout && layout->targeted == targeted && layout->count == count && layout->slots == slots) return layout;
        PanelLayout next{.targeted = targeted, .count = count, .slots = slots, .label = {}, .glyphs = {}};
        const std::array<ScriptValue, 5> inputs{viewState, dictionary, targeted, std::int64_t(count), std::int64_t(slots)};

        using namespace ViewArguments;
        using enum ScriptKind;
        std::optional<std::array<ScriptValue, 8>> legacy;
        const auto placement = [](std::span<const ScriptValue> args) {
            const int x = number(args[0], 0, 1023);
            return TextPlacement{x, number(args[1], 18, 767), number(args[2], 1, 1024 - x)};
        };
        std::vector<ScriptHostFunction> textCells{
            {"label_cell", {Integer, Integer, Integer}, Nil, [&](auto args) -> ScriptValue {
                if (next.label) throw std::runtime_error("Duplicate password panel label placement");
                next.label = placement(args);
                return {};
            }},
            {"glyph_cell", {Integer, Integer, Integer}, Nil, [&](auto args) -> ScriptValue {
                if (next.glyphs.size() == std::size_t(slots))
                    throw std::runtime_error("Too many password panel glyph placements");
                next.glyphs.push_back(placement(args));
                return {};
            }},
        };
        auto hosts = textCells;
        hosts.insert(hosts.end(), {
            {"measure", {String, Integer, Integer, Integer, Integer}, Integer, [&](auto a) -> ScriptValue {
                const auto &role = string(a[0]);
                if (role != "title" && role != "waiting")
                    throw std::runtime_error("Unknown password panel text for measurement");
                const auto &selected = role == "title" ? titleText : waiting;
                if (nativeText(selected)) return std::int64_t(0);
                const auto box = prepareTextLine(data, selected.message.text, selected.message.locale, target, fonts,
                    region(a.subspan(1)), role == "title" ? FontRole::Small : FontRole::Medium);
                if (box.lines.size() != 1) throw std::runtime_error("Password panel text must fit one line");
                return std::int64_t(box.lines.front().right - box.lines.front().left);
            }},
            {"control", {String, Integer, Integer, Integer, Integer}, Nil, [&](auto a) -> ScriptValue {
                auto &bounds = next.bounds[roleIndex(a[0])];
                if (bounds.w) throw std::runtime_error("Duplicate password panel bounds");
                bounds = region(a.subspan(1));
                return {};
            }},
            {"rows", {Integer, Integer, Integer, Integer, Integer, Integer, Integer}, Nil, [&](auto a) -> ScriptValue {
                if (legacy) throw std::runtime_error("Duplicate password panel rows");
                legacy = std::array{ScriptValue{std::int64_t(slots)}, a[0], a[1], a[2],
                                    ScriptValue{std::int64_t(number(a[3], 1, 63))},
                                    ScriptValue{std::int64_t(number(a[4], 1, 1024))},
                                    ScriptValue{std::int64_t(number(a[5], 1, 768))}, a[6]};
                return {};
            }},
        });
        const auto result = content().invokeView(target, "handle", inputs, std::move(hosts));
        if (legacy) {
            if (next.label || !next.glyphs.empty())
                throw std::runtime_error("Password panel cannot mix rows and explicit cells");
            auto rowLayout = content().activateView("hacker-elite:password-panel-legacy-rows", std::move(textCells));
            if (rowLayout->invoke("handle", *legacy) != ScriptValue{"cells"})
                throw std::runtime_error("Invalid password panel row layout");
        }
        if (result != "window" || !next.label || next.glyphs.size() != std::size_t(slots) ||
            !std::ranges::all_of(next.bounds, [](const auto &bounds) { return bounds.w > 0; }))
            throw std::runtime_error("Incomplete password panel layout");
        return std::make_shared<const PanelLayout>(std::move(next));
    }
    PanelDisplay displayFor(const PasswordTaskChange &change, const State *previous) const {
        PanelUpdate update = PanelUpdate::Attach;
        if (previous) update = previous->displayingWaiting ? PanelUpdate::ReloadWaiting : PanelUpdate::ReloadVisible;
        else if (change.phase == PasswordPresentationPhase::Work) update = PanelUpdate::Work;
        else if (change.phase == PasswordPresentationPhase::Target) update = PanelUpdate::Target;
        return displays[std::size_t(update) * 2 + std::size_t(change.snapshot.targeted)];
    }

    std::unique_ptr<PasswordPresentationCommit> prepare(const PasswordTaskChange &change) override {
        return preparePanel(change);
    }
    std::unique_ptr<PasswordPresentationCommit> preparePanel(const PasswordTaskChange &change, const State *previous = nullptr) {
        if (!active()) throw std::runtime_error("Password window is no longer current");
        const RestoreClip clip(&renderer);
        check(SDL_SetRenderClipRect(&renderer, nullptr));
        struct Prepared {
            std::shared_ptr<const PanelLayout> layout;
            bool waiting = false;
            RemoteText heading;
            std::vector<RemoteText> cells;
            std::string caption, headingCaption;
            std::shared_ptr<const ImageTexture> panel;
            std::vector<SoundCommand> sounds;
        };
        auto next = std::make_shared<Prepared>();
        const auto &snapshot = change.snapshot;
        const TextBuffer secret(data, snapshot.secret);
        const int count = static_cast<int>(secret.graphemes());
        const auto display = displayFor(change, previous);
        const int slots = display == PanelDisplay::Reflow ? std::max(count, static_cast<int>(previous->cells.size())) : count;
        next->layout = prepareLayout(snapshot.targeted, count, std::max(1, slots));
        const auto &body = next->layout->bounds[Body];
        const auto &titleBounds = next->layout->bounds[Heading];
        const auto &label = *next->layout->label;
        const auto &glyphs = next->layout->glyphs;
        next->heading = prepareRemoteText(data, fonts, titleText, RemoteTextStyle::Button, titleBounds, reference);
        next->headingCaption = next->heading.text;
        canvas->drawText(next->heading, {}, nullptr, 0);
        backgrounds.button(titleBounds, ButtonState::Normal);
        check(SDL_SetRenderClipRect(&renderer, nullptr));
        if (!panel || controls[Body]->bounds.w != body.w || controls[Body]->bounds.h != body.h)
            next->panel = canvas->panelBackground({body.w, body.h}, top, bottom);
        if (display == PanelDisplay::Dictionary) {
            const auto progress = content().viewText(
                target, locale, progressKey,
                {{"percent", static_cast<std::int64_t>(*snapshot.dictionaryPercent)}});
            next->caption = progress.message.text;
            next->cells.push_back(prepareCell(next->caption, label, FontRole::Medium, nativeText(progress)));
        } else if (display == PanelDisplay::Retain) {
            next->waiting = displayingWaiting;
            next->cells = cells;
            next->caption = controls[Body]->caption;
        } else if (display == PanelDisplay::Reflow) {
            for (std::size_t i = 0; i < previous->cells.size(); ++i) {
                const auto &shown = previous->cells[i];
                next->cells.push_back(prepareCell(shown.text, glyphs[i], shown.role, shown.legacy));
            }
            next->caption = previous->controls[Body]->caption;
        } else if (display == PanelDisplay::Waiting) {
            next->waiting = true;
            const bool legacy = nativeText(waiting);
            next->cells.push_back(prepareCell(waiting.message.text, label, FontRole::Medium, legacy));
            next->caption = waiting.message.text;
        } else {
            const auto &offsets = secret.byteOffsets();
            for (int i = 0; i < count; ++i) {
                const auto first = offsets[i], last = offsets[i + 1];
                std::string text;
                const auto bytes = std::string_view(snapshot.progress.guess).substr(first, last - first);
                const auto actual = std::string_view(snapshot.secret).substr(first, last - first);
                if (bytes == actual) text = actual;
                else {
                    const auto unlocked = std::clamp<std::size_t>(snapshot.progress.locked, first, last) - first;
                    const auto remaining = bytes.substr(unlocked);
                    const auto ascii =
                        std::ranges::find_if(remaining, [](unsigned char c) { return c > 0 && c < 128; });
                    text = ascii == remaining.end() ? "x" : std::string(1, *ascii);
                }
                const bool legacy = reference && std::ranges::all_of(text, [](unsigned char c) { return c < 128; });
                next->cells.push_back(prepareCell(text, glyphs[i], FontRole::Small, legacy));
                next->caption += text;
            }
        }
        if (sounds.size() + change.lockedEvents > maxPendingSoundCommands)
            throw std::runtime_error("Password sound queue is full");
        next->sounds.reserve(change.lockedEvents);
        for (unsigned i = 0; i < change.lockedEvents; ++i)
            next->sounds.emplace_back(*cue);
        sounds.reserve(sounds.size() + next->sounds.size());
        return std::make_unique<Commit>([self = shared_from_this(), next = std::move(next)]() mutable {
            self->layout = std::move(next->layout);
            self->displayingWaiting = next->waiting;
            for (std::size_t i = 0; i < self->controls.size(); ++i)
                self->controls[i]->bounds = self->layout->bounds[i];
            self->controls[Body]->caption.swap(next->caption);
            self->controls[Heading]->caption.swap(next->headingCaption);
            self->title = std::move(next->heading);
            self->cells = std::move(next->cells);
            if (next->panel) self->panel = std::move(next->panel);
            self->sounds.insert(self->sounds.end(), std::make_move_iterator(next->sounds.begin()),
                                std::make_move_iterator(next->sounds.end()));
        });
    }
};
void PasswordBreakerWindow::State::compose() {
    auto &s = *this;
    const auto &content = s.content();
    s.displays = selectDisplays(content, s.dictionary);
    s.releaseCommands = selectReleaseCommands(content);
    s.viewState = content.invokeView(s.target, "open", {}, {});
    if (s.viewState.empty() || s.viewState.size() > 256) throw std::runtime_error("Invalid password panel state");

    input = std::make_shared<TaskControlInput>(buttons, [weak = weak_from_this()]() -> std::optional<std::uint32_t> {
        if (auto owner = weak.lock(); owner && owner->active()) return static_cast<std::uint32_t>(SDL_GetTicks());
        return {};
    });
    canvas = std::make_unique<ViewCanvas>(renderer, ViewSource(shared, content), buttons, messages, target, 0,
        [bind = input->binding()](const auto &control, std::string action) {
            if (action != "focus" && action != "close")
                throw std::runtime_error("Unknown password panel action");
            bind(control, std::move(action));
        });
    auto hosts = canvas->bindings();
    std::erase_if(hosts, [](const auto &host) {
        return host.name != "region" && host.name != "image" && host.name != "blend_image";
    });
    using namespace ViewArguments;
    using enum ScriptKind;
    bool colors = false;
    std::optional<std::array<ScriptValue, 4>> closeImages;
    const auto assign = [&](const ScriptValue &role, const std::shared_ptr<Button> &control) {
        auto &slot = controls[roleIndex(role)];
        if (slot || std::ranges::find(controls, control) != controls.end())
            throw std::runtime_error("Duplicate password panel role");
        slot = control;
    };
    hosts.insert(hosts.end(), {
        {"panel_role", {String}, Nil, [&](auto a) -> ScriptValue {
            if (canvas->registrations().empty()) throw std::runtime_error("Password panel role requires a control");
            assign(a[0], canvas->registrations().back());
            return {};
        }},
        {"control", {String, String, String, String}, Nil, [&](auto a) -> ScriptValue {
            const std::array<ScriptValue, 7> region{a[1], std::int64_t(0), std::int64_t(0), std::int64_t(0),
                                                   std::int64_t(0), a[2], a[3]};
            assign(a[0], canvas->addRegion(region));
            return {};
        }},
        {"labels", {String, String, String}, Nil, [&](auto a) -> ScriptValue {
            if (!s.progressKey.empty() || string(a[2]).empty()) throw std::runtime_error("Invalid password panel labels");
            s.titleText = content.viewText(s.target, s.locale, string(a[0]));
            s.waiting = content.viewText(s.target, s.locale, string(a[1]));
            s.progressKey = string(a[2]);
            return {};
        }},
        {"colors", {Integer, Integer, Integer}, Nil, [&](auto a) -> ScriptValue {
            if (colors) throw std::runtime_error("Duplicate password panel colors");
            s.top = packedColor(a[0]);
            s.bottom = packedColor(a[1]);
            s.outline = packedColor(a[2]);
            colors = true;
            return {};
        }},
        {"close_images", {String, String, String, Integer}, Nil, [&](auto a) -> ScriptValue {
            if (closeImages) throw std::runtime_error("Duplicate password panel close artwork");
            closeImages = std::array{a[0], a[1], a[2], a[3]};
            return {};
        }},
        ViewAudio::cue("lock_cue", s.cue),
    });
    const std::array<ScriptValue, 3> args{viewState, std::to_string(handle.instance), dictionary};
    const auto composed = content.invokeView(target, "compose", args, std::move(hosts));
    if (composed != "window" || !active() || canvas->registrations().size() != controls.size() ||
        progressKey.empty() || !colors || !cue)
        throw std::runtime_error("Incomplete password panel view");
    if (closeImages)
        canvas->bindControlImages(controls[Dismiss], std::span(*closeImages).first<3>(),
                                  number((*closeImages)[3], -1, 100), ImageDrawMode::Blend);
    if (!canvas->hasControlImages(controls[Dismiss]))
        throw std::runtime_error("Incomplete password panel close artwork");
}

PasswordBreakerWindow::PasswordBreakerWindow(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons,
                                             MessageBox &messages, GameSession &session, TaskHandle task,
                                             std::vector<SoundCommand> &audio, std::string target,
                                             TaskWindowActionHandler routeAction, std::shared_ptr<const ContentSet> accepted)
    : _state(std::make_shared<State>(renderer, shared, buttons, messages, session, task, audio,
                                    std::move(target), std::move(routeAction), std::move(accepted))) {
    auto &s = *_state;
    if (!session.passwordBreaker(task) || !s.routeAction)
        throw std::runtime_error("Password view requires a current task and action handler");
    ButtonManager::Replacement replacement(buttons, std::span<const std::shared_ptr<Button>>{});
    s.compose();
    auto publication = s.prepare(
        {*session.passwordBreaker(task), PasswordBreakerStatus::Active, 0, PasswordPresentationPhase::Attach});
    SoundCommand cache = CacheSound{s.cue->resource};
    if (audio.size() == maxPendingSoundCommands) throw std::runtime_error("Password sound queue is full");
    audio.reserve(audio.size() + 1);
    session.attachPasswordBreaker(task, _state);
    publication->publish();
    replacement.commit(ButtonManager::Replacement::Interaction::Retain);
    audio.push_back(std::move(cache));
}
PasswordBreakerWindow::~PasswordBreakerWindow() { _state->retire(); }
TaskHandle PasswordBreakerWindow::task() const { return _state->handle; }
bool PasswordBreakerWindow::active() const { return _state->active(); }
std::string_view PasswordBreakerWindow::layoutView() const { return _state->target; }
TaskWindow::LayoutControls PasswordBreakerWindow::layoutControls() const {
    return {_state->controls};
}
void PasswordBreakerWindow::reloadLayout(std::shared_ptr<const ContentSet> content, std::uint32_t) {
    auto &s = *_state;
    if (!active() || s.input->pending())
        throw std::runtime_error("Password panel reload is busy or inactive");

    using Replacement = ButtonManager::Replacement;
    Replacement replacement(s.buttons, s.controls);
    auto next = std::make_shared<State>(s.renderer, s.shared, s.buttons, s.messages, s.session, s.handle,
                                        s.sounds, s.target, s.routeAction, std::move(content));
    next->compose();
    auto publication = next->preparePanel(
        {*s.session.passwordBreaker(s.handle), PasswordBreakerStatus::Active, 0, PasswordPresentationPhase::Attach}, &s);
    std::optional<SoundCommand> cache;
    if (next->cue->resource != s.cue->resource) {
        if (s.sounds.size() == maxPendingSoundCommands) throw std::runtime_error("Password sound queue is full");
        cache = CacheSound{next->cue->resource};
        s.sounds.reserve(s.sounds.size() + 1);
    }

    s.session.attachPasswordBreaker(s.handle, next);
    publication->publish();
    if (cache) s.sounds.push_back(std::move(*cache));
    s.retire();
    _state = std::move(next);
    replacement.commit(Replacement::Interaction::Retain, Replacement::Placement::PreviousLayer);
}
void PasswordBreakerWindow::serviceUpdate(std::uint32_t, bool blocked) {
    auto &s = *_state;
    if (!active()) {
        s.retire();
        return;
    }
    const auto releases = s.input->take(blocked);
    if (releases.none()) return;
    std::size_t mask = 0;
    for (std::size_t i = 0; i < s.input->size(); ++i)
        if (const auto *action = s.input->action(releases, i))
            mask |= *action == "close" ? CloseRelease : FocusRelease;
    const auto command = s.releaseCommands[mask];
    if (command && s.routeAction(s.content(), *command) && *command == TaskWindowAction::Close)
        s.retire();
}
void PasswordBreakerWindow::raise() {
    for (const auto &b : _state->controls)
        if (_state->buttons.contains(b)) _state->buttons.bringToFront(b->id());
}
void PasswordBreakerWindow::draw() {
    auto &s = *_state;
    if (!active()) return;
    const RestoreClip clip(&s.renderer);
    check(SDL_SetRenderClipRect(&s.renderer, nullptr));
    const auto &b = s.controls[Body]->bounds;
    const std::array<ViewCanvas::PanelElement, 2> panel{s.panel, ViewCanvas::PanelBorder{{0, 0, b.w, b.h}, s.outline}};
    s.canvas->drawPanel(panel, {b.x, b.y}, b);
    s.backgrounds.button(s.controls[Heading]->bounds, ButtonState::Normal);
    s.canvas->drawText(s.title, {});
    for (const auto &cell : s.cells) s.canvas->drawText(cell, {}, nullptr, 204);
    s.canvas->drawClippedControl(s.controls[Dismiss], s.controls[Dismiss]->bounds);
}
} // namespace HackerElite
