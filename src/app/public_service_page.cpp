// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/public_service_page.h"
#include "app/view_list.h"
#include "game/high_security.h"
#include "ui/button_background.h"
#include "ui/caption_reveal.h"
#include "ui/remote_text.h"
#include <algorithm>
#include <array>
#include <charconv>
#include <cstdlib>
#include <map>
#include <ranges>
#include <set>
#include <utility>

namespace HackerElite {
namespace {
void check(bool value) { if (!value) throw std::runtime_error(SDL_GetError()); }
std::string lanViewKind(LanNodeKind kind) {
    switch (kind) {
    case LanNodeKind::Router: return "router";
    case LanNodeKind::Hub: return "hub";
    case LanNodeKind::MainServer: return "main-server";
    case LanNodeKind::Modem: return "modem";
    case LanNodeKind::Terminal: return "terminal";
    case LanNodeKind::Authentication: return "authentication";
    case LanNodeKind::Lock: return "lock";
    case LanNodeKind::IsolationBridge: return "bridge";
    case LanNodeKind::RadioTransmitter: return "transmitter";
    case LanNodeKind::RadioReceiver: return "receiver";
    case LanNodeKind::LogServer: return "log-server";
    case LanNodeKind::FaxPrinter: return "fax-printer";
    case LanNodeKind::SessionKeyServer: return "session-key-server";
    case LanNodeKind::FileServer: return "file-server";
    }
    throw std::logic_error("Unknown LAN node");
}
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
bool PublicServicePage::hasTopicIndex(PublicServiceKind kind) {
    return kind == PublicServiceKind::Introversion || kind == PublicServiceKind::Andromeda ||
           kind == PublicServiceKind::Protovision || kind == PublicServiceKind::PlotPersonal;
}
RemoteOperation PublicServicePage::topicOperation(PublicServiceKind kind) {
    if (kind == PublicServiceKind::Introversion) return RemoteOperation::BrowseProjectNotes;
    if (kind == PublicServiceKind::Protovision) return RemoteOperation::BrowseGames;
    if (kind == PublicServiceKind::PlotPersonal) return RemoteOperation::BrowsePersonalComputer;
    throw std::logic_error("Service has no topics");
}
struct PublicServicePage::State {
    struct Source final : HighSecurityPresentation {
        std::weak_ptr<State> owner;
        explicit Source(std::weak_ptr<State> state):owner(std::move(state)){}
        bool active() const noexcept override {const auto s=owner.lock();return s && s->live();}
    };
    struct LanView {
        static constexpr SDL_Rect hiddenBounds{-100, -100, 0, 0};
        struct Mode {
            bool fullSize, hasHops, differentNode;
            auto operator<=>(const Mode &) const = default;
        };
        struct Command {
            RemoteText caption;
            std::string action;
        };
        struct Control {
            std::string id;
            std::shared_ptr<Button> button;
            std::map<Mode, std::shared_ptr<const Command>> variants;
            const Command *visible = nullptr;
        };

        struct NodeControl {
            LanNode *node; // Borrowed from this view's captured topology.
            std::shared_ptr<Button> button;
            std::size_t row;
            std::optional<RemoteText> caption{};
            std::int64_t x = 0, y = 0;
            SDL_Rect bounds{};
        };
        struct Variant {
            LanNodeKind kind;
            bool subnet;
            bool operator==(const Variant &) const = default;
        };
        struct Layout {
            struct Row {
                RemoteText known, heading;
                ViewList::Label detail;
            };
            std::unique_ptr<GameEntry::Form> form;
            std::vector<Control> controls;
            std::vector<Row> rows;
            SDL_Rect overview, full, fitted, viewport;
            RemoteText pursuitAlert, pursuitFollowing, pursuitCaught;
            RemoteText unknown;
            std::optional<std::array<RemoteText, 3>> bridge;

            Control *find(const std::string &id) {
                const auto it = std::ranges::find(controls, id, &Control::id);
                return it == controls.end() ? nullptr : &*it;
            }
            const RemoteText *bridgeLabel(const LanNode &node, const std::optional<LanIsolationBridge> &inspected) const {
                if (!inspected || !bridge || !node.lock) return nullptr;
                const bool first = inspected->locks[0] == node.id;
                const bool second = inspected->locks[1] == node.id;
                if (!first && !second) return nullptr;
                return &(*bridge)[first && second ? 2 : first ? 0 : 1];
            }
        };
        std::vector<Variant> variants;
        Layout layout;
        LanView(LanTopology captured, std::uint32_t entry)
            : topology(std::move(captured)), root(entry), current(root), selected(root), inspected(root) {}
        LanTopology topology;
        std::uint32_t root, current, selected, inspected;
        bool open = false, parked = false, fullSize = false;
        SDL_Point center{}, minimum{}, maximum{};
        std::vector<NodeControl> nodes;
        struct Preview {
            std::size_t row;
            std::uint32_t started;
            CaptionReveal reveal;
            CatalogSelection description;
            RemoteText visible;

            Preview(const CatalogLoginData &shared, const Layout &layout, std::size_t index,
                    std::uint32_t start, std::uint32_t now)
                : row(index), started(start), reveal(shared.data), description(layout.rows[row].detail.source),
                  visible(layout.rows[row].detail.text) {
                const auto duration = layout.rows[row].detail.duration;
                if (duration) {
                    reveal.start(description.message.text, start, duration);
                    update(shared, now);
                }
            }
            void update(const CatalogLoginData &shared, std::uint32_t now) {
                reveal.update(now);
                if (visible.text == reveal.text()) return;
                description.message.text = reveal.text();
                visible = prepareRemoteText(shared.data, shared.assets->fonts, description,
                                            visible.style, visible.bounds, visible.legacy);
            }
        };
        std::optional<Preview> preview;
        std::shared_ptr<Button> detailLabel;
        RemoteText guardedSubtitle{};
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
            std::uint32_t duration = 2000;
        };
        std::optional<NodeStatusPage> terminal, authentication;
        std::map<std::uint32_t, CatalogSelection> terminalBodies;
        std::shared_ptr<Button> authenticationGate;
        struct RadioPanel {
            GameEntry::Form form;
            ViewList view;
            std::vector<SDL_Rect> bounds;

            RadioPanel(const CatalogLoginData &shared, const GameEntry::SelectView &select, SDL_Renderer &renderer,
                       ButtonManager &buttons, MessageBox &messages, std::uint32_t now, ViewCanvas::Bind bind)
                : form(*shared.content, select, "lan.radio", "", "LAN radio"),
                  view(renderer, ViewSource(shared, form.content), buttons, messages, form.target, now, std::move(bind)) {}

