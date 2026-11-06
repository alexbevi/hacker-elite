/* ScummVM - Graphic Adventure Engine
 *
 * ScummVM is the legal property of its developers, whose names
 * are too numerous to list here. Please refer to the COPYRIGHT
 * file distributed with this source distribution.
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 *
 */

#include "ui/mail_composer.h"
#include "ui/text_input_owner.h"
#include "ui/caption_reveal.h"
#include "ui/mail_picker.h"
#include "i18n/text_buffer.h"
#include <algorithm>
#include <cmath>
#include <ctime>
#include <map>
#include <utility>

namespace HackerElite {
namespace {
constexpr auto behavior = "org.hackerelite.base:desktop.compose";
constexpr SDL_Rect panel{725, 187, 296, 534};
constexpr std::array<std::string_view, 7> slots{"title", "to", "subject", "close", "clear", "send", "file"};
constexpr std::array labelBounds{SDL_Rect{728, 190, 289, 15}, SDL_Rect{728, 210, 50, 15}, SDL_Rect{728, 230, 50, 40},
                                 SDL_Rect{728, 703, 95, 15},  SDL_Rect{825, 703, 95, 15}, SDL_Rect{922, 703, 95, 15},
                                 SDL_Rect{728, 683, 289, 15}};
constexpr std::array<std::string_view, 3> fieldIds{"sendmail_to", "sendmail_subject", "sendmail_body box"};
constexpr std::array fieldBounds{SDL_Rect{780, 210, 237, 15}, SDL_Rect{780, 230, 237, 40},
                                 SDL_Rect{728, 275, 273, 403}};
constexpr std::array<std::size_t, 3> byteLimits{127, 127, 32768};
using Kind = ScriptKind;
void check(bool ok) {
    if (!ok)
        throw std::runtime_error(SDL_GetError());
}
void validate(const IcuData &data, std::string_view value, std::size_t maximum) {
    if (value.size() > maximum)
        throw std::runtime_error("Draft field exceeds its byte limit");
    TextBuffer text(data, std::string(value));
}
std::size_t field(std::string_view value) {
    if (value == "to")
        return 0;
    if (value == "subject")
        return 1;
    if (value == "body")
        return 2;
    throw std::runtime_error("Unknown draft field");
}
struct Label {
    RemoteText text;
    std::string tooltip;
};
struct Replacement {
    std::array<std::string, 3> values;
    bool clearAttachment;
    std::optional<RemoteText> file;
};
struct AddressMenu {
    std::vector<std::string> contacts;
    std::vector<MailPickerRow> rows;
};
struct FileMenu {
    std::vector<SessionSoftware> files;
    std::vector<MailPickerRow> rows;
};
struct AttachmentChange {
    std::int32_t slot;
    std::optional<SessionSoftware> file;
    RemoteText label;
};
struct Composition {
    std::size_t field, first, cursor, last;
};
} // namespace
struct MailComposer::State : std::enable_shared_from_this<State> {
    SDL_Renderer *renderer;
    SDL_Window *window;
    const IcuData *data;
    const ContentSet *content;
    const FontSet *fonts;
    const Theme *theme;
    ButtonManager *buttons;
    MessageBox *messages;
    GameSession *session;
    std::string locale, agent, call;
    std::uint64_t revision;
    SessionDraft initial;
    bool reference, failed = false, cancelled = false, requested = false, windowFocused = true;
    std::uint32_t now;
    std::array<std::uint32_t, 3> captionStarts{};
    ScriptCancellation cancellation;
    std::unique_ptr<BehaviorInstance> instance;
    std::array<std::optional<Label>, 7> labels;
    std::array<std::optional<std::string>, 3> initialFields;
    std::array<std::string, 3> inputTips;
    std::optional<ScrollBarText> scrollTips;
    std::vector<std::shared_ptr<Button>> controls;
    std::array<std::shared_ptr<Button>, 3> fields;
    std::array<std::optional<WrappedText>, 2> text, cursors, previews;
    std::unique_ptr<ScrollText> body;
    std::unique_ptr<MailPicker> addresses;
    std::vector<std::string> offeredContacts, contacts;
    std::optional<AddressMenu> addressMenu;
    bool closeAddresses = false;
    std::unique_ptr<MailPicker> files;
    std::vector<SessionSoftware> offeredFiles, fileSnapshot;
    std::optional<FileMenu> fileMenu;
    std::optional<AttachmentChange> attachmentChange;
    bool closeFiles = false, filesInFront = false;
    ButtonBackgrounds backgrounds;
    RemoteTextPainter painter;
    TextRenderer glyphs;
    TextInputOwner input;
    std::optional<std::size_t> active;
    std::optional<Composition> composition;
    std::optional<Replacement> replacement;
    std::array<std::unique_ptr<CaptionReveal>, 3> captions, stagedCaptions;
    std::array<bool, 3> captionWrites{}, stagedWrites{};
    std::optional<std::pair<CatalogSelection, CatalogSelection>> notice;
    std::weak_ptr<Button> dialog;
    std::optional<std::string> error;
    Rgb border, foreground, hover, pressed;
    bool stagedClose = false;
    State(SDL_Renderer &r, const IcuData &d, const ContentSet &c, const FontSet &f, const Theme &t, ButtonManager &b,
          MessageBox &m, GameSession &s, const SessionDraft &draft, std::string language, std::uint32_t time,
          bool force, ScriptCancellation token)
        : renderer(&r), window(SDL_GetRenderWindow(&r)), data(&d), content(&c), fonts(&f), theme(&t), buttons(&b),
          messages(&m), session(&s), locale(std::move(language)), agent(s.state()->profile.registration.name),
          revision(s.revision()), initial(draft), reference(!force && locale == "en"), now(time),
          cancellation(std::move(token)), backgrounds(r, t), painter(r, f, t), glyphs(r, f.cascade(FontRole::Small)),
          input(*window), border(t.color("PanelBorder").rgb()), foreground(t.color("DefaultText").rgb()),
          hover(t.color("ButtonHighlightedB").rgb()), pressed(t.color("ButtonClickedB").rgb()) {}
    ~State() { cancel(); }
    bool live() const {
        const auto *model = session->state();
        return !cancelled && !(cancellation && cancellation->load()) && model && model->bootComplete &&
               session->revision() == revision && model->profile.registration.name == agent;
    }
    bool registered() const {
        return (!files || files->registered()) && (!addresses || addresses->registered()) &&
               std::ranges::all_of(controls, [&](const auto &c) { return buttons->contains(c); }) &&
               (!body ||
                std::ranges::all_of(body->registrations(), [&](const auto &c) { return buttons->contains(c); }));
    }
    void cancel() {
        cancelled = true;
        stopCaptions();
        requested = false;
        input.stop();
        composition.reset();
        if (instance)
            instance->cancel();
        addresses.reset();
        files.reset();
        contacts.clear();
        fileSnapshot.clear();
        body.reset();
        for (const auto &control : controls)
            buttons->remove(control);
        if (auto owned = dialog.lock(); owned && buttons->contains(owned))
            messages->close();
        dialog.reset();
    }
    void guard(std::string_view phase = {}) const {
        if (!live() || failed || call.empty() || (!phase.empty() && call != phase))
            throw std::runtime_error("Composer host requires its active export");
    }
    CatalogSelection lookup(std::string_view id) const { return content->lookup(behavior, locale, id); }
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
    std::string fit(std::size_t index, const std::string &value) const {
        if (value.size() > 65536)
            throw std::runtime_error("Composer prefill exceeds its text limit");
        TextBuffer text(*data, value);
        const auto &offsets = text.byteOffsets();
        return text.text().substr(0, *std::prev(std::upper_bound(offsets.begin(), offsets.end(), byteLimits[index])));
    }
    void stageAddresses() {
        guard("activate");
        if (replacement || notice || stagedClose || closeAddresses || fileMenu || closeFiles)
            throw std::runtime_error("Composer accepts one action effect");
        if (!addressMenu)
            addressMenu = AddressMenu{offeredContacts, {}};
    }
    const std::string &contact(std::int64_t index) const {
        if (call != "activate" && call != "choose_contact")
            throw std::runtime_error("Contacts require an active composer action");
        const auto &values = call == "activate" ? offeredContacts : contacts;
        if (index < 0 || std::uint64_t(index) >= values.size())
            throw std::runtime_error("Contact index is out of range");
        return values[std::size_t(index)];
    }
    void choose(std::size_t index) {
        if (!live() || failed || messages->visible() || !addresses)
            return;
        const std::array<ScriptValue, 1> values{std::int64_t(index)};
        invoke("choose_contact", values);
    }
    void publishAddresses(AddressMenu menu, std::weak_ptr<State> weak) {
        const auto old = addresses ? addresses->registrations() : std::vector<std::shared_ptr<Button>>{};
        ButtonManager::Replacement transaction(*buttons, old);
        auto next = std::make_unique<MailPicker>(*renderer, *fonts, *theme, *buttons,
                                                 MailPickerLayout{"sendmail_addressbook", {578, 210, 140, 15}, 20},
                                                 std::move(menu.rows), now, [weak](std::size_t index) {
                                                     if (auto s = weak.lock())
                                                         s->choose(index);
                                                 });
        next->draw();
        addresses = std::move(next);
        filesInFront = false;
        contacts = std::move(menu.contacts);
        transaction.commit(ButtonManager::Replacement::Interaction::Retain);
    }
    void stageFiles() {
        guard("activate");
        if (replacement || notice || stagedClose || addressMenu || closeAddresses || closeFiles)
            throw std::runtime_error("Composer accepts one action effect");
        if (!fileMenu)
            fileMenu = FileMenu{offeredFiles, {}};
    }
    const SessionSoftware &file(std::int64_t index, bool current = false) const {
        if (call != "activate" && call != "choose_file")
            throw std::runtime_error("Files require an active composer action");
        const auto &values = current || call == "activate" ? offeredFiles : fileSnapshot;
        if (index < 0 || std::uint64_t(index) >= values.size())
            throw std::runtime_error("File index is out of range");
        return values[std::size_t(index)];
    }
    void chooseFile(std::size_t index) {
        if (!live() || failed || messages->visible() || !files)
            return;
        const std::array<ScriptValue, 1> values{std::int64_t(index)};
        invoke("choose_file", values);
    }
    void publishFiles(FileMenu menu) {
        const auto old = files ? files->registrations() : std::vector<std::shared_ptr<Button>>{};
        ButtonManager::Replacement transaction(*buttons, old);
        const auto weak = weak_from_this();
        auto next = std::make_unique<MailPicker>(*renderer, *fonts, *theme, *buttons,
                                                 MailPickerLayout{"sendmail_file", {598, 683, 120, 15}, -17},
                                                 std::move(menu.rows), now, [weak](std::size_t index) {
                                                     if (auto s = weak.lock())
                                                         s->chooseFile(index);
                                                 });
        next->draw();
        files = std::move(next);
        fileSnapshot = std::move(menu.files);
        filesInFront = true;
        transaction.commit(ButtonManager::Replacement::Interaction::Retain);
    }
    SessionDraft draft() const {
        SessionDraft value{fields[0]->caption, fields[1]->caption, fields[2]->caption,
                           session->state()->draft.attachment};
        for (unsigned i = 0; i < 3; ++i)
            validate(*data, fields[i]->caption, byteLimits[i]);
        return value;
    }
    void applyAttachment(AttachmentChange next) {
        if (next.file) {
            const auto &values = session->state()->gateway.software;
            if (std::ranges::none_of(values, [&](const auto &f) {
                    return f.slot == next.file->slot && f.title == next.file->title && f.size == next.file->size &&
                           f.version == next.file->version;
                }))
                throw std::runtime_error("Selected attachment changed before publication");
        }
        auto stored = draft();
        stored.attachment = next.slot;
        auto caption = next.label.text;
        labels[6]->text = std::move(next.label);
        controls[7]->caption.swap(caption);
        session->state()->draft = std::move(stored);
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
    void apply(Replacement next) {
        SessionDraft stored{next.values[0], next.values[1], next.values[2],
                            next.clearAttachment ? -1 : session->state()->draft.attachment};
        auto fileCaption = next.file ? next.file->text : std::string{};
        present({std::move(next.values[0]), std::move(next.values[1]), std::move(next.values[2])});
        stopCaptions();
        if (next.file) {
            labels[6]->text = std::move(*next.file);
            controls[7]->caption.swap(fileCaption);
        }
        session->state()->draft = std::move(stored);
    }
    void failure(const std::exception &why) {
        for (auto &preview : previews)
            preview.reset();
        if (body)
            body->restorePreview();
        failed = true;
        stopCaptions();
        requested = false;
        input.stop();
        composition.reset();
        instance->cancel();
        error = why.what();
        if (messages->show(content->catalogs().lookup(locale, "org.hackerelite.base:ui.action.failed.title"),
                           content->catalogs().lookup(locale, "org.hackerelite.base:ui.action.failed.body"), now))
            dialog = buttons->get("msgbox_title");
    }
    void reject() {
        if (messages->show(content->catalogs().lookup(locale, "org.hackerelite.base:ui.input.rejected.title"),
                           content->catalogs().lookup(locale, "org.hackerelite.base:ui.input.rejected.body"), now))
            dialog = buttons->get("msgbox_title");
    }
    void invoke(std::string operation, std::span<const ScriptValue> arguments = {}) {
        if (!live() || failed)
            return;
        if (!call.empty())
            throw std::logic_error("Composer invocation is already active");
        call = std::move(operation);
        replacement.reset();
        addressMenu.reset();
        closeAddresses = false;
        offeredContacts.clear();
        offeredFiles.clear();
        fileMenu.reset();
        attachmentChange.reset();
        closeFiles = false;
        for (auto &caption : stagedCaptions)
            caption.reset();
        notice.reset();
        stagedClose = false;
        struct Call {
            State &s;
            explicit Call(State &owner) : s(owner) {}
            Call(const Call &) = delete;
            ~Call() {
                s.call.clear();
                s.replacement.reset();
                s.addressMenu.reset();
                s.closeAddresses = false;
                s.offeredContacts.clear();
                s.offeredFiles.clear();
                s.fileMenu.reset();
                s.attachmentChange.reset();
                s.closeFiles = false;
                for (auto &caption : s.stagedCaptions)
                    caption.reset();
                s.notice.reset();
                s.stagedClose = false;
            }
        } scope(*this);
        try {
            if (call != "start" && !registered())
                throw std::runtime_error("Composer registrations changed");
            if (call == "activate") {
                if (session->state()->missions.size() > 256)
                    throw std::runtime_error("Contact snapshot exceeds its limit");
                for (const auto &mission : session->state()->missions)
                    offeredContacts.push_back(mission.contact);
            }
            if (call == "activate" || call == "choose_file") {
                if (session->state()->gateway.software.size() > 256)
                    throw std::runtime_error("File snapshot exceeds its limit");
                offeredFiles = session->state()->gateway.software;
            }
            instance->invoke(call, arguments, cancellation);
            if (!live()) {
                cancel();
                return;
            }
            if (call == "start") {
                if (!scrollTips || std::ranges::any_of(labels, [](const auto &v) { return !v; }) ||
                    std::ranges::any_of(initialFields, [](const auto &v) { return !v; }))
                    throw std::runtime_error("Composer start requires labels, fields and scroll text");
            } else if (call == "prefill") {
                captions = std::move(stagedCaptions);
                captionWrites = stagedWrites;
                captionStarts.fill(now);
            } else if (call == "choose_contact") {
                if (stagedCaptions[0]) {
                    captions[0] = std::move(stagedCaptions[0]);
                    captionWrites[0] = stagedWrites[0];
                    captionStarts[0] = now;
                }
                if (closeAddresses) {
                    addresses.reset();
                    contacts.clear();
                }
            } else if (call == "choose_file") {
                if (attachmentChange)
                    applyAttachment(std::move(*attachmentChange));
                if (closeFiles) {
                    files.reset();
                    fileSnapshot.clear();
                }
            } else if (fileMenu) {
                publishFiles(std::move(*fileMenu));
            } else if (closeFiles) {
                files.reset();
                fileSnapshot.clear();
            } else if (addressMenu) {
                publishAddresses(std::move(*addressMenu), weak_from_this());
            } else if (closeAddresses) {
                addresses.reset();
                contacts.clear();
            } else if (replacement) {
                if (replacement->clearAttachment != bool(replacement->file))
                    throw std::runtime_error("Attachment reset requires its staged label");
                apply(std::move(*replacement));
            } else if (notice) {
                if (!messages->show(notice->first, notice->second, now))
                    throw std::runtime_error("Composer notice could not publish");
                dialog = buttons->get("msgbox_title");
            } else if (stagedClose)
                requested = true;
        } catch (const std::exception &why) {
            if (call == "start" || call == "prefill")
                throw;
            failure(why);
        }
    }
    void activate(std::string action) {
        if (messages->visible())
            return;
        const std::array<ScriptValue, 1> args{std::move(action)};
        invoke("activate", args);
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
MailComposer::MailComposer(SDL_Renderer &renderer, const IcuData &data, const ContentSet &content, std::string locale,
                           const FontSet &fonts, const Theme &theme, ButtonManager &buttons, MessageBox &messages,
                           GameSession &session, const Resources &resources, const SessionDraft &initial,
                           std::uint32_t now, bool localized, ScriptCancellation cancellation,
                           const MailPrefill *prefill) {
    if (!session.state() || !session.state()->bootComplete || !SDL_GetRenderWindow(&renderer))
        throw std::runtime_error("Composer requires a booted session and window renderer");
    session.state()->validate(content);
    validate(data, initial.to, 127);
    validate(data, initial.subject, 127);
    validate(data, initial.body, 32768);
    if (initial.attachment < -1 ||
        (initial.attachment >= 0 && std::uint32_t(initial.attachment) >= session.state()->gateway.memory))
        throw std::runtime_error("Draft attachment exceeds gateway memory");
    const auto selected = content.behavior(behavior);
    if (!selected.requirements.contains("desktop-compose-v1") || selected.declaration.stateSchema ||
        selected.declaration.exports.size() != 5)
        throw std::runtime_error("Composer requires desktop-compose-v1 and transient exports");
    for (const auto &[name, args] :
         std::map<std::string, std::vector<Kind>>{{"start", {}},
                                                  {"activate", {Kind::String}},
                                                  {"prefill", {Kind::String, Kind::String, Kind::String}},
                                                  {"choose_contact", {Kind::Integer}},
                                                  {"choose_file", {Kind::Integer}}}) {
        const auto found = selected.declaration.exports.find(name);
        if (found == selected.declaration.exports.end() || found->second.arguments != args ||
            found->second.result != Kind::Nil)
            throw std::runtime_error("Invalid composer export signature");
    }
    _state = std::make_shared<State>(renderer, data, content, fonts, theme, buttons, messages, session, initial,
                                     std::move(locale), now, localized, std::move(cancellation));
    const auto owner = [weak = std::weak_ptr<State>(_state)] {
        auto s = weak.lock();
        if (!s)
            throw std::runtime_error("Composer owner is inactive");
        s->guard();
        return s;
    };
    std::vector<ScriptHostFunction> api{
        {"value",
         {Kind::String},
         Kind::String,
         [owner](std::span<const ScriptValue> a) -> ScriptValue {
             auto s = owner();
             s->guard("start");
             const auto i = field(std::get<std::string>(a[0]));
             return i == 0 ? s->initial.to : i == 1 ? s->initial.subject : s->initial.body;
         }},
        {"attachment",
         {},
         Kind::String,
         [owner](std::span<const ScriptValue>) -> ScriptValue {
             auto s = owner();
             s->guard("start");
             for (const auto &item : s->session->state()->gateway.software)
                 if (s->initial.attachment >= 0 && std::uint32_t(s->initial.attachment) >= item.slot &&
                     std::uint32_t(s->initial.attachment) - item.slot < item.size)
                     return item.title;
             return std::string{};
         }},
        {"label",
         {Kind::String, Kind::String, Kind::String},
         Kind::Nil,
         [owner](std::span<const ScriptValue> a) -> ScriptValue {
             auto s = owner();
             s->guard("start");
             const auto found = std::ranges::find(slots, std::get<std::string>(a[0]));
             if (found == slots.end())
                 throw std::runtime_error("Unknown composer label");
             const auto i = std::size_t(found - slots.begin());
             if (s->labels[i])
                 throw std::runtime_error("Composer label is already supplied");
             auto text = prepareRemoteText(*s->data, *s->fonts, s->lookup(std::get<std::string>(a[1])),
                                           RemoteTextStyle::Button, labelBounds[i], s->reference);
             const auto &tipId = std::get<std::string>(a[2]);
             auto tip = tipId.empty() ? std::string{} : s->lookup(tipId).message.text;
             s->buttons->validateTooltip(tip);
             s->labels[i] = Label{std::move(text), std::move(tip)};
             return {};
         }},
        {"file",
         {Kind::String, Kind::String, Kind::String},
         Kind::Nil,
         [owner](std::span<const ScriptValue> a) -> ScriptValue {
             auto s = owner();
             s->guard("start");
             if (s->labels[6])
                 throw std::runtime_error("Composer file label is already supplied");
             auto selected = s->content->format(behavior, s->locale, std::get<std::string>(a[0]),
                                                {{"value", std::get<std::string>(a[1])}});
             auto text = prepareRemoteText(*s->data, *s->fonts, selected, RemoteTextStyle::Button, labelBounds[6],
                                           s->reference);
             const auto &tipId = std::get<std::string>(a[2]);
             auto tip = tipId.empty() ? std::string{} : s->lookup(tipId).message.text;
             s->buttons->validateTooltip(tip);
             s->labels[6] = Label{std::move(text), std::move(tip)};
             return {};
         }},
        {"field",
         {Kind::String, Kind::String, Kind::String},
         Kind::Nil,
         [owner](std::span<const ScriptValue> a) -> ScriptValue {
             auto s = owner();
             s->guard("start");
             const auto i = field(std::get<std::string>(a[0]));
             if (s->initialFields[i])
                 throw std::runtime_error("Composer field is already supplied");
             const auto &value = std::get<std::string>(a[1]);
             validate(*s->data, value, byteLimits[i]);
             s->initialFields[i] = value;
             const auto &tipId = std::get<std::string>(a[2]);
             s->inputTips[i] = tipId.empty() ? std::string{} : s->lookup(tipId).message.text;
             s->buttons->validateTooltip(s->inputTips[i]);
             return {};
         }},
        {"scroll", std::vector<Kind>(3, Kind::String), Kind::Nil,
         [owner](std::span<const ScriptValue> a) -> ScriptValue {
             auto s = owner();
             s->guard("start");
             if (s->scrollTips)
                 throw std::runtime_error("Composer scroll text is already supplied");
             std::array<std::string, 3> tips;
             for (unsigned i = 0; i < 3; ++i) {
                 tips[i] = s->lookup(std::get<std::string>(a[i])).message.text;
                 s->buttons->validateTooltip(tips[i]);
             }
             s->scrollTips = ScrollBarText{tips[0], tips[1], tips[2]};
             return {};
         }},
        {"files_open",
         {},
         Kind::Boolean,
         [owner](std::span<const ScriptValue>) -> ScriptValue {
             auto s = owner();
             s->guard("activate");
             return bool(s->files);
         }},
        {"file_count",
         {},
         Kind::Integer,
         [owner](std::span<const ScriptValue>) -> ScriptValue {
             auto s = owner();
             s->guard("activate");
             return std::int64_t(s->offeredFiles.size());
         }},
        {"file_title",
         {Kind::Integer},
         Kind::String,
         [owner](std::span<const ScriptValue> a) -> ScriptValue {
             return owner()->file(std::get<std::int64_t>(a[0])).title;
         }},
        {"file_slot",
         {Kind::Integer},
         Kind::Integer,
         [owner](std::span<const ScriptValue> a) -> ScriptValue {
             return std::int64_t(owner()->file(std::get<std::int64_t>(a[0])).slot);
         }},
        {"live_file_count",
         {},
         Kind::Integer,
         [owner](std::span<const ScriptValue>) -> ScriptValue {
             auto s = owner();
             s->guard("choose_file");
             return std::int64_t(s->offeredFiles.size());
         }},
        {"live_file_title",
         {Kind::Integer},
         Kind::String,
         [owner](std::span<const ScriptValue> a) -> ScriptValue {
             auto s = owner();
             s->guard("choose_file");
             return s->file(std::get<std::int64_t>(a[0]), true).title;
         }},
        {"live_file_slot",
         {Kind::Integer},
         Kind::Integer,
         [owner](std::span<const ScriptValue> a) -> ScriptValue {
             auto s = owner();
             s->guard("choose_file");
             return std::int64_t(s->file(std::get<std::int64_t>(a[0]), true).slot);
         }},
        {"file_row",
         {Kind::Integer, Kind::String, Kind::String, Kind::Integer},
         Kind::Nil,
         [owner](std::span<const ScriptValue> a) -> ScriptValue {
             auto s = owner();
             s->stageFiles();
             const auto index = std::get<std::int64_t>(a[0]), duration = std::get<std::int64_t>(a[3]);
             const auto &value = s->file(index);
             auto &rows = s->fileMenu->rows;
             if (duration < 0 || duration > 2147483647 || rows.size() >= 256 ||
                 std::ranges::any_of(rows, [&](const auto &r) { return !r.key || *r.key == std::size_t(index); }))
                 throw std::runtime_error("Invalid or duplicate file row");
             auto selected =
                 s->content->format(behavior, s->locale, std::get<std::string>(a[1]), {{"value", value.title}});
             auto text = prepareRemoteText(*s->data, *s->fonts, selected, RemoteTextStyle::Button, {598, 683, 120, 15},
                                           s->reference);
             auto tooltip = s->lookup(std::get<std::string>(a[2])).message.text;
             s->buttons->validateTooltip(tooltip);
             rows.push_back({std::size_t(index), std::move(text), std::move(tooltip), std::uint32_t(duration)});
             return {};
         }},
        {"file_empty",
         {Kind::String},
         Kind::Nil,
         [owner](std::span<const ScriptValue> a) -> ScriptValue {
             auto s = owner();
             s->stageFiles();
             if (!s->fileMenu->rows.empty())
                 throw std::runtime_error("Empty file row must stand alone");
             auto text = prepareRemoteText(*s->data, *s->fonts, s->lookup(std::get<std::string>(a[0])),
                                           RemoteTextStyle::Button, {598, 683, 120, 15}, s->reference);
             s->fileMenu->rows.push_back({{}, std::move(text), {}, 0});
             return {};
         }},
        {"close_files",
         {},
         Kind::Nil,
         [owner](std::span<const ScriptValue>) -> ScriptValue {
             auto s = owner();
             if ((s->call != "activate" && s->call != "choose_file") || s->replacement || s->notice || s->stagedClose ||
                 s->addressMenu || s->closeAddresses || s->fileMenu || s->closeFiles)
                 throw std::runtime_error("Invalid file picker close");
             s->closeFiles = true;
             return {};
         }},
        {"attach_file",
         {Kind::Integer, Kind::String, Kind::String},
         Kind::Nil,
         [owner](std::span<const ScriptValue> a) -> ScriptValue {
             auto s = owner();
             s->guard("choose_file");
             const auto slot = std::get<std::int64_t>(a[0]);
             if (s->attachmentChange || slot < -1 || slot >= s->session->state()->gateway.memory)
                 throw std::runtime_error("Invalid attachment slot or duplicate change");
             std::optional<SessionSoftware> item;
             if (slot >= 0) {
                 const auto found = std::ranges::find_if(s->offeredFiles,
                                                         [&](const auto &f) { return f.slot == std::uint64_t(slot); });
                 if (found == s->offeredFiles.end())
                     throw std::runtime_error("Attachment requires a current file start slot");
                 item = *found;
             }
             auto selected =
                 item ? s->content->format(behavior, s->locale, std::get<std::string>(a[1]), {{"value", item->title}})
                      : s->lookup(std::get<std::string>(a[2]));
             auto text = prepareRemoteText(*s->data, *s->fonts, selected, RemoteTextStyle::Button, labelBounds[6],
                                           s->reference);
             s->attachmentChange = AttachmentChange{std::int32_t(slot), std::move(item), std::move(text)};
             return {};
         }},
        {"addresses_open",
         {},
         Kind::Boolean,
         [owner](std::span<const ScriptValue>) -> ScriptValue {
             auto s = owner();
             s->guard("activate");
             return bool(s->addresses);
         }},
        {"contact_count",
         {},
         Kind::Integer,
         [owner](std::span<const ScriptValue>) -> ScriptValue {
             auto s = owner();
             s->guard("activate");
             return std::int64_t(s->offeredContacts.size());
         }},
        {"contact",
         {Kind::Integer},
         Kind::String,
         [owner](std::span<const ScriptValue> a) -> ScriptValue {
             return owner()->contact(std::get<std::int64_t>(a[0]));
         }},
        {"address_row",
         {Kind::Integer, Kind::String, Kind::String, Kind::Integer},
         Kind::Nil,
         [owner](std::span<const ScriptValue> a) -> ScriptValue {
             auto s = owner();
             s->stageAddresses();
             const auto index = std::get<std::int64_t>(a[0]), duration = std::get<std::int64_t>(a[3]);
             const auto &value = s->contact(index);
             auto &rows = s->addressMenu->rows;
             if (duration < 0 || duration > 2147483647 || rows.size() >= 256 ||
                 std::ranges::any_of(rows, [&](const auto &r) { return !r.key || *r.key == std::size_t(index); }))
                 throw std::runtime_error("Invalid or duplicate address row");
             auto selected = s->content->format(behavior, s->locale, std::get<std::string>(a[1]), {{"value", value}});
             auto text = prepareRemoteText(*s->data, *s->fonts, selected, RemoteTextStyle::Button, {578, 210, 140, 15},
                                           s->reference);
             auto tooltip = s->lookup(std::get<std::string>(a[2])).message.text;
             s->buttons->validateTooltip(tooltip);
             rows.push_back({std::size_t(index), std::move(text), std::move(tooltip), std::uint32_t(duration)});
             return {};
         }},
        {"address_empty",
         {Kind::String},
         Kind::Nil,
         [owner](std::span<const ScriptValue> a) -> ScriptValue {
             auto s = owner();
             s->stageAddresses();
             if (!s->addressMenu->rows.empty())
                 throw std::runtime_error("Empty address row must stand alone");
             auto text = prepareRemoteText(*s->data, *s->fonts, s->lookup(std::get<std::string>(a[0])),
                                           RemoteTextStyle::Button, {578, 210, 140, 15}, s->reference);
             s->addressMenu->rows.push_back({{}, std::move(text), {}, 0});
             return {};
         }},
        {"close_addresses",
         {},
         Kind::Nil,
         [owner](std::span<const ScriptValue>) -> ScriptValue {
             auto s = owner();
             if ((s->call != "activate" && s->call != "choose_contact") || s->replacement || s->notice ||
                 s->stagedClose || s->addressMenu || s->closeAddresses || s->fileMenu || s->closeFiles)
                 throw std::runtime_error("Invalid address picker close");
             s->closeAddresses = true;
             return {};
         }},
        {"fit",
         {Kind::String, Kind::String},
         Kind::String,
         [owner](std::span<const ScriptValue> a) -> ScriptValue {
             auto s = owner();
             if (s->call != "prefill" && s->call != "choose_contact")
                 throw std::runtime_error("Composer captions require prefill or contact selection");
             return s->fit(field(std::get<std::string>(a[0])), std::get<std::string>(a[1]));
         }},
        {"animate",
         {Kind::String, Kind::String, Kind::Integer},
         Kind::Nil,
         [owner](std::span<const ScriptValue> a) -> ScriptValue {
             auto s = owner();
             if (s->call != "prefill" && s->call != "choose_contact")
                 throw std::runtime_error("Composer captions require prefill or contact selection");
             const auto i = field(std::get<std::string>(a[0]));
             if (s->call == "choose_contact" && i != 0)
                 throw std::runtime_error("Contact selection can animate only To");
             const auto duration = std::get<std::int64_t>(a[2]);
             if (duration < 0 || duration > 2147483647 || s->stagedCaptions[i])
                 throw std::runtime_error("Invalid composer caption duration or duplicate field");
             auto target = s->fit(i, std::get<std::string>(a[1]));
             auto layout = prepareWrappedText(*s->data, *s->fonts, s->raw(target), fieldBounds[i]);
             if (i == 2 && layout.shaped)
                 for (const auto &line : layout.shaped->lines)
                     if (line.shaped.overflow || line.right - line.left > layout.shaped->bounds.w)
                         throw std::runtime_error("Composer prefill has an unbreakable body line");
             if (i < 2)
                 prepareWrappedText(*s->data, *s->fonts, s->raw(target + "_"), fieldBounds[i]);
             auto caption = std::make_unique<CaptionReveal>(*s->data, s->fields[i]->caption);
             s->stagedWrites[i] = !target.empty();
             caption->start(std::move(target), s->now, std::uint32_t(duration));
             s->stagedCaptions[i] = std::move(caption);
             return {};
         }},
        {"replace",
         {Kind::String, Kind::String, Kind::String, Kind::Boolean},
         Kind::Nil,
         [owner](std::span<const ScriptValue> a) -> ScriptValue {
             auto s = owner();
             s->guard("activate");
             if (s->replacement || s->notice || s->stagedClose || s->addressMenu || s->closeAddresses || s->fileMenu ||
                 s->closeFiles)
                 throw std::runtime_error("Composer accepts one action effect");
             Replacement next{{std::get<std::string>(a[0]), std::get<std::string>(a[1]), std::get<std::string>(a[2])},
                              std::get<bool>(a[3]),
                              {}};
             for (unsigned i = 0; i < 3; ++i)
                 validate(*s->data, next.values[i], byteLimits[i]);
             s->replacement = std::move(next);
             return {};
         }},
        {"attachment_label",
         {Kind::String},
         Kind::Nil,
         [owner](std::span<const ScriptValue> a) -> ScriptValue {
             auto s = owner();
             s->guard("activate");
             if (!s->replacement || !s->replacement->clearAttachment || s->replacement->file)
                 throw std::runtime_error("Attachment label requires one staged reset");
             s->replacement->file = prepareRemoteText(*s->data, *s->fonts, s->lookup(std::get<std::string>(a[0])),
                                                      RemoteTextStyle::Button, labelBounds[6], s->reference);
             return {};
         }},
        {"close",
         {},
         Kind::Nil,
         [owner](std::span<const ScriptValue>) -> ScriptValue {
             auto s = owner();
             s->guard("activate");
             if (s->replacement || s->notice || s->stagedClose || s->addressMenu || s->closeAddresses || s->fileMenu ||
                 s->closeFiles)
                 throw std::runtime_error("Composer accepts one action effect");
             s->stagedClose = true;
             return {};
         }},
        {"unavailable",
         {Kind::String, Kind::String},
         Kind::Nil,
         [owner](std::span<const ScriptValue> a) -> ScriptValue {
             auto s = owner();
             s->guard("activate");
             if (s->replacement || s->notice || s->stagedClose || s->addressMenu || s->closeAddresses || s->fileMenu ||
                 s->closeFiles)
                 throw std::runtime_error("Composer accepts one action effect");
             s->notice = std::pair{s->lookup(std::get<std::string>(a[0])), s->lookup(std::get<std::string>(a[1]))};
             return {};
         }}};
    _state->instance = content.activate(behavior, std::move(api), _state->cancellation);
    _state->invoke("start");
    auto &s = *_state;
    ButtonManager::Replacement transaction(buttons, {});
    const auto add = [&](std::string id, SDL_Rect bounds) {
        if (buttons.get(id))
            throw std::runtime_error("Composer control is already owned");
        auto control = buttons.add(std::move(id), bounds);
        s.controls.push_back(control);
        return control;
    };
    const auto background = add("localint_background", panel);
    for (auto a : {PointerAction::Down, PointerAction::Up, PointerAction::Move})
        background->on(a, {});
    constexpr std::array ids{"sendmail_title", "sendmail_tto",  "sendmail_tsubject", "sendmail_close",
                             "sendmail_clear", "sendmail_send", "sendmail_file"};
    const auto weak = std::weak_ptr<State>(_state);
    for (unsigned i = 0; i < ids.size(); ++i) {
        auto control = add(ids[i], labelBounds[i]);
        control->caption = s.labels[i]->text.text;
        control->tooltip = s.labels[i]->tooltip;
        if (i == 2) {
            for (auto action : {PointerAction::Down, PointerAction::Up, PointerAction::Move})
                control->on(action, {});
        } else
            control->on(PointerAction::Up,
                        [weak, action = i == 0 ? std::string("close") : std::string(slots[i])](Button &) {
                            if (auto s = weak.lock())
                                s->activate(action);
                        });
    }
    for (unsigned i = 0; i < 2; ++i) {
        s.fields[i] = add(std::string(fieldIds[i]), fieldBounds[i]);
        s.fields[i]->caption = *s.initialFields[i];
        s.fields[i]->tooltip = s.inputTips[i];
        s.fields[i]->on(PointerAction::Down, {});
        s.fields[i]->on(PointerAction::Up, {});
        buttons.makeEditable(fieldIds[i]);
        s.show(i, *s.initialFields[i], false);
    }
    s.body = std::make_unique<ScrollText>(renderer, data, fonts, theme, buttons, resources, "sendmail_body",
                                          SDL_Rect{728, 275, 289, 403}, s.raw(*s.initialFields[2]), *s.scrollTips,
                                          ScrollTextOptions{true});
    s.fields[2] = buttons.get(fieldIds[2]);
    s.fields[2]->tooltip = s.inputTips[2];
    if (prefill) {
        const std::array<ScriptValue, 3> values{prefill->to, prefill->subject, prefill->body};
        s.invoke("prefill", values);
    }
    if (!s.live())
        throw std::runtime_error("Composer preparation was canceled");
    transaction.commit(ButtonManager::Replacement::Interaction::Retain);
}
MailComposer::~MailComposer() = default;
void MailComposer::setEventTime(std::uint32_t now) noexcept { _state->now = now; }
bool MailComposer::event(const SDL_Event &event) {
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
                if (std::ranges::any_of(committed,
                                        [](unsigned char c) { return (c < 32 && c != '\n') || c == 127 || c == '`'; }))
                    throw std::runtime_error("Draft input contains a reserved control character");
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
            if (s.composition) {
                if (event.key.key == SDLK_ESCAPE) {
                    s.cancelComposition();
                    s.synchronize();
                    return true;
                }
                if (event.key.key != SDLK_TAB)
                    return true;
                s.cancelComposition();
            }
            if (event.key.key == SDLK_TAB) {
                s.buttons->highlightNextEditable();
                s.synchronize();
                return true;
            }
            if (event.key.key == SDLK_BACKSPACE || event.key.key == SDLK_ESCAPE || event.key.key == SDLK_RETURN ||
                event.key.key == SDLK_KP_ENTER) {
                TextBuffer value(*s.data, s.fields[*focused]->caption);
                if (event.key.key == SDLK_BACKSPACE)
                    value.erasePrevious();
                else if (event.key.key == SDLK_ESCAPE)
                    value.replace(0, value.graphemes(), {});
                else
                    value.insert("\n");
                validate(*s.data, value.text(), byteLimits[*focused]);
                s.show(*focused, value.text(), false);
                s.synchronize();
                return true;
            }
        }
    } catch (const std::exception &) {
        s.reject();
        return true;
    }
    return false;
}
void MailComposer::update(std::uint32_t now) {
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
void MailComposer::synchronizeInput() {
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
SessionDraft MailComposer::draft() const {
    const auto &s = *_state;
    if (!s.live())
        throw std::runtime_error("Composer draft owner is inactive");
    return s.draft();
}
void MailComposer::storeState() {
    auto &s = *_state;
    if (s.live())
        s.session->state()->draft = draft();
}
void MailComposer::draw() {
    auto &s = *_state;
    if (!s.live() || !s.registered())
        return;
    s.synchronize();
    const bool clipped = SDL_RenderClipEnabled(s.renderer);
    SDL_Rect previous{};
    check(SDL_GetRenderClipRect(s.renderer, &previous));
    struct Clip {
        SDL_Renderer *r;
        bool enabled;
        SDL_Rect rect;
        ~Clip() { SDL_SetRenderClipRect(r, enabled ? &rect : nullptr); }
    } restore{s.renderer, clipped, previous};
    check(SDL_SetRenderClipRect(s.renderer, nullptr));
    s.backgrounds.panel(panel);
    check(SDL_SetRenderDrawBlendMode(s.renderer, SDL_BLENDMODE_NONE));
    check(SDL_SetRenderDrawColor(s.renderer, s.border.r, s.border.g, s.border.b, 255));
    const SDL_FRect frame{float(panel.x), float(panel.y), float(panel.w), float(panel.h)};
    check(SDL_RenderRect(s.renderer, &frame));
    for (unsigned i = 0; i < 7; ++i) {
        s.backgrounds.button(labelBounds[i], s.buttons->state(s.controls[i + 1]));
        s.painter.draw(s.labels[i]->text);
    }
    const auto focused = s.focused();
    for (unsigned i = 0; i < 2; ++i) {
        check(SDL_SetRenderClipRect(s.renderer, &fieldBounds[i]));
        const auto state = s.buttons->state(s.fields[i]);
        s.backgrounds.button(fieldBounds[i], state);
        if (state != ButtonState::Normal) {
            const auto color = state == ButtonState::Pressed ? s.pressed : s.hover;
            check(SDL_SetRenderDrawColor(s.renderer, color.r, color.g, color.b, 255));
            const auto b = fieldBounds[i];
            const SDL_FRect border{float(b.x), float(b.y), float(b.w), float(b.h)};
            check(SDL_RenderRect(s.renderer, &border));
        }
        const bool marker = !s.composition && focused == i && state != ButtonState::Pressed &&
                            s.buttons->cursorVisible(std::time(nullptr));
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
bool MailComposer::animating() const {
    const auto &s = *_state;
    const auto focus = s.focused();
    return s.live() && !s.failed &&
           ((s.files && s.files->animating()) || (s.addresses && s.addresses->animating()) ||
            std::ranges::any_of(s.captions, [](const auto &c) { return c && c->active(); }) ||
            (focus && *focus < 2 && !s.composition && s.buttons->state(s.fields[*focus]) != ButtonState::Pressed));
}
bool MailComposer::takeCloseRequest() { return _state->live() && std::exchange(_state->requested, false); }
std::optional<std::string> MailComposer::takeError() { return std::exchange(_state->error, {}); }
std::vector<std::shared_ptr<Button>> MailComposer::registrations() const {
    auto result = _state->controls;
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
void MailComposer::cancel() { _state->cancel(); }
} // namespace HackerElite
