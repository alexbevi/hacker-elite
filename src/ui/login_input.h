// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "ui/button_manager.h"
#include "i18n/text_buffer.h"
#include "ui/text_box.h"
#include "ui/text_renderer.h"
#include "ui/theme.h"
#include "ui/message_box.h"
#include "ui/caption_reveal.h"
#include "ui/text_input_owner.h"
#include <functional>
#include <map>

namespace HackerElite {

enum class InputFieldStyle { LoginName, LoginCode, Text, BoxedText, Password, TextArea, OverlayText };
struct InputFieldBinding {
    std::string id;
    InputFieldStyle style;
    std::string role{};
};
enum class InputReturnAction { Submit, Newline };
struct InputConfiguration {
    std::vector<InputFieldBinding> fields;
    std::string submit;
    InputReturnAction returnAction = InputReturnAction::Submit;
};

class FieldCaptions {
public:
    ~FieldCaptions();
    FieldCaptions(const FieldCaptions &) = delete;
    FieldCaptions &operator=(const FieldCaptions &) = delete;
    void cancel();
    bool active() const;

private:
    friend class LoginInput;
    struct State;
    explicit FieldCaptions(std::shared_ptr<State> state);
    std::shared_ptr<State> _state;
};

struct InputFieldReplacement {
    std::string id, value;
};
struct InputFieldReveal {
    std::string id, value;
    std::uint32_t duration, now;
};
class InputFieldPublication {
public:
    virtual ~InputFieldPublication() = default;
    virtual bool current() const noexcept = 0;
    virtual void publish() noexcept = 0;
};
class LoginInput {
public:
    // Main thread. Window/renderer, fonts, manager and message box outlive this session.
    // Register Name/Code before construction; use replace() for programmatic field updates.
    LoginInput(SDL_Window &window, SDL_Renderer &renderer, const IcuData &data, const FontSet &fonts,
               ButtonManager &buttons, MessageBox &messages, const CatalogSet &catalogs,
               const Theme &theme, std::string locale, bool referenceEnglish);
    // Explicit field roles and Enter target; editable registration order stays with the manager.
    LoginInput(SDL_Window &window, SDL_Renderer &renderer, const IcuData &data, const FontSet &fonts,
               ButtonManager &buttons, MessageBox &messages, const CatalogSet &catalogs,
               const Theme &theme, std::string locale, bool referenceEnglish, InputConfiguration configuration);
    ~LoginInput();
    LoginInput(const LoginInput &) = delete;
    LoginInput &operator=(const LoginInput &) = delete;
    // A key handler runs after focus and IME handling. No result delegates to the editor.
    bool event(const SDL_Event &event, const std::function<std::optional<bool>(const SDL_KeyboardEvent &)> &onKey = {});
    // Whole seconds for the stand-alone widget clock.
    void draw(std::int64_t now);
    bool animating() const;
    bool composing() const { return _composition.has_value(); }
    void handoffFocus(LoginInput &previous);
    // Read the highlighted role even while the old controls are detached for replacement.
    std::optional<std::string> focusedRole() const;
    std::shared_ptr<Button> fieldForRole(std::string_view role) const;
    bool replace(std::string_view id, std::string text);
    // Prepare all field layouts/glyphs without changing values or pending reveal.
    // Check current() immediately before no-throw publication on the UI thread.
    std::unique_ptr<InputFieldPublication> prepareReplacements(std::span<const InputFieldReplacement> values,
                                                               std::optional<InputFieldReveal> reveal = {});
    // Two configured fields only. Validates both targets before replacing pending work. Caller retains the guard;
    // its cancellation/destruction cannot cancel a newer request. No focus change.
    std::unique_ptr<FieldCaptions> animateFields(std::string name, std::string code,
                                               std::int64_t millisecondsPerGrapheme, std::uint32_t now);
    // Call after queued input, before the next draw. Typing does not cancel reveal.
    void updateCaptions(std::uint32_t now, bool enabled = true);
    std::optional<InputFieldReveal> committedReveal(std::string_view id) const;
    // Rejected edits preserve the value/frame. Diagnostics contain no entered text.
    const std::string &lastError() const { return _error; }

private:
    struct Publication;
    struct Field {
        std::shared_ptr<Button> button;
        InputFieldStyle style;
        TextBuffer value;
        bool legacy;
        std::vector<std::string> lines;
        std::vector<std::string> cursorLines;
        std::optional<TextBox> shaped;
    };
    struct Composition {
        std::shared_ptr<Button> button;
        std::unique_ptr<Field> preview;
        std::size_t first = 0, cursor = 0, last = 0;
    };
    std::unique_ptr<Field> prepare(const std::shared_ptr<Button> &button, InputFieldStyle style,
                                 std::string text, bool composition = false) const;
    struct Colors { Rgb background, text, border; int rightInset; };
    Colors colors(InputFieldStyle style) const;
    bool multiline(InputFieldStyle style) const;
    Field *focused() const;
    const Field *caretField() const;
    void synchronize();
    void cancelComposition();
    void composition(const SDL_TextEditingEvent &event, const Field &field);
    void reject(std::string diagnostic);
    int caretX(const Field &field, std::size_t offset) const;
    int originX(const Field &field) const;
    std::size_t caretLine(const Field &field, std::size_t offset) const;
    int baseline(const Field &field) const;
    void decorate(const Field &field, const Composition &composition);
    bool edit(std::string_view id, TextBuffer value);
    SDL_Window *_window;
    TextInputOwner _textInput;
    SDL_Renderer *_renderer;
    IcuData _data;
    const FontSet *_fonts;
    ButtonManager *_buttons;
    MessageBox *_messages;
    CatalogSelection _rejectionTitle, _rejectionBody;
    std::string _locale;
    bool _reference;
    Rgb _background, _foreground, _pageBackground, _textBorder;
    TextRenderer _text;
    std::vector<std::unique_ptr<Field>> _fields;
    std::map<std::string, std::shared_ptr<Button>, std::less<>> _roleControls;
    std::string _submit;
    std::weak_ptr<Button> _submitControl;
    InputReturnAction _returnAction;
    std::weak_ptr<FieldCaptions::State> _captions;
    std::array<std::shared_ptr<FieldCaptions::State>,2> _committedCaptions;
    std::weak_ptr<Button> _active;
    std::optional<Composition> _composition;
    bool _windowFocused = true;
    std::string _error;
    std::shared_ptr<bool> _alive = std::make_shared<bool>(true);
};

} // namespace HackerElite
