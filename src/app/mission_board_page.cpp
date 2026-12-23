// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/mission_board_page.h"
#include "app/view_arguments.h"
#include "app/view_list.h"
#include "content/view_action.h"
#include <algorithm>
#include <array>
#include <charconv>
#include <utility>

namespace HackerElite {
struct MissionBoardPage::State : std::enable_shared_from_this<State> {
    SDL_Renderer &renderer;
    ViewSource source;
    ButtonManager &buttons;
    MessageBox &messages;
    GameSession &session;
    const ContentSet &rules;
    std::unique_ptr<ViewList> view;
    std::vector<std::string> route;
    RemotePrincipal principal;
    AgentRegistration registration;
    std::uint64_t revision, access;
    std::uint32_t now;
    SessionMissionBoard bank;
    unsigned rank = 0;
    std::string page;
    std::optional<std::string> error;
    std::optional<std::uint32_t> selected, acceptRequest, contactRequest;
    bool started = false, failed = false, returning = false;
    bool held = false, stalePress = false;

    State(SDL_Renderer &r, ViewSource s, ButtonManager &b, MessageBox &m, GameSession &game,
          std::uint32_t time, const ContentSet &simulation)
        : renderer(r), source(s), buttons(b), messages(m), session(game), rules(simulation),
          revision(game.revision()), access(game.remoteAccessEpoch()), now(time) {
        const auto *state = game.state();
        if (!state || !state->bootComplete || !state->missionBoard || !game.usesGameplay(rules) ||
            !game.usesGameplay(source.content) || !state->connected || state->route.size() < 2 ||
            !state->isInternalServices(state->route.back()) || !game.permitsRemote(RemoteOperation::ListMissions))
            throw std::logic_error("Mission board requires current Internal Services access");
        const auto *active = game.remotePrincipal();
        if (!active) throw std::logic_error("Mission-board access was cancelled");
        principal = *active;
        route = state->route;
        registration = state->profile.registration;
        page = source.content.invokeView(target, "open", {}, {});
        if (page.empty() || page.size() > 256) throw std::runtime_error("Invalid mission board view state");
    }

    bool current() const {
        const auto *state = session.state();
        const auto *active = session.remotePrincipal();
        return state && state->bootComplete && state->connected && state->missionBoard &&
               session.revision() == revision && session.remoteAccessEpoch() == access && state->route == route &&
               state->profile.registration == registration && active && *active == principal &&
               std::ranges::all_of(view->registrations(), [&](const auto &b) { return buttons.contains(b); });
    }
    bool interactive() const { return started && !failed && current() && !messages.visible(); }
    void failure(const std::exception &why) {
        if (!failed) error = why.what();
        failed = true;
    }
    bool changed(const SessionState &world) const {
        return *world.missionBoard != bank || world.uplinkRating != rank;
    }

    ViewAction handle(const std::string &action, int value, const SessionState &world, bool selection) const {
        const std::array<ScriptValue, 6> args{page, action, world.speed > 0, std::int64_t(value),
                                             std::int64_t(world.missionBoard->offers.size()), selection};
        return handleView(source.content, target, args);
    }

