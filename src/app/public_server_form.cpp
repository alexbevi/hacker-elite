// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/public_server_form.h"
#include "game/gateway_locations.h"
#include <algorithm>

namespace HackerElite {
namespace {
ButtonManager &prepareButtons(PublicServerControls &controls, const CatalogLoginData &shared) {
    if (!controls.embedded())
        controls.buttons().enableTooltips(shared.data, shared.assets->fonts, shared.locale, 768,
                                         !shared.localized && shared.locale == "en");
    return controls.buttons();
}

ViewForm::Model model(const CatalogLoginData &shared, std::string operation, bool onboarding,
                      std::uint32_t now, ViewCanvas::Images *images) {
    ViewForm::Model page{std::move(operation), "", {onboarding}, {}, now, {}, images};
    if (page.operation == PublicServerForm::registration) {
        page.editors = {
            {"name"},
            {.role = "password", .password = true, .retainOnReload = false},
            {.role = "confirmation", .password = true, .retainOnReload = false},
        };
    }
    if (!onboarding && (page.operation == PublicServerForm::gateway || page.operation == PublicServerForm::selected))
        throw std::runtime_error("Gateway setup requires onboarding");
    if (page.operation == PublicServerForm::gateway) {
        page.extra.emplace_back(shared.defconMap);
        for (const auto &point : resolveGatewayLocations(*shared.content, shared.defconMap))
            page.points.push_back({point.x, point.y});
    }
    return page;
}

std::string bounded(const IcuData &data, const std::string &value, std::size_t limit) {
    const TextBuffer text(data, value);
    const auto &offsets = text.byteOffsets();
    return value.substr(0, *std::prev(std::upper_bound(offsets.begin(), offsets.end(), limit)));
}

std::optional<PublicServerForm::Destination> submit(ViewForm &form, const CatalogLoginData &shared,
                                                     bool registered, std::uint32_t now) {
    const auto reject = [&](const char *reason) {
        form.show(reason, now);
        return std::nullopt;
    };
    if (registered) return reject("registered");
    auto name = bounded(shared.data, form.field("name")->caption, 63);
    if (name == bounded(shared.data, form.placeholder(), 63)) return reject("username");
    if (name.find_first_of(R"(:/\?.,"<>|*)") != std::string::npos) return reject("characters");
    if (name == "admin" || name == "readwrite" || name == "readonly") return reject("reserved");

    auto password = bounded(shared.data, form.field("password")->caption, 32);
    if (password.empty()) return reject("password");
    if (password != bounded(shared.data, form.field("confirmation")->caption, 32)) return reject("mismatch");
    if (!shared.profiles) return reject("io");
    switch (shared.profiles->checkNewAgent(name)) {
    case NewAgentStatus::Available: return AgentRegistration{std::move(name), std::move(password)};
    case NewAgentStatus::InvalidName: return reject("invalid-name");
    case NewAgentStatus::Duplicate: return reject("duplicate");
    case NewAgentStatus::Io: return reject("io");
    }
    throw std::logic_error("Unknown profile status");
}
} // namespace

PublicServerForm::PublicServerForm(SDL_Renderer &renderer, const CatalogLoginData &shared, const ContentSet &content,
                                   std::uint32_t now, PublicServerPageHost host, std::string operation,
                                   ViewCanvas::Images *images)
    : _renderer(renderer), _shared(shared), _defconMap(shared.defconMap),
      _controls(shared.data, shared.content->catalogs(), shared.assets->fonts, shared.locale,
                shared.localized, host),
      buttons(prepareButtons(_controls, shared)), messages(_controls.messages()),
      form(renderer, shared, content, buttons, messages, model(shared, std::move(operation), !_controls.embedded(), now, images),
           [this](ViewForm::Event event) { _event = std::move(event); }) {
    if (!_controls.embedded()) {
        _tooltips.emplace(renderer, shared.assets->fonts, shared.assets->theme);
        _dialogs.emplace(renderer, shared.assets->fonts, shared.assets->theme);
    }
}

void PublicServerForm::reload(const ContentSet &content, std::uint32_t now) {
    form.reload(content, now);
    _event.reset();
    _submissionFailed = false;
}

bool PublicServerForm::developmentInput(const SDL_Event &event, SDL_WindowID window, std::uint32_t now,
                                        std::unique_ptr<const ContentSet> &accepted) {
    const auto action = _reload.input(event, window);
    if (action == ViewReload::Action::Discard) return true;
    if (action != ViewReload::Action::Reload || messages.visible()) return false;
    try {
        auto candidate = std::make_unique<const ContentSet>(ContentSet::load(_shared.developmentPacks, &_shared.data));
        if (candidate->sha256() != _shared.content->sha256())
            throw std::runtime_error("Gameplay changed. Relaunch and restore a checkpoint.");
        reload(*candidate, now);
        accepted = std::move(candidate);
        _reload.published();
    } catch (const std::exception &) {
        const auto &catalogs = _shared.content->catalogs();
        messages.showError(catalogs.lookup(_shared.locale, "hacker-elite:ui.action.failed.title"),
                           catalogs.lookup(_shared.locale, "hacker-elite:desktop.reload.failed"), now);
    }
    return true;
}

void PublicServerForm::fail(const std::exception &error, std::uint32_t now) {
    _error = error.what();
    const auto &catalogs = _shared.content->catalogs();
    _controls.showError(catalogs.lookup(_shared.locale, "hacker-elite:ui.action.failed.title"),
                        catalogs.lookup(_shared.locale, "hacker-elite:ui.action.failed.body"), now);
}

bool PublicServerForm::acceptsPage(std::string_view source, std::string_view target) {
    constexpr std::string_view prefix = "public-server.";
    return source != gateway && source != selected && (target != registration || source == membership) &&
           target.starts_with(prefix) && target.size() > prefix.size() && target.size() <= 128 &&
           target.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789.-") == std::string_view::npos;
}

std::optional<PublicServerForm::Destination>
PublicServerForm::takeRequest(bool running, std::uint32_t now, bool registered) {
    auto event = std::exchange(_event, {});
    if (!event) return {};
    try {
        const auto dispatch = [&](const ViewForm::Event &input) {
            return form.handle(input, {running, !_controls.embedded()}).command;
        };
        auto command = dispatch(*event);
        if (command && command->name == "activate" && event->input.kind == "key") {
            const auto &controls = form.registrations();
            const auto button = buttons.get(command->argument);
            if (!button || std::ranges::find(controls, button) == controls.end())
                throw std::runtime_error("Shortcut requires a control on the current form");
            buttons.activate(command->argument);
            auto action = std::exchange(_event, {});
            if (!action) return {};
            command = dispatch(*action);
        }
        if (!command) return {};
        if (form.operation() == registration) {
            if (command->name == "submit" && command->argument.empty() && !_controls.embedded()) {
                if (_submissionFailed) return {};
                return submit(form, _shared, registered, now);
            }
            if (command->name == "feedback") {
                form.show(command->argument, now);
                return {};
            }
        }
        if (command->name == "choose" && form.operation() == gateway) {
            const auto &slot = command->argument;
            if (slot.size() != 1 || slot[0] < '0' || slot[0] > '7')
                throw std::runtime_error("Invalid gateway choice");
            return GatewaySelection{static_cast<unsigned>(slot[0] - '0'), _defconMap};
        }
        if (command->name == "open") {
            const auto &target = command->argument;
            if (target == "login" && !_controls.embedded()) return Login{};
            if (form.operation() == selected && target == "gateway.connect") return Connect{};
            if (acceptsPage(form.operation(), target)) return Route{target};
        }
        throw std::runtime_error("Invalid public server destination");
    } catch (const std::exception &error) {
        _submissionFailed = true;
        fail(error, now);
        return {};
    }
}

void PublicServerForm::update(std::uint32_t now, bool animateButtons) {
    try {
        form.update(now, animateButtons);
    } catch (const std::exception &error) {
        fail(error, now);
    }
    if (!_controls.embedded()) {
        messages.update(now);
        buttons.updateTooltip(now);
    }
}

bool PublicServerForm::animating() const {
    return form.animating() || messages.animating() || buttons.tooltipAnimating();
}

void PublicServerForm::draw() {
    if (_controls.embedded()) return form.draw();
    const auto background = _shared.assets->theme.color("Background").rgb();
    if (!SDL_SetRenderClipRect(&_renderer, nullptr) ||
        !SDL_SetRenderDrawColor(&_renderer, background.r, background.g, background.b, 255) ||
        !SDL_RenderClear(&_renderer))
        throw std::runtime_error(SDL_GetError());
    form.draw();
    _tooltips->draw(buttons);
    _dialogs->draw(messages);
}
} // namespace HackerElite
