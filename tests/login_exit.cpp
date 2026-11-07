// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/login_exit.h"

#include <iostream>
#include <stdexcept>

namespace {
using namespace HackerElite;
void require(bool value, const char *why) { if (!value) throw std::runtime_error(why); }
template<class F> void rejects(F action, std::string_view expected) {
    try { action(); } catch (const std::exception &error) {
        if (std::string_view(error.what()).find(expected) != std::string_view::npos) return;
        throw;
    }
    throw std::runtime_error("Expected Exit rejection");
}
void run() {
    ButtonManager buttons;
    buttons.add("exitgame", {960, 552, 32, 32});
    buttons.add("exitgame_text", {920, 557, 36, 20});
    {
        LoginExit exit(buttons);
        buttons.pointer(PointerAction::Up, 976, 568);
        require(exit.closeRequested(), "Icon release did not request immediate close");
        rejects([&] { buttons.activate("exitgame_text"); }, "already been requested");
        exit.cancel();
        buttons.activate("exitgame");
        require(!exit.closeRequested(), "Cancelled owner accepted Exit");
    }
    buttons.activate("exitgame");
    buttons.activate("exitgame_text");
    {
        LoginExit exit(buttons);
        buttons.pointer(PointerAction::Up, 940, 567);
        require(exit.closeRequested(), "Label release did not share Exit");
    }
    auto previous = std::make_unique<LoginExit>(buttons);
    LoginExit current(buttons);
    previous.reset();
    buttons.activate("exitgame");
    require(current.closeRequested(), "Stale teardown removed the replacement callback");
    current.cancel();
    buttons.activate("exitgame_text");
    require(!current.closeRequested(), "Cancellation left the label callback active");

    ButtonManager incomplete;
    const auto icon = incomplete.add("exitgame", {0, 0, 32, 32});
    int releases = 0;
    icon->on(PointerAction::Up, [&](Button &) { ++releases; });
    rejects([&] { LoginExit bad(incomplete); }, "icon and label");
    incomplete.activate("exitgame");
    require(releases == 1, "Missing-label validation replaced an existing callback");
    std::cout << "C++ Exit icon/label routing, close guard, cancellation and callback lifetime passed\n";
}
}
int main() {
    try { run(); return 0; }
    catch (const std::exception &error) { std::cerr << "Login Exit: " << error.what() << '\n'; return 1; }
}
