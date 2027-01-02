// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/public_server_form.h"
#include "game/gateway_locations.h"
#include <algorithm>
#include <array>

namespace HackerElite {
namespace {
PublicServerForm::Role pageRole(std::string_view operation, PublicServerForm::Role role) {
    using enum PublicServerForm::Role;
    if (role != Page) return role;
    if (operation == PublicServerForm::selected) return GatewayExplanation;
    if (operation == PublicServerForm::gateway) return GatewaySelection;
    if (operation == PublicServerForm::registration) return Registration;
    return Page;
}

ViewForm::Model model(const CatalogLoginData &shared, std::string operation, bool onboarding,
                      std::uint32_t now, ViewCanvas::Images *images, PublicServerForm::Role role) {
    ViewForm::Model page{std::move(operation), "", {onboarding}, {}, now, {}, images};
    const auto effectiveRole = pageRole(page.operation, role);
    if (effectiveRole == PublicServerForm::Role::GatewayExplanation ||
        effectiveRole == PublicServerForm::Role::GatewaySelection) {
        if (!onboarding) throw std::runtime_error("Gateway setup requires onboarding");
        if (effectiveRole == PublicServerForm::Role::GatewaySelection) {
            page.extra.emplace_back(shared.defconMap);
            for (const auto &point : resolveGatewayLocations(*shared.content, shared.defconMap))
                page.points.push_back({point.x, point.y});
        }
        return page;
    }
    if (effectiveRole == PublicServerForm::Role::Registration) {
        page.editors = {
            {"name"},
            {.role = "password", .password = true, .retainOnReload = false},
            {.role = "confirmation", .password = true, .retainOnReload = false},
        };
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
    const auto reject = [&](const std::string &reason) {
        form.show(reason, now);
        return std::nullopt;
    };
    if (registered) return reject("registered");

    auto name = bounded(shared.data, form.field("name")->caption, 63);
    auto password = bounded(shared.data, form.field("password")->caption, 32);
    const bool passwordMatches = password == bounded(shared.data, form.field("confirmation")->caption, 32);
    const bool placeholder = name == bounded(shared.data, form.placeholder(), 63);
    const std::array<ScriptValue, 3> facts{placeholder, !password.empty(), passwordMatches};
    using enum ScriptKind;
    bool evaluating = false;
    const auto rule = form.content().activate("hacker-elite:onboarding.draft-admission", {
        {"name_contains_any", {String}, Boolean, [&](auto args) -> ScriptValue {
            if (!evaluating) throw std::logic_error("Registration draft is unavailable");
            return name.find_first_of(std::get<std::string>(args[0])) != std::string::npos;
        }},
        {"name_is", {String}, Boolean, [&](auto args) -> ScriptValue {
            if (!evaluating) throw std::logic_error("Registration draft is unavailable");
            return name == std::get<std::string>(args[0]);
        }},
    });
    evaluating = true;
    const auto reason = std::get<std::string>(rule->invoke("reject", facts));
    if (!reason.empty()) return reject(reason);
    if (password.empty() || !passwordMatches)
        throw std::runtime_error("Registration policy accepted invalid credentials");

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
                                   ViewCanvas::Images *images, std::shared_ptr<const ContentSet> retained, Role role)
    : FormScreen(renderer, shared, content, model(shared, std::move(operation), !host.buttons, now, images, role),
                 shared.assets->theme.color("Background").rgb(), host, std::move(retained)),
      _defconMap(shared.defconMap), _role(pageRole(form.operation(), role)) {}

void PublicServerForm::reload(const ContentSet &content, std::uint32_t now) {
    FormScreen::reload(content, now);
    _submissionFailed = false;
}

bool PublicServerForm::acceptsPage(std::string_view source, std::string_view target) {
    return source != gateway && source != selected && (target != registration || source == membership) &&
           target.starts_with(pagePrefix) && target.size() > pagePrefix.size() && target.size() <= 128 &&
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
        if (_role == Role::GatewayExplanation) {
            if (command->name == "connect") return Connect{command->argument};
            if (command->name == "open") {
                if (command->argument == "gateway.connect") return Connect{command->argument};
                if (command->argument == "login") return Login{};
            }
            throw std::runtime_error("Invalid Gateway explanation destination");
        }
        if (_role == Role::GatewaySelection) {
            if (command->name == "open" && command->argument == "login") return Login{};
            const auto &slot = command->argument;
            if (command->name != "choose" || slot.size() != 1 || slot[0] < '0' || slot[0] > '7')
                throw std::runtime_error("Invalid gateway choice");
            return GatewaySelection{static_cast<unsigned>(slot[0] - '0'), _defconMap};
        }
        if (_role == Role::Registration) {
            if (command->name == "submit" && command->argument.empty() && !_controls.embedded()) {
                if (_submissionFailed) return {};
                return submit(form, _shared, registered, now);
            }
            if (command->name == "feedback") {
                form.show(command->argument, now);
                return {};
            }
        }
        if (_role == Role::Page && form.operation() == membership && command->name == "register")
            return Route{command->argument, Role::Registration};
        if (command->name == "open") {
            const auto &target = command->argument;
            if (target == "login" && !_controls.embedded()) return Login{};
            if (acceptsPage(form.operation(), target)) return Route{target};
        }
        throw std::runtime_error("Invalid public server destination");
    } catch (const std::exception &error) {
        _submissionFailed = true;
        fail(error, now);
        return {};
    }
}
} // namespace HackerElite
