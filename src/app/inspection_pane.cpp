// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/inspection_pane.h"
#include "game/session_state.h"
#include "app/view_audio.h"
#include "app/view_form.h"
#include <algorithm>
#include <utility>

namespace HackerElite {
namespace {
std::span<const GatewayPoint> slots(const GatewayDefinition &definition, std::string_view kind) {
    if (kind == "cpu") return definition.cpus;
    if (kind == "memory") return definition.memory;
    if (kind == "security") return definition.security;
    if (kind == "modem") return {&definition.modem, 1};
    if (kind == "power") return {&definition.power, 1};
    throw std::runtime_error("Unknown gateway slot type");
}

void bindHardware(const InspectionPane::Hardware &hardware, ViewForm::Model &model,
                  std::vector<ScriptHostFunction> &bindings) {
    using enum ScriptKind;
    const auto &gateway = hardware.gateway;
    const auto &definition = hardware.definition;
    if (definition.bandwidth < 1 || gateway.definition != definition.name)
        throw std::runtime_error("Hardware requires the selected gateway definition");
    model.numbers = {{"modem", gateway.modem}, {"bandwidth", definition.bandwidth}, {"memory", gateway.memory},
                     {"cpu_count", gateway.cpus.size()}, {"devices_count", gateway.security.size()},
                     {"upgrades_count", gateway.upgrades.size()}};
    bindings.push_back({"cpu", {Integer}, Integer, [&gateway](auto args) {
        const auto index = ViewArguments::number(args[0], 1, static_cast<int>(gateway.cpus.size()));
        return std::int64_t(gateway.cpus[index - 1]);
    }});
    bindings.push_back({"equipment", {String, Integer}, String, [&gateway](auto args) {
        const auto &kind = ViewArguments::string(args[0]);
        if (kind != "devices" && kind != "upgrades") throw std::runtime_error("Unknown equipment list");
        const auto &items = kind == "devices" ? gateway.security : gateway.upgrades;
        return items[ViewArguments::number(args[1], 1, static_cast<int>(items.size())) - 1];
    }});
    if (hardware.display != InspectionPane::Display::Layout) return;
    if (definition.width < 1 || definition.height < 1)
        throw std::runtime_error("Gateway diagram requires positive dimensions");
    model.operation = "overlay.gateway";
    model.diagram = definition.layoutPath();
    model.numbers.insert({{"width", definition.width}, {"height", definition.height},
                          {"cpu_slots", definition.cpus.size()}, {"memory_slots", definition.memory.size()},
                          {"security_slots", definition.security.size()}});
    bindings.push_back({"slot", {String, Integer, String}, Integer, [&definition](auto args) -> ScriptValue {
        const auto points = slots(definition, ViewArguments::string(args[0]));
        const auto &point = points[ViewArguments::number(args[1], 1, static_cast<int>(points.size())) - 1];
        const auto &axis = ViewArguments::string(args[2]);
        if (axis == "x") return std::int64_t(point.x);
        if (axis == "y") return std::int64_t(point.y);
        throw std::runtime_error("Unknown slot axis");
    }});
}
} // namespace

InspectionPane::InspectionPane(SDL_Renderer &renderer, const CatalogLoginData &shared, const ContentSet &content,
                               ButtonManager &buttons, MessageBox &messages, Source source, IsCurrent current,
                               std::uint32_t now)
    : _renderer(renderer), _shared(shared), _buttons(buttons), _messages(messages), _current(std::move(current)),
      _now(now) {
    if (!_current || !_current()) throw std::runtime_error("Inspection requires a live booted session");
    if (auto *status = std::get_if<HudStatusState>(&source)) {
        _status = std::move(*status);
        _view = compose(content, _status->ratings, _closeSound, now);
    } else {
        _view = compose(content, std::get<Hardware>(source), _closeSound, now);
    }
    if (!_current()) throw std::runtime_error("Inspection cancelled during preparation");
}

InspectionPane::~InspectionPane() { cancel(); }

std::unique_ptr<ViewForm> InspectionPane::compose(const ContentSet &content,
                                                  std::variant<HudStatusRatings, Hardware> source,
                                                  std::optional<PlaySound> &cue, std::uint32_t now) {
    using enum ScriptKind;
    ViewForm::Model model{isStatus() ? std::string(statusOperation) : "pane.hardware", "", {}, {}, now};
    std::vector<ScriptHostFunction> bindings{ViewAudio::cue("close_sound", cue)};
    if (const auto *hardware = std::get_if<Hardware>(&source)) {
        bindHardware(*hardware, model, bindings);
    } else {
        const auto ratings = std::get<HudStatusRatings>(source);
        model.numbers = {{"uplink", ratings.uplinkRating}, {"neuromancer", ratings.neuromancerRating}};
        bindings.push_back({"completed", {Integer}, Boolean, [this](auto args) {
            const auto id = std::get<std::int64_t>(args[0]);
            if (id < 0 || id > UINT32_MAX) throw std::runtime_error("Invalid objective ID");
            return std::ranges::binary_search(_status->completedObjectives, static_cast<std::uint32_t>(id));
        }});
    }
    auto dispatch = [this, canOpen = !isStatus() && model.diagram.empty()](ViewForm::Event event) {
        if (!_view || !_current() || _failed || _request || _messages.visible()) return;
        try {
            if (!registered()) throw std::runtime_error("Inspection registrations changed");
            const auto command = _view->handle(event).command;
            if (!command) return;
            if (!command->argument.empty()) throw std::runtime_error("Unexpected inspection argument");
            if (command->name == "close") _request = Action::Close;
            else if (canOpen && command->name == "layout") _request = Action::Layout;
            else throw std::runtime_error("Invalid inspection command");
        } catch (const std::exception &why) {
            failure(why);
        }
    };
    return std::make_unique<ViewForm>(_renderer, _shared, content, _buttons, _messages, std::move(model),
                                      std::move(dispatch), std::move(bindings));
}

bool InspectionPane::registered() const {
    return _view && std::ranges::all_of(_view->registrations(), [this](const auto &b) { return _buttons.contains(b); });
}

void InspectionPane::preflight(HudStatusRatings ratings) {
    if (!isStatus() || !_view || !_current() || _failed) throw std::runtime_error("Status preview is inactive");
    // Roll back even a successful preview. Status retains its entry snapshot until reopened.
    ButtonManager::Replacement preview(_buttons, _view->registrations());
    std::optional<PlaySound> cue;
    compose(_view->content(), ratings, cue, _now);
}

void InspectionPane::reload(const ContentSet &content, std::uint32_t now) {
    if (!_status || !registered() || !_current()) throw std::runtime_error("Status reload is inactive");
    using Replacement = ButtonManager::Replacement;
    Replacement replacement(_buttons, _view->registrations());
    std::optional<PlaySound> cue;
    auto next = compose(content, _status->ratings, cue, now);
    if (!_current()) throw std::runtime_error("Status cancelled during reload");

    _view = std::move(next);
    _closeSound = std::move(cue);
    _now = now;
    _failed = false;
    replacement.commit(Replacement::Interaction::Retain, Replacement::Placement::PreviousLayer);
}

void InspectionPane::failure(const std::exception &why) {
    _failed = true;
    _request.reset();
    _error = why.what();
    const auto &catalogs = _shared.content->catalogs();
    if (_messages.showError(catalogs.lookup(_shared.locale, "hacker-elite:ui.action.failed.title"),
                            catalogs.lookup(_shared.locale, "hacker-elite:ui.action.failed.body"), _now))
        _dialog = _buttons.get("msgbox_title");
}

void InspectionPane::update(std::uint32_t now) {
    _now = now;
    if (!_view) return;
    if (!_current()) return cancel();
    if (_failed) return;
    try {
        if (!registered()) throw std::runtime_error("Inspection registrations changed");
        _view->update(now);
    } catch (const std::exception &why) {
        failure(why);
    }
}

bool InspectionPane::animating() const {
    return _view && !_failed && _view->animating();
}

void InspectionPane::raise() {
    if (!_view) return;
    for (const auto &control : _view->registrations())
        if (_buttons.contains(control)) _buttons.bringToFront(control->id());
}

void InspectionPane::draw() {
    if (registered() && _current()) _view->draw();
}

std::vector<std::shared_ptr<Button>> InspectionPane::registrations() const {
    if (!_view) return {};
    return _view->registrations();
}

std::optional<InspectionPane::Action> InspectionPane::takeRequest() {
    return _view && _current() ? std::exchange(_request, {}) : std::nullopt;
}
std::optional<std::string> InspectionPane::takeError() { return std::exchange(_error, {}); }

void InspectionPane::cancel() {
    _view.reset();
    if (auto dialog = _dialog.lock(); dialog && _buttons.contains(dialog)) _messages.close();
    _dialog.reset();
}
} // namespace HackerElite
