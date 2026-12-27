// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/password_breaker_window.h"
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
    const ContentSet &content;
    std::string locale;
    const FontSet &fonts;
    ButtonManager &buttons;
    GameSession &session;
    TaskHandle handle;
    std::vector<SoundCommand> &sounds;
    TaskWindowActionHandler routeAction;
    const std::uint64_t revision;
    bool dictionary;
    bool reference, cancelled = false, closeRequested = false, selectRequested = false;
    std::array<std::shared_ptr<Button>, 3> controls;
    std::array<std::unique_ptr<ImageTexture>, 3> close;
    RemoteText title;
    std::vector<Cell> cells;
    std::unique_ptr<ImageTexture> panel;
    TextRenderer small, medium;
    RemoteTextPainter painter;
    ButtonBackgrounds backgrounds;
    CatalogSelection titleText, waiting;
    State(SDL_Renderer &r, const IcuData &d, const ContentSet &c, std::string language, const FontSet &f,
          const Theme &theme, ButtonManager &b, GameSession &game, TaskHandle task, std::vector<SoundCommand> &audio,
          bool localized, TaskWindowActionHandler route)
        : renderer(r), data(d), content(c), locale(std::move(language)), fonts(f), buttons(b), session(game),
          handle(task), sounds(audio), routeAction(std::move(route)), revision(game.revision()),
          dictionary(game.passwordBreaker(task) && game.passwordBreaker(task)->dictionaryPercent.has_value()),
          reference(!localized && locale == "en"),
          small(r, f.cascade(FontRole::Small)), medium(r, f.cascade(FontRole::Medium)), painter(r, f, theme),
          backgrounds(r, theme),
          titleText(c.catalogs().lookup(locale, dictionary ? "hacker-elite:dictionary-hacker.ui.title"
                                                      : "hacker-elite:password-breaker.ui.title")),
          waiting(c.catalogs().lookup(locale, "hacker-elite:password-breaker.ui.waiting")) {}
    ~State() { retire(); }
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
    std::unique_ptr<PasswordPresentationCommit> prepare(const PasswordTaskChange &change) override {
        if (!active()) throw std::runtime_error("Password window is no longer current");
        const RestoreClip clip(&renderer);
        check(SDL_SetRenderClipRect(&renderer, nullptr));
        struct Prepared {
            SDL_Rect body, title, close;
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
        constexpr int columns = (1024 - 245) / 26;
        int width = dictionary ? 255 : snapshot.targeted ? 26 * std::min(count, columns) : 130;
        // Preserve default English geometry. Wider localized headings and long
        // secrets use the same cells within the logical viewport.
        const auto nativeText = [&](const CatalogSelection &text) {
            return reference && text.provider == "hacker-elite" && text.message.locale == "en" &&
                   std::ranges::all_of(text.message.text, [](unsigned char c) { return c < 128; });
        };
        if (!nativeText(titleText)) {
            const auto heading =
                prepareTextLine(data, titleText.message.text, titleText.message.locale, "password-breaker.title", fonts,
                                {245, 360, columns * 26 - 14, 15}, FontRole::Small);
            if (heading.lines.size() != 1) throw std::runtime_error("Password tool title must fit one line");
            width = std::max(width, heading.lines.front().right - heading.lines.front().left + 18);
        }
        if (!snapshot.targeted && !nativeText(waiting)) {
            const auto line =
                prepareTextLine(data, waiting.message.text, waiting.message.locale, "password-breaker.waiting", fonts,
                                {255, 375, columns * 26 - 20, 30}, FontRole::Medium);
            if (line.lines.size() != 1) throw std::runtime_error("Password waiting text must fit one line");
            width = std::max(width, line.lines.front().right - line.lines.front().left + 20);
        }
        const int rows = std::max(1, (count + columns - 1) / columns);
        next->body = {245, 375, std::max(26, width), 30 * rows};
        next->title = {245, 360, next->body.w - 14, 15};
        next->close = {245 + next->body.w - 13, 361, 13, 13};
        next->heading = prepareRemoteText(data, fonts, titleText, RemoteTextStyle::Button, next->title, reference);
        next->headingCaption = next->heading.text;
        painter.draw(next->heading, 0);
        backgrounds.button(next->title, ButtonState::Normal);
        check(SDL_SetRenderClipRect(&renderer, nullptr));
        if (!panel || controls[0]->bounds.w != next->body.w || controls[0]->bounds.h != next->body.h) {
            next->panel = std::make_unique<ImageTexture>(
                renderer, makeButtonBackground(next->body.w, next->body.h, {8.f / 255, 20.f / 255, 0},
                                               {8.f / 255, 20.f / 255, 124.f / 255}));
        }
        if (snapshot.targeted && dictionary) {
            const auto progress = content.catalogs().format(
                locale, "hacker-elite:dictionary-hacker.ui.progress",
                {{"percent", static_cast<std::int64_t>(*snapshot.dictionaryPercent)}});
            next->caption = progress.message.text;
            next->cells.push_back(cell(next->caption, 255, 393, FontRole::Medium, nativeText(progress), width - 20));
        } else if (change.phase == PasswordPresentationPhase::Target) {
            next->cells = cells;
            next->caption = controls[0]->caption;
        } else if (!snapshot.targeted) {
            const bool legacy = nativeText(waiting);
            next->cells.push_back(cell(waiting.message.text, 255, 393, FontRole::Medium, legacy, next->body.w - 20));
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
                    cell(text, 255 + (i % columns) * 25, 393 + (i / columns) * 30, FontRole::Small, legacy));
                next->caption += text;
            }
        }
        if (sounds.size() + change.lockedEvents > maxPendingSoundCommands)
            throw std::runtime_error("Password sound queue is full");
        next->sounds.reserve(change.lockedEvents);
        for (unsigned i = 0; i < change.lockedEvents; ++i)
            next->sounds.emplace_back(PlaySound{"sounds/done.wav", .25f});
        sounds.reserve(sounds.size() + next->sounds.size());
        return std::make_unique<Commit>([self = shared_from_this(), next = std::move(next)]() mutable {
            self->controls[0]->bounds = next->body;
            self->controls[1]->bounds = next->title;
            self->controls[2]->bounds = next->close;
            self->controls[0]->caption.swap(next->caption);
            self->controls[1]->caption.swap(next->headingCaption);
            self->title = std::move(next->heading);
            self->cells = std::move(next->cells);
            if (next->panel) self->panel = std::move(next->panel);
            self->sounds.insert(self->sounds.end(), std::make_move_iterator(next->sounds.begin()),
                                std::make_move_iterator(next->sounds.end()));
        });
    }
};
PasswordBreakerWindow::PasswordBreakerWindow(SDL_Renderer &renderer, const IcuData &data, const ContentSet &content,
                                             std::string locale, const FontSet &fonts, const Theme &theme,
                                             const Resources &resources, ButtonManager &buttons, GameSession &session,
                                             TaskHandle task, std::vector<SoundCommand> &audio, bool localized,
                                             TaskWindowActionHandler routeAction)
    : _state(std::make_shared<State>(renderer, data, content, std::move(locale), fonts, theme, buttons, session, task,
                                     audio, localized, std::move(routeAction))) {
    auto &s = *_state;
    if (!session.passwordBreaker(task) || !s.routeAction)
        throw std::runtime_error("Password view requires a current task and action handler");
    ButtonManager::Replacement replacement(buttons, std::span<const std::shared_ptr<Button>>{});
    const auto names = s.dictionary
        ? std::array{"dictionaryhacker ", "dictionaryhacker_fill ", "dictionaryhacker_close "}
        : std::array{"passwordbreaker ", "passwordbreaker_fill ", "passwordbreaker_close "};
    const std::array bounds{SDL_Rect{245, 375, 130, 30}, SDL_Rect{245, 360, 116, 15}, SDL_Rect{362, 361, 13, 13}};
    for (unsigned i = 0; i < 3; ++i) {
        const auto id = std::string(names[i]) + std::to_string(task.instance);
        if (buttons.get(id)) throw std::runtime_error("Password controls already registered");
        s.controls[i] = buttons.add(id, bounds[i]);
    }
    for (auto action : {PointerAction::Down, PointerAction::Move, PointerAction::Up})
        s.controls[1]->on(action, {});
    const auto weak = std::weak_ptr<State>(_state);
    for (const auto i : {0, 2}) {
        s.controls[i]->on(PointerAction::Up, [weak, i](Button &) {
            if (auto state = weak.lock(); state && state->active()) {
                if (i) state->closeRequested = true;
                else state->selectRequested = true;
            }
        });
        s.controls[i]->on(PointerAction::Down, [weak](Button &b) {
            if (auto state = weak.lock(); state && state->active()) state->buttons.press(state->buttons.get(b.id()));
        });
        s.controls[i]->on(PointerAction::Move, [weak](Button &b) {
            if (auto state = weak.lock(); state && state->active())
                state->buttons.hover(state->buttons.get(b.id()), static_cast<std::uint32_t>(SDL_GetTicks()));
        });
    }
    const auto bodyTip =
        content.catalogs().lookup(s.locale, s.dictionary ? "hacker-elite:dictionary-hacker.ui.title"
                                                         : "hacker-elite:password-breaker.ui.body.tooltip").message.text;
    const auto closeTip =
        content.catalogs().lookup(s.locale, s.dictionary ? "hacker-elite:dictionary-hacker.ui.close.tooltip"
                                                         : "hacker-elite:password-breaker.ui.close.tooltip").message.text;
    buttons.validateTooltip(bodyTip);
    buttons.validateTooltip(closeTip);
    s.controls[0]->tooltip = bodyTip;
    s.controls[2]->tooltip = closeTip;
    for (unsigned i = 0; i < 3; ++i) {
        const auto name = std::array{"graphics/close.tif", "graphics/close_h.tif", "graphics/close_c.tif"}[i];
        auto image = decodeTiff(resources.read(name), name);
        image.setAlpha(.85f);
        s.close[i] = std::make_unique<ImageTexture>(renderer, image);
    }
    auto publication = s.prepare(
        {*session.passwordBreaker(task), PasswordBreakerStatus::Active, 0, PasswordPresentationPhase::Attach});
    SoundCommand cache = CacheSound{"sounds/done.wav"};
    if (audio.size() == maxPendingSoundCommands) throw std::runtime_error("Password sound queue is full");
    audio.reserve(audio.size() + 1);
    replacement.commit(ButtonManager::Replacement::Interaction::Retain);
    publication->publish();
    session.attachPasswordBreaker(task, _state);
    audio.push_back(std::move(cache));
}
PasswordBreakerWindow::~PasswordBreakerWindow() { _state->retire(); }
TaskHandle PasswordBreakerWindow::task() const { return _state->handle; }
bool PasswordBreakerWindow::active() const { return _state->active(); }
void PasswordBreakerWindow::update(bool blocked) {
    auto &s = *_state;
    if (!active()) {
        s.retire();
        return;
    }
    const bool close = std::exchange(s.closeRequested, false), select = std::exchange(s.selectRequested, false);
    if (blocked) return;
    if (close) {
        if (s.routeAction(s.content, TaskWindowAction::Close)) s.retire();
    } else if (select) {
        s.routeAction(s.content, TaskWindowAction::Select);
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
    const auto &b = s.controls[0]->bounds;
    s.panel->draw(b.x, b.y, ImageDrawMode::Opaque);
    check(SDL_SetRenderDrawColor(&s.renderer, 81, 138, 215, 255));
    const SDL_FRect border{float(b.x), float(b.y), float(b.w), float(b.h)};
    check(SDL_RenderRect(&s.renderer, &border));
    s.backgrounds.button(s.controls[1]->bounds, ButtonState::Normal);
    s.painter.draw(s.title);
    check(SDL_SetRenderClipRect(&s.renderer, nullptr));
    for (const auto &cell : s.cells) {
        auto &text = cell.role == FontRole::Small ? s.small : s.medium;
        if (cell.legacy) text.drawLegacy(cell.text, cell.x, cell.baseline, {255, 255, 255}, 204);
        else text.drawShaped(cell.shaped->lines.front().shaped.runs, cell.x, cell.baseline, {255, 255, 255}, 204);
    }
    const auto &c = s.controls[2]->bounds;
    s.close[static_cast<unsigned>(s.buttons.state(s.controls[2]))]->draw(c.x, c.y, ImageDrawMode::Blend);
}
} // namespace HackerElite
