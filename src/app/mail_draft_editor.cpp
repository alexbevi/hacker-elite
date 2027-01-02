// SPDX-License-Identifier: GPL-3.0-or-later

#include "app/mail_draft_editor.h"
#include "app/view_form.h"
#include "game/game_session.h"
#include "app/view_audio.h"
#include "app/view_canvas.h"
#include "ui/restore_clip.h"
#include "game/session_command.h"
#include "ui/text_input_owner.h"
#include "ui/caption_reveal.h"
#include "ui/mail_picker.h"
#include "i18n/text_buffer.h"
#include <algorithm>
#include <cmath>
#include <ctime>
#include <utility>

namespace HackerElite {
namespace {
using namespace ViewArguments;
using Args = std::span<const ScriptValue>;
constexpr std::array<std::size_t, 3> byteLimits{127, 127, 32768};
constexpr std::array<std::string_view, 3> fieldRoles{"to", "subject", "body"};
void check(bool ok) {
    if (!ok)
        throw std::runtime_error(SDL_GetError());
}
void validate(const IcuData &data, std::string_view value, std::size_t maximum) {
    if (value.size() > maximum)
        throw std::runtime_error("Draft field exceeds its byte limit");
    TextBuffer text(data, std::string(value));
}
bool acceptsText(ScriptProgram &policy, std::size_t field, std::string_view committed) {
    const std::array<ScriptValue, 2> args{std::string(fieldRoles.at(field)), std::string(committed)};
    ScriptValue result;
    try {
        result = policy.invoke("accept", args);
    } catch (const std::exception &) {
        throw std::runtime_error("Composer committed text policy evaluation failed");
    }
    const auto *accepted = std::get_if<bool>(&result);
    if (!accepted) throw std::runtime_error("Composer committed text policy must return a boolean");
    return *accepted;
}
std::unique_ptr<ScriptProgram> selectTextPolicy(const ContentSet &content) {
    constexpr auto target = "hacker-elite:mail-composer-commit";
    constexpr ScriptLimits limits{.instructions = 500000};
    auto probe = content.activateView(target, {}, limits);
    const std::array<std::string, 1> exports{"accept"};
    probe->requireExports(exports);
    for (std::size_t field = 0; field < fieldRoles.size(); ++field)
        acceptsText(*probe, field, {});
    return content.activateView(target, {}, limits);
}
struct AttachmentLabel {
    std::size_t index;
    std::string empty, attached, argument;
};
struct Choice {
    std::string value;
    std::uint32_t duration;
};
struct Composition {
    std::size_t field, first, cursor, last;
};
} // namespace
struct MailDraftEditor::State : std::enable_shared_from_this<State> {
    SDL_Renderer *renderer;
    SDL_Window *window;
    const IcuData *data;
    ViewForm &form;
    ViewCanvas *canvas;
    std::optional<AttachmentLabel> attachment;
    std::optional<PlaySound> closeSound;
    const FontSet *fonts;
    const Theme *theme;
    ButtonManager *buttons;
    MessageBox *messages;
    GameSession *session;
    std::string locale;
    std::function<bool()> current;
    std::vector<MissionClaim> claims;
    bool reference, failed = false, cancelled = false, requested = false, windowFocused = true;
    std::uint32_t now;
    std::array<std::uint32_t, 3> captionStarts{};
    std::array<SDL_Rect, 3> fieldBounds{};
    std::array<std::shared_ptr<Button>, 3> fields;
    std::array<std::optional<WrappedText>, 2> text, cursors, previews;
    std::unique_ptr<ScrollText> body;
    std::unique_ptr<MailPicker> addresses, files;
    bool filesInFront = false;
    ButtonBackgrounds backgrounds;
    TextRenderer glyphs;
    TextInputOwner input;
    std::optional<std::size_t> active;
    std::optional<Composition> composition;
    std::unique_ptr<ScriptProgram> preeditRoute;
    std::unique_ptr<ScriptProgram> textPolicy;
    std::array<std::unique_ptr<CaptionReveal>, 3> captions;
    std::array<bool, 3> captionWrites{};
    std::optional<SessionDraft> sendRequest;
    std::weak_ptr<Button> dialog;
    std::optional<std::string> error;
    Rgb foreground, hover, pressed;

