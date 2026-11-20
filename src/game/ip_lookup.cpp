// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/ip_lookup.h"
#include "game/game_session.h"
#include "debug/log.h"
#include <algorithm>

namespace HackerElite {
namespace {
void require(bool value, const char *why) {
    if (!value)
        throw std::runtime_error(why);
}
} // namespace
class GameSession::IpLookupTask final : public Task {
  public:
    IpLookupTask(GameSession &session, const ContentSet &content)
        : _session(session), _content(content), _registry(session._tasks), _revision(session._revision) {}
    void bind(TaskHandle handle) noexcept { _handle = handle; }
    void cancel() noexcept override { _cancelled = true; }
    const IpLookupState &state() const { return _state; }
    bool current() const {
        const auto registry = _registry.lock();
        return !_cancelled && registry && registry == _session._tasks && registry->active() &&
               _session._state && _session._state->bootComplete && !_session._state->obituary &&
               _session._revision == _revision && registry->record(_handle);
    }
    void attach(std::shared_ptr<IpLookupPresentation> view) {
        require(current() && !_busy && _serial != UINT64_MAX, "IP Lookup attachment is stale or reentered");
        _view = std::move(view);
        ++_serial;
    }
    void go() {
        require(current() && !_busy && _serial != UINT64_MAX, "IP Lookup control is stale or reentered");
        _state.phase = _state.phase == IpLookupPhase::Input ? IpLookupPhase::Pending : IpLookupPhase::Input;
        ++_serial;
    }
    void tick(std::int32_t) override {
        try {
            advance();
        } catch (...) {
            throw std::runtime_error("IP Lookup work failed");
        }
    }

  private:
    std::int64_t seconds() {
        require(_session._taskDispatchClock, "IP Lookup requires scoped task dispatch");
        const auto sample = (*_session._taskDispatchClock)();
        const auto delta = sample - _sample;
        require(!_sampled || delta <= INT32_MAX,
                "IP Lookup clock regressed or exceeded its supported interval");
        require(!_sampled || _elapsed <= INT64_MAX - delta, "IP Lookup clock exhausted");
        _elapsed = _sampled ? _elapsed + delta : sample;
        _sample = sample;
        _sampled = true;
        return _elapsed / 1000;
    }
    void advance() {
        const auto view = _view.lock();
        if (!current() || !view || !view->active() || _state.phase == IpLookupPhase::Input)
            return;
        if (_state.phase == IpLookupPhase::Result && seconds() <= _state.resultSecond + 5)
            return;
        require(!_busy && _serial != UINT64_MAX, "IP Lookup work is reentered or exhausted");
        _busy = true;
        struct Leave {
            bool &value;
            ~Leave() { value = false; }
        } leave{_busy};
        const auto serial = _serial;
        const auto original = _state;
        const auto before = *_session._state;
        auto after = before;
        auto next = _state;
        IpLookupChange change{IpLookupCaption::Enter, {}};
        bool found = false, added = false;
        std::string observedText;
        if (_state.phase == IpLookupPhase::Pending) {
            observedText = view->text();
            auto address = observedText;
            if (const auto newline = address.find('\n'); newline != address.npos)
                address.resize(newline);
            const auto host = std::ranges::find(after.hosts, address, &SessionHost::address);
            found = host != after.hosts.end();
            change.caption = found ? IpLookupCaption::Host : IpLookupCaption::NotFound;
            if (found) {
                change.name = host->name;
                if (std::ranges::find(after.links, address) == after.links.end()) {
                    after.links.insert(after.links.begin(), address);
                    added = true;
                }
                if (!host->display)
                    host->display = 1;
            }
            after.validate(_content);
            next.phase = IpLookupPhase::Result;
        } else {
            observedText = view->text();
            next.phase = IpLookupPhase::Input;
        }
        auto caption = view->prepare(change);
        require(bool(caption), "Missing IP Lookup presentation");
        if (next.phase == IpLookupPhase::Result)
            next.resultSecond = seconds();
        bool committed = false;
        const auto publish = [&] {
            require(!committed && current() && _serial == serial && _state == original &&
                        _view.lock() == view && view->active() && caption->current() &&
                        view->text() == observedText && _session._state->sameWorld(before),
                    "IP Lookup preparation is stale");
            _session._state->links.swap(after.links);
            for (std::size_t i = 0; i < after.hosts.size(); ++i)
                _session._state->hosts[i].display = after.hosts[i].display;
            _state = next;
            ++_serial;
            caption->publish();
            committed = true;
            if (original.phase == IpLookupPhase::Pending)
                HE_DEBUG(2, Debug::Component::Connections,
                         "IP lookup published task=%llu found=%u added=%u links=%zu",
                         static_cast<unsigned long long>(_handle.instance), unsigned(found), unsigned(added),
                         _session._state->links.size());
        };
        if (!after.sameWorld(before))
            view->publishWorld(after, publish);
        else
            publish();
        require(committed, "IP Lookup publication was not performed");
    }
    GameSession &_session;
    const ContentSet &_content;
    std::weak_ptr<TaskRegistry> _registry;
    std::uint64_t _revision, _serial = 0;
    TaskHandle _handle;
    IpLookupState _state;
    std::weak_ptr<IpLookupPresentation> _view;
    std::uint32_t _sample = 0;
    std::int64_t _elapsed = 0;
    bool _sampled = false, _cancelled = false, _busy = false;
};
TaskHandle GameSession::addIpLookupTask(const ContentSet &content, float version) {
    auto task = std::make_unique<IpLookupTask>(*this, content);
    auto *payload = task.get();
    const auto handle = _tasks->add("IP_Lookup", version, std::move(task));
    payload->bind(handle);
    return handle;
}
const IpLookupState *GameSession::ipLookup(TaskHandle handle) const {
    const auto entry = _tasks ? _tasks->find(handle) : nullptr;
    const auto *task = entry ? dynamic_cast<const IpLookupTask *>(entry->task.get()) : nullptr;
    return task ? &task->state() : nullptr;
}
void GameSession::attachIpLookup(TaskHandle handle, std::shared_ptr<IpLookupPresentation> view) {
    const auto entry = _tasks ? _tasks->find(handle) : nullptr;
    auto *task = entry ? dynamic_cast<IpLookupTask *>(entry->task.get()) : nullptr;
    require(task, "IP Lookup handle is stale or foreign");
    task->attach(std::move(view));
}
void GameSession::goIpLookup(TaskHandle handle) {
    const auto entry = _tasks ? _tasks->find(handle) : nullptr;
    auto *task = entry ? dynamic_cast<IpLookupTask *>(entry->task.get()) : nullptr;
    require(task, "IP Lookup handle is stale or foreign");
    task->go();
}
} // namespace HackerElite
