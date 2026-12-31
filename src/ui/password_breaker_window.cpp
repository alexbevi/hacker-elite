// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/password_breaker_window.h"
#include "app/view_arguments.h"
#include "app/view_audio.h"
#include "ui/restore_clip.h"
#include "ui/view_image.h"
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

struct RowLayout {
    int x, baseline, labelWidth, columns, stepX, stepY, cellWidth;
};

struct PanelLayout {
    bool targeted;
    int count;
    std::array<SDL_Rect, ControlCount> bounds{};
    RowLayout row{};
};

ThemeColor channels(Rgb color) {
    return {color.r / 255.f, color.g / 255.f, color.b / 255.f};
}

struct Cell {
    std::string text;
    int x, baseline;
    bool legacy;
    FontRole role;
    std::optional<TextBox> shaped;
};
} // namespace
struct PasswordBreakerWindow::State final : PasswordTaskPresentation, std::enable_shared_from_this<State> {
    SDL_Renderer &renderer;
    const IcuData &data;
    const ContentSet &base;
    std::shared_ptr<const ContentSet> accepted;
    std::string locale, target, viewState;
    const FontSet &fonts;
    const Theme &theme;
    const Resources &resources;
    ButtonManager &buttons;
    GameSession &session;
    TaskHandle handle;
    std::vector<SoundCommand> &sounds;
    TaskWindowActionHandler routeAction;
    const std::uint64_t revision;
    bool dictionary;
    bool localized, reference, displayingWaiting = true;
    bool cancelled = false, closeRequested = false, selectRequested = false;
    std::array<std::shared_ptr<Button>, ControlCount> controls;
    std::array<std::unique_ptr<ImageTexture>, 3> close;
    RemoteText title;
    std::vector<Cell> cells;
    std::unique_ptr<ImageTexture> panel;
    TextRenderer small, medium;
    RemoteTextPainter painter;
    ButtonBackgrounds backgrounds;
    CatalogSelection titleText, waiting;
    std::string progressKey;
    ThemeColor top, bottom;
    Rgb outline{};
    std::optional<PlaySound> cue;
    std::optional<PanelLayout> layout;
    State(SDL_Renderer &r, const IcuData &d, const ContentSet &c, std::string language, const FontSet &f,
          const Theme &t, const Resources &assets, ButtonManager &b, GameSession &game, TaskHandle task,
          std::vector<SoundCommand> &audio, bool local, std::string view, TaskWindowActionHandler route,
          std::shared_ptr<const ContentSet> selection)
        : renderer(r), data(d), base(c), accepted(std::move(selection)), locale(std::move(language)), target(std::move(view)),
          fonts(f), theme(t), resources(assets), buttons(b), session(game), handle(task), sounds(audio),
          routeAction(std::move(route)), revision(game.revision()),
          dictionary(game.passwordBreaker(task) && game.passwordBreaker(task)->dictionaryPercent.has_value()),
          localized(local), reference(!local && locale == "en"),
          small(r, f.cascade(FontRole::Small)), medium(r, f.cascade(FontRole::Medium)), painter(r, f, t),
          backgrounds(r, t) {}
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
        for (const auto &b : controls)
            buttons.remove(b);
    }
    Cell cell(std::string text, int x, int baseline, FontRole role, bool legacy, int width = 25) {
        Cell result{std::move(text), x, baseline, legacy, role, {}};
        auto &rendererText = role == FontRole::Small ? small : medium;
        if (legacy) {
            fonts.get(role).layoutLegacy(result.text);
            rendererText.drawLegacy(result.text, x, baseline, {255, 255, 255}, 0);
        } else {
            result.shaped = prepareTextLine(data, result.text, locale, "password-breaker", fonts,
                                            {x, baseline - 18, width, 30}, role);
            if (result.shaped->lines.size() != 1) throw std::runtime_error("Password character must fit one cell");
            rendererText.drawShaped(result.shaped->lines.front().shaped.runs, x, baseline, {255, 255, 255}, 0);
        }
        return result;
    }
    bool nativeText(const CatalogSelection &text) const {
        return reference && text.provider == "hacker-elite" && text.message.locale == "en" &&
               std::ranges::all_of(text.message.text, [](unsigned char c) { return c < 128; });
    }
    PanelLayout prepareLayout(bool targeted, int count) {
        if (layout && layout->targeted == targeted && layout->count == count) return *layout;
        PanelLayout next{targeted, count};
        const std::array<ScriptValue, 4> inputs{viewState, dictionary, targeted, std::int64_t(count)};

        using namespace ViewArguments;
        using enum ScriptKind;
        const auto result = content().invokeView(target, "handle", inputs, {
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
                if (next.row.columns) throw std::runtime_error("Duplicate password panel rows");
                next.row = {number(a[0], 0, 1023), number(a[1], 18, 767), number(a[2], 1, 1024),
                    number(a[3], 1, 63), number(a[4], 1, 1024), number(a[5], 1, 768), number(a[6], 1, 1024)};
                return {};
            }},
        });
        if (result != "window" || !next.row.columns ||
            !std::ranges::all_of(next.bounds, [](const auto &bounds) { return bounds.w > 0; }))
            throw std::runtime_error("Incomplete password panel layout");
        const auto &row = next.row;
        if (row.x + row.labelWidth > 1024 ||
            (targeted && !dictionary && count > 0 &&
             (row.x + (std::min(count, row.columns) - 1) * row.stepX + row.cellWidth > 1024 ||
              row.baseline + (count - 1) / row.columns * row.stepY >= 768)))
            throw std::runtime_error("Password panel row exceeds the canvas");
        return next;
    }
    std::unique_ptr<PasswordPresentationCommit> prepare(const PasswordTaskChange &change) override {
        return preparePanel(change);
    }
    std::unique_ptr<PasswordPresentationCommit> preparePanel(const PasswordTaskChange &change, const State *previous = nullptr) {
        if (!active()) throw std::runtime_error("Password window is no longer current");
        const RestoreClip clip(&renderer);
        check(SDL_SetRenderClipRect(&renderer, nullptr));
        struct Prepared {
            PanelLayout layout;
            bool waiting = false;
            RemoteText heading;
            std::vector<Cell> cells;
            std::string caption, headingCaption;
            std::unique_ptr<ImageTexture> panel;
            std::vector<SoundCommand> sounds;
        };
        auto next = std::make_shared<Prepared>();
        const auto &snapshot = change.snapshot;
        const TextBuffer secret(data, snapshot.secret);
        const int count = static_cast<int>(secret.graphemes());
        next->layout = prepareLayout(snapshot.targeted, count);
        const auto &body = next->layout.bounds[Body];
        const auto &titleBounds = next->layout.bounds[Heading];
        const auto &row = next->layout.row;
        next->heading = prepareRemoteText(data, fonts, titleText, RemoteTextStyle::Button, titleBounds, reference);
        next->headingCaption = next->heading.text;
        painter.draw(next->heading, 0);
        backgrounds.button(titleBounds, ButtonState::Normal);
        check(SDL_SetRenderClipRect(&renderer, nullptr));
        if (!panel || controls[Body]->bounds.w != body.w || controls[Body]->bounds.h != body.h)
            next->panel = std::make_unique<ImageTexture>(renderer, makeButtonBackground(body.w, body.h, top, bottom));
        if (snapshot.targeted && dictionary) {
            const auto progress = content().viewText(
                target, locale, progressKey,
                {{"percent", static_cast<std::int64_t>(*snapshot.dictionaryPercent)}});
            next->caption = progress.message.text;
            next->cells.push_back(cell(next->caption, row.x, row.baseline, FontRole::Medium, nativeText(progress), row.labelWidth));
        } else if (change.phase == PasswordPresentationPhase::Target) {
            next->waiting = displayingWaiting;
            next->cells = cells;
            next->caption = controls[Body]->caption;
        } else if (previous && !previous->displayingWaiting) {
            for (std::size_t i = 0; i < previous->cells.size(); ++i) {
                const auto &shown = previous->cells[i];
                const auto x = row.x + int(i % row.columns) * row.stepX;
                const auto baseline = row.baseline + int(i / row.columns) * row.stepY;
                if (x + row.cellWidth > 1024 || baseline >= 768)
                    throw std::runtime_error("Password panel row exceeds the canvas");
                next->cells.push_back(cell(shown.text, x, baseline, shown.role, shown.legacy, row.cellWidth));
            }
            next->caption = previous->controls[Body]->caption;
        } else if (!snapshot.targeted || previous) {
            next->waiting = true;
            const bool legacy = nativeText(waiting);
            next->cells.push_back(cell(waiting.message.text, row.x, row.baseline, FontRole::Medium, legacy, row.labelWidth));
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
                next->cells.push_back(
                    cell(text, row.x + (i % row.columns) * row.stepX, row.baseline + (i / row.columns) * row.stepY,
                         FontRole::Small, legacy, row.cellWidth));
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
            self->layout = next->layout;
            self->displayingWaiting = next->waiting;
            for (std::size_t i = 0; i < self->controls.size(); ++i)
                self->controls[i]->bounds = next->layout.bounds[i];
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
    s.viewState = content.invokeView(s.target, "open", {}, {});
    if (s.viewState.empty() || s.viewState.size() > 256) throw std::runtime_error("Invalid password panel state");

    const auto weak = weak_from_this();
    using namespace ViewArguments;
    using enum ScriptKind;
    bool colors = false;
    std::size_t imageBytes = 0;
    const std::array<ScriptValue, 3> args{s.viewState, std::to_string(handle.instance), s.dictionary};
    const auto composed = content.invokeView(s.target, "compose", args, {
        {"control", {String, String, String, String}, Nil, [&](auto a) -> ScriptValue {
            auto &control = s.controls[roleIndex(a[0])];
            const auto &id = string(a[1]);
            const auto &action = string(a[2]);
            const auto &tooltip = string(a[3]);
            if (control || id.empty() || id.size() > 256 || id.find('\0') != id.npos || buttons.get(id))
                throw std::runtime_error("Invalid or duplicate password panel control");
            if (!action.empty() && action != "focus" && action != "close")
                throw std::runtime_error("Unknown password panel action");

            control = buttons.add(id, {});
            if (!tooltip.empty()) {
                control->tooltip = content.viewText(s.target, s.locale, tooltip).message.text;
                buttons.validateTooltip(control->tooltip);
            }
            if (action.empty()) {
                for (const auto pointer : {PointerAction::Down, PointerAction::Move, PointerAction::Up})
                    control->on(pointer, {});
                return {};
            }
            control->on(PointerAction::Up, [weak, close = action == "close"](Button &) {
                if (auto state = weak.lock(); state && state->active()) {
                    if (close) state->closeRequested = true;
                    else state->selectRequested = true;
                }
            });
            control->on(PointerAction::Down, [weak](Button &b) {
                if (auto state = weak.lock(); state && state->active()) state->buttons.press(state->buttons.get(b.id()));
            });
            control->on(PointerAction::Move, [weak](Button &b) {
                if (auto state = weak.lock(); state && state->active())
                    state->buttons.hover(state->buttons.get(b.id()), static_cast<std::uint32_t>(SDL_GetTicks()));
            });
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
            s.top = channels(packedColor(a[0]));
            s.bottom = channels(packedColor(a[1]));
            s.outline = packedColor(a[2]);
            colors = true;
            return {};
        }},
        {"close_images", {String, String, String, Integer}, Nil, [&](auto a) -> ScriptValue {
            if (s.close.front()) throw std::runtime_error("Duplicate password panel close artwork");
            const auto opacity = number(a[3], -1, 100);
            for (std::size_t i = 0; i < s.close.size(); ++i)
                s.close[i] = std::make_unique<ImageTexture>(renderer, loadViewImage(resources, string(a[i]), opacity, i, imageBytes));
            return {};
        }},
        ViewAudio::cue("lock_cue", s.cue),
    });
    if (composed != "window" || !s.active() || s.progressKey.empty() || !colors || !s.close.front() || !s.cue)
        throw std::runtime_error("Incomplete password panel view");
}

PasswordBreakerWindow::PasswordBreakerWindow(SDL_Renderer &renderer, const IcuData &data, const ContentSet &content,
                                             std::string locale, const FontSet &fonts, const Theme &theme,
                                             const Resources &resources, ButtonManager &buttons, GameSession &session,
                                             TaskHandle task, std::vector<SoundCommand> &audio, bool localized, std::string target,
                                             TaskWindowActionHandler routeAction, std::shared_ptr<const ContentSet> accepted)
    : _state(std::make_shared<State>(renderer, data, content, std::move(locale), fonts, theme, resources, buttons,
                                     session, task, audio, localized, std::move(target), std::move(routeAction), std::move(accepted))) {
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
bool PasswordBreakerWindow::ownsLayoutControl(const std::shared_ptr<Button> &button) const {
    return button && active() && std::ranges::find(_state->controls, button) != _state->controls.end();
}
void PasswordBreakerWindow::reload(std::shared_ptr<const ContentSet> content, std::uint32_t) {
    auto &s = *_state;
    if (!active() || s.closeRequested || s.selectRequested)
        throw std::runtime_error("Password panel reload is busy or inactive");

    using Replacement = ButtonManager::Replacement;
    Replacement replacement(s.buttons, s.controls);
    auto next = std::make_shared<State>(s.renderer, s.data, s.base, s.locale, s.fonts, s.theme, s.resources,
                                       s.buttons, s.session, s.handle, s.sounds, s.localized, s.target, s.routeAction,
                                       std::move(content));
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
    const bool close = std::exchange(s.closeRequested, false), select = std::exchange(s.selectRequested, false);
    if (blocked) return;
    if (close) {
        if (s.routeAction(s.content(), TaskWindowAction::Close)) s.retire();
    } else if (select) {
        s.routeAction(s.content(), TaskWindowAction::Select);
    }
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
    s.panel->draw(b.x, b.y, ImageDrawMode::Opaque);
    check(SDL_SetRenderDrawColor(&s.renderer, s.outline.r, s.outline.g, s.outline.b, 255));
    const SDL_FRect border{float(b.x), float(b.y), float(b.w), float(b.h)};
    check(SDL_RenderRect(&s.renderer, &border));
    s.backgrounds.button(s.controls[Heading]->bounds, ButtonState::Normal);
    s.painter.draw(s.title);
    check(SDL_SetRenderClipRect(&s.renderer, nullptr));
    for (const auto &cell : s.cells) {
        auto &text = cell.role == FontRole::Small ? s.small : s.medium;
        if (cell.legacy) text.drawLegacy(cell.text, cell.x, cell.baseline, {255, 255, 255}, 204);
        else text.drawShaped(cell.shaped->lines.front().shaped.runs, cell.x, cell.baseline, {255, 255, 255}, 204);
    }
    const auto &c = s.controls[Dismiss]->bounds;
    s.close[static_cast<unsigned>(s.buttons.state(s.controls[Dismiss]))]->draw(c.x, c.y, ImageDrawMode::Blend);
}
} // namespace HackerElite
