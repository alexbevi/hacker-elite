// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/login_roster.h"
#include "ui/catalog_login.h"
#include "ui/restore_clip.h"
#include "ui/legacy_text.h"

#include <algorithm>
#include <utility>

namespace HackerElite {
namespace {
using RosterMessage = std::pair<CatalogSelection, CatalogSelection>;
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
    State(const IcuData &runtime, const FontSet &faces, const CatalogSet &catalogs, std::string language,
          ButtonManager &controls, MessageBox &dialogs, LoginInput &editor, const CatalogLogin &scene)
        : data(runtime), fonts(&faces), locale(std::move(language)), buttons(&controls),
          messages(&dialogs), input(&editor), scene(scene) {
        const auto text = [&](const char *id) { return catalogs.lookup(locale, std::string("hacker-elite:") + id); };
        failure = {text("ui.action.failed.title"), text("ui.action.failed.body")};
        rosterFailure = {text("ui.roster.failed.title"), text("ui.roster.failed.body")};
    }
    ~State() { clearRows(); }
    State(const State &) = delete;
    State &operator=(const State &) = delete;
    IcuData data;
    const FontSet *fonts;
    std::string locale;
    ButtonManager *buttons;
    MessageBox *messages;
    LoginInput *input;
    const CatalogLogin &scene;
    RosterMessage failure, rosterFailure;
    std::unique_ptr<FieldCaptions> animation;
    std::vector<Row> rows;
    std::optional<std::string> error;
    bool cancelled = false, failed = false;

