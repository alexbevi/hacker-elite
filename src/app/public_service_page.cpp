// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/public_service_page.h"
#include "app/view_list.h"
#include "content/view_action.h"
#include "game/high_security.h"
#include "ui/button_background.h"
#include "ui/caption_reveal.h"
#include "ui/image_texture.h"
#include "ui/remote_text.h"
#include <algorithm>
#include <array>
#include <map>
#include <ranges>
#include <set>
#include <utility>

namespace HackerElite {
namespace {
void check(bool value) { if (!value) throw std::runtime_error(SDL_GetError()); }
RemoteText positioned(RemoteText value, SDL_Rect bounds) {
    const int dx=bounds.x-value.bounds.x,dy=bounds.y-value.bounds.y;
    value.bounds=bounds;
    if (value.shaped) {
        value.shaped->bounds.x+=dx;value.shaped->bounds.y+=dy;
        if (value.shaped->baseline) *value.shaped->baseline+=dy;
    }
    return value;
}
}
std::optional<PublicServiceKind> publicServiceKind(const SessionState &state,std::string_view address) {
    const auto *host = state.findHost(address);
    if (!host) return {};
    if (state.findFinancialBank(address))
        return PublicServiceKind::Bank;
    if (state.initializedWorld) {
        const auto role=state.initializedWorld->role(address);
        if (role==InitializedComputerRole::InterNic) return PublicServiceKind::InterNic;
        if (role==InitializedComputerRole::StockMarket) return PublicServiceKind::StockMarket;
        if (role==InitializedComputerRole::Introversion) return PublicServiceKind::Introversion;
        if (role==InitializedComputerRole::Protovision) return PublicServiceKind::Protovision;
        if (role && isFixedNoticeRole(*role)) return PublicServiceKind::FixedNotice;
        if (role == InitializedComputerRole::PlayerBank)
            return PublicServiceKind::Bank;
        if (role) return {};
    } else {
        if (address=="458.615.48.651") return PublicServiceKind::InterNic;
        if (address == state.account.bank)
            return PublicServiceKind::Bank;
    }
    if (const auto *computer = state.computerAt(address)) {
        if (computer->siteNotice) return PublicServiceKind::FixedNotice;
        if (computer->layout == ComputerLayout::PlotPersonal) return PublicServiceKind::PlotPersonal;
        if (host->targetable == false && computer->security.type == 0 && !computer->layout &&
            computer->name == "Andromeda Access Terminal" && computer->company == "ARC")
            return PublicServiceKind::Andromeda;
        if (computer->layout == ComputerLayout::LanRouter && computer->security.type == 0x40)
            return PublicServiceKind::LanRouter;
        if (computer->layout == ComputerLayout::AccessTerminal)
            return PublicServiceKind::AccessTerminal;
        if (computer->security.type == 1 && state.companyWorld &&
            std::ranges::find(state.companyWorld->companies, computer->company, &SessionCompany::name) !=
                state.companyWorld->companies.end())
            return PublicServiceKind::Company;
    }
    return {};
}
std::span<const std::string_view> PublicServicePage::topics(PublicServiceKind kind) {
    static constexpr std::array<std::string_view, 6> studio{"overview", "review", "field-teams", "network", "multiplayer", "other"};
    static constexpr std::array<std::string_view, 2> games{"briefing", "hints"};
    static constexpr std::array<std::string_view, 3> andromeda{"charter", "directory", "support"};
    static constexpr std::array<std::string_view, 2> personal{"files", "mail"};
    if (kind == PublicServiceKind::Introversion) return studio;
    if (kind == PublicServiceKind::Protovision) return games;
    if (kind == PublicServiceKind::Andromeda) return andromeda;
    if (kind == PublicServiceKind::PlotPersonal) return personal;
    return {};
}
RemoteOperation PublicServicePage::topicOperation(PublicServiceKind kind) {
    if (kind == PublicServiceKind::Introversion) return RemoteOperation::BrowseProjectNotes;
    if (kind == PublicServiceKind::Protovision) return RemoteOperation::BrowseGames;
    if (kind == PublicServiceKind::PlotPersonal) return RemoteOperation::BrowsePersonalComputer;
    throw std::logic_error("Service has no topics");
}
struct PublicServicePage::State {
    static constexpr std::uint32_t briefingDuration = 5000, pulseDuration = 1200;
    struct Simulation {
        static constexpr std::array<SDL_Point, 8> positions{{
            {192, 260}, {390, 226}, {650, 226}, {808, 260},
            {192, 460}, {390, 500}, {650, 500}, {808, 460}
        }};
        struct Pulse {
            std::size_t node;
            std::uint32_t startedAt;
        };
        std::vector<Pulse> pulses;
        std::size_t pendingSounds = 0;
        std::array<std::shared_ptr<Button>, positions.size()> nodes;
        std::shared_ptr<Button> close;
    };
    struct SimulationLauncher {
        CatalogSelection caption;
        RemoteText text;
        std::shared_ptr<Button> button;
        CaptionReveal reveal;
    };
    struct Source final : HighSecurityPresentation {
        std::weak_ptr<State> owner;
        explicit Source(std::weak_ptr<State> state):owner(std::move(state)){}
        bool active() const noexcept override {const auto s=owner.lock();return s && s->live();}
    };
    struct LanView {
        static constexpr SDL_Rect hiddenBounds{-100, -100, 0, 0};
        static constexpr SDL_Rect mapArea{54, 125, 403, 243};
        static constexpr SDL_Rect detailArea{54, 389, 403, 30};
        static constexpr SDL_Rect overviewPanel{48, 75, 415, 386};
        static constexpr int nodeWidth = 85, nodeHeight = 27, panStep = 100;
        enum Command { Title, Back, Reset, Connect, Scale, PanLeft, PanRight, PanUp, PanDown, CommandCount };

        struct NodeControl {
            LanNode *node; // Borrowed from this view's captured topology.
            RemoteText known, unknown, preview;
            CatalogSelection description;
            std::shared_ptr<Button> button;
            std::optional<std::array<RemoteText, 3>> bridgeLabels;

