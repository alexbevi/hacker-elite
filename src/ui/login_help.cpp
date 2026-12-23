// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/login_help.h"

#include <limits>
#include <stdexcept>

namespace HackerElite {

LoginHelp::LoginHelp(const IcuData &data, const ContentSet &content, std::string_view locale,
                     const FontSet &fonts, std::uint32_t now, bool forceLocalized)
    : _scene(data, content, locale, fonts, forceLocalized), _caption(data) {
    const auto &message = _scene.helpText();
    const auto units = TextBuffer(data, message).graphemes();
    const auto millisecondsPerGrapheme = _scene.pace();
    if (units > static_cast<std::uint32_t>(std::numeric_limits<std::int32_t>::max()) / millisecondsPerGrapheme)
        throw std::runtime_error("Login help duration must be below 2^31 milliseconds");
    _scene.setHelpPrefix("");
    if (units)
        _caption.start(message, now, static_cast<std::uint32_t>(units) * millisecondsPerGrapheme);
}

void LoginHelp::update(std::uint32_t now) {
    _caption.update(now);
    _scene.setHelpPrefix(_caption.text());
}

void LoginHelp::cancel() { _caption.cancel(); }

} // namespace HackerElite