    void clearRows() {
        for (const auto &row : rows) buttons->remove(row.button);
        rows.clear();
    }
    void prepare(Row &row, std::string text, SDL_Rect bounds) const {
        const TextBuffer valid(data, text);
        const auto &style = scene.rows().style;
        const bool legacy = scene.referenceEnglish() && std::all_of(text.begin(), text.end(), [](unsigned char c) { return c < 128; });
        std::vector<std::string> lines;
        std::optional<TextBox> shaped;
        if (legacy) {
            const auto &font = fonts->get(style.font);
            lines = wrapLegacyText(text, bounds.w, font);
            for (const auto &line : lines) {
                font.shapeRun(line, {TextDirection::LeftToRight, "Latn", "en"});
                font.layoutLegacy(line);
            }
        } else {
            bounds.x += style.inset;
            bounds.w -= style.inset;
            shaped = prepareTextLine(data, text, locale, "login.roster.agent", *fonts, bounds, style.font);
            if (shaped->above + shaped->below > bounds.h) throw std::runtime_error("Roster glyphs exceed row height");
        }
        row.preparedFor = std::move(text); row.legacy = legacy; row.lines = std::move(lines); row.shaped = std::move(shaped);
    }
    void select(std::size_t index) {
        const auto &row = rows[index];
        if (cancelled || failed || !buttons->contains(row.button)) return;
        try {
            const auto &layout = scene.rows();
            const auto command = scene.dispatch(layout.action, index);
            if (!command) return;
            if (command->name != "fill") throw std::invalid_argument("Invalid roster command");
            animation = input->animateFields(row.button->caption, command->argument, layout.pace,
                                             static_cast<std::uint32_t>(SDL_GetTicks()));
        } catch (const std::exception &diagnostic) {
            failed = true; error = diagnostic.what();
            messages->showError(failure.first, failure.second, static_cast<std::uint32_t>(SDL_GetTicks()));
        }
    }
};

LoginRoster::LoginRoster(const IcuData &data, const FontSet &fonts, const CatalogSet &catalogs, std::string locale,
                         ButtonManager &buttons, MessageBox &messages, LoginInput &input, ProfileListing listing,
                         const CatalogLogin &scene) {
    _state = std::make_shared<State>(data, fonts, catalogs, std::move(locale), buttons, messages, input, scene);
    refresh(std::move(listing));
}
LoginRoster::~LoginRoster() { cancel(); }
bool LoginRoster::refresh(ProfileListing listing) {
    if (_state->cancelled) return false;
    std::vector<State::Row> prepared;
    try {
        if (listing.error) throw std::runtime_error("Profile directory scan failed");
        prepared.reserve(listing.entries.size());
        for (std::size_t i = 0; i < listing.entries.size(); ++i) {
            State::Row row{std::move(listing.entries[i]), {}, {}, false, {}, {}};
            _state->prepare(row, row.entry.name, _state->scene.rows().bounds(i));
            prepared.push_back(std::move(row));
        }
    } catch (const std::exception &diagnostic) {
        _state->clearRows(); _state->error = diagnostic.what();
        _state->messages->showError(_state->rosterFailure.first, _state->rosterFailure.second, static_cast<std::uint32_t>(SDL_GetTicks()));
        return false;
    }
    _state->clearRows();
    const std::weak_ptr<State> weak = _state;
    for (std::size_t i = 0; i < prepared.size(); ++i) {
        const auto id = "username " + std::to_string(i);
        if (const auto old = _state->buttons->get(id)) _state->buttons->remove(old);
        auto button = _state->buttons->add(id, _state->scene.rows().bounds(i));
        button->caption = prepared[i].entry.name; button->tooltip = _state->scene.rows().tooltip;
        const std::weak_ptr<Button> target = button;
        button->on(PointerAction::Up, [weak, target, i](Button &) {
            if (const auto state = weak.lock(); state && i < state->rows.size() && state->rows[i].button == target.lock())
                state->select(i);
        });
        prepared[i].button = std::move(button);
    }
    _state->rows = std::move(prepared);
    return true;
}
void LoginRoster::cancel() {
    _state->cancelled = true; _state->animation.reset(); _state->clearRows();
}
std::optional<std::string> LoginRoster::takeError() { return std::exchange(_state->error, {}); }
bool LoginRoster::animating() const { return _state->animation && _state->animation->active(); }
std::shared_ptr<Button> LoginRoster::rowNamed(std::string_view name) const {
    const auto row = std::ranges::find_if(_state->rows, [&](const auto &row) { return row.entry.name == name; });
    return row == _state->rows.end() ? nullptr : row->button;
}

LoginRosterView::LoginRosterView(SDL_Renderer &renderer, const FontSet &fonts, const Theme &theme, const CatalogLogin &scene)
    : _renderer(&renderer), _text(renderer, fonts.cascade(scene.rows().style.font)),
      _background(theme.color(scene.rows().style.background).rgb()),
      _foreground(theme.color(scene.rows().style.ink).rgb()) {
    const auto &highlight = scene.rows().style.highlight;
    if (!highlight.empty()) _highlight = theme.color(highlight).rgb();
}
void LoginRosterView::draw(const LoginRoster &roster) {
    const RestoreClip restore(_renderer);
    const auto &style = roster._state->scene.rows().style;
    for (auto &row : roster._state->rows) {
        if (!roster._state->buttons->contains(row.button)) continue;
        const auto bounds = row.button->bounds;
        auto clip = bounds;
        if (!restore.intersect(clip))
            clip = {0, 0, 0, 0};
        check(SDL_SetRenderClipRect(_renderer, &clip));
        if (row.preparedFor != row.button->caption) roster._state->prepare(row, row.button->caption, bounds);
        check(SDL_SetRenderDrawBlendMode(_renderer, SDL_BLENDMODE_NONE));
        check(SDL_SetRenderDrawColor(_renderer, _background.r, _background.g, _background.b, 255));
        const SDL_FRect rectangle{static_cast<float>(bounds.x), static_cast<float>(bounds.y), static_cast<float>(bounds.w), static_cast<float>(bounds.h)};
        check(SDL_RenderFillRect(_renderer, &rectangle));
        if (row.legacy) {
            int baseline = bounds.y + style.baseline;
            for (const auto &line : row.lines) {
                _text.drawLegacy(line, bounds.x + style.inset, baseline, _foreground);
                baseline += style.spacing;
            }
        } else {
            const auto &box = *row.shaped; const auto &line = box.lines.front();
            const int x = line.rightToLeft ? box.bounds.x + box.bounds.w - line.right : box.bounds.x - line.left;
            _text.drawShaped(line.shaped.runs, x, bounds.y + (bounds.h - box.above - box.below) / 2 + box.above, _foreground);
        }
        if (_highlight && roster._state->buttons->state(row.button) != ButtonState::Normal) {
            check(SDL_SetRenderDrawColor(_renderer, _highlight->r, _highlight->g, _highlight->b, 255));
            check(SDL_RenderRect(_renderer, &rectangle));
        }
    }
}

} // namespace HackerElite
