// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/remote_record_form.h"
#include "app/view_date.h"
#include "ui/view_image.h"
#include <algorithm>
#include <array>
#include <charconv>
#include <iterator>
#include <utility>

namespace HackerElite {
namespace {
struct RecordDisplay {
    std::optional<std::string> name, history;
    std::int32_t photo = 0;
};
struct RecordField {
    const char *slot, *column;
};
struct RecordVisibility {
    bool known, unknown;
    bool includes(bool hasPerson) const { return hasPerson ? known : unknown; }
};
constexpr std::array academicFields{
    RecordField{"college", "College"}, RecordField{"university", "University"}, RecordField{"other", "Other"},
};
constexpr std::array socialFields{
    RecordField{"number", "Social Security"}, RecordField{"date-of-birth", "D.O.B"},
    RecordField{"marital-status", "Marital Status"}, RecordField{"personal-status", "Personal Status"},
};
} // namespace

struct RemoteRecordForm::Display {
    RecordDisplay record;
    std::unique_ptr<ImageTexture> photo;
    std::string valueKey, nameLabel, historyLabel;
    std::optional<RecordVisibility> name, editors;
};

struct RemoteRecordForm::Preview {
    std::optional<ViewCanvas::Caption> name, history;
    std::unique_ptr<InputFieldPublication> fields;
    std::unique_ptr<ImageTexture> photo;
    RecordDisplay record;
};

RemoteRecordForm::ScanPosition RemoteRecordForm::selectRecord(const ViewForm &form, const RecordBank &bank, ScanPosition current,
                          std::string_view query) {
    using enum ScriptKind;
    const auto &records = bank.entries();
    std::optional<ScanPosition> result;
    const auto size = std::int64_t(records.size());
    const std::array<ScriptValue, 5> args{std::string("record"), std::string("scan"),
                                          std::int64_t(current.ordinal), size, std::string(query)};
    const auto state = form.content().invokeView(form.target(), "handle", args, {
        {"record_name", {Integer}, String, [&](auto values) -> ScriptValue {
            const auto ordinal = std::get<std::int64_t>(values[0]);
            if (ordinal < 1 || ordinal > size) throw std::runtime_error("Invalid record ordinal");
            const auto *name = records[static_cast<std::size_t>(ordinal - 1)].field("Name");
            if (!name) throw std::runtime_error("Criminal record has no name");
            return *name;
        }},
        {"select_record", {Integer, Boolean}, Nil, [&](auto values) -> ScriptValue {
            const auto ordinal = std::get<std::int64_t>(values[0]);
            const auto scanning = std::get<bool>(values[1]);
            if (result || ordinal < 0 || ordinal > size || (ordinal == 0 && scanning))
                throw std::runtime_error("Invalid record scan result");
            result = ScanPosition{static_cast<std::size_t>(ordinal), scanning};
            return {};
        }}
    }, {.instructions = 250000, .hostCalls = RecordBank::maxRecords + 2});
    if (state != "record" || !result) throw std::runtime_error("Expected record scan result");
    return *result;
}

bool RemoteRecordForm::supports(std::string_view collection) {
    return collection == "criminal-records" || collection == "academic-records" ||
        collection == "social-security-records";
}

RemoteRecordForm::Kind RemoteRecordForm::kind(std::string_view collection) {
    if (collection == "criminal-records") return Kind::Criminal;
    if (collection == "academic-records") return Kind::Academic;
    if (collection == "social-security-records") return Kind::SocialSecurity;
    throw std::logic_error("Unknown editable record database");
}

RemoteRecordForm::RemoteRecordForm(SDL_Renderer &renderer, ViewSource source, ButtonManager &buttons,
                                   MessageBox &messages, GameSession &session, std::string_view collection,
                                   std::uint32_t *scanClock, const RemoteRecordForm *previous)
    : _renderer(renderer), _source(std::move(source)), _buttons(buttons), _messages(messages),
      _session(session), _feedback(_source.data, _source.content, _source.assets.fonts,
                                   _source.locale, _source.localized, {&buttons, &messages}),
      _kind(kind(collection)), _scanClock(scanClock), _address(session.state()->route.back()),
      _scanTick(scanClock ? *scanClock : 0), _display(std::make_shared<Display>()) {
    if (!available())
        throw std::logic_error("Editable records require their current database");
    if (previous) {
        _query = previous->_query;
        _captured = previous->_captured;
        _cursor = previous->_cursor;
        _scanTick = previous->_scanTick;
        _display->record = previous->_display->record;
        _failed = previous->_failed;
    }
}

bool RemoteRecordForm::available() const {
    const auto *state = _session.state();
    if (!state || !state->findComputer(_address)) return false;
    switch (_kind) {
    case Kind::Criminal: return state->criminal && state->criminal->host == _address;
    case Kind::Academic: return state->population && state->population->academicHost == _address;
    case Kind::SocialSecurity: return state->socialSecurity && state->socialSecurity->host == _address;
    }
    return false;
}

const RecordBank &RemoteRecordForm::bank() const {
    return _session.state()->findComputer(_address)->records;
}

std::optional<RecordId> RemoteRecordForm::selectedRecord() const {
    if (_cursor.ordinal) return _captured.entries().at(_cursor.ordinal - 1).id;
    return std::nullopt;
}

std::optional<ViewCommand> RemoteRecordForm::request(const ViewForm &form, std::string action,
                                                    std::vector<ScriptValue> args,
                                                    std::vector<ScriptHostFunction> bindings) {
    args.insert(args.begin(), {std::string("record"), std::move(action)});
    return handleView(form.content(), form.target(), args, std::move(bindings)).command;
}

std::unique_ptr<ImageTexture> RemoteRecordForm::photo(const ViewForm &form, std::int32_t index) const {
    const auto selected = request(form, "photo", {std::int64_t(index)});
    if (!selected || selected->name != "image") throw std::runtime_error("Expected a view image");
    std::size_t bytes = 0;
    return std::make_unique<ImageTexture>(_renderer, loadViewImage(_source.resources, selected->argument, -1, 0, bytes));
}

CatalogSelection RemoteRecordForm::caption(const ViewForm &form, const std::string &value) const {
    return form.content().viewText(form.target(), _source.locale, _display->valueKey, {{"value", value}});
}

void RemoteRecordForm::configure(std::string_view page, ViewForm::Model &form, ViewList::Model &layout) {
    const bool search = page == "search";
    if (!search && page != "record") throw std::runtime_error("Invalid record form state");
    bool canEdit = false, canArrest = false;
    if (search) {
        form.editors.push_back({"query"});
    } else if (_kind == Kind::Criminal) {
        canEdit = _session.canEditCriminalRecords(_source.content);
        canArrest = _session.canAuthoriseArrest(_source.content);
        if (canEdit) form.editors.push_back({"conviction"});
    } else if (_kind == Kind::Academic) {
        canEdit = _session.academicEditAccess(_source.content, AcademicAction::Edit) == RecordEditAccess::Allowed;
        for (const auto &field : academicFields) form.editors.push_back({field.slot});
        form.editorAliases = true;
    } else {
        canEdit = _session.socialSecurityEditAccess(_source.content, SocialSecurityAction::Edit) == RecordEditAccess::Allowed;
        for (const auto &field : socialFields) form.editors.push_back({field.slot});
        form.editorAliases = true;
    }
    form.extra = {_session.state()->findComputer(_address)->name, canEdit, canArrest};
    if (!search) {
        layout.surface = [display = _display](SDL_Rect bounds, ButtonState) {
            if (display->photo) display->photo->draw(bounds.x, bounds.y, ImageDrawMode::Opaque);
        };
    }
}

void RemoteRecordForm::selectPresentation(const ViewForm &form) {
    using enum ScriptKind;
    const auto visibility = [](const char *name, std::optional<RecordVisibility> &setting) {
        return ScriptHostFunction{name, {Boolean, Boolean}, Nil, [&setting](auto args) -> ScriptValue {
            if (setting) throw std::runtime_error("Duplicate record display selection");
            setting = RecordVisibility{std::get<bool>(args[0]), std::get<bool>(args[1])};
            return {};
        }};
    };
    std::vector<ScriptHostFunction> actions{visibility("show_name", _display->name)};
    if (_kind == Kind::Criminal) {
        actions.push_back({"show_history", {String}, Nil, [this](auto args) -> ScriptValue {
            const auto &label = std::get<std::string>(args[0]);
            if (!_display->historyLabel.empty() || label.empty() || label.size() > 128)
                throw std::runtime_error("Invalid record history label");
            _display->historyLabel = label;
            return {};
        }});
    } else {
        actions.push_back(visibility("show_editors", _display->editors));
    }
    const std::array<ScriptValue, 1> facts{form.model().collection};
    if (form.content().invokeView("hacker-elite:record-presentation", "handle", facts, std::move(actions)) != "record")
        throw std::runtime_error("Invalid record presentation selection");
}

void RemoteRecordForm::prepare(ViewForm &form, std::string_view page, const ViewForm *previous) {
    if (page == "search") return;
    if (previous) {
        _query = previous->field("query")->caption;
        if (_query.size() > 127) {
            const TextBuffer text(_source.data, _query);
            const auto &ends = text.byteOffsets();
            _query.resize(*std::prev(std::upper_bound(ends.begin(), ends.end(), std::size_t(127))));
        }
        _captured = bank();
        _cursor = selectRecord(form, _captured, {}, _query);
    }
    const auto delay = request(form, "scan-delay");
    if (!delay || delay->name != "delay") throw std::runtime_error("Expected a scan delay");
    const auto &value = delay->argument;
    const auto parsed = std::from_chars(value.data(), value.data() + value.size(), _scanDelay);
    if (parsed.ec != std::errc{} || parsed.ptr != value.data() + value.size() ||
        _scanDelay == 0 || _scanDelay >= 0x80000000U)
        throw std::runtime_error("Invalid scan delay");
    const auto key = request(form, "value");
    if (!key || key->name != "text") throw std::runtime_error("Expected a record caption format");
    _display->valueKey = key->argument;
    const auto nameLabel = request(form, "name-label");
    if (!nameLabel || nameLabel->name != "label") throw std::runtime_error("Expected a record name label");
    _display->nameLabel = nameLabel->argument;
    selectPresentation(form);
    const auto &shown = _display->record;
    if (shown.name && _display->name && (_display->name->known || _display->name->unknown))
        form.publishCaption(form.prepareLabel(_display->nameLabel, caption(form, *shown.name)));
    if (shown.history && !_display->historyLabel.empty())
        form.publishCaption(form.prepareLabel(_display->historyLabel, caption(form, *shown.history)));
    _display->photo = photo(form, shown.photo);
}

RemoteRecordForm::Preview RemoteRecordForm::preview(ViewForm &form, const SessionState &state, RecordId id) {
    const auto *record = state.findComputer(_address)->records.find(id);
    const auto *name = record ? record->field("Name") : nullptr;
    if (!name) throw std::runtime_error("Record presentation requires a name");

    const SessionPerson *person = nullptr;
    if (state.population) {
        const auto &people = state.population->people;
        const auto found = std::ranges::find(people, *name, &SessionPerson::name);
        if (found != people.end()) person = &*found;
    }

    Preview result;
    result.record = _display->record;
    result.record.photo = person ? person->photo : 0;
    result.photo = photo(form, result.record.photo);
    const bool hasPerson = person != nullptr;
    if (_display->name && _display->name->includes(hasPerson)) {
        result.record.name = *name;
        result.name = form.prepareLabel(_display->nameLabel, caption(form, *name));
    }
    if (!_display->historyLabel.empty()) {
        if (const auto *history = record->field("Convictions")) {
            result.record.history = *history;
            result.history = form.prepareLabel(_display->historyLabel, caption(form, *history));
        }
    }
    if (_display->editors && _display->editors->includes(hasPerson)) {
        const auto fields = _kind == Kind::Academic ? std::span<const RecordField>(academicFields)
                                                    : std::span<const RecordField>(socialFields);
        std::vector<InputFieldReplacement> values;
        for (const auto &field : fields) {
            const auto *value = record->field(field.column);
            values.push_back({form.field(field.slot)->id(), value ? *value : std::string{}});
        }
        result.fields = form.input()->prepareReplacements(values);
    }
    return result;
}

void RemoteRecordForm::publish(ViewForm &form, Preview &value) noexcept {
    if (value.name) form.publishCaption(std::move(*value.name));
    if (value.history) form.publishCaption(std::move(*value.history));
    if (value.fields) value.fields->publish();
    _display->photo.swap(value.photo);
    _display->record = std::move(value.record);
}

bool RemoteRecordForm::scanning() const { return !_failed && _cursor.scanning; }

void RemoteRecordForm::update(ViewForm &form, std::uint32_t now, const Current &current) {
    if (!scanning()) return;
    const auto elapsed = now - _scanTick;
    if (elapsed < _scanDelay || elapsed >= 0x80000000U) return;
    try {
        if (bank() != _captured) throw std::runtime_error("Criminal search bank changed");
        const auto record = selectedRecord();
        if (!record) throw std::runtime_error("Criminal scan has no selected record");
        auto shown = preview(form, *_session.state(), *record);
        const auto following = selectRecord(form, _captured, _cursor, _query);
        if (!current() || (shown.fields && !shown.fields->current()))
            throw std::runtime_error("Record scan was retired during preparation");
        publish(form, shown);
        _cursor = following;
        _scanTick = now;
        if (_scanClock) *_scanClock = now;
    } catch (...) {
        _failed = true;
        throw;
    }
}

void RemoteRecordForm::feedback(const ViewForm &form, std::string_view key, std::uint32_t now,
                                const std::function<void()> &publish, std::optional<std::uint32_t> deadline) {
    bool opened = false;
    try {
        ButtonManager::Replacement rollback(_buttons, std::span<const std::shared_ptr<Button>>{});
        std::optional<CatalogSelection> date;
        std::vector<ScriptHostFunction> bindings;
        if (deadline) {
            const auto fields = GameDate(*deadline).fields();
            bindings.push_back({"date_month", {}, ScriptKind::Integer,
                                [month = fields.month](auto) { return std::int64_t(month); }});
            bindings.push_back(viewDateTextBinding(form.content(), form.target(), _source.locale, fields, date));
        }
        const auto choice = request(form, "feedback", {std::string(key)}, std::move(bindings));
        if (!choice || choice->name != "notice") throw std::runtime_error("Expected record feedback");
        MessageArguments args;
        if (date) {
            args.emplace("scheduled", std::move(date->message.text));
        } else if (deadline) {
            const auto legacy = formatGameDate(form.content().catalogs(), _source.locale, GameDate(*deadline));
            args.emplace("scheduled", legacy.longText.message.text);
        }
        const auto title = form.content().viewText(form.target(), _source.locale, choice->argument + ".title");
        const auto body = form.content().viewText(form.target(), _source.locale, choice->argument + ".body", args);
        if (publish) _feedback.show(title, body, now);
        else _feedback.showError(title, body, now);
        opened = _messages.visible();
        if (!opened) throw std::runtime_error("Record result dialog unavailable");
        MessageBoxView dialog(_renderer, _source.assets.fonts, _source.assets.theme);
        dialog.draw(_messages);
        if (publish) publish();
        rollback.commit(ButtonManager::Replacement::Interaction::Retain);
    } catch (...) {
        if (opened) _messages.close();
        throw;
    }
}

void RemoteRecordForm::apply(ViewForm &form, const ViewCommand &command, std::uint32_t now, const Current &current) {
    if (!command.argument.empty()) throw std::runtime_error("Invalid record command argument");
    const auto record = selectedRecord();
    if (!record || _failed) return;
    if (bank() != _captured) throw std::logic_error("Criminal record bank changed");
    if (_kind != Kind::Criminal) {
        if (command.name != "commit") throw std::runtime_error("Unknown person record command");
        return commitPerson(form, *record, now, current);
    }
    if (command.name == "arrest") return authoriseArrest(form, *record, now, current);
    if (!form.input()) throw std::runtime_error("Record edit requires its editor");
    if (command.name == "add") return change(form, *record, CriminalEditAction::Add, now, current);
    if (command.name == "clear") return change(form, *record, CriminalEditAction::Clear, now, current);
    throw std::runtime_error("Unknown record command");
}

void RemoteRecordForm::authoriseArrest(ViewForm &form, RecordId record, std::uint32_t now, const Current &current) {
    auto arrest = _session.prepareCriminalArrest(record, _source.content);
    if (arrest.outcome() != RecordEditAccess::Allowed) {
        feedback(form, arrest.outcome() == RecordEditAccess::ProxyDenied ? "proxy" : "arrest-denied", now);
        return;
    }
    const auto &events = arrest.state()->worldSchedule->events;
    const auto sequence = _session.state()->worldSchedule->nextSequence;
    const auto due = std::ranges::find(events, sequence, &WorldEvent::sequence);
    if (due == events.end() || !isArrestEvent(*due))
        throw std::logic_error("Arrest candidate has no scheduled deadline");
    feedback(form, "arrest-allowed", now, [&] {
        if (!current() || selectedRecord() != record || bank() != _captured)
            throw std::logic_error("Criminal arrest record changed during presentation");
        _session.commitCriminalEdit(arrest, _source.content);
    }, due->date);
}

void RemoteRecordForm::change(ViewForm &form, RecordId record, CriminalEditAction action,
                              std::uint32_t now, const Current &current) {
    const auto &field = form.field("conviction");
    const bool adding = action == CriminalEditAction::Add;
    auto edit = _session.prepareCriminalEdit(record, action, adding ? field->caption : std::string{}, _source.content);
    if (edit.outcome() != RecordEditAccess::Allowed) {
        feedback(form, edit.outcome() == RecordEditAccess::ProxyDenied ? "proxy" : "denied", now);
        return;
    }
    auto accepted = edit.state()->findComputer(_address)->records;
    auto shown = preview(form, *edit.state(), record);
    std::unique_ptr<InputFieldPublication> inputChange;
    if (adding) {
        const std::array values{InputFieldReplacement{field->id(), {}}};
        inputChange = form.input()->prepareReplacements(values);
    }
    if (!current() || _messages.visible() || selectedRecord() != record ||
        (inputChange && !inputChange->current()))
        throw std::runtime_error("Criminal source changed during preparation");
    _session.commitCriminalEdit(edit, _source.content);
    std::swap(_captured, accepted);
    publish(form, shown);
    if (inputChange) inputChange->publish();
}
void RemoteRecordForm::commitPerson(ViewForm &form, RecordId record, std::uint32_t now, const Current &current) {
    const auto value = [&](const auto &fields, std::size_t index) -> const std::string & {
        return form.field(fields[index].slot)->caption;
    };
    const auto present = [&](auto &edit, auto commit) {
        if (edit.outcome() != RecordEditAccess::Allowed) {
            feedback(form, edit.outcome() == RecordEditAccess::ProxyDenied ? "proxy" : "denied", now);
            return;
        }
        auto accepted = edit.state()->findComputer(_address)->records;
        feedback(form, "updated", now, [&] {
            if (!current() || selectedRecord() != record || bank() != _captured)
                throw std::logic_error("Person record changed during preparation");
            std::invoke(commit, _session, edit, _source.content);
            std::swap(_captured, accepted);
        });
    };
    if (_kind == Kind::Academic) {
        const auto &fields = academicFields;
        auto edit = _session.prepareAcademicEdit(record, {value(fields, 0), value(fields, 1), value(fields, 2)},
                                                 _source.content);
        present(edit, &GameSession::commitAcademicEdit);
    } else {
        const auto &fields = socialFields;
        auto edit = _session.prepareSocialSecurityEdit(
            record, {value(fields, 0), value(fields, 1), value(fields, 2), value(fields, 3)}, _source.content);
        present(edit, &GameSession::commitSocialSecurityEdit);
    }
}
} // namespace HackerElite
