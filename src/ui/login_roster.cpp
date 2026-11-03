// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/login_roster.h"
#include "ui/legacy_text.h"

#include <algorithm>
#include <limits>
#include <variant>

namespace HackerElite {
namespace {
constexpr auto behavior = "org.hackerelite.base:login.select-agent";
using RosterMessage = std::pair<CatalogSelection, CatalogSelection>;
struct Fields { std::string name, code; std::int64_t pace; };
using Effect = std::variant<Fields, RosterMessage>;
void check(bool value) { if (!value) throw std::runtime_error(SDL_GetError()); }
}

struct LoginRoster::State {
    struct Row {
        ProfileEntry entry;
        std::shared_ptr<Button> button;
        std::string preparedFor;
        bool legacy = false;
        std::vector<std::string> lines;
        std::optional<TextBox> shaped;
    };
    State(const IcuData &runtime, const FontSet &faces, const ContentSet &selection, std::string language,
          ButtonManager &controls, MessageBox &dialogs, LoginInput &editor, bool reference, ScriptCancellation token)
        : data(runtime), fonts(&faces), content(&selection), locale(std::move(language)), buttons(&controls),
          messages(&dialogs), input(&editor), referenceEnglish(reference), cancellation(std::move(token)) {
        const auto text = [&](const char *id) { return selection.catalogs().lookup(locale, std::string("org.hackerelite.base:") + id); };
        failure = {text("ui.action.failed.title"), text("ui.action.failed.body")};
        rosterFailure = {text("ui.roster.failed.title"), text("ui.roster.failed.body")};
        tooltip = text("login.roster.agent-tooltip").message.text;
    }
    ~State() { clearRows(); }
    State(const State &) = delete;
    State &operator=(const State &) = delete;
    IcuData data;
    const FontSet *fonts;
    const ContentSet *content;
    std::string locale, tooltip;
    ButtonManager *buttons;
    MessageBox *messages;
    LoginInput *input;
    bool referenceEnglish;
    ScriptCancellation cancellation;
    RosterMessage failure, rosterFailure;
    std::unique_ptr<BehaviorInstance> instance;
    std::unique_ptr<FieldCaptions> animation;
    std::vector<Row> rows;
    std::optional<Effect> staged;
    std::optional<std::string> error;
    bool invoking = false, cancelled = false, failed = false;