            void show(bool visible) {
                const auto &controls = view.registrations();
                for (std::size_t i = 0; i < controls.size(); ++i)
                    controls[i]->bounds = visible ? bounds[i] : hiddenBounds;
            }
        };
        struct RadioPage {
            std::unique_ptr<RadioPanel> panel;
            std::vector<std::uint32_t> signalDeadlines;
            std::int64_t waits = 0;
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
        void project(NodeControl &control) const {
            const auto &node = *control.node;
            const auto w = layout.unknown.bounds.w;
            const auto h = layout.unknown.bounds.h;
            if (fullSize) {
                const auto &area = layout.viewport;
                control.x = area.x + (area.w - w) / 2 + (std::int64_t{node.x} - center.x);
                control.y = area.y + (area.h - h) / 2 + (std::int64_t{node.y} - center.y);
                if (control.x <= area.x - w || control.x >= area.x + area.w ||
                    control.y <= area.y - h || control.y >= area.y + area.h) {
                    control.bounds = {};
                    return;
                }
            } else {
                const auto fit = [](int value, int low, int high, int span) {
                    return low == high ? span / 2 : int(span * (double(value) - low) / (double(high) - low));
                };
                const auto &area = layout.fitted;
                control.x = area.x + fit(node.x, minimum.x, maximum.x, area.w - w);
                control.y = area.y + fit(node.y, minimum.y, maximum.y, area.h - h);
            }
            control.bounds = {static_cast<int>(control.x), static_cast<int>(control.y), w, h};
        }
        void draw(SDL_Renderer &renderer, ButtonBackgrounds &backgrounds, RemoteTextPainter &painter,
                  const ButtonManager &buttons, std::span<const std::uint32_t> path,
                  std::optional<std::uint32_t> administratorNode,
                  const RemoteText *status) const;
        void reset() {
            current = selected = inspected = root;
            preview.reset();
            centerOnCurrent();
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
    const Entry landing;
    bool passwordAvailable = false, bankAdministration = false, bankOpening = false;
    std::shared_ptr<HighSecurityPresentation> source;
    std::optional<AdministrationAccess> administrationAccess;
    std::optional<TopicAccess> topicAccess;
    std::optional<LanView> lan;
    std::string company;
    std::unique_ptr<ViewList> view;
    std::optional<GameEntry::Form> form;
    bool dialUpEntry = false;
    bool closedSite = false;
    static constexpr std::string_view previewRoute = "lan.preview";
    static constexpr std::string_view statusRoute = "lan.status";
    static constexpr SDL_Rect subtitleBounds{54, 120, 410, 25}, bodyBounds{54, 163, 395, 100};
    struct EntryStatus {
        RemoteText title;
        LanView::NodeStatusPage page;
    };
    using EntryPages = std::map<std::uint32_t, EntryStatus>;
    EntryPages entries;
    std::optional<PublicServiceRequest> request;
    std::string requestedTopic;
    std::optional<std::uint32_t> requestedPersonalMessage;
    std::optional<std::string> error;
    State(SDL_Renderer &r,const CatalogLoginData &s,ButtonManager &b,MessageBox &m,GameSession &game,
          const SessionState &snapshot,std::uint32_t time,Entry entry,std::optional<AdministrationAccess> a,
          std::optional<TopicAccess> details)
        : shared(s),session(game),renderer(r),buttons(b),
          controls(s.data,s.content->catalogs(),s.assets->fonts,s.locale,s.localized,{&b,&m}),
          painter(r,s.assets->fonts,s.assets->theme),backgrounds(r,s.assets->theme),route(snapshot.route),
          roles(snapshot.initializedWorld),revision(game.revision()),now(time),startedAt(time),
          reference(!s.localized && s.locale=="en"), landing(entry) {
        const auto target=publicServiceKind(snapshot,route.empty()?"":route.back());
        if (!snapshot.connected || route.size() < 2 || !target)
            throw std::logic_error("Public service page requires its prepared destination");
        kind = *target;
        welcome = entry == Entry::Welcome;
        if ((welcome && kind == PublicServiceKind::Bank) ||
            (entry == Entry::BankMenu && kind != PublicServiceKind::Bank))
            throw std::logic_error("Public landing does not match the service");
        if ((kind == PublicServiceKind::Company || kind == PublicServiceKind::LanRouter ||
             staticNotice()) && !welcome)
            throw std::logic_error("Entry-only service requires its initial screen");
        administrationAccess = std::move(a);
        if ((entry == Entry::Administration) != administrationAccess.has_value())
            throw std::logic_error("Public administration requires matching access");
        const auto *computer=snapshot.computerAt(route.back());
        closedSite = computer && computer->siteNotice.has_value();
        const bool indexed = hasTopicIndex(kind);
        if (details && !indexed) throw std::logic_error("Service has no topic index");
        topicAccess = std::move(details);
        if (topicAccess && topicAccess->personalMessage && !personalMailPage())
            throw std::logic_error("Personal message requires its Mail settings page");
        if (topicAccess && (kind == PublicServiceKind::Andromeda ? topicAccess->principal || !topicAccess->topicsPermitted
                                                               : !topicAccess->principal))
            throw std::logic_error("Topic authority does not belong to this service");
        if (indexed &&
            (entry == Entry::Administration || topicAccess.has_value() == welcome ||
             ((kind == PublicServiceKind::Protovision || kind == PublicServiceKind::PlotPersonal) && welcome) ||
             (topicAccess && !topicAccess->topic.empty() && !topicAccess->topicsPermitted)))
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
            if (administrationAccess && !bankAdministration)
                throw std::logic_error("Bank administration requires its captured parent");
            customer = snapshot.findFinancialBank(route.back()) != nullptr;
            bankOpening = snapshot.canAddPlayerBankAccount(route.back()) &&
                (entry == Entry::BankMenu || game.canOpenBankAccount());
            company = computer ? computer->company : formatSessionText(*s.content, s.locale, snapshot.findHost(route.back())->owner);
        }
    }
    const auto &registrations() const {
        return view ? view->registrations() : controls.registrations();
    }
    bool registered() const {
        const auto present = [&](const auto &button) { return buttons.contains(button); };
        return std::ranges::all_of(registrations(), present) &&
            (!lan || !lan->transmitter || std::ranges::all_of(lan->transmitter->panel->view.registrations(), present));
    }
    bool current() const {
        const auto *state=session.state();
        if (!(state && state->bootComplete && session.revision() == revision && state->connected &&
               (lan ? lanEpoch && session.lanConnectionEpoch() == lanEpoch : session.remoteAccessEpoch() == access) &&
               state->route == route &&
               state->initializedWorld == roles && publicServiceKind(*state, route.back()) == kind)) return false;
        if (!administrationAccess && (!topicAccess || !topicAccess->principal)) return true;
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
    bool briefingPage() const {
        return kind == PublicServiceKind::Protovision && topicAccess && topicAccess->topic == "briefing";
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
    std::string_view siteKey() const {
        if (kind == PublicServiceKind::Andromeda) return "andromeda";
        if (kind == PublicServiceKind::PlotPersonal) return "plot-personal";
        return initializedComputerRoleName(*roles->role(route.back()));
    }
    CatalogSelection lookup(std::string_view key) const {
        const auto id = "hacker-elite:public-service.lan-router." + std::string(key);
        return shared.content->catalogs().lookup(shared.locale, id);
    }
    RemoteText prepare(std::string_view key,RemoteTextStyle style,SDL_Rect bounds) const {
        return prepareRemoteText(shared.data,shared.assets->fonts,lookup(key),style,bounds,reference);
    }
    void mailModel(ViewList::Model &model, const SessionState &snapshot) {
        std::vector<std::uint32_t> rows;
        std::vector<const SessionPersonalMail *> messages;
        const auto selected = topicAccess->personalMessage;
        for (const auto &row : snapshot.personalMail) {
            if (!pendingPersonalMail(row)) continue;
            rows.push_back(row.id);
            if (!selected || row.id == *selected) messages.push_back(&row);
        }
        if (selected && messages.empty()) throw std::logic_error("Personal message is no longer pending");
        topicAccess->personalMailRows = std::move(rows);
        model.extra = {company};
        model.hasSelection = selected.has_value();
        model.selected = [selected](int) { return selected.has_value(); };
        model.count = int(messages.size());
        model.value = [messages](int index, std::string_view field, int) {
            const auto &message = *messages.at(index - 1);
            if (field == "id") return std::to_string(message.id);
            if (field == "recipient") return message.recipient;
            throw std::invalid_argument("Unknown mail value");
        };
        model.cell = [this, messages, selected](int index, std::string_view field) {
            const auto &message = *messages.at(index - 1);
            if (field != "subject" && !(selected && field == "body"))
                throw std::invalid_argument("Unknown mail text");
            return formatSessionTextSelection(form->content, shared.locale,
                                              field == "subject" ? message.subject : message.body);
        };
    }
    void mailAction(const ViewCommand &command) {
        const auto &[name, argument] = command;
        const bool reading = topicAccess->personalMessage.has_value();
        if (argument.empty() && name == (reading ? "back" : "menu")) {
            request = reading ? PublicServiceRequest::BackToPersonalMail : PublicServiceRequest::Menu;
            return;
        }
        if (reading && name == "line") {
            int first = 0;
            const auto end = argument.data() + argument.size();
            const auto parsed = std::from_chars(argument.data(), end, first);
            if (parsed.ec != std::errc{} || parsed.ptr != end) throw std::runtime_error("Invalid text offset");
            view->showLines(first);
            return;
        }
        if (!reading && (name == "view" || name == "cancel")) {
            for (const auto &message : session.state()->personalMail) {
                if (pendingPersonalMail(message) && std::to_string(message.id) == argument) {
                    requestedPersonalMessage = message.id;
                    request = name == "view" ? PublicServiceRequest::ViewPersonalMail : PublicServiceRequest::CancelPersonalMail;
                    return;
                }
            }
        }
        throw std::runtime_error("Invalid personal mail command");
    }
    std::string viewSite() const {
        if (kind == PublicServiceKind::AccessTerminal) return "access-terminal";
        if (kind == PublicServiceKind::FixedNotice) return closedSite ? "closed-site" : std::string(siteKey());
        if (topicAccess ||
            (welcome && (kind == PublicServiceKind::Andromeda || kind == PublicServiceKind::Introversion)))
            return std::string(siteKey());
        if (kind == PublicServiceKind::Bank) return "bank";
        if (kind == PublicServiceKind::Company) return "company";
        if (kind == PublicServiceKind::InterNic) return "internic";
        if (kind == PublicServiceKind::StockMarket) return "stock-market";
        return {};
    }
    std::string topicRoute(std::string_view id) const {
        return std::string(siteKey()) + ".topic." + std::string(id);
    }
    bool allowedTopic(const std::string &id) const {
        if (!topicAccess->topicsPermitted || id.empty()) return false;
        if (kind == PublicServiceKind::PlotPersonal) return id == "files" || id == "mail";
        if (kind == PublicServiceKind::Protovision && id == "simulation") return false;
        return !GameEntry::lookup(form->content, topicRoute(id)).target.empty();
    }
    std::optional<PublicServiceRequest> destination(std::string_view name) const {
        if (staticNotice()) return {};
        using enum PublicServiceRequest;
        if (welcome) {
            if (kind == PublicServiceKind::Company && name == "contacts") return About;
            if (kind == PublicServiceKind::Introversion && name == "password") return Password;
            if (name == "menu" && (kind == PublicServiceKind::InterNic || kind == PublicServiceKind::StockMarket ||
                                   kind == PublicServiceKind::Andromeda))
                return Menu;
        } else if (administrationAccess) {
            if (name == "menu") return Menu;
            if (name == "logs" && administrationAccess->logsPermitted) return Logs;
            if (name == "records" && kind == PublicServiceKind::Bank && administrationAccess->recordsPermitted)
                return Records;
        } else if (name == "unavailable") {
            return Unavailable;
        } else if (kind == PublicServiceKind::Bank) {
            if (name == "contacts") return About;
            if (name == "open-account" && bankOpening) return BankOpen;
            if (name == "customer" && customer) return Manage;
            if (name == "administration" && bankAdministration) return Administration;
        } else if (kind == PublicServiceKind::InterNic) {
            if (name == "directory") return Browse;
            if (name == "password" && passwordAvailable) return Password;
        } else if (kind == PublicServiceKind::StockMarket) {
            if (name == "login") return StockLogin;
            if (name == "register") return StockRegister;
            if (name == "information") return StockInformation;
        }
        return {};
    }
    ViewAction dispatch(const Engine::Input &input, bool repeated) const {
        const bool running = session.state()->speed > 0;
        if (simulationPage()) {
            const auto action = GameEntry::handle(form->content, form->operation, input, repeated);
            if (action.empty()) return {};
            const std::array<ScriptValue, 3> args{form->page, action, running};
            return view->handleEffects(args, now);
        }
        if (personalMailPage()) {
            const auto page = view->textWindow();
            return form->dispatch(input, running, repeated, topicAccess->personalMessage.has_value(),
                                  std::int64_t(page.first), std::int64_t(page.capacity), std::int64_t(page.last));
        }
        if (topicPage()) return form->dispatch(input, running, repeated, viewSite(), topicAccess->topic);
        if (welcome || topicAccess) return form->dispatch(input, running, repeated, viewSite());
        return form->dispatch(input, running, repeated, viewSite(), administrationAccess.has_value());
    }
    bool viewAction(const Engine::Input &input, bool repeated = false) {
        if (!live() || controls.messages().visible() || request) return false;
        try {
            const auto [next, command] = dispatch(input, repeated);
            if (!command) return !next.empty();
            if (simulationPage()) {
                if (command->name != "close" || !command->argument.empty())
                    throw std::runtime_error("Invalid exercise command");
                request = PublicServiceRequest::CloseSimulation;
                return true;
            }
            if (personalMailPage()) {
                mailAction(*command);
                return true;
            }
            if (topicPage()) {
                if (command->name == "menu" && command->argument.empty())
                    request = PublicServiceRequest::Menu;
                else if (command->name == "exercise" && briefingPage() && view->revealedButton(command->argument))
                    request = PublicServiceRequest::OpenSimulation;
                else
                    throw std::runtime_error("Invalid service topic return");
                return true;
            }
            if (topicAccess) {
                if (command->name != "topic" || !allowedTopic(command->argument))
                    throw std::runtime_error("Invalid service topic");
                requestedTopic = command->argument;
                request = PublicServiceRequest::Topic;
                return true;
            }
            if (welcome && command->argument.empty()) request = destination(command->name);
            if (!welcome && command->name == "select") request = destination(command->argument);
            if (!request) throw std::runtime_error(welcome ? "Invalid public welcome destination" :
                                                           "Invalid public menu destination");
        } catch (const std::exception &failure) {
            error = failure.what();
        }
        return true;
    }
    static const SessionText &noticeText(const SessionComputer::SiteNotice &notice, std::string_view field) {
        if (field == "title") return notice.title;
        if (field == "subtitle") return notice.subtitle;
        if (field == "body") return notice.body;
        throw std::invalid_argument("Unknown notice field");
    }
    void presentView(const SessionState &snapshot, const GameEntry::SelectView &select, const std::string &site) {
        ViewList::Model model{0, false, false, {}, {}};
        model.layout = ViewList::Layout::Form;
        if (staticNotice()) {
            form.emplace(*shared.content, select, "service.notice", "", "Service notice");
            model.extra = {site, company};
            if (closedSite) {
                const auto &notice = snapshot.computerAt(route.back())->siteNotice.value();
                model.cell = [this, &notice](int, std::string_view field) {
                    return formatSessionTextSelection(*shared.content, shared.locale, noticeText(notice, field));
                };
            }
        } else if (welcome) {
            form.emplace(*shared.content, select, site + ".public-welcome", "", "Public welcome");
            const auto *computer = kind == PublicServiceKind::Company ? snapshot.computerAt(route.back()) : nullptr;
            model.extra = {site, computer ? computer->company : "", computer ? computer->name : ""};
        } else if (simulationPage()) {
            form.emplace(*shared.content, select, site + ".exercise", "", "Exercise");
        } else if (personalMailPage()) {
            form.emplace(*shared.content, select, topicRoute("mail"), "", "Mail settings");
            mailModel(model, snapshot);
        } else if (topicPage()) {
            const auto *index = select ? select(site + ".topic-index") : nullptr;
            form.emplace(index ? *index : *shared.content, select, topicRoute(topicAccess->topic), "", "Service topic");
            model.extra = {site, topicAccess->topic};
        } else if (topicAccess) {
            form.emplace(*shared.content, select, site + ".topic-index", "", "Topic index");
            model.extra = {site, company, topicAccess->topicsPermitted};
            model.bindings.push_back({"permitted", {ScriptKind::String}, ScriptKind::Boolean, [this](auto args) {
                return allowedTopic(std::get<std::string>(args[0]));
            }});
        } else {
            const auto operation = site + (administrationAccess ? ".public-admin" : ".public-menu");
            form.emplace(*shared.content, select, operation, "", "Public menu");
            model.extra = {site, administrationAccess.has_value(), company};
            model.bindings.push_back({"permitted", {ScriptKind::String}, ScriptKind::Boolean, [this](auto args) {
                return destination(std::get<std::string>(args[0])).has_value();
            }});
        }
        view = std::make_unique<ViewList>(renderer, ViewSource(shared, form->content), buttons, controls.messages(),
            form->target, [weak = self](const std::string &action, int) {
                if (const auto owner = weak.lock()) owner->viewAction({"action", action});
            });
        view->compose(form->page, route.back(), model, now);
        if (simulationPage() && std::ranges::none_of(view->registrations(), [&](const auto &button) {
            return button->bounds.w == 1024 && button->bounds.h == 768 && view->inputRegion(button->id());
        })) throw std::runtime_error("Exercise requires a full-window input region");
    }
    EntryStatus composeEntry(const GameEntry::Form &status, const LanNode *node,
                             const std::string &address) {
        ViewList::Model model{0, false, false, {}, {}};
        model.layout = ViewList::Layout::Form;
        model.extra = {company, lanViewKind(node ? node->kind : LanNodeKind::Router),
                       node && node->authoredNote ? *node->authoredNote : ""};
        model.cell = [&](int, std::string_view field) -> std::optional<CatalogSelection> {
            if (field != "note") throw std::invalid_argument("Unknown LAN status field");
            if (!node || !node->faxNote) return {};
            return formatSessionTextSelection(status.content, shared.locale, *node->faxNote);
        };
        ButtonManager staging;
        ViewList layout(renderer, ViewSource(shared, status.content), staging, controls.messages(),
                        status.target, now, {});
        layout.compose(status.page, address, model, now);
        auto title = layout.takeLabel("messagescreen_maintitle");
        auto subtitle = layout.takeLabel("messagescreen_subtitle");
        auto body = layout.takeLabel("messagescreen_message");
        if (layout.registrations().size() != 3 || title.duration || subtitle.duration)
            throw std::runtime_error("LAN status requires three labels with only the body timed");
        return {std::move(title.text), {std::move(body.source), {}, std::move(subtitle.text), {},
                                        std::move(body.text), {}, body.duration}};
    }
    EntryPages entryPages(const SessionState &snapshot, const GameEntry::SelectView &select) {
        GameEntry::Form status(*shared.content, select, statusRoute, "", "LAN status");
        EntryPages pages;
        if (!lan) {
            const auto &topology = snapshot.computerAt(route.back())->lanTopology;
            const auto &location = *snapshot.findHost(route.back());
            const LanNode *entry = nullptr;
            if (topology) entry = dialUpEntry ? topology->find(location.lanDialUp->node) : &topology->entry();
            pages.emplace(0, composeEntry(status, entry, route.back()));
        } else {
            for (const auto &node : lan->topology.nodes) {
                if (node.kind == LanNodeKind::Modem || node.kind == LanNodeKind::FileServer ||
                    node.kind == LanNodeKind::Terminal || node.kind == LanNodeKind::Authentication ||
                    node.kind == LanNodeKind::IsolationBridge)
                    continue;
                pages.emplace(node.id, composeEntry(status, &node, route.back()));
            }
            for (const auto &location : snapshot.hosts) {
                if (!location.lanDialUp || location.lanDialUp->computer != snapshot.computerAddressAt(route.back())) continue;
                const auto id = location.lanDialUp->node;
                pages.emplace(id, composeEntry(status, lan->topology.find(id), location.address));
            }
        }
        return pages;
    }
    const EntryStatus *entryStatus() const {
        if (entries.empty()) return nullptr;
        if (!lan) return &entries.at(0);
        const auto &node = displayedLanNode();
        if (node.kind == LanNodeKind::Modem && displayedLanPasswordPending()) return nullptr;
        const auto found = entries.find(node.id);
        return found == entries.end() ? nullptr : &found->second;
    }
    const RemoteText &lanTitle() const {
        if (const auto *entry = entryStatus()) return entry->title;
        return entries.at(lan->root).title;
    }
    void present(const SessionState &snapshot, const GameEntry::SelectView &select) {
        if (const auto site = viewSite(); !site.empty()) {
            presentView(snapshot, select, site);
            return;
        }
        if (kind != PublicServiceKind::LanRouter) throw std::logic_error("Missing public service view");
        entries = entryPages(snapshot, select);
        controls.add("messagescreen_maintitle", {});
        controls.add("messagescreen_subtitle", {});
        controls.add("messagescreen_message", {});
        if (lan) presentLan(snapshot, select);
        else syncLanPage();
    }
    template<class F> void lanAction(const std::shared_ptr<Button> &button, F operation) {
        button->on(PointerAction::Down, [weak = self](Button &control) {
            if (const auto s = weak.lock(); s && s->live() && !s->controls.messages().visible()) {
                const auto button = s->buttons.get(control.id());
                if (button.get() == &control) s->buttons.press(button);
            }
        });
        button->on(PointerAction::Up, [weak = self, operation](Button &control) {
            if (const auto s = weak.lock(); s && !SDL_RectsEqual(&control.bounds, &LanView::hiddenBounds) &&
                s->buttons.get(control.id()).get() == &control && s->live() && !s->controls.messages().visible()) {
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
        case LanPursuitPhase::Alert: return &lan->layout.pursuitAlert;
        case LanPursuitPhase::Following: return &lan->layout.pursuitFollowing;
        case LanPursuitPhase::Caught: return &lan->layout.pursuitCaught;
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
        const bool showRemotePage = !lan->open && !lan->parked;
        const auto displayedKind = displayedLanNode().kind;
        setStatusBounds(lan->parked);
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
        if (lan->transmitter) lan->transmitter->panel->show(showRemotePage && showsRadioTransmitter());
        if (lan->mainServerGate)
            lan->mainServerGate->bounds = showRemotePage && displayedKind == LanNodeKind::MainServer
                ? lan->mainServerOk->bounds : hidden;
        if (lan->logServerGate)
            lan->logServerGate->bounds = showRemotePage && displayedKind == LanNodeKind::LogServer
                ? lan->logServerOk->bounds : hidden;
        const auto &panel = lan->fullSize ? lan->layout.full : lan->layout.overview;
        lan->overlay->bounds = lan->open ? panel : hidden;
        if (lan->open) buttons.bringToFront(lan->overlay->id());
        syncLanPursuitLabel();
        std::optional<std::size_t> inspected;
        const auto &bridge = lan->topology.find(lan->inspected)->isolationBridge;
        for (auto &node : lan->nodes) {
            const auto level = lan->visibility(*node.node);
            const bool visible = lan->open && level;
            const auto *role = lan->open ? lan->layout.bridgeLabel(*node.node, bridge) : nullptr;
            const auto &label = level == 2 ? lan->layout.rows[node.row].known : lan->layout.unknown;
            const auto *caption = role ? role : &label;
            if (lan->open) lan->project(node);
            const auto &area = node.bounds;
            if (visible || role) node.caption = positioned(*caption, area);
            else node.caption.reset();
            if (level) node.button->caption = caption->text;
            else node.button->caption.clear();
            auto bounds = area;
            bool hittable = visible;
            if (visible && lan->fullSize) {
                SDL_Rect clipped;
                hittable = SDL_GetRectIntersection(&bounds, &lan->layout.viewport, &clipped);
                // ButtonManager treats the last pixel as inclusive, even for a one-pixel hit area.
                if (hittable) bounds = {clipped.x, clipped.y, clipped.w - 1, clipped.h - 1};
            }
            node.button->bounds = hittable ? bounds : hidden;
            if (hittable) buttons.bringToFront(node.button->id());
            if (visible && node.node->id == lan->inspected) inspected = node.row;
        }
        if (inspected) {
            if (!lan->preview) lan->preview.emplace(shared, lan->layout, *inspected, now, now);
            const auto &heading = lan->layout.rows[*inspected].heading;
            lan->previewLabel->bounds = heading.bounds;
            lan->previewLabel->caption = heading.text;
            lan->detailLabel->bounds = lan->preview->visible.bounds;
            lan->detailLabel->caption = lan->preview->visible.text;
        } else {
            lan->preview.reset();
            lan->previewLabel->bounds = hidden;
            lan->previewLabel->caption.clear();
            lan->detailLabel->bounds = hidden;
            lan->detailLabel->caption.clear();
        }
        const LanView::Mode mode{lan->fullSize, lan->open && session.lanPath().size() > 1, lan->selected != lan->current};
        for (auto &control : lan->layout.controls) {
            const auto variant = control.variants.find(mode);
            control.visible = lan->open && variant != control.variants.end() ? variant->second.get() : nullptr;
            if (!control.visible) {
                control.button->caption.clear();
                control.button->bounds = hidden;
                continue;
            }
            const auto &caption = control.visible->caption;
            control.button->bounds = caption.bounds;
            control.button->caption = caption.text;
            buttons.bringToFront(control.id);
        }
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
    void setStatusBounds(bool parked) {
        buttons.get("messagescreen_maintitle")->bounds = parked ? LanView::hiddenBounds : lanTitle().bounds;
        buttons.get("messagescreen_subtitle")->bounds = parked ? LanView::hiddenBounds : lanSubtitle().bounds;
        buttons.get("messagescreen_message")->bounds = parked ? LanView::hiddenBounds : lanBody().bounds;
    }
    const RemoteText &lanSubtitle() const {
        if (const auto *entry = entryStatus()) return entry->page.subtitle;
        const auto &node = displayedLanNode();
        const auto kind = node.kind;
        if (kind == LanNodeKind::Terminal)
            return displayedLanPasswordPending() ? lan->guardedSubtitle : lan->terminal->subtitle;
        if (kind == LanNodeKind::Authentication)
            return nodeStatusAccepted() ? lan->authentication->subtitle : lan->guardedSubtitle;
        if (kind == LanNodeKind::IsolationBridge) return lan->bridge->subtitle;
        if (kind == LanNodeKind::Modem) return lan->guardedSubtitle;
        throw std::logic_error("Unknown LAN subtitle");
    }
    const RemoteText &lanBody() const {
        if (const auto *page = nodeStatusPage()) return page->visibleBody;
        const auto kind = displayedLanNode().kind;
        if (kind == LanNodeKind::IsolationBridge) return lan->bridge->body;
        if (kind == LanNodeKind::Modem && displayedLanPasswordPending()) return *lan->guarded;
        throw std::logic_error("Unknown LAN node");
    }
    RemoteText statusText(const CatalogSelection &selection, bool authoredNote = false) const {
        const auto style = authoredNote ? RemoteTextStyle::ClippedBody : RemoteTextStyle::Body;
        return prepareRemoteText(shared.data, shared.assets->fonts, selection, style, {54, 163, 395, 200}, reference);
    }
    const LanView::NodeStatusPage *nodeStatusPage() const {
        if (const auto *entry = entryStatus()) return &entry->page;
        if (!lan) return nullptr;
        const auto &node = displayedLanNode();
        if (node.kind == LanNodeKind::Authentication) return &*lan->authentication;
        return node.kind == LanNodeKind::Terminal ? &*lan->terminal : nullptr;
    }
    LanView::NodeStatusPage *nodeStatusPage() {
        return const_cast<LanView::NodeStatusPage *>(std::as_const(*this).nodeStatusPage());
    }
    bool nodeStatusAccepted() const {
        if (!lan) return false;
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
    void prepareStatusBody(LanView::NodeStatusPage &page) const {
        auto value = nodeStatusBody(page);
        if (page.reveal) value.message.text = page.reveal->text();
        const auto &body = page.visibleBody;
        if (entryStatus()) {
            page.visibleBody = prepareRemoteText(shared.data, shared.assets->fonts, value, body.style,
                                                 body.bounds, body.legacy);
        } else {
            const bool annotated = nodeStatusAccepted() && displayedLanNode().authoredNote.has_value();
            page.visibleBody = statusText(value, annotated);
        }
    }
    void startStatus(LanView::NodeStatusPage &page, std::uint32_t start, std::uint32_t time) const {
        page.reveal.reset();
        if (page.duration && (!lan || displayedLanNode().kind != LanNodeKind::Authentication || !nodeStatusAccepted())) {
            page.reveal.emplace(shared.data);
            page.reveal->start(nodeStatusBody(page).message.text, start, page.duration);
            if (start != time) page.reveal->update(time);
        }
        prepareStatusBody(page);
    }
    void publishStatus() {
        buttons.get("messagescreen_maintitle")->caption = lanTitle().text;
        buttons.get("messagescreen_subtitle")->caption = lanSubtitle().text;
        buttons.get("messagescreen_message")->caption = lanBody().text;
    }
    void syncLanPage() {
        if (lan && (!showsRadioTransmitter() || lan->parked)) resetRadio();
        if (auto *page = nodeStatusPage(); page && (!lan || !lan->parked)) {
            startedAt = now;
            startStatus(*page, now, now);
        }
        publishStatus();
        if (lan) setLanControls();
        else setStatusBounds(false);
    }
    void reloadStatus(const ContentSet &content, std::uint32_t time) {
        auto next = entryPages(*session.state(), [&content](std::string_view) { return &content; });
        startStatus(next.at(lan ? displayedLanNode().id : 0).page, startedAt, time);
        entries.swap(next);
        now = time;
        publishStatus();
        setStatusBounds(false);
    }
    using Radio = LanView::RadioPage;
    void composeRadio(LanView::RadioPanel &panel, int frequency, Radio::Status status, std::uint32_t time,
                      bool preview = false) {
        static constexpr std::array phases{"ready", "testing", "miss"};
        ViewList::Model model{0, false, false, {}, {}};
        model.layout = ViewList::Layout::Form;
        model.preview = preview;
        model.extra = {std::int64_t(frequency), std::string(phases[status])};
        panel.view.compose(panel.form.page, route.back(), model, time);
    }
    void checkRadioTransitions(LanView::RadioPanel &panel, int frequency, std::uint32_t time) {
        // Leaving the page or receiving a reply can change the caption after a session commit.
        for (const auto status : {Radio::Ready, Radio::Miss})
            composeRadio(panel, frequency, status, time, true);
    }
    void presentRadio(const GameEntry::SelectView &select, std::uint32_t time) {
        auto &radio = *lan->transmitter;
        auto panel = std::make_unique<LanView::RadioPanel>(shared, select, renderer, buttons, controls.messages(), time,
            [this](const auto &button, std::string action) {
                lanAction(button, [action = std::move(action)](State &s) { s.radioAction({"action", action}); });
            });
        composeRadio(*panel, session.lanRadioFrequency(), radio.current, time);
        checkRadioTransitions(*panel, session.lanRadioFrequency(), time);
        for (const auto &control : panel->view.registrations()) panel->bounds.push_back(control->bounds);
        radio.panel = std::move(panel);
    }
    void setRadioStatus(Radio::Status status) {
        auto &radio = *lan->transmitter;
        if (radio.current == status) return;
        auto &panel = *radio.panel;
        struct Restore {
            LanView::RadioPanel &panel;
            bool visible;
            ~Restore() { panel.show(visible); }
        } restore{panel, !lan->open && !lan->parked && showsRadioTransmitter()};
        panel.show(true);
        composeRadio(panel, session.lanRadioFrequency(), status, now);
        radio.current = status;
    }
    void resetRadio() {
        if (!lan->transmitter) return;
        lan->transmitter->signalDeadlines.clear();
        lan->transmitter->waits = 0;
        setRadioStatus(Radio::Ready);
    }
    void radioReply() {
        auto &radio = *lan->transmitter;
        setRadioStatus(Radio::Miss);
        try {
            if (!session.connectLanRadio(*shared.content)) return;
        } catch (...) {
            radio.signalDeadlines.clear();
            error = "LAN radio selection failed";
            return;
        }
        lan->current = lan->selected = session.currentLanNode()->id;
        lan->retainedPage.reset();
        lan->open = false;
        refreshLan();
        syncLanPage();
    }
    static int radioArgument(const std::string &argument) {
        int value = 0;
        const auto end = argument.data() + argument.size();
        const auto parsed = std::from_chars(argument.data(), end, value);
        if (parsed.ec != std::errc{} || parsed.ptr != end) throw std::runtime_error("Invalid LAN radio argument");
        return value;
    }
    bool scheduleRadioWait(const ViewCommand &command) {
        if (command.name == "reply" && command.argument.empty()) return false;
        if (command.name != "after") throw std::runtime_error("Unknown LAN radio signal command");
        auto &radio = *lan->transmitter;
        const auto delay = radioArgument(command.argument);
        if (delay <= 0 || radio.signalDeadlines.size() >= 256) throw std::runtime_error("Invalid LAN radio timer");
        setRadioStatus(Radio::Testing);
        radio.signalDeadlines.push_back(now + delay);
        ++radio.waits;
        return true;
    }
    bool radioAction(const Engine::Input &input, bool repeated = false) {
        auto &radio = *lan->transmitter;
        auto &panel = *radio.panel;
        const auto frequency = session.lanRadioFrequency();
        const auto result = panel.form.dispatch(input, session.state()->speed > 0, repeated,
                                                std::int64_t(frequency), radio.waits);
        if (!result.command) return !result.state.empty();
        if (result.command->name == "tune") {
            const int next = radioArgument(result.command->argument);
            if (next < lanRadioMinFrequency || next > lanRadioMaxFrequency || std::abs(next - frequency) > 10)
                throw std::runtime_error("Invalid LAN radio tuning");
            checkRadioTransitions(panel, next, now);
            composeRadio(panel, next, radio.current, now);
            session.adjustLanRadioFrequency(next - frequency);
        } else if (!scheduleRadioWait(*result.command)) {
            radioReply();
        }
        return true;
    }
    void updateRadio() {
        if (!showsRadioTransmitter() || lan->parked) return;
        auto &radio = *lan->transmitter;
        auto &deadlines = radio.signalDeadlines;
        const auto expired = [&](std::uint32_t deadline) { return std::int32_t(now - deadline) > 0; };
        for (auto next = std::ranges::find_if(deadlines, expired); next != deadlines.end();
             next = std::ranges::find_if(deadlines, expired)) {
            deadlines.erase(next);
            try {
                const auto &form = radio.panel->form;
                const std::array<ScriptValue, 5> args{
                    form.page, std::string("timer"), session.state()->speed > 0,
                    std::int64_t(session.lanRadioFrequency()), radio.waits
                };
                const auto result = form.submit(args);
                if (!result.command) throw std::runtime_error("Missing LAN radio timer command");
                if (scheduleRadioWait(*result.command)) continue;
            } catch (...) {
                resetRadio();
                error = "LAN radio timer failed";
                return;
            }
            radioReply();
        }
        // The miss caption resets the sequence after the due callbacks finish.
        if (radio.current == Radio::Miss) radio.waits = 0;
    }
    CatalogSelection radioNote(int frequency) const {
        return shared.content->catalogs().format(shared.locale, "hacker-elite:public-service.lan-router.radio.note",
            {{"ghz", std::int64_t(frequency / 10)}, {"tenth", std::int64_t(frequency % 10)}});
    }
    void selectLanNode(const LanNode &node, const SDL_Rect *hit = nullptr) {
        const auto level = lan->visibility(node);
        if (!level) return;
        const auto path = session.lanPath();
        const auto &form = *lan->layout.form;
        const std::array<ScriptValue, 6> args{
            form.page, std::string(hit ? "node" : "open-node"), lan->fullSize,
            lanViewKind(node.kind), std::int64_t(level), std::ranges::find(path, node.id) != path.end()
        };
        const auto result = form.submit(args);
        if (!result.command) return;
        const auto &[name, argument] = *result.command;
        if (!argument.empty() && (!hit || argument != "target"))
            throw std::runtime_error("Invalid LAN node target");
        if (name != "inspect") {
            if (level != 2 || (name != "select" && name != "extend"))
                throw std::runtime_error("Invalid LAN node selection");
            if (name == "extend") {
                std::vector<std::uint32_t> candidate(path.begin(), path.end());
                candidate.push_back(node.id);
                session.stageLanPath(candidate);
            }
            lan->selected = node.id;
        }
        lan->inspected = node.id;
        lan->preview.reset();
        if (argument == "target") {
            if (const auto *tasks = session.tasks(); tasks && tasks->selected())
                session.targetLanTool(tasks->selected(), node.id, {hit->x - 20, hit->y + hit->h + 5});
        }
    }
    void openLanViewAtCurrent() {
        selectLanNode(*lan->topology.find(lan->current));
        lan->centerOnCurrent();
        lan->open = true;
    }
    void setLanNode(bool reset) {
        if (reset) {
            if (!session.resetLanPath()) return;
            lan->reset();
            lan->open = true;
        } else {
            const auto path = session.lanPath();
            const auto afterSelection = std::ranges::find(path | std::views::reverse, lan->selected).base();
            if (afterSelection == path.begin() || lan->selected == lan->current) return;
            const bool hasEntryPage = lan->topology.find(lan->selected)->kind != LanNodeKind::FileServer;
            std::optional<LanView::RetainedPage> previousPage;
            if (!hasEntryPage) {
                previousPage = lan->retainedPage;
                if (!previousPage)
                    previousPage.emplace(lan->current, displayedLanPasswordPending(), nodeStatusAccepted());
            }
            if (!session.enterLanNode({path.begin(), afterSelection})) return;
            lan->current = lan->selected;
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
    void mapAction(const std::string &id) {
        const auto *control = lan->layout.find(id);
        if (!lan->open || !control || !control->visible) return;
        const auto &form = *lan->layout.form;
        const std::array<ScriptValue, 3> args{form.page, control->visible->action, lan->fullSize};
        const auto result = form.submit(args);
        if (!result.command) return;
        const auto &[name, argument] = *result.command;
        if (name == "pan-x" || name == "pan-y") {
            int step = 0;
            const auto end = argument.data() + argument.size();
            const auto parsed = std::from_chars(argument.data(), end, step);
            if (!lan->fullSize || parsed.ec != std::errc{} || parsed.ptr != end)
                throw std::runtime_error("Invalid LAN pan");
            lan->pan(name == "pan-x" ? step : 0, name == "pan-y" ? step : 0);
        } else if (!argument.empty()) {
            throw std::runtime_error("Unexpected LAN command argument");
        } else if (name == "close") {
            lan->open = false;
        } else if (name == "back") {
            const auto path = session.lanPath();
            if (path.size() <= 1) return;
            const auto shorter = path.first(path.size() - 1);
            const auto tail = shorter.back();
            if (session.stageLanPath(shorter)) lan->selected = tail;
        } else if (name == "reset") {
            if (session.lanPath().size() > 1) setLanNode(true);
            return;
        } else if (name == "connect") {
            return setLanNode(false);
        } else if (name == "full-size" || name == "fit-map") {
            lan->fullSize = name == "full-size";
            lan->centerOnCurrent();
        } else {
            throw std::runtime_error("Unknown LAN command");
        }
        setLanControls();
    }
    LanView::Layout composeMap(const GameEntry::SelectView &select) {
        LanView::Layout layout;
        layout.form = std::make_unique<GameEntry::Form>(*shared.content, select, previewRoute, "", "LAN preview");
        const auto &form = *layout.form;
        const auto &variants = lan->variants;
        ViewList::Model model{int(variants.size()), false, false, {}, {}};
        model.layout = ViewList::Layout::Form;
        model.value = [&](int index, std::string_view field, int) {
            if (field != "kind") throw std::invalid_argument("Unknown LAN preview field");
            return lanViewKind(variants.at(index - 1).kind);
        };
        model.number = [&](int index, std::string_view field) {
            if (field != "subnet") throw std::invalid_argument("Unknown LAN preview flag");
            return variants.at(index - 1).subnet ? 1 : 0;
        };
        model.extra = {lan->bridge.has_value()};
        ButtonManager staging;
        std::map<std::string, std::shared_ptr<LanView::Command>> actions;
        ViewList canvas(renderer, ViewSource(shared, form.content), staging, controls.messages(), form.target, now,
            [&](const auto &button, std::string action) {
                auto command = std::make_shared<LanView::Command>();
                command->action = std::move(action);
                actions.emplace(button->id(), std::move(command));
            });
        using enum ScriptKind;
        model.bindings.push_back({"show", {String, String, Boolean, Boolean, Boolean}, Nil, [&](auto a) -> ScriptValue {
            const auto &id = std::get<std::string>(a[0]);
            const auto source = actions.find(std::get<std::string>(a[1]));
            if (!actions.contains(id) || source == actions.end())
                throw std::runtime_error("Expected a declared LAN control");
            auto *control = layout.find(id);
            if (!control) control = &layout.controls.emplace_back(id);
            const LanView::Mode mode{std::get<bool>(a[2]), std::get<bool>(a[3]), std::get<bool>(a[4])};
            if (!control->variants.emplace(mode, source->second).second)
                throw std::runtime_error("Duplicate LAN button in the same mode");
            return {};
        }});
        canvas.compose(form.page, route.back(), model, now);
        std::size_t consumed = 0;
        const auto take = [&](const std::string &id) {
            ++consumed;
            return canvas.takeLabel(id);
        };
        const auto fixed = [&](const std::string &id) {
            auto label = take(id);
            if (label.duration) throw std::runtime_error("Unexpected LAN reveal for " + id);
            return std::move(label.text);
        };
        layout.unknown = fixed("unknown");
        const auto &bounds = layout.unknown.bounds;
        if (bounds.x || bounds.y || bounds.w <= 8 || bounds.h <= 4)
            throw std::runtime_error("Invalid LAN node dimensions");
        const auto node = [&](const std::string &id) {
            auto label = fixed(id);
            if (!SDL_RectsEqual(&label.bounds, &bounds)) throw std::runtime_error("Mismatched LAN label " + id);
            return label;
        };
        const auto region = [&](const char *id) {
            if (!canvas.inputRegion(id)) throw std::runtime_error(std::string("Missing LAN region ") + id);
            ++consumed;
            return staging.get(id)->bounds;
        };
        layout.overview = region("overview");
        layout.full = region("full");
        layout.fitted = region("fitted");
        layout.viewport = region("viewport");
        const auto checkArea = [&](const SDL_Rect &panel, const SDL_Rect &area) {
            SDL_Rect inside;
            if (area.w < bounds.w || area.h < bounds.h || !SDL_GetRectIntersection(&panel, &area, &inside) ||
                !SDL_RectsEqual(&area, &inside))
                throw std::runtime_error("Invalid LAN projection area");
        };
        checkArea(layout.overview, layout.fitted);
        checkArea(layout.full, layout.viewport);
        layout.pursuitAlert = fixed("alert");
        layout.pursuitFollowing = fixed("following");
        layout.pursuitCaught = fixed("caught");
        if (lan->bridge)
            layout.bridge = std::array{node("lock-a"), node("lock-b"), node("lock-both")};
        for (int i = 1; i <= model.count; ++i) {
            const auto suffix = " " + std::to_string(i);
            layout.rows.push_back({node("node" + suffix), fixed("heading" + suffix),
                                   take("detail" + suffix)});
        }
        if (!actions.empty() && layout.controls.empty())
            throw std::runtime_error("Missing LAN button visibility");
        for (const auto &[id, command] : actions)
            command->caption = fixed(id);
        if (canvas.registrations().size() != consumed)
            throw std::runtime_error("Unexpected LAN preview controls");
        return layout;
    }
    void installMap(LanView::Layout layout, std::uint32_t time) {
        std::optional<LanView::Preview> preview;
        if (lan->preview)
            preview.emplace(shared, layout, lan->preview->row, lan->preview->started, time);
        auto &previous = lan->layout;
        try {
            for (auto &control : layout.controls) {
                if (const auto *old = previous.find(control.id)) {
                    control.button = old->button;
                    continue;
                }
                if (buttons.get(control.id)) throw std::runtime_error("LAN control identity conflicts");
                control.button = controls.add(control.id, LanView::hiddenBounds);
                lanAction(control.button, [id = control.id](State &s) { s.mapAction(id); });
            }
        } catch (...) {
            for (const auto &control : layout.controls)
                if (control.button && !previous.find(control.id)) controls.remove(control.button);
            throw;
        }
        for (const auto &old : previous.controls) {
            if (layout.find(old.id)) continue;
            old.button->bounds = LanView::hiddenBounds;
            controls.remove(old.button);
        }
        lan->preview = std::move(preview);
        lan->layout = std::move(layout);
        now = time;
    }
    void reloadPreview(const ContentSet &content, std::uint32_t time) {
        installMap(composeMap([&content](std::string_view) { return &content; }), time);
        setLanControls();
    }
    void presentLan(const SessionState &snapshot, const GameEntry::SelectView &select) {
        lan->guardedSubtitle = prepare("main-server.subtitle", RemoteTextStyle::Subtitle, subtitleBounds);
        const auto hasNode = [&](LanNodeKind kind) {
            return std::ranges::find(lan->topology.nodes, kind, &LanNode::kind) != lan->topology.nodes.end();
        };
        if (hasNode(LanNodeKind::Modem)) {
            lan->guarded = prepare("modem.guarded", RemoteTextStyle::Body, bodyBounds);
            lan->openPassword = prepare("modem.open", RemoteTextStyle::Button, {296, 370, 96, 24});
            lan->modemGate = controls.add("lan_modem_password", lan->openPassword->bounds);
            lan->modemGate->caption = lan->openPassword->text;
            lanAction(lan->modemGate, [](State &s) { s.request = PublicServiceRequest::LanNodePassword; });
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
                prepare(key + ".accepted.subtitle", RemoteTextStyle::Subtitle, subtitleBounds),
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
                    appendNote(radioNote(lan->topology.find(id)->receiverFrequency.value()), separator);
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
        if (hasNode(LanNodeKind::RadioTransmitter)) {
            lan->transmitter.emplace();
            presentRadio(select, now);
        }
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
            lan->bridge.emplace(LanView::BridgePage{prepare("bridge.subtitle", RemoteTextStyle::Subtitle, subtitleBounds),
                prepare("bridge.body", RemoteTextStyle::Body, bodyBounds), {}});
            lockCommands(lan->bridge->commands, "bridge", "bridge",
                         PublicServiceRequest::LanEnableBridge, PublicServiceRequest::LanDisableBridge);
        }
        lan->overlay = controls.add("lan_overlay", LanView::hiddenBounds);
        for (const auto action : {PointerAction::Down, PointerAction::Move, PointerAction::Up})
            lan->overlay->on(action, {});
        lan->previewLabel = controls.add("lan_node_preview", {});
        lan->detailLabel = controls.add("lan_node_detail", {});
        lan->pursuitLabel = controls.add("lan_pursuit_status", LanView::hiddenBounds);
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
        for (auto &node : eligible) {
            const LanView::Variant variant{node.kind, !node.validSubnets.empty()};
            const auto row = std::size_t(std::ranges::find(lan->variants, variant) - lan->variants.begin());
            if (row == lan->variants.size()) lan->variants.push_back(variant);
            auto button = controls.add("lansystem " + std::to_string(node.id), LanView::hiddenBounds);
            lanAction(button, [index = lan->nodes.size()](State &s) {
                const auto &control = s.lan->nodes[index];
                s.selectLanNode(*control.node, &control.bounds);
                s.setLanControls();
            });
            lan->nodes.push_back({&node, std::move(button), row});
        }
        installMap(composeMap(select), now);
        syncLanPage();
    }
    void drawLan() {
        if (lan->open)
            lan->draw(renderer, backgrounds, painter, buttons, session.lanPath(),
                      session.lanPursuit().administrator, lanPursuitStatus());
    }
};
void PublicServicePage::State::LanView::draw(SDL_Renderer &renderer, ButtonBackgrounds &backgrounds,
                                             RemoteTextPainter &painter, const ButtonManager &buttons,
                                             std::span<const std::uint32_t> path,
                                             std::optional<std::uint32_t> administratorNode,
                                             const RemoteText *status) const {
    const auto panel = overlay->bounds;
    const auto &mapClip = fullSize ? layout.viewport : panel;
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
            const auto &size = layout.unknown.bounds;
            if (link.anchors) {
                const auto &offset = first ? link.anchors->from : link.anchors->to;
                return SDL_FPoint{float(node.x + double(size.w) * offset.x),
                                  float(node.y + double(size.h) * offset.y)};
            }
            return SDL_FPoint{float(node.x + size.w / 2),
                              float(node.y + (link.visibility < 3 ? size.h : size.h / 2))};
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
        const auto *bridgeLabel = layout.bridgeLabel(*node.node, inspectedNode.isolationBridge);
        const bool related = controller || guard || authLock == id || bridgeLabel;
        const bool subnet = std::ranges::find(inspectedNode.validSubnets, id) != inspectedNode.validSubnets.end();
        if (!level && !related && !subnet) continue;
        const auto &bounds = node.bounds;
        SDL_Rect clip;
        if (!SDL_GetRectIntersection(&bounds, &mapClip, &clip)) continue;
        check(SDL_SetRenderClipRect(&renderer, &clip));
        if (level) {
            const auto style = node.node->id == selected ? ButtonState::Pressed :
                               std::ranges::find(path, id) != path.end() ? ButtonState::Highlighted : ButtonState::Normal;
            backgrounds.button(bounds, style);
        }
        if (node.caption) painter.draw(*node.caption, 255, &clip);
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
    if (preview) {
        painter.draw(layout.rows[preview->row].heading);
        painter.draw(preview->visible);
    }
    for (const auto &control : layout.controls) {
        if (!control.visible) continue;
        const auto &caption = control.visible->caption;
        check(SDL_SetRenderClipRect(&renderer, &caption.bounds));
        backgrounds.button(caption.bounds, buttons.state(control.button));
        painter.draw(caption);
    }
}

PublicServicePage::PublicServicePage(SDL_Renderer &r,const CatalogLoginData &s,ButtonManager &b,MessageBox &m,
    GameSession &game,const SessionState &snapshot,std::uint32_t now,Entry entry,std::optional<AdministrationAccess> access,
    std::optional<TopicAccess> topicAccess, const GameEntry::SelectView &select)
    : _state(std::make_shared<State>(r,s,b,m,game,snapshot,now,entry,std::move(access),std::move(topicAccess))) {
    _state->self=_state;
    _state->source=std::make_shared<State::Source>(_state);
    ButtonManager::Replacement replacement(b,std::span<const std::shared_ptr<Button>>{});
    _state->present(snapshot, select);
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
std::string_view PublicServicePage::routeName() const {
    if (_state->lan && _state->lan->open) return State::previewRoute;
    if (_state->showsRadioTransmitter() && !_state->lan->parked)
        return _state->lan->transmitter->panel->form.operation;
    if (_state->entryStatus() && (!_state->lan || !_state->lan->parked))
        return State::statusRoute;
    return _state->form ? _state->form->operation : std::string_view{};
}
TutorialRemotePage PublicServicePage::observation() const {
    return _state->form ? _state->form->observation : TutorialRemotePage::None;
}
void PublicServicePage::reload(const ContentSet &content, std::uint32_t now) {
    auto &s = *_state;
    if (!s.live() || s.controls.messages().visible() || s.request || (!s.view && routeName().empty()))
        throw std::logic_error("Public view is unavailable");
    if (s.lan && s.lan->open) return s.reloadPreview(content, now);
    if (s.showsRadioTransmitter()) {
        ButtonManager::Replacement replacement(s.buttons, s.lan->transmitter->panel->view.registrations());
        s.presentRadio([&content](std::string_view) { return &content; }, now);
        s.now = now;
        replacement.commit();
        return;
    }
    if (!s.view) return s.reloadStatus(content, now);
    ButtonManager::Replacement replacement(s.buttons, registrations());
    PublicServicePage next(s.renderer, s.shared, s.buttons, s.controls.messages(), s.session,
                           *s.session.state(), s.startedAt, s.landing, s.administrationAccess, s.topicAccess,
                           [&content](std::string_view) { return &content; });
    const auto previous = s.view->textWindow();
    const auto current = next._state->view->textWindow();
    if (previous.first && current.last)
        next._state->view->showLines(std::min(previous.first, current.last));
    next._state->view->update(now);
    next._state->now = now;
    next.draw();
    next._state->view->resumeEffects(*s.view);
    _state.swap(next._state);
    start();
    replacement.commit();
}
bool PublicServicePage::isAdministration() const { return _state->administrationAccess.has_value(); }
std::shared_ptr<HighSecurityPresentation> PublicServicePage::presentation() const {return _state->source;}
void PublicServicePage::setEventTime(std::uint32_t now) noexcept { _state->now = now; }
bool PublicServicePage::event(const SDL_Event &event,std::uint32_t now) {
    auto &s=*_state;s.now=now;
    if (s.simulationPage()) {
        for (const auto &control : s.registrations())
            s.buttons.bringToFront(control->id());
        s.controls.messages().raise();
    }
    if (s.live() && s.showsRadioTransmitter() && !s.lan->parked && !s.lan->open && !s.controls.messages().visible() &&
        event.type == SDL_EVENT_KEY_DOWN && event.key.windowID == SDL_GetWindowID(SDL_GetRenderWindow(&s.renderer))) {
        try { return s.radioAction({"key", SDL_GetKeyName(event.key.key)}, event.key.repeat); }
        catch (...) { s.error = "LAN radio action failed"; return true; }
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
    if (s.form && event.type == SDL_EVENT_KEY_DOWN &&
        event.key.windowID == SDL_GetWindowID(SDL_GetRenderWindow(&s.renderer)))
        return s.viewAction({"key", SDL_GetKeyName(event.key.key)}, event.key.repeat);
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
            if (s.personalMailPage() && !s.controls.messages().visible() && s.personalMailNeedsRefresh())
                s.request = PublicServiceRequest::BackToPersonalMail;
            return;
        }
        s.refreshLan();
        if (s.lan && s.lan->preview && s.lan->preview->reveal.active()) {
            s.lan->preview->update(s.shared, now);
            s.lan->detailLabel->caption = s.lan->preview->visible.text;
        }
        if (auto *page = s.nodeStatusPage(); page && (!s.lan || !s.lan->parked) && page->reveal && page->reveal->active()) {
            page->reveal->update(now);
            s.prepareStatusBody(*page);
            s.buttons.get("messagescreen_message")->caption = page->visibleBody.text;
        }
    } catch (...) {s.failed=true;s.error="Public service presentation failed";}
}
bool PublicServicePage::animating() const {
    const auto &s=*_state;
    if (s.view) return s.live() && s.view->animating();
    const auto *page = s.nodeStatusPage();
    return s.live() && (
        (s.lan && s.lan->preview && s.lan->preview->reveal.active()) ||
        (s.lan && s.lan->transmitter && !s.lan->transmitter->signalDeadlines.empty()) ||
        (page && (!s.lan || !s.lan->parked) && page->reveal && page->reveal->active()));
}
std::optional<PublicServiceRequest> PublicServicePage::takeRequest() {
    const auto request=std::exchange(_state->request,{});return _state->live()?request:std::nullopt;
}
std::vector<SoundCommand> PublicServicePage::takeSoundCommands() {
    auto &s = *_state;
    if (!s.live() || !s.view) return {};
    return s.view->takeSoundCommands();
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
                           Entry::Menu, {}, std::move(access),
                           [&s](std::string_view) { return &s.form->content; });
    next.draw();
    publish();
    _state.swap(next._state);
    start();
    replacement.commit();
}
bool PublicServicePage::isSimulation() const { return _state->simulationPage(); }
bool PublicServicePage::canLaunchSimulation() const {
    return _state->live() && _state->briefingPage();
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
std::vector<std::shared_ptr<Button>> PublicServicePage::registrations() const {
    auto result = _state->registrations();
    if (_state->lan && _state->lan->transmitter) {
        const auto &panel = _state->lan->transmitter->panel->view.registrations();
        result.insert(result.end(), panel.begin(), panel.end());
    }
    return result;
}
void PublicServicePage::draw() {
    auto &s=*_state;if(!s.registered() || (s.started && !s.current()))return;
    if (s.view) {
        s.view->draw();
        return;
    }
    const bool clipped=SDL_RenderClipEnabled(&s.renderer);SDL_Rect old{};check(SDL_GetRenderClipRect(&s.renderer,&old));
    struct Restore {SDL_Renderer &r;bool clipped;SDL_Rect old;~Restore(){SDL_SetRenderClipRect(&r,clipped?&old:nullptr);}} restore{s.renderer,clipped,old};
    if (s.started) s.refreshLan();
    if (s.lan && (s.lan->open || s.lan->parked)) { s.drawLan(); return; }
    s.painter.draw(s.lanTitle());
    if (s.kind == PublicServiceKind::LanRouter) {
        s.painter.draw(s.lanSubtitle());
        s.painter.draw(s.lanBody());
        const auto drawAction = [&](const RemoteText &caption, const std::shared_ptr<Button> &button) {
            check(SDL_SetRenderClipRect(&s.renderer, &caption.bounds));
            s.backgrounds.button(caption.bounds, s.buttons.state(button));
            s.painter.draw(caption);
        };
        if (s.showsRadioTransmitter()) {
            s.lan->transmitter->panel->view.draw();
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
    }
}
} // namespace HackerElite
