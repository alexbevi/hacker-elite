// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/company_contacts.h"
#include "game/game_session.h"
#include "debug/log.h"
#include <algorithm>

namespace HackerElite {
CompanyContacts companyContacts(const SessionState &state, std::string_view address) {
    const auto *computer = state.findComputer(address);
    if (!computer || !state.companyWorld) throw std::runtime_error("Company contacts require a canonical computer");
    const auto company = std::ranges::find(state.companyWorld->companies, computer->company, &SessionCompany::name);
    if (company == state.companyWorld->companies.end()) throw std::runtime_error("Company contact owner is unavailable");
    CompanyContacts result{std::string(address), company->name, {{{company->managingDirector, {}}, {company->administrator, {}}}}};
    if (state.population) for (auto &contact : result.people) {
        if (!contact.name) continue;
        const auto person = std::ranges::find(state.population->people, *contact.name, &SessionPerson::name);
        if (person != state.population->people.end()) contact.phone = person->phone;
    }
    return result;
}
SessionCompanyPhoneLink GameSession::prepareCompanyPhoneLink(const CompanyContacts &source,
    CompanyContactRole role, const ContentSet &content) {
    if (!_state || !_state->bootComplete || _state->obituary || !_state->connected || _state->route.size() < 2 ||
        _state->route.back() != source.address || !usesGameplay(content) || companyContacts(*_state, source.address) != source)
        throw std::runtime_error("Company phone-link source is unavailable or stale");
    const auto index = static_cast<unsigned>(role);
    if (index >= source.people.size()) throw std::invalid_argument("Unknown company contact role");
    auto before = std::make_unique<SessionState>(*_state), after = std::make_unique<SessionState>(*_state);
    auto phone = source.people[index].phone;
    if (phone && *phone == " ") phone.reset();
    if (phone) {
        const auto host = std::ranges::find(after->hosts, *phone, &SessionHost::address);
        if (host == after->hosts.end()) throw std::runtime_error("Company contact phone is unavailable");
        if (std::ranges::find(after->links, *phone) == after->links.end()) after->links.insert(after->links.begin(), *phone);
        if (!host->display) host->display = 1;
    }
    after->validate(content);
    return SessionCompanyPhoneLink(this, _revision, _accessEpoch, std::move(before), std::move(after), std::move(phone));
}
void GameSession::commitCompanyPhoneLink(SessionCompanyPhoneLink &change, const ContentSet &content) {
    const auto owner = std::exchange(change._owner, nullptr);
    if (owner != this || !_state || change._revision != _revision || change._epoch != _accessEpoch ||
        !usesGameplay(content) || !_state->sameWorld(*change._before)) {
        HE_DEBUG(1, Debug::Component::Connections, "Company phone-link publication rejected reason=stale-consumed-or-inactive");
        throw std::runtime_error("Company phone-link publication is stale or consumed");
    }
    const bool added = _state->links != change._after->links;
    bool revealed = false;
    _state->links.swap(change._after->links);
    if (change._phone) {
        const auto i = std::ranges::find(_state->hosts, *change._phone, &SessionHost::address) - _state->hosts.begin();
        revealed = _state->hosts[i].display != change._after->hosts[i].display;
        _state->hosts[i].display = change._after->hosts[i].display;
    }
    HE_DEBUG(2, Debug::Component::Connections, "Company contact action published phone-available=%d added=%d revealed=%d links=%zu",
             change._phone.has_value(), added, revealed, _state->links.size());
}
} // namespace HackerElite
