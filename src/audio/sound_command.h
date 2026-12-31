// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <cstddef>
#include <iterator>
#include <stdexcept>
#include <string>
#include <utility>
#include <variant>
#include <vector>

namespace HackerElite {
inline constexpr std::size_t maxSoundCommandsPerInvocation = 16;
inline constexpr std::size_t maxPendingSoundCommands = 64;
struct CacheSound {
    std::string resource;
};
struct PlaySound {
    std::string resource;
    float gain;
};
using SoundCommand = std::variant<CacheSound, PlaySound>;

// Control-thread commands join the pending queue only after their invocation's
// presentation publishes. Reserve first so allocation cannot fail after that UI change.
class SoundCommandQueue {
public:
    void stage(SoundCommand command) {
        if (_staged.size() >= maxSoundCommandsPerInvocation ||
            _pending.size() + _staged.size() >= maxPendingSoundCommands)
            throw std::runtime_error("Sound command queue is full");
        _staged.push_back(std::move(command));
    }
    std::size_t stagedCount() const { return _staged.size(); }
    void discardStaged() { _staged.clear(); }

    void preparePublication() { preparePublication(_pending); }
    void preparePublication(std::vector<SoundCommand> &pending) const {
        if (pending.size() > maxPendingSoundCommands - _staged.size())
            throw std::runtime_error("Sound command queue is full");
        pending.reserve(pending.size() + _staged.size());
    }

    bool publicationReady(const std::vector<SoundCommand> &pending) const noexcept {
        return pending.size() <= maxPendingSoundCommands - _staged.size() &&
               pending.capacity() - pending.size() >= _staged.size();
    }

    void publish() { publish(_pending); }
    void publish(std::vector<SoundCommand> &pending) {
        pending.insert(pending.end(), std::make_move_iterator(_staged.begin()), std::make_move_iterator(_staged.end()));
        _staged.clear();
    }
    void clear() {
        _pending.clear();
        _staged.clear();
    }
    std::vector<SoundCommand> take() { return std::exchange(_pending, {}); }

private:
    std::vector<SoundCommand> _pending, _staged;
};
} // namespace HackerElite
