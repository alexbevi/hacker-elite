// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/notification_pane.h"
#include "app/view_audio.h"
#include "app/view_text.h"
#include "i18n/text_buffer.h"
#include <algorithm>

namespace HackerElite {
NotificationPane::NotificationPane(SDL_Renderer &renderer, const CatalogLoginData &shared, const ContentSet &content,
                                   ButtonManager &buttons, MessageBox &messages, GameSession &session,
                                   NotificationIdentity entry, std::uint32_t now, std::string_view operation,
                                   ScriptCancellation cancellation)
    : _shared(shared), _buttons(buttons), _messages(messages), _session(session), _entry(entry),
      _cancellation(std::move(cancellation)), _revision(session.revision()), _now(now) {
    std::vector<ScriptHostFunction> openBindings{
        {"named_fields", {}, ScriptKind::Nil, [this](auto) -> ScriptValue {
            if (std::exchange(_namedFields, true)) throw std::runtime_error("Duplicate notification field declaration");
            return {};
        }},
        {"compose_reply", {}, ScriptKind::Nil, [this](auto) -> ScriptValue {
            if (std::exchange(_composeReply, true)) throw std::runtime_error("Duplicate reply composition declaration");
            return {};
        }}
    };
    _form = std::make_shared<GameEntry::Form>(content, operation, "", "Notification", "form", "",
                                               std::move(openBindings));
    _view = std::make_unique<ViewList>(renderer, ViewSource(shared, _form->content), buttons, messages, _form->target,
        [this, form = std::weak_ptr(_form)](const auto &action, int) {
            if (form.lock() && !_messages.visible()) activate(action);
        });
    const auto *state = session.state();
    if (state) _agent = state->profile.registration.name;
    if (!current()) throw std::runtime_error("Notification requires a current session entry");
    state->validate(_form->content);
    if (isMission()) compose(state->missions.at(entry.index));
    else compose(state->messages.at(entry.index));
}

std::unique_ptr<NotificationPane> NotificationPane::prepareReload(SDL_Renderer &renderer,
                                                                const CatalogLoginData &shared,
                                                                const ContentSet &content, std::uint32_t now) const {
    if (!current() || _close || _pending || _abandon || _delete)
        throw std::runtime_error("Notification document is changing");
    auto next = std::make_unique<NotificationPane>(renderer, shared, content, _buttons, _messages, _session, _entry,
                                                   now, _form->operation, _cancellation);
    next->_lastPoll = _lastPoll;
    if (_alternateShown) {
        if (!next->_alternate) throw std::runtime_error("Replacement omits the active alternate caption");
        next->_view->publishCaption(std::move(*next->_alternate));
        next->_alternate.reset();
        next->_alternateShown = true;
    }
    next->draw();
    return next;
}

bool NotificationPane::live() const {
    const auto *state = _session.state();
    return _form && !(_cancellation && _cancellation->load()) && state && state->bootComplete &&
           _session.revision() == _revision && state->profile.registration.name == _agent;
}

bool NotificationPane::current() const {
    if (!live()) return false;
    const auto matches = [this](const auto &entries) {
        return _entry.index < entries.size() && entries[_entry.index].id == _entry.id;
    };
    return isMission() ? matches(_session.state()->missions) : matches(_session.state()->messages);
}

bool NotificationPane::registered() const {
    return std::ranges::all_of(_view->registrations(), [this](const auto &b) { return _buttons.contains(b); });
}

std::string NotificationPane::text(const SessionText &value) const {
    return formatSessionText(_form->content, _shared.locale, value);
}

std::string NotificationPane::hostName(const std::string &address) const {
    const auto *host = _session.state()->findHost(address);
    if (!host) throw std::runtime_error("Notification host is missing");
    return text(host->name);
}

ScriptHostFunction NotificationPane::fieldText(const SessionMission &mission) const {
    return {"field_text", {ScriptKind::String}, ScriptKind::String, [this, &mission](auto a) -> ScriptValue {
        const auto &field = ViewArguments::string(a[0]);
        if (field == "employer") return text(mission.employer);
        if (field == "description") return text(mission.description);
        if (field == "details") return text(mission.details);
        throw std::runtime_error("Unknown mission text field");
    }};
}

ScriptHostFunction NotificationPane::fieldText(const SessionMessage &message) const {
    return {"field_text", {ScriptKind::String}, ScriptKind::String, [this, &message](auto a) -> ScriptValue {
        const auto &field = ViewArguments::string(a[0]);
        if (field == "from") return text(message.from);
        if (field == "subject") return text(message.subject);
        if (field == "body") return text(message.body);
        if (field == "attachment") return message.attachment ? message.attachment->title : std::string{};
        throw std::runtime_error("Unknown message text field");
    }};
}

void NotificationPane::compose(const SessionMission &mission) {
    using enum ScriptKind;
    using namespace ViewArguments;
    ViewList::Model model{int(mission.links.size()), false, false, {}, {}};
    if (_namedFields) {
        model.bindings.push_back(fieldText(mission));
        model.number = [&](int index, std::string_view field) -> std::int64_t {
            if (!index && field == "payment") return mission.payment;
            throw std::runtime_error("Unknown mission number field");
        };
    } else {
        model.extra = {text(mission.employer), std::int64_t(mission.payment), text(mission.description),
                       text(mission.details)};
    }
    model.value = [&](int index, std::string_view field, int) {
        if (field != "link") throw std::runtime_error("Unknown mission item");
        return hostName(mission.links.at(index - 1));
    };
    model.bindings.push_back({"claim_template", {String, String, String}, Nil, [&](auto a) -> ScriptValue {
        if (_reply) throw std::runtime_error("Duplicate claim template");
        _reply = Reply{string(a[0]), string(a[1]), string(a[2]), {}};
        return {};
    }});
    model.bindings.push_back({"alternate_caption", {String}, Nil, [&](auto a) -> ScriptValue {
        if (_alternate) throw std::runtime_error("Duplicate alternate caption");
        _alternate = _view->alternateCaption(string(a[0]));
        return {};
    }});
    compose(model);
}

void NotificationPane::compose(const SessionMessage &message) {
    using enum ScriptKind;
    using namespace ViewArguments;
    _sender = message.sender;
    ViewList::Model model{int(std::max(message.links.size(), message.codes.size())), false, false, {}, {}};
    if (_namedFields) {
        model.bindings.push_back(fieldText(message));
    } else {
        model.extra = {text(message.from), text(message.subject), text(message.body),
                       message.attachment ? message.attachment->title : std::string{},
                       std::int64_t(message.links.size()), std::int64_t(message.codes.size())};
    }
    model.number = [&](int index, std::string_view field) -> std::int64_t {
        if (!index) {
            if (field == "date") return message.date;
            if (_namedFields && field == "links") return message.links.size();
            if (_namedFields && field == "codes") return message.codes.size();
        }
        throw std::runtime_error("Unknown message number field");
    };
    model.value = [&](int index, std::string_view field, int) {
        if (field == "address") return message.codes.at(index - 1).address;
        if (field == "code") return message.codes.at(index - 1).value;
        if (field != "link" && field != "host") throw std::runtime_error("Unknown message item");
        const auto &address = field == "link" ? message.links.at(index - 1) : message.codes.at(index - 1).address;
        return hostName(address);
    };
    model.bindings.push_back({"reply_template", {String, String, String, String}, Nil, [&](auto a) -> ScriptValue {
        if (_reply || _composeReply) throw std::runtime_error("Duplicate reply composition");
        _reply = Reply{string(a[0]), string(a[1]), string(a[2]), string(a[3])};
        return {};
    }});
    compose(model);
}

void NotificationPane::compose(ViewList::Model &model) {
    using enum ScriptKind;
    using namespace ViewArguments;
    model.layout = ViewList::Layout::Form;
    model.scrollable = true;
    model.bindings.push_back(ViewAudio::cue("close_sound", _closeSound));
    model.bindings.push_back({"poll", {Integer, Boolean}, Nil, [&](auto a) -> ScriptValue {
        if (_interval) throw std::runtime_error("Duplicate polling interval");
        _interval = number(a[0], 1, 86400);
        _pollPaused = std::get<bool>(a[1]);
        return {};
    }});
    model.accept = [this] {
        if (!current()) throw std::runtime_error("Notification preparation was cancelled");
    };
    _view->compose(_form->page, "", model, _now);
}

void NotificationPane::composeReply(MailPrefill &fields, ScriptHostFunction readField) const {
    using enum ScriptKind;
    bool submitted = false;
    const std::array<ScriptValue, 2> args{_form->page, std::string("reply")};
    auto result = composeViewText(*_form, _shared.locale, args, {
        std::move(readField),
        {"reply_text", {String, String}, Nil, [&](auto values) -> ScriptValue {
            if (std::exchange(submitted, true)) throw std::runtime_error("Duplicate reply text");
            fields.subject = ViewArguments::string(values[0]);
            fields.body = ViewArguments::string(values[1]);
            return {};
        }}
    });
    if (!submitted || result != "reply") throw std::runtime_error("Incomplete reply composition");
}

void NotificationPane::reply() {
    if (!current() || (!_reply && !_composeReply)) throw std::runtime_error("Invalid notification reply");
    const auto &content = _form->content;
    const auto &state = *_session.state();
    const auto *mission = isMission() ? &state.missions.at(_entry.index) : nullptr;
    MailPrefill fields;
    if (mission) {
        fields.to = mission->contact;
        fields.claims.push_back({mission->id, text(mission->description)});
    } else {
        if (_sender.empty()) throw std::runtime_error("Invalid mail sender");
        fields.to = _sender;
    }
    if (_composeReply) {
        composeReply(fields, mission ? fieldText(*mission) : fieldText(state.messages.at(_entry.index)));
    } else {
        const auto &value = mission ? fields.claims.front().description : _reply->value;
        fields.subject = content.viewText(_form->target, _shared.locale, _reply->subject).message.text;
        fields.body = content.viewText(_form->target, _shared.locale, _reply->body,
                                       {{_reply->argument, value}}).message.text;
    }
    for (const auto *field : {&fields.to, &fields.subject, &fields.body}) {
        if (field->size() > 65536) throw std::runtime_error("Mail reply exceeds its text limit");
        TextBuffer checked(_shared.data, *field);
    }
    _pending = std::move(fields);
}

void NotificationPane::activate(const std::string &action) {
    if (!live() || _failed || _close || _pending || _abandon || _delete) return;
    try {
        if (!registered()) throw std::runtime_error("Notification registrations changed");
        const bool flag = isMission() ? _alternateShown : !_sender.empty();
        const auto command = _form->dispatch({"action", action}, current(), false, flag).command;
        if (!command) return;
        if (!command->argument.empty()) throw std::runtime_error("Unexpected notification argument");
        if (command->name == "close") {
            _close = true;
            return;
        }
        if (action == "poll") throw std::runtime_error("A reader poll can only close the pane");
        if (command->name == "reply") reply();
        else if (command->name == "alternate" && _alternate && current()) {
            _view->publishCaption(std::move(*_alternate));
            _alternate.reset();
            _alternateShown = true;
        } else if (command->name == "abandon" && isMission() && current()) {
            _abandon = true;
        } else if (command->name == "delete" && !isMission()) {
            _delete = true;
        } else if (command->name == "missing-sender" && !isMission() && _sender.empty()) {
            _error = "This message has no stored sender identity";
            _view->showError("hacker-elite:ui.action.failed.title", "hacker-elite:ui.action.failed.body", _now);
        } else throw std::runtime_error("Invalid notification command");
    } catch (const std::exception &why) {
        fail(why);
    }
}

void NotificationPane::fail(const std::exception &why) {
    _failed = true;
    _error = why.what();
    _view->showError("hacker-elite:ui.action.failed.title", "hacker-elite:ui.action.failed.body", _now);
}

void NotificationPane::update(std::uint32_t now) {
    _now = now;
    if (!live()) return cancel();
    if (_failed || _close || _pending || _abandon || _delete) return;
    try {
        if (!registered()) throw std::runtime_error("Notification registrations changed");
        _view->update(now);
        const auto seconds = now / 1000;
        const bool due = !_lastPoll || seconds - *_lastPoll >= _interval;
        if (_interval && due && (_pollPaused || _session.state()->speed)) {
            _lastPoll = seconds;
            activate("poll");
        }
    } catch (const std::exception &why) {
        fail(why);
    }
}

void NotificationPane::event(const SDL_Event &event) {
    if (live() && ((!_failed && !_messages.visible()) || event.type == SDL_EVENT_MOUSE_BUTTON_UP ||
                   event.type == SDL_EVENT_WINDOW_FOCUS_LOST))
        _view->event(event);
}

void NotificationPane::draw() {
    if (live() && registered()) _view->draw();
}

std::optional<NotificationIdentity> NotificationPane::takeAbandonRequest() {
    if (!_abandon || _messages.visible()) return {};
    _abandon = false;
    if (current()) return _entry;
    _close = live();
    return {};
}

std::optional<MailReplyRequest> NotificationPane::takeReplyRequest() {
    if (!_pending || _messages.visible()) return {};
    if (!current()) {
        _pending.reset();
        _close = live();
        return {};
    }
    auto fields = std::exchange(_pending, {});
    return MailReplyRequest{_entry, std::move(*fields)};
}

std::optional<LocalPane::Command> NotificationPane::takeCommand() {
    if (_messages.visible()) return {};
    if (std::exchange(_delete, false) && live()) return DeleteMessage{_entry, _revision};
    if (auto entry = takeAbandonRequest()) return AbandonMission{*entry};
    if (auto reply = takeReplyRequest()) return std::move(*reply);
    if (takeCloseRequest()) return Close{};
    return {};
}

std::vector<std::shared_ptr<Button>> NotificationPane::registrations() const {
    return _view ? _view->registrations() : std::vector<std::shared_ptr<Button>>{};
}

void NotificationPane::cancel() {
    _abandon = false;
    _delete = false;
    _form.reset();
    _view.reset();
    _pending.reset();
}
}
