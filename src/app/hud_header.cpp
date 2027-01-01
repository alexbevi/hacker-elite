// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/hud_header.h"
#include "app/game_entry.h"
#include "app/view_arguments.h"
#include "game/game_date_text.h"
#include <array>
#include <utility>
#include <vector>

namespace HackerElite {
struct HudHeader::State : std::enable_shared_from_this<State> {
    GameEntry::Form form;
    ButtonManager &buttons;
    MessageBox &messages;
    SetSpeed setSpeed;
    std::string locale;
    ScriptCancellation cancellation;
    std::unique_ptr<ViewCanvas> view;
    struct CaptionBinding {
        std::size_t control;
        std::string key;
    };
    std::optional<CaptionBinding> date, location;
    bool namedMonth = true;
    std::optional<std::array<std::string, 12>> monthNames;
    struct RefreshFields {
        bool date, location;
    };
    std::array<std::optional<RefreshFields>, 5> refresh;
    std::string title, body, resume;
    struct ErrorDialog {
        CatalogSelection title, body;
    };
    std::optional<ErrorDialog> actionError;
    std::weak_ptr<Button> ownedDialog;
    std::optional<std::string> error;
    std::uint32_t now = 0, lastDate = 0;
    std::string lastLocation;
    bool dispatching = false, failed = false, logoff = false;

    State(ViewSource source, ButtonManager &manager, MessageBox &dialogs, SetSpeed speed,
          ScriptCancellation token, std::uint32_t at)
        : form(source.content, operation, "", "HUD header"), buttons(manager), messages(dialogs),
          setSpeed(std::move(speed)), locale(source.locale), cancellation(std::move(token)), now(at) {}

    void compose(SDL_Renderer &renderer, ViewSource source) {
        using enum ScriptKind;
        using namespace ViewArguments;
        view = std::make_unique<ViewCanvas>(renderer, source, buttons, messages,
            form.target, now, [weak = weak_from_this()](const auto &button, std::string action) {
                button->on(PointerAction::Up, [weak, action = std::move(action)](Button &) {
                    if (auto state = weak.lock()) state->act(action, false);
                });
            });
        auto host = view->bindings();
        const auto bind = [this](auto &field, std::string key) {
            if (field) throw std::runtime_error("Duplicate header caption");
            field = CaptionBinding{view->bindCaption(), std::move(key)};
        };
        host.push_back({"bind_caption", {String}, Nil, [this, bind](auto a) -> ScriptValue {
            const auto &field = string(a[0]);
            if (field == "date") bind(date, "hacker-elite:calendar.long");
            else if (field == "location") bind(location, "");
            else throw std::runtime_error("Invalid header field");
            return {};
        }});
        host.push_back({"date_caption", {String, Boolean}, Nil, [this, bind](auto args) -> ScriptValue {
            bind(date, string(args[0]));
            namedMonth = std::get<bool>(args[1]);
            return {};
        }});
        host.push_back({"date_months", std::vector<ScriptKind>(12, String), Nil, [this](auto args) -> ScriptValue {
            if (monthNames) throw std::runtime_error("Duplicate HUD month labels");
            auto &names = monthNames.emplace();
            for (std::size_t i = 0; i < names.size(); ++i)
                names[i] = form.content.viewText(form.target, locale, string(args[i])).message.text;
            return {};
        }});
        host.push_back({"location_caption", {String}, Nil, [this, bind](auto args) -> ScriptValue {
            if (string(args[0]).empty()) throw std::runtime_error("Expected a location caption key");
            bind(location, string(args[0]));
            return {};
        }});
        host.push_back({"pressed_when", {Integer}, Nil, [this](auto a) -> ScriptValue {
            view->pressWhen(number(a[0], 0, 4));
            return {};
        }});
        host.push_back({"refresh_fields", {Integer, Boolean, Boolean}, Nil, [this](auto args) -> ScriptValue {
            auto &fields = refresh[number(args[0], 0, refresh.size() - 1)];
            if (fields) throw std::runtime_error("Duplicate HUD refresh policy for speed");
            fields = RefreshFields{std::get<bool>(args[1]), std::get<bool>(args[2])};
            return {};
        }});
        host.push_back({"dialog", {String, String, String}, Nil, [this](auto a) -> ScriptValue {
            if (!resume.empty() || string(a[2]).empty() || string(a[2]).size() > 128)
                throw std::runtime_error("Invalid pause dialog");
            title = string(a[0]);
            body = string(a[1]);
            resume = string(a[2]);
            return {};
        }});
        host.push_back({"action_error", {String, String}, Nil, [this](auto args) -> ScriptValue {
            if (actionError) throw std::runtime_error("Duplicate HUD action error dialog");
            actionError = ErrorDialog{
                form.content.viewText(form.target, locale, string(args[0])),
                form.content.viewText(form.target, locale, string(args[1])),
            };
            return {};
        }});
        const std::array<ScriptValue, 1> args{form.page};
        if (form.content.invokeView(form.target, "compose", args, std::move(host)) != "form" ||
            view->registrations().empty() || resume.empty())
            throw std::runtime_error("Incomplete HUD header");
        if (monthNames && (!date || !namedMonth))
            throw std::runtime_error("HUD month labels require a named-month date caption");
    }

