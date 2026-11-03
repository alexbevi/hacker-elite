// SPDX-License-Identifier: GPL-3.0-or-later

#include "content/catalog_set.h"
#include "i18n/text_buffer.h"
#include "resources/detail.h"
#include "ui/text_paragraph.h"
#include "ui/text_renderer.h"

#include <SDL3/SDL_main.h>

#include <array>
#include <iostream>

namespace {

using namespace HackerElite;
constexpr Rgb background{12, 26, 72}, ink{230, 30, 40};
struct SdlLifetime { ~SdlLifetime() { SDL_Quit(); } };
void check(bool value) { if (!value) throw std::runtime_error(SDL_GetError()); }
void require(bool value, const char *reason) { if (!value) throw std::runtime_error(reason); }
std::filesystem::path path(std::string_view value) { return std::filesystem::path(std::u8string(value.begin(), value.end())); }

void frame(SDL_Renderer &renderer, unsigned revealed) {
    check(SDL_FlushRenderer(&renderer));
    std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> pixels(SDL_RenderReadPixels(&renderer, nullptr), SDL_DestroySurface);
    check(pixels && pixels->w == 64 && pixels->h == 64);
    const auto inside = [](int x, int y, int left, int top, int width, int height) {
        return x >= left && x < left + width && y >= top && y < top + height;
    };
    for (int y = 0; y < 64; ++y)
        for (int x = 0; x < 64; ++x) {
            // Original rectangle outlines at 12pt/96DPI, independent of layout output.
            const bool painted = (revealed >= 1 && inside(x, y, 6, 16, 10, 12))
                || (revealed >= 2 && (inside(x, y, 18, 16, 5, 12) || inside(x, y, 22, 14, 4, 2)))
                || (revealed >= 3 && inside(x, y, 30, 16, 11, 12));
            const auto wanted = painted ? ink : background;
            std::uint8_t r, g, b, a;
            check(SDL_ReadSurfacePixel(pixels.get(), x, y, &r, &g, &b, &a));
            if (r != wanted.r || g != wanted.g || b != wanted.b)
                throw std::runtime_error("Pseudo-locale reveal pixel mismatch at " + std::to_string(x) + "," + std::to_string(y));
        }
}

void run(const IcuData &data, const std::filesystem::path &fixtures, const std::filesystem::path &pack, bool native) {
    const auto catalogs = CatalogSet::load({pack}, &data);
    FontCascade fonts({Detail::readFile(fixtures / "pseudo-primary.ttf", Detail::maxResourceBytes),
                       Detail::readFile(fixtures / "pseudo-fallback.ttf", Detail::maxResourceBytes)}, 12);
    std::size_t englishLines = 0, pseudoLines = 0;
    for (const auto count : {0, 1, 2}) {
        const MessageArguments arguments{{"user", std::string("AV")}, {"count", std::int64_t{count}}};
        const auto english = catalogs.format("en", "org.example.pseudo:sample.queue", arguments);
        const auto pseudo = catalogs.format("en-xa", "org.example.pseudo:sample.queue", arguments);
        require(english.message.text == "Welcome, AV. " + std::to_string(count) + (count == 1 ? " task" : " tasks"),
                "English reference formatter changed");
        require(pseudo.message.text == "⟦Wéélcóóméé, AV. " + std::to_string(count)
                + (count == 1 ? " ta\u0301a\u0301sk" : " ta\u0301a\u0301sks") + " · ééé⟧", "Pseudo plural/arguments changed");
        require(pseudo.owner == "org.example.pseudo" && pseudo.provider == pseudo.owner
                && pseudo.message.locale == "en-xa" && !pseudo.message.usedFallback, "Pseudo selection lost locale/provider");
        const TextBuffer original(data, english.message.text), expanded(data, pseudo.message.text);
        require(expanded.graphemes() >= original.graphemes() * 3 / 2, "Pseudo text did not exercise expansion");
        const auto wrap = [&](const CatalogSelection &selected) {
            return TextParagraph(data, selected.message.text, ParagraphDirection::AutoLeftToRight)
                .wrap(fonts, selected.message.locale, 80 * 64);
        };
        englishLines = wrap(english).size();
        pseudoLines = wrap(pseudo).size();
        require(pseudoLines > englishLines, "Expanded pseudo text did not exercise additional wrapped lines");
        const auto fallback = catalogs.format("en-xa", "org.example.pseudo:sample.default", arguments);
        require(fallback.message.locale == "en" && fallback.message.usedFallback
                && fallback.message.text == "Default: AV, " + std::to_string(count) + (count == 1 ? " task" : " tasks"),
                "Missing pseudo entry did not preserve owner-default locale/rules");
    }
    const auto literal = catalogs.format("en-xa", "org.example.pseudo:sample.queue",
        {{"user", std::string("AV{count}")}, {"count", std::int64_t{2}}});
    require(literal.message.text.find("AV{count}") != std::string::npos, "Pseudo text reinterpreted a literal argument");

    const MessageArguments marked{{"letter", std::string("A\u0301")}};
    const auto selected = catalogs.format("en-xa", "org.example.pseudo:sample.reveal", marked);
    const TextBuffer buffer(data, selected.message.text);
    const std::array<std::string, 4> prefixes{"", "⟦", "⟦A\u0301", "⟦A\u0301⟧"};
    require(buffer.graphemes() == 3, "Combining caption lost grapheme boundaries");
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(
        native ? SDL_CreateWindow("Hacker Elite pseudo-locale check", 64, 64, 0) : nullptr, SDL_DestroyWindow);
    if (native) check(window != nullptr);
    std::unique_ptr<SDL_Surface, decltype(&SDL_DestroySurface)> surface(SDL_CreateSurface(64, 64, SDL_PIXELFORMAT_RGBA32), SDL_DestroySurface);
    check(surface != nullptr);
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(
        native ? SDL_CreateRenderer(window.get(), nullptr) : SDL_CreateSoftwareRenderer(surface.get()), SDL_DestroyRenderer);
    check(renderer != nullptr);
    TextRenderer text(*renderer, fonts);
    for (unsigned reveal = 0; reveal < prefixes.size(); ++reveal) {
        const auto prefix = buffer.reveal(reveal);
        require(prefix == prefixes[reveal], "Reveal split or changed a catalog combining sequence");
        check(SDL_SetRenderDrawColor(renderer.get(), background.r, background.g, background.b, 255));
        check(SDL_RenderClear(renderer.get()));
        const auto lines = TextParagraph(data, prefix, ParagraphDirection::AutoLeftToRight).wrap(fonts, selected.message.locale, 48 * 64);
        require(lines.size() == 1, "Short revealed caption unexpectedly wrapped");
        text.drawShaped(lines[0].runs, 6, 28, ink);
        frame(*renderer, reveal);
    }
    try {
        const Font primary(Detail::readFile(fixtures / "pseudo-primary.ttf", Detail::maxResourceBytes), 12);
        TextParagraph(data, selected.message.text, ParagraphDirection::AutoLeftToRight).wrap(primary, selected.message.locale, 48 * 64);
        throw std::runtime_error("Incomplete pseudo font silently accepted");
    } catch (const FontCoverageError &) {
    }
    const auto retained = catalogs.format("en-xa", "org.example.pseudo:sample.reveal", marked);
    require(retained.message.text == selected.message.text && !retained.message.usedFallback,
            "Font failure changed the selected catalog");
    if (native) check(SDL_RenderPresent(renderer.get()));
    std::cout << "Pseudo-locale pipeline passed; lines English/pseudo: " << englishLines << '/' << pseudoLines
              << "; renderer: " << SDL_GetRendererName(renderer.get()) << '\n';
}

} // namespace

int main(int argc, char *argv[]) {
    try {
        const bool native = argc == 5 && std::string_view(argv[4]) == "--native";
        if (argc != 4 && !native) return 2;
        const IcuData data(path(argv[1]));
        const SdlLifetime sdl;
        check(SDL_Init(native ? SDL_INIT_VIDEO : 0));
        run(data, path(argv[2]), path(argv[3]), native);
        return 0;
    } catch (const std::exception &error) {
        std::cerr << "Pseudo locale: " << error.what() << '\n';
        return 1;
    }
}
