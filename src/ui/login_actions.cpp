// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/login_actions.h"
#include "app/game_entry.h"
#include "i18n/text_buffer.h"

#include <set>
#include <utility>

namespace HackerElite {

struct LoginActions::State {
    IcuData data;
    const ContentSet &content;
    std::string target;
    LoginControls &controls;
    CatalogSelection failureTitle, failureBody;
    std::set<std::string> failed;
    std::optional<LoginRequest> pending;
    std::optional<std::string> error;
    bool cancelled = false;

    State(const IcuData &data, const ContentSet &content, std::string_view locale,
          const CatalogLogin &scene, LoginControls &controls)
        : data(data), content(content), target(scene.target()), controls(controls),
          failureTitle(content.catalogs().lookup(locale, "hacker-elite:ui.action.failed.title")),
          failureBody(content.catalogs().lookup(locale, "hacker-elite:ui.action.failed.body")) {}

    LoginRequest request(std::string_view destination) const {
        if (destination == "exit") return {LoginDestination::Exit, {}};
        if (destination == "options") return {LoginDestination::Options, {}};
        if (destination == "new-user") return {LoginDestination::NewUser, {}};
        if (destination != "restore") throw std::invalid_argument("Unknown login destination");
        const auto field = controls.buttons.get("userid_name");
        if (!field) throw std::runtime_error("Restore requires the Name control");
        const TextBuffer valid(data, field->caption);
        return {LoginDestination::Load, field->caption};
    }

    void activate(const std::string &action) {
        if (cancelled || failed.contains(action)) return;
        if (pending && pending->destination == LoginDestination::Exit)
            throw std::logic_error("Exit has already been requested");
        try {
            const auto event = GameEntry::handle(content, "login", {"action", action}, false);
            if (event.empty()) return;
            const std::array<ScriptValue, 2> args{std::string("ready"), event};
            const auto result = handleView(content, target, args);
            if (!result.state.empty() && result.state != "ready")
                throw std::invalid_argument("Unexpected login state");
            if (!result.command) return;
            auto next = request(result.command->name);
            const auto &effect = result.command->argument;
            if (!effect.empty() && effect != "clear-tooltip")
                throw std::invalid_argument("Unknown login effect");
            if (effect == "clear-tooltip")
                controls.buttons.requestTooltip(" ", static_cast<std::uint32_t>(SDL_GetTicks()));
            pending = std::move(next);
        } catch (const std::exception &failure) {
            failed.insert(action);
            error = failure.what();
            controls.messages.showError(failureTitle, failureBody, static_cast<std::uint32_t>(SDL_GetTicks()));
        }
    }
};

LoginActions::LoginActions(const IcuData &data, const ContentSet &content, std::string_view locale,
                           const CatalogLogin &scene, LoginControls &controls)
    : _state(std::make_shared<State>(data, content, locale, scene, controls)) {
    const std::weak_ptr<State> weak = _state;
    std::vector<std::pair<std::shared_ptr<Button>, Button::PreparedCallback>> bindings;
    for (const auto &area : scene.areas()) {
        if (area.action.empty()) continue;
        auto button = controls.buttons.get(area.id);
        if (!button) throw std::invalid_argument("Missing login action control");
        auto callback = Button::prepareCallback(PointerAction::Up, [weak, action = area.action](Button &) {
            if (const auto state = weak.lock()) state->activate(action);
        });
        bindings.emplace_back(std::move(button), std::move(callback));
    }
    for (auto &[button, callback] : bindings)
        button->publishCallback(std::move(callback));
}

LoginActions::~LoginActions() { cancel(); }
void LoginActions::cancel() {
    _state->cancelled = true;
    _state->pending.reset();
    _state->error.reset();
}
std::optional<LoginRequest> LoginActions::takeRequest() { return std::exchange(_state->pending, {}); }
std::optional<std::string> LoginActions::takeError() { return std::exchange(_state->error, {}); }

} // namespace HackerElite
