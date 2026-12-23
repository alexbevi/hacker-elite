// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/mission_contact_page.h"
#include "app/view_list.h"
#include "content/view_action.h"
#include <algorithm>
#include <array>
#include <utility>

namespace HackerElite {
struct MissionContactPage::State {
    SDL_Renderer &renderer;
    ViewSource source;
    ButtonManager &buttons;
    MessageBox &messages;
    GameSession &session;
    std::unique_ptr<ViewList> view;
    std::string page;
    std::uint64_t revision, access, epoch = 0;
    std::uint32_t id, now;
    MissionContactOutcome eligibility;
    std::optional<MissionContactQuestion> request;
    std::optional<std::string> error;
    bool started = false, failed = false;

    State(SDL_Renderer &r, ViewSource s, ButtonManager &b, MessageBox &m, GameSession &game,
          std::uint32_t mission, MissionContactOutcome admitted, std::uint32_t time)
        : renderer(r), source(s), buttons(b), messages(m), session(game), revision(game.revision()),
          access(game.remoteAccessEpoch()), id(mission), now(time), eligibility(admitted) {
        if (!game.state() || !game.usesGameplay(source.content) || !game.state()->connected ||
            (admitted != MissionContactOutcome::Eligible && admitted != MissionContactOutcome::CriminalRefusal))
            throw std::logic_error("Contact page requires an admitted start");
        page = source.content.invokeView(target, "open", {}, {});
        if (page.empty() || page.size() > 256) throw std::runtime_error("Invalid Contact view state");
    }
    bool bound() const {
        const auto *world = session.state();
        return world && session.revision() == revision && session.remoteAccessEpoch() == access &&
               session.missionContactEpoch() == epoch && session.missionContactId() == id && world->connected &&
               world->route.size() >= 2 && world->isInternalServices(world->route.back());
    }
    bool current() const {
        return started && bound() && std::ranges::all_of(view->registrations(), [&](const auto &b) {
            return buttons.contains(b);
        });
    }
    bool interactive() const { return !failed && current() && !messages.visible(); }

    ViewCommand command(const std::string &action, std::string outcome) const {
        const std::array<ScriptValue, 4> args{page, action, session.state()->speed > 0, std::move(outcome)};
        auto response = handleView(source.content, target, args);
        if (response.command) return std::move(*response.command);
        if (!response.state.empty() && response.state != page) throw std::runtime_error("Unexpected Contact state");
        return {};
    }
    void dispatch(const std::string &action) {
        if (!interactive()) return;
        try {
            const auto choice = command(action, {});
            if (choice.name.empty()) return;
            if (choice.name != "ask") throw std::runtime_error("Invalid Contact action");
            request = missionQuestion(choice.argument);
        } catch (const std::exception &why) {
            error = why.what();
        }
    }

    void compose(ViewList::Queue phase, std::string question = {}, const SessionContactChange *change = nullptr,
                 std::function<void()> publish = {}) {
        const auto &world = *session.state();
        const int replies = change ? int(change->replies().size()) : 0;
        ViewList::Model model{
            replies, false, false, [](int) { return false; },
            [&](int row, std::string_view field) -> std::optional<CatalogSelection> {
                if (!row && field == "player")
                    return CatalogSelection{{world.profile.registration.name, "en", false}, {}, {}};
                if (!row || field != "reply" || !change) throw std::runtime_error("Invalid Contact field");
                return formatSessionTextSelection(source.content, source.locale, change->replies().at(row - 1));
            }, {},
            {std::string(missionContactName(eligibility)), std::move(question),
             change ? std::string(missionContactName(change->outcome())) : std::string{}}};
        model.layout = ViewList::Layout::Form;
        model.queue = phase;
        model.accept = std::move(publish);
        view->compose(page, world.route.back(), model, now);
    }
};

MissionContactPage::MissionContactPage(SDL_Renderer &renderer, ViewSource source, ButtonManager &buttons,
        MessageBox &messages, GameSession &session, std::uint32_t id, MissionContactOutcome eligibility, std::uint32_t now)
    : _state(std::make_shared<State>(renderer, source, buttons, messages, session, id, eligibility, now)) {
    const std::weak_ptr<State> weak = _state;
    _state->view = std::make_unique<ViewList>(renderer, source, buttons, messages, std::string(target),
        [weak](const auto &action, int) {
            if (auto owner = weak.lock()) owner->dispatch(action);
        }, [weak](Button &button) {
            if (auto owner = weak.lock(); owner && owner->interactive())
                owner->buttons.hover(owner->buttons.get(button.id()), owner->now);
        });
    _state->compose(ViewList::Queue::Append);
}
MissionContactPage::~MissionContactPage() {
    if (_state->started && _state->bound()) _state->session.interruptMissionContact();
}
void MissionContactPage::start() noexcept {
    _state->epoch = _state->session.missionContactEpoch();
    _state->started = true;
}
void MissionContactPage::reload(ViewSource source, std::uint32_t now) {
    auto &s = *_state;
    if (!s.current()) throw std::logic_error("Stale Contact conversation");
    ButtonManager::Replacement controls(s.buttons, registrations());
    MissionContactPage next(s.renderer, source, s.buttons, s.messages, s.session, s.id, s.eligibility, now);
    // Transfer the open conversation without cancelling it in the retired page's destructor.
    s.started = false;
    _state.swap(next._state);
    start();
    controls.commit();
}
void MissionContactPage::setEventTime(std::uint32_t now) noexcept { _state->now = now; }
std::vector<std::shared_ptr<Button>> MissionContactPage::registrations() const { return _state->view->registrations(); }
std::optional<MissionContactQuestion> MissionContactPage::takeQuestionRequest() {
    auto request = std::exchange(_state->request, {});
    return _state->interactive() ? request : std::nullopt;
}
std::optional<std::string> MissionContactPage::takeError() { return std::exchange(_state->error, {}); }
bool MissionContactPage::animating() const {
    return !_state->failed && (_state->view->animating() || _state->view->queued());
}
bool MissionContactPage::answer(MissionContactQuestion question, SessionContactChange &change,
                                const std::function<void()> &publish) {
    auto &s = *_state;
    if (!s.interactive()) return false;
    if (change.outcome() == MissionContactOutcome::Agreed || change.outcome() == MissionContactOutcome::Refused) {
        const auto next = s.command("", std::string(missionContactName(change.outcome())));
        if (next.name != "board" || !next.argument.empty()) throw std::runtime_error("Expected a return to the board");
        return true;
    }
    s.compose(ViewList::Queue::Append, std::string(missionQuestionName(question)), &change, publish);
    s.epoch = s.session.missionContactEpoch();
    return false;
}
void MissionContactPage::update(std::uint32_t now) {
    auto &s = *_state;
    s.now = now;
    if (s.failed || !s.current()) return;
    try {
        if (s.view->queued() && !s.view->animating()) s.compose(ViewList::Queue::Advance);
        else s.view->update(now);
    } catch (const std::exception &why) {
        s.error = why.what();
        s.failed = true;
    }
}
void MissionContactPage::draw() { _state->view->draw(); }
} // namespace HackerElite