    State(SDL_Renderer &r, const CatalogLoginData &shared, ViewForm &view, ButtonManager &b, MessageBox &m,
          GameSession &s, const SessionDraft &draft, std::uint32_t time, std::function<bool()> isCurrent)
        : renderer(&r), window(SDL_GetRenderWindow(&r)), data(&shared.data), form(view), canvas(&view.canvas()),
          fonts(&shared.assets->fonts), theme(&shared.assets->theme), buttons(&b), messages(&m), session(&s),
          locale(shared.locale), current(std::move(isCurrent)), claims(draft.claims),
          reference(!shared.localized && locale == "en"), now(time),
          backgrounds(r, *theme), glyphs(r, fonts->cascade(FontRole::Small)), input(*window),
          preeditRoute(view.content().activateView("hacker-elite:mail-composer-preedit")),
          textPolicy(selectTextPolicy(view.content())),
          foreground(theme->color("DefaultText").rgb()), hover(theme->color("ButtonHighlightedB").rgb()),
          pressed(theme->color("ButtonClickedB").rgb()) {
        static const std::array<std::string, 1> exports{"handle"};
        preeditRoute->requireExports(exports);
        input.trackCaret(b, [this] { return live() && caretField().has_value(); });
    }
    ~State() { cancel(); }
    bool live() const { return !cancelled && current(); }
    bool registered() const {
        return (!files || files->registered()) && (!addresses || addresses->registered()) &&
               buttons->contains(fields[0]) && buttons->contains(fields[1]) &&
               std::ranges::all_of(canvas->registrations(), [&](const auto &c) { return buttons->contains(c); }) &&
               (!body ||
                std::ranges::all_of(body->registrations(), [&](const auto &c) { return buttons->contains(c); }));
    }
    void cancel() {
        cancelled = true;
        stopCaptions();
        requested = false;
        sendRequest.reset();
        input.stop();
        composition.reset();
        addresses.reset();
        files.reset();
        canvas = nullptr;
        body.reset();
        for (unsigned i = 0; i < 2; ++i)
            if (fields[i]) buttons->remove(fields[i]);
        if (auto owned = dialog.lock(); owned && buttons->contains(owned))
            messages->close();
        dialog.reset();
    }
    CatalogSelection catalog(const std::string &key, const MessageArguments &args = {}) const {
        return form.content().viewText(form.target(), locale, key, args);
    }
    std::string tip(const ScriptValue &key) const {
        auto result = string(key).empty() ? std::string{} : catalog(string(key)).message.text;
        buttons->validateTooltip(result);
        return result;
    }
    ViewCanvas::Caption fileCaption(const FileData *file) const {
        const auto &label = attachment.value();
        auto value = file ? catalog(label.attached, {{label.argument, file->title}}) : catalog(label.empty);
        return canvas->prepareCaption(label.index, value, RemoteTextStyle::Button);
    }
    WrappedTextInput raw(std::string value) const { return {std::move(value), locale, reference}; }
    std::optional<std::size_t> focused() const {
        if (!live() || failed || messages->visible() || !windowFocused)
            return {};
        const auto current = buttons->highlighted();
        for (std::size_t i = 0; i < fields.size(); ++i)
            if (current == fields[i] && buttons->contains(current))
                return i;
        return {};
    }
    void cancelComposition() {
        if (!composition)
            return;
        const auto index = composition->field;
        input.clearComposition();
        composition.reset();
        if (index == 2)
            body->restorePreview();
        else
            previews[index].reset();
    }
    bool deliverEditingKey(const std::string &key) {
        if (!composition) return true;
        const std::array<ScriptValue, 1> args{key};
        const auto action = std::get<std::string>(preeditRoute->invoke("handle", args));
        if (action == "hold") return false;
        if (action != "cancel" && action != "cancel-and-deliver")
            throw std::runtime_error("Unexpected composer preedit route");

        cancelComposition();
        if (action == "cancel-and-deliver") return true;
        synchronize();
        return false;
    }
    std::string fit(std::size_t index, const std::string &value) const {
        if (value.size() > 65536)
            throw std::runtime_error("Composer prefill exceeds its text limit");
        TextBuffer text(*data, value);
        const auto &offsets = text.byteOffsets();
        return text.text().substr(0, *std::prev(std::upper_bound(offsets.begin(), offsets.end(), byteLimits[index])));
    }
    SessionDraft draft() const {
        SessionDraft value{fields[0]->caption, fields[1]->caption, fields[2]->caption,
                           session->state()->draft.attachment, claims};
        for (unsigned i = 0; i < 3; ++i)
            validate(*data, fields[i]->caption, byteLimits[i]);
        value.validate();
        return value;
    }
    void attach(const std::string &title) {
        const auto &bank = session->state()->gateway.files;
        bank.validate();
        for (const auto &entry : bank.entries()) {
            if (!entry || entry->data.title != title) continue;
            auto next = draft();
            next.attachment = entry->data;
            auto label = fileCaption(&entry->data);
            auto command = prepareSessionCommand(*session, StoreSessionDraft{std::move(next)});
            canvas->publishCaption(std::move(label));
            command.commit(*session);
            return;
        }
    }
    void stopCaptions() {
        for (auto &caption : captions)
            caption.reset();
    }
    void present(std::array<std::optional<std::string>, 3> values) {
        std::array<std::optional<WrappedText>, 2> prepared, marked;
        for (unsigned i = 0; i < 2; ++i)
            if (values[i]) {
                prepared[i] = prepareWrappedText(*data, *fonts, raw(*values[i]), fieldBounds[i]);
                marked[i] = prepareWrappedText(*data, *fonts, raw(*values[i] + "_"), fieldBounds[i]);
            }
        if (composition && values[composition->field])
            cancelComposition();
        // Body preparation may fail; headers and retained metadata still hold accepted values.
        if (values[2])
            body->setText(raw(*values[2]));
        for (unsigned i = 0; i < 2; ++i)
            if (values[i]) {
                text[i] = std::move(prepared[i]);
                cursors[i] = std::move(marked[i]);
                previews[i].reset();
                fields[i]->caption.swap(*values[i]);
            }
    }
    void show(std::size_t index, std::string value, bool preview) {
        if (!preview) {
            std::array<std::optional<std::string>, 3> values;
            values[index] = std::move(value);
            present(std::move(values));
        } else if (index == 2)
            body->setText(raw(std::move(value)), TextPublication::Preview);
        else {
            auto selected = raw(std::move(value));
            selected.referenceEnglish = false;
            previews[index] = prepareWrappedText(*data, *fonts, selected, fieldBounds[index]);
        }
    }
    void clear(const std::string &blank) {
        auto label = fileCaption(nullptr);
        auto command = prepareSessionCommand(*session, StoreSessionDraft{SessionDraft{blank, blank, blank, {}}});
        present({blank, blank, blank});
        stopCaptions();
        canvas->publishCaption(std::move(label));
        command.commit(*session);
        claims.clear();
    }
    void failure(const std::exception &why) {
        if (failed)
            return;
        for (auto &preview : previews)
            preview.reset();
        if (body)
            body->restorePreview();
        failed = true;
        stopCaptions();
        requested = false;
        input.stop();
        composition.reset();
        error = why.what();
        if (messages->showError(form.content().catalogs().lookup(locale, "hacker-elite:ui.action.failed.title"),
                           form.content().catalogs().lookup(locale, "hacker-elite:ui.action.failed.body"), now))
            dialog = buttons->get("msgbox_title");
    }
    void reject() {
        if (messages->showError(form.content().catalogs().lookup(locale, "hacker-elite:ui.input.rejected.title"),
                           form.content().catalogs().lookup(locale, "hacker-elite:ui.input.rejected.body"), now))
            dialog = buttons->get("msgbox_title");
    }
    void validateCaption(std::size_t index, const std::string &target) const {
        auto layout = prepareWrappedText(*data, *fonts, raw(target), fieldBounds[index]);
        if (index == 2 && layout.shaped)
            for (const auto &line : layout.shaped->lines)
                if (line.shaped.overflow || line.right - line.left > layout.shaped->bounds.w)
                    throw std::runtime_error("Composer prefill has an unbreakable body line");
        if (index < 2)
            prepareWrappedText(*data, *fonts, raw(target + "_"), fieldBounds[index]);
    }
    void stageCaption(std::size_t index, std::string target, std::uint32_t duration) {
        validateCaption(index, target);
        auto caption = std::make_unique<CaptionReveal>(*data, fields[index]->caption);
        const bool writes = !target.empty();
        caption->start(std::move(target), now, duration);
        captionWrites[index] = writes;
        captionStarts[index] = now;
        captions[index] = std::move(caption);
    }
    void compose(const CatalogLoginData &shared, const SessionDraft &initial, const MailPrefill *reply) {
        using enum ScriptKind;
        auto host = canvas->bindings();
        host.push_back(ViewAudio::cue("close_sound", closeSound));
        host.push_back({"attachment", {String, String, String}, Nil, [&](Args a) -> ScriptValue {
            if (attachment) throw std::runtime_error("Duplicate attachment label");
            attachment = AttachmentLabel{canvas->bindCaption(), string(a[0]), string(a[1]), string(a[2])};
            canvas->publishCaption(fileCaption(initial.attachment ? &*initial.attachment : nullptr));
            return {};
        }});
        host.push_back({"field", {String, String, Integer, Integer, Integer, Integer, String}, Nil,
            [&](Args a) -> ScriptValue {
                const auto &name = string(a[0]);
                if (name != "to" && name != "subject") throw std::runtime_error("Unknown draft field");
                const auto i = name == "to" ? 0 : 1;
                const auto &id = string(a[1]);
                if (fields[i] || id.empty() || id.size() > 256 || buttons->get(id))
                    throw std::runtime_error("Invalid or duplicate draft field");
                fieldBounds[i] = region(a.subspan(2));
                auto field = buttons->add(id, fieldBounds[i]);
                fields[i] = field;
                field->tooltip = tip(a[6]);
                field->on(PointerAction::Down, {});
                field->on(PointerAction::Up, {});
                buttons->makeEditable(id);
                show(i, i == 0 ? initial.to : initial.subject, false);
                return {};
            }});
        host.push_back({"editor", {String, Integer, Integer, Integer, Integer, String, String, String}, Nil,
            [&](Args a) -> ScriptValue {
                const auto &id = string(a[0]);
                if (body || id.empty() || id.size() > 240) throw std::runtime_error("Invalid or duplicate editor");
                body = std::make_unique<ScrollText>(*renderer, *data, *fonts, *theme, *buttons, *shared.resources,
                    id, region(a.subspan(1)), raw(initial.body), ScrollBarText{tip(a[5]), tip(a[6]), tip(a[7])},
                    ScrollTextOptions{true});
                fields[2] = buttons->get(id + " box");
                fieldBounds[2] = fields[2]->bounds;
                return {};
            }});
        std::array<std::string, 3> targets;
        if (reply) {
            targets = {fit(0, reply->to), fit(1, reply->subject), fit(2, reply->body)};
            SessionDraft{targets[0], targets[1], targets[2], {}, reply->claims}.validate();
            claims = reply->claims;
        }
        host.push_back({"prefill", {Integer, Integer, Integer}, Nil, [&](Args a) -> ScriptValue {
            if (!reply || captions[0] || !fields[0] || !fields[1] || !fields[2])
                throw std::runtime_error("Expected a reply and three draft fields");
            if (reply->clearRecipient) show(0, {}, false);
            for (std::size_t i = 0; i < targets.size(); ++i)
                stageCaption(i, targets[i], number(a[i], 0, 65536 * 50));
            return {};
        }});
        const std::array<ScriptValue, 6> args{form.page(), std::string("form"), bool(reply),
            std::int64_t(targets[0].size()), std::int64_t(targets[1].size()), std::int64_t(targets[2].size())};
        if (form.content().invokeView(form.target(), "compose", args, std::move(host)) != "form" ||
            !attachment || !fields[0] || !fields[1] || !fields[2] || (reply && !captions[0]) || !live())
            throw std::runtime_error("Incomplete composer view");
        canvas->draw(true);
    }

