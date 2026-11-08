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
#include <utility>

namespace HackerElite {
namespace {
enum class Operation { Start, Activate, Prefill, ChooseContact, ChooseFile };
constexpr SDL_Rect panel{725, 187, 296, 534};
constexpr std::array<std::string_view, 7> slots{"title", "to", "subject", "close", "clear", "send", "file"};
constexpr std::array labelBounds{SDL_Rect{728, 190, 289, 15}, SDL_Rect{728, 210, 50, 15}, SDL_Rect{728, 230, 50, 40},
                                 SDL_Rect{728, 703, 95, 15},  SDL_Rect{825, 703, 95, 15}, SDL_Rect{922, 703, 95, 15},
                                 SDL_Rect{728, 683, 289, 15}};
constexpr std::array<std::string_view, 3> fieldIds{"sendmail_to", "sendmail_subject", "sendmail_body box"};
constexpr std::array fieldBounds{SDL_Rect{780, 210, 237, 15}, SDL_Rect{780, 230, 237, 40},
                                 SDL_Rect{728, 275, 273, 403}};
constexpr std::array<std::size_t, 3> byteLimits{127, 127, 32768};
void check(bool ok) {
    if (!ok)
        throw std::runtime_error(SDL_GetError());
}
void validate(const IcuData &data, std::string_view value, std::size_t maximum) {
    if (value.size() > maximum)
        throw std::runtime_error("Draft field exceeds its byte limit");
    TextBuffer text(data, std::string(value));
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
    std::string locale, agent;
    std::optional<Operation> operation;
    std::uint64_t revision;
    SessionDraft initial;
    bool reference, failed = false, cancelled = false, requested = false, windowFocused = true;
    std::uint32_t now;
    std::array<std::uint32_t, 3> captionStarts{};
    ScriptCancellation cancellation;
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
    CatalogSelection catalog(std::string_view key, const MessageArguments &arguments = {}) const {
        const auto id = "org.hackerelite.base:desktop.compose." + std::string(key);
        return arguments.empty() ? content->catalogs().lookup(locale, id)
                                 : content->catalogs().format(locale, id, arguments);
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
    std::string fit(std::size_t index, const std::string &value) const {
        if (value.size() > 65536)
            throw std::runtime_error("Composer prefill exceeds its text limit");
        TextBuffer text(*data, value);
        const auto &offsets = text.byteOffsets();
        return text.text().substr(0, *std::prev(std::upper_bound(offsets.begin(), offsets.end(), byteLimits[index])));
    }
    void stageAddresses() {
        if (replacement || notice || stagedClose || closeAddresses || fileMenu || closeFiles)
            throw std::runtime_error("Composer accepts one action effect");
        if (!addressMenu)
            addressMenu = AddressMenu{offeredContacts, {}};
    }
    void choose(std::size_t index) {
        if (!live() || failed || messages->visible() || !addresses)
            return;
        invoke(Operation::ChooseContact, [&] {
            const auto to = fit(0, contacts.at(index));
            stageCaption(0, to, static_cast<std::uint32_t>(to.size() * 50));
            closeAddresses = true;
        });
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
        if (replacement || notice || stagedClose || addressMenu || closeAddresses || closeFiles)
            throw std::runtime_error("Composer accepts one action effect");
        if (!fileMenu)
            fileMenu = FileMenu{offeredFiles, {}};
    }
    void chooseFile(std::size_t index) {
        if (!live() || failed || messages->visible() || !files)
            return;
        invoke(Operation::ChooseFile, [&] {
            const auto &title = fileSnapshot.at(index).title;
            std::optional<SessionSoftware> item;
            for (const auto &candidate : offeredFiles)
                if (candidate.title == title && (!item || candidate.slot < item->slot))
                    item = candidate;
            if (item && item->slot >= session->state()->gateway.memory)
                throw std::runtime_error("Attachment slot exceeds gateway memory");
            const auto selected = item ? catalog("file.attached", {{"value", item->title}}) : catalog("file.none");
            auto label = prepareRemoteText(*data, *fonts, selected, RemoteTextStyle::Button, labelBounds[6], reference);
            attachmentChange = AttachmentChange{item ? static_cast<std::int32_t>(item->slot) : -1,
                                                 std::move(item), std::move(label)};
            closeFiles = true;
        });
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
        if (messages->show(content->catalogs().lookup(locale, "org.hackerelite.base:ui.action.failed.title"),
                           content->catalogs().lookup(locale, "org.hackerelite.base:ui.action.failed.body"), now))
            dialog = buttons->get("msgbox_title");
    }
    void reject() {
        if (messages->show(content->catalogs().lookup(locale, "org.hackerelite.base:ui.input.rejected.title"),
                           content->catalogs().lookup(locale, "org.hackerelite.base:ui.input.rejected.body"), now))
            dialog = buttons->get("msgbox_title");
    }
    template <typename Prepare> void invoke(Operation phase, Prepare prepare) {
        if (!live() || failed)
            return;
        if (operation)
            throw std::logic_error("Composer invocation is already active");
        operation = phase;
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
                s.operation.reset();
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
            if (operation != Operation::Start && !registered())
                throw std::runtime_error("Composer registrations changed");
            if (operation == Operation::Activate) {
                if (session->state()->missions.size() > 256)
                    throw std::runtime_error("Contact snapshot exceeds its limit");
                for (const auto &mission : session->state()->missions)
                    offeredContacts.push_back(mission.contact);
            }
            if (operation == Operation::Activate || operation == Operation::ChooseFile) {
                if (session->state()->gateway.software.size() > 256)
                    throw std::runtime_error("File snapshot exceeds its limit");
                offeredFiles = session->state()->gateway.software;
            }
            prepare();
            if (!live()) {
                cancel();
                return;
            }
            if (operation == Operation::Start) {
                if (!scrollTips || std::ranges::any_of(labels, [](const auto &v) { return !v; }) ||
                    std::ranges::any_of(initialFields, [](const auto &v) { return !v; }))
                    throw std::runtime_error("Composer start requires labels, fields and scroll text");
            } else if (operation == Operation::Prefill) {
                captions = std::move(stagedCaptions);
                captionWrites = stagedWrites;
                captionStarts.fill(now);
            } else if (operation == Operation::ChooseContact) {
                if (stagedCaptions[0]) {
                    captions[0] = std::move(stagedCaptions[0]);
                    captionWrites[0] = stagedWrites[0];
                    captionStarts[0] = now;
                }
                if (closeAddresses) {
                    addresses.reset();
                    contacts.clear();
                }
            } else if (operation == Operation::ChooseFile) {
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
            if (operation == Operation::Start || operation == Operation::Prefill)
                throw;
            failure(why);
        }
    }
    void prepareStart() {
        for (unsigned i = 0; i < 6; ++i) {
            auto label = prepareRemoteText(*data, *fonts, catalog(slots[i]), RemoteTextStyle::Button,
                                            labelBounds[i], reference);
            auto tooltip = i == 2 ? std::string{} : catalog(std::string(slots[i]) + ".tooltip").message.text;
            buttons->validateTooltip(tooltip);
            labels[i] = Label{std::move(label), std::move(tooltip)};
        }
        const SessionSoftware *attachment = nullptr;
        for (const auto &item : session->state()->gateway.software)
            if (initial.attachment >= 0 && std::uint32_t(initial.attachment) >= item.slot &&
                std::uint32_t(initial.attachment) - item.slot < item.size) {
                attachment = &item;
                break;
            }
        const auto selected = attachment ? catalog("file.attached", {{"value", attachment->title}})
                                         : catalog("file.none");
        auto fileLabel = prepareRemoteText(*data, *fonts, selected, RemoteTextStyle::Button, labelBounds[6], reference);
        auto fileTip = catalog("file.tooltip").message.text;
        buttons->validateTooltip(fileTip);
        labels[6] = Label{std::move(fileLabel), std::move(fileTip)};
        initialFields = {initial.to, initial.subject, initial.body};
        inputTips = {catalog("field.to.tooltip").message.text, catalog("field.subject.tooltip").message.text, {}};
        for (const auto &tip : inputTips)
            buttons->validateTooltip(tip);
        scrollTips = ScrollBarText{catalog("scroll.up").message.text, catalog("scroll.track").message.text,
                                  catalog("scroll.down").message.text};
        for (const auto &tip : {scrollTips->up, scrollTips->track, scrollTips->down})
            buttons->validateTooltip(tip);
    }
    void stageCaption(std::size_t index, const std::string &value, std::uint32_t duration) {
        auto target = fit(index, value);
        auto layout = prepareWrappedText(*data, *fonts, raw(target), fieldBounds[index]);
        if (index == 2 && layout.shaped)
            for (const auto &line : layout.shaped->lines)
                if (line.shaped.overflow || line.right - line.left > layout.shaped->bounds.w)
                    throw std::runtime_error("Composer prefill has an unbreakable body line");
        if (index < 2)
            prepareWrappedText(*data, *fonts, raw(target + "_"), fieldBounds[index]);
        auto caption = std::make_unique<CaptionReveal>(*data, fields[index]->caption);
        stagedWrites[index] = !target.empty();
        caption->start(std::move(target), now, duration);
        stagedCaptions[index] = std::move(caption);
    }
    void prefill(const MailPrefill &values) {
        const auto subject = fit(1, values.subject);
        stageCaption(0, values.to, 1);
        stageCaption(1, subject, static_cast<std::uint32_t>(subject.size() * 50));
        stageCaption(2, values.body, 1000);
    }
    MailPickerRow pickerRow(std::optional<std::size_t> key, CatalogSelection label, std::string tooltip,
                            SDL_Rect bounds, std::uint32_t duration) const {
        auto text = prepareRemoteText(*data, *fonts, label, RemoteTextStyle::Button, bounds, reference);
        buttons->validateTooltip(tooltip);
        return {key, std::move(text), std::move(tooltip), duration};
    }
    void activate(std::string_view action) {
        if (messages->visible())
            return;
        invoke(Operation::Activate, [&] {
            if (action == "close")
                stagedClose = true;
            else if (action == "clear") {
                auto label = prepareRemoteText(*data, *fonts, catalog("file.none"), RemoteTextStyle::Button,
                                                labelBounds[6], reference);
                replacement = Replacement{{" ", " ", " "}, true, std::move(label)};
            } else if (action == "send")
                notice = std::pair{catalog("send.unavailable.title"), catalog("send.unavailable.body")};
            else if (action == "to") {
                if (addresses)
                    closeAddresses = true;
                else {
                    stageAddresses();
                    auto &rows = addressMenu->rows;
                    constexpr SDL_Rect bounds{578, 210, 140, 15};
                    if (offeredContacts.empty())
                        rows.push_back(pickerRow({}, catalog("address.empty"), {}, bounds, 0));
                    else
                        for (std::size_t i = 0; i < offeredContacts.size(); ++i)
                            rows.push_back(pickerRow(i, catalog("address.contact", {{"value", offeredContacts[i]}}),
                                                     catalog("address.tooltip").message.text, bounds,
                                                     static_cast<std::uint32_t>(i * (500 / offeredContacts.size()))));
                }
            } else if (action == "file") {
                if (files)
                    closeFiles = true;
                else {
                    stageFiles();
                    auto &rows = fileMenu->rows;
                    constexpr SDL_Rect bounds{598, 683, 120, 15};
                    if (offeredFiles.empty())
                        rows.push_back(pickerRow({}, catalog("files.empty"), {}, bounds, 0));
                    else {
                        std::vector<std::size_t> order;
                        for (std::size_t i = 0; i < offeredFiles.size(); ++i)
                            order.push_back(i);
                        std::ranges::sort(order, [&](auto a, auto b) { return offeredFiles[a].slot < offeredFiles[b].slot; });
                        for (std::size_t i = 0; i < order.size(); ++i)
                            rows.push_back(pickerRow(order[i], catalog("files.title", {{"value", offeredFiles[order[i]].title}}),
                                                     catalog("files.tooltip").message.text, bounds,
                                                     static_cast<std::uint32_t>(i * (500 / order.size()))));
                    }
                }
            }
        });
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
    _state = std::make_shared<State>(renderer, data, content, fonts, theme, buttons, messages, session, initial,
                                     std::move(locale), now, localized, std::move(cancellation));
    _state->invoke(Operation::Start, [&] { _state->prepareStart(); });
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
        s.invoke(Operation::Prefill, [&] { s.prefill(*prefill); });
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