    void compose(const SessionState &world, std::string next, std::optional<std::uint32_t> id, bool inspect,
                 std::string operation = {}, std::string outcome = {}, std::function<void()> publish = {}) {
        auto snapshot = *world.missionBoard;
        const auto rating = world.uplinkRating;
        const auto &offers = snapshot.offers;
        const auto chosen = std::ranges::find_if(offers, [&](const auto &offer) { return offer.mission.id == id; });
        if (chosen == offers.end()) id.reset();
        if (next.empty()) {
            auto refresh = handle("refresh", 0, world, id.has_value());
            if (refresh.state.empty() || refresh.command) throw std::runtime_error("Invalid board refresh");
            next = std::move(refresh.state);
        }

        std::map<std::uint32_t, bool> visibility;
        const auto visible = [&](const SessionMissionOffer &offer) {
            const auto key = offer.mission.id;
            auto [entry, fresh] = visibility.try_emplace(key);
            if (fresh) entry->second = session.missionOfferVisible(key, &world);
            return entry->second;
        };
        ViewList::Model model{
            int(offers.size()), id.has_value(), inspect, [&](int row) { return offers.at(row - 1).mission.id == id; },
            [&](int row, std::string_view field) -> std::optional<CatalogSelection> {
                if (row == 0 ? field != "details" || !id : field != "subject")
                    throw std::runtime_error("Invalid mission text field");
                const auto &offer = row ? offers.at(row - 1) : *chosen;
                if (!visible(offer)) return {};
                const auto &value = row ? offer.mission.description : offer.publicDetails;
                return formatSessionTextSelection(source.content, source.locale, value);
            },
            [&](int row, std::string_view field) -> std::int64_t {
                const auto &offer = offers.at(row - 1);
                if (field == "minimum") return visible(offer) ? offer.minimumRating : -1;
                if (field == "date" && visible(offer)) return offer.date;
                throw std::runtime_error("Unavailable mission field");
            },
            {std::int64_t(rating), operation, outcome}};
        std::optional<std::pair<CatalogSelection, CatalogSelection>> notice;
        using enum ScriptKind;
        model.bindings.push_back({"alert", {String, String}, Nil, [&](auto args) -> ScriptValue {
            if (notice || outcome != "unsupported") throw std::runtime_error("Unexpected mission alert");
            const auto text = [&](const auto &arg) {
                return source.content.viewText(target, source.locale, ViewArguments::string(arg));
            };
            notice.emplace(text(args[0]), text(args[1]));
            return {};
        }});
        model.accept = std::move(publish);
        view->compose(next, route.back(), model, now);
        if (held && (bank != snapshot || rank != rating)) stalePress = true;
        bank = std::move(snapshot);
        rank = rating;
        selected = id;
        page = std::move(next);
        if (notice) messages.showError(notice->first, notice->second, now);
    }

