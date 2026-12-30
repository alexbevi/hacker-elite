// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/message_box.h"
#include "content/content_set.h"
#include "resources/detail.h"
#include "debug/log.h"

#include <SDL3/SDL_main.h>
#include <cstring>
#include <iostream>

namespace {
using namespace HackerElite;
struct SdlLifetime { ~SdlLifetime() { SDL_Quit(); } };
void check(bool value) { if (!value) throw std::runtime_error(SDL_GetError()); }
void require(bool value, const char *reason) { if (!value) throw std::runtime_error(reason); }
template<class F> void rejects(F operation) {
    try { operation(); } catch (const std::exception &) { return; }
    throw std::runtime_error("Expected message-box preparation failure");
}
using Surface = std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)>;
Surface frame(SDL_Renderer &renderer) {
    Surface raw(SDL_RenderReadPixels(&renderer, nullptr), SDL_DestroySurface); check(bool(raw));
    Surface pixels(SDL_ConvertSurface(raw.get(), SDL_PIXELFORMAT_RGBA32), SDL_DestroySurface); check(bool(pixels));
    check(SDL_RenderPresent(&renderer)); return pixels;
}
bool same(SDL_Surface &a, SDL_Surface &b) {
    if (a.w != b.w || a.h != b.h) return false;
    for (int y = 0; y < a.h; ++y)
        if (std::memcmp(static_cast<const std::uint8_t *>(a.pixels) + y * a.pitch,
                        static_cast<const std::uint8_t *>(b.pixels) + y * b.pitch, static_cast<std::size_t>(a.w) * 4)) return false;
    return true;
}
void pixel(SDL_Surface &image, int x, int y, Rgb expected, int tolerance = 0) {
    Uint8 r, g, b, a; check(SDL_ReadSurfacePixel(&image, x, y, &r, &g, &b, &a));
    if (std::abs(int(r) - expected.r) > tolerance || std::abs(int(g) - expected.g) > tolerance
        || std::abs(int(b) - expected.b) > tolerance || a != 255)
        throw std::runtime_error("Message-box pixel " + std::to_string(x) + "," + std::to_string(y)
            + ": expected " + std::to_string(expected.r) + "," + std::to_string(expected.g) + "," + std::to_string(expected.b)
            + "; got " + std::to_string(r) + "," + std::to_string(g) + "," + std::to_string(b) + "," + std::to_string(a));
}
CatalogSelection synthetic(std::string text, bool legacy = true) {
    const auto provider = legacy ? "hacker-elite" : "org.example.message";
    return {{std::move(text), "en", false}, provider, provider};
}
void background(SDL_Renderer &renderer) {
    check(SDL_SetRenderClipRect(&renderer, nullptr));
    check(SDL_SetRenderDrawColor(&renderer, 13, 17, 19, 255)); check(SDL_RenderClear(&renderer));
}

void diagnostics(const IcuData &data, const FontSet &fonts, const ContentSet &content) {
    ButtonManager buttons;
    MessageBox box(data, buttons, fonts, content, "en", 1024, 768);
    require(box.show(synthetic("Information"), synthetic("Ready\n100%"), 0), "Information box was rejected");
    require(!box.showError(synthetic("Rejected"), synthetic("Never visible"), 0), "Modal conflict was accepted");
    for (unsigned tick = 0; tick < 10; ++tick) box.update(tick * 100);
    box.close();
    require(box.showDiagnostic(synthetic("Failure"), synthetic("Could not finish\nRetry"), "HE-12", 1000), "Error box was rejected");
    for (unsigned tick = 0; tick < 10; ++tick) box.update(1000 + tick * 100);
}

