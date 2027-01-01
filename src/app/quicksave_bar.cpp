// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/quicksave_bar.h"
#include "app/game_entry.h"
#include "app/view_arguments.h"
#include "app/view_list.h"
#include "game/game_date_text.h"
#include <chrono>
#include <utility>

namespace HackerElite {
namespace {
std::int64_t metadata(const std::optional<QuicksaveInfo> &slot, std::string_view field) {
    if (field == "present") return slot.has_value();
    if (field == "date") return slot ? slot->date : 0;
    using namespace std::chrono;
    const auto day = year_month_day(floor<days>(sys_seconds(seconds(slot.value().savedAt))));
    if (field == "year") return int(day.year());
    if (field == "month") return unsigned(day.month());
    if (field == "day") return unsigned(day.day());
    throw std::runtime_error("Unknown quicksave field");
}

CatalogSelection quicksaveDate(const ContentSet &content, std::string_view locale, std::uint32_t seconds,
                               bool shortDate) {
    using enum ScriptKind;
    using ViewArguments::string;
    constexpr auto target = "hacker-elite:quicksave-date";
    const auto fields = GameDate(seconds).fields();
    std::optional<CatalogSelection> date;
    const auto view = content.activateView(target, {
        {"date_text", {String, String}, Nil, [&](auto args) -> ScriptValue {
            if (date) throw std::runtime_error("Duplicate quicksave date recipe");
            const auto &monthKey = string(args[1]);
            std::optional<CatalogSelection> month;
            if (!monthKey.empty()) month = content.viewText(target, locale, monthKey);
            const auto values = gameDateArguments(fields, month ? std::optional<std::string_view>(month->message.text)
                                                                : std::nullopt);
            date = content.viewText(target, locale, string(args[0]), values);
            return {};
        }},
    });
    const std::array<ScriptValue, 7> args{
        std::string(shortDate ? "short" : "long"), std::int64_t(fields.year), std::int64_t(fields.month),
        std::int64_t(fields.day), std::int64_t(fields.hour), std::int64_t(fields.minute), std::int64_t(fields.second),
    };
    if (!std::holds_alternative<std::monostate>(view->invoke("compose", args)) || !date)
        throw std::runtime_error("Incomplete quicksave date recipe");
    return std::move(*date);
}
}

struct QuicksaveBar::Display {
    GameEntry::Form form;
    QuicksaveSlots slots;
    std::unique_ptr<ViewList> view;
    std::string action;
    std::optional<Request> pending;

