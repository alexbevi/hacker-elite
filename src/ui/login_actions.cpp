// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/login_actions.h"
#include "i18n/text_buffer.h"

#include <algorithm>
#include <iterator>
#include <set>
#include <utility>

namespace HackerElite {

struct LoginActions::State : std::enable_shared_from_this<State> {
    IcuData data;
    const CatalogLogin &scene;
    LoginControls &controls;
    std::optional<LoginProfiles> profiles;
    std::weak_ptr<Button> name, dialog;
    std::optional<RetirementResult> retirement;
    CatalogSelection failureTitle, failureBody;
    std::set<std::string> failed;
    std::optional<LoginRequest> pending;
    std::optional<std::string> error;
    bool cancelled = false;

    State(const IcuData &data, const ContentSet &content, std::string_view locale,
          const CatalogLogin &scene, LoginControls &controls, std::optional<LoginProfiles> profiles)
        : data(data), scene(scene), controls(controls), profiles(profiles), name(controls.buttons.get("userid_name")),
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

    void fail(const std::string &action, const std::exception &failure) {
        failed.insert(action);
        error = failure.what();
        controls.messages.showError(failureTitle, failureBody, static_cast<std::uint32_t>(SDL_GetTicks()));
    }

    bool closeDialog() {
        if (!controls.buttons.contains(dialog.lock())) return false;
        dialog.reset();
        controls.messages.close();
        return true;
    }

    void confirm(const std::string &action) {
        if (cancelled || !controls.messages.visible() || !closeDialog() || failed.contains(action)) return;
        const auto field = name.lock();
        if (!controls.buttons.contains(field) || field->caption.empty()) return;
        try {
            const TextBuffer current(data, field->caption);
            retirement = profiles->storage->retire(current.text());
            profiles->roster.refresh(profiles->directory->list());
        } catch (const std::exception &failure) {
            fail(action, failure);
        }
    }

    bool listed(const std::string &prefix) const {
        if (prefix.empty() || !profiles || !profiles->directory) return false;
        const auto listing = profiles->directory->list();
        if (listing.error) throw std::runtime_error("Retirement roster scan failed");
        return std::ranges::any_of(listing.entries, [&](const auto &entry) { return entry.name == prefix; });
    }

    void prompt(const std::string &action, int bytes) {
        const auto event = scene.mapAction(action);
        const auto field = name.lock();
        if (event.empty() || !controls.buttons.contains(field)) return;
        const TextBuffer valid(data, field->caption);
        const auto end = std::ranges::upper_bound(valid.byteOffsets(), static_cast<std::size_t>(bytes));
        const auto prefix = valid.text().substr(0, *std::prev(end));
        const bool available = profiles && profiles->directory && profiles->storage;
        const auto box = scene.profilePrompt(event, prefix, listed(prefix), available);
        if (!box) return;
        if (box->confirm && bytes < CatalogLogin::profilePromptLimit && prefix != valid.text())
            throw std::invalid_argument("A shortened profile name cannot authorize retirement");

        const auto now = static_cast<std::uint32_t>(SDL_GetTicks());
        const auto yes = [weak = weak_from_this(), action] {
            if (const auto state = weak.lock()) state->confirm(action);
        };
        const bool opened = box->confirm
            ? controls.messages.showYesNo(box->title, box->body, now, yes)
            : controls.messages.showError(box->title, box->body, now);
        if (!opened) throw std::runtime_error("Profile dialog is already visible");
        dialog = controls.buttons.get("msgbox_title");
    }

    void activate(const std::string &action, int profileBytes = 0) {
        if (action.empty() || cancelled || failed.contains(action)) return;
        if (pending && pending->destination == LoginDestination::Exit)
            throw std::logic_error("Exit has already been requested");
        try {
            if (profileBytes) return prompt(action, profileBytes);
            auto command = scene.dispatch(action);
            if (!command) return;
            if (command->name == "open") {
                pending = LoginRequest{LoginDestination::OpenForm, {}, std::move(command->argument)};
                return;
            }
            auto next = request(command->name);
            const auto &effect = command->argument;
            if (!effect.empty() && effect != "clear-tooltip")
                throw std::invalid_argument("Unknown login effect");
            if (effect == "clear-tooltip")
                controls.buttons.requestTooltip(" ", static_cast<std::uint32_t>(SDL_GetTicks()));
            pending = std::move(next);
        } catch (const std::exception &failure) {
            fail(action, failure);
        }
    }
};

LoginActions::LoginActions(const IcuData &data, const ContentSet &content, std::string_view locale,
                           const CatalogLogin &scene, LoginControls &controls, std::optional<LoginProfiles> profiles)
    : _state(std::make_shared<State>(data, content, locale, scene, controls, profiles)) {
    const std::weak_ptr<State> weak = _state;
    std::vector<std::pair<std::shared_ptr<Button>, Button::PreparedCallback>> bindings;
    for (const auto &area : scene.areas()) {
        if (area.action.empty()) continue;
        auto button = controls.buttons.get(area.id);
        if (!button) throw std::invalid_argument("Missing login action control");
        auto callback = Button::prepareCallback(PointerAction::Up, [weak, &area](Button &) {
            if (const auto state = weak.lock()) state->activate(area.action, area.profileBytes);
        });
        bindings.emplace_back(std::move(button), std::move(callback));
    }
    for (auto &[button, callback] : bindings)
        button->publishCallback(std::move(callback));
}

LoginActions::~LoginActions() { cancel(); }
void LoginActions::activate(const std::string &action) { _state->activate(action); }
void LoginActions::cancel() {
    _state->cancelled = true;
    _state->closeDialog();
    _state->pending.reset();
    _state->error.reset();
}
std::optional<RetirementResult> LoginActions::takeRetirement() { return std::exchange(_state->retirement, {}); }
std::optional<LoginRequest> LoginActions::takeRequest() { return std::exchange(_state->pending, {}); }
std::optional<std::string> LoginActions::takeError() { return std::exchange(_state->error, {}); }

} // namespace HackerElite
