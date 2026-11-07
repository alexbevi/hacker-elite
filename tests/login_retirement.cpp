// SPDX-License-Identifier: GPL-3.0-or-later

#include "content/content_set.h"
#include "ui/login_controls.h"
#include "ui/login_retirement.h"
#include "resources/detail.h"

#include <SDL3/SDL_main.h>
#include <fstream>
#include <iostream>
#include <iterator>

namespace {
using namespace HackerElite;
void require(bool value, const char *why) { if (!value) throw std::runtime_error(why); }
void check(bool value) { if (!value) throw std::runtime_error(SDL_GetError()); }
void write(const std::filesystem::path &file, std::string_view bytes) {
    std::ofstream out(file, std::ios::binary); out.write(bytes.data(), static_cast<std::streamsize>(bytes.size())); out.close();
    require(!out.fail(), "Could not write retirement fixture");
}
std::string read(const std::filesystem::path &file) {
    std::ifstream in(file, std::ios::binary); require(bool(in), "Could not read retirement fixture");
    return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
}
void release(LoginInput &input, SDL_Renderer &renderer, const std::shared_ptr<Button> &button) {
    require(bool(button), "Missing retirement control"); const auto bounds = button->bounds;
    SDL_Event event{}; event.type = SDL_EVENT_MOUSE_BUTTON_UP; event.button.button = SDL_BUTTON_LEFT;
    event.button.windowID = SDL_GetWindowID(SDL_GetRenderWindow(&renderer));
    check(SDL_RenderCoordinatesToWindow(&renderer, bounds.x + bounds.w / 2.0f, bounds.y + bounds.h / 2.0f, &event.button.x, &event.button.y));
    check(SDL_PushEvent(&event)); bool delivered = false;
    while (SDL_PollEvent(&event)) if (event.type == SDL_EVENT_MOUSE_BUTTON_UP) { input.event(event); delivered = true; }
    require(delivered, "Queued retirement release was not delivered");
}
template<class F> void rejects(F action, std::string_view needle) {
    try { action(); } catch (const std::exception &error) { if (std::string_view(error.what()).find(needle) != std::string_view::npos) return; throw; }
    throw std::runtime_error("Expected retirement construction rejection");
}
struct SdlLifetime { ~SdlLifetime() { SDL_Quit(); } };
void run(const std::filesystem::path &root, const IcuData &data, const std::filesystem::path &base, const std::filesystem::path &fallback) {
    Resources resources; resources.load(root, ResourceVariant::MacOS);
    LoginAssets assets(resources, {Detail::readFile(fallback, Detail::maxResourceBytes)});
    const auto content = ContentSet::load({base}, &data);
    const CatalogLogin scene(data, content.catalogs(), "en", assets.fonts);
    LoginControls controls(data, assets.fonts, content.catalogs(), "en", scene); auto &buttons = controls.buttons;
    const SdlLifetime sdl; check(SDL_Init(SDL_INIT_VIDEO));
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("Hacker Elite retirement", 1024, 768, 0), SDL_DestroyWindow); check(bool(window));
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(), nullptr), SDL_DestroyRenderer); check(bool(renderer));
    LoginInput input(*window, *renderer, data, assets.fonts, buttons, controls.messages, content.catalogs(), assets.theme, "en", true);
    const auto active = root / "active", retired = root / "retired";
    const ProfileDirectory profiles(active); const ProfileRetirement storage(active, retired);
    LoginRoster roster(data, assets.fonts, content.catalogs(), "en", buttons, controls.messages, input, profiles.list(), true);
    CatalogLoginPreview view(*renderer, assets, scene); LoginRosterView rows(*renderer, assets.fonts, assets.theme); MessageBoxView boxes(*renderer, assets.fonts, assets.theme);
    const auto make = [&](const CatalogSet &selected) {
        return std::make_unique<LoginRetirement>(data, selected, "en", buttons, controls.messages, roster, &profiles, &storage);
    };
    std::unique_ptr<LoginRetirement> flow;
    const auto seed = [&] {
        flow.reset(); controls.messages.close();
        std::filesystem::remove_all(active); std::filesystem::remove_all(retired);
        std::filesystem::create_directory(active); std::filesystem::create_directory(retired);
        write(active / "Agent.usr", std::string("\x1f\x8b\0", 3) + std::string(70000, 'x'));
        write(active / "Agent.tmp", "opaque companion"); write(active / "Second.usr", "second");
        require(roster.refresh(profiles.list()), "Could not refresh fixture roster");
        require(input.replace("userid_name", "Agent") && input.replace("userid_code", "private"), "Could not seed fields");
        flow = make(content.catalogs());
    };
    const auto click = [&](const char *id) { release(input, *renderer, buttons.get(id)); };
    const auto reveal = [&] {
        controls.messages.update(static_cast<std::uint32_t>(SDL_GetTicks()) + 100000);
        view.draw(&buttons); rows.draw(roster); input.draw(100); boxes.draw(controls.messages); check(SDL_RenderPresent(renderer.get()));
    };
    seed();
    require(!flow->takeError(), "C++ retirement preparation failed");
    input.replace("userid_name", ""); click("retireagent"); reveal();
    require(controls.messages.text() == "Impossible to remove '' from the roster." && !buttons.get("msgbox_yes"), "Empty Name retirement policy/text changed"); click("msgbox_close");
    input.replace("userid_name", "agent"); click("retireagent_text"); reveal();
    require(controls.messages.text() == "Impossible to remove 'agent' from the roster.", "Retirement membership became case insensitive"); click("msgbox_close");
    input.replace("userid_name", std::string(300, 'A')); click("retireagent"); reveal();
    require(controls.messages.text() == "Impossible to remove '" + std::string(255, 'A') + "' from the roster.", "Default prompt lost its 255-byte bound"); click("msgbox_close");
    input.replace("userid_name", std::string(253, 'A') + "A\u0301"); click("retireagent"); reveal();
    require(controls.messages.text() == "Impossible to remove '" + std::string(253, 'A') + "' from the roster.", "Prompt prefix split a grapheme"); click("msgbox_close");
    write(active / "Fresh.usr", "fresh"); input.replace("userid_name", "Fresh"); click("retireagent");
    require(bool(buttons.get("msgbox_yes")), "Membership used the stale rendered roster"); click("msgbox_no");
    input.replace("userid_name", "Agent"); click("retireagent_text"); reveal();
    require(controls.messages.text() == "Are you sure you want to remove 'Agent' from the roster?" && !flow->takeResult(), "Confirmation changed wording or performed early storage work");
    click("msgbox_title"); require(std::filesystem::exists(active / "Agent.usr") && !flow->takeResult(), "Title dismissal retired a profile");
    click("retireagent"); click("msgbox_no"); require(std::filesystem::exists(active / "Agent.usr") && !flow->takeResult(), "No response retired a profile");
    const auto name = buttons.get("userid_name"); buttons.pointer(PointerAction::Move, name->bounds.x + 1, name->bounds.y + 1);
    click("retireagent");
    SDL_Event key{}; key.type = SDL_EVENT_KEY_DOWN; key.key.key = SDLK_ESCAPE; key.key.windowID = SDL_GetWindowID(window.get()); input.event(key);
    SDL_Event text{}; text.type = SDL_EVENT_TEXT_INPUT; text.text.windowID = SDL_GetWindowID(window.get()); text.text.text = "Second"; input.event(text);
    require(name->caption == "Second" && controls.messages.visible(), "Confirmation blocked native keyboard editing");
    click("msgbox_yes"); const auto result = flow->takeResult();
    require(result && result->succeeded() && !controls.messages.visible() && std::filesystem::exists(active / "Agent.usr")
        && !std::filesystem::exists(active / "Second.usr") && read(retired / "Second.usr") == "second", "Yes froze prompted Name or failed to close/copy/refresh");
    require(name->caption == "Second" && buttons.get("userid_code")->caption == "private", "Retirement cleared Name/Code");
    seed(); click("retireagent"); const auto oldRow = buttons.get("username 0");
    input.replace("userid_name", ""); click("msgbox_yes");
    require(!flow->takeResult() && buttons.get("username 0") == oldRow && !controls.messages.visible(), "Empty live Name attempted storage or refreshed rows");
    input.replace("userid_name", "Agent"); click("retireagent"); input.replace("userid_name", "Missing"); click("msgbox_yes");
    const auto missing = flow->takeResult();
    require(missing && !missing->succeeded() && missing->stage == RetirementStage::CopyProfile && !controls.messages.visible()
        && buttons.get("username 0") != oldRow && !flow->takeError(), "Yes repeated membership, skipped failed-attempt refresh or created an extra error dialog");
    seed(); const auto opaque = read(active / "Agent.usr"); write(active / "Agent.state0", "slot zero"); write(active / "Agent.state1", "slot one");
    click("retireagent"); auto guard = input.animateFields("Second", "PASSWORD", 50, static_cast<std::uint32_t>(SDL_GetTicks()));
    click("msgbox_yes"); require(flow->takeResult()->succeeded() && read(retired / "Agent.usr") == opaque
        && read(retired / "Agent.state0") == "slot zero" && !std::filesystem::exists(active / "Agent.state1"), "UI retirement lost opaque/session bytes");
    input.updateCaptions(static_cast<std::uint32_t>(SDL_GetTicks()) + 10000);
    require(name->caption == "Second" && buttons.get("userid_code")->caption == "PASSWORD", "Roster refresh cancelled accepted field animation"); guard.reset();
    seed(); flow.reset();
    flow = std::make_unique<LoginRetirement>(data, content.catalogs(), "en", buttons, controls.messages, roster, &profiles, nullptr);
    click("retireagent"); reveal();
    require(buttons.get("msgbox_title")->caption == "Retirement unavailable" && !buttons.get("msgbox_yes"), "Missing explicit storage was silently inferred"); click("msgbox_close");
    seed();
    const auto missingCatalogs = CatalogSet::load({root / "missing-catalogs"}, &data);
    rejects([&] { make(missingCatalogs); }, "no owned namespace");
    click("retireagent"); require(bool(buttons.get("msgbox_yes")), "Failed construction replaced live bindings"); click("msgbox_no");
    for (const auto directory : {"retired-feature", "retired-target"})
        rejects([&] { ContentSet::load({base, root / directory}, &data); },
                directory == std::string_view("retired-feature") ? "login-retirement-v1" : "login.retire-agent");
    click("retireagent"); flow.reset(); require(!controls.messages.visible(), "Dead retirement owner retained its confirmation");
    flow = make(content.catalogs());
    click("retireagent"); auto replacementOwner = make(content.catalogs()); flow.reset(); flow = std::move(replacementOwner);
    require(!controls.messages.visible(), "Old owner retained its box after handover");
    click("retireagent"); require(bool(buttons.get("msgbox_yes")), "Old owner cancelled replacement bindings"); click("msgbox_no");
    controls.messages.show(content.catalogs().lookup("en", "org.hackerelite.base:ui.action.failed.title"), content.catalogs().lookup("en", "org.hackerelite.base:ui.action.failed.body"), 100);
    flow.reset(); require(controls.messages.visible(), "Retirement teardown closed another owner's box"); controls.messages.close();
    seed(); click("retireagent"); flow->cancel();
    require(!controls.messages.visible(), "Cancellation retained its confirmation");
    click("retireagent");
    require(!flow->takeResult() && !flow->takeError() && !controls.messages.visible() && std::filesystem::exists(active / "Agent.usr"), "Cancelled owner performed work or showed an error");
    seed(); name->caption = "private\xff"; click("retireagent");
    require(flow->takeError() && !flow->takeResult() && !buttons.get("msgbox_yes")
        && buttons.get("msgbox_title")->caption == "Action failed" && std::filesystem::exists(active / "Agent.usr"), "Invalid Name performed work or lost fixed feedback");
    click("msgbox_close"); name->caption = "Agent"; click("retireagent");
    require(!controls.messages.visible() && !flow->takeError(), "Failed retirement reactivated");
    seed(); click("retireagent"); name->caption = std::string("private\0", 8); click("msgbox_yes");
    require(flow->takeError() && !flow->takeResult() && buttons.get("msgbox_title")->caption == "Action failed"
        && !buttons.get("msgbox_yes") && std::filesystem::exists(active / "Agent.usr"), "Invalid live Name reached storage or retained confirmation");
    seed(); std::filesystem::rename(active, root / "hidden"); click("retireagent");
    require(flow->takeError() && !flow->takeResult() && !buttons.get("msgbox_yes")
        && buttons.get("msgbox_title")->caption == "Action failed", "Scan failure became a missing-agent prompt");
    std::filesystem::rename(root / "hidden", active);
    seed(); click("retireagent"); buttons.remove(name); auto replacement = buttons.add("userid_name", name->bounds); replacement->caption = "Second";
    click("msgbox_yes"); require(!flow->takeResult() && std::filesystem::exists(active / "Agent.usr") && replacement->caption == "Second", "Stale owner followed a replacement Name registration");
    for (const auto language : {"en-xa", "fr"}) {
        const auto localizedContent = ContentSet::load(language == std::string_view("fr")
            ? std::vector<std::filesystem::path>{base, root / "translation"} : std::vector<std::filesystem::path>{base}, &data);
        const CatalogLogin localScene(data, localizedContent.catalogs(), language, assets.fonts);
        LoginControls localControls(data, assets.fonts, localizedContent.catalogs(), language, localScene);
        LoginInput localInput(*window, *renderer, data, assets.fonts, localControls.buttons, localControls.messages,
            localizedContent.catalogs(), assets.theme, language, false);
        LoginRoster localRows(data, assets.fonts, localizedContent.catalogs(), language, localControls.buttons, localControls.messages,
            localInput, profiles.list(), false);
        LoginRetirement localFlow(data, localizedContent.catalogs(), language, localControls.buttons, localControls.messages, localRows, &profiles, &storage);
        localInput.replace("userid_name", "Agent"); release(localInput, *renderer, localControls.buttons.get("retireagent"));
        localControls.messages.update(static_cast<std::uint32_t>(SDL_GetTicks()) + 100000);
        require(localControls.messages.text().find("Agent") != std::string_view::npos && bool(localControls.buttons.get("msgbox_yes")), "Localized confirmation did not format literal Name");
        CatalogLoginPreview localView(*renderer, assets, localScene); localView.draw(&localControls.buttons); rows.draw(localRows); localInput.draw(100); boxes.draw(localControls.messages); check(SDL_RenderPresent(renderer.get()));
        if (language == std::string_view("fr")) {
            require(localControls.buttons.get("msgbox_title")->caption == "Retirer"
                && localControls.messages.text() == "Retirer Agent ?", "French catalog contribution was bypassed");
            localInput.replace("userid_name", "Second"); release(localInput, *renderer, localControls.buttons.get("msgbox_yes"));
            require(localFlow.takeResult()->succeeded() && !localControls.messages.visible()
                && std::filesystem::exists(active / "Agent.usr") && !std::filesystem::exists(active / "Second.usr")
                && read(retired / "Second.usr") == "second", "Translation changed live-Name retirement behavior");
        }
        require(!localFlow.takeError() && !localRows.takeError(), "Localized retirement preparation failed");
    }
    std::cout << "Video: " << SDL_GetCurrentVideoDriver() << "; renderer: " << SDL_GetRendererName(renderer.get()) << '\n';
    std::cout << "C++ confirmation, live Name, checked storage, translated text and lifetime contracts passed\n";
}
}
int main(int argc, char *argv[]) {
    try {
        if (argc != 5) return 2;
        const auto path = [](const char *value) { const std::string_view text(value); return std::filesystem::path(std::u8string(text.begin(), text.end())); };
        const IcuData data(path(argv[2])); run(path(argv[1]), data, path(argv[3]), path(argv[4])); return 0;
    } catch (const std::exception &error) { std::cerr << "Retirement UI: " << error.what() << '\n'; return 1; }
}
