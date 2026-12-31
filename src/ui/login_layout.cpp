// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui/catalog_login.h"
#include "app/view_arguments.h"
#include "app/game_entry.h"
#include "i18n/text_buffer.h"

#include <algorithm>
#include <limits>

namespace HackerElite {
namespace {
FontRole fontRole(std::string_view name) {
    if (name == "small") return FontRole::Small;
    if (name == "medium") return FontRole::Medium;
    if (name == "large") return FontRole::Large;
    throw std::invalid_argument("Invalid login font role");
}

TextAlignment alignment(std::string_view name) {
    if (name == "start") return TextAlignment::Start;
    if (name == "center") return TextAlignment::Center;
    if (name == "right") return TextAlignment::Right;
    throw std::invalid_argument("Invalid login alignment");
}

CatalogLogin::Area::Mode mode(std::string_view name) {
    using enum CatalogLogin::Area::Mode;
    if (name == "passive") return Passive;
    if (name == "paint") return Paint;
    if (name == "button") return Button;
    throw std::invalid_argument("Invalid login area mode");
}
} // namespace

SDL_Rect LoginRows::bounds(std::size_t index) const {
    if (stride <= 0 || index > static_cast<std::size_t>((std::numeric_limits<int>::max() - first.y - first.h) / stride))
        throw std::runtime_error("Profile roster exceeds row coordinate range");
    return {first.x, first.y + static_cast<int>(index) * stride, first.w, first.h};
}

std::string CatalogLogin::mapAction(const std::string &action) const {
    return GameEntry::handle(_content, "login", {"action", action}, false);
}

std::optional<CatalogLogin::Prompt> CatalogLogin::profilePrompt(const std::string &event, const std::string &name,
                                                              bool found, bool available) const {
    using enum ScriptKind;
    using ViewArguments::string;
    std::optional<Prompt> prompt;
    const std::array<ScriptValue, 4> args{std::string("ready"), event, found, available};
    const auto state = _content.invokeView(_target, "handle", args, {
        {"dialog", {String, String, String}, Nil, [&](std::span<const ScriptValue> a) -> ScriptValue {
            const auto &kind = string(a[0]);
            if (prompt || (kind != "confirm" && kind != "reject" && kind != "error"))
                throw std::invalid_argument("Invalid profile dialog");
            if (kind == "confirm" && (!found || !available))
                throw std::invalid_argument("Profile cannot be retired");
            MessageArguments values;
            if (kind != "error") values.emplace("agent", name);
            prompt = Prompt{_content.viewText(_target, _locale, string(a[1])),
                            _content.viewText(_target, _locale, string(a[2]), values), kind == "confirm"};
            return {};
        }},
    });
    if (state != "ready") throw std::invalid_argument("Unexpected profile prompt state");
    return prompt;
}

std::optional<ViewCommand> CatalogLogin::dispatch(const std::string &action, std::optional<std::size_t> row) const {
    const auto event = mapAction(action);
    if (event.empty()) return {};
    std::vector<ScriptValue> args{std::string("ready"), event};
    if (row) args.emplace_back(static_cast<std::int64_t>(*row) + 1);
    auto result = handleView(_content, _target, args);
    if (!result.state.empty() && result.state != "ready")
        throw std::invalid_argument("Unexpected login state");
    return std::move(result.command);
}

const std::string *CatalogLogin::keyAction(SDL_Keycode key) const {
    const auto binding = _keyActions.find(key);
    return binding == _keyActions.end() ? nullptr : &binding->second;
}

CatalogLogin::Area &CatalogLogin::area(std::string_view id) {
    auto found = std::ranges::find(_areas, id, &Area::id);
    if (found == _areas.end()) throw std::invalid_argument("Missing login area " + std::string(id));
    return *found;
}

CatalogLogin::CatalogLogin(const IcuData &data, const ContentSet &content, std::string_view locale,
                           const FontSet &fonts, bool forceLocalized)
    : _data(data), _content(content), _fonts(&fonts), _referenceEnglish(!forceLocalized && locale == "en"), _locale(locale) {
    using Args = std::span<const ScriptValue>;
    using enum ScriptKind;
    using namespace ViewArguments;
    _target = GameEntry::formTarget(content, "login", "", "Login");

    struct Message { std::string key; CatalogSelection selected; };
    std::map<std::string, Message> messages;
    const auto lookup = [&](const std::string &key) { return content.viewText(_target, locale, key); };
    std::string reveal;
    const auto start = content.invokeView(_target, "open", {}, {
        {"message", {String, String}, Nil, [&](Args a) -> ScriptValue {
            const auto &slot = string(a[0]);
            const auto &key = string(a[1]);
            if (!scriptIdentifier(slot) || messages.contains(slot) || messages.size() == 48)
                throw std::invalid_argument("Invalid or duplicate login message");
            auto selected = lookup(key);
            const auto &text = selected.message.text;
            _referenceEnglish = _referenceEnglish && selected.provider == "hacker-elite" &&
                selected.message.locale == "en" && std::ranges::all_of(text, [](unsigned char c) { return c < 128; });
            messages.emplace(slot, Message{key.substr(key.find(':') + 1), std::move(selected)});
            return {};
        }},
        {"reveal", {String, Integer, Integer}, Nil, [&](Args a) -> ScriptValue {
            if (_pace) throw std::invalid_argument("Duplicate login reveal");
            reveal = string(a[0]);
            _pace = number(a[1], 1, INT32_MAX);
            const auto count = number(a[2], 1, 128);
            _help = messages.at(reveal).selected;
            if (_referenceEnglish && splitTextLines(_help.message.text).size() != static_cast<std::size_t>(count))
                _referenceEnglish = false;
            return {};
        }},
    });
    if (start != "ready" || !_pace)
        throw std::invalid_argument("Login view must declare help and return ready");
    _shownHelp = _help.message.text;
    _helpOffsets = TextBuffer(data, _shownHelp).byteOffsets();

    std::optional<LoginRows::Style> rosterStyle;
    const std::array<ScriptValue, 1> args{_referenceEnglish};
    const auto bind = [&](Args a, int bytes) -> ScriptValue {
        auto &item = area(string(a[0]));
        const auto &action = string(a[1]);
        if (item.mode != Area::Mode::Button || !item.action.empty() || !scriptIdentifier(action) ||
            item.id == "userid_name" || item.id == "userid_code")
            throw std::invalid_argument("Invalid login action binding");
        item.action = action;
        item.profileBytes = bytes;
        return {};
    };
    const auto bindKey = [&](SDL_Keycode key, const std::string &action) {
        if (key == SDLK_UNKNOWN || (!action.empty() && !scriptIdentifier(action)) ||
            _keyActions.size() == 48 || !_keyActions.try_emplace(key, action).second)
            throw std::invalid_argument("Invalid or duplicate login key binding");
    };
    const auto result = content.invokeView(_target, "compose", args, {
        {"area", {String, String, String, Integer, Integer, Integer, Integer}, Nil, [&](Args a) -> ScriptValue {
            const auto &id = string(a[0]);
            if (!scriptIdentifier(id) || id.starts_with("msgbox_") || _areas.size() == 48 ||
                std::ranges::find(_areas, id, &Area::id) != _areas.end())
                throw std::invalid_argument("Invalid or duplicate login area");
            Area item{id, region(a.subspan(3)), mode(string(a[1])), {}, {}, {}, {}, {}};
            if (!string(a[2]).empty()) item.tooltip = lookup(string(a[2])).message.text;
            if (item.mode == Area::Mode::Button && messages.contains(id))
                item.caption = messages.at(id).selected.message.text;
            _areas.push_back(std::move(item));
            return {};
        }},
        {"bind", {String, String}, Nil, [&](Args a) { return bind(a, 0); }},
        {"bind_key", {String, String}, Nil, [&](Args a) -> ScriptValue {
            bindKey(SDL_GetKeyFromName(string(a[0]).c_str()), string(a[1]));
            return {};
        }},
        {"bind_return", {String, String}, Nil, [&](Args a) -> ScriptValue {
            bindKey(SDLK_RETURN, string(a[0]));
            bindKey(SDLK_KP_ENTER, string(a[1]));
            return {};
        }},
        {"bind_profile", {String, String, Integer}, Nil, [&](Args a) { return bind(a, number(a[2], 1, profilePromptLimit)); }},
        {"image", {String, String, String, String}, Nil, [&](Args a) -> ScriptValue {
            auto &item = area(string(a[0]));
            if (item.fill || !item.images[0].empty() || string(a[1]).empty())
                throw std::invalid_argument("Invalid login image");
            item.images = {string(a[1]), string(a[2]), string(a[3])};
            return {};
        }},
        {"fill", {String, String, String, Integer, Boolean}, Nil, [&](Args a) -> ScriptValue {
            auto &item = area(string(a[0]));
            if (item.fill || !item.images[0].empty()) throw std::invalid_argument("Duplicate login background");
            item.fill = Fill{string(a[1]), string(a[2]), number(a[3], 0, item.bounds.w - 1), std::get<bool>(a[4])};
            return {};
        }},
        {"text", {String, String, String, String, String, Integer, Integer, Integer}, Nil, [&](Args a) -> ScriptValue {
            const auto bounds = area(string(a[0])).bounds;
            const auto &slot = string(a[1]);
            const auto &message = messages.at(slot);
            if (_captions.size() == 48) throw std::invalid_argument("Too many login captions");
            if (slot == reveal) {
                if (_helpIndex) throw std::invalid_argument("Duplicate login help");
                _helpIndex = _captions.size();
            }
            addText({bounds, fontRole(string(a[2])), string(a[4]), number(a[5], 0, bounds.w),
                     number(a[6], 0, bounds.h), number(a[7], 0, 768), {}},
                    message.selected, message.key, alignment(string(a[3])));
            return {};
        }},
        {"roster", {String, Integer, Integer, Integer, Integer, Integer, String, Integer}, Nil, [&](Args a) -> ScriptValue {
            if (_rows.stride) throw std::invalid_argument("Duplicate login roster");
            if (!scriptIdentifier(string(a[6]))) throw std::invalid_argument("Invalid roster action");
            _rows = {region(a.subspan(1)), number(a[5], 1, 768), lookup(string(a[0])).message.text,
                     string(a[6]), number(a[7], 0, INT32_MAX), {}};
            return {};
        }},
        {"roster_style", {String, Integer, Integer, Integer, String, String, String}, Nil, [&](Args a) -> ScriptValue {
            if (rosterStyle) throw std::invalid_argument("Duplicate login roster style");
            rosterStyle = LoginRows::Style{fontRole(string(a[0])), number(a[1], 0, 1023),
                                           number(a[2], 0, 768), number(a[3], 1, 768),
                                           string(a[4]), string(a[5]), string(a[6])};
            return {};
        }},
    });
    if (!result.empty() || !_helpIndex || !_rows.stride || area("userid_proceed").action.empty())
        throw std::invalid_argument("Incomplete login layout");
    if (rosterStyle) {
        if (rosterStyle->baseline > _rows.first.h) throw std::invalid_argument("Login roster baseline outside row");
        _rows.style = std::move(*rosterStyle);
    }
    if (_rows.style.inset >= _rows.first.w) throw std::invalid_argument("Login roster too narrow");
    for (const auto id : {"userid_name", "userid_code"}) {
        const auto &field = area(id);
        if (field.mode != Area::Mode::Button || field.bounds.w <= 20 || !field.caption.empty())
            throw std::invalid_argument("Invalid login field");
    }
    if (!_referenceEnglish) {
        const auto &box = _boxes[*_helpIndex];
        const auto height = static_cast<int>(box.lines.size() - 1) * box.lineHeight + box.above + box.below;
        _helpBaseline = box.bounds.y + (box.bounds.h - height) / 2 + box.above;
    }
}
} // namespace HackerElite
