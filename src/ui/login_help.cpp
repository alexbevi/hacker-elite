// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/login_help.h"

#include <limits>
#include <stdexcept>

namespace HackerElite {
namespace { constexpr auto helpBehavior = "org.hackerelite.base:login.help"; }

LoginHelp::LoginHelp(const IcuData &data, const ContentSet &content, std::string_view locale,
                     const FontSet &fonts, std::uint32_t now, bool forceLocalized, ScriptCancellation cancellation) {
    const auto selected = content.behavior(helpBehavior);
    const auto start = selected.declaration.exports.find("start");
    if (!selected.requirements.contains("login-help-v1") || selected.declaration.exports.size() != 1
        || start == selected.declaration.exports.end() || !start->second.arguments.empty() || start->second.result != ScriptKind::Nil)
        throw std::runtime_error("Login help provider '" + selected.provider + "' requires login-help-v1 and exactly start() -> nil");
    ScriptHostFunction reveal{"reveal_caption", {ScriptKind::String, ScriptKind::Integer}, ScriptKind::Nil,
        [this, &content, data, &fonts, locale = std::string(locale), forceLocalized, now](std::span<const ScriptValue> arguments) -> ScriptValue {
            if (_scene) throw std::runtime_error("login-help-v1 accepts at most one caption request per start");
            const auto pace = std::get<std::int64_t>(arguments[1]);
            if (pace < 0 || pace > std::numeric_limits<std::int32_t>::max()) throw std::runtime_error("Caption pace must be 0..2147483647 milliseconds per grapheme");
            const auto message = content.lookup(helpBehavior, locale, std::get<std::string>(arguments[0]));
            const TextBuffer text(data, message.message.text);
            const auto duration = text.graphemes() * static_cast<std::uint64_t>(pace);
            if (duration > static_cast<std::uint64_t>(std::numeric_limits<std::int32_t>::max())) throw std::runtime_error("Caption duration must be below 2^31 milliseconds");
            auto scene = std::make_unique<CatalogLogin>(data, content.catalogs(), locale, fonts, forceLocalized, message);
            scene->setHelpPrefix("");
            auto caption = std::make_unique<CaptionReveal>(data);
            caption->start(message.message.text, now, static_cast<std::uint32_t>(duration));
            _scene = std::move(scene); _caption = std::move(caption);
            return {};
        }};
    _instance = content.activate(helpBehavior, {std::move(reveal)}, cancellation);
    _instance->invoke("start", {}, std::move(cancellation));
    if (!_scene) {
        const auto pack = selected.provider.substr(0, selected.provider.find(':'));
        const CatalogSelection blank{{"", "No help caption requested", std::string(locale), false}, pack, pack};
        _scene = std::make_unique<CatalogLogin>(data, content.catalogs(), locale, fonts, forceLocalized, blank);
        _caption = std::make_unique<CaptionReveal>(data);
    }
}

void LoginHelp::update(std::uint32_t now) {
    _caption->update(now);
    _scene->setHelpPrefix(_caption->text());
}

void LoginHelp::cancel() { _instance->cancel(); _caption->cancel(); }

} // namespace HackerElite