    std::optional<ViewCommand> dispatch(std::string_view action, bool editing = false) const {
        if (!registered()) throw std::runtime_error("Composer registrations changed");
        auto command = form.handle({{editing ? "key" : "action", std::string(action)}},
                                   {bool(addresses), bool(files), editing}).command;
        if (command && command->name != "clear" && !command->argument.empty())
            throw std::runtime_error("Unexpected composer argument");
        if (!live()) throw std::runtime_error("Composer owner changed");
        return command;
    }

    void choose(bool contact, const Choice &choice) {
        if (!live() || failed || messages->visible() || sendRequest || requested) return;
        try {
            const auto command = dispatch(contact ? "selected-contact" : "selected-file");
            if (!command) return;
            if (contact && command->name == "address")
                stageCaption(0, fit(0, choice.value), choice.duration);
            else if (!contact && command->name == "attach")
                attach(choice.value);
            else if (command->name != "dismiss")
                throw std::runtime_error("Unexpected picker selection");
            (contact ? addresses : files).reset();
        } catch (const std::exception &why) {
            failure(why);
        }
    }

    void openPicker(bool contact) {
        using enum ScriptKind;
        std::vector<std::string> values;
        const auto &model = *session->state();
        if (contact) {
            for (const auto &mission : model.missions) values.push_back(mission.contact);
        } else {
            model.gateway.files.validate();
            for (const auto &entry : model.gateway.files.entries())
                if (entry) values.push_back(entry->data.title);
        }
        if (values.size() > 256) throw std::runtime_error("Picker snapshot exceeds its limit");
        std::optional<MailPickerLayout> layout;
        std::vector<MailPickerRow> rows;
        std::vector<Choice> choices;
        const std::array<ScriptValue, 3> args{form.page(), std::string(contact ? "contacts" : "files"),
                                               std::int64_t(values.size())};
        auto role = form.content().invokeView(form.target(), "compose", args, {
            {"picker", {String, Integer, Integer, Integer, Integer, Integer}, Nil, [&](Args a) -> ScriptValue {
                if (layout) throw std::runtime_error("Duplicate picker layout");
                layout = MailPickerLayout{string(a[0]), region(a.subspan(1)), number(a[5], -768, 768)};
                return {};
            }},
            {"value", {Integer}, String, [&](Args a) { return values.at(number(a[0], 1, int(values.size())) - 1); }},
            {"row", {Integer, String, String, String, Integer, Integer}, Nil, [&](Args a) -> ScriptValue {
                if (!layout || rows.size() >= 256) throw std::runtime_error("Invalid picker row");
                const int index = number(a[0], 0, int(values.size()));
                std::optional<std::size_t> key;
                MessageArguments arguments;
                if (index) {
                    const auto &value = values[index - 1];
                    key = choices.size();
                    choices.push_back({value, std::uint32_t(number(a[5], 0, 65536 * 50))});
                    if (!string(a[2]).empty()) arguments.emplace(string(a[2]), value);
                }
                auto label = prepareRemoteText(*data, *fonts, catalog(string(a[1]), arguments),
                                               RemoteTextStyle::Button, layout->anchor, reference);
                rows.push_back({key, std::move(label), tip(a[3]), std::uint32_t(number(a[4], 0, 60000))});
                return {};
            }},
        });
        if (role != "picker" || !layout || rows.empty() || !live()) throw std::runtime_error("Incomplete picker");
        auto next = std::make_unique<MailPicker>(*renderer, *fonts, *theme, *buttons, std::move(*layout),
            std::move(rows), now, [weak = weak_from_this(), contact, choices = std::move(choices)](std::size_t i) {
                if (auto s = weak.lock()) s->choose(contact, choices.at(i));
            });
        next->draw();
        (contact ? addresses : files) = std::move(next);
        filesInFront = !contact;
    }