void responses(const IcuData &data, const FontSet &fonts, const ContentSet &content) {
    ButtonManager buttons;
    MessageBox box(data, buttons, fonts, content, "en", 1024, 768);
    const auto title = content.catalogs().lookup("en", "hacker-elite:ui.messagebox.close");
    const auto body = synthetic("abcd");
    int yes = 0, no = 0;
    require(box.showYesNo(title, body, 0, [&] { ++yes; }, [&] { ++no; }), "First box was rejected");
    box.update(51);
    require(box.text() == "a" && box.animating(), "Body lost native first-character timing");
    require(!box.show(synthetic(std::string("bad\0", 4)), body, 1), "Second request was inspected/replaced");
    require(box.text() == "a", "Rejected open reset the caption");
    require(box.pointer(PointerAction::Move, 10, 10) && box.pointer(PointerAction::Down, 364, 300)
            && box.pointer(PointerAction::Up, 364, 300) && yes == 0 && no == 0, "Passive controls leaked input");
    box.pointer(PointerAction::Down, 400, 371);
    box.pointer(PointerAction::Up, 628, 381); // No right/bottom edges; release differs from press.
    require(no == 1 && yes == 0 && box.visible(), "Release routing or supplied-callback ownership changed");
    box.pointer(PointerAction::Up, 496, 381); // Yes right/bottom edges, without a preceding press.
    require(yes == 1 && box.visible(), "Inclusive/no-capture response failed");
    box.pointer(PointerAction::Up, 497, 381);
    require(yes == 1, "Pixel beyond inclusive edge activated Yes");
    box.pointer(PointerAction::Move, 400, 371); require(box.tooltip() == "Yes", "Tooltip was not selected");
    box.pointer(PointerAction::Move, 10, 10); require(box.tooltip() == "Yes", "Passive background cleared highlight");
    require(!box.pointer(PointerAction::Move, -1, -1) && box.tooltip().empty(), "Outside movement retained highlight");
    box.pointer(PointerAction::Up, 400, 260);
    require(!box.visible() && !box.animating(), "Title did not dismiss/cancel independently");
    box.update(10000); box.close();
    require(box.text().empty() && !box.pointer(PointerAction::Up, 500, 371), "Closed owner retained dispatch/reveal");
    box.show(title, body, 10); box.pointer(PointerAction::Up, 562, 381);
    require(!box.visible(), "Missing Close callback did not dismiss");
    box.showYesNo(title, body, 10); box.pointer(PointerAction::Up, 600, 371);
    require(!box.visible(), "Missing No callback did not dismiss");
    box.showYesNo(title, body, 10); box.pointer(PointerAction::Up, 400, 371);
    require(!box.visible(), "Missing Yes callback did not dismiss");
    box.show(title, body, 0, [&, count = 0]() mutable { yes = ++count; });
    box.pointer(PointerAction::Up, 500, 371); box.pointer(PointerAction::Up, 500, 371);
    require(yes == 2, "Callback retention copied away mutable state"); box.close();
    box.show(title, body, 0, [&] { box.close(); box.show(title, synthetic("next"), 100); });
    box.pointer(PointerAction::Up, 500, 371); box.update(151);
    require(box.visible() && box.text() == "n", "Response-time replacement was dismissed/cancelled"); box.close();
    auto owner = std::make_unique<MessageBox>(data, buttons, fonts, content, "en", 1024, 768);
    auto lifetime = std::make_shared<int>(42); std::weak_ptr<int> weak = lifetime; bool called = false;
    owner->show(title, body, 0, [&, retained = lifetime] { owner.reset(); require(*retained == 42, "Destroyed active callback"); called = true; });
    lifetime.reset(); owner->pointer(PointerAction::Up, 500, 371);
    require(!owner && called && weak.expired(), "Callback lifetime leaked or ended during owner teardown");
    box.show(title, body, 0, [] { throw std::runtime_error("Response failed"); });
    rejects([&] { box.pointer(PointerAction::Up, 500, 371); });
    require(box.visible() && box.animating(), "A response error silently dismissed/replaced the box"); box.close();
    rejects([&] { box.show(synthetic(std::string("bad\0", 4)), body, 0); });
    rejects([&] { box.show(title, synthetic(std::string("bad\0", 4)), 0); });
    require(!box.visible(), "Failed preparation published a partial box");
    const auto original = buttons.add("original", {10, 10, 20, 20});
    buttons.highlight(original);
    unsigned attempts = 0;
    const auto publish = [&] {
        require(!box.visible(), "Message box published before its action");
        ++attempts;
    };
    rejects([&] { box.showErrorWith(title, synthetic(std::string("bad\0", 4)), 0, publish); });
    require(attempts == 0, "Failed message preparation published its action");
    rejects([&] { box.showErrorWith(title, body, 0, [&] {
        publish();
        throw std::runtime_error("Publication rejected");
    }); });
    require(attempts == 1 && !box.visible() && !buttons.get("msgbox_background") &&
                buttons.contains(original) && buttons.highlighted() == original,
            "Failed action left modal registrations or changed existing controls");
    require(box.showErrorWith(title, body, 0, publish) && attempts == 2 && box.visible(),
            "Retry did not publish the prepared modal");
    require(!box.showErrorWith(title, body, 0, publish) && attempts == 2,
            "An existing modal accepted another action");
    box.close();
    box.show(title, synthetic(""), 100); box.update(101);
    require(box.visible() && !box.animating() && box.text().empty(), "Empty body did not complete silently");
}

