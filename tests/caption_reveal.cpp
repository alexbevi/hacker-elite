// SPDX-License-Identifier: GPL-3.0-or-later

#include "ui/caption_reveal.h"
#include "ui/pane_caption.h"
#include "content/content_pack.h"

#include <array>
#include <iostream>
#include <limits>
#include <stdexcept>

namespace {
using namespace HackerElite;
void require(bool value, const char *reason) { if (!value) throw std::runtime_error(reason); }
template<class F> void rejects(F operation, std::string_view diagnostic) {
    try { operation(); }
    catch (const std::exception &error) {
        if (std::string_view(error.what()).find(diagnostic) != std::string_view::npos) return;
        throw std::runtime_error("Expected '" + std::string(diagnostic) + "', got: " + error.what());
    }
    throw std::runtime_error("Expected failure: " + std::string(diagnostic));
}

void steppedTiming(const IcuData &data) {
    CaptionReveal caption(data, "old");
    constexpr auto start = std::numeric_limits<std::uint32_t>::max() - 50;
    caption.startStepped("A\u0301B", start, 100);
    require(caption.text().empty() && !caption.update(start + 99) && caption.text().empty(),
            "Stepped reveal started too early");
    require(!caption.update(start + 100) && caption.text() == "A\u0301", "Split or delayed the first grapheme");
    rejects([&] { caption.startStepped("bad", start, 0); }, "Invalid caption");
    rejects([&] { caption.startStepped("bad", start, 0x7fffffff); }, "Invalid caption");
    require(caption.update(start + 200) && caption.text() == "A\u0301B" && !caption.active(),
            "Stepped reveal did not finish across clock wrap");
}

void nativeTiming(const IcuData &data, const std::filesystem::path &base) {
    CaptionReveal caption(data, "previous");
    caption.start("abcd", 0, 200);
    require(caption.text() == "previous", "Registration changed the visible caption");
    const std::array<std::uint32_t, 8> times{0, 50, 51, 100, 101, 199, 200, 201};
    const std::array<std::string_view, 8> expected{"", "", "a", "a", "ab", "abc", "abcd", "abcd"};
    for (std::size_t i = 0; i < times.size(); ++i) {
        require(caption.update(times[i]) == (times[i] == 200), "Completion was early, missing or repeated");
        require(caption.text() == expected[i], "Native float/truncation boundary changed");
    }
    const auto catalog = ContentPack::load(base, &data);
    const auto help = catalog.lookup("en", "hacker-elite:login.help.body").text;
    require(help.size() == 122, "Reference help differs from the verified native input");
    caption.start(help, 0, 6100);
    require(!caption.update(50) && caption.text().empty(), "Help revealed before its first native boundary");
    require(!caption.update(51) && caption.text() == "I", "Help did not reveal its first character");
    require(!caption.update(6099) && caption.text() == help.substr(0, 121), "Help completed before its deadline");
    require(caption.update(6100) && caption.text() == help, "Help did not complete at its deadline");
}

void ownership(const IcuData &data) {
    CaptionReveal caption(data, "keep");
    caption.start("", 100, 0);
    require(!caption.update(100) && caption.text() == "keep", "Empty target erased the caption");
    require(caption.update(101) && caption.text() == "keep", "Empty target did not complete silently");
    caption.start("abcd", 0, 200);
    caption.update(101);
    caption.start("xyz", 101, 150);
    require(caption.text() == "ab", "Replacement cleared visible text at registration");
    caption.update(101);
    require(caption.text().empty(), "Replacement did not begin its own reveal");
    caption.cancel();
    require(!caption.update(500) && !caption.active(), "Cancellation produced completion");
    caption.start("disabled", 500, 100);
    require(caption.update(499, false) && caption.text() == "disabled", "Disabled animations did not snap on update");
    caption.start("new", 100, 0);
    require(!caption.update(100) && caption.text().empty(), "Zero duration was not clamped to one ms");
    require(caption.update(101) && caption.text() == "new", "One-ms request failed to finish");
    caption.start("done", 200, 1);
    if (caption.update(201)) {
        require(!caption.active() && caption.text() == "done", "Completion published stale state");
        caption.start("next", 201, 200);
    } else throw std::runtime_error("Missing completion before replacement");
    require(caption.update(401) && caption.text() == "next", "Completion-time replacement was lost");
}

void unicodeAndFailure(const IcuData &data) {
    CaptionReveal caption(data);
    const std::string target = "e\u0301👩🏽‍💻🇨🇦";
    caption.start(target, 0, 150);
    caption.update(51);
    require(caption.text() == "e\u0301", "Reveal split combining marks");
    caption.update(101);
    require(caption.text() == "e\u0301👩🏽‍💻", "Reveal split an emoji sequence");
    require(caption.update(150) && caption.text() == target, "Reveal split a flag or failed completion");
    caption.start("abcd", 0, 200);
    rejects([&] { caption.start(std::string("\xff", 1), 100, 100); }, "UTF-8");
    rejects([&] { caption.start(std::string("a\0b", 3), 100, 100); }, "NUL");
    rejects([&] { caption.start("bad", 100, 0x80000000u); }, "2^31");
    require(!caption.update(101) && caption.text() == "ab", "Rejected replacement destroyed prior work");
    caption.start("A\r\nB", 0, 150);
    caption.update(101);
    require(caption.text() == "A\r\n", "Reveal split CRLF");
}

void clocks(const IcuData &data) {
    CaptionReveal caption(data, "old");
    caption.start("abcd", 101, 200);
    require(!caption.update(100) && caption.text() == "old", "Update snapshot before registration advanced work");
    caption.start("abcd", std::numeric_limits<std::uint32_t>::max() - 99, 200);
    require(!caption.update(1) && caption.text() == "ab", "Clock wrap changed the retained rate/start");
    require(caption.update(100) && caption.text() == "abcd", "Clock wrap lost completion");
    caption.start("abcd", 16777217, 200);
    caption.update(16777266);
    require(caption.text().empty(), "Absolute-clock float boundary advanced too early");
    caption.update(16777267);
    require(caption.text() == "a", "Clock was reduced to elapsed time before native float rounding");
}

void panePublication(const IcuData &data) {
    ButtonManager buttons;
    const SDL_Rect bounds{0, 0, 100, 20};
    const std::array controls{buttons.add("first", bounds), buttons.add("second", bounds)};
    constexpr std::array indices{0u, 1u};
    std::array<std::optional<PaneCaption>, 2> captions;
    const auto text = [bounds](std::string label) {
        return RemoteText{std::move(label), RemoteTextStyle::LocalText, FontRole::Small, bounds, false, {}, {}};
    };
    for (const auto index : indices) {
        const auto &control = controls[index];
        CatalogSelection target{};
        target.message.text = control->id();
        auto reveal = std::make_unique<CaptionReveal>(data);
        reveal->start(target.message.text, 0, 1);
        control->caption = "old";
        captions[index].emplace(PaneCaption{std::move(target), std::move(reveal), text("old")});
    }
    bool fail = true;
    bool current = true;
    const auto prepare = [&](const CatalogSelection &value, SDL_Rect) {
        if (fail && value.message.text == "second")
            throw std::runtime_error("Second caption could not be prepared");
        return text(value.message.text);
    };
    const auto publish = [&] {
        return publishPaneCaptions(captions, indices, controls, 1, prepare, [&] { return current; });
    };
    const auto requireUnchanged = [&] {
        for (const auto index : indices)
            require(captions[index]->shown.text == "old" && controls[index]->caption == "old",
                    "Partial caption batch reached the pane or button");
    };

    rejects(publish, "Second caption could not be prepared");
    requireUnchanged();
    fail = false;
    current = false;
    require(!publish(), "An invalidated pane accepted its prepared captions");
    requireUnchanged();
    current = true;
    require(publish(), "The prepared caption batch did not publish");
    for (const auto index : indices)
        require(captions[index]->shown.text == controls[index]->id() && controls[index]->caption == controls[index]->id(),
                "Published pane text and button captions disagree");
}
}

#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
#else
int main(int argc, char *argv[]) {
#endif
    try {
        if (argc != 3) return 2;
        const IcuData data(argv[1]);
        nativeTiming(data, argv[2]); ownership(data); unicodeAndFailure(data); clocks(data);
        steppedTiming(data);
        panePublication(data);
        std::cout << "Caption timing, Unicode boundaries, replacement, completion and cancellation passed\n";
        return 0;
    } catch (const std::exception &error) { std::cerr << "Caption reveal: " << error.what() << '\n'; return 1; }
}