    void activate(const std::string &action) {
        if (!live() || failed || messages->visible() || sendRequest || requested) return;
        try {
            const auto command = dispatch(action);
            if (!command) return;
            const auto &name = command->name;
            if (name == "close") requested = true;
            else if (name == "clear") clear(command->argument);
            else if (name == "send") sendRequest = draft();
            else if (name == "contacts" && !addresses) openPicker(true);
            else if (name == "files" && !files) openPicker(false);
            else if (name == "hide-contacts") addresses.reset();
            else if (name == "hide-files") files.reset();
            else throw std::runtime_error("Unexpected composer command");
        } catch (const std::exception &why) {
            failure(why);
        }
    }
    std::optional<std::size_t> caretField() const {
        const auto field = focused();
        if (!field || *field >= 2 || composition || buttons->state(fields[*field]) == ButtonState::Pressed)
            return {};
        return field;
    }
    void synchronize() {
        const auto desired = focused();
        if (composition && (!desired || *desired != composition->field))
            cancelComposition();
        if (active != desired || (desired && !input.owns())) {
            input.stop();
            active.reset();
            if (desired) {
                const auto properties = SDL_CreateProperties();
                check(properties != 0);
                struct Properties {
                    SDL_PropertiesID id;
                    ~Properties() { SDL_DestroyProperties(id); }
                } cleanup{properties};
                check(SDL_SetNumberProperty(properties, SDL_PROP_TEXTINPUT_TYPE_NUMBER, SDL_TEXTINPUT_TYPE_TEXT));
                check(SDL_SetBooleanProperty(properties, SDL_PROP_TEXTINPUT_MULTILINE_BOOLEAN, true));
                check(SDL_SetNumberProperty(properties, SDL_PROP_TEXTINPUT_CAPITALIZATION_NUMBER, SDL_CAPITALIZE_NONE));
                check(SDL_SetBooleanProperty(properties, SDL_PROP_TEXTINPUT_AUTOCORRECT_BOOLEAN, false));
                input.start(properties);
                active = desired;
            }
        }
        if (!desired)
            return;
        const auto index = *desired;
        const auto area = fields[index]->bounds;
        const auto offset = composition ? composition->cursor : fields[index]->caption.size();
        auto caret =
            index == 2 ? body->caret(offset) : (previews[index] ? *previews[index] : *text[index]).caret(offset, 0);
        caret.x = std::clamp(caret.x, area.x, area.x + area.w - 1);
        caret.y = std::clamp(caret.y, area.y, area.y + area.h - 1);
        float x, y, right, bottom, cx, cy;
        check(SDL_RenderCoordinatesToWindow(renderer, float(area.x), float(area.y), &x, &y));
        check(SDL_RenderCoordinatesToWindow(renderer, float(area.x + area.w), float(area.y + area.h), &right, &bottom));
        check(SDL_RenderCoordinatesToWindow(renderer, float(caret.x), float(caret.y), &cx, &cy));
        const SDL_Rect rect{int(std::floor(x)), int(std::floor(y)), int(std::ceil(right) - std::floor(x)),
                            int(std::ceil(bottom) - std::floor(y))};
        check(SDL_SetTextInputArea(window, &rect, int(std::floor(cx)) - rect.x));
    }
    void preedit(const SDL_TextEditingEvent &event, std::size_t index) {
        if (!event.text || !*event.text) {
            cancelComposition();
            return;
        }
        const TextBuffer value(*data, event.text);
        std::vector<std::size_t> scalars;
        for (std::size_t i = 0; i < value.text().size(); ++i)
            if ((static_cast<unsigned char>(value.text()[i]) & 0xc0) != 0x80)
                scalars.push_back(i);
        scalars.push_back(value.text().size());
        const auto start = event.start == -1 ? scalars.size() - 1 : std::size_t(event.start),
                   length = event.length == -1 ? 0 : std::size_t(event.length);
        if (start >= scalars.size() || length > scalars.size() - 1 - start)
            throw std::runtime_error("Composer IME range exceeds preedit");
        const auto prefix = fields[index]->caption.size();
        TextBuffer preview(*data, fields[index]->caption + value.text());
        const auto &offsets = preview.byteOffsets();
        const auto snap = [&](std::size_t offset, bool end) {
            return end ? *std::lower_bound(offsets.begin(), offsets.end(), offset)
                       : *std::prev(std::upper_bound(offsets.begin(), offsets.end(), offset));
        };
        show(index, preview.text(), true);
        composition = Composition{index, snap(prefix, false), snap(prefix + scalars[start], false),
                                  snap(prefix + scalars[start + length], length != 0)};
    }
};
MailDraftEditor::MailDraftEditor(SDL_Renderer &renderer, const CatalogLoginData &shared, ViewForm &view,
                                 ButtonManager &buttons, MessageBox &messages, GameSession &session,
                                 const SessionDraft &initial, std::uint32_t now, std::function<bool()> current,
                                 const MailPrefill *reply) {
    if (!current() || !SDL_GetRenderWindow(&renderer))
        throw std::runtime_error("Composer requires a booted session and window renderer");
    session.state()->validate(view.content());
    initial.validate();
    validate(shared.data, initial.to, byteLimits[0]);
    validate(shared.data, initial.subject, byteLimits[1]);
    validate(shared.data, initial.body, byteLimits[2]);
    _state = std::make_shared<State>(renderer, shared, view, buttons, messages, session, initial, now, std::move(current));
    _state->compose(shared, initial, reply);
}

void MailDraftEditor::prepareReload(const MailDraftEditor &previous) {
    const auto &old = *previous._state;
    auto &next = *_state;
    for (std::size_t i = 0; i < old.captions.size(); ++i)
        if (old.captions[i] && old.captions[i]->active())
            next.validateCaption(i, std::string(old.captions[i]->target()));
    if (old.addresses && old.files) {
        const std::array<ScriptValue, 1> args{std::string(old.filesInFront ? "files" : "contacts")};
        auto stack = next.form.content().activateView("hacker-elite:mail-composer-picker-stack");
        const auto result = stack->invoke("handle", args);
        const auto *front = std::get_if<std::string>(&result);
        if (!front || (*front != "contacts" && *front != "files"))
            throw std::runtime_error("Composer picker stack must name contacts or files");
        const bool contactsInFront = *front == "contacts";
        next.openPicker(!contactsInFront);
        next.openPicker(contactsInFront);
    } else if (old.addresses) {
        next.openPicker(true);
    } else if (old.files) {
        next.openPicker(false);
    }
    next.windowFocused = old.windowFocused;
}

void MailDraftEditor::retainReveals(MailDraftEditor &previous) noexcept {
    auto &old = *previous._state;
    _state->captions = std::move(old.captions);
    _state->captionStarts = old.captionStarts;
    _state->captionWrites = old.captionWrites;
}

std::optional<std::size_t> MailDraftEditor::focusedField() const {
    const auto &s = *_state;
    const auto focus = std::ranges::find(s.fields, s.buttons->highlighted());
    if (focus == s.fields.end()) return {};
    return std::size_t(focus - s.fields.begin());
}

void MailDraftEditor::restoreFocus(std::size_t field) { _state->buttons->highlight(_state->fields.at(field)); }
const std::optional<PlaySound> &MailDraftEditor::closeSound() const { return _state->closeSound; }
MailDraftEditor::~MailDraftEditor() = default;
void MailDraftEditor::setEventTime(std::uint32_t now) { _state->now = now; }
void MailDraftEditor::activate(const std::string &action) { _state->activate(action); }
bool MailDraftEditor::event(const SDL_Event &event) {
    auto &s = *_state;
    if (!s.live()) {
        s.cancel();
        return false;
    }
    if ((!s.failed && !s.messages->visible()) || event.type == SDL_EVENT_MOUSE_BUTTON_UP ||
        event.type == SDL_EVENT_WINDOW_FOCUS_LOST)
        s.body->event(event);
    const auto window = SDL_GetWindowID(s.window);
    if (event.type == SDL_EVENT_WINDOW_FOCUS_LOST && event.window.windowID == window)
        s.windowFocused = false;
    if (event.type == SDL_EVENT_WINDOW_FOCUS_GAINED && event.window.windowID == window)
        s.windowFocused = true;
    try {
        s.synchronize();
        const auto focused = s.focused();
        if (!focused)
            return false;
        if (event.type == SDL_EVENT_TEXT_EDITING && event.edit.windowID == window) {
            s.preedit(event.edit, *focused);
            s.synchronize();
            return true;
        }
        if (event.type == SDL_EVENT_TEXT_INPUT && event.text.windowID == window) {
            if (event.text.text) {
                const std::string_view committed(event.text.text);
                if (committed.size() > byteLimits[*focused] ||
                    std::ranges::any_of(committed, [](unsigned char c) { return (c < 32 && c != '\n') || c == 127; })) {
                    s.reject();
                    return true;
                }
                bool accepted;
                try {
                    accepted = acceptsText(*s.textPolicy, *focused, committed);
                } catch (const std::exception &why) {
                    s.failure(why);
                    return true;
                }
                if (!accepted) {
                    s.reject();
                    return true;
                }
                TextBuffer value(*s.data, s.fields[*focused]->caption);
                value.insert(event.text.text);
                validate(*s.data, value.text(), byteLimits[*focused]);
                s.show(*focused, value.text(), false);
                s.composition.reset();
            }
            s.synchronize();
            return true;
        }
        if (event.type == SDL_EVENT_KEY_DOWN && event.key.windowID == window) {
            const std::string key = SDL_GetKeyName(event.key.key);
            std::optional<ViewCommand> command;
            try {
                if (!s.deliverEditingKey(key)) return true;
                command = s.dispatch(key, true);
                if (!command) return false;
                if (command->name == "next") {
                    s.buttons->highlightNextEditable();
                    s.synchronize();
                    return true;
                }
                if (command->name != "erase" && command->name != "empty" && command->name != "newline")
                    throw std::runtime_error("Unexpected edit command");
            } catch (const std::exception &why) {
                s.failure(why);
                return true;
            }
            TextBuffer value(*s.data, s.fields[*focused]->caption);
            if (command->name == "erase") value.erasePrevious();
            else if (command->name == "empty") value.replace(0, value.graphemes(), {});
            else value.insert("\n");
            validate(*s.data, value.text(), byteLimits[*focused]);
            s.show(*focused, value.text(), false);
            s.synchronize();
            return true;
        }
    } catch (const std::exception &) {
        s.reject();
        return true;
    }
    return false;
}
void MailDraftEditor::update(std::uint32_t now) {
    auto &s = *_state;
    s.now = now;
    if (!s.live()) {
        s.cancel();
        return;
    }
    if (s.failed)
        return;
    try {
        if (!s.registered())
            throw std::runtime_error("Composer registrations changed");
        s.canvas->update(now);
        std::array<std::optional<std::string>, 3> values;
        for (unsigned i = 0; i < 3; ++i)
            if (static_cast<std::int32_t>(now - s.captionStarts[i]) >= 0 && s.captions[i] && s.captions[i]->active()) {
                s.captions[i]->update(now);
                // Empty native targets have zero rate and never overwrite user edits.
                if (s.captionWrites[i]) {
                    const auto &text = s.captions[i]->text();
                    values[i] = text;
                }
            }
        s.present(std::move(values));
        if (s.addresses)
            s.addresses->update(now);
        if (s.files)
            s.files->update(now);
        s.synchronize();
    } catch (const std::exception &why) {
        s.failure(why);
    }
}
void MailDraftEditor::synchronizeInput() {
    auto &s = *_state;
    if (!s.live()) {
        s.cancel();
        return;
    }
    try {
        s.synchronize();
    } catch (const std::exception &why) {
        s.failure(why);
    }
}
SessionDraft MailDraftEditor::draft() const {
    const auto &s = *_state;
    if (!s.live())
        throw std::runtime_error("Composer draft owner is inactive");
    return s.draft();
}
void MailDraftEditor::storeState() {
    auto &s = *_state;
    if (s.live())
        prepareSessionCommand(*s.session, StoreSessionDraft{draft()}).commit(*s.session);
}
void MailDraftEditor::draw() {
    auto &s = *_state;
    if (!s.live() || !s.registered())
        return;
    s.synchronize();
    const RestoreClip restore(s.renderer);
    check(SDL_SetRenderClipRect(s.renderer, nullptr));
    s.canvas->draw();
    const auto caret = s.caretField();
    for (unsigned i = 0; i < 2; ++i) {
        check(SDL_SetRenderClipRect(s.renderer, &s.fieldBounds[i]));
        const auto state = s.buttons->state(s.fields[i]);
        s.backgrounds.button(s.fieldBounds[i], state);
        if (state != ButtonState::Normal) {
            const auto color = state == ButtonState::Pressed ? s.pressed : s.hover;
            check(SDL_SetRenderDrawColor(s.renderer, color.r, color.g, color.b, 255));
            const auto b = s.fieldBounds[i];
            const SDL_FRect border{float(b.x), float(b.y), float(b.w), float(b.h)};
            check(SDL_RenderRect(s.renderer, &border));
        }
        const bool marker = caret == i && s.buttons->cursorVisible(std::time(nullptr));
        const auto &shown = s.previews[i] ? *s.previews[i] : *s.text[i];
        (marker ? *s.cursors[i] : shown).draw(s.glyphs, 0, s.foreground);
        if (s.composition && s.composition->field == i)
            s.previews[i]->decorate(*s.renderer, s.composition->first, s.composition->cursor, s.composition->last, 0,
                                    s.foreground);
    }
    check(SDL_SetRenderClipRect(s.renderer, nullptr));
    s.body->draw();
    if (s.composition && s.composition->field == 2)
        s.body->decorate(s.composition->first, s.composition->cursor, s.composition->last);
    if (s.files && !s.filesInFront)
        s.files->draw();
    if (s.addresses)
        s.addresses->draw();
    if (s.files && s.filesInFront)
        s.files->draw();
}
bool MailDraftEditor::animating() const {
    const auto &s = *_state;
    return s.live() && !s.failed &&
           (s.canvas->animating(s.now) || (s.files && s.files->animating()) || (s.addresses && s.addresses->animating()) ||
            std::ranges::any_of(s.captions, [](const auto &c) { return c && c->active(); }) ||
            (!s.buttons->caretPhase() && s.caretField()));
}
GameSession &MailDraftEditor::session() const { return *_state->session; }
bool MailDraftEditor::reloadable() const {
    const auto &state = *_state;
    return state.live() && state.registered() && !state.requested && !state.sendRequest;
}

std::optional<LocalPane::Command> MailDraftEditor::takeCommand() {
    auto &s = *_state;
    if (s.messages->visible() || !s.live() || s.failed) return {};
    if (auto draft = std::exchange(s.sendRequest, {})) return std::move(*draft);
    if (std::exchange(s.requested, false)) return LocalPane::Close{};
    return {};
}

std::optional<std::string> MailDraftEditor::takeError() { return std::exchange(_state->error, {}); }
std::vector<std::shared_ptr<Button>> MailDraftEditor::registrations() const {
    if (!_state->canvas) return {};
    std::vector<std::shared_ptr<Button>> result;
    result.push_back(_state->fields[0]);
    result.push_back(_state->fields[1]);
    if (_state->files) {
        auto extra = _state->files->registrations();
        result.insert(result.end(), extra.begin(), extra.end());
    }
    if (_state->addresses) {
        auto extra = _state->addresses->registrations();
        result.insert(result.end(), extra.begin(), extra.end());
    }
    if (_state->body) {
        auto extra = _state->body->registrations();
        result.insert(result.end(), extra.begin(), extra.end());
    }
    return result;
}
void MailDraftEditor::cancel() { _state->cancel(); }
} // namespace HackerElite
