// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "scripts/program.h"
#include "game/access_log.h"
#include "game/file_bank.h"

namespace HackerElite {
class ContentSet;
struct SessionState;

class ComputerActivity {
public:
    bool requested() const { return _requested; }
    bool changedLogs() const;
    bool stoppedComputers() const;
    std::uint32_t randomSeed() const { return _randomSeed; }
    bool current(const SessionState &state) const;
    void apply(SessionState &state) && noexcept;

private:
    friend ComputerActivity prepareComputerActivity(const ContentSet &, const SessionState &, std::uint32_t, ScriptCancellation);
    struct Observation {
        std::string name, address;
        std::size_t host;
        bool running, hasFiles;
        std::optional<float> version;
        std::optional<std::uint32_t> infectedDate;
    };
    struct Change {
        std::size_t computer, host;
        std::optional<FileBank> files;
        std::optional<AccessLogBank> logs;
        bool stopped;
    };
    std::size_t _locationCount = 0;
    std::vector<Observation> _observations;
    std::vector<Change> _changes;
    std::uint32_t _date = 0;
    std::uint32_t _randomSeed = 0;
    bool _requested = false;
    bool _infectionHistoryKnown = false;
};

bool supportsLiveComputerActivity(const SessionState &state);
ComputerActivity prepareComputerActivity(const ContentSet &content, const SessionState &state,
                                         std::uint32_t seed, ScriptCancellation cancellation = {});

// Applies one sweep to a private world after the shared update gate admits it.
void applyComputerActivity(const ContentSet &content, SessionState &state, ScriptCancellation cancellation = {});
}
