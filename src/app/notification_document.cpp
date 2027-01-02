// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/notification_document.h"
#include "app/view_audio.h"
#include "game/game_session.h"
#include "i18n/text_buffer.h"
#include <algorithm>

namespace HackerElite {
NotificationDocument::NotificationDocument(const CatalogLoginData &shared, GameSession &session, NotificationIdentity entry)
    : _shared(shared), _session(session), _entry(entry), _revision(session.revision()) {}

std::vector<ScriptHostFunction> NotificationDocument::openBindings() {
    return {
        {"named_fields", {}, ScriptKind::Nil, [this](auto) -> ScriptValue {
            if (std::exchange(_namedFields, true)) throw std::runtime_error("Duplicate notification field declaration");
            return {};
        }},
        {"compose_reply", {}, ScriptKind::Nil, [this](auto) -> ScriptValue {
            if (std::exchange(_composeReply, true)) throw std::runtime_error("Duplicate reply composition declaration");
            return {};
        }}
    };
}

bool NotificationDocument::current() const {
    const auto *state = _session.state();
    return state && _session.revision() == _revision && matches(*state);
}

bool NotificationDocument::matches(const SessionState &state) const {
    const auto matches = [this](const auto &entries) {
        return _entry.index < entries.size() && entries[_entry.index].id == _entry.id;
    };
    return isMission() ? matches(state.missions) : matches(state.messages);
}

std::string NotificationDocument::text(const ViewForm &view, const SessionText &value) const {
    return formatSessionText(view.content(), _shared.locale, value);
}

std::string NotificationDocument::hostName(const ViewForm &view, const SessionState &state, const std::string &address) const {
    const auto *host = state.findHost(address);
    if (!host) throw std::runtime_error("Notification host is missing");
    return text(view, host->name);
}

ScriptHostFunction NotificationDocument::fieldText(const ViewForm &view, const SessionMission &mission) const {
    return {"field_text", {ScriptKind::String}, ScriptKind::String, [this, &view, &mission](auto a) -> ScriptValue {
        const auto &field = ViewArguments::string(a[0]);
        if (field == "employer") return text(view, mission.employer);
        if (field == "description") return text(view, mission.description);
        if (field == "details") return text(view, mission.details);
        throw std::runtime_error("Unknown mission text field");
    }};
}

ScriptHostFunction NotificationDocument::fieldText(const ViewForm &view, const SessionMessage &message) const {
    return {"field_text", {ScriptKind::String}, ScriptKind::String, [this, &view, &message](auto a) -> ScriptValue {
        const auto &field = ViewArguments::string(a[0]);
        if (field == "from") return text(view, message.from);
        if (field == "subject") return text(view, message.subject);
        if (field == "body") return text(view, message.body);
        if (field == "attachment") return message.attachment ? message.attachment->title : std::string{};
        throw std::runtime_error("Unknown message text field");
    }};
}

ViewList::Model NotificationDocument::model(ViewForm &view, const SessionState &state, const SessionMission &mission) {
    using enum ScriptKind;
    using namespace ViewArguments;
    ViewList::Model model{int(mission.links.size()), false, false, {}, {}};
    if (_namedFields) {
        model.bindings.push_back(fieldText(view, mission));
        model.number = [&](int index, std::string_view field) -> std::int64_t {
            if (!index && field == "payment") return mission.payment;
            throw std::runtime_error("Unknown mission number field");
        };
    } else {
        model.extra = {text(view, mission.employer), std::int64_t(mission.payment), text(view, mission.description),
                       text(view, mission.details)};
    }
    model.value = [&](int index, std::string_view field, int) {
        if (field != "link") throw std::runtime_error("Unknown mission item");
        return hostName(view, state, mission.links.at(index - 1));
    };
    model.bindings.push_back({"claim_template", {String, String, String}, Nil, [&](auto a) -> ScriptValue {
        if (_reply) throw std::runtime_error("Duplicate claim template");
        _reply = Reply{string(a[0]), string(a[1]), string(a[2]), {}};
        return {};
    }});
    model.bindings.push_back({"alternate_caption", {String}, Nil, [&](auto a) -> ScriptValue {
        if (_alternate) throw std::runtime_error("Duplicate alternate caption");
        _alternate = view.alternateCaption(string(a[0]));
        return {};
    }});
    return model;
}

ViewList::Model NotificationDocument::model(ViewForm &view, const SessionState &state, const SessionMessage &message) {
    using enum ScriptKind;
    using namespace ViewArguments;
    _sender = message.sender;
    ViewList::Model model{int(std::max(message.links.size(), message.codes.size())), false, false, {}, {}};
    if (_namedFields) {
        model.bindings.push_back(fieldText(view, message));
    } else {
        model.extra = {text(view, message.from), text(view, message.subject), text(view, message.body),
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
        return hostName(view, state, address);
    };
    model.bindings.push_back({"reply_template", {String, String, String, String}, Nil, [&](auto a) -> ScriptValue {
        if (_reply || _composeReply) throw std::runtime_error("Duplicate reply composition");
        _reply = Reply{string(a[0]), string(a[1]), string(a[2]), string(a[3])};
        return {};
    }});
    return model;
}

void NotificationDocument::compose(ViewForm &view, std::uint32_t now, std::optional<PlaySound> &closeSound,
                                   const SessionState *candidate, const NotificationDocument *previous) {
    const auto *state = candidate ? candidate : _session.state();
    if (!state || !matches(*state) || _session.revision() != _revision)
        throw std::runtime_error("Notification requires a current session entry");
    state->validate(view.content());
    auto model = isMission() ? this->model(view, *state, state->missions.at(_entry.index))
                             : this->model(view, *state, state->messages.at(_entry.index));
    using enum ScriptKind;
    using namespace ViewArguments;
    model.layout = ViewList::Layout::Form;
    model.scrollable = true;
    model.bindings.push_back(ViewAudio::cue("close_sound", closeSound));
    const bool alternateActive = previous && previous->_alternateShown;
    std::optional<bool> restoreAlternate;
    if (previous && isMission()) {
        model.bindings.push_back({"alternate_active", {}, Boolean, [alternateActive](auto) { return alternateActive; }});
        model.bindings.push_back({"restore_alternate", {Boolean}, Nil, [&](auto args) -> ScriptValue {
            if (restoreAlternate) throw std::runtime_error("Duplicate alternate caption restore");
            const bool restore = std::get<bool>(args[0]);
            if (restore && !alternateActive) throw std::runtime_error("Reload cannot create an active alternate caption");
            restoreAlternate = restore;
            return {};
        }});
    }
    model.bindings.push_back({"poll", {Integer, Boolean}, Nil, [&](auto a) -> ScriptValue {
        if (_interval) throw std::runtime_error("Duplicate polling interval");
        _interval = number(a[0], 1, 86400);
        _pollPaused = std::get<bool>(a[1]);
        return {};
    }});
    model.accept = [this, candidate, alternateActive, &restoreAlternate] {
        if (_session.revision() != _revision || !(candidate ? matches(*candidate) : current()))
            throw std::runtime_error("Notification preparation was cancelled");
        if (restoreAlternate.value_or(alternateActive) && !_alternate)
            throw std::runtime_error("Replacement omits the active alternate caption");
    };
    view.refresh(model, now);
    if (previous) _lastPoll = previous->_lastPoll;
    if (restoreAlternate.value_or(alternateActive)) showAlternate(view);
}

void NotificationDocument::composeReply(const ViewForm &view, MailPrefill &fields, std::span<const ScriptValue> args,
                                        std::vector<ScriptHostFunction> bindings, std::string_view composer) const {
    using enum ScriptKind;
    bool submitted = false;
    bindings.push_back({"reply_text", {String, String}, Nil, [&](auto values) -> ScriptValue {
        if (std::exchange(submitted, true)) throw std::runtime_error("Duplicate reply text");
        fields.subject = ViewArguments::string(values[0]);
        fields.body = ViewArguments::string(values[1]);
        return {};
    }});
    const auto result = view.composeText(args, std::move(bindings), composer);
    if (!submitted || result != "reply") throw std::runtime_error("Incomplete reply composition");
}

MailReplyRequest NotificationDocument::reply(const ViewForm &view) const {
    if (!current() || (!_reply && !_composeReply)) throw std::runtime_error("Invalid notification reply");
    const auto &state = *_session.state();
    const auto *mission = isMission() ? &state.missions.at(_entry.index) : nullptr;
    MailPrefill fields;
    bool fillRecipient = true, attachClaim = mission != nullptr;
    std::string description;
    if (_composeReply) {
        using enum ScriptKind;
        bool selected = false;
        const std::array<ScriptValue, 2> args{view.page(), std::string("reply")};
        composeReply(view, fields, args, {
            mission ? fieldText(view, *mission) : fieldText(view, state.messages.at(_entry.index)),
            {"reply_prefill", {String, String}, Nil, [&](auto values) -> ScriptValue {
                const auto &recipient = ViewArguments::string(values[0]);
                const auto &claim = ViewArguments::string(values[1]);
                if (selected || (recipient != "source" && recipient != "blank") ||
                    (claim != "none" && (claim != "mission" || !mission)))
                    throw std::runtime_error("Invalid notification reply prefill");
                selected = true;
                fillRecipient = recipient == "source";
                attachClaim = claim == "mission";
                return {};
            }},
        });
    } else {
        if (mission) description = text(view, mission->description);
        const auto &value = mission ? description : _reply->value;
        const std::array<ScriptValue, 4> args{_reply->subject, _reply->body, _reply->argument, value};
        composeReply(view, fields, args, {}, "hacker-elite:notification-legacy-reply");
    }
    if (fillRecipient) {
        fields.to = mission ? mission->contact : _sender;
        if (!mission && fields.to.empty()) throw std::runtime_error("Invalid mail sender");
    } else {
        fields.clearRecipient = true;
    }
    if (attachClaim) {
        if (_composeReply) description = text(view, mission->description);
        fields.claims.push_back({mission->id, std::move(description)});
    }
    for (const auto *field : {&fields.to, &fields.subject, &fields.body}) {
        if (field->size() > 65536) throw std::runtime_error("Mail reply exceeds its text limit");
        TextBuffer checked(_shared.data, *field);
    }
    return {_entry, std::move(fields)};
}

std::array<ScriptValue, 5> NotificationDocument::pollFacts(std::uint32_t seconds) const {
    return {std::int64_t(_session.state()->speed), std::int64_t(seconds - _lastPoll.value_or(seconds)),
            std::int64_t(_interval), !_lastPoll.has_value(), _pollPaused};
}

void NotificationDocument::showAlternate(ViewForm &view) {
    view.publishCaption(std::move(*_alternate));
    _alternate.reset();
    _alternateShown = true;
}

void NotificationDocument::selectPollPolicy(const ContentSet &content, std::uint32_t now) {
    if (_interval) _poll.emplace(content, "hacker-elite:notification-poll", pollFacts(now / 1000));
}

bool NotificationDocument::poll(std::uint32_t now) {
    const auto seconds = now / 1000;
    if (!_poll || !_poll->ready(pollFacts(seconds))) return false;
    _lastPoll = seconds;
    return true;
}

std::optional<LocalPane::Command> NotificationDocument::act(ViewForm &view, const ViewForm::Event &event,
                                                           std::uint32_t now, std::optional<std::string> &error) {
    const bool flag = isMission() ? _alternateShown : !_sender.empty();
    const auto command = view.handle(event, {current(), flag}).command;
    if (!command) return {};
    if (!command->argument.empty()) throw std::runtime_error("Unexpected notification argument");
    if (command->name == "close") return LocalPane::Close{};
    if (event.input.key == "poll") throw std::runtime_error("A reader poll can only close the pane");
    if (command->name == "reply") return reply(view);
    if (command->name == "abandon" && isMission() && current()) return LocalPane::AbandonMission{_entry};
    if (command->name == "delete" && !isMission()) return LocalPane::DeleteMessage{_entry, _revision};
    if (command->name == "alternate" && _alternate && current()) {
        showAlternate(view);
    } else if (command->name == "missing-sender" && !isMission() && _sender.empty()) {
        error = "This message has no stored sender identity";
        view.showError("hacker-elite:ui.action.failed.title", "hacker-elite:ui.action.failed.body", now);
    } else throw std::runtime_error("Invalid notification command");
    return {};
}
}
