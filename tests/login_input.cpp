// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/login_controls.h"
#include "ui/login_input.h"
#include "resources/detail.h"

#include <SDL3/SDL_main.h>
#include <array>
#include <cstring>
#include <iostream>

namespace {
using namespace HackerElite;
void require(bool value, const char *why) { if (!value) throw std::runtime_error(why); }
void check(bool value) { if (!value) throw std::runtime_error(SDL_GetError()); }
struct SdlLifetime { ~SdlLifetime() { SDL_Quit(); } };
using Surface = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>;
Surface frame(SDL_Renderer &renderer) {
    Surface raw(SDL_RenderReadPixels(&renderer, nullptr), SDL_DestroySurface); check(bool(raw));
    Surface rgba(SDL_ConvertSurface(raw.get(), SDL_PIXELFORMAT_RGBA32), SDL_DestroySurface); check(bool(rgba));
    check(SDL_RenderPresent(&renderer)); return rgba;
}
bool same(SDL_Surface &a, SDL_Surface &b) {
    if (a.w != b.w || a.h != b.h) return false;
    for (int y = 0; y < a.h; ++y)
        if (std::memcmp(static_cast<const std::uint8_t *>(a.pixels) + y * a.pitch,
                        static_cast<const std::uint8_t *>(b.pixels) + y * b.pitch, static_cast<std::size_t>(a.w) * 4)) return false;
    return true;
}
bool key(LoginInput &input, SDL_WindowID window, SDL_Keycode code, SDL_Keymod modifiers = 0, bool repeat = false) {
    SDL_Event event{}; event.type = SDL_EVENT_KEY_DOWN; event.key.windowID = window;
    event.key.key = code; event.key.mod = modifiers; event.key.repeat = repeat;
    return input.event(event);
}
bool text(LoginInput &input, SDL_WindowID window, const char *text) {
    SDL_Event event{}; event.type = SDL_EVENT_TEXT_INPUT; event.text.windowID = window; event.text.text = text;
    // SDL copies the text payload when queueing it, as it does for platform text input.
    check(SDL_PushEvent(&event)); bool handled = false;
    while (SDL_PollEvent(&event)) if (event.type == SDL_EVENT_TEXT_INPUT) handled = input.event(event);
    return handled;
}
bool editing(LoginInput &input, SDL_WindowID window, const char *value, int start = -1, int length = -1) {
    SDL_Event event{}; event.type = SDL_EVENT_TEXT_EDITING; event.edit.windowID = window;
    event.edit.text = value; event.edit.start = start; event.edit.length = length;
    check(SDL_PushEvent(&event)); bool handled = false;
    while (SDL_PollEvent(&event)) if (event.type == SDL_EVENT_TEXT_EDITING) handled = input.event(event);
    return handled;
}
void hover(LoginInput &input, SDL_Renderer &renderer, SDL_WindowID window, float x, float y) {
    SDL_Event event{}; event.type = SDL_EVENT_MOUSE_MOTION; event.motion.windowID = window;
    check(SDL_RenderCoordinatesToWindow(&renderer, x, y, &event.motion.x, &event.motion.y)); input.event(event);
}
void registration() {
    ButtonManager buttons;
    auto name = buttons.add("name", {0, 0, 10, 10}), code = buttons.add("code", {11, 0, 10, 10});
    buttons.makeEditable("name"); buttons.makeEditable("code");
    require(!buttons.highlighted(), "Editable registration assigned initial focus");
    buttons.highlightNextEditable(); require(buttons.highlighted() == name, "First Tab skipped Name");
    buttons.highlightNextEditable(); require(buttons.highlighted() == code, "Second Tab skipped Code");
    buttons.highlightNextEditable(); require(buttons.highlighted() == name, "Tab did not wrap");
    buttons.remove(name); require(!buttons.editable("name") && !buttons.highlighted(), "Removal retained editability/focus");
    auto replacement = buttons.add("name", {0, 0, 10, 10}); buttons.makeEditable("name"); buttons.remove(name);
    require(buttons.editable("name"), "Stale teardown removed replacement's editable registration");
    buttons.highlightNextEditable(); require(buttons.highlighted() == code, "Removal changed surviving registration order");
    buttons.clear(); require(!buttons.editable("code") && !buttons.highlighted(), "Clear retained editable registrations");
    (void)replacement;
    ButtonManager clock;
    require(clock.cursorVisible(100) && !clock.cursorVisible(100), "Native first/same-second cursor order changed");
    require(clock.cursorVisible(101) && clock.cursorVisible(101), "Cursor did not show at deadline minus one");
    require(clock.cursorVisible(102) && !clock.cursorVisible(102), "Cursor deadline did not advance");
    clock.clear(); require(!clock.cursorVisible(102), "Control teardown reset the shared cursor deadline");
}

void replaceEditableControls() {
    ButtonManager buttons;
    auto first = buttons.add("first", {0, 0, 10, 10});
    auto field = buttons.add("filter", {20, 0, 10, 10});
    auto submit = buttons.add("apply", {40, 0, 10, 10});
    auto last = buttons.add("last", {60, 0, 10, 10});
    // Tab order is independent of drawing order.
    for (const auto &control : {last, field, first})
        buttons.makeEditable(control->id());
    field->tooltip = "Filter";
    buttons.pointer(PointerAction::Move, 21, 1);
    buttons.pointer(PointerAction::Down, 21, 1);
    const auto original = buttons.drawing();
    const std::array removed{field, submit};
    std::shared_ptr<Button> abandoned;
    {
        ButtonManager::Replacement replacement(buttons, removed);
        require(!buttons.get("filter") && !buttons.editable("filter") && buttons.editable("first"),
                "Detached field retained an editable role or removed a surviving role");
        abandoned = buttons.add("filter", {20, 0, 10, 10});
        buttons.makeEditable("filter");
        buttons.add("candidate", {80, 0, 10, 10});
        buttons.makeEditable("candidate");
        // Uncommitted candidate teardown can remove its own editable registration.
        buttons.remove(abandoned);
    }
    const auto restored = buttons.drawing();
    require(restored.size() == original.size(), "Rollback retained candidate controls");
    for (std::size_t i = 0; i < original.size(); ++i)
        require(restored[i].button == original[i].button && restored[i].state == original[i].state,
                "Rollback changed old control order or interaction");
    require(buttons.editable("filter") && !buttons.editable("candidate") && buttons.tooltip() == "Filter" &&
                buttons.highlighted() == field,
            "Rollback lost old editability/focus or retained a candidate Tab entry");
    buttons.remove(abandoned);
    buttons.highlightNextEditable();
    require(buttons.highlighted() == first, "Rollback changed the old field's Tab successor");
    buttons.highlightNextEditable();
    require(buttons.highlighted() == last, "Rollback changed Tab wrap order");
    buttons.highlightNextEditable();
    require(buttons.highlighted() == field, "Rollback failed to restore the old editable slot");

    // Validate every outgoing identity before detaching any of them.
    ButtonManager foreign;
    auto unregistered = foreign.add("foreign", {0, 0, 1, 1});
    const std::array invalid{field, unregistered};
    bool rejected = false;
    try {
        ButtonManager::Replacement replacement(buttons, invalid);
    } catch (const std::runtime_error &) {
        rejected = true;
    }
    require(rejected && buttons.get("filter") == field && buttons.editable("filter") && buttons.highlighted() == field,
            "Rejected replacement partially detached an editable screen");

    buttons.highlight(first);
    buttons.press(first);
    const auto tooltip = buttons.tooltip();
    unsigned presses = 0;
    buttons.setPressFeedback([&] { ++presses; });
    std::shared_ptr<Button> next;
    {
        ButtonManager::Replacement replacement(buttons, removed);
        next = buttons.add("filter", {20, 0, 50, 10});
        buttons.makeEditable("filter");
        using Replacement = ButtonManager::Replacement;
        replacement.commit(Replacement::Interaction::Retain, Replacement::Placement::PreviousLayer);
        require(buttons.findAt({61, 1}) == last, "A reloaded control captured another layer's hit");
    }
    buttons.remove(field);
    buttons.remove(submit);
    require(buttons.get("filter") == next && buttons.editable("filter") &&
                buttons.state(first) == ButtonState::Pressed && buttons.highlighted() == first &&
                buttons.tooltip() == tooltip,
            "Committed replacement or stale teardown lost new roles/surviving interaction");
    for (const auto &expected : {next, last, first, next}) {
        buttons.highlightNextEditable();
        require(buttons.highlighted() == expected, "Committed editable order contains a stale or duplicate slot");
    }
    buttons.press(next);
    require(presses == 1, "Control replacement discarded shared press feedback");
    const std::array retire{next};
    {
        ButtonManager::Replacement replacement(buttons, retire);
        replacement.commit();
    }
    require(!buttons.get("filter") && !buttons.editable("filter") && !buttons.highlighted() &&
                buttons.state(next) == ButtonState::Normal && buttons.tooltip().empty(),
            "Default commit retained a retired field's role or interaction");
    buttons.highlightNextEditable();
    require(buttons.highlighted() == last, "Field retirement changed surviving Tab order");
}

void run(const std::filesystem::path &root, const IcuData &data, const ContentSet &content, const std::filesystem::path &fallback) {
    const auto &catalogs = content.catalogs();
    Resources resources; resources.load(root, ResourceVariant::MacOS);
    LoginAssets assets(resources, {Detail::readFile(fallback, Detail::maxResourceBytes),
        Detail::readFile(fallback.parent_path() / "shaping.ttf", Detail::maxResourceBytes)});
    const CatalogLogin scene(data, content, "en", assets.fonts);
    LoginControls controls(data, assets.fonts, catalogs, "en", scene); auto &buttons = controls.buttons;
    const SdlLifetime sdl;
    check(SDL_SetHintWithPriority(SDL_HINT_IME_IMPLEMENTED_UI, "composition", SDL_HINT_OVERRIDE));
    check(SDL_Init(SDL_INIT_VIDEO));
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("Hacker Elite text-input contract", 1024, 768, SDL_WINDOW_RESIZABLE), SDL_DestroyWindow); check(bool(window));
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(), nullptr), SDL_DestroyRenderer); check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(), 1024, 768, SDL_LOGICAL_PRESENTATION_LETTERBOX));
    const auto id = SDL_GetWindowID(window.get()); CatalogLoginPreview view(*renderer, assets, scene);
    auto input = std::make_unique<LoginInput>(*window, *renderer, data, assets.fonts, buttons, controls.messages, catalogs, assets.theme, "en", true);
    auto draw = [&] { buttons.cursorVisible(100); view.draw(&buttons); input->draw(100); return frame(*renderer); };
    view.draw(&buttons); auto reference = frame(*renderer); auto empty = draw();
    require(same(*reference, *empty), "Empty editor changed reference pixels");
    const std::array badFields{InputFieldReplacement{"userid_name", "staged"},
                               InputFieldReplacement{"userid_code", std::string("\xff", 1)}};
    bool rejected = false;
    try {
        (void)input->prepareReplacements(badFields);
    } catch (const std::exception &) {
        rejected = true;
    }
    require(rejected && buttons.get("userid_name")->caption.empty() && buttons.get("userid_code")->caption.empty(),
            "Failed second field preparation changed the first field");
    const std::array edits{InputFieldReplacement{"userid_name", "A"}, InputFieldReplacement{"userid_code", "B"}};
    auto publication = input->prepareReplacements(edits);
    require(publication->current() && buttons.get("userid_name")->caption.empty(), "Preparation changed live input");
    publication->publish();
    require(!publication->current() && buttons.get("userid_name")->caption == "A" &&
                buttons.get("userid_code")->caption == "B",
            "Prepared fields did not publish together/consume their command");
    require(input->replace("userid_name", "") && input->replace("userid_code", ""),
            "Cannot restore prepared input fixture");
    auto namePrefill=input->animateFields("AB","older",50,1000);
    auto codeReveal=input->prepareReplacements({},InputFieldReveal{"userid_code","new",150,1025});
    codeReveal->publish();
    input->updateCaptions(1060);
    require(buttons.get("userid_name")->caption=="A" && input->animating(),
            "Code publication cancelled an unrelated Name reveal");
    namePrefill->cancel();
    input->updateCaptions(1175);
    require(buttons.get("userid_code")->caption=="new" && buttons.get("userid_name")->caption=="A",
            "Old caption cancellation stopped the newer Code request or resumed Name");
    input->updateCaptions(1500);
    require(buttons.get("userid_code")->caption=="new","Superseded Code prefill overwrote completion");
    require(input->replace("userid_name","") && input->replace("userid_code",""),"Cannot restore animated input fixture");
    require(!SDL_TextInputActive(window.get()) && !text(*input, id, "A"), "Unfocused input changed a field/enabled text input");
    key(*input, id, SDLK_TAB);
    require(SDL_TextInputActive(window.get()) && buttons.highlighted()->id() == "userid_name", "Tab failed to enable Name input");
    SDL_Rect area{}; int cursor; check(SDL_GetTextInputArea(window.get(), &area, &cursor));
    require(area.x == 461 && area.y == 479 && area.w == 147 && area.h == 15 && cursor == 10, "Input area did not use window coordinates");
    require(!key(*input, id, SDLK_A) && buttons.get("userid_name")->caption.empty(), "Keydown duplicated committed text");
    text(*input, id, "A"); text(*input, id, "\u0301");
    require(buttons.get("userid_name")->caption == "A\u0301" && input->lastError().empty(), "Combining commit was rejected/split");
    auto composed = draw(); require(!same(*composed, *empty), "Committed Unicode did not render");
    key(*input, id, SDLK_BACKSPACE); require(buttons.get("userid_name")->caption.empty(), "Backspace split the final grapheme");
    text(*input, id, "AV"); key(*input, id, SDLK_BACKSPACE, 0, true);
    require(buttons.get("userid_name")->caption == "A", "Repeated Backspace did not edit");
    key(*input, id, SDLK_ESCAPE); require(buttons.get("userid_name")->caption.empty(), "Escape did not clear");
    require(!key(*input, id, SDLK_LEFT) && !key(*input, id, SDLK_DELETE), "Navigation introduced a native-absent editing command");
    key(*input, id, SDLK_TAB, SDL_KMOD_SHIFT);
    require(buttons.highlighted()->id() == "userid_code", "Shift-Tab incorrectly moved backwards");
    text(*input, id, "A\u0301"); require(buttons.get("userid_code")->caption == "A\u0301", "Code lost original UTF-8");
    auto mask = draw(); require(input->replace("userid_code", "A"), "ASCII Code replacement failed");
    auto asciiMask = draw(); require(same(*mask, *asciiMask), "Code mask counted bytes instead of graphemes");
    require(input->replace("userid_name", std::string(1000, 'i')), "Field width truncated/rejected a long value");
    require(buttons.get("userid_name")->caption.size() == 1000, "Stored Name was clipped to its draw region");
    auto longName = draw(); require(input->replace("userid_name", std::string(24, 'i')), "Native prefix replacement failed");
    auto prefix = draw(); require(same(*longName, *prefix), "Name stopped using native average-width wrapping/clipping");
    const auto saved = buttons.get("userid_name")->caption;
    require(!input->replace("userid_name", "\xf0\x9f\x91\xa9") && !input->lastError().empty(), "Missing Name glyph was accepted");
    require(!input->replace("userid_name", std::string("\xc0\xaf", 2)), "Invalid UTF-8 was accepted");
    require(!input->replace("userid_name", std::string(65537, 'A')), "Rendering limit was ignored");
    require(buttons.get("userid_name")->caption == saved, "Rejected edit changed the live value"); auto retained = draw();
    require(same(*prefix, *retained), "Rejected edit changed the live frame");
    require(input->replace("userid_code", std::string(65536, 'A')), "Exact rendering byte ceiling was rejected");
    require(buttons.get("userid_code")->caption.size() == 65536, "Exact-ceiling Code was shortened");
    auto fullMask = draw(); require(input->replace("userid_code", std::string(1000, 'A')), "Long mask replacement failed");
    auto clippedMask = draw(); require(same(*fullMask, *clippedMask), "Long mask changed clipped output");
    require(input->replace("userid_code", "A"), "Code restoration failed");
    controls.messages.close();
    text(*input, id, "`\n"); require(buttons.get("userid_code")->caption == "A", "Reserved/control text changed Code");
    controls.messages.close();
    hover(*input, *renderer, id, 470, 480);
    SDL_Event down{}; down.type = SDL_EVENT_MOUSE_BUTTON_DOWN; down.button.windowID = id; down.button.button = SDL_BUTTON_LEFT;
    down.button.x = 470; down.button.y = 510; input->event(down);
    text(*input, id, "V"); require(buttons.get("userid_name")->caption == saved + "V" && buttons.get("userid_code")->caption == "A", "Press changed hover-based focus");
    const auto title = catalogs.lookup("en", "hacker-elite:ui.messagebox.close"); controls.messages.show(title, title, 0);
    hover(*input, *renderer, id, 10, 10); key(*input, id, SDLK_ESCAPE);
    require(controls.messages.visible() && buttons.get("userid_name")->caption.empty(), "Message box filtered Escape or dismissed");
    int proceeds = 0; buttons.get("userid_proceed")->on(PointerAction::Up, [&](Button &) { ++proceeds; });
    key(*input, id, SDLK_RETURN); key(*input, id, SDLK_KP_ENTER);
    require(proceeds == 2 && buttons.get("userid_name")->caption.empty(), "Return was blocked by modal/inserted a newline");
    controls.messages.close(); hover(*input, *renderer, id, 975, 450);
    require(!SDL_TextInputActive(window.get()) && !text(*input, id, "A"), "Noneditable hover retained input focus");
    key(*input, id, SDLK_TAB); require(buttons.highlighted()->id() == "userid_name", "Tab from noneditable skipped first field");
    SDL_Event focus{}; focus.type = SDL_EVENT_WINDOW_FOCUS_LOST; focus.window.windowID = id; input->event(focus);
    require(!SDL_TextInputActive(window.get()) && !text(*input, id, "A"), "Unfocused window accepted text");
    focus.type = SDL_EVENT_WINDOW_FOCUS_GAINED; input->event(focus); require(SDL_TextInputActive(window.get()), "Focus gain did not resume input");
    require(!text(*input, id + 100, "A"), "Foreign-window text was accepted");
    require(input->replace("userid_name", "A"), "Cursor setup failed");
    auto drawAt = [&](std::int64_t now) { view.draw(&buttons); input->draw(now); return frame(*renderer); };
    auto visibleCursor = drawAt(200), hiddenCursor = drawAt(200);
    require(!same(*visibleCursor, *hiddenCursor) && buttons.get("userid_name")->caption == "A", "Name cursor did not blink without changing stored text");
    require(input->animating(), "Name cursor did not request event-loop redraws");
    require(editing(*input, id, "\u0301V", 0, 1), "Composition was not routed");
    require(buttons.get("userid_name")->caption == "A" && !input->animating(), "Preedit committed/reset the blink clock");
    check(SDL_GetTextInputArea(window.get(), &area, &cursor)); const auto atStart = cursor;
    auto selectedStart = drawAt(200);
    editing(*input, id, "\u0301V", 1, 1); check(SDL_GetTextInputArea(window.get(), &area, &cursor));
    require(cursor > atStart, "Composition scalar cursor did not cross a joined grapheme");
    auto selectedEnd = drawAt(200); require(!same(*selectedStart, *selectedEnd), "IME cursor/selection did not change pixels");
    const auto priorCode=buttons.get("userid_code")->caption;
    auto isolatedCode=input->prepareReplacements({},InputFieldReveal{"userid_code","B",50,2000});
    isolatedCode->publish();
    input->updateCaptions(2050);
    require(buttons.get("userid_code")->caption=="B" && buttons.highlighted()->id()=="userid_name",
            "Code reveal changed focus or failed to complete under Name preedit");
    require(input->replace("userid_code",priorCode),"Cannot restore isolated Code fixture");
    key(*input, id, SDLK_RETURN); key(*input, id, SDLK_BACKSPACE);
    require(proceeds == 2 && buttons.get("userid_name")->caption == "A", "IME confirmation/edit key escaped to native actions");
    text(*input, id, "\u0301V"); require(buttons.get("userid_name")->caption == "A\u0301V" && input->animating(), "IME commit duplicated/lost preedit");
    editing(*input, id, "A"); key(*input, id, SDLK_ESCAPE);
    require(buttons.get("userid_name")->caption == "A\u0301V", "Composition Escape cleared committed text");
    key(*input, id, SDLK_ESCAPE); require(buttons.get("userid_name")->caption.empty(), "Second Escape did not reach native clear");
    editing(*input, id, "fi", 1, 0); auto noSelection = drawAt(200);
    editing(*input, id, "fi", 1, 1); auto ligatureSelection = drawAt(200);
    require(!same(*noSelection, *ligatureSelection), "Zero-length selection painted the whole ligature as selected");
    editing(*input, id, "AV\u200f", 2, 0); check(SDL_GetTextInputArea(window.get(), &area, &cursor)); const auto beforeControl = cursor;
    editing(*input, id, "AV\u200f", 3, 0); check(SDL_GetTextInputArea(window.get(), &area, &cursor));
    require(cursor == beforeControl, "Trailing invisible bidi control reset the candidate anchor");
    key(*input, id, SDLK_ESCAPE);
    require(input->replace("userid_name", "\u0628"), "RTL fixture setup failed");
    editing(*input, id, "\u0628\u0628", 0, 1); check(SDL_GetTextInputArea(window.get(), &area, &cursor)); const auto rtlStart = cursor;
    auto rtlSelection = drawAt(200);
    editing(*input, id, "\u0628\u0628", 2, 0); check(SDL_GetTextInputArea(window.get(), &area, &cursor));
    require(cursor < rtlStart, "RTL composition cursor moved in logical/LTR order");
    auto rtlEnd = drawAt(200); require(!same(*rtlSelection, *rtlEnd), "RTL selection/cursor produced the same frame");
    key(*input, id, SDLK_ESCAPE); require(buttons.get("userid_name")->caption == "\u0628", "RTL preedit cancellation changed committed text");
    editing(*input, id, "A"); key(*input, id, SDLK_TAB);
    require(buttons.highlighted()->id() == "userid_code" && !input->animating(), "Tab failed to cancel preedit and move focus");
    auto codeFirst = drawAt(300), codeSecond = drawAt(300);
    require(same(*codeFirst, *codeSecond), "Code acquired a blinking native cursor");
    const auto storedCode = buttons.get("userid_code")->caption;
    editing(*input, id, "\xf0\x9f\x91\xa9\xe2\x80\x8d\xf0\x9f\x92\xbb", 3, 0);
    auto secretPreview = drawAt(300);
    editing(*input, id, "V", 1, 0); auto asciiPreview = drawAt(300);
    require(same(*secretPreview, *asciiPreview) && buttons.get("userid_code")->caption == storedCode, "Preedit Code leaked secret glyphs or counted bytes");
    editing(*input, id, ""); require(buttons.get("userid_code")->caption == storedCode, "Empty preedit cleared committed Code");
    require(!editing(*input, id + 100, "A"), "Foreign-window composition was accepted");
    editing(*input, id, "A"); focus.type = SDL_EVENT_WINDOW_FOCUS_LOST; input->event(focus);
    focus.type = SDL_EVENT_WINDOW_FOCUS_GAINED; input->event(focus); key(*input, id, SDLK_RETURN);
    require(proceeds == 3 && buttons.get("userid_code")->caption == storedCode, "Focus loss retained preedit/actions shield");
    editing(*input, id, "A", 99, 0);
    require(controls.messages.visible() && !input->lastError().empty() && buttons.get("userid_code")->caption == storedCode, "Bad IME offsets did not preserve input/show feedback");
    require(buttons.get("msgbox_title")->caption == catalogs.lookup("en", "hacker-elite:ui.input.rejected.title").message.text, "Rejection title bypassed the catalog");
    controls.messages.update(static_cast<std::uint32_t>(SDL_GetTicks()) + 100000);
    require(controls.messages.text() == catalogs.lookup("en", "hacker-elite:ui.input.rejected.body").message.text, "Rejection body included diagnostics/entered text");
    editing(*input, id, ""); controls.messages.close();
    auto expiredPublication = input->prepareReplacements(edits);
    const auto beforeExpiredName = buttons.get("userid_name")->caption;
    buttons.get("userid_proceed")->on(PointerAction::Up, [&](Button &) { input.reset(); });
    key(*input, id, SDLK_RETURN); require(!input && !SDL_TextInputActive(window.get()), "Return callback failed to tear down input safely");
    require(!expiredPublication->current(), "Destroyed editor retained a prepared field publication");
    expiredPublication->publish();
    require(buttons.get("userid_name")->caption == beforeExpiredName, "Expired publication changed a surviving widget");
    auto replacement = std::make_unique<LoginInput>(*window, *renderer, data, assets.fonts, buttons, controls.messages, catalogs, assets.theme, "en", true);
    buttons.get("userid_proceed")->on(PointerAction::Up, [&](Button &) { replacement.reset(); });
    SDL_Event up{}; up.type = SDL_EVENT_MOUSE_BUTTON_UP; up.button.windowID = id; up.button.button = SDL_BUTTON_LEFT; up.button.x = 550; up.button.y = 553;
    replacement->event(up); require(!replacement, "Pointer callback failed to destroy input session");
    const CatalogLogin fallbackScene(data, content, "fr", assets.fonts);
    LoginControls localized(data, assets.fonts, catalogs, "fr", fallbackScene);
    CatalogLoginPreview localizedView(*renderer, assets, fallbackScene);
    LoginInput localizedInput(*window, *renderer, data, assets.fonts, localized.buttons, localized.messages, catalogs, assets.theme, "fr", false);
    require(localizedInput.replace("userid_name", "A\u0301V"), "Localized unwrapped Name preparation failed");
    require(localizedInput.replace("userid_code", "\xf0\x9f\x91\xa9\xe2\x80\x8d\xf0\x9f\x92\xbb"), "Masked Code required coverage of the secret glyphs");
    localizedView.draw(&localized.buttons); localizedInput.draw(100); frame(*renderer);
    key(localizedInput, id, SDLK_TAB);
    require(!localizedInput.replace("userid_name", "\xf0\x9f\x91\xa9"), "Missing input glyph was accepted");
    require(localized.messages.visible() && localized.buttons.get("msgbox_title")->caption == catalogs.lookup("fr", "hacker-elite:ui.input.rejected.title").message.text, "Localized rejection did not use selected catalog text");
    localized.messages.update(static_cast<std::uint32_t>(SDL_GetTicks()) + 100000);
    require(localized.messages.text() == catalogs.lookup("fr", "hacker-elite:ui.input.rejected.body").message.text, "Fallback rejection body was not selected");
    MessageBoxView messageView(*renderer, assets.fonts, assets.theme); messageView.draw(localized.messages); frame(*renderer);
    localized.messages.close();
    editing(localizedInput, id, "V", 0, 1); localizedInput.draw(100); frame(*renderer);
    SDL_Rect beforeResize{}; check(SDL_GetTextInputArea(window.get(), &beforeResize, &cursor));
    check(SDL_SetWindowSize(window.get(), 1600, 900)); SDL_PumpEvents();
    focus.type = SDL_EVENT_WINDOW_RESIZED; localizedInput.event(focus);
    SDL_Rect afterResize{}; check(SDL_GetTextInputArea(window.get(), &afterResize, &cursor));
    require(afterResize.w > beforeResize.w && afterResize.x > beforeResize.x, "Resized input area stayed in logical coordinates");
    localized.buttons.clear(); localizedInput.draw(100);
    require(!SDL_TextInputActive(window.get()) && !text(localizedInput, id, "A"), "Removed fields retained platform input");
    std::cout << "Video: " << SDL_GetCurrentVideoDriver() << "; renderer: " << SDL_GetRendererName(renderer.get()) << '\n';
    std::cout << "Hover/Tab focus, Unicode commits, grapheme edits, masks, clipped frames and input teardown passed\n";
}
}
int main(int argc, char *argv[]) {
    try {
        if (argc != 5) return 2;
        const auto path = [](const char *v) { const std::string_view s(v); return std::filesystem::path(std::u8string(s.begin(), s.end())); };
        registration();
        replaceEditableControls();
        const IcuData data(path(argv[2])); const auto content = ContentSet::load({path(argv[3])}, &data);
        run(path(argv[1]), data, content, path(argv[4])); return 0;
    } catch (const std::exception &error) { std::cerr << "Login input: " << error.what() << '\n'; return 1; }
}