void rendering(const IcuData &data, const FontSet &fonts, const ContentSet &content, SDL_Renderer &renderer) {
    Theme theme;
    theme.load("NAME: Message test\nAUTHOR: Hacker Elite\nCOMMENT: Original fixture\n"
               "PanelBackgroundA 1 1 1\nPanelBackgroundB 0 0 0\nPanelBorder 1 0 0\n"
               "ButtonNormalA 0 0 1\nButtonNormalB 0 0 1\n"
               "ButtonHighlightedA 0 1 0\nButtonHighlightedB 0 1 0\n"
               "ButtonClickedA 1 1 0\nButtonClickedB 1 1 0\nDefaultText 1 1 1\n");
    MessageBoxView view(renderer, fonts, theme);
    ButtonManager buttons;
    MessageBox box(data, buttons, fonts, content, "en", 1024, 768);
    const auto title = synthetic("Title"), body = synthetic("abcd");
    auto draw = [&] { background(renderer); view.draw(box); return frame(renderer); };
    auto empty = draw(); box.show(title, body, 0); auto blank = draw();
    pixel(*blank, 10, 10, {13, 17, 19}); pixel(*blank, 412, 256, {255, 0, 0});
    pixel(*blank, 611, 395, {255, 0, 0});
    pixel(*blank, 613, 396, {13, 17, 19});
    // Independent samples of the alternating quad, away from text/buttons/border.
    pixel(*blank, 432, 356, {156, 156, 156}, 1); pixel(*blank, 512, 326, {0, 0, 0}, 1);
    pixel(*blank, 472, 368, {0, 0, 255});
    box.close();
    require(box.showDiagnostic(title, body, "HE-12", 0) && box.errorReference() == "HE-12",
            "Error box did not retain its reference");
    auto diagnostic = draw();
    require(!same(*blank, *diagnostic), "Error reference did not render");
    box.close();
    require(box.errorReference().empty() && box.show(title, body, 0), "Closing an error retained the reference");
    box.pointer(PointerAction::Move, 500, 371); auto hover = draw(); pixel(*hover, 472, 368, {0, 255, 0});
    box.pointer(PointerAction::Down, 500, 371); auto press = draw(); pixel(*press, 472, 368, {255, 255, 0});
    box.pointer(PointerAction::Up, 10, 10); auto release = draw(); pixel(*release, 472, 368, {0, 255, 0});
    box.close(); box.show(title, body, 0);
    box.update(50); auto before = draw(); require(same(*blank, *before), "Body painted before native boundary");
    box.update(51); auto first = draw(); require(!same(*blank, *first), "First body glyph did not render");
    box.update(200); auto full = draw(); require(!same(*first, *full) && box.text() == "abcd", "Body did not finish rendering");
    box.close(); auto closed = draw(); require(same(*empty, *closed), "Close left painted controls behind");
    // The pinned fixture's alphabet width is 304: the 195px body has a 33-byte budget.
    // Narrow i glyphs make the discarded V visible if a conventional wrap is substituted.
    box.show(title, synthetic(std::string(32, 'i') + "VA"), 0); box.update(0, false); auto hard = draw(); box.close();
    box.show(title, synthetic(std::string(32, 'i') + "\nA"), 0); box.update(0, false); auto hardExpected = draw(); box.close();
    require(same(*hard, *hardExpected), "Native hard wrapping stopped discarding its budget byte");
    box.show(title, synthetic(std::string(31, 'i') + " VA"), 0); box.update(0, false); auto words = draw(); box.close();
    box.show(title, synthetic(std::string(31, 'i') + "\nVA"), 0); box.update(0, false); auto wordsExpected = draw(); box.close();
    require(same(*words, *wordsExpected), "Space wrapping discarded the next word's first byte");
    box.showYesNo(title, body, 0); auto yesNo = draw();
    pixel(*yesNo, 362, 256, {255, 0, 0}); pixel(*yesNo, 398, 368, {0, 0, 255}); pixel(*yesNo, 530, 368, {0, 0, 255});
    const SDL_Rect clip{0, 0, 300, 200}; background(renderer); check(SDL_SetRenderClipRect(&renderer, &clip)); view.draw(box);
    SDL_Rect restored{}; check(SDL_GetRenderClipRect(&renderer, &restored));
    require(SDL_RenderClipEnabled(&renderer) && SDL_RectsEqual(&clip, &restored), "View changed caller clip");
    auto clipped = frame(renderer); require(same(*empty, *clipped), "View painted outside caller clip");
    background(renderer); const SDL_Rect strip{362, 256, 10, 140}; check(SDL_SetRenderClipRect(&renderer, &strip)); view.draw(box);
    auto partialClip = frame(renderer);
    pixel(*partialClip, 362, 300, {255, 0, 0}); pixel(*partialClip, 373, 300, {13, 17, 19});
    check(SDL_SetRenderClipRect(&renderer, nullptr));
    buttons.remove("msgbox_box"); auto noPanel = draw();
    pixel(*noPanel, 432, 356, {13, 17, 19});
    ButtonManager translatedButtons;
    MessageBox translated(data, translatedButtons, fonts, content, "fr", 1024, 768);
    auto custom = synthetic("A\u0301V", false); custom.message.locale = "fr";
    translated.showYesNo(synthetic("A", false), custom, 0);
    background(renderer); view.draw(translated); auto blankUnicode = frame(renderer);
    translated.update(51); require(translated.text() == "A\u0301", "Localized reveal split a grapheme");
    background(renderer); view.draw(translated); auto unicodeFirst = frame(renderer);
    require(!same(*blankUnicode, *unicodeFirst), "Localized body did not use shaped drawing");
    translated.update(100); require(translated.text() == "A\u0301V" && !translated.animating(), "Localized duration counted bytes");
    translated.pointer(PointerAction::Move, 400, 371); require(translated.tooltip() == "Oui", "Translated response was bypassed");
    translated.pointer(PointerAction::Up, 400, 371); require(!translated.visible(), "Translation changed action identity");
    rejects([&] { translated.show(synthetic("A", false), synthetic(std::string(5000, 'A'), false), 0); });
    require(!translated.visible(), "Localized overflow installed a partial box");
    require(translatedButtons.drawing().empty(), "Failed preparation left blocking registrations behind");
    translated.show(synthetic("A", false), custom, 0); translated.update(0, false);
    require(!translated.animating() && translated.text() == custom.message.text, "Disabled animation did not snap");
    background(renderer); view.draw(translated); frame(renderer);
}
void replacement(const IcuData &data, const FontSet &fonts, const ContentSet &custom) {
    ButtonManager buttons;
    auto unrelated = buttons.add("underlying", {10, 10, 10, 10});
    MessageBox box(data, buttons, fonts, custom, "en", 1024, 768);
    const auto title = synthetic("Title"), body = synthetic("A\u0301V", false);
    int picked = 0;
    require(box.showChoices(title, body, 0, {
        {synthetic("One"), [&] { picked = 1; }},
        {synthetic("Two"), [&] { picked = 2; box.close(); }},
    }), "Custom layout did not open");
    box.update(124);
    require(box.animating() && box.text().empty(), "Replacement revealed its first grapheme too early");
    box.update(126);
    require(box.animating() && box.text() == "A\u0301", "Replacement pace split or skipped the first grapheme");
    box.update(249);
    require(box.animating() && box.text() == "A\u0301", "Replacement finished before its last interval");
    box.update(250);
    require(!box.animating() && box.text() == body.message.text, "Replacement pace missed its final frame");
    const SDL_Rect expectedPanel{40, 50, 360, 160};
    require(SDL_RectsEqual(&buttons.get("msgbox_box")->bounds, &expectedPanel),
            "Selected layout did not place the panel");
    box.pointer(PointerAction::Up, 512, 371);
    require(picked == 0 && box.visible(), "Default placement still accepted hits");
    box.pointer(PointerAction::Up, 180, 170);
    require(picked == 2 && !box.visible() && buttons.drawing().size() == 1 && buttons.contains(unrelated),
            "Replacement bounds lost response routing or cleanup");
}

