// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/timed_form_session.h"
#include "app/game_entry.h"
#include "game/game_session.h"

namespace HackerElite::TimedFormSession {
namespace {
class ConnectionLifetime final : public TimedRemoteForm::Lifetime {
public:
    ConnectionLifetime(const GameSession &session, std::vector<std::string> route)
        : _session(session), _route(std::move(route)), _revision(session.revision()) {
        if (_route.size() < 2)
            throw std::invalid_argument("Timed remote form requires a destination");
    }

    void start() noexcept override { _epoch = _session.remoteAccessEpoch(); }

    bool current() const noexcept override {
        const auto *state = _session.state();
        return state && state->bootComplete && state->connected && state->route == _route &&
               _session.revision() == _revision && _epoch == _session.remoteAccessEpoch();
    }

private:
    const GameSession &_session;
    const std::vector<std::string> _route;
    const std::uint64_t _revision;
    std::optional<std::uint64_t> _epoch;
};

TimedRemoteForm::View selectView(const ContentSet &content, std::string_view operation, std::string_view snapshot) {
    GameEntry::Form form(content, operation, "", "Timed form", "form", snapshot);
    return {std::move(form.target), std::move(form.page), std::string(tutorialRemotePageTag(form.observation))};
}
} // namespace

TimedRemoteForm::Binding bind(const CatalogLoginData &shared, std::string_view operation, std::string_view address,
                              TimedRemoteForm::Inputs inputs) {
    const auto &catalogs = shared.content->catalogs();
    return {std::string(operation), std::string(address), std::move(inputs), selectView,
            catalogs.lookup(shared.locale, "hacker-elite:ui.action.failed.title"),
            catalogs.lookup(shared.locale, "hacker-elite:ui.action.failed.body")};
}

std::unique_ptr<TimedRemoteForm::Lifetime> lifetime(const GameSession &session, std::vector<std::string> route) {
    return std::make_unique<ConnectionLifetime>(session, std::move(route));
}
} // namespace HackerElite::TimedFormSession
