// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "content/content_set.h"
#include "audio/sound_command.h"
#include "ui/message_box.h"
#include "ui/tooltip.h"
#include "ui/loading_scene.h"
#include "ui/button_group.h"
#include "ui/remote_text.h"

namespace HackerElite {
enum class LoadingSequenceKind { Initial, Gateway, Boot };

class LoadingSequence {
public:
    // Owner thread. Content/fonts/resources outlive this screen.
    LoadingSequence(const IcuData &data, const ContentSet &content, std::string locale, const FontSet &fonts,
                 bool forceLocalized, std::uint32_t now, std::string_view operation,
                 ScriptCancellation cancellation = {}, const Resources *resources = nullptr,
                 ResourceVariant variant = ResourceVariant::WindowsLinux,
                 LoadingSequenceKind kind = LoadingSequenceKind::Initial);
    ~LoadingSequence();
    LoadingSequence(const LoadingSequence &) = delete;
    LoadingSequence &operator=(const LoadingSequence &) = delete;
    void event(SDL_Renderer &renderer, const SDL_Event &event);
    void update(std::uint32_t now);
    void cancel();
    bool animating() const;
    std::string_view operation() const;
    const ContentSet &content() const;
    bool takeReturnRequest();
    // Rebase a preflighted sequence at publication before its first update.
    void rebaseClock(std::uint32_t now) noexcept;
    bool takeCompletionRequest();
    // Accepted commands only; cancellation/failure discards undrained requests.
    std::vector<SoundCommand> takeSoundCommands();
    bool takeCompletionRetry();
    void reportCompletionFailure(std::string_view reason, std::uint32_t now, std::string_view reference = {});
    void reportStartupFailure(std::string_view reason, std::uint32_t now, std::string_view reference = {});
    void commitCompletion();
    std::optional<std::string> takeError();
    ButtonManager buttons;
    MessageBox messages;
private:
    struct Control;
    void bind(const char *id, const Control &control);
    friend class LoadingSequenceView;
    struct State;
    std::shared_ptr<State> _state;
};

class LoadingSequenceView {
public:
    // Renderer/fonts outlive the view. Drawing owns the whole logical canvas,
    // clears its background and leaves no clip; it does not present the frame.
    LoadingSequenceView(SDL_Renderer &renderer, const FontSet &fonts, const Theme &theme, const LoadingSequence *candidate = nullptr);
    void draw(const LoadingSequence &screen);
private:
    SDL_Renderer *_renderer;
    const FontSet *_fonts;
    Rgb _background;
    ButtonBackgrounds _buttons;
    TooltipView _tooltips;
    MessageBoxView _messages;
    LoadingSceneView _scene;
    ButtonGroupView _group;
    RemoteTextPainter _labels;
};
} // namespace HackerElite
