// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "app/caption_cues.h"
#include "ui/pane_presentation.h"

namespace HackerElite {
class TimedRemoteForm final : public OnDemandPanePresentation {
public:
    class Lifetime {
    public:
        virtual ~Lifetime() = default;
        virtual void start() noexcept = 0;
        virtual bool current() const noexcept = 0;
    };

    struct Inputs {
        std::string snapshot;
        std::vector<ScriptValue> compose, start;
        std::optional<CaptionCues::PhasePolicy> phasePolicy;
    };

    struct View {
        std::string target, page, observation;
    };

    struct Binding {
        std::string operation, address;
        Inputs inputs;
        std::function<View(const ContentSet &, std::string_view operation, std::string_view snapshot)> select;
        CatalogSelection failureTitle, failureBody;
    };

    TimedRemoteForm(SDL_Renderer &renderer, ViewSource source, ButtonManager &buttons,
                    MessageBox &messages, Binding binding, std::unique_ptr<Lifetime> lifetime,
                    CaptionCues::Clock clock = {});
    ~TimedRemoteForm() override;
    void start() noexcept;
    std::string_view operation() const;
    std::string_view snapshot() const;
    std::string_view address() const;
    std::string_view tag() const;
    std::string_view cueObservation() const;
    bool current() const;
    void reload(const ContentSet &content, std::uint32_t now);
    void update(std::uint32_t now = static_cast<std::uint32_t>(SDL_GetTicks()));
    void draw() override;
    bool animating() const override;
    std::optional<int> nextWakeDelay() const override;
    bool takeRedrawRequest() override;
    std::string_view observation() const;
    std::vector<std::shared_ptr<Button>> registrations() const override;
    std::vector<SoundCommand> takeSoundCommands() override;

private:
    struct State;
    std::unique_ptr<State> _state;
};
} // namespace HackerElite
