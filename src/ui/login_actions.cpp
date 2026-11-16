// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/login_actions.h"
#include "i18n/text_buffer.h"

#include <stdexcept>
#include <utility>

namespace HackerElite {
namespace {
constexpr std::array destinations{LoginDestination::Load, LoginDestination::NewUser, LoginDestination::Options};
constexpr std::array<const char *, 3> controls{"userid_proceed", "newgame", "options"};
}

struct LoginActions::State {
    IcuData data;
    ButtonManager *buttons;
    MessageBox *messages;
    CatalogSelection failureTitle, failureBody, unavailableTitle, unavailableBody;
    std::array<bool, 3> failed{};
    std::optional<LoginRequest> pending;
    std::optional<LoginActionError> error;
    bool cancelled = false;

    State(const IcuData &data, const CatalogSet &catalogs, std::string_view locale,
          ButtonManager &buttons, MessageBox &messages)
        : data(data), buttons(&buttons), messages(&messages),
          failureTitle(catalogs.lookup(locale, "org.hackerelite.base:ui.action.failed.title")),
          failureBody(catalogs.lookup(locale, "org.hackerelite.base:ui.action.failed.body")),
          unavailableTitle(catalogs.lookup(locale, "org.hackerelite.base:ui.action.unavailable.title")),
          unavailableBody(catalogs.lookup(locale, "org.hackerelite.base:ui.action.options-unavailable.body")) {}

    void activate(std::size_t index) {
        if (cancelled || failed[index]) return;
        try {
            std::string name;
            if (destinations[index] == LoginDestination::Load) {
                const auto field = buttons->get("userid_name");
                if (!field) throw std::runtime_error("Proceed requires the Name control");
                const TextBuffer valid(data, field->caption);
                name = field->caption;
            } else if (destinations[index] == LoginDestination::NewUser) {
                buttons->requestTooltip(" ", static_cast<std::uint32_t>(SDL_GetTicks()));
            }
            pending = LoginRequest{destinations[index], std::move(name)};
        } catch (const std::exception &failure) {
            failed[index] = true;
            error = LoginActionError{destinations[index], failure.what()};
            messages->showError(failureTitle, failureBody, static_cast<std::uint32_t>(SDL_GetTicks()));
        }
    }
};

LoginActions::LoginActions(const IcuData &data, const CatalogSet &catalogs, std::string_view locale,
                           ButtonManager &buttons, MessageBox &messages) {
    for (const auto control : {"userid_name", "userid_proceed", "newgame", "newgame_text", "options", "options_text"})
        if (!buttons.get(control)) throw std::invalid_argument("Login actions require registered controls");
    _state = std::make_shared<State>(data, catalogs, locale, buttons, messages);
    const std::weak_ptr<State> weak = _state;
    for (std::size_t i = 0; i < controls.size(); ++i) {
        const auto callback = [weak, i](Button &) { if (const auto state = weak.lock()) state->activate(i); };
        buttons.get(controls[i])->on(PointerAction::Up, callback);
        if (i) buttons.get(std::string(controls[i]) + "_text")->on(PointerAction::Up, callback);
    }
}
LoginActions::~LoginActions() { cancel(); }
void LoginActions::cancel() {
    _state->cancelled = true; _state->pending.reset(); _state->error.reset();
}
std::optional<LoginRequest> LoginActions::takeRequest() { return std::exchange(_state->pending, {}); }
std::optional<LoginActionError> LoginActions::takeError() { return std::exchange(_state->error, {}); }
void LoginActions::reportUnavailable(const LoginRequest &request, std::uint32_t now) {
    if (_state->cancelled) return;
    if (request.destination == LoginDestination::Options) {
        _state->messages->showError(_state->unavailableTitle, _state->unavailableBody, now); return;
    }
    if (request.destination == LoginDestination::Load) throw std::invalid_argument("Load requests require the profile loading consumer");
    throw std::invalid_argument("New User requests require frontend screen replacement");
}

} // namespace HackerElite
