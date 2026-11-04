// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/frontend.h"
#include <SDL3/SDL_main.h>
#include <atomic>
#include <cmath>
#include <iostream>
#include <limits>
namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
void require(bool b, const char *why) {
    if (!b)
        throw std::runtime_error(why);
}
void check(bool b) {
    if (!b)
        throw std::runtime_error(SDL_GetError());
}
template <class F> void rejects(F f) {
    try {
        f();
    } catch (const std::exception &) {
        return;
    }
    throw std::runtime_error("Expected loading sound rejection");
}
std::string utf8(const fs::path &p) {
    auto s = p.u8string();
    return {s.begin(), s.end()};
}
struct Sdl {
    ~Sdl() { SDL_Quit(); }
};
struct Tap {
    std::atomic<float> value{0};
    std::atomic<unsigned> matches{0};
    static void SDLCALL observe(void *p, const SDL_AudioSpec *, float *s, int bytes) {
        auto &t = *static_cast<Tap *>(p);
        const auto v = t.value.load();
        for (int i = 0; i < bytes / static_cast<int>(sizeof(float)); ++i)
            if (std::abs(s[i] - v) < 0.0001f)
                ++t.matches;
    }
    void expect(AudioOutput &o, float v) {
        value = v;
        matches = 0;
        auto start = SDL_GetTicks();
        do {
            o.update();
            if (matches >= 512)
                return;
            SDL_Delay(2);
        } while (SDL_GetTicks() - start < 4000);
        throw std::runtime_error("Expected loading effect PCM absent");
    }
};
void rules(CatalogLoginData &shared, const fs::path &root, const fs::path &base) {
    const auto make = [&](const ContentSet &content, ScriptCancellation token = {}) {
        return std::make_unique<LoadingSequence>(shared.data, content, "en", shared.assets->fonts, false, 0, token,
                                                 shared.resources.get(), ResourceVariant::MacOS);
    };
    auto screen = make(*shared.content);
    auto caches = screen->takeSoundCommands();
    require(caches.size() == 12, "Default preload set changed");
    const std::vector<std::string> names{"newmail", "ringout", "phonepickup", "1", "2", "3",
                                         "4",       "5",       "6",           "7", "8", "9"};
    for (std::size_t i = 0; i < names.size(); ++i)
        require(std::get<CacheSound>(caches[i]).resource == "sounds/" + names[i] + ".wav",
                "Default preload order changed");
    const auto advance = [&](std::uint32_t now, std::string name = {}) {
        screen->update(now);
        auto commands = screen->takeSoundCommands();
        require(!screen->takeError(), "Default sound rule failed");
        require(commands.size() == (name.empty() ? 0U : 1U), "Wrong default cue count");
        if (!name.empty()) {
            const auto &p = std::get<PlaySound>(commands.front());
            require(p.resource == "sounds/" + name + ".wav" && p.gain == 0.25f, "Native cue/gain changed");
        }
    };
    advance(2000);
    advance(2001);
    advance(3501);
    advance(3502);
    advance(4302);
    advance(4303, "newmail");
    advance(5103);
    advance(5104, "2");
    const std::vector<std::string> digits{"2", "3", "4", "7", "7", "3", "6", "6", "6"};
    for (std::size_t i = 1; i < digits.size(); ++i) {
        advance(5104 + static_cast<std::uint32_t>(i) * 110 - 1);
        advance(5104 + static_cast<std::uint32_t>(i) * 110, digits[i]);
    }
    advance(6093);
    advance(6094, "ringout");
    advance(6994);
    advance(6995, "phonepickup");
    require(screen->takePublicServerRequest(), "Pickup lost handoff");
    require(screen->takeSoundCommands().empty(), "Drained cue replayed");
    auto late = make(*shared.content);
    late->takeSoundCommands();
    for (auto now : {2001U, 3502U, 4303U, 5104U}) {
        late->update(now);
        late->takeSoundCommands();
    }
    late->update(99999);
    auto one = late->takeSoundCommands();
    require(one.size() == 1 && std::get<PlaySound>(one.front()).resource == "sounds/3.wav",
            "Late update caught up skipped digits");
    for (const auto *name :
         {"error", "traversal", "nan", "integer", "large", "overflow", "result", "missing-feature", "budget"}) {
        const auto content = ContentSet::load({base, root / name}, &shared.data);
        auto bad = make(content);
        require(bad->takeError().has_value() && bad->takeSoundCommands().empty(),
                "Failed invocation published a sound");
    }
    {
        const auto content = ContentSet::load({base, root / "module"}, &shared.data);
        rejects([&] { make(content); });
    }
    {
        const auto content = ContentSet::load({base, root / "later-error"}, &shared.data);
        auto bad = make(content);
        bad->update(1);
        require(bad->takeError().has_value() && bad->takeSoundCommands().empty(),
                "Later failure retained unconsumed cues");
    }
    {
        const auto content = ContentSet::load({base, root / "pending"}, &shared.data);
        auto pending = make(content);
        for (unsigned t = 1; t <= 4; ++t) {
            pending->update(t);
            require(!pending->takeError(), "Pending queue rejected before capacity");
        }
        pending->update(5);
        require(pending->takeError().has_value() && pending->takeSoundCommands().empty(),
                "Pending sound queue was unbounded");
    }
    {
        const auto content = ContentSet::load({base, root / "custom"}, &shared.data);
        auto token = std::make_shared<std::atomic_bool>(false);
        auto custom = make(content, token);
        token->store(true);
        require(custom->takeSoundCommands().empty(), "Cancellation retained commands");
    }
    screen = make(*shared.content);
    screen->cancel();
    require(screen->takeSoundCommands().empty(), "Explicit cancellation retained preloads");
    std::cout << "Default cue order/gain/strict cadence, late frames, transactional failures, bounded queues and "
                 "cancellation passed\n";
}
void execution(CatalogLoginData &shared, const fs::path &root) {
    Tap tap;
    AudioOutput output;
    EffectPlayback effects(*shared.resources, output);
    output.loadEffect("sounds/custom.wav", shared.resources->read("sounds/custom.wav"));
    auto old = output.playEffect("sounds/custom.wav", 0.25f);
    require(old.has_value(), "Initial shared sample missing");
    require(effects.execute(CacheSound{"sounds/custom.wav"}).status == SoundStatus::Ready && output.effectActive(*old),
            "Preload replaced an active shared sample");
    fs::rename(root / "sounds/custom.wav", root / "sounds/custom.backup");
    auto next = effects.execute(PlaySound{"sounds/custom.wav", 0.5f});
    require(next.voice && output.effectActive(*old), "Cached play reopened/replaced sample");
    check(SDL_SetAudioPostmixCallback(output.deviceId(), Tap::observe, &tap));
    output.start();
    tap.expect(output, 0.375f);
    output.setEffectGain(0.5f);
    tap.expect(output, 0.1875f);
    fs::rename(root / "sounds/custom.backup", root / "sounds/custom.wav");
    output.pause();
    output.stopEffects();
    output.setEffectGain(1);
    output.playMusic(shared.resources->read("music/bluevalley.uni"), MusicRepeat::forever);
    for (std::size_t i = 0; i < effectVoiceCount; ++i)
        require(effects.execute(PlaySound{"sounds/custom.wav", 0.25f}).status == SoundStatus::Playing,
                "Shared pool rejected too early");
    require(effects.execute(PlaySound{"sounds/custom.wav", 0.25f}).status == SoundStatus::NoVoice &&
                !output.musicFinished(),
            "Effects stole voices or interrupted music");
    output.stopEffects();
    const auto unavailable = effects.execute(CacheSound{"sounds/missing.wav"});
    require(unavailable.status == SoundStatus::Unavailable && unavailable.firstUnavailable,
            "Missing preload not reported");
    fs::copy_file(root / "sounds/custom.wav", root / "sounds/missing.wav");
    const auto again = effects.execute(PlaySound{"sounds/missing.wav", 0.5f});
    require(again.status == SoundStatus::Unavailable && !again.firstUnavailable, "Unavailable key retried");
    fs::remove(root / "sounds/missing.wav");
    require(effects.execute(CacheSound{"sounds/bad.wav"}).status == SoundStatus::Unavailable, "Corrupt sound accepted");
    rejects([&] { effects.execute(PlaySound{"../custom.wav", 0.5f}); });
    rejects([&] { effects.execute(PlaySound{"sounds/custom.wav", std::numeric_limits<float>::quiet_NaN()}); });
    EffectPlayback bounded(*shared.resources, output);
    for (std::size_t i = 0; i < maxEffectSamples; ++i)
        bounded.execute(CacheSound{"sounds/absent" + std::to_string(i) + ".wav"});
    rejects([&] { bounded.execute(CacheSound{"sounds/extra.wav"}); });
    std::cout << "Shared sample reuse, exact SDL gain, owned PCM, no-steal pool, music independence and unavailable "
                 "bounds passed\n";
}
void frontend(CatalogLoginData &shared, SDL_Window &window, SDL_Renderer &renderer) {
    const auto click = [&](Frontend &f, const ButtonManager &buttons, const char *id, std::uint32_t now) {
        auto b = buttons.get(id);
        require(bool(b), "Missing sound-flow control");
        SDL_Event e{};
        e.type = SDL_EVENT_MOUSE_BUTTON_UP;
        e.button.windowID = SDL_GetWindowID(&window);
        e.button.button = SDL_BUTTON_LEFT;
        check(SDL_RenderCoordinatesToWindow(&renderer, b->bounds.x + 1.f, b->bounds.y + 1.f, &e.button.x, &e.button.y));
        f.event(e, now);
    };
    const auto prepare = [&](Frontend &f) {
        f.audioOutput().pause();
        f.audioOutput().setMusicGain(0);
        f.audioOutput().loadEffect("spare", shared.resources->read("sounds/custom.wav"));
        click(f, f.login()->controls.buttons, "newgame", 0);
        f.update(0);
        require(f.audioOutput().hasEffect("sounds/9.wav"), "Frontend did not consume initial preloads");
    };
    const auto voices = [&](Frontend &f, unsigned count) {
        unsigned free = 0;
        while (f.audioOutput().playEffect("spare", 0))
            ++free;
        require(free == effectVoiceCount - count, "Frontend lost/duplicated a sound cue");
        f.audioOutput().stopEffects();
    };
    {
        Frontend f(window, renderer, shared, 0);
        prepare(f);
        for (auto now : {2001U, 3502U, 4303U})
            f.update(now);
        voices(f, 1);
        for (unsigned i = 0; i < 9; ++i) {
            f.update(5104 + i * 110);
            voices(f, 1);
        }
        f.update(6094);
        voices(f, 1);
        f.update(6995);
        require(f.about() && !f.loading() && !f.session() && !f.audioOutput().musicFinished(),
                "Pickup did not survive public-server handoff");
        voices(f, 1);
        f.requestClose(7000);
        voices(f, 0);
    }
    {
        Frontend f(window, renderer, shared, 0);
        prepare(f);
        f.update(2001);
        f.update(3502);
        f.loading()->update(4303);
        click(f, f.loading()->buttons, "onboarding_return", 4304);
        f.update(4304);
        require(f.login() != nullptr, "Return did not discard loading");
        voices(f, 0);
    }
    std::cout << "Frontend preloads, arrival/digit/ack cues, handoff lifetime and queued Return cancellation passed\n";
}
void run(const fs::path &root, const fs::path &data, const fs::path &base) {
    const Sdl sdl;
    check(SDL_Init(SDL_INIT_VIDEO));
    std::unique_ptr<SDL_Window, decltype(&SDL_DestroyWindow)> window(SDL_CreateWindow("Loading sounds", 1024, 768, 0),
                                                                     SDL_DestroyWindow);
    check(bool(window));
    std::unique_ptr<SDL_Renderer, decltype(&SDL_DestroyRenderer)> renderer(SDL_CreateRenderer(window.get(), nullptr),
                                                                           SDL_DestroyRenderer);
    check(bool(renderer));
    check(SDL_SetRenderLogicalPresentation(renderer.get(), 1024, 768, SDL_LOGICAL_PRESENTATION_LETTERBOX));
    std::vector<std::string> args{"test",     "--login",  "macos",      utf8(root),
                                  utf8(data), utf8(base), "--profiles", utf8(root / "active")};
    std::vector<char *> argv;
    for (auto &s : args)
        argv.push_back(s.data());
    auto shared = loadCatalogLogin(static_cast<int>(argv.size()), argv.data(), 1, true);
    shared->content = std::make_unique<const ContentSet>(ContentSet::load({base, root / "quiet-help"}, &shared->data));
    rules(*shared, root, base);
    execution(*shared, root);
    frontend(*shared, *window, *renderer);
}
} // namespace
int main(int argc, char **argv) {
    try {
        if (argc != 4)
            return 2;
        const auto path = [](const char *p) {
            std::string_view s(p);
            return fs::path(std::u8string(s.begin(), s.end()));
        };
        run(path(argv[1]), path(argv[2]), path(argv[3]));
        return 0;
    } catch (const std::exception &e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
