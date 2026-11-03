// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/login_retirement.h"

#include <algorithm>
#include <iterator>
#include <variant>

namespace HackerElite {
namespace {
constexpr auto behavior = "org.hackerelite.base:login.retire-agent";
enum class DialogKind { Message, Confirmation };
struct Dialog { CatalogSelection title, body; DialogKind kind; };
struct Changes { std::optional<std::string> retire; bool refresh = false; };
using Effect = std::variant<Dialog, Changes>;
}

struct LoginRetirement::State : std::enable_shared_from_this<State> {
    State(const IcuData &runtime, const ContentSet &selection, std::string language, ButtonManager &controls,
          MessageBox &dialogs, LoginRoster &rows, const ProfileDirectory *directory,
          const ProfileRetirement *files, ScriptCancellation token)
        : data(runtime), content(&selection), locale(std::move(language)), buttons(&controls), messages(&dialogs),
          roster(&rows), profiles(directory), storage(files), cancellation(std::move(token)),
          failure{selection.catalogs().lookup(locale, "org.hackerelite.base:ui.action.failed.title"),
                  selection.catalogs().lookup(locale, "org.hackerelite.base:ui.action.failed.body"), DialogKind::Message},
          name(controls.get("userid_name")) {}
    IcuData data;
    const ContentSet *content;
    std::string locale;
    ButtonManager *buttons;
    MessageBox *messages;
    LoginRoster *roster;
    const ProfileDirectory *profiles;
    const ProfileRetirement *storage;
    ScriptCancellation cancellation;
    Dialog failure;
    std::weak_ptr<Button> name, ownedDialog;
    std::unique_ptr<BehaviorInstance> instance;
    std::optional<Effect> staged;
    std::optional<std::string> error;
    std::optional<RetirementResult> result;
    bool invoking = false, cancelled = false, failed = false;

