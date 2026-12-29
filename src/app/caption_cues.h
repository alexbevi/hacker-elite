// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "app/view_canvas.h"
#include "audio/sound_command.h"

namespace HackerElite {
class ViewList;

class CaptionCues {
public:
    using Clock = std::function<double()>;

    struct Step {
        ViewCanvas::Caption caption;
        std::string tag;
        std::optional<PlaySound> sound;
        int delay;
    };

    class Sequence {
    public:
        Sequence(Sequence &&) noexcept = default;
        std::span<const Step> steps() const { return _steps; }

    private:
        friend class CaptionCues;
        Sequence() = default;
        Sequence &operator=(Sequence &&) noexcept = default;
        ViewList *_view = nullptr;
        std::vector<Step> _steps;
        std::unique_ptr<ScriptProgram> _timing;
    };

    explicit CaptionCues(Clock clock = {});
    static Sequence prepare(ViewList &view, std::size_t region, const ViewSource &source,
                            std::string_view target, std::string_view state, std::span<const ScriptValue> args);
    // The prepared view must stay alive until the sequence is replaced or destroyed.
    void install(Sequence candidate);
    void update();
    std::string_view tag() const;
    std::optional<int> nextWakeDelay() const;
    bool takeRedrawRequest() { return std::exchange(_redraw, false); }
    std::vector<SoundCommand> takeSoundCommands() { return std::exchange(_sounds, {}); }

private:
    Clock _clock;
    Sequence _sequence;
    std::vector<SoundCommand> _sounds;
    std::size_t _position = 0;
    double _deadline = -1;
    bool _redraw = false;
};
} // namespace HackerElite
