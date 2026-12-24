// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/mail_reader.h"
#include "app/view_audio.h"
#include "i18n/text_buffer.h"
#include <algorithm>

namespace HackerElite {
MailReader::MailReader(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons,
                       MessageBox &messages, GameSession &session, NotificationIdentity entry, std::uint32_t now,
                       ScriptCancellation cancellation)
    : _shared(shared), _buttons(buttons), _messages(messages), _session(session), _entry(entry),
      _cancellation(std::move(cancellation)), _revision(session.revision()), _now(now),
      _form(std::make_shared<GameEntry::Form>(*shared.content, "pane.mail", "", "Mail")),
      _view(std::make_unique<ViewList>(renderer, ViewSource(shared, _form->content), buttons, messages, _form->target,
            [this, form = std::weak_ptr(_form)](const auto &action, int) {
                if (form.lock() && !_messages.visible()) activate(action);
            })) {
    const auto *state = session.state();
    if (state) _agent = state->profile.registration.name;
    if (entry.kind != NotificationKind::Message || !current())
        throw std::runtime_error("Mail requires a current message in a booted session");
    state->validate(_form->content);
    const auto &message = state->messages.at(entry.index);
    _sender = message.sender;
    compose(message);
}

bool MailReader::live() const {
    const auto *state = _session.state();
    return _form && !(_cancellation && _cancellation->load()) && state && state->bootComplete &&
           _session.revision() == _revision && state->profile.registration.name == _agent;
}

bool MailReader::current() const {
    return live() && _entry.index < _session.state()->messages.size() &&
           _session.state()->messages[_entry.index].id == _entry.id;
}

bool MailReader::registered() const {
    return std::ranges::all_of(_view->registrations(), [this](const auto &b) { return _buttons.contains(b); });
}

void MailReader::compose(const SessionMessage &message) {
    using enum ScriptKind;
    using namespace ViewArguments;
    const auto text = [&](const SessionText &value) { return formatSessionText(_form->content, _shared.locale, value); };
    ViewList::Model model{int(std::max(message.links.size(), message.codes.size())), false, false, {}, {}};
    model.layout = ViewList::Layout::Form;
    model.scrollable = true;
    model.extra = {text(message.from), text(message.subject), text(message.body),
                   message.attachment ? message.attachment->title : std::string{},
                   std::int64_t(message.links.size()), std::int64_t(message.codes.size())};
    model.number = [&](int index, std::string_view field) -> std::int64_t {
        if (!index && field == "date") return message.date;
        throw std::runtime_error("Unknown message field");
    };
    model.value = [&](int index, std::string_view field, int) {
        if (field == "address") return message.codes.at(index - 1).address;
        if (field == "code") return message.codes.at(index - 1).value;
        if (field != "link" && field != "host") throw std::runtime_error("Unknown message item");
        const auto &address = field == "link" ? message.links.at(index - 1) : message.codes.at(index - 1).address;
        const auto *host = _session.state()->findHost(address);
        if (!host) throw std::runtime_error("Message host is missing");
        return text(host->name);
    };
    model.bindings.push_back(ViewAudio::cue("close_sound", _closeSound));
    model.bindings.push_back({"poll", {Integer, Boolean}, Nil, [&](auto a) -> ScriptValue {
        if (_interval) throw std::runtime_error("Duplicate polling interval");
        _interval = number(a[0], 1, 86400);
        _pollPaused = std::get<bool>(a[1]);
        return {};
    }});
    model.bindings.push_back({"reply_template", {String, String, String, String}, Nil, [&](auto a) -> ScriptValue {
        if (_reply) throw std::runtime_error("Duplicate reply template");
        _reply = Reply{string(a[0]), string(a[1]), {{string(a[2]), string(a[3])}}};
        return {};
    }});
    model.accept = [this] {
        if (!current()) throw std::runtime_error("Mail preparation was cancelled");
    };
    _view->compose(_form->page, "", model, _now);
}

void MailReader::reply() {
    if (!current() || !_reply || _sender.empty()) throw std::runtime_error("Invalid mail reply");
    const auto &content = _form->content;
    MailPrefill fields{_sender, content.viewText(_form->target, _shared.locale, _reply->subject).message.text,
                       content.viewText(_form->target, _shared.locale, _reply->body, _reply->arguments).message.text};
    for (const auto *value : {&fields.to, &fields.subject, &fields.body}) {
        if (value->size() > 65536) throw std::runtime_error("Mail reply exceeds its text limit");
        TextBuffer checked(_shared.data, *value);
    }
    _pending = std::move(fields);
}

void MailReader::activate(const std::string &action) {
    if (!live() || _failed || _close || _pending) return;
    try {
        if (!registered()) throw std::runtime_error("Mail registrations changed");
        const auto command = _form->dispatch({"action", action}, current(), false, !_sender.empty()).command;
        if (!command) return;
        if (!command->argument.empty()) throw std::runtime_error("Unexpected mail argument");
        if (command->name == "close") {
            _close = true;
            return;
        }
        if (action == "poll") throw std::runtime_error("A reader poll can only close the pane");
        if (command->name == "reply") reply();
        else if (command->name == "delete") {
            _session.deleteInboxMessage(_revision, _entry.index, _entry.id);
            _close = true;
        } else if (command->name == "missing-sender" && _sender.empty()) {
            _error = "This message has no stored sender identity";
            _view->showError("hacker-elite:ui.action.failed.title", "hacker-elite:ui.action.failed.body", _now);
        } else throw std::runtime_error("Invalid mail command");
    } catch (const std::exception &why) {
        fail(why);
    }
}

void MailReader::fail(const std::exception &why) {
    _failed = true;
    _error = why.what();
    _view->showError("hacker-elite:ui.action.failed.title", "hacker-elite:ui.action.failed.body", _now);
}

void MailReader::update(std::uint32_t now) {
    _now = now;
    if (!live()) return cancel();
    if (_failed || _close || _pending) return;
    try {
        if (!registered()) throw std::runtime_error("Mail registrations changed");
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

void MailReader::event(const SDL_Event &event) {
    if (live() && ((!_failed && !_messages.visible()) || event.type == SDL_EVENT_MOUSE_BUTTON_UP ||
                   event.type == SDL_EVENT_WINDOW_FOCUS_LOST))
        _view->event(event);
}

void MailReader::draw() {
    if (live() && registered()) _view->draw();
}

std::optional<MailReplyRequest> MailReader::takeReplyRequest() {
    if (!_pending || _messages.visible()) return {};
    if (!current()) {
        _pending.reset();
        _close = live();
        return {};
    }
    auto fields = std::exchange(_pending, {});
    return MailReplyRequest{_entry, std::move(*fields)};
}

std::vector<std::shared_ptr<Button>> MailReader::registrations() const {
    return _view ? _view->registrations() : std::vector<std::shared_ptr<Button>>{};
}

void MailReader::cancel() {
    _form.reset();
    _view.reset();
    _pending.reset();
}
}