    void clearRows() {
        for (const auto &row : rows) buttons->remove(row.button);
        rows.clear();
    }
    void prepare(Row &row, std::string text, SDL_Rect bounds) const {
        const TextBuffer valid(data, text);
        const bool legacy = referenceEnglish && std::all_of(text.begin(), text.end(), [](unsigned char c) { return c < 128; });
        std::vector<std::string> lines;
        std::optional<TextBox> shaped;
        if (legacy) {
            lines = wrapLegacyText(text, bounds.w, fonts->get(FontRole::Small));
            for (const auto &line : lines) {
                fonts->get(FontRole::Small).shapeRun(line, {TextDirection::LeftToRight, "Latn", "en"});
                fonts->get(FontRole::Small).layoutLegacy(line);
            }
        } else {
            bounds.x += 10; bounds.w -= 10;
            shaped = prepareTextLine(data, text, locale, "login.roster.agent", *fonts, bounds, FontRole::Small);
            if (shaped->above + shaped->below > bounds.h) throw std::runtime_error("Roster glyphs exceed row height");
        }
        row.preparedFor = std::move(text); row.legacy = legacy; row.lines = std::move(lines); row.shaped = std::move(shaped);
    }
    void stage(Effect effect) {
        if (!invoking || cancelled) throw std::runtime_error("login-roster-v1 requires an active select call");
        if (staged) throw std::runtime_error("login-roster-v1 accepts at most one request per select");
        staged = std::move(effect);
    }
    void select(Row &row) {
        if (cancelled || failed || !buttons->contains(row.button)) return;
        if (invoking) throw std::logic_error("Roster selection is already running");
        staged.reset(); invoking = true;
        struct Invocation {
            State *state;
            explicit Invocation(State &value) : state(&value) {}
            Invocation(const Invocation &) = delete;
            Invocation &operator=(const Invocation &) = delete;
            ~Invocation() { state->invoking = false; state->staged.reset(); }
        } invocation(*this);
        try {
            const TextBuffer valid(data, row.button->caption);
            const std::array<ScriptValue, 1> arguments{row.button->caption};
            instance->invoke("select", arguments, cancellation);
            if (cancelled || (cancellation && cancellation->load()) || !staged) return;
            if (const auto *fields = std::get_if<Fields>(&*staged))
                animation = input->animateFields(fields->name, fields->code, fields->pace, static_cast<std::uint32_t>(SDL_GetTicks()));
            else {
                const auto &message = std::get<RosterMessage>(*staged);
                if (!messages->show(message.first, message.second, static_cast<std::uint32_t>(SDL_GetTicks())))
                    throw std::runtime_error("Roster message box is already visible");
            }
        } catch (const std::exception &diagnostic) {
            instance->cancel();
            if (cancelled || (cancellation && cancellation->load())) return;
            failed = true; error = diagnostic.what();
            messages->show(failure.first, failure.second, static_cast<std::uint32_t>(SDL_GetTicks()));
        }
    }
};

LoginRoster::LoginRoster(const IcuData &data, const FontSet &fonts, const ContentSet &content, std::string locale,
                         ButtonManager &buttons, MessageBox &messages, LoginInput &input, ProfileListing listing,
                         bool referenceEnglish, ScriptCancellation cancellation) {
    const auto selected = content.behavior(behavior);
    const auto operation = selected.declaration.exports.find("select");
    if (!selected.requirements.contains("login-roster-v1") || selected.declaration.exports.size() != 1
        || operation == selected.declaration.exports.end() || operation->second.arguments != std::vector{ScriptKind::String}
        || operation->second.result != ScriptKind::Nil)
        throw std::runtime_error("Roster provider '" + selected.provider + "' requires login-roster-v1 and exactly select(string) -> nil");
    _state = std::make_shared<State>(data, fonts, content, std::move(locale), buttons, messages, input, referenceEnglish, std::move(cancellation));
    const std::weak_ptr<State> weak = _state;
    std::vector<ScriptHostFunction> host{
        {"animate_fields", {ScriptKind::String, ScriptKind::String, ScriptKind::Integer}, ScriptKind::Nil,
            [weak](std::span<const ScriptValue> values) -> ScriptValue {
                const auto state = weak.lock();
                if (!state) throw std::runtime_error("Roster owner is no longer active");
                state->stage(Fields{std::get<std::string>(values[0]), std::get<std::string>(values[1]), std::get<std::int64_t>(values[2])}); return {};
            }},
        {"show_message", {ScriptKind::String, ScriptKind::String}, ScriptKind::Nil,
            [weak](std::span<const ScriptValue> values) -> ScriptValue {
                const auto state = weak.lock();
                if (!state) throw std::runtime_error("Roster owner is no longer active");
                auto title = state->content->lookup(behavior, state->locale, std::get<std::string>(values[0]));
                auto body = state->content->lookup(behavior, state->locale, std::get<std::string>(values[1]));
                state->stage(RosterMessage{std::move(title), std::move(body)}); return {};
            }}
    };
    _state->instance = content.activate(behavior, std::move(host), _state->cancellation);
    refresh(std::move(listing));
}
LoginRoster::~LoginRoster() { cancel(); }
bool LoginRoster::refresh(ProfileListing listing) {
    if (_state->cancelled) return false;
    std::vector<State::Row> prepared;
    try {
        if (listing.error) throw std::runtime_error("Profile directory scan failed");
        if (listing.entries.size() > static_cast<std::size_t>((std::numeric_limits<int>::max() - 480 - 15) / 18) + 1)
            throw std::runtime_error("Profile roster exceeds row coordinate range");
        prepared.reserve(listing.entries.size());
        for (std::size_t i = 0; i < listing.entries.size(); ++i) {
            State::Row row{std::move(listing.entries[i]), {}, {}, false, {}, {}};
            _state->prepare(row, row.entry.name, {56, 480 + static_cast<int>(i) * 18, 272, 15});
            prepared.push_back(std::move(row));
        }
    } catch (const std::exception &diagnostic) {
        _state->clearRows(); _state->error = diagnostic.what();
        _state->messages->show(_state->rosterFailure.first, _state->rosterFailure.second, static_cast<std::uint32_t>(SDL_GetTicks()));
        return false;
    }
    _state->clearRows();
    const std::weak_ptr<State> weak = _state;
    for (std::size_t i = 0; i < prepared.size(); ++i) {
        const auto id = "username " + std::to_string(i);
        if (const auto old = _state->buttons->get(id)) _state->buttons->remove(old);
        auto button = _state->buttons->add(id, {56, 480 + static_cast<int>(i) * 18, 272, 15});
        button->caption = prepared[i].entry.name; button->tooltip = _state->tooltip;
        const std::weak_ptr<Button> target = button;
        button->on(PointerAction::Up, [weak, target, i](Button &) {
            if (const auto state = weak.lock(); state && i < state->rows.size() && state->rows[i].button == target.lock())
                state->select(state->rows[i]);
        });
        prepared[i].button = std::move(button);
    }
    _state->rows = std::move(prepared);
    return true;
}
void LoginRoster::cancel() {
    _state->cancelled = true; _state->animation.reset(); _state->clearRows();
    if (_state->instance) _state->instance->cancel();
}
std::optional<std::string> LoginRoster::takeError() { return std::exchange(_state->error, {}); }
const std::string &LoginRoster::provider() const { return _state->instance->provider(); }
bool LoginRoster::animating() const { return _state->animation && _state->animation->active(); }

LoginRosterView::LoginRosterView(SDL_Renderer &renderer, const FontSet &fonts, const Theme &theme)
    : _renderer(&renderer), _text(renderer, fonts.cascade(FontRole::Small)), _background(theme.color("Background").rgb()),
      _foreground(theme.color("DefaultText").rgb()), _border(theme.color("TextBorder").rgb()) {}
void LoginRosterView::draw(const LoginRoster &roster) {
    const bool enabled = SDL_RenderClipEnabled(_renderer); SDL_Rect previous{};
    check(SDL_GetRenderClipRect(_renderer, &previous));
    struct Clip {
        SDL_Renderer *renderer; SDL_Rect previous; bool enabled;
        ~Clip() { SDL_SetRenderClipRect(renderer, enabled ? &previous : nullptr); }
    } restore{_renderer, previous, enabled};
    for (auto &row : roster._state->rows) {
        if (!roster._state->buttons->contains(row.button)) continue;
        const auto bounds = row.button->bounds;
        auto clip = bounds;
        if (enabled && !SDL_GetRectIntersection(&clip, &previous, &clip)) clip = {0, 0, 0, 0};
        check(SDL_SetRenderClipRect(_renderer, &clip));
        if (row.preparedFor != row.button->caption) roster._state->prepare(row, row.button->caption, bounds);
        check(SDL_SetRenderDrawBlendMode(_renderer, SDL_BLENDMODE_NONE));
        check(SDL_SetRenderDrawColor(_renderer, _background.r, _background.g, _background.b, 255));
        const SDL_FRect rectangle{static_cast<float>(bounds.x), static_cast<float>(bounds.y), static_cast<float>(bounds.w), static_cast<float>(bounds.h)};
        check(SDL_RenderFillRect(_renderer, &rectangle));
        if (row.legacy) {
            int baseline = bounds.y + 10;
            for (const auto &line : row.lines) { _text.drawLegacy(line, bounds.x + 10, baseline, _foreground); baseline += 15; }
        } else {
            const auto &box = *row.shaped; const auto &line = box.lines.front();
            const int x = line.rightToLeft ? box.bounds.x + box.bounds.w - line.right : box.bounds.x - line.left;
            _text.drawShaped(line.shaped.runs, x, bounds.y + (bounds.h - box.above - box.below) / 2 + box.above, _foreground);
        }
        if (roster._state->buttons->state(row.button) != ButtonState::Normal) {
            check(SDL_SetRenderDrawColor(_renderer, _border.r, _border.g, _border.b, 255));
            check(SDL_RenderRect(_renderer, &rectangle));
        }
    }
}

} // namespace HackerElite
