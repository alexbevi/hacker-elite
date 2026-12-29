// SPDX-License-Identifier: GPL-3.0-or-later

#include "app/view_tooltip.h"
#include "ui/login_controls.h"
#include "ui/tooltip.h"
#include "resources/detail.h"

#include <SDL3/SDL_main.h>
#include <algorithm>
#include <cmath>
#include <cstring>
#include <iostream>

namespace {
using namespace HackerElite;
void require(bool value, const char *why) { if (!value) throw std::runtime_error(why); }
void check(bool value) { if (!value) throw std::runtime_error(SDL_GetError()); }
template<class F> void rejects(F action) {
    try { action(); } catch (const std::exception &) { return; }
    throw std::runtime_error("Invalid tooltip was accepted");
}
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
        if (std::memcmp(static_cast<const char *>(a.pixels) + y * a.pitch,
                        static_cast<const char *>(b.pixels) + y * b.pitch, static_cast<std::size_t>(a.w) * 4)) return false;
    return true;
}
Rgb pixel(SDL_Surface &surface, int x, int y) {
    const auto p = static_cast<const std::uint8_t *>(surface.pixels) + y * surface.pitch + x * 4;
    return {p[0], p[1], p[2]};
}
bool equal(Rgb a, Rgb b) { return a.r == b.r && a.g == b.g && a.b == b.b; }
void clear(SDL_Renderer &renderer) {
    check(SDL_SetRenderClipRect(&renderer, nullptr));
    check(SDL_SetRenderDrawColor(&renderer, 10, 20, 30, 255)); check(SDL_RenderClear(&renderer));
}

void native(ButtonManager &buttons, const FontSet &fonts, SDL_Renderer &renderer, const Theme &theme) {
    auto source = buttons.add("source", {0, 753, 20, 15}); source->tooltip = "abcd";
    auto passive = buttons.add("passive", {30, 30, 20, 20}); passive->on(PointerAction::Move, {});
    require(!buttons.get("tooltip"), "Tooltip registered before the first request");
    buttons.requestTooltip("abcd", 0); auto bar = buttons.get("tooltip");
    require(bar && buttons.tooltip() == "abcd" && buttons.drawing().front().button == bar && bar->bounds.x == 0 && bar->bounds.y == 753
        && bar->bounds.w == 500 && bar->bounds.h == 15, "Native lazy placement/stacking differs");
    buttons.updateTooltip(50); require(bar->caption.empty(), "Tooltip revealed before the native boundary");
    buttons.updateTooltip(51); require(bar->caption == "a", "Tooltip missed the first native character");
    buttons.requestTooltip("abcd", 100); buttons.updateTooltip(101);
    require(bar->caption == "ab", "Repeated request restarted the reveal");
    buttons.requestTooltip("", 101); buttons.updateTooltip(102);
    require(bar->caption == "ab" && !buttons.tooltipAnimating(), "Empty target erased/restarted visible text");
    buttons.requestTooltip("abcd", 200); buttons.updateTooltip(251); buttons.remove(source); buttons.updateTooltip(400);
    require(bar->caption == "abcd" && !buttons.tooltipAnimating(), "Source removal cancelled its copied tooltip");
    TooltipView view(renderer, fonts, theme); TextRenderer text(renderer, fonts.cascade(FontRole::Small));
    clear(renderer); view.draw(buttons); auto actual = frame(renderer);
    clear(renderer);
    const auto bg = theme.color("Background").rgb();
    check(SDL_SetRenderDrawColor(&renderer, bg.r, bg.g, bg.b, 255));
    const SDL_FRect bounds{0, 753, 500, 15}; check(SDL_RenderFillRect(&renderer, &bounds));
    const SDL_Rect clip{0, 753, 500, 15}; check(SDL_SetRenderClipRect(&renderer, &clip));
    text.drawLegacy("abcd", 10, 763, theme.color("DefaultText").rgb());
    auto expected = frame(renderer); require(same(*actual, *expected), "Native bar fill/text/clipping pixels differ");
    buttons.requestTooltip(std::string(1000, 'i'), 500); buttons.updateTooltip(100000);
    clear(renderer); view.draw(buttons); auto wrapped = frame(renderer);
    buttons.requestTooltip(std::string(84, 'i'), 100001); buttons.updateTooltip(200000);
    clear(renderer); view.draw(buttons); auto prefix = frame(renderer);
    require(same(*wrapped, *prefix), "Native average-width wrapping/clipped overflow differs");
    clear(renderer); const SDL_Rect partial{10, 756, 7, 6}; check(SDL_SetRenderClipRect(&renderer, &partial));
    view.draw(buttons); SDL_Rect restored{}; check(SDL_GetRenderClipRect(&renderer, &restored));
    require(SDL_RenderClipEnabled(&renderer) && SDL_RectsEqual(&partial, &restored), "Tooltip did not restore a partial clip");
    auto clipped = frame(renderer); require(equal(pixel(*clipped, 9, 756), {10, 20, 30}), "Tooltip painted outside the caller clip");
    source = buttons.add("source", {0, 753, 20, 15}); source->tooltip = "Hover text";
    buttons.pointer(PointerAction::Move, 10, 760);
    require(bar->tooltip == "Hover text" && buttons.highlighted() == source, "Back tooltip stole a control hit");
    buttons.pointer(PointerAction::Move, 300, 760);
    buttons.pointer(PointerAction::Move, 35, 35);
    require(buttons.highlighted() == source && bar->tooltip == "Hover text", "Passive bar/control cleared hover/tooltip");
    buttons.makeEditable("passive"); buttons.highlightNextEditable();
    require(buttons.highlighted() == passive && bar->tooltip == "Hover text", "Tab requested another tooltip");
    buttons.updateTooltip(static_cast<std::uint32_t>(SDL_GetTicks()) + 10000);
    buttons.pointer(PointerAction::Move, 10, 760); require(!buttons.tooltipAnimating(), "Equal repeated hover restarted completion");
    buttons.pointer(PointerAction::Move, 600, 700);
    require(bar->caption == " " && !buttons.tooltipAnimating() && !buttons.highlighted(), "Outside move did not clear immediately");
    buttons.requestTooltip("old", 0); buttons.requestTooltip("new", 10); buttons.requestTooltip("old", 20);
    buttons.updateTooltip(20); require(bar->caption.empty() && buttons.tooltipAnimating(), "Same-batch replacement lost its restart");
    buttons.updateTooltip(19, false); require(bar->caption == "old" && !buttons.tooltipAnimating(), "Disabled animation failed to snap");
    buttons.requestTooltip("cancel", 100); buttons.remove(bar); require(!buttons.tooltipAnimating(), "Target removal retained animation");
    buttons.requestTooltip("replacement", 200); auto replacement = buttons.get("tooltip"); buttons.remove(bar);
    require(replacement != bar && buttons.get("tooltip") == replacement, "Stale teardown removed the new bar");
    buttons.clear(); require(!buttons.get("tooltip") && !buttons.tooltipAnimating(), "Clear retained the target/reveal");
    buttons.requestTooltip("", 300); require(buttons.get("tooltip") && !buttons.tooltipAnimating(), "Clear lost configuration/initial empty caching");
}

