// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/link_source.h"
#include <algorithm>

namespace HackerElite::LinkSource {
namespace {
using List = FilteredList;

class Addresses final : public List::Source {
public:
    Addresses(GameSession &session, const SessionState &initial, const ContentSet &content, std::string locale,
              ButtonManager &buttons, std::string_view operation, const List *previous)
        : _session(session), _initial(&initial), _content(content), _locale(std::move(locale)), _buttons(buttons),
          _agent(initial.profile.registration.name), _gateway(initial.profile.gateway), _route(initial.route),
          _directory(operation == directory), _remote(operation != saved) {
        if (!_remote) return;
        if (_directory) {
            if (!initial.connected || _route.size() < 2 ||
                (initial.initializedWorld ? initial.initializedWorld->role(_route.back()) != InitializedComputerRole::InterNic
                                          : _route.back() != "458.615.48.651"))
                throw std::runtime_error("Directory Links requires InterNIC");
        } else if (operation != company || &initial != session.state() || !session.usesGameplay(content)) {
            throw std::runtime_error("Company Links requires the live host world");
        }
        if (previous) _captured = previous->keys();
        else if (_directory) {
            for (const auto &host : initial.hosts)
                if (host.listed) _captured.push_back(host.address);
        } else _captured = session.remoteCompanyLinks(content);
    }

    void start() noexcept override {
        _initial = nullptr;
        _revision = _session.revision();
        _epoch = _session.remoteAccessEpoch();
    }
    bool live() const override {
        const auto *state = _session.state();
        return state && _session.revision() == _revision && state->profile.registration.name == _agent &&
               state->profile.gateway == _gateway && (!_remote || (state->connected && !state->obituary &&
               state->route == _route && _session.remoteAccessEpoch() == _epoch));
    }
    bool running() const override { return world().speed != 0; }
    bool blocked() const override { return bool(_buttons.get("worldmap_largemap")); }
    bool blocksClose() const override { return !_remote && blocked(); }
    const List::Keys &keys() const override { return _remote ? _captured : world().links; }

    bool current(const List::Selection &item, bool allowMissing = false) const override {
        if (!live() || item.index >= keys().size() || keys()[item.index] != item.key) return false;
        const auto *host = world().findHost(item.key);
        if (!host) return allowMissing && !_remote;
        return host->display <= 2 && (!_directory || host->listed);
    }
    List::Item read(const std::string &key) const override { return describe(world(), key); }
    std::optional<std::string> search(const std::string &key, bool canonical) const override {
        const auto *host = checkedHost(world(), key);
        if (!host) return {};
        if (!canonical) return label(*host).message.text;
        const auto *computer = world().findComputer(key);
        if (!computer) throw std::runtime_error("Missing canonical computer name");
        return computer->name;
    }

    void execute(const ViewCommand &command, const List::Selection &item, List::Publication &out) override {
        const auto &key = item.key;
        const auto &action = command.name;
        if (!current(item, action == "remove")) return;
        if (action == "display" && !_remote) {
            const auto &value = command.argument;
            if (value.size() != 1 || value[0] < '0' || value[0] > '2')
                throw std::runtime_error("Invalid link display mode");
            const unsigned next = value[0] - '0';
            const auto expected = world().findHost(key)->display;
            out.mark(next, [&] { _session.setHostDisplay(key, _revision, expected, next); });
            return;
        }
        if (!command.argument.empty()) throw std::runtime_error("Unexpected Links command argument");
        if (action == "dial") {
            out.select(item);
        } else if (action == "remove" && !_remote) {
            auto removal = _session.prepareLinkRemoval(item.index, key);
            if (removal && current(item, true))
                out.remove(removal->links(), [&] { _session.commitLinkRemoval(*removal); });
        } else if (action == "store" && _remote) {
            auto change = _directory ? _session.prepareDirectoryLink(key, _content)
                                     : _session.prepareCompanyLink(key, _content);
            out.refresh([&](const std::string &address) { return describe(change.state(), address); }, [&] {
                if (!current(item)) throw std::runtime_error("Links changed during discovery");
                _session.commitLinkDiscovery(change, _content);
            });
        } else throw std::runtime_error("Invalid Links command");
    }

private:
    const SessionState &world() const { return _initial ? *_initial : *_session.state(); }
    const SessionHost *checkedHost(const SessionState &state, const std::string &key) const {
        const auto *host = state.findHost(key);
        if (key.empty() || key.size() > 23 || key.find_first_of("\r\n\v\f") != key.npos ||
            key.find('\0') != key.npos || (host ? host->display > 2 : _remote))
            throw std::runtime_error("Invalid Links address or host");
        return host;
    }
    CatalogSelection label(const SessionHost &host) const {
        return _content.format(host.name.behavior, _locale, host.name.key, host.name.arguments);
    }
    List::Item describe(const SessionState &state, const std::string &key) const {
        const auto *host = checkedHost(state, key);
        return {host ? std::optional(label(*host)) : std::nullopt,
                host ? host->display : 0, std::ranges::find(state.links, key) != state.links.end()};
    }
    GameSession &_session;
    const SessionState *_initial;
    const ContentSet &_content;
    std::string _locale;
    ButtonManager &_buttons;
    std::string _agent;
    GatewaySelection _gateway;
    List::Keys _route, _captured;
    bool _directory, _remote;
    std::uint64_t _revision = 0, _epoch = 0;
};
}

std::unique_ptr<FilteredList> prepare(SDL_Renderer &renderer, const Theme &theme, const IcuData &data,
    const ContentSet &content, std::string locale, const FontSet &fonts, ButtonManager &buttons, MessageBox &messages,
    GameSession &session, const SessionState &initial, const Resources &resources, int height, bool localized,
    ScriptCancellation cancellation, std::string_view operation, const ContentSet *views, const FilteredList *previous,
    std::shared_ptr<const ContentSet> retained) {
    GameEntry::Form form(views ? *views : content, operation, "links", "Links");
    auto model = std::make_unique<Addresses>(session, initial, content, locale, buttons, operation, previous);
    MessageArguments args;
    if (operation == company) args.emplace("company", initial.findComputer(initial.route.back())->company);
    const auto source = operation == company ? "company" : operation == directory ? "directory" : "saved";
    return std::make_unique<List>(renderer, theme, data, content, std::move(locale), fonts, buttons, messages,
        resources, height, localized, std::move(cancellation), std::move(form), source, std::move(model), args, previous,
        std::move(retained));
}
}
