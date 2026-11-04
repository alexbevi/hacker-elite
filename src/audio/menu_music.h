// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "audio/audio_output.h"
#include "content/content_set.h"
#include "resources/resources.h"
#include <variant>

namespace HackerElite {
struct MusicStart {
    std::string resource;
    float gain;
    MusicRepeat repeat;
};
struct MusicStop {};
using MusicCommand = std::variant<MusicStart, MusicStop>;
// Selected transient rule; host calls stage one command, with no I/O/device work.
class MenuMusicPolicy {
public:
    explicit MenuMusicPolicy(const ContentSet &content, ScriptCancellation cancellation = {});
    MenuMusicPolicy(const MenuMusicPolicy &) = delete;
    MenuMusicPolicy &operator=(const MenuMusicPolicy &) = delete;
    std::optional<MusicCommand> request();
    std::optional<MusicCommand> setEnabled(bool enabled);
    std::optional<MusicCommand> update(bool ready, bool finished);
    const std::string &provider() const { return _instance->provider(); }
    bool active() const { return _active; }
    void cancel();

private:
    void stage(MusicCommand command);
    std::optional<MusicCommand> invoke(std::string_view operation, std::span<const ScriptValue> arguments = {});
    ScriptCancellation _cancellation;
    bool _collecting = false, _active = true;
    std::optional<MusicCommand> _pending;
    std::unique_ptr<BehaviorInstance> _instance;
};
// Control-thread owner for menu music only. Resources/output outlive this object;
// the caller pumps AudioOutput independently. Failure/cancel stops music without
// affecting effects. Create a fresh owner for explicit retry; no provider fallback.
class MenuMusic {
public:
    MenuMusic(const ContentSet &content, const Resources &resources, AudioOutput &output,
              ScriptCancellation cancellation = {});
    ~MenuMusic();
    MenuMusic(const MenuMusic &) = delete;
    MenuMusic &operator=(const MenuMusic &) = delete;
    void request();
    void setEnabled(bool enabled);
    void update();
    void cancel();
    bool active() const { return _policy.active(); }
    const std::string &provider() const { return _policy.provider(); }
    // Last successfully applied selection, cleared by stop/failure/cancel.
    const std::optional<MusicStart> &selection() const { return _selection; }

private:
    void apply(std::optional<MusicCommand> command);
    void dispatch(std::string_view operation, bool enabled = false);
    const Resources &_resources;
    AudioOutput &_output;
    MenuMusicPolicy _policy;
    std::optional<MusicStart> _selection;
    bool _closed = false;
};
} // namespace HackerElite