void localized(const IcuData &data, const ContentSet &content, const LoginAssets &assets, SDL_Renderer &renderer) {
    const auto &catalogs = content.catalogs();
    const CatalogLogin scene(data, content, "fr", assets.fonts);
    LoginControls controls(data, assets.fonts, catalogs, "fr", scene); auto &buttons = controls.buttons;
    TooltipView tooltip(renderer, assets.fonts, assets.theme); CatalogLoginPreview view(renderer, assets, scene);
    const auto selected = catalogs.lookup("fr", "hacker-elite:login.new-user.tooltip").message.text;
    SDL_Event motion{}; motion.type = SDL_EVENT_MOUSE_MOTION; motion.motion.which = 0x4854;
    motion.motion.windowID = SDL_GetWindowID(SDL_GetRenderWindow(&renderer));
    check(SDL_RenderCoordinatesToWindow(&renderer, 975, 450, &motion.motion.x, &motion.motion.y));
    check(SDL_PushEvent(&motion)); bool delivered = false;
    while (SDL_PollEvent(&motion)) if (motion.type == SDL_EVENT_MOUSE_MOTION && motion.motion.which == 0x4854) {
        buttons.event(renderer, motion); delivered = true;
    }
    require(delivered, "Queued tooltip hover was not delivered");
    buttons.updateTooltip(static_cast<std::uint32_t>(SDL_GetTicks()) + 10000);
    auto bar = buttons.get("tooltip"); require(bar && bar->caption == selected, "Hover bypassed selected catalog text");
    buttons.requestTooltip(std::string(100, 'A'), 0); buttons.updateTooltip(0);
    const auto fullBounds = bar->bounds; require(fullBounds.h > 15 && fullBounds.y + fullBounds.h == 768, "Localized bar did not grow upward for full text");
    buttons.updateTooltip(51); require(SDL_RectsEqual(&fullBounds, &bar->bounds), "Prefix changed the full-target bar geometry");
    buttons.requestTooltip("A\u0301V", 0); buttons.updateTooltip(51);
    require(bar->caption == "A\u0301", "Tooltip reveal split a grapheme");
    const auto cached = bar->tooltip;
    rejects([&] { buttons.requestTooltip("\xf0\x9f\x91\xa9", 60); });
    rejects([&] { buttons.requestTooltip(std::string("\xff", 1), 60); });
    rejects([&] { buttons.requestTooltip(std::string(65537, 'A'), 60); });
    std::string tooTall; for (int i = 0; i < 100; ++i) tooTall += "A\n";
    rejects([&] { buttons.requestTooltip(tooTall, 60); });
    require(bar->tooltip == cached && bar->caption == "A\u0301" && buttons.tooltipAnimating(), "Rejected target replaced prior state");
    buttons.updateTooltip(100); require(bar->caption == "A\u0301V", "Rejected target cancelled prior work");
    view.draw(&buttons); auto withoutBar = frame(renderer);
    const auto &metrics = assets.fonts.get(FontRole::Small).metrics();
    const int line = std::max(static_cast<int>(std::ceil(metrics.height)),
        static_cast<int>(std::ceil(metrics.ascent) + std::ceil(-metrics.descent)));
    std::string tall; for (int i = 0; i < 738 / line - 1; ++i) tall += "A\n"; tall += "A";
    buttons.requestTooltip(tall, 1000); buttons.updateTooltip(100000);
    require(bar->bounds.y < 100, "Layer fixture did not overlap the logo");
    view.draw(&buttons, &tooltip); auto layered = frame(renderer);
    require(equal(pixel(*withoutBar, 400, 100), pixel(*layered, 400, 100)), "Back tooltip covered the foreground logo");
    buttons.requestTooltip(" ", 200000); require(bar->bounds.h == 15 && bar->caption == " " && buttons.tooltip().empty(), "Clear did not restore the small blank bar/request state");
    const auto close = catalogs.lookup("fr", "hacker-elite:ui.messagebox.close");
    const auto closeTip = catalogs.lookup("fr", "hacker-elite:ui.messagebox.close-tooltip").message.text;
    controls.messages.show(close, close, 0); buttons.pointer(PointerAction::Move, 512, 370);
    require(controls.messages.visible() && bar->tooltip == closeTip, "Message-box hover bypassed the shared tooltip");
    controls.messages.close(); buttons.updateTooltip(static_cast<std::uint32_t>(SDL_GetTicks()) + 10000);
    require(bar->caption == closeTip, "Message-box teardown cancelled its copied tooltip");
}