    ViewCanvas::Caption prepareDate(std::uint32_t seconds) const {
        const auto fields = GameDate(seconds).fields();
        const auto args = [&] {
            if (monthNames) return gameDateArguments(fields, monthNames->at(fields.month - 1));
            if (namedMonth)
                return gameDateArguments(fields, formatGameMonth(form.content.catalogs(), locale, fields.month).message.text);
            return gameDateArguments(fields);
        }();
        return view->prepareCaption(date->control, form.content.viewText(form.target, locale, date->key, args));
    }

    bool stopped() const { return !view || (cancellation && cancellation->load()); }

    void closeOwned() {
        if (auto control = ownedDialog.lock(); control && buttons.contains(control)) messages.close();
        ownedDialog.reset();
    }

    bool showPause(std::uint32_t at) {
        const auto respond = [weak = weak_from_this()] {
            if (auto state = weak.lock()) state->act(state->resume, true);
        };
        if (stopped() || !messages.show(form.content.viewText(form.target, locale, title),
                                         form.content.viewText(form.target, locale, body), at, respond))
            return false;
        auto control = buttons.get("msgbox_title");
        ownedDialog = control;
        try {
            control->on(PointerAction::Up, [respond](Button &) { respond(); });
        } catch (...) {
            closeOwned();
            throw;
        }
        return true;
    }

