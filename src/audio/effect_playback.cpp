// SPDX-License-Identifier: GPL-3.0-or-later
#include "audio/effect_playback.h"
#include "audio/resource_key.h"
#include <cmath>
#include <stdexcept>

namespace HackerElite {
SoundResult EffectPlayback::prepare(const std::string &resource) {
    if (const auto found = _prepared.find(resource); found != _prepared.end())
        return {found->second ? SoundStatus::Ready : SoundStatus::Unavailable, {}};
    if (_prepared.size() == maxEffectSamples)
        throw std::runtime_error("Sound preparation key limit reached");
    auto entry = _prepared.emplace(resource, false).first;
    if (!_output.hasEffect(resource)) {
        try {
            _output.loadEffect(resource, _resources.read(resource));
        } catch (const std::exception &) {
            return {SoundStatus::Unavailable, {}, true};
        }
    }
    entry->second = true;
    return {SoundStatus::Ready, {}};
}
SoundResult EffectPlayback::execute(const SoundCommand &command) {
    const auto *play = std::get_if<PlaySound>(&command);
    if (play && (!std::isfinite(play->gain) || play->gain < 0 || play->gain > 1))
        throw std::invalid_argument("Sound gain must be finite within 0..1");
    const auto resource = Detail::audioResourceKey(play ? play->resource : std::get<CacheSound>(command).resource);
    auto result = prepare(resource);
    if (!play || result.status == SoundStatus::Unavailable)
        return result;
    auto voice = _output.playEffect(resource, play->gain);
    return {voice ? SoundStatus::Playing : SoundStatus::NoVoice, voice};
}
} // namespace HackerElite