            const RemoteText *bridgeLabel(const std::optional<LanIsolationBridge> &bridge) const {
                if (!bridge || !bridgeLabels) return nullptr;
                const bool first = bridge->locks[0] == node->id;
                const bool second = bridge->locks[1] == node->id;
                if (!first && !second) return nullptr;
                return &(*bridgeLabels)[first && second ? 2 : first ? 0 : 1];
            }
        };
        LanView(LanTopology captured, std::uint32_t entry)
            : topology(std::move(captured)), root(entry), current(root), selected(root), inspected(root) {
            path.reserve(topology.nodes.size());
            path.push_back(root);
        }
        LanTopology topology;
        std::uint32_t root, current, selected, inspected;
        std::vector<std::uint32_t> path;
        bool open = false, parked = false, fullSize = false;
        SDL_Point center{}, minimum{}, maximum{};
        std::vector<NodeControl> nodes;
        std::array<std::pair<RemoteText, std::shared_ptr<Button>>, CommandCount> commands{};
        RemoteText fitMap;
        struct Preview {
            CaptionReveal reveal;
            CatalogSelection description;
            std::optional<RemoteText> visible;
        };
        std::optional<Preview> preview;
        std::shared_ptr<Button> detailLabel;
        RemoteText guardedSubtitle{};
        RemoteText pursuitAlert, pursuitFollowing, pursuitCaught;
        std::shared_ptr<Button> pursuitLabel;
        std::optional<RemoteText> mainServerOk, logServerOk;
        std::shared_ptr<Button> overlay, previewLabel, mainServerGate, logServerGate, modemGate, terminalGate;
        struct RetainedPage {
            std::uint32_t node;
            bool passwordPending, accepted;
        };
        std::optional<RetainedPage> retainedPage;
        struct NodeStatusPage {
            CatalogSelection entry, accepted;
            RemoteText subtitle, acknowledge, visibleBody;
            std::optional<CaptionReveal> reveal;
        };
        std::optional<NodeStatusPage> terminal, authentication;
        std::map<std::uint32_t, NodeStatusPage> informationalNodes;
        std::map<std::uint32_t, CatalogSelection> terminalBodies;
        std::shared_ptr<Button> authenticationGate;
        struct RadioPage {
            RemoteText subtitle, body, frequency;
            std::array<RemoteText, 3> status;
            std::vector<std::pair<RemoteText, std::shared_ptr<Button>>> commands;
            std::shared_ptr<Button> readout, statusLabel;
            std::vector<std::uint32_t> signalDeadlines;
            std::size_t signalStep = 0;
            enum Status { Ready, Testing, Miss } current = Ready;
        };
        std::optional<RadioPage> transmitter;
        using LockCommands = std::array<std::pair<RemoteText, std::shared_ptr<Button>>, 2>;
        LockCommands lockCommands;
        struct BridgePage {
            RemoteText subtitle, body;
            LockCommands commands;
        };
        std::optional<BridgePage> bridge;
        std::optional<RemoteText> guarded, openPassword;
        unsigned visibility(const LanNode &node) const { return node.id == root ? 2 : node.visibility; }
        bool inPath(std::uint32_t id) const { return std::ranges::find(path, id) != path.end(); }
        void select(const LanNode &node) {
            const auto level = visibility(node);
            if (level == 0) return;
            inspected = node.id;
            if (level == 1) return;
            selected = node.id;
            if (inPath(selected)) return;
            const auto tail = path.back();
            if (std::ranges::any_of(topology.links, [&](const LanLink &link) {
                    return link.visibility == 3 && ((link.from == tail && link.to == selected) ||
                                                    (link.to == tail && link.from == selected));
                })) path.push_back(selected);
        }
        bool canConnect() const { return selected != current && inPath(selected); }
        void centerOnCurrent() {
            const auto &node = *topology.find(current);
            center = {node.x, node.y};
        }
        void pan(int x, int y) {
            center.x = static_cast<int>(std::clamp(std::int64_t{center.x} + x,
                                                    std::int64_t{minimum.x}, std::int64_t{maximum.x}));
            center.y = static_cast<int>(std::clamp(std::int64_t{center.y} + y,
                                                    std::int64_t{minimum.y}, std::int64_t{maximum.y}));
        }
        std::pair<std::int64_t, std::int64_t> nodePosition(const LanNode &node) const {
            return {mapArea.x + (mapArea.w - nodeWidth) / 2 + (std::int64_t{node.x} - center.x),
                    mapArea.y + (mapArea.h - nodeHeight) / 2 + (std::int64_t{node.y} - center.y)};
        }
        SDL_Rect nodeBounds(const NodeControl &control) const {
            if (!fullSize) return control.known.bounds;
            const auto [x, y] = nodePosition(*control.node);
            if (x <= mapArea.x - nodeWidth || x >= mapArea.x + mapArea.w ||
                y <= mapArea.y - nodeHeight || y >= mapArea.y + mapArea.h) return {};
            return {static_cast<int>(x), static_cast<int>(y), nodeWidth, nodeHeight};
        }
        void updatePreview(const IcuData &data, const FontSet &fonts, std::uint32_t now, bool reference);
        void draw(SDL_Renderer &renderer, ButtonBackgrounds &backgrounds, RemoteTextPainter &painter,
                  const ButtonManager &buttons, std::optional<std::uint32_t> administratorNode,
                  const RemoteText *status) const;
        void reset() {
            current = selected = inspected = root;
            preview.reset();
            centerOnCurrent();
            path.resize(1);
            retainedPage.reset();
        }
    };
    const CatalogLoginData &shared;
    GameSession &session;
    SDL_Renderer &renderer;
    ButtonManager &buttons;
    PublicServerControls controls;
    RemoteTextPainter painter;
    ButtonBackgrounds backgrounds;
    std::weak_ptr<State> self;
    std::vector<std::string> route;
    std::optional<SessionInitializedWorld> roles;
    std::uint64_t revision,access=0;
    std::optional<std::uint64_t> lanEpoch;
    std::uint32_t now,startedAt;
    PublicServiceKind kind=PublicServiceKind::InterNic;
    bool started = false, failed = false, welcome = false, reference, customer = false;
    bool administration = false, passwordAvailable = false, bankAdministration = false, bankOpening = false;
    std::shared_ptr<HighSecurityPresentation> source;
    std::optional<AdministrationAccess> administrationAccess;
    std::optional<TopicAccess> topicAccess;
    std::optional<SimulationLauncher> launcher;
    std::optional<Simulation> simulation;
    std::optional<LanView> lan;
    std::string company;
    std::unique_ptr<ViewList> view;
    const ContentSet *views = nullptr;
    std::string page;
    bool dialUpEntry = false;
    std::vector<RemoteText> text;
    std::vector<std::shared_ptr<Button>> rows,icons;
    std::vector<std::pair<std::size_t, std::shared_ptr<Button>>> mailActions;
    std::optional<std::size_t> mailBodyIndex;
    std::vector<TextBoxLine> mailBodyLines;
    std::size_t mailBodyOffset = 0, mailPageSize = 0;
    std::array<std::unique_ptr<ImageTexture>,4> images;
    CatalogSelection body;
    std::optional<SessionComputer::SiteNotice> siteNotice;
    std::unique_ptr<CaptionReveal> reveal;
    std::optional<PublicServiceRequest> request;
    std::string_view requestedTopic;
    std::optional<std::uint32_t> requestedPersonalMessage;
    std::optional<std::string> error;
    State(SDL_Renderer &r,const CatalogLoginData &s,ButtonManager &b,MessageBox &m,GameSession &game,
          const SessionState &snapshot,std::uint32_t time,Entry entry,std::optional<AdministrationAccess> a,
          std::optional<TopicAccess> details)
        : shared(s),session(game),renderer(r),buttons(b),
          controls(s.data,s.content->catalogs(),s.assets->fonts,s.locale,s.localized,{&b,&m}),
          painter(r,s.assets->fonts,s.assets->theme),backgrounds(r,s.assets->theme),route(snapshot.route),
          roles(snapshot.initializedWorld),revision(game.revision()),now(time),startedAt(time),
          reference(!s.localized && s.locale=="en") {
        const auto target=publicServiceKind(snapshot,route.empty()?"":route.back());
        if (!snapshot.connected || route.size() < 2 || !target)
            throw std::logic_error("Public service page requires its prepared destination");
        kind=*target;welcome=kind!=PublicServiceKind::Bank && entry==Entry::Initial;
        if ((kind == PublicServiceKind::Company || kind == PublicServiceKind::LanRouter ||
             staticNotice()) && !welcome)
            throw std::logic_error("Entry-only service requires its initial screen");
        administration=entry==Entry::Administration;administrationAccess=std::move(a);
        if(administration && !administrationAccess)
            throw std::logic_error("Public administration requires prepared access");
        const auto *computer=snapshot.computerAt(route.back());
        if (computer && computer->siteNotice) siteNotice = computer->siteNotice;
        const auto siteTopics = topics(kind);
        if (kind == PublicServiceKind::FixedNotice || !siteTopics.empty()) reference = false;
        topicAccess = std::move(details);
        if (topicAccess && topicAccess->personalMessage && !personalMailPage())
            throw std::logic_error("Personal message requires its Mail settings page");
        if (topicAccess && (kind == PublicServiceKind::Andromeda ? topicAccess->principal || !topicAccess->topicsPermitted
                                                               : !topicAccess->principal))
            throw std::logic_error("Topic authority does not belong to this service");
        if (!siteTopics.empty() &&
            (entry == Entry::Administration || topicAccess.has_value() == welcome ||
             ((kind == PublicServiceKind::Protovision || kind == PublicServiceKind::PlotPersonal) && welcome) ||
             (topicAccess && !topicAccess->topic.empty() && (!topicAccess->topicsPermitted ||
               (!simulationPage() && std::ranges::find(siteTopics, topicAccess->topic) == siteTopics.end())))))
            throw std::logic_error("Site requires its authorized menu or topic");
        passwordAvailable=kind==PublicServiceKind::InterNic && roles && computer && computer->passwordChallenge &&
            !computer->highSecurity && roles->role(computer->address)==InitializedComputerRole::InterNic;
        if (kind == PublicServiceKind::LanRouter) {
            company=computer->company;
            const auto *location = snapshot.findHost(route.back());
            dialUpEntry = location->lanDialUp.has_value();
            if (computer->lanTopology && std::ranges::find(snapshot.gateway.upgrades, "HUD_LANView") !=
                snapshot.gateway.upgrades.end()) {
                lan.emplace(*computer->lanTopology, dialUpEntry ? location->lanDialUp->node : computer->lanTopology->entry().id);
            }
        } else if (kind == PublicServiceKind::AccessTerminal || kind == PublicServiceKind::PlotPersonal) {
            company = computer->company;
        } else if (kind == PublicServiceKind::Bank) {
            bankAdministration=hasBankAdministration(snapshot,route.back());
            if(administration && !bankAdministration)throw std::logic_error("Bank administration requires its captured parent");
            customer = snapshot.findFinancialBank(route.back()) != nullptr;
            bankOpening = snapshot.canAddPlayerBankAccount(route.back()) &&
                (entry == Entry::Initial || game.canOpenBankAccount());
            const auto *computer=snapshot.computerAt(route.back());
            company=computer?computer->company:formatSessionText(*s.content,s.locale,snapshot.findHost(route.back())->owner);
        }
    }
    const auto &registrations() const {
        return view ? view->registrations() : controls.registrations();
    }
    bool registered() const {
        return std::ranges::all_of(registrations(), [&](const auto &b){return buttons.contains(b);});
    }
    bool current() const {
        const auto *state=session.state();
        if (!(state && state->bootComplete && session.revision() == revision && state->connected &&
               (lan ? lanEpoch && session.lanConnectionEpoch() == lanEpoch : session.remoteAccessEpoch() == access) &&
               state->route == route &&
               state->initializedWorld == roles && publicServiceKind(*state, route.back()) == kind)) return false;
        if (!administration && (!topicAccess || !topicAccess->principal)) return true;
        const auto *principal=session.remotePrincipal();
        return principal && *principal == (topicAccess ? *topicAccess->principal : administrationAccess->principal);
    }
    bool live() const { return started && !failed && registered() && current(); }
    bool staticNotice() const {
        return kind == PublicServiceKind::AccessTerminal || kind == PublicServiceKind::FixedNotice;
    }
    bool simulationPage() const {
        return kind == PublicServiceKind::Protovision && topicAccess && topicAccess->topic == "simulation";
    }
    bool topicPage() const { return topicAccess && !topicAccess->topic.empty() && !simulationPage(); }
    bool personalMailPage() const { return kind == PublicServiceKind::PlotPersonal && topicAccess && topicAccess->topic == "mail"; }
    bool pendingPersonalMail(const SessionPersonalMail &message) const {
        const auto &rows = topicAccess->personalMailRows;
        return message.computer == route.back() && message.pending() &&
               (!rows || std::ranges::find(*rows, message.id) != rows->end());
    }
    bool personalMailNeedsRefresh() const {
        auto pending = session.state()->personalMail |
            std::views::filter([&](const auto &message) { return pendingPersonalMail(message); }) |
            std::views::transform(&SessionPersonalMail::id);
        if (topicAccess->personalMessage)
            return std::ranges::find(pending, *topicAccess->personalMessage) == pending.end();
        return !std::ranges::equal(pending, *topicAccess->personalMailRows);
    }
    bool messagePage() const { return welcome || topicPage(); }
    PublicServiceRequest messageAction() const {
        if (personalMailPage() && topicAccess->personalMessage) return PublicServiceRequest::BackToPersonalMail;
        if (kind == PublicServiceKind::Introversion && welcome) return PublicServiceRequest::Password;
        return PublicServiceRequest::Menu;
    }
    std::string_view siteKey() const {
        if (kind == PublicServiceKind::Andromeda) return "andromeda";
        if (kind == PublicServiceKind::PlotPersonal) return "plot-personal";
        return initializedComputerRoleName(*roles->role(route.back()));
    }
    CatalogSelection lookup(std::string_view key) const {
        if (siteNotice) {
            const auto *text = key == "title" ? &siteNotice->title : key == "welcome.subtitle" ? &siteNotice->subtitle :
                key == "welcome.body" ? &siteNotice->body : nullptr;
            if (!text) throw std::logic_error("Closed site has no additional pages");
            return formatSessionTextSelection(*shared.content, shared.locale, *text);
        }
        if (kind == PublicServiceKind::PlotPersonal && key == "title")
            return shared.content->catalogs().format(shared.locale, "hacker-elite:public-service.plot-personal.title", {{"owner", company}});
        if (kind == PublicServiceKind::FixedNotice || !topics(kind).empty()) {
            return shared.content->catalogs().lookup(shared.locale, "hacker-elite:public-service." +
                std::string(siteKey()) + "." + std::string(key));
        }
        const auto prefix=kind==PublicServiceKind::InterNic?"public-service.internic.":
            kind==PublicServiceKind::LanRouter?"public-service.lan-router.":
            kind==PublicServiceKind::AccessTerminal?"public-service.access-terminal.":
            kind==PublicServiceKind::StockMarket?"public-service.stock-market.":"public-service.bank.";
        const auto id=std::string("hacker-elite:")+prefix+std::string(key);
        if (kind != PublicServiceKind::InterNic && kind != PublicServiceKind::StockMarket && key == "title")
            return shared.content->catalogs().format(shared.locale,id,{{"company",company}});
        return shared.content->catalogs().lookup(shared.locale,id);
    }
    RemoteText prepare(std::string_view key,RemoteTextStyle style,SDL_Rect bounds) const {
        return prepareRemoteText(shared.data,shared.assets->fonts,lookup(key),style,bounds,reference);
    }
    std::shared_ptr<Button> label(std::string id,RemoteText value) {
        auto button=controls.add(std::move(id),value.bounds);button->caption=value.text;
        text.push_back(std::move(value));return button;
    }
    void pointerFeedback(const std::shared_ptr<Button> &button) {
        button->on(PointerAction::Down,[weak=self](Button &b){
            if(const auto s=weak.lock();s && s->live())s->buttons.press(s->buttons.get(b.id()));
        });
        button->on(PointerAction::Move,[weak=self](Button &b){
            if(const auto s=weak.lock();s && s->live())s->buttons.hover(s->buttons.get(b.id()),s->now);
        });
    }
    void action(const std::shared_ptr<Button> &button, PublicServiceRequest intent, std::string_view topic = {},
                std::optional<std::uint32_t> personalMessage = {}) {
        button->on(PointerAction::Up,[weak=self,intent,topic,personalMessage](Button &){
            if (const auto s=weak.lock();s && s->live() && !s->controls.messages().visible()) {
                s->request=intent;
                s->requestedTopic=topic;
                s->requestedPersonalMessage = personalMessage;
            }
        });
        pointerFeedback(button);
    }
    void pagePersonalMailBody(bool forward) {
        auto &lines = text[*mailBodyIndex].shaped->lines;
        const auto last = mailBodyLines.size() - mailPageSize;
        mailBodyOffset = forward ? std::min(last, mailBodyOffset + mailPageSize) :
            mailBodyOffset - std::min(mailBodyOffset, mailPageSize);
        const auto first = mailBodyLines.begin() + mailBodyOffset;
        lines.assign(first, first + mailPageSize);
    }
    void presentPersonalMail(const SessionState &snapshot) {
        std::vector<std::uint32_t> rows;
        for (const auto &message : snapshot.personalMail) {
            if (pendingPersonalMail(message)) rows.push_back(message.id);
        }
        topicAccess->personalMailRows = std::move(rows);
        const auto button = [&](std::string id, std::string_view key, SDL_Rect bounds) {
            const auto index = text.size();
            auto control = label(std::move(id), prepare(key, RemoteTextStyle::Button, bounds));
            mailActions.emplace_back(index, control);
            return control;
        };
        const auto command = [&](std::string id, std::string_view key, SDL_Rect bounds, PublicServiceRequest intent,
                                 std::optional<std::uint32_t> message = {}) {
            action(button(std::move(id), key, bounds), intent, {}, message);
        };
        const auto field = [&](std::string id, CatalogSelection caption, SDL_Rect bounds) {
            label(std::move(id), prepareRemoteText(shared.data, shared.assets->fonts,
                caption, RemoteTextStyle::ClippedBody, bounds, false));
        };
        const auto recipient = [&](const SessionPersonalMail &message) {
            return shared.content->catalogs().format(shared.locale, "hacker-elite:public-service.plot-personal.mail.recipient",
                {{"recipient", message.recipient}});
        };
        const auto subject = [&](const SessionPersonalMail &message) {
            return formatSessionTextSelection(*shared.content, shared.locale, message.subject);
        };
        if (topicAccess->personalMessage) {
            const auto id = *topicAccess->personalMessage;
            const auto message = std::ranges::find_if(snapshot.personalMail, [&](const auto &row) {
                return pendingPersonalMail(row) && row.id == id;
            });
            if (message == snapshot.personalMail.end()) throw std::logic_error("Personal message is no longer pending");
            field("personal-mail-recipient", recipient(*message), {57, 118, 380, 22});
            field("personal-mail-subject", subject(*message), {57, 143, 380, 23});
            field("personal-mail-body", formatSessionTextSelection(*shared.content, shared.locale, message->body),
                  {57, 174, 380, 177});
            auto &box = *text.back().shaped;
            const auto firstLineBottom = *box.baseline - box.bounds.y + box.below;
            mailPageSize = 1 + std::max(0, box.bounds.h - firstLineBottom) / box.lineHeight;
            if (box.lines.size() > mailPageSize) {
                mailBodyIndex = text.size() - 1;
                mailBodyLines = box.lines;
                box.lines.resize(mailPageSize);
                const auto pager = [&](std::string_view direction, int x, bool forward) {
                    auto control = button("personal-mail-page-" + std::string(direction),
                                          "mail.page-" + std::string(direction), {x, 365, 100, 27});
                    control->on(PointerAction::Up, [weak = self, forward](Button &) {
                        if (const auto s = weak.lock(); s && s->live() && !s->controls.messages().visible())
                            s->pagePersonalMailBody(forward);
                    });
                    pointerFeedback(control);
                };
                pager("up", 57, false);
                pager("down", 169, true);
            }
        } else {
            int y = 116;
            for (const auto &message : snapshot.personalMail) {
                if (!pendingPersonalMail(message)) continue;
                const auto suffix = std::to_string(message.id);
                field("personal-mail-subject " + suffix, subject(message), {57, y, 212, 23});
                field("personal-mail-recipient " + suffix, recipient(message), {57, y + 23, 212, 23});
                command("personal-mail-view " + suffix, "mail.view", {278, y + 8, 65, 27},
                        PublicServiceRequest::ViewPersonalMail, message.id);
                command("personal-mail-cancel " + suffix, "mail.cancel", {351, y + 8, 84, 27},
                        PublicServiceRequest::CancelPersonalMail, message.id);
                y += 58;
            }
        }
        command("messagescreen_click 1 " + route.back(), topicAccess->personalMessage ? "mail.back" : "topic.back",
                {288, 365, 134, 27}, messageAction());
    }
    CatalogSelection modemMessage(std::string_view number) const {
        return shared.content->catalogs().format(shared.locale, "hacker-elite:public-service.lan-router.modem.body",
            {{"number", std::string(number)}});
    }
    RemoteText lanStatus(CatalogSelection value, const LanNode *node, SDL_Rect bounds) const {
        auto style = RemoteTextStyle::Body;
        if (node && node->authoredNote) {
            value.message.text += "\n\n" + *node->authoredNote;
            style = RemoteTextStyle::ClippedBody;
            bounds.h = std::max(bounds.h, 200);
        }
        return prepareRemoteText(shared.data, shared.assets->fonts, value, style, bounds, reference);
    }
    void presentSimulation() {
        simulation.emplace();
        controls.add("protovision_simulation_panel", {0, 0, 1024, 768});
        label("protovision_simulation_title", prepare("simulation.title", RemoteTextStyle::Title, {64, 48, 896, 30}));
        label("protovision_simulation_instructions",
            prepare("simulation.instructions", RemoteTextStyle::Body, {64, 92, 896, 45}));
        for (std::size_t i = 0; i < Simulation::positions.size(); ++i) {
            const auto [x, y] = Simulation::positions[i];
            const SDL_Rect rect{x - 26, y - 18, 52, 36};
            const auto key = shared.content->catalogs().format(shared.locale, "hacker-elite:public-service.protovision.simulation.node",
                {{"node", std::string(1, static_cast<char>('A' + i))}});
            auto button = label("protovision_simulation_node " + std::to_string(i),
                prepareRemoteText(shared.data, shared.assets->fonts, key, RemoteTextStyle::Button, rect, false));
            pointerFeedback(button);
            button->on(PointerAction::Up, [weak=self, i](Button &) {
                const auto s = weak.lock();
                if (!s || !s->live() || !s->simulation || s->controls.messages().visible()) return;
                s->simulation->pulses.push_back({i, s->now});
                ++s->simulation->pendingSounds;
            });
            simulation->nodes[i] = std::move(button);
        }
        simulation->close = label("protovision_simulation_close",
            prepare("simulation.close", RemoteTextStyle::Button, {766, 634, 194, 36}));
        action(simulation->close, PublicServiceRequest::CloseSimulation);
    }
    void presentLauncher() {
        constexpr SDL_Rect bounds{56, 365, 180, 27};
        auto caption = lookup("simulation.open");
        (void)prepare("simulation.open", RemoteTextStyle::Button, bounds);
        auto empty = caption;
        empty.message.text.clear();
        auto button = controls.add("protovision_simulation_open", {-1, -1, 0, 0});
        action(button, PublicServiceRequest::OpenSimulation);
        launcher.emplace(SimulationLauncher{std::move(caption),
            prepareRemoteText(shared.data, shared.assets->fonts, empty, RemoteTextStyle::Button, bounds, false),
            std::move(button), CaptionReveal(shared.data)});
        launcher->reveal.start(launcher->caption.message.text, startedAt + briefingDuration, 1000);
    }
    void updateLauncher() {
        if (!launcher || !launcher->reveal.active() || now - startedAt < briefingDuration) return;
        auto &view = *launcher;
        view.reveal.update(now);
        if (view.reveal.text() == view.button->caption) return;
        auto visible = view.caption;
        visible.message.text = view.reveal.text();
        view.text = prepareRemoteText(shared.data, shared.assets->fonts, visible, RemoteTextStyle::Button, view.text.bounds, false);
        view.button->bounds = view.text.bounds;
        view.button->caption = view.text.text;
    }
    void drawSimulation() {
        check(SDL_SetRenderClipRect(&renderer, nullptr));
        check(SDL_SetRenderDrawColor(&renderer, 13, 21, 27, 255));
        check(SDL_RenderFillRect(&renderer, nullptr));
        const SDL_FRect panel{64, 153, 896, 439};
        check(SDL_SetRenderDrawColor(&renderer, 21, 36, 43, 255));
        check(SDL_RenderFillRect(&renderer, &panel));
        check(SDL_SetRenderDrawColor(&renderer, 43, 65, 71, 255));
        check(SDL_RenderRect(&renderer, &panel));
        for (float x = 120; x < 960; x += 56)
            check(SDL_RenderLine(&renderer, x, 154, x, 591));
        for (float y = 208; y < 592; y += 55)
            check(SDL_RenderLine(&renderer, 65, y, 959, y));
        check(SDL_SetRenderDrawColor(&renderer, 65, 113, 116, 255));
        for (const auto [x, y] : Simulation::positions)
            check(SDL_RenderLine(&renderer, 512, 370, static_cast<float>(x), static_cast<float>(y)));
        painter.draw(text[0]);
        painter.draw(text[1]);
        const auto paintButton = [&](const RemoteText &caption, const std::shared_ptr<Button> &button) {
            check(SDL_SetRenderClipRect(&renderer, &caption.bounds));
            backgrounds.button(caption.bounds, buttons.state(button));
            painter.draw(caption);
        };
        for (std::size_t i = 0; i < simulation->nodes.size(); ++i)
            paintButton(text[2 + i], simulation->nodes[i]);
        if (!simulation->pulses.empty()) {
            check(SDL_SetRenderClipRect(&renderer, nullptr));
            check(SDL_SetRenderDrawColor(&renderer, 114, 219, 176, 255));
            for (const auto &event : simulation->pulses) {
                const float scale = static_cast<float>(now - event.startedAt) / pulseDuration;
                const float width = 54 + scale * 65, height = 38 + scale * 65;
                const auto [x, y] = Simulation::positions[event.node];
                const SDL_FRect pulse{x - width / 2, y - height / 2, width, height};
                check(SDL_RenderRect(&renderer, &pulse));
            }
        }
        paintButton(text.back(), simulation->close);
    }
    std::string welcomeSite() const {
        if (!welcome) return {};
        if (kind == PublicServiceKind::Company) return "company";
        if (kind == PublicServiceKind::InterNic) return "internic";
        if (kind == PublicServiceKind::StockMarket) return "stock-market";
        return {};
    }
    void welcomeAction(const std::string &action) {
        if (!live() || controls.messages().visible() || request) return;
        try {
            const std::array<ScriptValue, 4> args{page, action, session.state()->speed > 0, welcomeSite()};
            const auto [next, command] = handleView(*views, welcomeTarget, args);
            if (!command) {
                if (!next.empty() && next != page) throw std::runtime_error("Unexpected public welcome state");
                return;
            }
            const bool contacts = kind == PublicServiceKind::Company;
            if (command->name != (contacts ? "contacts" : "menu") || !command->argument.empty())
                throw std::runtime_error("Invalid public welcome destination");
            request = contacts ? PublicServiceRequest::About : PublicServiceRequest::Menu;
        } catch (const std::exception &failure) {
            error = failure.what();
        }
    }
    void presentWelcome(const SessionState &snapshot, const ContentSet &content, const std::string &site) {
        views = &content;
        page = content.invokeView(welcomeTarget, "open", {}, {});
        if (page.empty() || page.size() > 256) throw std::runtime_error("Invalid public welcome state");
        view = std::make_unique<ViewList>(renderer, ViewSource(shared, content), buttons, controls.messages(),
            std::string(welcomeTarget), [weak = self](const std::string &action, int) {
                if (const auto owner = weak.lock()) owner->welcomeAction(action);
            });
        const auto *computer = kind == PublicServiceKind::Company ? snapshot.computerAt(route.back()) : nullptr;
        ViewList::Model form{0, false, false, {}, {}};
        form.layout = ViewList::Layout::Form;
        form.extra = {site, computer ? computer->company : "", computer ? computer->name : ""};
        view->compose(page, route.back(), form, now);
    }
    void present(const SessionState &snapshot, const ContentSet *selection) {
        if (const auto site = welcomeSite(); !site.empty()) {
            presentWelcome(snapshot, selection ? *selection : *shared.content, site);
            return;
        }
        if (simulationPage()) {
            presentSimulation();
            return;
        }
        if (kind == PublicServiceKind::LanRouter) {
            label("messagescreen_maintitle", prepare("title", RemoteTextStyle::Title, {54, 82, 410, 30}));
            label("messagescreen_subtitle", prepare(dialUpEntry && !lan ? "main-server.subtitle" : "subtitle",
                RemoteTextStyle::Subtitle, {54, 120, 410, 25}));
            const SDL_Rect bodyBounds{54, 163, 395, 100};
            const auto &topology = snapshot.computerAt(route.back())->lanTopology;
            const LanNode *entry = nullptr;
            if (!lan && topology) {
                const auto &location = *snapshot.findHost(route.back());
                entry = dialUpEntry ? topology->find(location.lanDialUp->node) : &topology->entry();
            }
            auto selection = dialUpEntry && !lan ? modemMessage(route.back()) : lookup("body");
            auto caption = lanStatus(selection, entry, bodyBounds);
            if (!lan) {
                body = std::move(selection);
                body.message.text = std::move(caption.text);
                reveal = std::make_unique<CaptionReveal>(shared.data);
                reveal->start(body.message.text, now, 2000);
                auto empty = body;
                empty.message.text.clear();
                caption = prepareRemoteText(shared.data, shared.assets->fonts, empty, caption.style,
                                            caption.bounds, reference);
            }
            label("messagescreen_message", std::move(caption));
            if (lan) presentLan(snapshot);
            return;
        }
        const auto topicKey = topicPage() ? "topic." + std::string(topicAccess->topic) : std::string{};
        label(messagePage()?"messagescreen_maintitle":"menuscreen_maintitle",prepare("title",RemoteTextStyle::Title,{80,60,350,25}));
        const auto subtitle = topicPage() ? topicKey + ".title" : welcome ? "welcome.subtitle" :
            administration ? "admin.subtitle" : "menu.subtitle";
        label(messagePage()?"messagescreen_subtitle":"menuscreen_subtitle",
            prepare(subtitle,RemoteTextStyle::Subtitle,{80,80,350,20}));
        if (personalMailPage()) {
            presentPersonalMail(snapshot);
            return;
        }
        if (messagePage()) {
            body=lookup(topicPage()?topicKey+".body":"welcome.body");
            (void)prepareRemoteText(shared.data,shared.assets->fonts,body,RemoteTextStyle::Body,{50,120,400,245},reference);
            auto empty=body;empty.message.text.clear();
            label("messagescreen_message",prepareRemoteText(shared.data,shared.assets->fonts,empty,RemoteTextStyle::Body,{50,120,400,245},reference));
            const bool briefing = topicPage() && kind == PublicServiceKind::Protovision && topicAccess->topic == "briefing";
            const auto duration = briefing ? briefingDuration : 2000;
            reveal=std::make_unique<CaptionReveal>(shared.data);reveal->start(body.message.text,now,duration);
            if (staticNotice()) return;
            const auto key = topicPage() ? "topic.back" : "welcome.ok";
            const SDL_Rect bounds{288, 365, 134, 27};
            auto button=label("messagescreen_click 1 "+route.back(),prepare(key,RemoteTextStyle::Button,bounds));
            button->tooltip=lookup(key).message.text;buttons.validateTooltip(button->tooltip);
            action(button,messageAction());
            if (briefing) presentLauncher();
            return;
        }
        if (topicAccess) {
            const auto site = siteKey();
            const auto siteTopics = topics(kind);
            for (std::size_t i = 0; i < siteTopics.size(); ++i) {
                const auto topic = siteTopics[i];
                const auto style = topicAccess->topicsPermitted ? RemoteTextStyle::MenuOption : RemoteTextStyle::DimmedMenuOption;
                auto row = label(std::string(site) + "_topic " + std::string(topic), prepare(
                    "topic." + std::string(topic) + ".title", style, {-310, 121 + 36 * int(i), 345, 27}));
                if (topicAccess->topicsPermitted) action(row, PublicServiceRequest::Topic, topic);
                rows.push_back(std::move(row));
            }
            return;
        }
        const std::array paths{"menuscreenoption.tif","menuscreenoption_h.tif","menuscreenoption_c.tif"};
        for (unsigned i = 0; i < paths.size(); ++i) {
            auto image = decodeTiff(shared.resources->read("graphics/" + std::string(paths[i])), paths[i]);
            image.setAlpha(.85f);
            images[i] = std::make_unique<ImageTexture>(renderer, image);
            if (i == 0 && administration && !administrationAccess->logsPermitted) {
                image.setAlpha(.5f);
                images[3] = std::make_unique<ImageTexture>(renderer, image);
            }
        }
        controls.add("menuscreeninterface",{0,0,0,0});
        const bool stockMarket = kind == PublicServiceKind::StockMarket;
        const unsigned count=administration?(kind==PublicServiceKind::Bank?3:2):stockMarket?3:kind==PublicServiceKind::InterNic?2:4;
        for (unsigned i=0;i<count;++i) {
            const bool bankAdmin=administration && kind==PublicServiceKind::Bank;
            const auto next=administration?(bankAdmin?std::array{17,18,0}[i]:std::array{5,1}[i]):stockMarket?std::array{4,2,0}[i]:kind==PublicServiceKind::InterNic?std::array{2,3}[i]:std::array{1,4,2,6}[i];
            const auto key=administration?std::string("admin.")+(bankAdmin?std::array{"accounts","logs","exit"}[i]:std::array{"logs","exit"}[i]):std::string("menu.")+(stockMarket?std::array{"login","register","information"}[i]:kind==PublicServiceKind::InterNic?std::array{"browse","admin"}[i]:
                std::array{"about","create","manage","admin"}[i]);
            const bool logs=administration && i==(bankAdmin?1U:0U);
            const bool records=bankAdmin && i==0;
            const bool permitted=logs ? administrationAccess->logsPermitted : records ? administrationAccess->recordsPermitted : true;
            const auto suffix=std::to_string(i)+" "+std::to_string(next)+" "+route.back();
            auto icon=controls.add("menuscreenimage "+suffix,{-350,120+30*int(i),16,16});
            auto row=label("menuscreentext "+suffix,prepare(key+".label",permitted?RemoteTextStyle::MenuOption:RemoteTextStyle::DimmedMenuOption,{-300,115+30*int(i),300,32}));
            const auto tooltip=lookup(key+".tooltip").message.text;buttons.validateTooltip(tooltip);icon->tooltip=row->tooltip=tooltip;
            const auto intent = administration ? (logs?PublicServiceRequest::Logs:records?PublicServiceRequest::Records:PublicServiceRequest::Menu)
                                  : stockMarket ? std::array{PublicServiceRequest::StockLogin, PublicServiceRequest::StockRegister,
                                                           PublicServiceRequest::StockInformation}[i]
                                  : kind == PublicServiceKind::InterNic && i == 0 ? PublicServiceRequest::Browse
                                  : kind == PublicServiceKind::Bank && i == 0 ? PublicServiceRequest::About
                                  : kind == PublicServiceKind::Bank && i == 1 && bankOpening
                                    ? PublicServiceRequest::BankOpen
                                  : passwordAvailable && i==1 ? PublicServiceRequest::Password
                                  : kind == PublicServiceKind::Bank && i == 2 && customer
                                    ? PublicServiceRequest::Manage
                                  : kind == PublicServiceKind::Bank && i==3 && bankAdministration?PublicServiceRequest::Administration
                                    : PublicServiceRequest::Unavailable;
            if(permitted){action(icon, intent);action(row, intent);}
            icons.push_back(std::move(icon));rows.push_back(std::move(row));
        }
    }
    template<class F> void lanAction(const std::shared_ptr<Button> &button, F operation) {
        button->on(PointerAction::Down, [weak = self](Button &control) {
            if (const auto s = weak.lock(); s && s->live() && !s->controls.messages().visible())
                s->buttons.press(s->buttons.get(control.id()));
        });
        button->on(PointerAction::Up, [weak = self, operation](Button &control) {
            if (const auto s = weak.lock(); s && !SDL_RectsEqual(&control.bounds, &LanView::hiddenBounds) &&
                s->live() && !s->controls.messages().visible()) {
                try { operation(*s); }
                catch (...) { s->error = "LAN view action failed"; }
            }
        });
    }
    bool atAuthentication() const {
        return lan && lan->topology.find(lan->current)->kind == LanNodeKind::Authentication;
    }
    bool atBridge() const {
        return lan && lan->topology.find(lan->current)->kind == LanNodeKind::IsolationBridge;
    }
    bool showsBridge() const {
        return lan && displayedLanNode().kind == LanNodeKind::IsolationBridge;
    }
    bool showsRadioTransmitter() const {
        return lan && displayedLanNode().kind == LanNodeKind::RadioTransmitter;
    }
    bool lockControlsAvailable() const {
        return started && atAuthentication() && session.canOperateLanLocks();
    }
    bool showsLockCommands() const {
        return lan && displayedLanNode().kind == LanNodeKind::Authentication && nodeStatusAccepted();
    }
    const RemoteText *lanPursuitStatus() const {
        if (!lan->open) return nullptr;
        switch (session.lanPursuit().phase) {
        case LanPursuitPhase::Dormant: return nullptr;
        case LanPursuitPhase::Alert: return &lan->pursuitAlert;
        case LanPursuitPhase::Following: return &lan->pursuitFollowing;
        case LanPursuitPhase::Caught: return &lan->pursuitCaught;
        }
        return nullptr;
    }
    void syncLanPursuitLabel() {
        auto &label = *lan->pursuitLabel;
        const auto *status = lanPursuitStatus();
        label.bounds = status ? status->bounds : LanView::hiddenBounds;
        if (status) label.caption = status->text;
        else label.caption.clear();
    }
    void setLanControls() {
        constexpr auto hidden = LanView::hiddenBounds;
        constexpr std::array names{"messagescreen_maintitle", "messagescreen_subtitle", "messagescreen_message"};
        const bool showRemotePage = !lan->open && !lan->parked;
        const auto displayedKind = displayedLanNode().kind;
        for (std::size_t i = 0; i < names.size(); ++i)
            buttons.get(names[i])->bounds = lan->parked ? hidden : text[i].bounds;
        if (lan->modemGate)
            lan->modemGate->bounds = !lan->open && !lan->parked && modemPasswordPending()
                ? lan->openPassword->bounds : hidden;
        if (lan->terminalGate)
            lan->terminalGate->bounds = !lan->open && !lan->parked && terminalPasswordPending()
                ? lan->terminal->acknowledge.bounds : hidden;
        if (lan->authenticationGate) {
            const bool showCommands = showRemotePage && showsLockCommands();
            lan->authenticationGate->bounds = showRemotePage && displayedKind == LanNodeKind::Authentication && !showCommands
                ? lan->authentication->acknowledge.bounds : hidden;
            for (const auto &[text, button] : lan->lockCommands)
                button->bounds = showCommands ? text.bounds : hidden;
        }
        if (lan->bridge) {
            const bool visible = !lan->open && !lan->parked && showsBridge();
            for (const auto &[text, button] : lan->bridge->commands) button->bounds = visible ? text.bounds : hidden;
        }
        if (lan->transmitter) {
            const auto &radio = *lan->transmitter;
            const bool visible = !lan->open && !lan->parked && showsRadioTransmitter();
            for (const auto &[caption, button] : radio.commands) button->bounds = visible ? caption.bounds : hidden;
            radio.readout->bounds = visible ? radio.frequency.bounds : hidden;
            radio.statusLabel->bounds = visible ? radio.status[radio.current].bounds : hidden;
        }
        if (lan->mainServerGate)
            lan->mainServerGate->bounds = showRemotePage && displayedKind == LanNodeKind::MainServer
                ? lan->mainServerOk->bounds : hidden;
        if (lan->logServerGate)
            lan->logServerGate->bounds = showRemotePage && displayedKind == LanNodeKind::LogServer
                ? lan->logServerOk->bounds : hidden;
        auto panel = LanView::overviewPanel;
        if (lan->fullSize) panel.h += 31;
        lan->overlay->bounds = lan->open ? panel : hidden;
        if (lan->open) buttons.bringToFront(lan->overlay->id());
        syncLanPursuitLabel();
        lan->previewLabel->bounds = hidden;
        lan->previewLabel->caption.clear();
        const CatalogSelection *description = nullptr;
        const auto &bridge = lan->topology.find(lan->inspected)->isolationBridge;
        for (const auto &node : lan->nodes) {
            const auto level = lan->visibility(*node.node);
            const bool visible = lan->open && level;
            auto bounds = visible ? lan->nodeBounds(node) : hidden;
            bool hittable = visible;
            if (visible && lan->fullSize) {
                SDL_Rect clipped;
                hittable = SDL_GetRectIntersection(&bounds, &LanView::mapArea, &clipped);
                // ButtonManager treats the last pixel as inclusive, even for a one-pixel hit area.
                if (hittable) bounds = {clipped.x, clipped.y, clipped.w - 1, clipped.h - 1};
            }
            node.button->bounds = hittable ? bounds : hidden;
            const auto *role = visible ? node.bridgeLabel(bridge) : nullptr;
            node.button->caption = role ? role->text : level == 2 ? node.known.text : level == 1 ? node.unknown.text : "";
            if (!visible) continue;
            if (hittable) buttons.bringToFront(node.button->id());
            if (node.node->id == lan->inspected) {
                lan->previewLabel->bounds = node.preview.bounds;
                lan->previewLabel->caption = node.preview.text;
                description = &node.description;
            }
        }
        if (!description) lan->preview.reset();
        if (description && !lan->preview) {
            LanView::Preview preview{CaptionReveal(shared.data), *description, {}};
            preview.reveal.start(description->message.text, now, 2000);
            lan->preview.emplace(std::move(preview));
        }
        lan->detailLabel->bounds = description ? LanView::detailArea : hidden;
        if (!lan->preview || !lan->preview->visible) lan->detailLabel->caption.clear();
        for (unsigned i = 0; i < lan->commands.size(); ++i) {
            const auto &[caption, button] = lan->commands[i];
            const bool available = i == LanView::Title || i == LanView::Scale ||
                ((i == LanView::Back || i == LanView::Reset) && lan->path.size() > 1) ||
                (i == LanView::Connect && lan->selected != lan->current) ||
                (i >= LanView::PanLeft && lan->fullSize);
            button->bounds = lan->open && available ? caption.bounds : hidden;
            if (lan->open && available) buttons.bringToFront(button->id());
        }
        auto &[scaleCaption, scaleButton] = lan->commands[LanView::Scale];
        scaleButton->caption = lan->fullSize ? lan->fitMap.text : scaleCaption.text;
    }
    void refreshLan() {
        if (!lan) return;
        syncLanPursuitLabel();
        const auto *computer = session.state()->computerAt(route.back());
        if (!computer || !computer->lanTopology) return;
        if (computer->lanTopology->links.size() == lan->topology.links.size()) {
            for (std::size_t i = 0; i < lan->topology.links.size(); ++i)
                lan->topology.links[i].visibility = computer->lanTopology->links[i].visibility;
        }
        bool changed = false;
        for (auto &control : lan->nodes) {
            const auto *saved = computer->lanTopology->find(control.node->id);
            if (!saved || saved->visibility == control.node->visibility) continue;
            control.node->visibility = saved->visibility;
            changed = true;
        }
        if (changed) setLanControls();
    }
    bool modemPasswordPending() const {
        const auto *node = started ? session.lanPasswordNode() : nullptr;
        return node && node->kind == LanNodeKind::Modem;
    }
    bool terminalPasswordPending() const {
        const auto *node = started ? session.lanPasswordNode() : nullptr;
        return node && node->kind == LanNodeKind::Terminal;
    }
    const LanNode &displayedLanNode() const {
        const auto id = lan->retainedPage ? lan->retainedPage->node : lan->current;
        return *lan->topology.find(id);
    }
    bool displayedLanPasswordPending() const {
        return lan->retainedPage ? lan->retainedPage->passwordPending :
            modemPasswordPending() || terminalPasswordPending();
    }
    const RemoteText &lanSubtitle() const {
        const auto &node = displayedLanNode();
        const auto kind = node.kind;
        if (kind == LanNodeKind::Terminal)
            return displayedLanPasswordPending() ? lan->guardedSubtitle : lan->terminal->subtitle;
        if (kind == LanNodeKind::Authentication)
            return nodeStatusAccepted() ? lan->authentication->subtitle : lan->guardedSubtitle;
        if (kind == LanNodeKind::IsolationBridge) return lan->bridge->subtitle;
        if (kind == LanNodeKind::RadioTransmitter) return lan->transmitter->subtitle;
        if (const auto status = lan->informationalNodes.find(node.id); status != lan->informationalNodes.end())
            return status->second.subtitle;
        if (kind == LanNodeKind::Modem) return lan->guardedSubtitle;
        return text[1];
    }
    const RemoteText &lanBody() const {
        const auto &node = displayedLanNode();
        switch (node.kind) {
        case LanNodeKind::Terminal: return lan->terminal->visibleBody;
        case LanNodeKind::Authentication: return lan->authentication->visibleBody;
        case LanNodeKind::IsolationBridge: return lan->bridge->body;
        case LanNodeKind::RadioTransmitter: return lan->transmitter->body;
        case LanNodeKind::Modem:
            if (displayedLanPasswordPending()) return *lan->guarded;
            [[fallthrough]];
        case LanNodeKind::MainServer:
        case LanNodeKind::LogServer:
        case LanNodeKind::Router:
        case LanNodeKind::Hub:
        case LanNodeKind::Lock:
        case LanNodeKind::RadioReceiver:
        case LanNodeKind::FaxPrinter:
        case LanNodeKind::SessionKeyServer: return lan->informationalNodes.at(node.id).visibleBody;
        case LanNodeKind::FileServer: break;
        }
        throw std::logic_error("Unknown LAN node");
    }
    RemoteText statusText(const CatalogSelection &selection, bool authoredNote = false,
                          SDL_Rect bounds = {54, 163, 395, 200}) const {
        const auto style = authoredNote ? RemoteTextStyle::ClippedBody : RemoteTextStyle::Body;
        return prepareRemoteText(shared.data, shared.assets->fonts, selection, style, bounds, reference);
    }
    const LanView::NodeStatusPage *nodeStatusPage() const {
        if (!lan) return nullptr;
        const auto &node = displayedLanNode();
        if (node.kind == LanNodeKind::Modem && displayedLanPasswordPending()) return nullptr;
        if (node.kind == LanNodeKind::Authentication) return &*lan->authentication;
        if (const auto status = lan->informationalNodes.find(node.id); status != lan->informationalNodes.end())
            return &status->second;
        return node.kind == LanNodeKind::Terminal ? &*lan->terminal : nullptr;
    }
    LanView::NodeStatusPage *nodeStatusPage() {
        return const_cast<LanView::NodeStatusPage *>(std::as_const(*this).nodeStatusPage());
    }
    bool nodeStatusAccepted() const {
        if (lan->retainedPage) return lan->retainedPage->accepted;
        const auto kind = displayedLanNode().kind;
        return kind == LanNodeKind::Authentication ? lockControlsAvailable() :
               kind == LanNodeKind::Terminal && !terminalPasswordPending();
    }
    const CatalogSelection &nodeStatusBody(const LanView::NodeStatusPage &page) const {
        if (!nodeStatusAccepted()) return page.entry;
        const auto note = lan->terminalBodies.find(displayedLanNode().id);
        return note == lan->terminalBodies.end() ? page.accepted : note->second;
    }
    void updateStatusBody(LanView::NodeStatusPage &page) {
        auto value = nodeStatusBody(page);
        if (page.reveal) value.message.text = page.reveal->text();
        const auto &node = displayedLanNode();
        const bool authoredNote = node.authoredNote &&
            (lan->informationalNodes.contains(node.id) || nodeStatusAccepted());
        const auto bounds = page.visibleBody.bounds;
        page.visibleBody = bounds.w ? statusText(value, authoredNote, bounds) : statusText(value, authoredNote);
        buttons.get("messagescreen_message")->caption = page.visibleBody.text;
    }
    void syncLanPage() {
        if (!showsRadioTransmitter() || lan->parked) resetRadio();
        buttons.get("messagescreen_subtitle")->caption = lanSubtitle().text;
        if (auto *page = nodeStatusPage(); page && !lan->parked) {
            page->reveal.reset();
            const bool accepted = nodeStatusAccepted();
            if (displayedLanNode().kind != LanNodeKind::Authentication || !accepted) {
                page->reveal.emplace(shared.data);
                page->reveal->start(nodeStatusBody(*page).message.text, now, 2000);
            }
            updateStatusBody(*page);
        }
        buttons.get("messagescreen_message")->caption = lanBody().text;
        setLanControls();
    }
    void setRadioStatus(LanView::RadioPage::Status status) {
        auto &radio = *lan->transmitter;
        radio.current = status;
        radio.statusLabel->caption = radio.status[status].text;
    }
    void resetRadio() {
        if (!lan->transmitter) return;
        lan->transmitter->signalDeadlines.clear();
        lan->transmitter->signalStep = 0;
        setRadioStatus(LanView::RadioPage::Ready);
    }
    void advanceRadio(std::uint32_t when) {
        constexpr std::array delays{700, 200, 100, 100, 100, 100, 100, 500, 200, 250, 250, 250, 250};
        auto &radio = *lan->transmitter;
        if (radio.signalStep < delays.size()) {
            radio.signalDeadlines.push_back(when + delays[radio.signalStep]);
            if (radio.signalStep++ == 0) setRadioStatus(LanView::RadioPage::Testing);
            return;
        }
        setRadioStatus(LanView::RadioPage::Miss);
        try {
            if (!session.connectLanRadio(*shared.content)) return;
        } catch (...) {
            radio.signalDeadlines.clear();
            error = "LAN radio selection failed";
            return;
        }
        lan->current = lan->selected = session.currentLanNode()->id;
        lan->retainedPage.reset();
        const auto path = session.lanPath();
        lan->path.assign(path.begin(), path.end());
        lan->open = false;
        refreshLan();
        syncLanPage();
    }
    void startRadio() { advanceRadio(now); }
    void updateRadio() {
        if (!showsRadioTransmitter() || lan->parked) return;
        auto &radio = *lan->transmitter;
        auto &deadlines = radio.signalDeadlines;
        const auto expired = [&](std::uint32_t deadline) { return std::int32_t(now - deadline) > 0; };
        for (auto next = std::ranges::find_if(deadlines, expired); next != deadlines.end();
             next = std::ranges::find_if(deadlines, expired)) {
            deadlines.erase(next);
            advanceRadio(now);
        }
        // The miss caption resets the sequence after the due callbacks finish.
        if (radio.current == LanView::RadioPage::Miss) radio.signalStep = 0;
    }
    CatalogSelection radioFrequencyText(std::string_view key, int frequency) const {
        return shared.content->catalogs().format(shared.locale, "hacker-elite:public-service.lan-router.radio." +
            std::string(key), {{"ghz", std::int64_t(frequency / 10)}, {"tenth", std::int64_t(frequency % 10)}});
    }
    void showRadioFrequency() {
        auto &radio = *lan->transmitter;
        radio.frequency = prepareRemoteText(shared.data, shared.assets->fonts,
            radioFrequencyText("frequency", session.lanRadioFrequency()), RemoteTextStyle::Body,
            {68, 225, 300, 26}, reference);
        radio.readout->caption = radio.frequency.text;
    }
    void presentRadio() {
        auto &radio = lan->transmitter.emplace();
        radio.subtitle = prepare("radio.transmitter.subtitle", RemoteTextStyle::Subtitle, text[1].bounds);
        radio.body = prepare("radio.transmitter.body", RemoteTextStyle::Body, text[2].bounds);
        constexpr SDL_Rect statusBounds{68, 329, 362, 30};
        radio.status = {prepare("radio.ready", RemoteTextStyle::Body, statusBounds),
            prepare("radio.testing", RemoteTextStyle::Body, statusBounds), prepare("radio.miss", RemoteTextStyle::Body, statusBounds)};
        radio.readout = controls.add("lan_radio_frequency", {68, 225, 300, 26});
        radio.statusLabel = controls.add("lan_radio_status", statusBounds);
        showRadioFrequency();
        setRadioStatus(LanView::RadioPage::Ready);
        const auto command = [&](std::string key, SDL_Rect bounds, auto operation) {
            auto caption = prepare("radio." + key, RemoteTextStyle::Button, bounds);
            auto button = controls.add("lan_radio_" + key, bounds);
            button->caption = caption.text;
            lanAction(button, operation);
            radio.commands.emplace_back(std::move(caption), std::move(button));
        };
        const auto tune = [](int step) {
            return [step](State &s) { s.session.adjustLanRadioFrequency(step); s.showRadioFrequency(); };
        };
        command("down_coarse", {68, 257, 80, 25}, tune(-10));
        command("down_fine", {160, 257, 80, 25}, tune(-1));
        command("up_fine", {252, 257, 80, 25}, tune(1));
        command("up_coarse", {344, 257, 80, 25}, tune(10));
        command("test", {68, 295, 180, 27}, [](State &s) { s.startRadio(); });
    }
    void selectLanNode(std::uint32_t id) {
        const auto size = lan->path.size();
        lan->preview.reset();
        lan->select(*lan->topology.find(id));
        if (lan->path.size() == size) return;
        try {
            if (session.stageLanPath(lan->path)) return;
        } catch (...) {
            lan->path.pop_back();
            throw;
        }
        lan->path.pop_back();
    }
    void openLanViewAtCurrent() {
        selectLanNode(lan->current);
        lan->centerOnCurrent();
        lan->open = true;
    }
    void setLanNode(bool reset) {
        if (reset) {
            if (!session.resetLanPath()) return;
            lan->reset();
            lan->open = true;
        } else {
            if (!lan->canConnect()) return;
            const auto afterSelection = std::ranges::find(lan->path | std::views::reverse, lan->selected).base();
            const bool hasEntryPage = lan->topology.find(lan->selected)->kind != LanNodeKind::FileServer;
            std::optional<LanView::RetainedPage> previousPage;
            if (!hasEntryPage) {
                previousPage = lan->retainedPage;
                if (!previousPage)
                    previousPage.emplace(lan->current, displayedLanPasswordPending(), nodeStatusAccepted());
            }
            if (!session.enterLanNode({lan->path.begin(), afterSelection})) return;
            lan->current = lan->selected;
            lan->path.erase(afterSelection, lan->path.end());
            lan->retainedPage = std::move(previousPage);
            if (!hasEntryPage) {
                setLanControls();
                return;
            }
            lan->open = false;
        }
        if (showsRadioTransmitter()) resetRadio();
        if (modemPasswordPending()) {
            request = PublicServiceRequest::LanNodePassword;
        } else if (lan->parked) {
            request = PublicServiceRequest::LanResume;
        }
        syncLanPage();
    }
    void presentLan(const SessionState &snapshot) {
        lan->guardedSubtitle = prepare("main-server.subtitle", RemoteTextStyle::Subtitle, text[1].bounds);
        for (const auto &location : snapshot.hosts) {
            if (!location.lanDialUp || location.lanDialUp->computer != snapshot.computerAddressAt(route.back())) continue;
            const auto id = location.lanDialUp->node;
            auto entry = modemMessage(location.address);
            auto body = lanStatus(entry, lan->topology.find(id), text[2].bounds);
            entry.message.text = body.text;
            lan->informationalNodes.emplace(id,
                LanView::NodeStatusPage{std::move(entry), {}, lan->guardedSubtitle, {}, std::move(body), {}});
        }
        if (!lan->informationalNodes.empty()) {
            lan->guarded = prepare("modem.guarded", RemoteTextStyle::Body, text[2].bounds);
            lan->openPassword = prepare("modem.open", RemoteTextStyle::Button, {296, 370, 96, 24});
            lan->modemGate = controls.add("lan_modem_password", lan->openPassword->bounds);
            lan->modemGate->caption = lan->openPassword->text;
            lanAction(lan->modemGate, [](State &s) { s.request = PublicServiceRequest::LanNodePassword; });
        }
        const auto hasNode = [&](LanNodeKind kind) {
            return std::ranges::find(lan->topology.nodes, kind, &LanNode::kind) != lan->topology.nodes.end();
        };
        struct StatusPageKeys {
            LanNodeKind kind;
            std::string_view body, subtitle;
        };
        static constexpr std::array statusPages{
            StatusPageKeys{LanNodeKind::Router, "body", "subtitle"},
            StatusPageKeys{LanNodeKind::Hub, "hub.body", "hub.subtitle"},
            StatusPageKeys{LanNodeKind::Lock, "lock.body", "main-server.subtitle"},
            StatusPageKeys{LanNodeKind::MainServer, "main-server.body", "main-server.subtitle"},
            StatusPageKeys{LanNodeKind::LogServer, "log-server.body", "log-server.subtitle"},
            StatusPageKeys{LanNodeKind::RadioReceiver, "radio.receiver.body", "radio.receiver.subtitle"},
            StatusPageKeys{LanNodeKind::FaxPrinter, "fax-printer.body", "fax-printer.subtitle"},
            StatusPageKeys{LanNodeKind::SessionKeyServer, "session-key-server.body", "session-key-server.subtitle"}};
        for (const auto &node : lan->topology.nodes) {
            const auto keys = std::ranges::find(statusPages, node.kind, &StatusPageKeys::kind);
            if (keys == statusPages.end()) continue;
            auto entry = lookup(keys->body);
            if (node.faxNote) {
                const auto note = formatSessionTextSelection(*shared.content, shared.locale, *node.faxNote);
                entry.message.text += "\n\n" + note.message.text;
                if (note.provider != "hacker-elite") entry.provider = note.provider;
            }
            if (node.authoredNote) entry.message.text += "\n\n" + *node.authoredNote;
            auto subtitle = prepare(keys->subtitle, RemoteTextStyle::Subtitle, text[1].bounds);
            auto bounds = text[2].bounds;
            if (node.authoredNote || node.kind == LanNodeKind::FaxPrinter || node.kind == LanNodeKind::SessionKeyServer)
                bounds.h = 200;
            auto body = statusText(entry, node.authoredNote.has_value(), bounds);
            lan->informationalNodes.emplace(node.id,
                LanView::NodeStatusPage{std::move(entry), {}, std::move(subtitle), {}, std::move(body), {}});
        }
        if (hasNode(LanNodeKind::MainServer)) {
            lan->mainServerOk = prepare("main-server.ok", RemoteTextStyle::Button, {300, 370, 45, 24});
            lan->mainServerGate = controls.add("lan_main_server_ok", lan->mainServerOk->bounds);
            lan->mainServerGate->caption = lan->mainServerOk->text;
            lanAction(lan->mainServerGate, [](State &s) { s.request = PublicServiceRequest::LanAuthenticate; });
        }
        if (hasNode(LanNodeKind::LogServer)) {
            lan->logServerOk = prepare("log-server.ok", RemoteTextStyle::Button, {300, 370, 45, 24});
            lan->logServerGate = controls.add("lan_log_server_ok", lan->logServerOk->bounds);
            lan->logServerGate->caption = lan->logServerOk->text;
            lanAction(lan->logServerGate, [](State &s) { s.request = PublicServiceRequest::LanNodePassword; });
        }
        const auto status = [&](const std::string &key) {
            auto entry = lookup(key + ".body");
            auto accepted = lookup(key + ".accepted.body");
            (void)statusText(entry);
            (void)statusText(accepted);
            return LanView::NodeStatusPage{std::move(entry), std::move(accepted),
                prepare(key + ".accepted.subtitle", RemoteTextStyle::Subtitle, text[1].bounds),
                prepare(key + ".ok", RemoteTextStyle::Button, {300, 370, 45, 24}), {}, {}};
        };
        if (hasNode(LanNodeKind::Terminal)) {
            lan->terminal.emplace(status("terminal"));
            const auto owner = snapshot.computerAddressAt(route.back());
            for (const auto &node : lan->topology.nodes) {
                if (!node.terminalDialUp && node.terminalRadios.empty() &&
                    !(node.kind == LanNodeKind::Terminal && node.authoredNote)) continue;
                auto body = lan->terminal->accepted;
                const auto appendNote = [&](const CatalogSelection &note, std::string_view separator) {
                    body.message.text.append(separator);
                    body.message.text += note.message.text;
                    if (note.provider != "hacker-elite") body.provider = note.provider;
                };
                if (node.terminalDialUp) {
                    const auto location = std::ranges::find_if(snapshot.hosts, [&](const auto &host) {
                        return host.lanDialUp && host.lanDialUp->computer == owner && host.lanDialUp->node == *node.terminalDialUp;
                    });
                    if (location == snapshot.hosts.end()) throw std::logic_error("Terminal note has no dial-up location");
                    appendNote(shared.content->catalogs().format(shared.locale,
                        "hacker-elite:public-service.lan-router.terminal.dial-up", {{"number", location->address}}), "\n\n");
                }
                auto separator = "\n\n";
                for (const auto id : node.terminalRadios) {
                    appendNote(radioFrequencyText("note", lan->topology.find(id)->receiverFrequency.value()), separator);
                    separator = "\n";
                }
                if (node.authoredNote) body.message.text += "\n\n" + *node.authoredNote;
                (void)statusText(body, node.authoredNote.has_value());
                lan->terminalBodies.emplace(node.id, std::move(body));
            }
            const auto &ack = lan->terminal->acknowledge;
            lan->terminalGate = controls.add("lan_terminal_ok", ack.bounds);
            lan->terminalGate->caption = ack.text;
            lanAction(lan->terminalGate, [](State &s) { s.request = PublicServiceRequest::LanNodePassword; });
        }
        if (hasNode(LanNodeKind::RadioTransmitter)) presentRadio();
        const auto lockCommands = [&](LanView::LockCommands &commands, std::string_view kind, std::string_view suffix,
                                      PublicServiceRequest enable, PublicServiceRequest disable) {
            const bool bridge = kind == "bridge";
            const std::array actions{std::pair{"enable", enable}, std::pair{"disable", disable}};
            for (unsigned i = 0; i < actions.size(); ++i) {
                const auto &[action, request] = actions[i];
                auto caption = prepare(std::string(kind) + "." + action, RemoteTextStyle::Button,
                                       {65, 265 + int(i) * 35, bridge ? 188 : 160, 25});
                auto button = controls.add(std::string("lan_") + action + "_" + std::string(suffix), caption.bounds);
                button->caption = caption.text;
                lanAction(button, [bridge, request](State &s) {
                    if (bridge ? s.atBridge() : s.lockControlsAvailable()) s.request = request;
                });
                commands[i] = {std::move(caption), std::move(button)};
            }
        };
        if (hasNode(LanNodeKind::Authentication)) {
            lan->authentication.emplace(status("authentication"));
            const auto &ack = lan->authentication->acknowledge;
            lan->authenticationGate = controls.add("lan_authentication_ok", ack.bounds);
            lan->authenticationGate->caption = ack.text;
            lanAction(lan->authenticationGate, [](State &s) { s.request = PublicServiceRequest::LanAuthenticate; });
            lockCommands(lan->lockCommands, "authentication", "locks",
                         PublicServiceRequest::LanEnableLocks, PublicServiceRequest::LanDisableLocks);
        }
        if (hasNode(LanNodeKind::IsolationBridge)) {
            lan->bridge.emplace(LanView::BridgePage{prepare("bridge.subtitle", RemoteTextStyle::Subtitle, text[1].bounds),
                prepare("bridge.body", RemoteTextStyle::Body, text[2].bounds), {}});
            lockCommands(lan->bridge->commands, "bridge", "bridge",
                         PublicServiceRequest::LanEnableBridge, PublicServiceRequest::LanDisableBridge);
        }
        lan->overlay = controls.add("lan_overlay", LanView::overviewPanel);
        for (const auto action : {PointerAction::Down, PointerAction::Move, PointerAction::Up})
            lan->overlay->on(action, {});
        constexpr SDL_Rect previewBounds{54, 370, 403, 19};
        lan->previewLabel = controls.add("lan_node_preview", previewBounds);
        lan->detailLabel = controls.add("lan_node_detail", LanView::detailArea);
        constexpr SDL_Rect pursuitBounds{54, 107, 403, 18};
        lan->pursuitAlert = prepare("view.pursuit-alert", RemoteTextStyle::Button, pursuitBounds);
        lan->pursuitFollowing = prepare("view.pursuit-following", RemoteTextStyle::Button, pursuitBounds);
        lan->pursuitCaught = prepare("view.pursuit-caught", RemoteTextStyle::Button, pursuitBounds);
        lan->pursuitLabel = controls.add("lan_pursuit_status", pursuitBounds);
        const auto command = [&](LanView::Command slot, const char *id, const char *key, SDL_Rect bounds, auto operation) {
            auto caption = prepare(key, RemoteTextStyle::Button, bounds);
            auto button = controls.add(id, bounds);
            button->caption = caption.text;
            lanAction(button, operation);
            lan->commands[slot] = {std::move(caption), std::move(button)};
        };
        command(LanView::Title, "lan_title", "view.title", {54, 81, 295, 26}, [](State &s) {
            s.lan->open = false; s.setLanControls();
        });
        command(LanView::Back, "lan_back", "view.back", {57, 422, 121, 28}, [](State &s) {
            if (s.lan->path.size() > 1 && s.session.stageLanPath(std::span(s.lan->path).first(s.lan->path.size() - 1)))
                s.lan->path.pop_back();
            s.lan->selected = s.lan->path.back();
            s.setLanControls();
        });
        command(LanView::Reset, "lan_cancel", "view.reset", {188, 422, 121, 28}, [](State &s) { s.setLanNode(true); });
        command(LanView::Connect, "lan_connect", "view.connect", {319, 422, 135, 28}, [](State &s) { s.setLanNode(false); });
        constexpr SDL_Rect scaleBounds{355, 81, 102, 26};
        lan->fitMap = prepare("view.fit-map", RemoteTextStyle::Button, scaleBounds);
        command(LanView::Scale, "lan_scale", "view.full-size", scaleBounds, [](State &s) {
            s.lan->fullSize = !s.lan->fullSize;
            s.lan->centerOnCurrent();
            s.setLanControls();
        });
        const auto pan = [](int x, int y) {
            return [x, y](State &s) {
                s.lan->pan(x, y);
                s.setLanControls();
            };
        };
        constexpr auto step = LanView::panStep;
        command(LanView::PanLeft, "lan_pan_left", "view.pan-left", {57, 457, 90, 26}, pan(-step, 0));
        command(LanView::PanRight, "lan_pan_right", "view.pan-right", {159, 457, 90, 26}, pan(step, 0));
        command(LanView::PanUp, "lan_pan_up", "view.pan-up", {261, 457, 90, 26}, pan(0, -step));
        command(LanView::PanDown, "lan_pan_down", "view.pan-down", {363, 457, 90, 26}, pan(0, step));
        std::set<std::uint32_t> subnetSources;
        for (const auto &node : lan->topology.nodes)
            subnetSources.insert(node.validSubnets.begin(), node.validSubnets.end());
        auto eligible = lan->topology.nodes | std::views::filter([&](const LanNode &node) {
            return lan->visibility(node) != 0 || node.scan.has_value() || node.receiverFrequency.has_value() ||
                node.lock || node.authentication || node.isolationBridge || subnetSources.contains(node.id) ||
                std::ranges::any_of(lan->topology.links, [&node](const LanLink &link) {
                    return (link.from == node.id && (link.probe || (link.visibility & 1))) ||
                           (link.to == node.id && (link.probe || (link.visibility & 2)));
                });
        });
        const auto [minX, maxX] = std::ranges::minmax(eligible, {}, &LanNode::x);
        const auto [minY, maxY] = std::ranges::minmax(eligible, {}, &LanNode::y);
        lan->minimum = {minX.x, minY.y};
        lan->maximum = {maxX.x, maxY.y};
        const auto position = [](int value, int low, int high, int start, int width) {
            return low == high ? start + width / 2 : start + int(width * (double(value) - low) / (double(high) - low));
        };
        for (auto &node : eligible) {
            const SDL_Rect bounds{position(node.x, minX.x, maxX.x, 61, 303),
                                  position(node.y, minY.y, maxY.y, 125, 211),
                                  LanView::nodeWidth, LanView::nodeHeight};
            const auto key = node.kind == LanNodeKind::RadioTransmitter ? "view.transmitter" :
                             node.kind == LanNodeKind::RadioReceiver ? "view.receiver" :
                             node.kind == LanNodeKind::IsolationBridge ? "view.bridge" :
                             node.kind == LanNodeKind::Lock ? "view.lock" :
                             node.kind == LanNodeKind::Authentication ? "view.authentication" :
                             node.kind == LanNodeKind::Terminal ? "view.terminal" :
                             node.kind == LanNodeKind::Modem ? "view.modem" :
                             node.kind == LanNodeKind::MainServer ? "view.main-server" :
                             node.kind == LanNodeKind::LogServer ? "view.log-server" :
                             node.kind == LanNodeKind::FileServer ? "view.file-server" :
                             node.kind == LanNodeKind::FaxPrinter ? "view.fax-printer" :
                             node.kind == LanNodeKind::SessionKeyServer ? "view.session-key-server" :
                             node.kind == LanNodeKind::Hub ? "view.hub" : "view.router";
            auto known = prepare(key, RemoteTextStyle::Button, bounds);
            const auto previewValue = node.validSubnets.empty() ? lookup(key) :
                shared.content->catalogs().format(shared.locale,
                    "hacker-elite:public-service.lan-router.view.subnet-preview", {{"kind", known.text}});
            auto preview = prepareRemoteText(shared.data, shared.assets->fonts, previewValue,
                                             RemoteTextStyle::Button, previewBounds, reference);
            auto unknown = prepare("view.unknown", RemoteTextStyle::Button, bounds);
            auto description = lookup("view.detail." + std::string(std::string_view(key).substr(5)));
            auto button = controls.add("lansystem " + std::to_string(node.id), bounds);
            lanAction(button, [id = node.id](State &s) {
                s.selectLanNode(id);
                if (const auto *tasks = s.session.tasks(); tasks && tasks->selected()) {
                    const auto control = std::ranges::find(s.lan->nodes, id, [](const auto &node) { return node.node->id; });
                    const auto bounds = s.lan->nodeBounds(*control);
                    s.session.targetLanTool(tasks->selected(), id, {bounds.x - 20, bounds.y + bounds.h + 5});
                }
                s.setLanControls();
            });
            std::optional<std::array<RemoteText, 3>> bridgeLabels;
            if (node.lock && lan->bridge) {
                bridgeLabels.emplace(std::array{
                    prepare("view.bridge-lock-a", RemoteTextStyle::Button, bounds),
                    prepare("view.bridge-lock-b", RemoteTextStyle::Button, bounds),
                    prepare("view.bridge-lock-both", RemoteTextStyle::Button, bounds)});
            }
            lan->nodes.push_back({&node, std::move(known), std::move(unknown), std::move(preview),
                                  std::move(description), std::move(button), std::move(bridgeLabels)});
        }
        syncLanPage();
    }
    void drawLan() {
        if (lan->open)
            lan->draw(renderer, backgrounds, painter, buttons, session.lanPursuit().administrator, lanPursuitStatus());
    }
};
void PublicServicePage::State::LanView::updatePreview(const IcuData &data, const FontSet &fonts,
                                                         std::uint32_t now, bool reference) {
    if (!preview || !preview->reveal.active())
        return;
    preview->reveal.update(now);
    if (preview->reveal.text() == detailLabel->caption)
        return;

    auto description = preview->description;
    description.message.text = preview->reveal.text();
    preview->visible = prepareRemoteText(data, fonts, description, RemoteTextStyle::ClippedBody, detailArea, reference);
    detailLabel->caption = preview->visible->text;
}

void PublicServicePage::State::LanView::draw(SDL_Renderer &renderer, ButtonBackgrounds &backgrounds,
                                             RemoteTextPainter &painter, const ButtonManager &buttons,
                                             std::optional<std::uint32_t> administratorNode,
                                             const RemoteText *status) const {
    const auto panel = overlay->bounds;
    const auto &mapClip = fullSize ? LanView::mapArea : panel;
    const SDL_FRect wireClip{float(mapClip.x), float(mapClip.y), float(mapClip.w), float(mapClip.h)};
    check(SDL_SetRenderClipRect(&renderer, &panel));
    backgrounds.panel(panel);
    if (status) {
        check(SDL_SetRenderClipRect(&renderer, &status->bounds));
        painter.draw(*status);
    }
    check(SDL_SetRenderClipRect(&renderer, &mapClip));
    const auto administratorStep = administratorNode ? std::ranges::find(path, *administratorNode) : path.end();
    constexpr SDL_Color administratorColor{225, 75, 59, 255};
    for (const auto &link : topology.links) {
        if (link.visibility == 0) continue;
        const auto findControl = [&](std::uint32_t id) {
            return std::ranges::find(nodes, id, [](const auto &node) { return node.node->id; });
        };
        const auto from = findControl(link.from), to = findControl(link.to);
        const auto endpoint = [&](const LanView::NodeControl &node, bool first) {
            const auto [x, y] = fullSize ? nodePosition(*node.node) :
                std::pair<std::int64_t, std::int64_t>{node.known.bounds.x, node.known.bounds.y};
            if (link.anchors) {
                const auto &offset = first ? link.anchors->from : link.anchors->to;
                return SDL_FPoint{float(x + double(LanView::nodeWidth) * offset.x),
                                  float(y + double(LanView::nodeHeight) * offset.y)};
            }
            return SDL_FPoint{float(x + LanView::nodeWidth / 2),
                              float(y + (link.visibility < 3 ? LanView::nodeHeight : LanView::nodeHeight / 2))};
        };
        const auto marker = [&](SDL_FPoint point) {
            const SDL_FRect square{point.x - 2, point.y - 2, 4, 4};
            if (SDL_HasRectIntersectionFloat(&wireClip, &square))
                check(SDL_RenderFillRect(&renderer, &square));
        };
        if (link.visibility < 3) {
            const bool first = link.visibility == 1;
            const auto origin = first ? from : to;
            if (origin == nodes.end()) continue;
            check(SDL_SetRenderDrawColor(&renderer, 116, 128, 138, 255));
            marker(endpoint(*origin, first));
            continue;
        }
        if (from == nodes.end() || to == nodes.end()) continue;
        const auto a = endpoint(*from, true), b = endpoint(*to, false);
        const auto fromStep = std::ranges::find(path, link.from);
        const auto toStep = std::ranges::find(path, link.to);
        const bool staged = fromStep != path.end() && toStep != path.end() &&
            (fromStep + 1 == toStep || toStep + 1 == fromStep);
        if (staged && administratorStep != path.end() && administratorStep >= std::max(fromStep, toStep))
            check(SDL_SetRenderDrawColor(&renderer, administratorColor.r, administratorColor.g,
                                         administratorColor.b, administratorColor.a));
        else if (staged)
            check(SDL_SetRenderDrawColor(&renderer, 92, 211, 148, 255));
        else
            check(SDL_SetRenderDrawColor(&renderer, 123, 148, 159, 255));
        if (link.anchors) {
            marker(a);
            marker(b);
        }
        auto start = a, end = b;
        if (!fullSize ||
            SDL_GetRectAndLineIntersectionFloat(&wireClip, &start.x, &start.y, &end.x, &end.y))
            check(SDL_RenderLine(&renderer, start.x, start.y, end.x, end.y));
    }
    const auto &inspectedNode = *topology.find(inspected);
    const auto &guards = inspectedNode.mainServerGuards;
    const auto authLock = inspectedNode.authentication ? inspectedNode.authentication->locks.front() : std::nullopt;
    const auto controlsLock = [&](const auto &controller) {
        return controller && std::ranges::find(controller->locks, inspectedNode.id) != controller->locks.end();
    };
    for (const auto &node : nodes) {
        const auto level = visibility(*node.node);
        const bool controller = inspectedNode.lock &&
            (controlsLock(node.node->authentication) || controlsLock(node.node->isolationBridge));
        const auto id = node.node->id;
        const bool guard = guards && std::ranges::find(*guards, id) != guards->end();
        const auto *bridgeLabel = node.bridgeLabel(inspectedNode.isolationBridge);
        const bool related = controller || guard || authLock == id || bridgeLabel;
        const bool subnet = std::ranges::find(inspectedNode.validSubnets, id) != inspectedNode.validSubnets.end();
        if (!level && !related && !subnet) continue;
        const auto bounds = nodeBounds(node);
        SDL_Rect clip;
        if (!SDL_GetRectIntersection(&bounds, &mapClip, &clip)) continue;
        check(SDL_SetRenderClipRect(&renderer, &clip));
        const auto drawLabel = [&](const RemoteText &label) {
            if (fullSize) painter.draw(positioned(label, bounds), 255, &clip);
            else painter.draw(label);
        };
        if (level) {
            const auto style = node.node->id == selected ? ButtonState::Pressed :
                               inPath(node.node->id) ? ButtonState::Highlighted : ButtonState::Normal;
            backgrounds.button(bounds, style);
            if (!bridgeLabel) drawLabel(level == 2 ? node.known : node.unknown);
        }
        if (bridgeLabel) drawLabel(*bridgeLabel);
        const bool administrator = level && administratorNode == node.node->id;
        if (administrator || related) {
            if (administrator)
                check(SDL_SetRenderDrawColor(&renderer, administratorColor.r, administratorColor.g,
                                             administratorColor.b, administratorColor.a));
            else check(SDL_SetRenderDrawColor(&renderer, 245, 177, 66, 255));
            const SDL_FRect marker{float(bounds.x), float(bounds.y), float(bounds.w), float(bounds.h)};
            check(SDL_RenderRect(&renderer, &marker));
        }
        if (subnet) {
            check(SDL_SetRenderDrawColor(&renderer, 101, 200, 241, 255));
            const SDL_FRect underline{float(bounds.x + 4), float(bounds.y + bounds.h - 4), float(bounds.w - 8), 2};
            check(SDL_RenderFillRect(&renderer, &underline));
        }
    }
    if (previewLabel->bounds.w) {
        const auto node = std::ranges::find(nodes, inspected, [](const auto &node) { return node.node->id; });
        if (node != nodes.end()) painter.draw(node->preview);
    }
    if (preview && preview->visible) painter.draw(*preview->visible);
    for (const auto &[caption, button] : commands) {
        if (button->bounds.w == 0) continue;
        check(SDL_SetRenderClipRect(&renderer, &caption.bounds));
        backgrounds.button(caption.bounds, buttons.state(button));
        painter.draw(fullSize && button == commands[LanView::Scale].second ? fitMap : caption);
    }
}

PublicServicePage::PublicServicePage(SDL_Renderer &r,const CatalogLoginData &s,ButtonManager &b,MessageBox &m,
    GameSession &game,const SessionState &snapshot,std::uint32_t now,Entry entry,std::optional<AdministrationAccess> access,
    std::optional<TopicAccess> topicAccess, const ContentSet *views)
    : _state(std::make_shared<State>(r,s,b,m,game,snapshot,now,entry,std::move(access),std::move(topicAccess))) {
    _state->self=_state;
    _state->source=std::make_shared<State::Source>(_state);
    ButtonManager::Replacement replacement(b,std::span<const std::shared_ptr<Button>>{});
    _state->present(snapshot, views);
    replacement.commit(ButtonManager::Replacement::Interaction::Retain);
}
PublicServicePage::~PublicServicePage() { _state->started=false; }
void PublicServicePage::start() noexcept {
    if(_state->started)return;
    _state->access=_state->session.remoteAccessEpoch();
    if (_state->lan) _state->lanEpoch = _state->session.lanConnectionEpoch();
    _state->started=true;
}
PublicServiceKind PublicServicePage::kind() const { return _state->kind; }
bool PublicServicePage::currentLan() const {
    return _state->lan && _state->current();
}
void PublicServicePage::toggleLanView() {
    auto &s = *_state;
    if (!s.lan || !s.live()) return;
    if (s.lan->open) s.lan->open = false;
    else s.openLanViewAtCurrent();
    s.setLanControls();
}
void PublicServicePage::parkLan(bool keepViewOpen) {
    auto &s = *_state;
    if (!keepViewOpen) s.lan->open = false;
    s.lan->parked = true;
    s.resetRadio();
    s.setLanControls();
}
void PublicServicePage::resumeLan() {
    _state->lan->parked = false;
    _state->syncLanPage();
}
void PublicServicePage::resumeLanAfterAuthentication() {
    auto &s = *_state;
    if (s.lan->retainedPage) {
        s.lan->retainedPage->passwordPending = false;
        const auto kind = s.displayedLanNode().kind;
        s.lan->retainedPage->accepted = kind == LanNodeKind::Terminal || kind == LanNodeKind::Authentication;
    }
    resumeLan();
}
void PublicServicePage::openLanView() {
    auto &s = *_state;
    s.openLanViewAtCurrent();
    s.setLanControls();
}
void PublicServicePage::resetLanView() {
    auto &s = *_state;
    s.lan->reset();
    s.lan->open = true;
    s.syncLanPage();
}
bool PublicServicePage::isWelcome() const { return _state->welcome; }
bool PublicServicePage::hasWelcomeView() const { return bool(_state->view); }
void PublicServicePage::reload(const ContentSet &content, std::uint32_t now) {
    auto &s = *_state;
    if (!s.view || !s.live() || s.controls.messages().visible() || s.request)
        throw std::logic_error("Public welcome is unavailable");
    ButtonManager::Replacement replacement(s.buttons, registrations());
    PublicServicePage next(s.renderer, s.shared, s.buttons, s.controls.messages(), s.session,
                           *s.session.state(), s.startedAt, Entry::Initial, {}, {}, &content);
    next._state->view->update(now);
    next._state->now = now;
    next.draw();
    _state.swap(next._state);
    start();
    replacement.commit();
}
bool PublicServicePage::isAdministration() const { return _state->administration; }
std::shared_ptr<HighSecurityPresentation> PublicServicePage::presentation() const {return _state->source;}
void PublicServicePage::setEventTime(std::uint32_t now) noexcept { _state->now = now; }
bool PublicServicePage::event(const SDL_Event &event,std::uint32_t now) {
    auto &s=*_state;s.now=now;
    if (s.simulation) {
        for (const auto &control : s.controls.registrations())
            s.buttons.bringToFront(control->id());
        s.controls.messages().raise();
        return s.buttons.event(s.renderer, event);
    }
    if (s.live() && s.showsRadioTransmitter() && !s.lan->parked && !s.lan->open && !s.controls.messages().visible() &&
        event.type == SDL_EVENT_KEY_DOWN && event.key.windowID == SDL_GetWindowID(SDL_GetRenderWindow(&s.renderer)) &&
        (event.key.key == SDLK_RETURN || event.key.key == SDLK_KP_ENTER)) {
        s.startRadio();
        return true;
    }
    if (s.live() && s.lan && !s.lan->parked && !s.lan->open && !s.controls.messages().visible() &&
        event.type == SDL_EVENT_KEY_DOWN && event.key.windowID == SDL_GetWindowID(SDL_GetRenderWindow(&s.renderer)) &&
        (event.key.key == SDLK_RETURN || event.key.key == SDLK_KP_ENTER)) {
        if (s.terminalPasswordPending() || (s.lan->logServerGate && s.lan->logServerGate->bounds.w)) {
            s.request = PublicServiceRequest::LanNodePassword;
            return true;
        }
        if ((s.lan->mainServerGate && s.lan->mainServerGate->bounds.w) ||
            (s.lan->authenticationGate && s.lan->authenticationGate->bounds.w)) {
            s.request = PublicServiceRequest::LanAuthenticate;
            return true;
        }
    }
    if (s.live() && s.messagePage() && s.kind != PublicServiceKind::LanRouter && !s.controls.messages().visible() && event.type==SDL_EVENT_KEY_DOWN &&
        event.key.windowID==SDL_GetWindowID(SDL_GetRenderWindow(&s.renderer)) && (event.key.key==SDLK_RETURN || event.key.key==SDLK_KP_ENTER)) {
        if (s.view) {
            s.welcomeAction("return");
            return true;
        }
        if (s.staticNotice()) return true;
        s.request=s.messageAction();return true;
    }
    return s.buttons.event(s.renderer,event);
}
void PublicServicePage::dispatchLanRadioTimers(std::uint32_t now) {
    auto &s = *_state;
    if (!s.lan || !s.live()) return;
    s.now = now;
    try {
        s.updateRadio();
    } catch (...) {
        s.failed = true;
        s.error = "Public service presentation failed";
    }
}
void PublicServicePage::update(std::uint32_t now) {
    auto &s=*_state;s.now=now;if(!s.live())return;
    try {
        if (s.view) {
            s.view->update(now);
            return;
        }
        if (s.personalMailPage()) {
            if (!s.controls.messages().visible() && s.personalMailNeedsRefresh())
                s.request = PublicServiceRequest::BackToPersonalMail;
            return;
        }
        if (s.simulation) {
            std::erase_if(s.simulation->pulses, [now](const auto &pulse) {
                return now - pulse.startedAt >= State::pulseDuration;
            });
            return;
        }
        s.refreshLan();
        if (s.lan)
            s.lan->updatePreview(s.shared.data, s.shared.assets->fonts, now, s.reference);
        if (auto *page = s.nodeStatusPage(); page && !s.lan->parked && page->reveal && page->reveal->active()) {
            page->reveal->update(now);
            s.updateStatusBody(*page);
        }
        if (s.reveal && s.reveal->active()) {
            s.reveal->update(now);auto value=s.body;value.message.text=s.reveal->text();
            auto text=prepareRemoteText(s.shared.data,s.shared.assets->fonts,value,s.text[2].style,s.text[2].bounds,s.reference);
            s.buttons.get("messagescreen_message")->caption=text.text;s.text[2]=std::move(text);
        }
        s.updateLauncher();
        for (unsigned i=0;i<s.rows.size();++i) {
            const auto duration=(i+1)*(1000/static_cast<unsigned>(s.rows.size())),elapsed=now-s.startedAt;
            if (elapsed>=0x80000000U)continue;
            const auto position=[&](int origin,int distance) {
                return elapsed>=duration?origin+distance:origin+static_cast<int>(static_cast<double>(elapsed)*static_cast<float>(double(distance)/duration));
            };
            if (s.topicAccess)
                s.rows[i]->bounds.x=position(-310,380);
            else {
                s.icons[i]->bounds={position(-350,450),position(120+30*int(i),10),16,16};
                s.rows[i]->bounds={position(-300,440),position(115+30*int(i),10),300,32};
            }
        }
    } catch (...) {s.failed=true;s.error="Public service presentation failed";}
}
bool PublicServicePage::animating() const {
    const auto &s=*_state;
    if (s.view) return s.live() && s.view->animating();
    const auto *page = s.nodeStatusPage();
    return s.live() && ((s.reveal && s.reveal->active()) ||
        (s.launcher && s.launcher->reveal.active()) ||
        (s.simulation && !s.simulation->pulses.empty()) ||
        (s.lan && s.lan->preview && s.lan->preview->reveal.active()) ||
        (s.lan && s.lan->transmitter && !s.lan->transmitter->signalDeadlines.empty()) ||
        (page && !s.lan->parked && page->reveal && page->reveal->active()) || (!s.rows.empty() && s.now-s.startedAt<1000));
}
std::optional<PublicServiceRequest> PublicServicePage::takeRequest() {
    const auto request=std::exchange(_state->request,{});return _state->live()?request:std::nullopt;
}
std::vector<SoundCommand> PublicServicePage::takeSoundCommands() {
    auto &s = *_state;
    if (!s.live() || !s.simulation || s.simulation->pendingSounds == 0) return {};
    std::vector<SoundCommand> result(s.simulation->pendingSounds, PlaySound{"sounds/zap.wav", .25f});
    s.simulation->pendingSounds = 0;
    return result;
}
bool PublicServicePage::isTopic() const { return _state->topicPage(); }
bool PublicServicePage::isPersonalMail() const { return _state->personalMailPage(); }
std::span<const std::uint32_t> PublicServicePage::personalMailRows() const {
    return *_state->topicAccess->personalMailRows;
}
void PublicServicePage::publishPersonalMail(const SessionState &snapshot, std::span<const PlotMailDelivery> deliveries,
                                            const std::function<void()> &publish) {
    auto &s = *_state;
    auto access = *s.topicAccess;
    auto &rows = *access.personalMailRows;
    const auto rowCount = rows.size();
    for (const auto &delivery : deliveries) {
        if (delivery.computer == s.route.back() && std::erase(rows, delivery.id) && access.personalMessage == delivery.id)
            access.personalMessage.reset();
    }
    if (rows.size() == rowCount) {
        publish();
        return;
    }
    if (access.personalMessage) {
        publish();
        s.topicAccess->personalMailRows->swap(rows);
        return;
    }

    ButtonManager::Replacement replacement(s.buttons, registrations());
    PublicServicePage next(s.renderer, s.shared, s.buttons, s.controls.messages(), s.session, snapshot, s.now,
                           Entry::Menu, {}, std::move(access));
    next.draw();
    publish();
    _state.swap(next._state);
    start();
    replacement.commit();
}
bool PublicServicePage::isSimulation() const { return _state->simulation.has_value(); }
bool PublicServicePage::canLaunchSimulation() const {
    return _state->live() && _state->launcher && !_state->launcher->button->caption.empty();
}
std::string_view PublicServicePage::requestedTopic() const { return _state->requestedTopic; }
std::optional<std::uint32_t> PublicServicePage::requestedPersonalMessage() const { return _state->requestedPersonalMessage; }
void PublicServicePage::showMessage(const CatalogSelection &title,const CatalogSelection &body,std::uint32_t now) {
    if(!_state->live())throw std::logic_error("Public service message requires its current page");
    _state->controls.showError(title,body,now);
}
std::optional<std::string> PublicServicePage::takeError() {
    auto &s=*_state;
    if(s.error)s.controls.showError(s.shared.content->catalogs().lookup(s.shared.locale,"hacker-elite:ui.action.failed.title"),
        s.shared.content->catalogs().lookup(s.shared.locale,"hacker-elite:ui.action.failed.body"),s.now);
    return std::exchange(s.error,{});
}
std::vector<std::shared_ptr<Button>> PublicServicePage::registrations() const { return _state->registrations(); }
void PublicServicePage::draw() {
    auto &s=*_state;if(!s.registered() || (s.started && !s.current()))return;
    if (s.view) {
        s.view->draw();
        return;
    }
    const bool clipped=SDL_RenderClipEnabled(&s.renderer);SDL_Rect old{};check(SDL_GetRenderClipRect(&s.renderer,&old));
    struct Restore {SDL_Renderer &r;bool clipped;SDL_Rect old;~Restore(){SDL_SetRenderClipRect(&r,clipped?&old:nullptr);}} restore{s.renderer,clipped,old};
    if (s.simulation) { s.drawSimulation(); return; }
    if (s.started) s.refreshLan();
    if (s.lan && (s.lan->open || s.lan->parked)) { s.drawLan(); return; }
    s.painter.draw(s.text[0]);
    if (s.kind == PublicServiceKind::LanRouter) {
        s.painter.draw(s.lan ? s.lanSubtitle() : s.text[1]);
        s.painter.draw(s.lan ? s.lanBody() : s.text[2]);
        const auto drawAction = [&](const RemoteText &caption, const std::shared_ptr<Button> &button) {
            check(SDL_SetRenderClipRect(&s.renderer, &caption.bounds));
            s.backgrounds.button(caption.bounds, s.buttons.state(button));
            s.painter.draw(caption);
        };
        if (s.showsRadioTransmitter()) {
            const auto &radio = *s.lan->transmitter;
            constexpr SDL_Rect panel{54, 211, 395, 157};
            check(SDL_SetRenderClipRect(&s.renderer, &panel));
            s.backgrounds.panel(panel);
            s.painter.draw(radio.frequency);
            for (const auto &[caption, button] : radio.commands) drawAction(caption, button);
            check(SDL_SetRenderClipRect(&s.renderer, &panel));
            s.painter.draw(radio.status[radio.current]);
        } else if (s.lan && s.lan->mainServerGate && s.lan->mainServerGate->bounds.w)
            drawAction(*s.lan->mainServerOk, s.lan->mainServerGate);
        else if (s.lan && s.lan->logServerGate && s.lan->logServerGate->bounds.w)
            drawAction(*s.lan->logServerOk, s.lan->logServerGate);
        else if (s.showsLockCommands()) {
            for (const auto &[caption, button] : s.lan->lockCommands) drawAction(caption, button);
        } else if (s.lan && s.lan->authenticationGate && s.lan->authenticationGate->bounds.w) {
            drawAction(s.lan->authentication->acknowledge, s.lan->authenticationGate);
        } else if (s.showsBridge()) {
            for (const auto &[caption, button] : s.lan->bridge->commands) drawAction(caption, button);
        } else if (s.lan && s.lan->terminalGate && s.lan->terminalGate->bounds.w)
            drawAction(s.lan->terminal->acknowledge, s.lan->terminalGate);
        else if (s.lan && s.lan->modemGate && s.lan->modemGate->bounds.w)
            drawAction(*s.lan->openPassword, s.lan->modemGate);
        if (s.lan) s.drawLan();
        return;
    }
    s.painter.draw(s.text[1]);
    if (s.personalMailPage()) {
        for (std::size_t i = 2; i < s.text.size(); ++i) {
            const auto &caption = s.text[i];
            check(SDL_SetRenderClipRect(&s.renderer, &caption.bounds));
            const auto button = std::ranges::find(s.mailActions, i, &decltype(s.mailActions)::value_type::first);
            if (button != s.mailActions.end()) s.backgrounds.button(caption.bounds, s.buttons.state(button->second));
            s.painter.draw(caption);
        }
        return;
    }
    if(s.messagePage()) {
        s.painter.draw(s.text[2]);
        if (s.staticNotice()) return;
        const auto &ack=s.text[3];check(SDL_SetRenderClipRect(&s.renderer,&ack.bounds));
        s.backgrounds.button(ack.bounds,s.buttons.state(s.buttons.get("messagescreen_click 1 "+s.route.back())));s.painter.draw(ack);
        if (s.launcher && !s.launcher->button->caption.empty()) {
            const auto &entry = *s.launcher;
            check(SDL_SetRenderClipRect(&s.renderer, &entry.text.bounds));
            s.backgrounds.button(entry.text.bounds, s.buttons.state(entry.button));
            s.painter.draw(entry.text);
        }
    } else if (s.topicAccess) {
        for (std::size_t i = 0; i < s.rows.size(); ++i) {
            const auto &row = s.rows[i];
            if (row->bounds.x < 0) continue;
            check(SDL_SetRenderClipRect(&s.renderer, &row->bounds));
            s.backgrounds.button(row->bounds, s.buttons.state(row));
            s.painter.draw(positioned(s.text[2 + i], row->bounds));
        }
    } else for(unsigned i=0;i<s.rows.size();++i) {
        const auto &icon=s.icons[i];
        if(icon->bounds.x>=0) {check(SDL_SetRenderClipRect(&s.renderer,&icon->bounds));
            const bool dimmedLogs = s.images[3] && i == (s.kind == PublicServiceKind::Bank ? 1U : 0U);
            const auto image = dimmedLogs ? 3U : static_cast<unsigned>(s.buttons.state(icon));
            s.images[image]->draw(icon->bounds.x,icon->bounds.y,ImageDrawMode::Opaque);}
        if(s.rows[i]->bounds.x>=0)s.painter.draw(positioned(s.text[2+i],s.rows[i]->bounds));
    }
}
} // namespace HackerElite
