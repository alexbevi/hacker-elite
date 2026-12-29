// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once

#include "game/session_random.h"
#include "scripts/program.h"
#include "game/access_log.h"
#include "game/file_bank.h"
#include <functional>
#include <memory>

namespace HackerElite {
class ContentSet;
struct SessionState;
struct CompanyWorldSource;
struct PlotTransmissionContext;
struct ComputerActivityContext {
    std::function<void(SessionState &)> disconnect{};
    std::function<PlotTransmissionContext()> security{};
    const CompanyWorldSource *world = nullptr;
};

class ComputerActivity {
public:
    ComputerActivity();
    ~ComputerActivity();
    ComputerActivity(ComputerActivity &&) noexcept;
    ComputerActivity &operator=(ComputerActivity &&) noexcept;
    bool requested() const { return _requested; }
    bool changedLogs() const;
    std::size_t revelationReleases() const { return _revelationReleases; }
    bool stoppedComputers() const { return bool(_shutdownWorld); }
    bool addedComputers() const;
    SessionRandomState randomSeed() const { return _randomSeed; }
    bool current(const SessionState &state) const;
    // The caller discards this private candidate if replacement fails.
    void apply(SessionState &state) &&;

private:
    friend ComputerActivity prepareComputerActivity(const ContentSet &, const SessionState &, SessionRandomState,
                                                     ScriptCancellation, const ComputerActivityContext &);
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
    };
    std::size_t _locationCount = 0, _revelationReleases = 0;
    std::vector<Observation> _observations;
    std::vector<Change> _changes;
    std::unique_ptr<SessionState> _shutdownWorld;
    std::uint32_t _date = 0;
    SessionRandomState _randomSeed;
    bool _requested = false;
    bool _infectionHistoryKnown = false;
};

bool supportsLiveComputerActivity(const SessionState &state);
ComputerActivity prepareComputerActivity(const ContentSet &content, const SessionState &state,
                                         SessionRandomState seed, ScriptCancellation cancellation = {},
                                         const ComputerActivityContext &context = {});

// Applies one sweep to a private world after the shared update gate admits it.
void applyComputerActivity(const ContentSet &content, SessionState &state, ScriptCancellation cancellation = {},
                           const CompanyWorldSource *source = nullptr);
}
