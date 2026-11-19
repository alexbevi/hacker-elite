// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/log_deleter_task.h"
#include "game/game_session.h"
#include "debug/log.h"
#include <algorithm>
#include <type_traits>

namespace HackerElite {
namespace {
void require(bool value, const char *why) { if (!value) throw std::runtime_error(why); }
struct TargetCommit final : LogDeleterTargetCommit {
    LogDeletionOutcome result;
    std::function<void(const std::function<void()> &)> operation;
    TargetCommit(LogDeletionOutcome outcome, std::function<void(const std::function<void()> &)> publish)
        :result(outcome),operation(std::move(publish)) {}
    LogDeletionOutcome outcome() const override { return result; }
    void commit(const std::function<void()> &publish) override {
        require(bool(operation),"Consumed Log Deleter target"); auto pending=std::move(operation); pending(publish);
    }
};
template<class Bank> std::size_t originals(const Bank &bank) {
    return std::ranges::count_if(bank.entries(),[](const auto &pair) { return pair.original.has_value(); });
}
} // namespace
class GameSession::LogDeleterTask final : public Task {
  public:
    LogDeleterTask(GameSession &session, const ContentSet &content, float version)
        :_session(session),_content(content),_registry(session._tasks),_revision(session._revision),
         _token(std::make_shared<std::atomic_bool>(false)),_rule(content,_token),_version(version) {}
    void bind(TaskHandle handle) noexcept { _handle=handle; }
    void cancel() noexcept override {
        if (!_reportedRetirement) report(1,"Log deletion stopped","task-retired");
        _reportedRetirement=true; _token->store(true);
    }
    const LogDeletionWork &state() const { return _state; }
    bool current() const {
        const auto registry=_registry.lock();
        return !_token->load() && registry && registry==_session._tasks && registry->active() && _session._state &&
            _session._state->bootComplete && _session._revision==_revision && registry->record(_handle);
    }
    void attach(std::shared_ptr<LogDeleterPresentation> view) {
        require(current() && !_busy && _serial!=UINT64_MAX,"Log Deleter attachment is stale or reentered");
        _view=std::move(view); ++_serial;
    }
    void tick(std::int32_t units) override {
        try { advance(units); }
        catch (...) {
            report(1,"Log deletion failed",_stage); _reportedRetirement=true;
            throw std::runtime_error("Log Deleter work failed: "+_rule.provider());
        }
    }
    std::unique_ptr<LogDeleterTargetCommit> prepareTarget(std::shared_ptr<TaskRegistry::Entry> entry,
        const LogBankReference &reference, LogSelection selection) {
        require(current() && !_busy && _serial!=UINT64_MAX,"Log Deleter target is stale or reentered");
        _busy=true; struct Leave { bool &value; ~Leave() { value=false; } } leave{_busy};
        const auto bank=captureLogBank(*_session._state,reference); require(bool(bank),"Log Deleter requires an available evidence bank");
        const auto before=*_session._state; const auto original=_state;
        const auto next=_rule.target(*bank,_state,_version,selection.slot);
        auto source=_source;
        if (next.outcome==LogDeletionOutcome::Admitted) source=reference; else selection.position.reset();
        const auto serial=_serial;
        const auto view=_view.lock(); const bool visible=view && view->active();
        auto presentation=std::make_shared<std::unique_ptr<LogDeleterPresentationCommit>>();
        if (visible) {
            *presentation=view->prepare({_state,next.work,next.outcome,_version,bank->entries().size(),selection.position});
            require(bool(*presentation),"Missing Log Deleter target presentation");
        }
        return std::make_unique<TargetCommit>(next.outcome,[this,entry=std::move(entry),before,original,next,source=std::move(source),
            serial,view,visible,presentation,selectedSlot=selection.slot,targetAddress=std::string(logTargetAddress(reference))]
            (const std::function<void()> &publishSecurity) mutable {
            require(current() && _serial==serial && _state==original && _session._state->sameWorld(before) &&
                _view.lock()==view && (!view || view->active()==visible) && _registry.lock()->selected()==_handle,
                "Log Deleter target preparation is stale");
            publishSecurity();
            _registry.lock()->completeTarget(_handle);
            _source.swap(source); _state=next.work; ++_serial;
            if (next.outcome==LogDeletionOutcome::Admitted) _changed=false;
            if (*presentation) (*presentation)->publish();
            const auto outcome=logDeletionOutcomeName(next.outcome);
            HE_DEBUG(next.outcome==LogDeletionOutcome::Admitted ? 1 : 2,Debug::Component::Tracing,
                "Log deletion target task=%llu target=%s slot=%d version=%.1f provider=%s outcome=%.*s",
                static_cast<unsigned long long>(_handle.instance),targetAddress.c_str(),selectedSlot,double(_version),
                _rule.provider().c_str(),int(outcome.size()),outcome.data());
        });
    }
    void retireAfterError() noexcept {
        report(1,"Log deletion failed","target-preparation"); _reportedRetirement=true;
        if (auto registry=_registry.lock()) try {
            if (registry->record(_handle)) { if (registry->active()) registry->remove(_handle); else registry->cancel(); }
        } catch (...) { registry->cancel(); }
    }
  private:
    void report(unsigned level, const char *event, const char *reason) const noexcept {
        const auto address=_source ? logTargetAddress(*_source) : std::string_view("none");
        HE_DEBUG(level,Debug::Component::Tracing,"%s task=%llu target=%.*s slot=%d provider=%s reason=%s",event,
            static_cast<unsigned long long>(_handle.instance),int(address.size()),address.data(),_state.slot,_rule.provider().c_str(),reason);
    }
    void advance(std::int32_t units) {
        if (!current()) return;
        const auto view=_view.lock();
        if (!view || !view->active()) return;
        require(!_busy && _serial!=UINT64_MAX,"Log Deleter work is reentered or exhausted");
        _busy=true; struct Leave { bool &value; ~Leave() { value=false; } } leave{_busy};
        const auto registry=_registry.lock(); const auto selected=registry->selected();
        const bool eligible=registry->isLastTarget(_handle);
        const auto serial=_serial, access=_session._accessEpoch;
        const auto security=_session._security; const auto epoch=security ? security->_epoch : 0;
        const auto before=*_session._state;
        auto next=_state; auto outcome=LogDeletionOutcome::Unchanged;
        std::optional<SessionState> after;
        std::vector<LogDeletionEdit> edits;
        std::vector<LogDeletionSample> samples;
        bool retired=false, clear=false, bankChanged=false;
        _stage="source-resolution";
        const auto bank=_source ? captureLogBank(before,*_source) : std::nullopt;
        auto extent=bank ? bank->entries().size() : 0;
        if (_source && !bank) retired=true;
        else if (_source) {
            _stage="selected-rule";
            std::vector<std::string> locations;
            for (const auto &host:before.hosts) locations.push_back(host.address);
            const auto result=_rule.advance(*bank,_state,_version,units,before.connected,before.randomSeed,locations);
            next=result.work; outcome=result.outcome; edits=result.edits;
            samples=result.samples;
            bankChanged=result.bank!=*bank || !result.edits.empty();
            retired=outcome==LogDeletionOutcome::Disconnected;
            clear=next.slot==-1 && next.phase==LogDeletionPhase::Target;
            if (bankChanged || result.randomSeed!=before.randomSeed) {
                _stage="source-application";
                after=before; applyLogDeletion(*after,*_source,result,_content);
                bankChanged=!after->sameWorld(before);
                after->randomSeed=result.randomSeed; after->validate(_content);
                extent=result.bank.entries().size();
            }
        }
        const bool pickup=!retired && eligible && (next.phase==LogDeletionPhase::Finished || clear || !_source);
        _stage="presentation-preflight";
        auto presentation=view->prepare({_state,next,outcome,_version,extent,{},pickup,retired,samples});
        require(bool(presentation),"Missing Log Deleter work presentation");
        bool committed=false;
        const auto publish=[&] {
            _stage="checked-publication";
            require(!committed && current() && _serial==serial && _session._accessEpoch==access &&
                _session._security==security && (!security || security->_epoch==epoch) &&
                _session._state->sameWorld(before) && _view.lock()==view && view->active() &&
                registry->selected()==selected && registry->isLastTarget(_handle)==eligible,
                "Log Deleter work preparation is stale");
            if (retired) {
                report(1,"Log deletion interrupted",bank ? "disconnected" : "source-unavailable");
                _reportedRetirement=true; require(registry->remove(_handle),"Log Deleter disappeared during retirement");
            } else if (pickup) registry->select(_handle);
            if (after) {
                static_assert(std::is_nothrow_swappable_v<AccessLogBank>);
                static_assert(std::is_nothrow_swappable_v<SessionAccountLogBank>);
                using std::swap;
                if (auto *raw=findLogBank(*_session._state,*_source)) swap(*raw,*findLogBank(*after,*_source));
                else swap(*findAccountLogBank(*_session._state,*_source),*findAccountLogBank(*after,*_source));
                _session._state->randomSeed=after->randomSeed; _changed=_changed || bankChanged;
            }
            const auto previous=_state; _state=next; ++_serial;
            presentation->publish(); committed=true;
            const LogDeletionSample final{next,extent,outcome};
            const auto observations=samples.empty() ? std::span<const LogDeletionSample>(&final,1) : std::span<const LogDeletionSample>(samples);
            auto phase=previous.phase;
            for (const auto &observation:observations) {
                if (phase!=observation.work.phase)
                    HE_DEBUG(2,Debug::Component::Tracing,"Log deletion phase task=%llu before=%d after=%d provider=%s",
                        static_cast<unsigned long long>(_handle.instance),int(phase),int(observation.work.phase),_rule.provider().c_str());
                phase=observation.work.phase;
            }
            if (bankChanged) for (const auto &edit:edits)
                HE_DEBUG(2,Debug::Component::Tracing,"Log deletion edit committed task=%llu operation=%d slot=%d source-slot=%d provider=%s",
                    static_cast<unsigned long long>(_handle.instance),int(edit.kind),edit.slot,edit.source,_rule.provider().c_str());
            const bool finished=std::ranges::any_of(observations,[](const auto &sample) {
                return sample.work.phase==LogDeletionPhase::Finished &&
                    (sample.outcome==LogDeletionOutcome::Modified || sample.outcome==LogDeletionOutcome::Compacted);
            });
            if (finished && _source) {
                const auto *accepted=findLogBank(*_session._state,*_source);
                HE_DEBUG(1,Debug::Component::Tracing,"Log deletion finished task=%llu bank-changed=%d originals-total=%zu provider=%s",
                    static_cast<unsigned long long>(_handle.instance),int(_changed),
                    accepted ? originals(*accepted) : originals(*findAccountLogBank(*_session._state,*_source)),_rule.provider().c_str());
            }
            if (clear) _source.reset();
        };
        if (after) view->publishWorld(*after,publish); else publish();
        require(committed,"Log Deleter publication was not performed");
    }
    GameSession &_session;
    const ContentSet &_content;
    std::weak_ptr<TaskRegistry> _registry;
    std::uint64_t _revision, _serial=0;
    std::shared_ptr<std::atomic_bool> _token;
    LogDeleterRule _rule;
    float _version;
    TaskHandle _handle;
    LogDeletionWork _state;
    std::optional<LogBankReference> _source;
    std::weak_ptr<LogDeleterPresentation> _view;
    const char *_stage="work";
    bool _busy=false, _changed=false, _reportedRetirement=false;
};
TaskHandle GameSession::addLogDeleterTask(const ContentSet &content, float version) {
    require(usesGameplay(content),"Log Deleter launch requires active gameplay content");
    auto task=std::make_unique<LogDeleterTask>(*this,content,version); auto *payload=task.get();
    const auto handle=_tasks->add("Log_Deleter",version,std::move(task)); payload->bind(handle); return handle;
}
const LogDeletionWork *GameSession::logDeleter(TaskHandle handle) const {
    const auto entry=_tasks ? _tasks->find(handle) : nullptr;
    const auto *task=entry ? dynamic_cast<const LogDeleterTask *>(entry->task.get()) : nullptr;
    return task ? &task->state() : nullptr;
}
void GameSession::attachLogDeleter(TaskHandle handle, std::shared_ptr<LogDeleterPresentation> view) {
    const auto entry=_tasks ? _tasks->find(handle) : nullptr;
    auto *task=entry ? dynamic_cast<LogDeleterTask *>(entry->task.get()) : nullptr;
    require(task,"Log Deleter handle is stale or foreign"); task->attach(std::move(view));
}
std::unique_ptr<LogDeleterTargetCommit> GameSession::prepareLogDeleterTarget(TaskHandle handle,
    const LogBankReference &reference, LogSelection selection) {
    const auto entry=_tasks ? _tasks->find(handle) : nullptr;
    auto *task=entry ? dynamic_cast<LogDeleterTask *>(entry->task.get()) : nullptr;
    require(task,"Log Deleter handle is stale or foreign");
    try { return task->prepareTarget(entry,reference,selection); }
    catch (...) { task->retireAfterError(); throw std::runtime_error("Log Deleter target preparation failed"); }
}
} // namespace HackerElite
