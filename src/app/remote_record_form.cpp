// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/remote_record_form.h"
#include "game/game_date_text.h"
#include "ui/view_image.h"
#include <algorithm>
#include <array>
#include <charconv>
#include <iterator>
#include <utility>

namespace HackerElite {
namespace {
struct RecordDisplay {
    std::string name = " ";
    std::string history;
    std::int32_t photo = 0;
};

} // namespace

struct RemoteRecordForm::Display {
    RecordDisplay record;
    std::unique_ptr<ImageTexture> photo;
    std::string valueKey;
};

struct RemoteRecordForm::Preview {
    ViewCanvas::Caption name, history;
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

RemoteRecordForm::RemoteRecordForm(SDL_Renderer &renderer, ViewSource source, ButtonManager &buttons,
                                   MessageBox &messages, GameSession &session, const RemoteRecordForm *previous)
    : _renderer(renderer), _source(std::move(source)), _buttons(buttons), _messages(messages),
      _session(session), _feedback(_source.data, _source.content.catalogs(), _source.assets.fonts,
                                   _source.locale, _source.localized, {&buttons, &messages}),
      _address(session.state()->route.back()), _display(std::make_shared<Display>()) {
    if (!available())
        throw std::logic_error("Editable records require their current criminal database");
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
    return state && state->criminal && state->criminal->host == _address && state->findComputer(_address);
}

const RecordBank &RemoteRecordForm::bank() const {
    return _session.state()->findComputer(_address)->records;
}

std::optional<RecordId> RemoteRecordForm::selectedRecord() const {
    if (_cursor.ordinal) return _captured.entries().at(_cursor.ordinal - 1).id;
    return std::nullopt;
}

std::optional<ViewCommand> RemoteRecordForm::request(const ViewForm &form, std::string action,
                                                    std::vector<ScriptValue> args) {
    args.insert(args.begin(), {std::string("record"), std::move(action)});
    return handleView(form.content(), form.target(), args).command;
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
    const bool canEdit = !search && _session.canEditCriminalRecords(_source.content);
    const bool canArrest = !search && _session.canAuthoriseArrest(_source.content);
    form.extra = {_session.state()->findComputer(_address)->name, canEdit, canArrest};
    if (search || canEdit) form.editors.push_back({search ? "query" : "conviction"});
    if (!search) {
        layout.surface = [display = _display](SDL_Rect bounds, ButtonState) {
            if (display->photo) display->photo->draw(bounds.x, bounds.y, ImageDrawMode::Opaque);
        };
    }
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
    auto name = form.prepareLabel("criminal_name", caption(form, _display->record.name));
    auto history = form.prepareLabel("criminal_history", caption(form, _display->record.history));
    _display->photo = photo(form, _display->record.photo);
    form.publishCaption(std::move(name));
    form.publishCaption(std::move(history));
}

RemoteRecordForm::Preview RemoteRecordForm::preview(ViewForm &form, const SessionState &state, RecordId id) {
    const auto *record = state.findComputer(_address)->records.find(id);
    if (!record || !record->field("Name"))
        throw std::runtime_error("Criminal presentation record is unavailable");
    RecordDisplay display{*record->field("Name"), _display->record.history};
    if (const auto *history = record->field("Convictions")) display.history = *history;
    if (state.population) {
        const auto person = std::ranges::find(state.population->people, display.name, &SessionPerson::name);
        if (person != state.population->people.end()) display.photo = person->photo;
    }
    return {form.prepareLabel("criminal_name", caption(form, display.name)),
            form.prepareLabel("criminal_history", caption(form, display.history)),
            photo(form, display.photo), std::move(display)};
}

void RemoteRecordForm::publish(ViewForm &form, Preview &value) noexcept {
    form.publishCaption(std::move(value.name));
    form.publishCaption(std::move(value.history));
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
        if (!current()) throw std::runtime_error("Criminal scan was retired during preparation");
        publish(form, shown);
        _cursor = following;
        _scanTick = now;
    } catch (...) {
        _failed = true;
        throw;
    }
}

void RemoteRecordForm::feedback(const ViewForm &form, std::string_view key, std::uint32_t now,
                                const std::function<void()> &publish, const MessageArguments &args) {
    bool opened = false;
    try {
        ButtonManager::Replacement rollback(_buttons, std::span<const std::shared_ptr<Button>>{});
        const auto choice = request(form, "feedback", {std::string(key)});
        if (!choice || choice->name != "notice") throw std::runtime_error("Expected criminal record feedback");
        const auto title = form.content().viewText(form.target(), _source.locale, choice->argument + ".title");
        const auto body = form.content().viewText(form.target(), _source.locale, choice->argument + ".body", args);
        if (publish) _feedback.show(title, body, now);
        else _feedback.showError(title, body, now);
        opened = _messages.visible();
        if (!opened) throw std::runtime_error("Criminal result dialog unavailable");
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
    const auto scheduled = formatGameDate(_source.content.catalogs(), _source.locale, GameDate(due->date))
                               .longText.message.text;
    feedback(form, "arrest-allowed", now, [&] {
        if (!current() || selectedRecord() != record || bank() != _captured)
            throw std::logic_error("Criminal arrest record changed during presentation");
        _session.commitCriminalEdit(arrest, _source.content);
    }, {{"scheduled", scheduled}});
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
} // namespace HackerElite