    bool dispatch(const std::string &action, int value) {
        if (!started || !current() || messages.visible() || returning) return false;
        try {
            const auto &world = *session.state();
            auto [next, command] = handle(action, value, world, selected.has_value());
            if (next.empty()) return false;
            if (command && command->name == "close" && command->argument.empty()) {
                returning = true;
                return true;
            }
            if (failed) return false;
            if (changed(world)) {
                compose(world, {}, selected, false);
                return true;
            }
            if (!command) {
                if (next != page) compose(world, std::move(next), selected, false);
            } else if (command->name == "inspect") {
                if (stalePress) return true;
                const auto &arg = command->argument;
                const auto *end = arg.data() + arg.size();
                int index = 0;
                const auto parsed = std::from_chars(arg.data(), end, index);
                if (parsed.ec != std::errc{} || parsed.ptr != end || !view->visible(index))
                    throw std::runtime_error("Invalid mission row");
                compose(world, page, bank.offers.at(index - 1).mission.id, true);
            } else if (selected && command->argument.empty() && command->name == "accept") {
                acceptRequest = selected;
            } else if (selected && command->argument.empty() && command->name == "contact") {
                contactRequest = selected;
            } else {
                throw std::runtime_error("Invalid mission board command");
            }
            return true;
        } catch (const std::exception &why) {
            failure(why);
            return true;
        }
    }
};

MissionBoardPage::MissionBoardPage(SDL_Renderer &renderer, ViewSource source, ButtonManager &buttons,
                                   MessageBox &messages, GameSession &session, std::uint32_t now, const ContentSet &rules)
    : _state(std::make_shared<State>(renderer, source, buttons, messages, session, now, rules)) {
    auto &s = *_state;
    s.view = std::make_unique<ViewList>(renderer, source, buttons, messages, std::string(target),
        [weak = s.weak_from_this()](const auto &action, int value) {
            if (auto owner = weak.lock()) owner->dispatch(action, value);
        }, [weak = s.weak_from_this()](Button &button) {
            if (auto owner = weak.lock(); owner && owner->interactive())
                owner->buttons.hover(owner->buttons.get(button.id()), owner->now);
        });
    s.compose(*session.state(), s.page, {}, false);
}
MissionBoardPage::~MissionBoardPage() = default;
std::optional<std::uint32_t> MissionBoardPage::takeAcceptRequest() {
    auto request = std::exchange(_state->acceptRequest, {});
    return _state->interactive() ? request : std::nullopt;
}
std::optional<std::uint32_t> MissionBoardPage::takeContactRequest() {
    auto request = std::exchange(_state->contactRequest, {});
    return _state->interactive() ? request : std::nullopt;
}
void MissionBoardPage::showContactOutcome(MissionContactOutcome outcome) {
    auto &s = *_state;
    if (!s.interactive() || !s.selected) return;
    try {
        s.compose(*s.session.state(), s.page, s.selected, false, "contact", std::string(missionContactName(outcome)));
    } catch (const std::exception &why) {
        s.failure(why);
    }
}
void MissionBoardPage::accept(std::uint32_t id, const std::function<void(SessionMissionAdmission &)> &publish) {
    auto &s = *_state;
    if (!s.interactive() || s.selected != id) return;
    try {
        if (s.changed(*s.session.state())) {
            s.compose(*s.session.state(), {}, s.selected, false);
            return;
        }
        auto pending = s.session.prepareMissionAdmission(id, s.rules);
        const auto outcome = pending.outcome();
        s.compose(pending.state(), {}, id, false, "accept", std::string(missionAdmissionName(outcome)), [&] {
            if (outcome != MissionAdmissionOutcome::Unsupported) publish(pending);
        });
    } catch (const std::exception &why) {
        s.failure(why);
    }
}
void MissionBoardPage::start() noexcept { _state->started = true; }
bool MissionBoardPage::event(const SDL_Event &event, std::uint32_t now) {
    auto &s = *_state;
    s.now = now;
    if (!s.started || !s.current() || s.messages.visible()) return false;
    if (event.type == SDL_EVENT_KEY_DOWN && event.key.windowID == SDL_GetWindowID(SDL_GetRenderWindow(&s.renderer))) {
        if (event.key.key == SDLK_ESCAPE) return s.dispatch("escape", 0);
        if (event.key.key == SDLK_RETURN || event.key.key == SDLK_KP_ENTER) return s.dispatch("return", 0);
    }
    if (event.type == SDL_EVENT_MOUSE_BUTTON_DOWN || event.type == SDL_EVENT_MOUSE_BUTTON_UP) {
        if (event.button.button == SDL_BUTTON_LEFT) {
            s.held = event.type == SDL_EVENT_MOUSE_BUTTON_DOWN;
            if (s.held) s.stalePress = false;
        }
    }
    s.view->event(event);
    return false;
}
void MissionBoardPage::update(std::uint32_t now) {
    auto &s = *_state;
    s.now = now;
    if (!s.started || !s.current() || s.failed) return;
    try {
        const auto &world = *s.session.state();
        if (s.changed(world)) s.compose(world, {}, s.selected, false);
        s.view->update(now);
    } catch (const std::exception &why) {
        s.failure(why);
    }
}
void MissionBoardPage::publishWorld(const SessionState &preview, const std::function<void()> &publish) {
    auto &s = *_state;
    if (!s.current() || s.failed || !preview.missionBoard)
        throw std::logic_error("World update has a stale mission-board page");
    if (s.changed(preview)) s.compose(preview, {}, s.selected, false, {}, {}, publish);
    else publish();
}
void MissionBoardPage::draw() { if (_state->current()) _state->view->draw(); }
bool MissionBoardPage::animating() const { return !_state->failed && _state->view->animating(); }
bool MissionBoardPage::takeMenuRequest() { return std::exchange(_state->returning, false); }
std::optional<std::string> MissionBoardPage::takeError() { return std::exchange(_state->error, {}); }
std::vector<std::shared_ptr<Button>> MissionBoardPage::registrations() const {
    return _state->view->registrations();
}
} // namespace HackerElite
