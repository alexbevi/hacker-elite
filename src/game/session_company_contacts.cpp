// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/company_contacts.h"
#include "game/game_session.h"
#include "debug/log.h"
#include <algorithm>
#include <array>

namespace HackerElite {
namespace {
const SessionComputer *companyLinkSource(const SessionState &state) {
    if (!state.bootComplete || state.obituary || !state.connected || state.route.size() < 2) return nullptr;
    const auto *computer = state.findComputer(state.route.back());
    return computer && computer->security.type == 2 ? computer : nullptr;
}

constexpr auto companyLinkRule = "hacker-elite:world.company-link-eligibility";

bool admitsLink(BehaviorInstance &rule, const std::string &company, const std::string &name) {
    const std::array<ScriptValue, 2> args{company, name};
    return std::get<bool>(rule.invoke("matches", args));
}
}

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
SessionLinkDiscovery GameSession::prepareCompanyPhoneLink(const CompanyContacts &source,
    CompanyContactRole role, const ContentSet &content) {
    if (!_state || !_state->bootComplete || _state->obituary || !_state->connected || _state->route.size() < 2 ||
        _state->route.back() != source.address || !usesGameplay(content) || companyContacts(*_state, source.address) != source)
        throw std::runtime_error("Company phone-link source is unavailable or stale");
    const auto index = static_cast<unsigned>(role);
    if (index >= source.people.size()) throw std::invalid_argument("Unknown company contact role");
    auto phone = source.people[index].phone;
    if (phone && *phone == " ") phone.reset();
    return prepareLinkDiscovery(std::move(phone), content, "company-phone");
}
SessionLinkDiscovery GameSession::prepareDirectoryLink(std::string_view address, const ContentSet &content) {
    if (!_state || !_state->bootComplete || _state->obituary || !_state->connected || _state->route.size()<2 || !usesGameplay(content))
        throw std::runtime_error("Directory link source is unavailable");
    const auto &source=_state->route.back();
    if (_state->initializedWorld ? _state->initializedWorld->role(source)!=InitializedComputerRole::InterNic : source!="458.615.48.651")
        throw std::runtime_error("Directory link requires InterNIC");
    const auto *host=_state->findHost(address);
    if (!host || !host->listed) throw std::runtime_error("Directory target is not listed");
    return prepareLinkDiscovery(std::string(address), content, "internic-directory");
}
std::vector<std::string> GameSession::remoteCompanyLinks(const ContentSet &content) {
    const auto *source = _state ? companyLinkSource(*_state) : nullptr;
    if (!source || !usesGameplay(content) || !permitsRemote(RemoteOperation::ListLinks))
        throw std::logic_error("Company Links requires a current Internal Services connection and links permission");
    auto rule = content.activate(companyLinkRule, {});
    std::vector<std::string> addresses;
    for (const auto &computer : _state->companyWorld->computers)
        if (admitsLink(*rule, source->company, computer.name)) addresses.push_back(computer.address);
    return addresses;
}
SessionLinkDiscovery GameSession::prepareCompanyLink(std::string_view address, const ContentSet &content) {
    const auto *source = _state ? companyLinkSource(*_state) : nullptr;
    if (!source || !usesGameplay(content) || !permitsRemote(RemoteOperation::ListLinks))
        throw std::logic_error("Store link requires a current Internal Services connection and links permission");
    const auto *target = _state->findComputer(address);
    if (!target) throw std::invalid_argument("Store link target is unavailable");
    auto rule = content.activate(companyLinkRule, {});
    if (!admitsLink(*rule, source->company, target->name))
        throw std::invalid_argument("Store link target is outside this company's Links page");
    return prepareLinkDiscovery(std::string(address), content, "company-links");
}
SessionLinkDiscovery GameSession::prepareLinkDiscovery(std::optional<std::string> address, const ContentSet &content,
                                                       std::string_view source) {
    auto before = std::make_unique<SessionState>(*_state), after = std::make_unique<SessionState>(*_state);
    if (address) {
        const auto host = std::ranges::find(after->hosts, *address, &SessionHost::address);
        if (host == after->hosts.end()) throw std::runtime_error("Discovered link target is unavailable");
        const bool saved = std::ranges::find(after->links, *address) != after->links.end();

        using enum ScriptKind;
        constexpr auto target = "hacker-elite:world.link-discovery";
        constexpr auto operation = "choose_display";
        const auto selected = content.behavior(target);
        const auto &exports = selected.declaration.exports;
        const auto entry = exports.find(operation);
        if (selected.declaration.stateSchema || exports.size() != 1 || entry == exports.end() ||
            entry->second.arguments != std::vector{String, Boolean, Integer} || entry->second.result != Integer)
            throw std::runtime_error("Invalid link discovery contract");

        const std::array<ScriptValue, 3> args{std::string(source), saved, std::int64_t(host->display)};
        auto rule = content.activate(target, {});
        const auto display = std::get<std::int64_t>(rule->invoke(operation, args));
        if (display < -1 || display > 2) throw std::runtime_error("Invalid link discovery display");
        if (display == -1) {
            address.reset();
        } else {
            if (!saved) after->links.insert(after->links.begin(), *address);
            host->display = static_cast<unsigned>(display);
        }
    }
    after->validate(content);
    return SessionLinkDiscovery(this, _revision, _accessEpoch, std::move(before), std::move(after), std::move(address));
}
void GameSession::commitLinkDiscovery(SessionLinkDiscovery &change, const ContentSet &content) {
    const auto owner = std::exchange(change._owner, nullptr);
    if (owner != this || !_state || change._revision != _revision || change._epoch != _accessEpoch ||
        !usesGameplay(content) || !_state->sameWorld(*change._before)) {
        HE_DEBUG(1, Debug::Component::Connections, "Link discovery rejected reason=stale-consumed-or-inactive");
        throw std::runtime_error("Link discovery publication is stale or consumed");
    }
    const bool added = _state->links != change._after->links;
    bool revealed = false;
    _state->links.swap(change._after->links);
    if (change._address) {
        const auto i = std::ranges::find(_state->hosts, *change._address, &SessionHost::address) - _state->hosts.begin();
        revealed = _state->hosts[i].display != change._after->hosts[i].display;
        _state->hosts[i].display = change._after->hosts[i].display;
    }
    HE_DEBUG(2, Debug::Component::Connections, "Link discovery published target-available=%d added=%d revealed=%d links=%zu",
             change._address.has_value(), added, revealed, _state->links.size());
}
}
