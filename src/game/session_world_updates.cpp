// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/session_world_updates.h"
#include "game/game_session.h"
#include "debug/log.h"
#include <atomic>
#include <chrono>
#include <condition_variable>
#include <future>
#include <mutex>
#include <thread>
#include <utility>

namespace HackerElite {
namespace {
// A replaced Desktop can produce proposals for the same session revision.
std::uint64_t nextSequence() {
    static std::atomic<std::uint64_t> next{1};
    auto sequence = next.load(std::memory_order_relaxed);
    do {
        if (sequence == UINT64_MAX)
            throw std::overflow_error("World update sequence exhausted");
    } while (!next.compare_exchange_weak(sequence, sequence + 1, std::memory_order_relaxed));
    return sequence;
}
} // namespace

struct SessionWorldUpdates::Worker {
    using Job = std::packaged_task<SessionSecurityChange()>;
    using Clock = std::chrono::steady_clock;

    // These fields are used only by the SDL owner.
    std::future<SessionSecurityChange> result;
    std::shared_ptr<std::atomic_bool> cancellation;
    WorldUpdateId id{};
    unsigned speed = 0;
    Clock::time_point started;

    // The mutex protects the queued job and shutdown flag.
    std::mutex mutex;
    std::condition_variable wake;
    std::optional<Job> queued;
    bool stopping = false;
    std::thread thread;

    Worker() : thread([this] { run(); }) {}
    ~Worker() {
        cancel();
        {
            std::lock_guard lock(mutex);
            stopping = true;
        }
        wake.notify_one();
        thread.join();
    }

    void cancel() noexcept {
        if (cancellation)
            cancellation->store(true);
    }

    void start(WorldUpdateId ticket, unsigned capturedSpeed, DetachedWorldUpdate work, std::uint32_t now) {
        auto token = std::make_shared<std::atomic_bool>(false);
        Job job([work = std::move(work), now, token]() mutable {
            return std::move(work).evaluate(now, token);
        });
        result = job.get_future();
        cancellation = std::move(token);
        id = ticket;
        speed = capturedSpeed;
        started = Clock::now();
        {
            std::lock_guard lock(mutex);
            queued.emplace(std::move(job));
        }
        wake.notify_one();
    }

    bool ready() const {
        return result.wait_for(std::chrono::seconds(0)) == std::future_status::ready;
    }

    void run() {
        for (;;) {
            std::unique_lock lock(mutex);
            wake.wait(lock, [this] { return stopping || queued.has_value(); });
            if (stopping)
                return;
            auto job = std::move(*queued);
            queued.reset();
            lock.unlock();
            job();
        }
    }
};

SessionWorldUpdates::SessionWorldUpdates(GameSession &session, WorldUpdateExecution execution)
    : _session(session), _execution(execution) {}
SessionWorldUpdates::~SessionWorldUpdates() = default;

bool SessionWorldUpdates::backgroundPending() const {
    return _worker && _worker->result.valid();
}

bool SessionWorldUpdates::holdingClock() const {
    const auto *state = _session.state();
    return backgroundPending() && current(_worker->id) && state->speed == _worker->speed && !state->connected;
}

void SessionWorldUpdates::discard() noexcept {
    _pending.reset();
    if (!_worker) return;
    _worker->cancel();
    _worker->result = {};
}

std::optional<WorldUpdateId> SessionWorldUpdates::advance(std::uint32_t now) {
    if (backgroundPending()) {
        const bool held = holdingClock();
        if (!held)
            _worker->cancel();
        if (!_worker->ready())
            return held ? std::nullopt : propose(now);

        const auto id = _worker->id;
        if (held && !_worker->cancellation->load()) {
            try {
                auto change = _worker->result.get();
                if (DetachedWorldUpdate::reattach(_session, change)) {
                    if (_pending)
                        throw std::logic_error("A worker result conflicts with an unanswered world update");
                    _pending.emplace(Pending{id, PreparedSessionCommand(_session, std::move(change))});
                    const auto elapsed = std::chrono::duration_cast<std::chrono::microseconds>(
                        Worker::Clock::now() - _worker->started).count();
                    HE_DEBUG(2, Debug::Component::World, "World worker proposal ready sequence=%llu elapsed-us=%lld",
                             static_cast<unsigned long long>(id.sequence), static_cast<long long>(elapsed));
                    return id;
                }
            } catch (...) {
                // Report the failure through the ordinary world-update owner.
                // Subsequent ticks use its retained provider instances.
                _execution = WorldUpdateExecution::Inline;
                throw;
            }
            return {};
        }
        _worker->result = {};
    }
    if (_execution == WorldUpdateExecution::Background) {
        try {
            if (auto work = DetachedWorldUpdate::capture(_session)) {
                if (!_worker)
                    _worker = std::make_unique<Worker>();
                _worker->start({_session.revision(), nextSequence()}, _session.state()->speed, std::move(*work), now);
                return {};
            }
        } catch (...) {
            _execution = WorldUpdateExecution::Inline;
            throw;
        }
    }
    return propose(now);
}

bool SessionWorldUpdates::current(WorldUpdateId id) const {
    return _session.state() && id.revision == _session.revision();
}

std::optional<WorldUpdateId> SessionWorldUpdates::propose(std::uint32_t now) {
    if (holdingClock() || (_pending && current(_pending->id)))
        throw std::logic_error("A world update is already awaiting a reply");
    _pending.reset();

    auto command = prepareSessionCommand(_session, UpdateSessionWorld{now});
    if (!command.pending())
        return {};
    const WorldUpdateId id{_session.revision(), nextSequence()};
    _pending.emplace(Pending{id, std::move(command)});
    return id;
}

const SessionSecurityChange &SessionWorldUpdates::preview(WorldUpdateId id) const {
    if (!_pending || _pending->id != id || !current(id))
        throw std::logic_error("World update preview is stale or unavailable");
    return *_pending->command.world();
}

std::optional<SessionWorldUpdates::Pending> SessionWorldUpdates::take(WorldUpdateId id) {
    if (!_pending || _pending->id != id)
        return {};
    auto pending = std::exchange(_pending, std::nullopt);
    return current(id) ? std::move(pending) : std::nullopt;
}

bool SessionWorldUpdates::reply(WorldUpdateId id, WorldUpdateDecision decision) {
    auto pending = take(id);
    if (!pending)
        return false;
    if (decision == WorldUpdateDecision::Accept)
        pending->command.commit(_session);
    return true;
}

SessionPublication SessionWorldUpdates::acceptTerminal(WorldUpdateId id, const SessionStorage &storage,
                                                       const ContentSet &content) {
    auto pending = take(id);
    if (!pending)
        throw std::logic_error("Terminal world update proposal is stale or unavailable");
    return pending->command.completeTerminal(_session, storage, content);
}
} // namespace HackerElite