    void act(const std::string &action, bool responding) {
        if (stopped() || failed || (messages.visible() && !responding)) return;
        if (dispatching) throw std::logic_error("HUD callback is already running");
        dispatching = true;
        struct Reset {
            bool &flag;
            ~Reset() { flag = false; }
        } reset{dispatching};
        try {
            const auto command = form.dispatch({"action", action}, responding).command;
            if (!command || stopped()) return;
            const auto &arg = command->argument;
            if (command->name == "logoff" && arg.empty() && !responding) {
                logoff = true;
                return;
            }
            unsigned speed = 0;
            if (command->name == "pause" && !responding) {
                if (arg.empty() || arg == "dialog") {
                    if (!showPause(now)) return;
                } else if (arg != "silent") {
                    throw std::runtime_error("Invalid pause presentation");
                }
            } else if (command->name == "speed" && arg.size() == 1 && arg[0] >= '1' && arg[0] <= '4') {
                speed = unsigned(arg[0] - '0');
            } else throw std::runtime_error("Invalid header action");
            if (responding) closeOwned();
            setSpeed(speed);
            if (!stopped()) view->select(speed);
        } catch (const std::exception &failure) {
            if (stopped()) return;
            failed = true;
            error = failure.what();
            closeOwned();
            if (actionError) view->showError(actionError->title, actionError->body, now);
            else view->showError("hacker-elite:ui.action.failed.title", "hacker-elite:ui.action.failed.body", now);
        }
    }
};

HudHeader::HudHeader(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons,
                     MessageBox &messages, SetSpeed setSpeed, const HudHeaderState &initial,
                     ScriptCancellation cancellation)
    : HudHeader(renderer, ViewSource(shared, *shared.content), buttons, messages, std::move(setSpeed), initial,
                std::move(cancellation), 0) {}

HudHeader::HudHeader(SDL_Renderer &renderer, ViewSource source, ButtonManager &buttons, MessageBox &messages,
                     SetSpeed setSpeed, const HudHeaderState &initial, ScriptCancellation cancellation, std::uint32_t now)
    : _state(std::make_shared<State>(source, buttons, messages, std::move(setSpeed), std::move(cancellation), now)) {
    _state->compose(renderer, source);
    update(now, initial);
}

std::span<const std::shared_ptr<Button>> HudHeader::registrations() const { return _state->view->registrations(); }

void HudHeader::reload(SDL_Renderer &renderer, ViewSource source, const HudHeaderState &published, std::uint32_t now) {
    using Replacement = ButtonManager::Replacement;
    auto &current = *_state;
    Replacement replacement(current.buttons, registrations());
    HudHeader next(renderer, source, current.buttons, current.messages, current.setSpeed, published,
                   current.cancellation, now);
    _state.swap(next._state);
    replacement.commit(Replacement::Interaction::Retain, Replacement::Placement::PreviousLayer);
}

HudHeader::~HudHeader() { cancel(); }
void HudHeader::cancel() {
    _state->logoff = false;
    _state->closeOwned();
    _state->view.reset();
}
void HudHeader::setEventTime(std::uint32_t now) noexcept { _state->now = now; }
void HudHeader::restore(std::uint32_t now, unsigned speed) {
    auto &state = *_state;
    const auto action = GameEntry::handle(state.form.content, state.form.operation, {"restore", std::to_string(speed)}, false);
    if (action.empty()) return;
    if (action != "dialog") throw std::runtime_error("Invalid HUD restore action");
    state.showPause(now);
}
void HudHeader::event(SDL_Renderer &renderer, const SDL_Event &event, std::uint32_t now) {
    if (!_state->stopped()) {
        _state->now = now;
        _state->buttons.event(renderer, event);
    }
}
void HudHeader::update(std::uint32_t now, const HudHeaderState &published) {
    auto &state = *_state;
    if (state.stopped()) return;
    state.now = now;
    if (published.speed >= state.refresh.size())
        throw std::runtime_error("HUD requires a supported session speed");
    const bool running = published.speed != 0;
    auto fields = state.refresh[published.speed].value_or(State::RefreshFields{running, running});
    if (!state.lastDate) fields = {true, true};

    std::optional<ViewCanvas::Caption> date;
    if (fields.date) {
        if (!published.date) throw std::runtime_error("HUD date is unavailable");
        if (state.date && published.date != state.lastDate)
            date = state.prepareDate(published.date);
    }
    std::optional<LocationPresentation> location;
    if (fields.location) {
        if (published.location.empty()) throw std::runtime_error("HUD location is unavailable");
        if (published.location != state.lastLocation) location = prepareLocation(published.location);
    }

    if (date) state.view->publishCaption(std::move(*date));
    if (location) publishLocation(std::move(*location));
    if (fields.date) state.lastDate = published.date;
    state.view->select(published.speed);
}
bool HudHeader::takeLogoffRequest() { return std::exchange(_state->logoff, false) && !_state->stopped(); }
std::optional<std::string> HudHeader::takeError() { return std::exchange(_state->error, {}); }
HudHeader::LocationPresentation HudHeader::prepareLocation(std::string_view location) const {
    if (_state->stopped() || _state->failed || location.empty())
        throw std::runtime_error("HUD location is unavailable");
    LocationPresentation value{std::string(location), {}};
    if (const auto &field = _state->location) {
        const auto &state = *_state;
        auto text = field->key.empty()
            ? CatalogSelection{{value.address, state.locale, false}, "hacker-elite", "hacker-elite"}
            : state.form.content.viewText(state.form.target, state.locale, field->key, {{"address", value.address}});
        value.caption = state.view->prepareCaption(field->control, text);
    }
    return value;
}
void HudHeader::publishLocation(LocationPresentation value) noexcept {
    if (value.caption) _state->view->publishCaption(std::move(*value.caption));
    _state->lastLocation = std::move(value.address);
}
void HudHeader::draw() {
    if (!_state->stopped()) _state->view->draw();
}
} // namespace HackerElite
