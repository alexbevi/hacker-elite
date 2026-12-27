// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/memory_pane.h"
#include "app/view_audio.h"
#include <algorithm>
#include <array>

namespace HackerElite {
MemoryPane::MemoryPane(SDL_Renderer &renderer, const CatalogLoginData &shared, const ContentSet &content,
                       ButtonManager &buttons, MessageBox &messages, GameSession &session, MemoryViewState initial,
                       std::uint32_t now, std::string_view route, ScriptCancellation cancellation,
                       std::shared_ptr<const ContentSet> retainedContent)
    : _session(session), _buttons(buttons), _messages(messages), _cancellation(std::move(cancellation)),
      _revision(session.revision()), _now(now), _hovered(initial.hoveredGroup),
      _retainedContent(std::move(retainedContent)),
      _form(std::make_shared<GameEntry::Form>(content, route, GameEntry::Form::Direct::Desktop, snapshot)),
      _view(std::make_unique<ViewList>(renderer, ViewSource(shared, _form->content), buttons, messages, _form->target,
            [this, form = std::weak_ptr(_form)](const auto &action, int value) {
                if (form.lock()) activate(action, value);
            })) {
    if (!session.state()) throw std::runtime_error("Memory requires a live session");
    _agent = session.state()->profile.registration.name;
    if (!live()) throw std::runtime_error("Memory requires a booted session");
    compose(session.state()->gateway.files, initial.offset);
}

std::unique_ptr<MemoryPane> MemoryPane::prepareReload(SDL_Renderer &renderer, const CatalogLoginData &shared,
                                                     const ContentSet &content, std::uint32_t now) const {
    if (!live()) throw std::runtime_error("Memory reload is inactive");
    return std::make_unique<MemoryPane>(renderer, shared, content, _buttons, _messages, _session, viewState(), now,
                                        _form->operation, _cancellation);
}

bool MemoryPane::live() const {
    const auto *state = _session.state();
    return _form && !(_cancellation && _cancellation->load()) && state && state->bootComplete &&
           _session.revision() == _revision && state->profile.registration.name == _agent;
}

bool MemoryPane::registered() const {
    return std::ranges::all_of(_view->registrations(), [this](const auto &b) { return _buttons.contains(b); });
}

void MemoryPane::cancel() {
    _form.reset();
    _view.reset();
}

void MemoryPane::compose(FileBank bank, int offset, const std::function<void()> &publish) {
    using enum ScriptKind;
    using ViewArguments::number;
    ViewList::Model model{int(bank.memory().size()), false, false, {}, {}};
    model.layout = ViewList::Layout::Strips;
    model.extra = {std::int64_t(offset)};
    model.selectedRow = _hovered;
    if (_view->registrations().empty()) model.bindings.push_back(ViewAudio::cue("close_sound", _closeSound));
    model.bindings.push_back({"group", {Integer}, Integer, [&](auto args) -> ScriptValue {
        const int slot = number(args[0], -1, model.count);
        return std::int64_t(slot < 0 || slot >= model.count ? 0 : bank.memory()[slot] + 1);
    }});
    const auto file = [&](const ScriptValue &group) -> const FileData & {
        const auto *entry = bank.at(number(group, 1, FileBank::maxFiles) - 1);
        if (!entry) throw std::runtime_error("Missing file group");
        return entry->data;
    };
    model.bindings.push_back({"file_type", {Integer}, Integer, [&](auto args) { return std::int64_t(file(args[0]).type); }});
    model.bindings.push_back({"file_title", {Integer}, String, [&](auto args) { return file(args[0]).title; }});
    model.decimal = [&](int index, std::string_view field) {
        const auto *entry = bank.atMemory(index - 1);
        if (!entry || field != "version") throw std::runtime_error("Missing file version");
        return double(entry->data.version);
    };
    model.accept = [&] {
        if (!live() || !registered()) throw std::runtime_error("Memory preparation is stale");
        if (publish) publish();
    };
    _view->compose(_form->page, "", model, _now);
    static_assert(std::is_nothrow_move_assignable_v<FileBank>);
    _bank = std::move(bank);
}

void MemoryPane::publishWorld(const SessionState &preview, const std::function<void()> &publish) {
    publishFileBank(preview.gateway.files, publish);
}

void MemoryPane::publishFileBank(const FileBank &preview, const std::function<void()> &publish) {
    if (!live() || !registered() || _failed) throw std::logic_error("File update has a stale Memory pane");
    if (_bank == preview) publish();
    else compose(preview, _view->offset(), publish);
}

void MemoryPane::target(int row) {
    const auto &current = _session.state()->gateway.files;
    if (_bank != current) {
        compose(current, _view->offset());
        return;
    }
    const auto bounds = _view->slotBounds(row);
    const auto slot = _view->offset() + row - 1;
    const auto *file = _bank.atMemory(slot);
    auto pending = _session.prepareGatewayFileTarget(
        {file ? std::optional(file->id) : std::nullopt, slot, FileTargetPosition{bounds.x, bounds.y, bounds.h}});
    if (const auto *bank = pending.bankAfter())
        publishFileBank(*bank, [&] { _session.commitFileTarget(pending); });
    else _session.commitFileTarget(pending);
}

void MemoryPane::failure(const std::exception &why) {
    _failed = true;
    _requested = false;
    _error = why.what();
    _view->showError("hacker-elite:ui.action.failed.title", "hacker-elite:ui.action.failed.body", _now);
}

void MemoryPane::activate(const std::string &action, int value) {
    if (!live() || _failed || _requested || _messages.visible()) return;
    try {
        if (!registered()) throw std::runtime_error("Memory registrations changed");
        const std::array<ScriptValue, 4> args{_form->page, action, false, std::int64_t(value)};
        const auto command = _form->submit(args).command;
        if (!command) return;
        if (!command->argument.empty()) throw std::runtime_error("Unexpected Memory argument");
        if (command->name == "close") _requested = true;
        else if (command->name == "scroll") compose(_session.state()->gateway.files, value);
        else if (command->name == "highlight") _hovered = _view->highlightRow(value);
        else if (command->name == "target") target(value);
        else throw std::runtime_error("Invalid Memory command");
    } catch (const std::exception &why) {
        failure(why);
    }
}

void MemoryPane::update(std::uint32_t now) {
    _now = now;
    if (!live() || _failed) return;
    try {
        const auto &bank = _session.state()->gateway.files;
        if (bank != _bank) compose(bank, _view->offset());
    } catch (const std::exception &why) {
        failure(why);
    }
}

void MemoryPane::event(const SDL_Event &event) {
    if (live() && ((!_failed && !_messages.visible()) ||
                   event.type == SDL_EVENT_MOUSE_BUTTON_UP || event.type == SDL_EVENT_WINDOW_FOCUS_LOST))
        _view->event(event);
}

void MemoryPane::draw() {
    if (live() && registered()) _view->draw(_hovered);
}
} // namespace HackerElite