    void activeCall() const {
        if (!invoking || cancelled) throw std::runtime_error("login-retirement-v1 requires an exported invocation");
    }
    Changes &changes() {
        activeCall();
        if (!staged) staged = Changes{};
        auto *value = std::get_if<Changes>(&*staged);
        if (!value) throw std::runtime_error("Cannot mix retirement changes and dialog requests");
        return *value;
    }
    void dialog(Dialog requested) {
        activeCall();
        if (staged) throw std::runtime_error("Retirement already has a staged request");
        staged = std::move(requested);
    }
    Dialog formatted(std::span<const ScriptValue> arguments, DialogKind kind) const {
        auto title = content->lookup(behavior, locale, std::get<std::string>(arguments[0]));
        auto body = content->format(behavior, locale, std::get<std::string>(arguments[1]), {{"agent", std::get<std::string>(arguments[2])}});
        return {std::move(title), std::move(body), kind};
    }
    void closeOwned() {
        if (const auto title = ownedDialog.lock(); title && buttons->contains(title)) messages->close();
        ownedDialog.reset();
    }
    void respond() {
        const auto title = ownedDialog.lock();
        if (!title || !buttons->contains(title)) return;
        closeOwned();
        invoke("confirm");
    }
    void commit() {
        if (!staged) return;
        if (const auto *dialog = std::get_if<Dialog>(&*staged)) {
            const auto weak = weak_from_this();
            const auto now = static_cast<std::uint32_t>(SDL_GetTicks());
            const bool opened = dialog->kind == DialogKind::Confirmation
                ? messages->showYesNo(dialog->title, dialog->body, now, [weak] { if (const auto state = weak.lock()) state->respond(); })
                : messages->show(dialog->title, dialog->body, now);
            if (!opened) throw std::runtime_error("Retirement message box is already visible");
            ownedDialog = buttons->get("msgbox_title");
        } else {
            const auto &requested = std::get<Changes>(*staged);
            if (requested.retire) {
                if (storage) result = storage->retire(*requested.retire);
                else result = RetirementResult{RetirementStage::Validate, std::make_error_code(std::errc::operation_not_permitted), {}, {}, {}};
            }
            if (requested.refresh) roster->refresh(profiles ? profiles->list() : ProfileListing{});
        }
    }
    void invoke(std::string_view operation) {
        if (cancelled || failed || (cancellation && cancellation->load())) return;
        const auto field = name.lock();
        if (!field || !buttons->contains(field)) return;
        if (invoking) throw std::logic_error("Retirement is already running");
        staged.reset(); invoking = true;
        struct Invocation {
            State *state;
            explicit Invocation(State &value) : state(&value) {}
            Invocation(const Invocation &) = delete;
            Invocation &operator=(const Invocation &) = delete;
            ~Invocation() { state->invoking = false; state->staged.reset(); }
        } invocation(*this);
        try {
            const TextBuffer valid(data, field->caption);
            const std::array<ScriptValue, 1> arguments{field->caption};
            instance->invoke(operation, arguments, cancellation);
            if (!cancelled && !(cancellation && cancellation->load())) commit();
        } catch (const std::exception &diagnostic) {
            instance->cancel();
            if (cancelled || (cancellation && cancellation->load())) return;
            failed = true; error = diagnostic.what();
            messages->show(failure.title, failure.body, static_cast<std::uint32_t>(SDL_GetTicks()));
        }
    }
};

LoginRetirement::LoginRetirement(const IcuData &data, const ContentSet &content, std::string locale,
                                 ButtonManager &buttons, MessageBox &messages, LoginRoster &roster,
                                 const ProfileDirectory *profiles, const ProfileRetirement *storage, ScriptCancellation cancellation) {
    const auto icon = buttons.get("retireagent"), label = buttons.get("retireagent_text");
    if (!icon || !label || !buttons.get("userid_name")) throw std::invalid_argument("Retirement requires registered controls");
    const auto selected = content.behavior(behavior);
    const auto expected = "Retirement provider '" + selected.provider + "', script '" + selected.declaration.script
        + "' requires login-retirement-v1 and activate/confirm(string) -> nil";
    if (!selected.requirements.contains("login-retirement-v1") || selected.declaration.exports.size() != 2)
        throw std::runtime_error(expected);
    for (const auto operation : {"activate", "confirm"}) {
        const auto found = selected.declaration.exports.find(operation);
        if (found == selected.declaration.exports.end() || found->second.arguments != std::vector{ScriptKind::String}
            || found->second.result != ScriptKind::Nil) throw std::runtime_error(expected);
    }
    _state = std::make_shared<State>(data, content, std::move(locale), buttons, messages, roster, profiles, storage, std::move(cancellation));
    const std::weak_ptr<State> weak = _state;
    const auto owner = [weak] {
        const auto state = weak.lock();
        if (!state) throw std::runtime_error("Retirement owner is no longer active");
        state->activeCall(); return state;
    };
    const std::vector<ScriptKind> textPair{ScriptKind::String, ScriptKind::String};
    const std::vector<ScriptKind> prompt{ScriptKind::String, ScriptKind::String, ScriptKind::String};
    std::vector<ScriptHostFunction> host{
        {"prefix", {ScriptKind::String, ScriptKind::Integer}, ScriptKind::String, [owner](std::span<const ScriptValue> args) -> ScriptValue {
            const auto state = owner(); const auto &text = std::get<std::string>(args[0]); const auto limit = std::get<std::int64_t>(args[1]);
            if (limit < 0) throw std::invalid_argument("Prefix byte limit must be nonnegative");
            const TextBuffer valid(state->data, text);
            const auto end = std::upper_bound(valid.byteOffsets().begin(), valid.byteOffsets().end(), static_cast<std::uint64_t>(limit));
            return text.substr(0, *std::prev(end));
        }},
        {"agent_exists", {ScriptKind::String}, ScriptKind::Boolean, [owner](std::span<const ScriptValue> args) -> ScriptValue {
            const auto state = owner(); const auto &name = std::get<std::string>(args[0]); const TextBuffer valid(state->data, name);
            const auto listing = state->profiles ? state->profiles->list() : ProfileListing{};
            if (listing.error) throw std::runtime_error("Retirement roster scan failed");
            return std::any_of(listing.entries.begin(), listing.entries.end(), [&](const auto &entry) { return entry.name == name; });
        }},
        {"retirement_available", {}, ScriptKind::Boolean, [owner](std::span<const ScriptValue>) -> ScriptValue {
            const auto state = owner(); return bool(state->profiles && state->storage);
        }},
        {"show_message", textPair, ScriptKind::Nil, [owner](std::span<const ScriptValue> args) -> ScriptValue {
            const auto state = owner();
            auto title = state->content->lookup(behavior, state->locale, std::get<std::string>(args[0]));
            auto body = state->content->lookup(behavior, state->locale, std::get<std::string>(args[1]));
            state->dialog({std::move(title), std::move(body), DialogKind::Message}); return {};
        }},
        {"show_prompt", prompt, ScriptKind::Nil, [owner](std::span<const ScriptValue> args) -> ScriptValue {
            const auto state = owner(); state->dialog(state->formatted(args, DialogKind::Message)); return {};
        }},
        {"show_confirmation", prompt, ScriptKind::Nil, [owner](std::span<const ScriptValue> args) -> ScriptValue {
            const auto state = owner(); state->dialog(state->formatted(args, DialogKind::Confirmation)); return {};
        }},
        {"retire_agent", {ScriptKind::String}, ScriptKind::Nil, [owner](std::span<const ScriptValue> args) -> ScriptValue {
            const auto state = owner(); const auto &name = std::get<std::string>(args[0]); const TextBuffer valid(state->data, name);
            auto &changes = state->changes();
            if (changes.retire || changes.refresh) throw std::runtime_error("Retirement requires one retire request before refresh");
            changes.retire = name; return {};
        }},
        {"refresh_roster", {}, ScriptKind::Nil, [owner](std::span<const ScriptValue>) -> ScriptValue {
            const auto state = owner(); auto &changes = state->changes();
            if (changes.refresh) throw std::runtime_error("Duplicate retirement refresh request");
            changes.refresh = true; return {};
        }}
    };
    _state->instance = content.activate(behavior, std::move(host), _state->cancellation);
    const auto callback = [weak](Button &) { if (const auto state = weak.lock()) state->invoke("activate"); };
    icon->on(PointerAction::Up, callback); label->on(PointerAction::Up, callback);
}
LoginRetirement::~LoginRetirement() { cancel(); }
void LoginRetirement::cancel() { _state->cancelled = true; _state->closeOwned(); if (_state->instance) _state->instance->cancel(); }
std::optional<std::string> LoginRetirement::takeError() { return std::exchange(_state->error, {}); }
std::optional<RetirementResult> LoginRetirement::takeResult() { return std::exchange(_state->result, {}); }
const std::string &LoginRetirement::provider() const { return _state->instance->provider(); }

} // namespace HackerElite