    Display(const ContentSet &content, const QuicksaveSlots &snapshot)
        : form(content, operation, "slots", "Quicksave widget"), slots(snapshot) {}
};

QuicksaveBar::QuicksaveBar(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons,
                           MessageBox &messages, Placement placement)
    : _renderer(renderer), _shared(shared), _buttons(buttons), _messages(messages), _placement(placement) {}
QuicksaveBar::~QuicksaveBar() = default;

const ContentSet &QuicksaveBar::content() const {
    return _display ? _display->form.content : *_shared.content;
}

void QuicksaveBar::setSlots(const QuicksaveSlots &slots) {
    replace(content(), slots, SDL_GetTicks());
}

std::span<const std::shared_ptr<Button>> QuicksaveBar::registrations() const {
    if (!_display) return {};
    return _display->view->registrations();
}

void QuicksaveBar::reload(const ContentSet &content, std::uint32_t now, const std::function<void()> &reloadPage) {
    reloadWithSlots(content, now, _display ? &_display->slots : nullptr, reloadPage);
}

void QuicksaveBar::reloadWithSlots(const ContentSet &content, std::uint32_t now, const QuicksaveSlots *slots,
                                  const std::function<void()> &reloadPage) {
    using Replacement = ButtonManager::Replacement;
    if (_display && (!_display->action.empty() || _display->pending))
        throw std::runtime_error("Quicksave widget has a pending action");
    if (slots) {
        replace(content, *slots, now, reloadPage);
        return;
    }
    if (!_display) {
        if (reloadPage) reloadPage();
        return;
    }
    Replacement replacement(_buttons, registrations());
    if (reloadPage) reloadPage();
    _display.reset();
    replacement.commit(Replacement::Interaction::Retain);
}

void QuicksaveBar::replace(const ContentSet &content, const QuicksaveSlots &slots, std::uint32_t now,
                           const std::function<void()> &reloadPage) {
    using Replacement = ButtonManager::Replacement;
    Replacement replacement(_buttons, registrations());
    auto next = std::make_shared<Display>(content, slots);
    next->view = std::make_unique<ViewList>(_renderer, ViewSource(_shared, content), _buttons, _messages,
        next->form.target, [this, weak = std::weak_ptr(next)](const std::string &action, int) {
            if (auto display = weak.lock(); display && !_messages.visible()) display->action = action;
        });

    ViewList::Model model{int(slots.size()), false, false, {}, {}};
    model.layout = ViewList::Layout::Form;
    model.allowEmpty = true;
    model.extra = {_placement == Placement::Recovery};
    model.number = [&](int row, std::string_view field) { return metadata(slots.at(row - 1), field); };
    model.cell = [&](int row, std::string_view field) {
        const auto &slot = slots.at(row - 1);
        const bool shortDate = field == "game_date_short";
        if ((!shortDate && field != "game_date_long" && field != "game_date") || !slot || !slot->date)
            throw std::runtime_error("Invalid quicksave date");
        return quicksaveDate(content, _shared.locale, slot->date, shortDate);
    };
    next->view->compose(next->form.page, "", model, now);
    if (reloadPage) reloadPage();
    _display = std::move(next);
    const auto layer = _placement == Placement::Desktop ? Replacement::Placement::PreviousLayer
                                                        : Replacement::Placement::Front;
    replacement.commit(Replacement::Interaction::Retain, layer);
}

std::optional<unsigned> QuicksaveBar::takeRequest() {
    if (!_display || _display->action.empty()) return {};
    auto action = std::exchange(_display->action, {});
    try {
        auto command = _display->form.dispatch({"action", action}, _placement == Placement::Recovery).command;
        if (!command) return {};
        const auto &index = command->argument;
        if (command->name != "select" || index.size() != 1 || index.front() < '1' ||
            index.front() > '0' + int(_display->slots.size()))
            throw std::runtime_error("Invalid quicksave selection");
        return unsigned(index.front() - '1');
    } catch (const std::exception &) {
        _display->view->showError("hacker-elite:ui.action.failed.title", "hacker-elite:ui.action.failed.body", SDL_GetTicks());
        return {};
    }
}

void QuicksaveBar::Dialog::show(MessageBox &messages, std::uint32_t now) {
    messages.showChoices(title, body, now, std::move(choices));
}

std::optional<QuicksaveBar::Dialog> QuicksaveBar::prompt(unsigned slot, const std::optional<QuicksaveInfo> &info,
                                                       std::optional<std::uint32_t> savedDate) {
    using enum ScriptKind;
    using ViewArguments::string;
    const auto &form = _display->form;
    const auto date = savedDate.value_or(info ? info->date : 0);
    const auto text = [&](const std::string &key, const MessageArguments &values = {}) {
        return form.content.viewText(form.target, _shared.locale, key, values);
    };
    const auto bindChoice = [&](const std::string &action) -> MessageBox::Callback {
        if (action.empty()) return {};
        if (savedDate) throw std::runtime_error("Save confirmation can only dismiss");
        Operation operation;
        if (action == "save") operation = Operation::Save;
        else if (info && action == "load") operation = Operation::Load;
        else if (info && action == "delete") operation = Operation::Delete;
        else throw std::runtime_error("Invalid quicksave action");

        return [this, weak = std::weak_ptr(_display), request = Request{operation, slot, info}] {
            if (auto display = weak.lock()) {
                _messages.close();
                display->pending = request;
            }
        };
    };
    const std::array<ScriptValue, 5> args{form.page, std::string(savedDate ? "confirmation" : "selected"),
                                          false, info.has_value(), date != 0};
    std::optional<Dialog> dialog;
    std::optional<ViewCommand> command;
    MessageArguments titleArguments, bodyArguments;
    const auto addArgument = [&](auto args, MessageArgument value) {
        const auto &part = string(args[0]);
        if (dialog || (part != "title" && part != "body")) throw std::runtime_error("Invalid quicksave dialog argument");
        auto &arguments = part == "title" ? titleArguments : bodyArguments;
        const auto &name = string(args[1]);
        if (name.empty() || name.size() > 64 || arguments.size() >= 16 ||
            !arguments.emplace(name, std::move(value)).second)
            throw std::runtime_error("Invalid or duplicate quicksave dialog argument");
    };
    const auto state = form.content.invokeView(form.target, "handle", args, {
        Engine::commandBinding(command),
        {"dialog_date", {String}, String, [&](auto a) -> ScriptValue {
            const auto &format = string(a[0]);
            if (!date || (format != "short" && format != "long"))
                throw std::runtime_error("Invalid quicksave dialog date");
            return quicksaveDate(form.content, _shared.locale, date, format == "short").message.text;
        }},
        {"dialog_slot", {}, Integer, [&](auto) -> ScriptValue { return std::int64_t(slot + 1); }},
        {"dialog_text_arg", {String, String, String}, Nil, [&](auto a) -> ScriptValue {
            addArgument(a, string(a[2]));
            return {};
        }},
        {"dialog_integer_arg", {String, String, Integer}, Nil, [&](auto a) -> ScriptValue {
            addArgument(a, std::get<std::int64_t>(a[2]));
            return {};
        }},
        {"dialog_with_args", {String, String}, Nil, [&](auto a) -> ScriptValue {
            if (dialog) throw std::runtime_error("Duplicate quicksave dialog");
            dialog.emplace(Dialog{text(string(a[0]), titleArguments), text(string(a[1]), bodyArguments), {}});
            titleArguments.clear();
            bodyArguments.clear();
            return {};
        }},
        {"dialog", {String, String}, Nil, [&](auto a) -> ScriptValue {
            if (dialog || !titleArguments.empty() || !bodyArguments.empty())
                throw std::runtime_error("Invalid legacy quicksave dialog");
            MessageArguments title, body;
            if (date)
                title.emplace("timestamp", quicksaveDate(form.content, _shared.locale, date, false).message.text);
            if (savedDate) body.emplace("slot", std::int64_t(slot + 1));
            dialog.emplace(Dialog{text(string(a[0]), title), text(string(a[1]), body), {}});
            return {};
        }},
        {"choice", {String, String}, Nil, [&](auto a) -> ScriptValue {
            if (!dialog || dialog->choices.size() == 4) throw std::runtime_error("Invalid quicksave choices");
            dialog->choices.push_back({text(string(a[0])), bindChoice(string(a[1]))});
            return {};
        }}
    });
    if (state != form.page || (dialog && dialog->choices.empty()) ||
        !titleArguments.empty() || !bodyArguments.empty())
        throw std::runtime_error("Invalid quicksave dialog");
    if (command) {
        if (dialog || info || savedDate || command->name != "save" || !command->argument.empty())
            throw std::runtime_error("Invalid immediate quicksave command");
        _display->pending = Request{Operation::Save, slot, {}};
    }
    return dialog;
}

void QuicksaveBar::select(unsigned slot, const std::optional<QuicksaveInfo> &info, std::uint32_t now) {
    if (auto dialog = prompt(slot, info, {})) dialog->show(_messages, now);
}

std::optional<QuicksaveBar::Request> QuicksaveBar::takeOperation() {
    if (!_display) return {};
    return std::exchange(_display->pending, {});
}

std::optional<QuicksaveBar::Dialog> QuicksaveBar::confirmation(unsigned slot, std::uint32_t date) {
    return prompt(slot, {}, date);
}

std::optional<QuicksaveBar::RecoverySlot> QuicksaveBar::takeRecoveryRequest() {
    const auto slot = takeRequest();
    if (!slot) return {};
    const auto &info = _display->slots.at(*slot);
    if (!info || !info->date) return {};
    return RecoverySlot{*slot, *info};
}

void QuicksaveBar::draw() {
    if (_display) _display->view->draw();
}
}