void rejectedLayout(const IcuData &data, const FontSet &fonts, const ContentSet &invalid) {
    ButtonManager buttons;
    auto unrelated = buttons.add("underlying", {10, 10, 10, 10});
    rejects([&] { MessageBox rejected(data, buttons, fonts, invalid, "en", 1024, 768); });
    require(buttons.drawing().size() == 1 && buttons.contains(unrelated),
            "Rejected layout disturbed the screen's controls");
}

}

int main(int argc, char *argv[]) {
    try {
        if (argc != 7 && argc != 8) return 2;
        const auto path = [](const char *arg) { const std::string_view text(arg); return std::filesystem::path(std::u8string(text.begin(), text.end())); };
        const IcuData data(path(argv[1]));
        const auto content = ContentSet::load({path(argv[2]), path(argv[3])}, &data);
        const auto fixtures = path(argv[4]);
        const FontSet fonts(Detail::readFile(fixtures / "pseudo-primary.ttf", Detail::maxResourceBytes),
                            {Detail::readFile(fixtures / "pseudo-fallback.ttf", Detail::maxResourceBytes)});
        if (argc == 7 && std::string_view(argv[5]) == "--diagnostics") {
            Debug::configure({static_cast<unsigned>(std::stoul(argv[6])), Debug::allComponents});
            diagnostics(data, fonts, content);
            return 0;
        }
        if (argc != 8) return 2;
        responses(data, fonts, content);
        const auto custom = ContentSet::load({path(argv[2]), path(argv[3]), path(argv[5])}, &data);
        replacement(data, fonts, custom);
        for (int i = 6; i < argc; ++i) {
            const auto invalid = ContentSet::load({path(argv[2]), path(argv[3]), path(argv[i])}, &data);
            rejectedLayout(data, fonts, invalid);
        }
        const SdlLifetime sdl; check(SDL_Init(SDL_INIT_VIDEO));
        std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("Hacker Elite message-box contract", 1024, 768, 0), SDL_DestroyWindow); check(bool(window));
        std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(), nullptr), SDL_DestroyRenderer); check(bool(renderer));
        rendering(data, fonts, content, *renderer);
        SDL_Event quit{}; quit.type = SDL_EVENT_WINDOW_CLOSE_REQUESTED; quit.window.windowID = SDL_GetWindowID(window.get()); check(SDL_PushEvent(&quit));
        bool closed = false; SDL_Event event{};
        while (SDL_PollEvent(&event)) if (event.type == SDL_EVENT_WINDOW_CLOSE_REQUESTED && event.window.windowID == SDL_GetWindowID(window.get())) closed = true;
        require(closed, "Window close event was not delivered");
        std::cout << "Video: " << SDL_GetCurrentVideoDriver() << "; renderer: " << SDL_GetRendererName(renderer.get()) << '\n';
        std::cout << "Message-box blocking, response lifetime, native frames and localized captions passed\n"; return 0;
    } catch (const std::exception &error) { std::cerr << "Message box: " << error.what() << '\n'; return 1; }
}