void replacement(const IcuData &data, const ContentSet &content, const LoginAssets &assets) {
    const CatalogLogin scene(data, content, "fr", assets.fonts);
    LoginControls controls(data, assets.fonts, content.catalogs(), "fr", scene);
    auto &buttons = controls.buttons;
    buttons.requestTooltip("A\u0301V", 0);
    const auto bar = buttons.get("tooltip");
    require(bar && bar->bounds.x == 40 && bar->bounds.w == 300, "Login ignored the selected tooltip bounds");
    buttons.updateTooltip(26);
    require(bar->caption == "A\u0301" && buttons.tooltipAnimating(), "Selected cadence split a grapheme or missed a step");
    buttons.updateTooltip(50);
    require(bar->caption == "A\u0301V" && !buttons.tooltipAnimating(), "Selected cadence did not complete the caption");
    rejects([&] { selectTooltipLayout(content, "invalid", 1024, 768); });
}

void run(const std::filesystem::path &root, const IcuData &data, const ContentSet &content,
         const ContentSet &custom, const std::filesystem::path &fallback) {
    Resources resources; resources.load(root, ResourceVariant::MacOS);
    LoginAssets assets(resources, {Detail::readFile(fallback, Detail::maxResourceBytes)});
    const SdlLifetime sdl; check(SDL_Init(SDL_INIT_VIDEO));
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("Hacker Elite tooltip contract", 1024, 768, 0), SDL_DestroyWindow); check(bool(window));
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(), nullptr), SDL_DestroyRenderer); check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(), 1024, 768, SDL_LOGICAL_PRESENTATION_LETTERBOX));
    ButtonManager buttons; buttons.enableTooltips(data, assets.fonts, "en", selectTooltipLayout(content, "login", 1024, 768), true);
    native(buttons, assets.fonts, *renderer, assets.theme);
    localized(data, content, assets, *renderer);
    replacement(data, custom, assets);
    std::cout << "Video: " << SDL_GetCurrentVideoDriver() << "; renderer: " << SDL_GetRendererName(renderer.get()) << '\n';
    std::cout << "Tooltip timing/cache, lifetime, native pixels, localization and stacking passed\n";
}
}
int main(int argc, char *argv[]) {
    try {
        if (argc != 5) return 2;
        const auto path = [](const char *v) { const std::string_view s(v); return std::filesystem::path(std::u8string(s.begin(), s.end())); };
        const IcuData data(path(argv[2])); const auto content = ContentSet::load({path(argv[3])}, &data);
        const auto custom = ContentSet::load({path(argv[3]), path(argv[1]) / "tooltip-layout"}, &data);
        run(path(argv[1]), data, content, custom, path(argv[4])); return 0;
    } catch (const std::exception &error) { std::cerr << "Tooltip: " << error.what() << '\n'; return 1; }
}
