// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/public_service_page.h"
#include "engine/presentation_deadlines.h"
#include "game/lan_script_facts.h"
#include "app/view_list.h"
#include "app/view_arguments.h"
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
#include <variant>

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
using Service = PublicServiceKind;

constexpr std::string_view lanStatus = "lan.status";
constexpr std::string_view serviceNotice = "service.notice";

bool isNoticeService(Service kind) {
    return kind == Service::AccessTerminal || kind == Service::FixedNotice;
}

std::optional<Service> roleService(InitializedComputerRole role) {
    using enum InitializedComputerRole;
    if (isFixedNoticeRole(role)) return Service::FixedNotice;
    switch (role) {
    case InterNic: return Service::InterNic;
    case PlayerBank: return Service::Bank;
    case StockMarket: return Service::StockMarket;
    case Introversion: return Service::Introversion;
    case Protovision: return Service::Protovision;
    default: return {};
    }
}

struct PublicServiceFacts {
    std::optional<Service> bank, role, legacyInterNic, legacyBank;
    bool hasRole = false;
    std::array<std::optional<Service>, 6> layouts;

    bool operator==(const PublicServiceFacts &) const = default;
};

PublicServiceFacts publicServiceFacts(const SessionState &state, std::string_view address) {
    const auto *host = state.findHost(address);
    if (!host) return {};
    const auto role = state.initializedWorld ? state.initializedWorld->role(address) : std::nullopt;
    const auto *computer = state.computerAt(address);
    const auto offer = [](bool available, Service kind) -> std::optional<Service> {
        return available ? std::optional{kind} : std::nullopt;
    };
    return {
        offer(state.findFinancialBank(address) != nullptr, Service::Bank),
        role ? roleService(*role) : std::nullopt,
        offer(!state.initializedWorld && address == "458.615.48.651", Service::InterNic),
        offer(!state.initializedWorld && address == state.account.bank, Service::Bank),
        role.has_value(),
        {
            offer(computer && computer->layout == ComputerLayout::AccessTerminal, Service::AccessTerminal),
            offer(computer && host->targetable == false && computer->security.type == 0 && !computer->layout &&
                      computer->name == "Andromeda Access Terminal" && computer->company == "ARC", Service::Andromeda),
            offer(computer && computer->security.type == 1 && state.companyWorld &&
                      std::ranges::find(state.companyWorld->companies, computer->company, &SessionCompany::name) !=
                          state.companyWorld->companies.end(), Service::Company),
            offer(computer && computer->siteNotice, Service::FixedNotice),
            offer(computer && computer->layout == ComputerLayout::LanRouter && computer->security.type == 0x40,
                  Service::LanRouter),
            offer(computer && computer->layout == ComputerLayout::PlotPersonal, Service::PlotPersonal),
        },
    };
}

}

std::string_view publicServiceKey(PublicServiceKind kind) {
    switch (kind) {
    case Service::AccessTerminal: return "access-terminal";
    case Service::Andromeda: return "andromeda";
    case Service::Bank: return "bank";
    case Service::Company: return "company-public";
    case Service::FixedNotice: return "fixed-notice";
    case Service::InterNic: return "internic";
    case Service::Introversion: return "introversion";
    case Service::LanRouter: return "lan-router";
    case Service::PlotPersonal: return "plot-personal";
    case Service::Protovision: return "protovision";
    case Service::StockMarket: return "stock-market";
    }
    throw std::logic_error("Unknown public service adapter");
}

namespace {
std::optional<Service> selectPublicService(const ContentSet &content, const PublicServiceFacts &facts) {
    const std::array direct{facts.bank, facts.role, facts.legacyInterNic, facts.legacyBank};
    const auto offered = [](const auto &adapters) {
        return std::ranges::any_of(adapters, [](const auto &kind) { return kind.has_value(); });
    };
    if (!offered(direct) && !offered(facts.layouts)) return {};
    const auto key = [](std::optional<Service> kind) {
        return kind ? std::string(publicServiceKey(*kind)) : std::string{};
    };
    std::vector<ScriptValue> args{
        key(facts.bank), facts.hasRole && !facts.role ? "other" : key(facts.role),
        key(facts.legacyInterNic), key(facts.legacyBank),
    };
    for (const auto &kind : facts.layouts)
        args.emplace_back(key(kind));

    const auto selected = content.invokeView("hacker-elite:public-service-kind", "handle", args, {});
    if (selected.empty()) return {};
    const auto matches = [&](const auto &kind) { return kind && publicServiceKey(*kind) == selected; };
    if (const auto found = std::ranges::find_if(direct, matches); found != direct.end()) return *found;
    if (const auto found = std::ranges::find_if(facts.layouts, matches); found != facts.layouts.end()) return *found;
    throw std::runtime_error("Unavailable public service adapter");
}
}

std::optional<PublicServiceKind> publicServiceKind(const ContentSet &content, const SessionState &state,
                                                  std::string_view address) {
    return selectPublicService(content, publicServiceFacts(state, address));
}
std::optional<PublicServicePage::TopicSite> PublicServicePage::topicSite(PublicServiceKind kind) {
    if (kind == PublicServiceKind::Andromeda) return TopicSite{"andromeda", {}};
    if (kind == PublicServiceKind::Introversion) return TopicSite{"introversion", RemoteOperation::BrowseProjectNotes};
    if (kind == PublicServiceKind::Protovision) return TopicSite{"protovision", RemoteOperation::BrowseGames};
    if (kind == PublicServiceKind::PlotPersonal) return TopicSite{"plot-personal", RemoteOperation::BrowsePersonalComputer};
    return {};
}
std::optional<PublicServicePage::ConnectionLanding> PublicServicePage::connectionLanding(
    PublicServiceKind kind, std::string_view requested) {
    if (kind == Service::LanRouter)
        return requested == lanStatus ? std::optional{ConnectionLanding{Entry::Welcome, lanStatus}} : std::nullopt;
    if (isNoticeService(kind))
        return requested == serviceNotice ? std::optional{ConnectionLanding{Entry::Welcome, serviceNotice}} : std::nullopt;

    if (kind == Service::Protovision || kind == Service::PlotPersonal) return {};
    if (requested == "public-welcome" && topicSite(kind)) return ConnectionLanding{Entry::Welcome, {}};

    const auto scope = kind == Service::Company ? "company" : publicServiceKey(kind);
    if (!requested.starts_with(scope)) return {};
    const auto action = requested.substr(scope.size());
    if (action == ".public-welcome" && kind != Service::Bank)
        return ConnectionLanding{Entry::Welcome, requested};
    if (action == ".public-menu") {
        if (kind == Service::Bank) return ConnectionLanding{Entry::BankMenu, requested};
        if (kind == Service::InterNic || kind == Service::StockMarket)
            return ConnectionLanding{Entry::Menu, requested};
    }
    return {};
}
struct PublicServicePage::State {
    struct Source final : HighSecurityPresentation {
        std::weak_ptr<State> owner;
        explicit Source(std::weak_ptr<State> state):owner(std::move(state)){}
        bool active() const noexcept override {const auto s=owner.lock();return s && s->live();}
    };
    enum class Admission { Open, Pending, Granted };
    struct TextRegion {
        std::size_t slot;
        ViewList::Label label;
        std::optional<CaptionReveal> reveal;
        std::optional<RemoteText> visible;

        const RemoteText &text() const { return visible ? *visible : label.text; }
        bool animating() const { return reveal && reveal->active(); }

        void update(const CatalogLoginData &shared, std::uint32_t time) {
            reveal->update(time);
            if (visible && visible->text == reveal->text()) return;
            auto value = label.source;
            value.message.text = reveal->text();
            visible = prepareRemoteText(shared.data, shared.assets->fonts, value, label.text.style,
                                        label.text.bounds, label.text.legacy);
        }
        void start(const CatalogLoginData &shared, std::uint32_t startedAt, std::uint32_t time) {
            if (!label.duration) return;
            reveal.emplace(shared.data);
            reveal->start(label.source.message.text, startedAt, label.duration);
            update(shared, time);
        }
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
            bool actionable = true;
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
        enum class Layer { Panel, Pursuit, Links, Nodes, Preview, Controls };
        enum class NodeLayer { Background, Caption, Markers };
        static constexpr std::array layerNames{"panel", "pursuit", "links", "nodes", "preview", "controls"};
        static constexpr std::array nodeLayerNames{"background", "caption", "markers"};
        enum class Ink { PartialLink, DiscoveredLink, StagedLink, FollowedLink, Administrator, Related, Subnet };
        static constexpr std::array inkNames{"partial-link", "discovered-link", "staged-link", "followed-link",
                                             "administrator", "related", "subnet"};
        struct NodeMarkers {
            std::optional<Ink> outline, underline;
        };
        static Ink inkRole(std::string_view name) {
            const auto found = std::ranges::find(inkNames, name);
            if (found == inkNames.end()) throw std::runtime_error("Unknown LAN ink " + std::string(name));
            return static_cast<Ink>(found - inkNames.begin());
        }
        static std::optional<Ink> optionalInk(std::string_view name) {
            if (name.empty()) return std::nullopt;
            return inkRole(name);
        }
        struct WireCase {
            bool complete, anchored, staged, followed;
            auto operator<=>(const WireCase &) const = default;
        };
        struct WireStyle {
            std::optional<Ink> line, endpoint;
        };
        struct Extent {
            SDL_Point minimum, maximum;

            void include(const LanNode &node) {
                minimum = {std::min(minimum.x, node.x), std::min(minimum.y, node.y)};
                maximum = {std::max(maximum.x, node.x), std::max(maximum.y, node.y)};
            }
        };
        struct Layout {
            struct Region {
                std::size_t slot;
                ViewList::Label label;
            };
            using CaptionCase = std::array<int, 3>;
            std::map<CaptionCase, std::size_t> nodeCaptions;
            std::vector<RemoteText> nodeLabels;
            std::unique_ptr<GameEntry::Form> form;
            std::vector<Control> controls;
            std::vector<std::vector<Region>> previews;
            std::vector<Layer> layers;
            std::vector<NodeLayer> nodeLayers;
            std::map<std::array<bool, 2>, std::optional<ButtonState>> backgrounds;
            std::map<std::array<bool, 3>, NodeMarkers> markers;
            std::map<WireCase, WireStyle> wires;
            std::array<std::optional<Rgb>, inkNames.size()> palette;

            void setInk(SDL_Renderer &renderer, Ink ink) const {
                const auto &rgb = *palette[static_cast<std::size_t>(ink)];
                check(SDL_SetRenderDrawColor(&renderer, rgb.r, rgb.g, rgb.b, 255));
            }
            SDL_Rect overview, full, fitted, viewport, nodeBounds;
            std::optional<unsigned> frameVisibility;
            std::map<std::string, std::vector<Region>, std::less<>> pursuit;
            std::size_t firstPursuitSlot = 0;

            Control *find(const std::string &id) {
                const auto it = std::ranges::find(controls, id, &Control::id);
                return it == controls.end() ? nullptr : &*it;
            }
            const RemoteText *nodeCaption(std::size_t row, int level, int bridgeSlots) const {
                const auto found = nodeCaptions.find({level == 2 ? int(row) + 1 : 0, level, bridgeSlots});
                return found == nodeCaptions.end() ? nullptr : &nodeLabels[found->second];
            }
        };
        static int bridgeSlots(const LanNode &node, const std::optional<LanIsolationBridge> &bridge) {
            if (!bridge || !node.lock) return 0;
            return int(bridge->locks[0] == node.id) + 2 * int(bridge->locks[1] == node.id);
        }
        std::vector<Variant> variants;
        Layout layout;
        LanView(LanTopology captured, std::uint32_t entry)
            : topology(std::move(captured)), root(entry), current(root), selected(root), inspected(root) {}
        LanTopology topology;
        std::uint32_t root, current, selected, inspected;
        bool open = false, parked = false, fullSize = false, openingFailed = false;
        SDL_Point center{};
        Extent extent{};
        std::vector<NodeControl> nodes;
        struct Preview {
            std::size_t row;
            std::uint32_t started;
            std::vector<TextRegion> regions;

            Preview(const CatalogLoginData &shared, const Layout &layout, std::size_t index,
                    std::uint32_t start, std::uint32_t now)
                : row(index), started(start) {
                for (const auto &region : layout.previews[row])
                    regions.emplace_back(region.slot, region.label).start(shared, started, now);
            }
            bool animating() const { return std::ranges::any_of(regions, &TextRegion::animating); }
        };
        std::optional<Preview> preview;
        std::shared_ptr<Button> overlay;
        struct RetainedPage {
            std::uint32_t node;
            Admission admission;
        };
        std::optional<RetainedPage> retainedPage;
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
            Engine::PresentationDeadlines signalDeadlines{256};
            bool redrawRequested = false;
            std::int64_t waits = 0;
            enum Status { Ready, Testing, Miss } current = Ready;
        };
        std::optional<RadioPage> transmitter;
        unsigned visibility(const LanNode &node) const { return node.id == root ? 2 : node.visibility; }
        const NodeControl *findNode(std::int64_t id) const {
            const auto found = std::ranges::find_if(nodes, [&](const auto &control) {
                return control.node->id == id;
            });
            return found == nodes.end() ? nullptr : &*found;
        }
        SDL_Point cameraCenter(std::int64_t id) const {
            if (id == -1) return center;
            const auto *target = findNode(id);
            if (!target || !visibility(*target->node)) throw std::runtime_error("Invalid LAN camera target");
            return {target->node->x, target->node->y};
        }
        SDL_Point offsetCamera(SDL_Point origin, int x, int y) const {
            return {static_cast<int>(std::clamp(std::int64_t{origin.x} + x,
                                               std::int64_t{extent.minimum.x}, std::int64_t{extent.maximum.x})),
                    static_cast<int>(std::clamp(std::int64_t{origin.y} + y,
                                               std::int64_t{extent.minimum.y}, std::int64_t{extent.maximum.y}))};
        }
        Extent fittedExtent() const {
            const auto level = *layout.frameVisibility;
            if (!level) return extent;
            const auto &entry = *topology.find(root);
            const SDL_Point origin{entry.x, entry.y};
            Extent result{origin, origin};
            for (const auto &control : nodes)
                if (visibility(*control.node) >= level) result.include(*control.node);
            return result;
        }
        SDL_Rect projectionClip() const { return fullSize ? layout.viewport : layout.overview; }

        void project(NodeControl &control, const Extent &fitExtent, SDL_Rect clip) const {
            const auto &node = *control.node;
            const auto w = layout.nodeBounds.w;
            const auto h = layout.nodeBounds.h;
            if (fullSize) {
                const auto &area = layout.viewport;
                control.x = area.x + (area.w - w) / 2 + (std::int64_t{node.x} - center.x);
                control.y = area.y + (area.h - h) / 2 + (std::int64_t{node.y} - center.y);
            } else {
                const auto fit = [](int value, int low, int high, int span) -> std::int64_t {
                    if (low == high) return span / 2 + (std::int64_t{value} - low);
                    return static_cast<std::int64_t>(span * (double(value) - low) / (double(high) - low));
                };
                const auto &area = layout.fitted;
                control.x = area.x + fit(node.x, fitExtent.minimum.x, fitExtent.maximum.x, area.w - w);
                control.y = area.y + fit(node.y, fitExtent.minimum.y, fitExtent.maximum.y, area.h - h);
            }
            if (control.x <= clip.x - w || control.x >= clip.x + clip.w ||
                control.y <= clip.y - h || control.y >= clip.y + clip.h) {
                control.bounds = {};
                return;
            }
            control.bounds = {static_cast<int>(control.x), static_cast<int>(control.y), w, h};
        }
        void drawLinks(SDL_Renderer &renderer, SDL_Rect clip, std::span<const std::uint32_t> path,
                       std::optional<std::uint32_t> administratorNode) const;
        void drawNodes(SDL_Renderer &renderer, ButtonBackgrounds &backgrounds, RemoteTextPainter &painter,
                       SDL_Rect clip, std::span<const std::uint32_t> path,
                       std::optional<std::uint32_t> administratorNode) const;
        void draw(SDL_Renderer &renderer, ButtonBackgrounds &backgrounds, RemoteTextPainter &painter,
                  const ButtonManager &buttons, std::span<const std::uint32_t> path,
                  std::optional<std::uint32_t> administratorNode,
                  std::span<const Layout::Region> pursuit) const;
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
    PublicServiceFacts serviceFacts;
    std::uint64_t revision,access=0;
    std::optional<std::uint64_t> lanEpoch;
    std::uint32_t now,startedAt;
    PublicServiceKind kind=PublicServiceKind::InterNic;
    bool started = false, failed = false, welcome = false, customer = false;
    const Entry landing;
    const std::string landingOperation;
    bool passwordAvailable = false, bankAdministration = false, bankOpening = false;
    std::shared_ptr<HighSecurityPresentation> source;
    std::optional<AdministrationAccess> administrationAccess;
    std::optional<TopicAccess> topicAccess;
    std::optional<ContactVisit> contact;
    std::optional<LanView> lan;
    std::string company;
    std::unique_ptr<ViewList> view;
    std::optional<GameEntry::Form> form;
    bool dialUpEntry = false;
    bool closedSite = false;
    static constexpr std::string_view previewRoute = "lan.preview";
    struct EntryButton {
        std::string id;
        std::shared_ptr<Button> button;
        bool actionable;
    };
    struct EntryStatus {
        struct Control {
            std::size_t slot;
            LanView::Command command;
        };
        std::string kind;
        std::vector<TextRegion> regions;
        std::vector<Control> controls;

        bool animating() const { return std::ranges::any_of(regions, &TextRegion::animating); }

        void start(const CatalogLoginData &shared, std::uint32_t startedAt, std::uint32_t time) {
            for (auto &region : regions) region.start(shared, startedAt, time);
        }
    };
    using Arrival = GameSession::LanArrival;
    struct EntryPages {
        std::map<LanNodeKind, std::optional<Arrival>> legacyHops;
        std::unique_ptr<GameEntry::Form> form;
        std::vector<EntryButton> controls;
        std::map<std::uint32_t, EntryStatus> nodes;
        std::map<std::pair<LanNodeKind, Admission>, EntryStatus> variants;
    };
    EntryPages entries;
    std::optional<Request> request;
    std::string requestedTopic;
    std::optional<std::uint32_t> requestedPersonalMessage;
    std::optional<std::string> error;
    State(SDL_Renderer &r,const CatalogLoginData &s,ButtonManager &b,MessageBox &m,GameSession &game,
          const SessionState &snapshot,std::uint32_t time,Entry entry,std::optional<AdministrationAccess> a,
          std::optional<TopicAccess> details, std::string_view operation, std::optional<ContactVisit> retainedContact,
          bool lanViewAvailable)
        : shared(s),session(game),renderer(r),buttons(b),
          controls(s.data,*s.content,s.assets->fonts,s.locale,s.localized,{&b,&m}),
          painter(r,s.assets->fonts,s.assets->theme),backgrounds(r,s.assets->theme),route(snapshot.route),
          roles(snapshot.initializedWorld),revision(game.revision()),now(time),startedAt(time),
          landing(entry), landingOperation(operation), contact(std::move(retainedContact)) {
        if (!snapshot.connected || route.size() < 2)
            throw std::logic_error("Public service page requires its prepared destination");
        serviceFacts = publicServiceFacts(snapshot, route.back());
        const auto target = selectPublicService(*s.content, serviceFacts);
        if (!target)
            throw std::logic_error("Public service page requires its prepared destination");
        kind = *target;
        welcome = entry == Entry::Welcome;
        if ((welcome && kind == PublicServiceKind::Bank) ||
            (entry == Entry::BankMenu && kind != PublicServiceKind::Bank))
            throw std::logic_error("Public landing does not match the service");
        if (entry == Entry::Contact && kind != PublicServiceKind::Company && kind != PublicServiceKind::Bank)
            throw std::logic_error("Company contacts require a connected company or bank");
        if (((kind == PublicServiceKind::Company && entry != Entry::Contact) || kind == PublicServiceKind::LanRouter ||
             staticNotice()) && !welcome)
            throw std::logic_error("Entry-only service requires its initial screen");
        administrationAccess = std::move(a);
        if ((entry == Entry::Administration) != administrationAccess.has_value())
            throw std::logic_error("Public administration requires matching access");
        const auto *computer=snapshot.computerAt(route.back());
        closedSite = computer && computer->siteNotice.has_value();
        const auto topics = topicSite(kind);
        if (details && !topics) throw std::logic_error("Service has no topic index");
        topicAccess = std::move(details);
        if (topicAccess && topicAccess->personalMessage && !personalMailPage())
            throw std::logic_error("Personal message requires its Mail settings page");
        if (topicAccess && (topics->permission.has_value() != topicAccess->principal.has_value() ||
                            (!topics->permission && !topicAccess->topicsPermitted)))
            throw std::logic_error("Topic authority does not belong to this service");
        if (topics &&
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
            if (computer->lanTopology && lanViewAvailable) {
                lan.emplace(*computer->lanTopology, dialUpEntry ? location->lanDialUp->node : computer->lanTopology->entry().id);
            }
        } else if (kind == PublicServiceKind::AccessTerminal || kind == PublicServiceKind::PlotPersonal) {
            company = computer->company;
        } else if (kind == PublicServiceKind::Bank && entry != Entry::Contact) {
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
               state->initializedWorld == roles && publicServiceFacts(*state, route.back()) == serviceFacts)) return false;
        if (contact && state->obituary) return false;
        if (!administrationAccess && (!topicAccess || !topicAccess->principal)) return true;
        const auto *principal=session.remotePrincipal();
        return principal && *principal == (topicAccess ? *topicAccess->principal : administrationAccess->principal);
    }
    bool live() const { return started && !failed && registered() && current(); }
    bool staticNotice() const { return isNoticeService(kind); }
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
        if (const auto topics = topicSite(kind)) return topics->name;
        return initializedComputerRoleName(*roles->role(route.back()));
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
        using enum PublicServiceRequest;
        using enum ScriptKind;
        const bool reading = topicAccess->personalMessage.has_value();
        std::optional<Request> selected;
        std::optional<std::uint32_t> message;
        std::optional<int> line;
        const auto requireNewAction = [&] {
            if (selected || line) throw std::runtime_error("Repeated personal mail action");
        };
        const auto selectMessage = [&](PublicServiceRequest action, const std::string &id) -> ScriptValue {
            requireNewAction();
            if (!reading) {
                for (const auto &row : session.state()->personalMail) {
                    if (pendingPersonalMail(row) && std::to_string(row.id) == id) {
                        message = row.id;
                        selected.emplace(action);
                        return {};
                    }
                }
            }
            throw std::runtime_error("Invalid personal mail command");
        };

        const auto policy = form->content.activateView("hacker-elite:personal-mail-actions", {
            {"view", {String}, Nil, [&](auto args) {
                return selectMessage(ViewPersonalMail, std::get<std::string>(args[0]));
            }},
            {"cancel", {String}, Nil, [&](auto args) {
                return selectMessage(CancelPersonalMail, std::get<std::string>(args[0]));
            }},
            {"parent", {}, Nil, [&](auto) -> ScriptValue {
                requireNewAction();
                selected.emplace(reading ? BackToPersonalMail : Menu);
                return {};
            }},
            {"scroll", {String}, Nil, [&](auto args) -> ScriptValue {
                requireNewAction();
                if (!reading) throw std::runtime_error("Invalid personal mail command");
                const auto &offset = std::get<std::string>(args[0]);
                int first = 0;
                const auto end = offset.data() + offset.size();
                const auto parsed = std::from_chars(offset.data(), end, first);
                if (parsed.ec != std::errc{} || parsed.ptr != end)
                    throw std::runtime_error("Invalid text offset");
                line = first;
                return {};
            }},
        });
        const std::array<ScriptValue, 3> args{reading, command.name, command.argument};
        if (!std::holds_alternative<std::monostate>(policy->invoke("handle", args)) || (!selected && !line))
            throw std::runtime_error("Invalid personal mail command");

        if (line) {
            view->showLines(*line);
        } else {
            requestedPersonalMessage = message;
            request = std::move(selected);
        }
    }
    std::string viewSite() const {
        if (kind == PublicServiceKind::AccessTerminal) return "access-terminal";
        if (kind == PublicServiceKind::FixedNotice) return closedSite ? "closed-site" : std::string(siteKey());
        if (topicAccess || (welcome && topicSite(kind)))
            return std::string(siteKey());
        if (kind == PublicServiceKind::Bank) return "bank";
        if (kind == PublicServiceKind::Company) return "company";
        if (kind == PublicServiceKind::InterNic) return "internic";
        if (kind == PublicServiceKind::StockMarket) return "stock-market";
        return {};
    }
    std::string topicForm(std::string_view phase, std::string_view id = {}) const {
        const std::array<ScriptValue, 3> args{std::string(siteKey()), std::string(phase), std::string(id)};
        auto operation = shared.content->invokeView("hacker-elite:public-topic-form", "handle", args, {});
        if (operation.size() > 128 || operation.find('\0') != std::string::npos)
            throw std::runtime_error("Invalid service topic operation");
        return operation;
    }
    bool allowedTopic(const std::string &id) const {
        if (!topicAccess->topicsPermitted || id.empty()) return false;
        if (kind == PublicServiceKind::PlotPersonal) return id == "files" || id == "mail";
        if (kind == PublicServiceKind::Protovision && id == "simulation") return false;
        const auto operation = topicForm("topic", id);
        return !operation.empty() && !GameEntry::lookup(form->content, operation).target.empty();
    }
    Request selectTopicDestination(const ViewCommand &command) {
        using enum PublicServiceRequest;
        const bool reading = topicPage();
        const bool launchReady = briefingPage() && !command.argument.empty() && view->revealedButton(command.argument);
        const std::array<ScriptValue, 6> args{
            viewSite(), std::string(reading ? "reader" : "index"), topicAccess->topic,
            command.name, command.argument, launchReady,
        };
        const auto policy = form->content.activateView("hacker-elite:public-topic-navigation");
        auto selected = std::get<std::string>(policy->invoke("handle", args));

        if (reading) {
            if (selected == "index") return Menu;
            if (selected == "exercise" && launchReady) return OpenSimulation;
            throw std::runtime_error("Invalid service topic return");
        }
        if (!allowedTopic(selected))
            throw std::runtime_error("Invalid service topic");
        requestedTopic = std::move(selected);
        return Topic;
    }
    struct ServiceDestination {
        std::string_view operation;
        PublicServiceRequest action;

        Request request(bool canonical) const {
            using enum PublicServiceRequest;
            if (!canonical || operation == "menu" || action == Administration) return action;
            return {action, std::string(operation)};
        }
    };
    std::span<const ServiceDestination> destinations() const {
        using enum PublicServiceRequest;
        static constexpr ServiceDestination bank[]{
            {"bank.contacts", About},
            {"bank.registration", BankOpen},
            {"bank.userid", Manage},
            {"administration", Administration},
        };
        static constexpr ServiceDestination market[]{
            {"stock-market.userid", StockLogin},
            {"stock-market.registration", StockRegister},
            {"stock-market.public-welcome", StockInformation},
        };
        static constexpr ServiceDestination directory[]{
            {"internic.directory", Browse},
            {"internic.password", Password},
        };
        static constexpr ServiceDestination administrator[]{
            {"menu", Menu},
            {"logs.read", Logs},
            {"records.read", Records},
        };
        static constexpr ServiceDestination companyWelcome[]{
            {"company.contacts", About},
        };
        static constexpr ServiceDestination directoryWelcome[]{
            {"internic.public-menu", Menu},
        };
        static constexpr ServiceDestination marketWelcome[]{
            {"stock-market.public-menu", Menu},
        };
        static constexpr ServiceDestination notebookWelcome[]{
            {"introversion.password", Password},
        };
        static constexpr ServiceDestination bulletinWelcome[]{
            {"menu", Menu},
        };
        if (welcome) {
            if (kind == PublicServiceKind::Company) return companyWelcome;
            if (kind == PublicServiceKind::InterNic) return directoryWelcome;
            if (kind == PublicServiceKind::StockMarket) return marketWelcome;
            if (kind == PublicServiceKind::Introversion) return notebookWelcome;
            const auto topics = topicSite(kind);
            if (topics && !topics->permission) return bulletinWelcome;
            return {};
        }
        if (administrationAccess) return administrator;
        if (kind == PublicServiceKind::Bank) return bank;
        if (kind == PublicServiceKind::StockMarket) return market;
        if (kind == PublicServiceKind::InterNic) return directory;
        return {};
    }
    bool destinationAvailable(PublicServiceRequest action) const {
        using enum PublicServiceRequest;
        switch (action) {
        case BankOpen: return bankOpening;
        case Manage: return customer;
        case Administration: return bankAdministration;
        case Password: return welcome || passwordAvailable;
        case Logs: return administrationAccess && administrationAccess->logsPermitted;
        case Records: return kind == PublicServiceKind::Bank && administrationAccess && administrationAccess->recordsPermitted;
        default: return true;
        }
    }
    bool unavailableCommand(std::string_view name) const {
        return name == "unavailable" && !welcome && !administrationAccess && !staticNotice();
    }
    const ServiceDestination *destination(std::string_view name) const {
        const auto routes = destinations();
        if (routes.empty() || name.empty() || name == "unavailable") return nullptr;
        auto found = std::ranges::find(routes, name, &ServiceDestination::operation);
        if (found == routes.end()) {
            const auto menuPhase = administrationAccess ? "administration" : "public";
            const auto phase = welcome ? "welcome" : menuPhase;
            const std::array<ScriptValue, 3> args{viewSite(), std::string(phase), std::string(name)};
            const auto resolver = form->content.activateView("hacker-elite:public-menu-command");
            const auto operation = std::get<std::string>(resolver->invoke("handle", args));
            found = std::ranges::find(routes, operation, &ServiceDestination::operation);
        }
        return found != routes.end() && destinationAvailable(found->action) ? &*found : nullptr;
    }
    std::optional<Request> selectDestination(std::string_view name) const {
        using enum PublicServiceRequest;
        const auto *requested = destination(name);
        if (!requested && !unavailableCommand(name)) return {};
        const auto routes = destinations();
        if (routes.empty()) return Unavailable;

        const auto operation = requested ? requested->operation : "unavailable";
        std::vector<ScriptValue> facts{viewSite(), std::string(operation)};
        for (const auto &route : routes) {
            if (destinationAvailable(route.action))
                facts.emplace_back(std::string(route.operation));
        }
        const auto policy = form->content.activateView("hacker-elite:public-menu-navigation");
        const auto selected = std::get<std::string>(policy->invoke("handle", facts));
        if (selected.empty()) return Unavailable;

        const auto target = std::ranges::find(routes, selected, &ServiceDestination::operation);
        if (target == routes.end() || !destinationAvailable(target->action))
            throw std::runtime_error("Unavailable public menu navigation destination");

        return target->request(&*target != requested || name == target->operation);
    }
    std::array<bool, 2> contactControls(std::span<const ScriptValue> args) const {
        const auto state = form->content.invokeView("hacker-elite:company-contact-controls", "handle", args, {});
        if (state.size() != 2 || state.find_first_not_of("01") != std::string::npos)
            throw std::runtime_error("Invalid Contact controls");
        return {state[0] == '1', state[1] == '1'};
    }
    static constexpr std::array<std::string_view, 2> contactRoles{"director", "administrator"};

    bool contactAvailable(std::size_t index) const {
        return contact->available.at(index) && contact->facts.people.at(index).phone.has_value();
    }

    Request contactAction(const ViewCommand &command) const {
        using enum PublicServiceRequest;
        const bool bank = kind == PublicServiceKind::Bank;
        const std::array<ScriptValue, 5> args{bank, command.name, command.argument,
                                             contactAvailable(0), contactAvailable(1)};
        const auto policy = form->content.activateView("hacker-elite:company-contact-actions");
        auto selected = std::get<std::string>(policy->invoke("handle", args));
        if (bank && selected == "bank.public-menu") {
            if (command.name == "back" && command.argument.empty()) return ContactBack;
            return Request{ContactBack, std::move(selected)};
        }
        const auto role = std::ranges::find(contactRoles, selected);
        if (role == contactRoles.end())
            throw std::runtime_error("Unknown contact command");

        const auto index = static_cast<std::size_t>(role - contactRoles.begin());
        if (!contactAvailable(index))
            throw std::runtime_error("Unavailable contact");
        Request action{ContactAdd};
        action.contactRole = static_cast<CompanyContactRole>(index);
        return action;
    }
    ViewAction dispatch(const Engine::Input &input, bool repeated) const {
        if (contact) return form->dispatch(input, kind == PublicServiceKind::Bank, repeated);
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
            if (contact) {
                request = contactAction(*command);
                return true;
            }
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
            if (topicAccess) {
                request = selectTopicDestination(*command);
                return true;
            }
            if (welcome && command->argument.empty()) request = selectDestination(command->name);
            if (!welcome && command->name == "select") request = selectDestination(command->argument);
            if (!request) throw std::runtime_error(welcome ? "Invalid public welcome destination" :
                                                           "Invalid public menu destination");
        } catch (const std::exception &failure) {
            error = failure.what();
        }
        return true;
    }
    bool matchesPublicForm(std::string_view operation) const {
        if (landing == Entry::Administration) {
            const auto scope = publicServiceKey(kind);
            return (kind == Service::Bank || kind == Service::InterNic) && operation.starts_with(scope) &&
                   operation.substr(scope.size()) == ".public-admin";
        }

        const auto target = connectionLanding(kind, operation);
        if (!target || target->operation.empty()) return false;
        return target->entry == landing || (landing == Entry::Menu && target->entry == Entry::BankMenu);
    }
    std::string publicForm(const GameEntry::SelectView &select) const {
        if (!landingOperation.empty()) return landingOperation;
        if (welcome && topicSite(kind)) return topicForm("welcome");

        const auto menuPhase = administrationAccess ? "administration" : "menu";
        const auto phase = welcome ? "welcome" : menuPhase;
        const std::array<ScriptValue, 2> args{std::string(publicServiceKey(kind)), std::string(phase)};
        const auto policy = shared.content->activateView("hacker-elite:public-service-form");
        auto operation = std::get<std::string>(policy->invoke("handle", args));
        if (operation.empty()) throw std::runtime_error("Public service form is unavailable");
        if (!matchesPublicForm(operation)) {
            const auto *selection = select ? select(operation) : nullptr;
            const auto &content = selection ? *selection : *shared.content;
            if (!matchesPublicForm(GameEntry::lookup(content, operation).adapter))
                throw std::runtime_error("Public service form adapter does not match its site and phase");
        }
        return operation;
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
        if (landing == Entry::Contact) {
            form.emplace(*shared.content, select, landingOperation, "", "Company contacts");
            auto facts = companyContacts(snapshot, route.back());
            if (contact) {
                if (contact->facts != facts) throw std::runtime_error("Company contacts changed");
            } else {
                const auto stored = [&](const auto &person) {
                    return person.phone && std::ranges::find(snapshot.links, *person.phone) != snapshot.links.end();
                };
                const auto &director = facts.people[0];
                const auto &admin = facts.people[1];
                const std::array<ScriptValue, 5> args{std::string("open"), director.phone.has_value(),
                                                      admin.phone.has_value(), stored(director), stored(admin)};
                contact = ContactVisit{std::move(facts), contactControls(args)};
            }
            model.extra = {contact->facts.company, kind == PublicServiceKind::Bank};
            for (std::size_t i = 0; i < contact->facts.people.size(); ++i) {
                const auto &person = contact->facts.people[i];
                model.extra.push_back(person.name ? ScriptValue(*person.name) : ScriptValue{});
                model.extra.push_back(person.phone ? ScriptValue(*person.phone) : ScriptValue{});
                model.extra.push_back(contact->available[i]);
            }
        } else if (staticNotice()) {
            form.emplace(*shared.content, select, publicForm(select), "", "Service notice");
            model.extra = {site, company};
            if (closedSite) {
                const auto &notice = snapshot.computerAt(route.back())->siteNotice.value();
                model.cell = [this, &notice](int, std::string_view field) {
                    return formatSessionTextSelection(*shared.content, shared.locale, noticeText(notice, field));
                };
            }
        } else if (welcome) {
            form.emplace(*shared.content, select, publicForm(select), "", "Public welcome");
            const auto *computer = kind == PublicServiceKind::Company ? snapshot.computerAt(route.back()) : nullptr;
            model.extra = {site, computer ? computer->company : "", computer ? computer->name : ""};
        } else if (simulationPage()) {
            form.emplace(*shared.content, select, topicForm("exercise"), "", "Exercise");
        } else if (personalMailPage()) {
            form.emplace(*shared.content, select, topicForm("topic", "mail"), "", "Mail settings");
            mailModel(model, snapshot);
        } else if (topicPage()) {
            const auto *index = select ? select(topicForm("index")) : nullptr;
            form.emplace(index ? *index : *shared.content, select, topicForm("topic", topicAccess->topic), "", "Service topic");
            model.extra = {site, topicAccess->topic};
        } else if (topicAccess) {
            form.emplace(*shared.content, select, topicForm("index"), "", "Topic index");
            model.extra = {site, company, topicAccess->topicsPermitted};
            model.bindings.push_back({"permitted", {ScriptKind::String}, ScriptKind::Boolean, [this](auto args) {
                return allowedTopic(std::get<std::string>(args[0]));
            }});
        } else {
            form.emplace(*shared.content, select, publicForm(select), "", "Public menu");
            model.extra = {site, administrationAccess.has_value(), company};
            model.bindings.push_back({"permitted", {ScriptKind::String}, ScriptKind::Boolean, [this](auto args) {
                const auto &name = std::get<std::string>(args[0]);
                return unavailableCommand(name) || destination(name);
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
    static bool hasPasswordStatus(LanNodeKind kind) {
        return kind == LanNodeKind::Modem || kind == LanNodeKind::Terminal;
    }
    EntryStatus composeEntry(const GameEntry::Form &status, std::vector<EntryButton> &regions,
                             const std::string &address, const std::string &kind,
                             const LanNode *node = nullptr, std::string dialUp = {}) {
        ViewList::Model model{0, false, false, {}, {}};
        model.layout = ViewList::Layout::Form;
        model.extra = {company, kind, node && node->authoredNote ? *node->authoredNote : "",
                       std::move(dialUp)};
        if (node && node->kind == LanNodeKind::Terminal) {
            model.count = int(node->terminalRadios.size());
            model.number = [this, node](int index, std::string_view field) {
                if (field != "frequency" || index < 1) throw std::invalid_argument("Unknown terminal frequency");
                const auto id = node->terminalRadios.at(index - 1);
                return lan->topology.find(id)->receiverFrequency.value();
            };
        }
        model.cell = [&](int, std::string_view field) -> std::optional<CatalogSelection> {
            if (field != "note") throw std::invalid_argument("Unknown LAN status field");
            if (!node || !node->faxNote) return {};
            return formatSessionTextSelection(status.content, shared.locale, *node->faxNote);
        };
        ButtonManager staging;
        std::vector<std::pair<std::string, std::string>> actions;
        ViewList layout(renderer, ViewSource(shared, status.content), staging, controls.messages(),
                        status.target, now, [&](const auto &button, std::string name) {
            actions.emplace_back(button->id(), std::move(name));
        });
        layout.compose(status.page, address, model, now);
        EntryStatus page{kind, {}, {}};
        for (const auto &button : layout.registrations()) {
            const auto &id = button->id();
            auto label = layout.takeLabel(id);
            const auto action = std::ranges::find(actions, id, &decltype(actions)::value_type::first);
            const bool actionable = action != actions.end();
            const auto registered = std::ranges::find(regions, id, &EntryButton::id);
            const auto slot = static_cast<std::size_t>(registered - regions.begin());
            if (registered == regions.end()) regions.push_back({id, {}, actionable});
            else if (registered->actionable != actionable)
                throw std::runtime_error("LAN control changes interaction role");

            if (actionable) {
                if (label.duration || label.text.style != RemoteTextStyle::Button || label.text.text.empty())
                    throw std::runtime_error("Expected a stationary LAN entry button");
                page.controls.push_back({slot, {std::move(label.text), std::move(action->second)}});
            } else {
                page.regions.push_back({slot, std::move(label), {}, {}});
            }
        }
        if (page.regions.empty()) throw std::runtime_error("Expected a static label for LAN status");
        return page;
    }
    std::optional<Arrival> chooseArrival(const GameEntry::Form &form, const LanNode &node, bool reset) const {
        const std::array<ScriptValue, 4> args{form.page, std::string("arrive"), reset, lanNodeScriptKind(node.kind)};
        const auto result = form.submit(args);
        if (!reset && !result.command) return std::nullopt;
        if (!result.command || !result.command->argument.empty())
            throw std::runtime_error("Expected a LAN arrival command");
        const auto &name = result.command->name;
        if (node.kind == LanNodeKind::FileServer) {
            if (!reset && name == "retain") return Arrival::Retain;
        } else {
            if (name == "status") return Arrival::Status;
            if (name == "password" && node.kind == LanNodeKind::Modem && node.passwordChallenge)
                return Arrival::Password;
        }
        throw std::runtime_error("Invalid LAN arrival command for " + lanNodeScriptKind(node.kind));
    }
    static std::string_view admissionName(Admission admission) {
        constexpr std::array phases{"open", "pending", "granted"};
        return phases.at(std::size_t(admission));
    }
    void prepareAdmission(EntryPages &pages, LanNodeKind kind, Admission admission) {
        const auto name = lanNodeScriptKind(kind);
        const auto &form = *pages.form;
        const std::array<ScriptValue, 4> args{
            form.page, std::string("admission"), std::string(admissionName(admission)), name
        };
        const auto result = form.submit(args);
        if (result.command) {
            const auto &[command, variant] = *result.command;
            if (command == "node" && variant.empty() && admission == Admission::Open) return;
            if (command == "shared" && !variant.empty()) {
                auto page = composeEntry(*pages.form, pages.controls, "", variant);
                pages.variants.emplace(std::pair{kind, admission}, std::move(page));
                return;
            }
        }
        throw std::runtime_error("Invalid LAN admission page for " + name);
    }
    void prepareAdmissions(EntryPages &pages, LanNodeKind kind) {
        if (kind == LanNodeKind::FileServer) return;
        Admission required = Admission::Open;
        if (hasPasswordStatus(kind)) required = Admission::Pending;
        if (kind == LanNodeKind::Authentication) required = Admission::Granted;
        const auto phase = required == Admission::Open ? std::string{} : std::string(admissionName(required));
        const std::array<ScriptValue, 2> args{lanNodeScriptKind(kind), phase};
        const auto policy = pages.form->content.activateView("hacker-elite:lan-status-preflight");
        const auto choice = std::get<std::string>(policy->invoke("handle", args));
        if (choice == "open") prepareAdmission(pages, kind, Admission::Open);
        else if (!choice.empty()) throw std::runtime_error("Invalid LAN status preflight selection");
        if (required != Admission::Open) prepareAdmission(pages, kind, required);
    }
    EntryPages entryPages(const SessionState &snapshot, const GameEntry::SelectView &select) {
        EntryPages pages;
        pages.form = std::make_unique<GameEntry::Form>(*shared.content, select, publicForm(select), "", "LAN status");
        if (!lan) {
            const auto &topology = snapshot.computerAt(route.back())->lanTopology;
            const auto &location = *snapshot.findHost(route.back());
            const LanNode *entry = nullptr;
            if (topology) entry = dialUpEntry ? topology->find(location.lanDialUp->node) : &topology->entry();
            pages.nodes.emplace(0, composeEntry(*pages.form, pages.controls, route.back(), entry ? lanNodeScriptKind(entry->kind) : "router", entry));
        } else {
            const auto owner = snapshot.computerAddressAt(route.back());
            std::map<std::uint32_t, std::string> numbers;
            for (const auto &location : snapshot.hosts) {
                if (!location.lanDialUp || location.lanDialUp->computer != owner) continue;
                const auto id = location.lanDialUp->node;
                numbers.emplace(id, location.address);
                pages.nodes.emplace(id, composeEntry(*pages.form, pages.controls, location.address, "modem", lan->topology.find(id)));
            }
            for (const auto &node : lan->topology.nodes) {
                if (node.kind == LanNodeKind::Modem || node.kind == LanNodeKind::FileServer ||
                    (node.kind == LanNodeKind::RadioReceiver && node.id != displayedLanNode().id)) continue;
                pages.nodes.emplace(node.id, composeEntry(*pages.form, pages.controls, route.back(), lanNodeScriptKind(node.kind), &node,
                    node.terminalDialUp ? numbers.at(*node.terminalDialUp) : ""));
            }
            for (const auto &node : lan->topology.nodes) {
                if (pages.legacyHops.contains(node.kind)) continue;
                pages.legacyHops.emplace(node.kind, chooseArrival(*pages.form, node, false));
                prepareAdmissions(pages, node.kind);
            }
        }
        return pages;
    }
    static auto &entryStatus(auto &pages, const LanNode &node, Admission admission) {
        const auto selected = pages.variants.find({node.kind, admission});
        if (selected != pages.variants.end()) return selected->second;
        return pages.nodes.at(node.id);
    }
    auto &entryStatus(auto &pages) const {
        if (!lan) return pages.nodes.at(0);
        return entryStatus(pages, displayedLanNode(), displayedAdmission());
    }
    EntryStatus &entryStatus() { return entryStatus(entries); }
    const EntryStatus &entryStatus() const { return entryStatus(entries); }
    void present(const SessionState &snapshot, const GameEntry::SelectView &select) {
        if (const auto site = viewSite(); !site.empty()) {
            presentView(snapshot, select, site);
            return;
        }
        if (kind != PublicServiceKind::LanRouter) throw std::logic_error("Missing public service view");
        auto pages = entryPages(snapshot, select);
        installEntries(std::move(pages));
        if (lan) presentLan(select);
        syncLanPage();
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
    bool showsRadioTransmitter() const {
        return lan && displayedLanNode().kind == LanNodeKind::RadioTransmitter;
    }
    bool lockControlsAvailable() const {
        return started && atAuthentication() && session.canOperateLanLocks();
    }
    std::span<const LanView::Layout::Region> lanPursuitRegions() const {
        if (!lan->open) return {};
        const auto &pursuit = lan->layout.pursuit;
        const auto phase = pursuit.find(lanPursuitPhaseName(session.lanPursuit().phase));
        if (phase == pursuit.end()) return {};
        return phase->second;
    }
    void publishLanText(std::size_t slot, const RemoteText &text) {
        auto &button = *lan->layout.controls[slot].button;
        button.bounds = text.bounds;
        button.caption = text.text;
    }
    void syncLanPursuitRegions() {
        const auto &layout = lan->layout;
        for (const auto &control : std::span(layout.controls).subspan(layout.firstPursuitSlot)) {
            control.button->bounds = LanView::hiddenBounds;
            control.button->caption.clear();
        }
        for (const auto &region : lanPursuitRegions()) publishLanText(region.slot, region.label.text);
    }
    void setLanControls() {
        constexpr auto hidden = LanView::hiddenBounds;
        const bool showRemotePage = !lan->open && !lan->parked;
        setStatusBounds(lan->parked);
        if (lan->transmitter) {
            auto &panel = *lan->transmitter->panel;
            const bool showRadio = showRemotePage && showsRadioTransmitter();
            panel.show(showRadio);
            if (showRadio) {
                for (const auto &control : panel.view.registrations()) buttons.bringToFront(control->id());
            }
        }
        const auto &panel = lan->fullSize ? lan->layout.full : lan->layout.overview;
        lan->overlay->bounds = lan->open ? panel : hidden;
        if (lan->open) buttons.bringToFront(lan->overlay->id());
        std::optional<std::size_t> inspected;
        const auto &bridge = lan->topology.find(lan->inspected)->isolationBridge;
        const auto clip = lan->projectionClip();
        const auto fitExtent = lan->open && !lan->fullSize ? lan->fittedExtent() : lan->extent;
        for (auto &node : lan->nodes) {
            const auto level = lan->visibility(*node.node);
            const bool visible = lan->open && level;
            const auto slots = lan->open ? LanView::bridgeSlots(*node.node, bridge) : 0;
            const auto *caption = lan->layout.nodeCaption(node.row, level, slots);
            if (lan->open) lan->project(node, fitExtent, clip);
            const auto &area = node.bounds;
            if (lan->open && caption) node.caption = positioned(*caption, area);
            else node.caption.reset();
            if (level && caption) node.button->caption = caption->text;
            else node.button->caption.clear();
            auto bounds = area;
            bool hittable = visible;
            if (visible) {
                SDL_Rect clipped;
                hittable = SDL_GetRectIntersection(&bounds, &clip, &clipped);
                // ButtonManager treats the last pixel as inclusive, even for a one-pixel hit area.
                if (hittable && (lan->fullSize || !SDL_RectsEqual(&bounds, &clipped)))
                    bounds = {clipped.x, clipped.y, clipped.w - 1, clipped.h - 1};
            }
            node.button->bounds = hittable ? bounds : hidden;
            if (hittable) buttons.bringToFront(node.button->id());
            if (visible && node.node->id == lan->inspected) inspected = node.row;
        }
        if (!inspected) lan->preview.reset();
        else if (!lan->preview || lan->preview->row != *inspected)
            lan->preview.emplace(shared, lan->layout, *inspected, now, now);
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
        if (lan->preview) {
            for (const auto &region : lan->preview->regions) publishLanText(region.slot, region.text());
        }
        syncLanPursuitRegions();
    }
    void refreshLan() {
        if (!lan) return;
        syncLanPursuitRegions();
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
    const LanNode &displayedLanNode() const {
        const auto id = lan->retainedPage ? lan->retainedPage->node : lan->current;
        return *lan->topology.find(id);
    }
    Admission displayedAdmission() const {
        if (lan->retainedPage) return lan->retainedPage->admission;
        if (lockControlsAvailable()) return Admission::Granted;
        const auto *pending = started ? session.lanPasswordNode() : nullptr;
        if (pending && hasPasswordStatus(pending->kind))
            return Admission::Pending;
        return Admission::Open;
    }
    bool entryAction(const Engine::Input &input, bool repeated = false) {
        if (!lan || lan->open || lan->parked) return false;
        const auto &page = entryStatus();
        const auto &commands = page.controls;
        if (commands.empty()) return false;
        const auto buttonAction = commands.size() == 1 ? commands.front().command.action : std::string{};
        const auto result = entries.form->dispatch(input, session.state()->speed > 0, repeated, buttonAction, page.kind);
        if (!result.command) return !result.state.empty();
        const auto &[name, argument] = *result.command;
        if (!argument.empty()) throw std::runtime_error("Unexpected LAN entry argument");
        if (name == "password" && (session.lanPasswordNode() || session.lanLogServerPage()))
            request = PublicServiceRequest::LanNodePassword;
        else if (name == "authenticate" && (session.lanMainServerPage() || session.lanAuthenticationPage()))
            request = PublicServiceRequest::LanAuthenticate;
        else if (name == "enable-locks" || name == "disable-locks") {
            if (atBridge() || lockControlsAvailable())
                request = name == "enable-locks" ? PublicServiceRequest::LanEnableLocks : PublicServiceRequest::LanDisableLocks;
        } else throw std::runtime_error("Invalid LAN entry command");
        return true;
    }
    void entryClick(const std::string &id) {
        for (const auto &control : entryStatus().controls) {
            if (entries.controls[control.slot].id != id) continue;
            entryAction({"action", control.command.action});
            return;
        }
    }
    void installEntries(EntryPages next) {
        installLanButtons(entries.controls, next.controls, &State::entryClick);
        entries = std::move(next);
    }
    void setStatusBounds(bool parked) {
        const auto &page = entryStatus();
        for (auto &control : entries.controls) control.button->bounds = LanView::hiddenBounds;
        for (const auto &region : page.regions) {
            auto &button = *entries.controls[region.slot].button;
            button.bounds = parked ? LanView::hiddenBounds : region.text().bounds;
            button.caption = region.text().text;
        }
        if (parked || (lan && lan->open)) return;
        for (const auto &control : page.controls) {
            auto &button = *entries.controls[control.slot].button;
            button.bounds = control.command.caption.bounds;
            button.caption = control.command.caption.text;
        }
    }
    EntryStatus restartedStatus(const EntryStatus &page) const {
        EntryStatus status{page.kind, {}, page.controls};
        status.regions.reserve(page.regions.size());
        for (const auto &region : page.regions)
            status.regions.push_back({region.slot, region.label, {}, {}});
        status.start(shared, now, now);
        return status;
    }
    void publishLanStatus(EntryStatus &page, EntryStatus next, bool parked) {
        lan->parked = parked;
        startedAt = now;
        page = std::move(next);
        resetRadio();
        setLanControls();
    }
    void syncLanPage() {
        if (lan && (!showsRadioTransmitter() || lan->parked)) resetRadio();
        if (!lan || !lan->parked) {
            startedAt = now;
            entryStatus().start(shared, now, now);
        }
        if (lan) setLanControls();
        else setStatusBounds(false);
    }
    void reloadStatus(const ContentSet &content, std::uint32_t time) {
        auto next = entryPages(*session.state(), [&content](std::string_view) { return &content; });
        entryStatus(next).start(shared, startedAt, time);
        installEntries(std::move(next));
        now = time;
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
    void prepareArrival(Arrival arrival, const LanNode &node, const std::function<void()> &commit,
                        const LanArrivalPublication &apply) {
        if (arrival == Arrival::Retain) {
            const auto retained = lan->retainedPage.value_or(LanView::RetainedPage{lan->current, displayedAdmission()});
            apply({nullptr, true, [&] {
                lan->current = node.id;
                lan->retainedPage = retained;
                setLanControls();
            }}, commit);
            return;
        }
        auto *viewNode = lan->topology.find(node.id);
        if (!viewNode) throw std::logic_error("LAN arrival has no destination in the current map");
        const bool pending = arrival == Arrival::Pending || arrival == Arrival::Password;
        const auto legacy = entries.legacyHops.at(node.kind);
        if (legacy && node.kind == LanNodeKind::Modem && pending) arrival = *legacy;
        const bool password = arrival == Arrival::Password;
        const auto admission = pending ? Admission::Pending : Admission::Open;
        const auto publish = [&](EntryStatus &page, EntryStatus status) {
            lan->current = lan->selected = node.id;
            viewNode->visibility = node.visibility;
            lan->retainedPage.reset();
            lan->open = false;
            publishLanStatus(page, std::move(status), password);
        };
        if (node.kind != LanNodeKind::RadioReceiver || entries.nodes.contains(node.id)) {
            auto &page = entryStatus(entries, node, admission);
            auto status = restartedStatus(page);
            apply({password ? &node : nullptr, false, [&] { publish(page, std::move(status)); }}, commit);
            return;
        }

        auto nextControls = entries.controls;
        auto receiver = composeEntry(*entries.form, nextControls, route.back(), lanNodeScriptKind(node.kind), &node);
        const auto variant = entries.variants.find({node.kind, admission});
        std::optional<EntryStatus> status;
        if (variant == entries.variants.end()) receiver.start(shared, now, now);
        else status.emplace(restartedStatus(variant->second));

        const auto nodePage = entries.nodes.try_emplace(node.id).first;
        bool published = false;
        try {
            installLanButtons(entries.controls, nextControls, &State::entryClick);
            apply({nullptr, false, [&] {
                entries.controls.swap(nextControls);
                published = true;
                if (status) {
                    nodePage->second = std::move(receiver);
                    publish(variant->second, std::move(*status));
                } else {
                    publish(nodePage->second, std::move(receiver));
                }
            }}, commit);
        } catch (...) {
            if (!published) {
                for (const auto &control : std::span(nextControls).subspan(entries.controls.size()))
                    controls.remove(control.button);
                entries.nodes.erase(nodePage);
            }
            throw;
        }
    }
    void radioReply() {
        bool preparingReceiver = false;
        try {
            const auto prepare = [&](Arrival arrival, const LanNode &node, const std::function<void()> &commit) {
                preparingReceiver = true;
                prepareArrival(arrival, node, commit, [](const LanPresentation &presentation, const auto &publish) {
                    publish();
                    presentation.publish();
                });
            };
            if (!session.connectLanRadio(*shared.content, prepare)) setRadioStatus(Radio::Miss);
        } catch (...) {
            if (preparingReceiver) {
                resetRadio();
                error = "LAN receiver presentation failed";
            } else {
                lan->transmitter->signalDeadlines.clear();
                setRadioStatus(Radio::Miss);
                error = "LAN radio selection failed";
            }
        }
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
        if (!radio.signalDeadlines.canSchedule(delay)) throw std::runtime_error("Invalid LAN radio timer");
        setRadioStatus(Radio::Testing);
        radio.signalDeadlines.schedule(now, delay);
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
        while (radio.signalDeadlines.takeDue(now)) {
            radio.redrawRequested = true;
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
    struct MapOpening {
        std::uint32_t inspected, selected;
        SDL_Point center;
        bool extend;
        LanView::Preview preview;
    };
    MapOpening prepareMapOpening(std::span<const std::uint32_t> path, bool resetting) try {
        const auto &form = *lan->layout.form;
        const auto inPath = [&](std::int64_t id) {
            return std::ranges::find(path, id) != path.end();
        };
        struct Plan {
            const LanView::NodeControl *inspection, *destination;
            SDL_Point center;
            bool extend;
        };
        std::optional<Plan> plan;
        using enum ScriptKind;
        const std::array<ScriptValue, 9> args{
            form.page, std::string("open-map"), lan->fullSize,
            std::int64_t(resetting ? lan->root : lan->current),
            std::int64_t(resetting ? lan->root : lan->selected), std::int64_t(lan->inspected), std::int64_t(lan->root),
            std::int64_t(path.empty() ? lan->root : path.back()), resetting
        };
        const auto result = form.content.invokeView(form.target, "handle", args, {
            {"node_visibility", {Integer}, Integer, [&](auto a) -> ScriptValue {
                const auto *node = lan->findNode(std::get<std::int64_t>(a[0]));
                return std::int64_t(node ? lan->visibility(*node->node) : 0);
            }},
            {"node_in_path", {Integer}, Boolean, [&](auto a) -> ScriptValue {
                return inPath(std::get<std::int64_t>(a[0]));
            }},
            {"open_map", {Integer, Integer, Integer, Boolean}, Nil, [&](auto a) -> ScriptValue {
                if (plan) throw std::runtime_error("LAN map opening already selected");
                const auto *inspection = lan->findNode(std::get<std::int64_t>(a[0]));
                const auto *destination = lan->findNode(std::get<std::int64_t>(a[1]));
                if (!inspection || !lan->visibility(*inspection->node) ||
                    !destination || lan->visibility(*destination->node) != 2)
                    throw std::runtime_error("Invalid LAN map opening target");
                plan.emplace(inspection, destination, lan->cameraCenter(std::get<std::int64_t>(a[2])),
                             std::get<bool>(a[3]));
                return {};
            }},
        });
        if (result != form.page || !plan)
            throw std::runtime_error("Expected a LAN map opening plan");

        const auto &next = *plan;
        if (resetting && (next.extend || next.destination->node->id != lan->root))
            throw std::runtime_error("LAN reset opening must keep the entry route");
        return {next.inspection->node->id, next.destination->node->id, next.center, next.extend,
                LanView::Preview(shared, lan->layout, next.inspection->row, now, now)};
    } catch (...) {
        lan->openingFailed = true;
        throw;
    }
    void publishMapOpening(MapOpening opening) {
        lan->inspected = opening.inspected;
        lan->selected = opening.selected;
        lan->center = opening.center;
        lan->preview = std::move(opening.preview);
        lan->open = true;
        lan->openingFailed = false;
    }
    void openLanMap(const SessionState &snapshot, const std::function<void()> &publish) {
        const auto path = session.lanPath();
        auto next = prepareMapOpening(path, false);
        bool published = false;
        if (next.extend && std::ranges::find(path, next.selected) == path.end()) {
            std::vector<std::uint32_t> candidate(path.begin(), path.end());
            candidate.push_back(next.selected);
            published = session.stageLanPath(candidate, snapshot, publish);
        }
        if (!published) publish();
        publishMapOpening(std::move(next));
        setLanControls();
    }
    void nodeAction(const LanView::NodeControl &node) {
        const auto level = lan->visibility(*node.node);
        if (!lan->open || !level) return;
        const auto path = session.lanPath();
        const auto &form = *lan->layout.form;
        const std::array<ScriptValue, 6> args{
            form.page, std::string("node"), lan->fullSize, lanNodeScriptKind(node.node->kind),
            std::int64_t(level), std::ranges::find(path, node.node->id) != path.end()
        };
        editMap(args, &node);
    }
    void mapAction(const std::string &id) {
        const auto *control = lan->layout.find(id);
        if (!lan->open || !control || !control->visible) return;
        const auto &form = *lan->layout.form;
        const std::array<ScriptValue, 8> args{
            form.page, control->visible->action, lan->fullSize, std::int64_t(lan->current),
            std::int64_t(lan->selected), std::int64_t(lan->inspected), std::int64_t(lan->root),
            std::int64_t(session.lanPath().size())
        };
        editMap(args, nullptr);
    }
    struct NodeEdit {
        bool select, extend;
        std::optional<LanProbePlacement> placement;
    };
    void publishNodeEdit(const LanView::NodeControl &control, const NodeEdit &edit,
                         std::span<const std::uint32_t> path) {
        const auto id = control.node->id;
        LanView::Preview preview(shared, lan->layout, control.row, now, now);
        const auto offerTool = [&] {
            if (!edit.placement) return;
            if (const auto *tasks = session.tasks(); tasks && tasks->selected())
                session.targetLanTool(tasks->selected(), id, *edit.placement);
        };
        bool publishedTool = false;
        if (edit.extend && std::ranges::find(path, id) == path.end()) {
            std::vector<std::uint32_t> candidate(path.begin(), path.end());
            candidate.push_back(id);
            publishedTool = session.stageLanPath(candidate, *session.state(), offerTool);
        }
        if (!publishedTool) offerTool();
        if (edit.select) lan->selected = id;
        lan->inspected = id;
        lan->preview = std::move(preview);
    }
    void editMap(std::span<const ScriptValue> args, const LanView::NodeControl *node) {
        const auto &form = *lan->layout.form;
        struct Viewport {
            bool fullSize;
            SDL_Point center;
        };
        struct Retraction {
            std::size_t keep;
            std::uint32_t selection;
        };
        struct Connect {
            std::size_t position;
        };
        enum class OverlayAction { Close, Reset };
        std::variant<std::monostate, Viewport, Retraction, Connect, NodeEdit, OverlayAction> edit;
        const auto path = session.lanPath();
        const auto requireUnplanned = [&] {
            if (edit.index() != 0) throw std::runtime_error("LAN map edit already selected");
        };
        using enum ScriptKind;
        const auto result = form.content.invokeView(form.target, "handle", args, {
            {"node_edit", {Boolean, Boolean, Boolean, Integer, Integer}, Nil, [&](auto a) -> ScriptValue {
                requireUnplanned();
                const bool select = std::get<bool>(a[0]), extend = std::get<bool>(a[1]);
                if (!node || (select && lan->visibility(*node->node) != 2) || (extend && !select))
                    throw std::runtime_error("Invalid LAN node edit");
                const int dx = ViewArguments::number(a[3], -1024, 1024);
                const int dy = ViewArguments::number(a[4], -768, 768);
                std::optional<LanProbePlacement> placement;
                if (std::get<bool>(a[2])) {
                    const auto &bounds = node->bounds;
                    placement = LanProbePlacement{bounds.x + dx, bounds.y + bounds.h + dy};
                }
                edit.emplace<NodeEdit>(select, extend, placement);
                return {};
            }},
            {"viewport", {Boolean, Integer, Integer, Integer}, Nil, [&](auto a) -> ScriptValue {
                requireUnplanned();
                const bool full = std::get<bool>(a[0]);
                const auto dx = std::get<std::int64_t>(a[2]), dy = std::get<std::int64_t>(a[3]);
                if (!std::in_range<int>(dx) || !std::in_range<int>(dy) || (!full && (dx || dy)))
                    throw std::runtime_error("Invalid LAN camera offset");
                const auto origin = lan->cameraCenter(std::get<std::int64_t>(a[1]));
                edit.emplace<Viewport>(full, lan->offsetCamera(origin, static_cast<int>(dx), static_cast<int>(dy)));
                return {};
            }},
            {"path_node", {Integer}, Integer, [&](auto a) -> ScriptValue {
                const auto index = std::get<std::int64_t>(a[0]);
                if (index < 1 || index > std::ssize(path))
                    throw std::runtime_error("Invalid LAN path position");
                return std::int64_t(path[index - 1]);
            }},
            {"retract_path", {Integer, Integer}, Nil, [&](auto a) -> ScriptValue {
                requireUnplanned();
                const auto keep = std::get<std::int64_t>(a[0]);
                if (keep < 1 || keep >= std::ssize(path))
                    throw std::runtime_error("Invalid retained LAN path length");
                const auto prefix = path.first(keep);
                const auto selection = std::ranges::find(prefix, std::get<std::int64_t>(a[1]));
                if (selection == prefix.end())
                    throw std::runtime_error("LAN selection must be on the retained path");
                edit.emplace<Retraction>(prefix.size(), *selection);
                return {};
            }},
            {"path_index", {Integer, Boolean}, Integer, [&](auto a) -> ScriptValue {
                const auto id = std::get<std::int64_t>(a[0]);
                if (std::get<bool>(a[1]))
                    return std::int64_t(std::ranges::find(path | std::views::reverse, id).base() - path.begin());
                const auto found = std::ranges::find(path, id);
                return found == path.end() ? std::int64_t{0} : std::int64_t(found - path.begin() + 1);
            }},
            {"connect_path", {Integer}, Nil, [&](auto a) -> ScriptValue {
                requireUnplanned();
                const auto index = std::get<std::int64_t>(a[0]);
                if (index < 1 || index > std::ssize(path))
                    throw std::runtime_error("Invalid LAN destination position");
                edit.emplace<Connect>(static_cast<std::size_t>(index));
                return {};
            }},
            {"close_map", {}, Nil, [&](auto) -> ScriptValue {
                requireUnplanned();
                edit.emplace<OverlayAction>(OverlayAction::Close);
                return {};
            }},
            {"reset_path", {}, Nil, [&](auto) -> ScriptValue {
                requireUnplanned();
                if (path.size() <= 1) throw std::runtime_error("LAN reset requires a staged hop");
                edit.emplace<OverlayAction>(OverlayAction::Reset);
                return {};
            }},
        });
        if (edit.index() == 0) {
            if (!result.empty() && result != form.page) throw std::runtime_error("Unexpected form state");
            return;
        }
        if (result != form.page || (node && !std::holds_alternative<NodeEdit>(edit)))
            throw std::runtime_error("Invalid LAN map edit");

        if (const auto *selection = std::get_if<NodeEdit>(&edit)) {
            publishNodeEdit(*node, *selection, path);
        } else if (const auto *viewport = std::get_if<Viewport>(&edit)) {
            lan->fullSize = viewport->fullSize;
            lan->center = viewport->center;
        } else if (const auto *retraction = std::get_if<Retraction>(&edit)) {
            if (!session.stageLanPath(path.first(retraction->keep))) return;
            lan->selected = retraction->selection;
        } else if (const auto *destination = std::get_if<Connect>(&edit)) {
            const auto route = path.first(destination->position);
            if (route.back() == lan->current) return;
            LanDestination target{{route.begin(), route.end()}, session.remoteAccessEpoch()};
            request.emplace(PublicServiceRequest::LanConnect).lanDestination = std::move(target);
            return;
        } else if (std::get<OverlayAction>(edit) == OverlayAction::Reset) {
            request = PublicServiceRequest::LanReset;
            return;
        } else {
            lan->open = false;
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
            return lanNodeScriptKind(variants.at(index - 1).kind);
        };
        model.number = [&](int index, std::string_view field) {
            if (field != "subnet") throw std::invalid_argument("Unknown LAN preview flag");
            return variants.at(index - 1).subnet ? 1 : 0;
        };
        const bool hasBridge = std::ranges::find(lan->topology.nodes, LanNodeKind::IsolationBridge, &LanNode::kind) !=
            lan->topology.nodes.end();
        model.extra = {hasBridge};
        ButtonManager staging;
        std::map<std::string, std::shared_ptr<LanView::Command>> actions;
        ViewList canvas(renderer, ViewSource(shared, form.content), staging, controls.messages(), form.target, now,
            [&](const auto &button, std::string action) {
                auto command = std::make_shared<LanView::Command>();
                command->action = std::move(action);
                actions.emplace(button->id(), std::move(command));
            });
        using RegionSources = std::vector<std::pair<std::string, std::string>>;
        std::vector<RegionSources> previews(variants.size());
        std::map<LanView::Layout::CaptionCase, std::string> nodeSources;
        std::map<std::string, RegionSources, std::less<>> notices;
        using enum LanPursuitPhase;
        for (const auto phase : {Dormant, Alert, Following, Caught}) notices.try_emplace(std::string(lanPursuitPhaseName(phase)));
        const auto declareText = [](RegionSources &regions, auto args) {
            const auto &id = std::get<std::string>(args[1]);
            if (id.empty() || std::ranges::find(regions, id, &RegionSources::value_type::first) != regions.end())
                throw std::runtime_error("Invalid or duplicate LAN text region");
            regions.emplace_back(id, std::get<std::string>(args[2]));
        };
        using enum ScriptKind;
        model.bindings.push_back({"node_caption", {Integer, Integer, Integer, String}, Nil, [&](auto args) -> ScriptValue {
            const auto row = std::get<std::int64_t>(args[0]);
            const auto level = std::get<std::int64_t>(args[1]);
            const auto slots = std::get<std::int64_t>(args[2]);
            if (level < 0 || level > 2 || (level == 2 ? row < 1 || row > model.count : row != 0) ||
                slots < 0 || slots > (hasBridge ? 3 : 0) || (!level && !slots))
                throw std::runtime_error("Invalid LAN node caption case");
            if (!nodeSources.emplace(LanView::Layout::CaptionCase{int(row), int(level), int(slots)},
                                     std::get<std::string>(args[3])).second)
                throw std::runtime_error("Duplicate LAN node caption case");
            return {};
        }});
        model.bindings.push_back({"preview_text", {Integer, String, String}, Nil, [&](auto args) -> ScriptValue {
            const auto row = std::get<std::int64_t>(args[0]);
            if (row < 1 || row > model.count) throw std::runtime_error("Invalid LAN preview row");
            declareText(previews[row - 1], args);
            return {};
        }});
        model.bindings.push_back({"pursuit_text", {String, String, String}, Nil, [&](auto args) -> ScriptValue {
            const auto phase = notices.find(std::get<std::string>(args[0]));
            if (phase == notices.end()) throw std::runtime_error("Invalid LAN pursuit phase for text");
            declareText(phase->second, args);
            return {};
        }});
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
        const auto layerBinding = []<class Layer, std::size_t N>(std::string name, std::vector<Layer> &order,
                                                               const std::array<const char *, N> &names) {
            return ScriptHostFunction{std::move(name), {String}, Nil, [&order, &names](auto args) -> ScriptValue {
                const auto &name = std::get<std::string>(args[0]);
                const auto found = std::ranges::find(names, name);
                if (found == names.end()) throw std::runtime_error("Unknown LAN draw layer " + name);
                const auto layer = static_cast<Layer>(found - names.begin());
                if (std::ranges::find(order, layer) != order.end())
                    throw std::runtime_error("Duplicate LAN draw layer " + name);
                order.push_back(layer);
                return {};
            }};
        };
        model.bindings.push_back(layerBinding("layer", layout.layers, LanView::layerNames));
        model.bindings.push_back(layerBinding("node_layer", layout.nodeLayers, LanView::nodeLayerNames));
        model.bindings.push_back({"node_background", {Boolean, Boolean, String}, Nil, [&](auto args) -> ScriptValue {
            const std::array facts{std::get<bool>(args[0]), std::get<bool>(args[1])};
            const auto &name = std::get<std::string>(args[2]);
            std::optional<ButtonState> style;
            if (!name.empty()) {
                constexpr std::array names{"normal", "highlighted", "pressed"};
                constexpr std::array styles{ButtonState::Normal, ButtonState::Highlighted, ButtonState::Pressed};
                const auto found = std::ranges::find(names, name);
                if (found == names.end()) throw std::runtime_error("Unknown LAN node background " + name);
                style = styles[found - names.begin()];
            }
            if (!layout.backgrounds.emplace(facts, style).second)
                throw std::runtime_error("Duplicate LAN node background case");
            return {};
        }});
        model.bindings.push_back({"node_markers", {Boolean, Boolean, Boolean, String, String}, Nil, [&](auto args) -> ScriptValue {
            const std::array facts{std::get<bool>(args[0]), std::get<bool>(args[1]), std::get<bool>(args[2])};
            if (!facts[0] && !facts[1] && !facts[2])
                throw std::runtime_error("LAN node markers require a visible relationship");
            const LanView::NodeMarkers markers{
                LanView::optionalInk(std::get<std::string>(args[3])),
                LanView::optionalInk(std::get<std::string>(args[4])),
            };
            if (!layout.markers.emplace(facts, markers).second)
                throw std::runtime_error("Duplicate LAN node marker case");
            return {};
        }});
        model.bindings.push_back({"wire_style", {Boolean, Boolean, Boolean, Boolean, String, String}, Nil,
                                  [&](auto args) -> ScriptValue {
            const LanView::WireCase facts{std::get<bool>(args[0]), std::get<bool>(args[1]),
                                         std::get<bool>(args[2]), std::get<bool>(args[3])};
            const LanView::WireStyle style{
                LanView::optionalInk(std::get<std::string>(args[4])),
                LanView::optionalInk(std::get<std::string>(args[5])),
            };
            if ((!facts.complete && (facts.staged || style.line)) || (facts.followed && !facts.staged))
                throw std::runtime_error("Invalid LAN wire style case");
            if (!layout.wires.emplace(facts, style).second)
                throw std::runtime_error("Duplicate LAN wire style case");
            return {};
        }});
        model.bindings.push_back({"ink", {String, Integer}, Nil, [&](auto args) -> ScriptValue {
            const auto ink = LanView::inkRole(std::get<std::string>(args[0]));
            auto &slot = layout.palette[static_cast<std::size_t>(ink)];
            if (slot) throw std::runtime_error("Duplicate LAN ink " + std::get<std::string>(args[0]));
            slot = ViewArguments::packedColor(args[1]);
            return {};
        }});
        model.bindings.push_back({"frame_nodes", {Integer}, Nil, [&](auto args) -> ScriptValue {
            if (layout.frameVisibility) throw std::runtime_error("Duplicate LAN framing policy");
            layout.frameVisibility = ViewArguments::number(args[0], 0, 2);
            return {};
        }});
        canvas.compose(form.page, route.back(), model, now);
        std::set<std::string> consumed;
        const auto take = [&](const std::string &id) {
            if (!consumed.insert(id).second)
                throw std::runtime_error("Reused LAN label " + id);
            return canvas.takeLabel(id);
        };
        const auto fixed = [&](const std::string &id) {
            auto label = take(id);
            if (label.duration) throw std::runtime_error("Unexpected LAN reveal for " + id);
            return std::move(label.text);
        };
        const auto region = [&](const char *id) {
            if (!canvas.inputRegion(id)) throw std::runtime_error(std::string("Missing LAN region ") + id);
            consumed.insert(id);
            return staging.get(id)->bounds;
        };
        layout.nodeBounds = region("node");
        const auto &bounds = layout.nodeBounds;
        if (bounds.x || bounds.y || bounds.w <= 8 || bounds.h <= 4)
            throw std::runtime_error("Invalid LAN node dimensions");
        std::map<std::string, std::size_t> labelIndices;
        for (const auto &[key, source] : nodeSources) {
            const auto [label, inserted] = labelIndices.try_emplace(source, layout.nodeLabels.size());
            if (inserted) {
                auto text = fixed(source);
                if (!SDL_RectsEqual(&text.bounds, &bounds))
                    throw std::runtime_error("Mismatched LAN label " + source);
                layout.nodeLabels.push_back(std::move(text));
            }
            layout.nodeCaptions.emplace(key, label->second);
        }
        layout.overview = region("overview");
        layout.full = region("full");
        layout.fitted = region("fitted");
        layout.viewport = region("viewport");
        if (!layout.frameVisibility) throw std::runtime_error("Missing LAN framing policy");
        const auto checkArea = [&](const SDL_Rect &panel, const SDL_Rect &area) {
            SDL_Rect inside;
            if (area.w < bounds.w || area.h < bounds.h || !SDL_GetRectIntersection(&panel, &area, &inside) ||
                !SDL_RectsEqual(&area, &inside))
                throw std::runtime_error("Invalid LAN projection area");
        };
        checkArea(layout.overview, layout.fitted);
        checkArea(layout.full, layout.viewport);
        if (!actions.empty() && layout.controls.empty())
            throw std::runtime_error("Missing LAN button visibility");
        for (const auto &[id, command] : actions)
            command->caption = fixed(id);
        const auto readRegions = [&](const RegionSources &sources, std::size_t firstSlot, bool timed) {
            std::vector<LanView::Layout::Region> regions;
            for (const auto &[id, source] : sources) {
                const auto existing = std::ranges::find(layout.controls, id, &LanView::Control::id);
                const auto slot = static_cast<std::size_t>(existing - layout.controls.begin());
                if (actions.contains(id) || slot < firstSlot)
                    throw std::runtime_error("LAN text region conflicts with another map control");
                if (existing == layout.controls.end()) layout.controls.emplace_back(id).actionable = false;
                auto label = take(source);
                if (!timed && label.duration) throw std::runtime_error("Unexpected LAN reveal for " + source);
                regions.push_back({slot, std::move(label)});
            }
            return regions;
        };
        const auto firstPreviewSlot = layout.controls.size();
        for (const auto &sources : previews)
            layout.previews.push_back(readRegions(sources, firstPreviewSlot, true));
        layout.firstPursuitSlot = layout.controls.size();
        for (const auto &[phase, sources] : notices)
            layout.pursuit.emplace(phase, readRegions(sources, layout.firstPursuitSlot, false));
        if (canvas.registrations().size() != consumed.size())
            throw std::runtime_error("Unexpected LAN preview controls");
        if (layout.layers.size() != LanView::layerNames.size() || layout.layers.front() != LanView::Layer::Panel ||
            layout.nodeLayers.size() != LanView::nodeLayerNames.size())
            throw std::runtime_error("LAN draw order requires each layer once with the panel first");
        if (!std::ranges::all_of(layout.palette, [](const auto &ink) { return ink.has_value(); }))
            throw std::runtime_error("Incomplete LAN palette");
        return layout;
    }
    template<class Control>
    void installLanButtons(const std::vector<Control> &previous, std::vector<Control> &next,
                           void (State::*action)(const std::string &)) {
        const auto find = [](const auto &list, const auto &id) { return std::ranges::find(list, id, &Control::id); };
        try {
            for (auto &control : next) {
                if (const auto old = find(previous, control.id); old != previous.end()) {
                    if (control.actionable != old->actionable)
                        throw std::runtime_error("LAN control changes interaction role");
                    control.button = old->button;
                    continue;
                }
                if (buttons.get(control.id)) throw std::runtime_error("LAN control identity conflicts");
                control.button = controls.add(control.id, LanView::hiddenBounds);
                if (control.actionable)
                    lanAction(control.button, [id = control.id, action](State &s) { (s.*action)(id); });
            }
        } catch (...) {
            for (const auto &control : next)
                if (control.button && find(previous, control.id) == previous.end()) controls.remove(control.button);
            throw;
        }
        for (const auto &old : previous) {
            if (find(next, old.id) != next.end()) continue;
            old.button->bounds = LanView::hiddenBounds;
            controls.remove(old.button);
        }
    }
    void installMap(LanView::Layout layout, std::uint32_t time) {
        std::optional<LanView::Preview> preview;
        if (lan->preview)
            preview.emplace(shared, layout, lan->preview->row, lan->preview->started, time);
        installLanButtons(lan->layout.controls, layout.controls, &State::mapAction);
        lan->preview = std::move(preview);
        lan->layout = std::move(layout);
        now = time;
    }
    void reloadPreview(const ContentSet &content, std::uint32_t time) {
        installMap(composeMap([&content](std::string_view) { return &content; }), time);
        lan->openingFailed = false;
        setLanControls();
    }
    void presentLan(const GameEntry::SelectView &select) {
        if (std::ranges::find(lan->topology.nodes, LanNodeKind::RadioTransmitter, &LanNode::kind) != lan->topology.nodes.end()) {
            lan->transmitter.emplace();
            presentRadio(select, now);
        }
        lan->overlay = controls.add("lan_overlay", LanView::hiddenBounds);
        for (const auto action : {PointerAction::Down, PointerAction::Move, PointerAction::Up})
            lan->overlay->on(action, {});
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
        const auto &entry = *lan->topology.find(lan->root);
        const SDL_Point origin{entry.x, entry.y};
        lan->extent = {origin, origin};
        for (auto &node : eligible) {
            lan->extent.include(node);
            const LanView::Variant variant{node.kind, !node.validSubnets.empty()};
            const auto row = std::size_t(std::ranges::find(lan->variants, variant) - lan->variants.begin());
            if (row == lan->variants.size()) lan->variants.push_back(variant);
            auto button = controls.add("lansystem " + std::to_string(node.id), LanView::hiddenBounds);
            lanAction(button, [index = lan->nodes.size()](State &s) {
                s.nodeAction(s.lan->nodes[index]);
            });
            lan->nodes.push_back({&node, std::move(button), row});
        }
        installMap(composeMap(select), now);
    }
    void drawLan() {
        if (lan->open)
            lan->draw(renderer, backgrounds, painter, buttons, session.lanPath(),
                      session.lanPursuit().administrator, lanPursuitRegions());
    }
};
void PublicServicePage::State::LanView::drawLinks(SDL_Renderer &renderer, SDL_Rect mapClip,
                                                  std::span<const std::uint32_t> path,
                                                  std::optional<std::uint32_t> administratorNode) const {
    const SDL_FRect wireClip{float(mapClip.x), float(mapClip.y), float(mapClip.w), float(mapClip.h)};
    check(SDL_SetRenderClipRect(&renderer, &mapClip));
    const auto administratorStep = administratorNode ? std::ranges::find(path, *administratorNode) : path.end();
    for (const auto &link : topology.links) {
        if (link.visibility == 0) continue;
        const auto findControl = [&](std::uint32_t id) {
            return std::ranges::find(nodes, id, [](const auto &node) { return node.node->id; });
        };
        const auto from = findControl(link.from), to = findControl(link.to);
        const auto endpoint = [&](const LanView::NodeControl &node, bool first) {
            const auto &size = layout.nodeBounds;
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
        const bool anchored = link.anchors.has_value();
        if (link.visibility < 3) {
            const auto style = layout.wires.find({false, anchored, false, false});
            if (style == layout.wires.end() || !style->second.endpoint) continue;
            const bool first = link.visibility == 1;
            const auto origin = first ? from : to;
            if (origin == nodes.end()) continue;
            layout.setInk(renderer, *style->second.endpoint);
            marker(endpoint(*origin, first));
            continue;
        }
        if (from == nodes.end() || to == nodes.end()) continue;
        const auto fromStep = std::ranges::find(path, link.from);
        const auto toStep = std::ranges::find(path, link.to);
        const bool staged = fromStep != path.end() && toStep != path.end() &&
            (fromStep + 1 == toStep || toStep + 1 == fromStep);
        const bool followed = staged && administratorStep != path.end() && administratorStep >= std::max(fromStep, toStep);
        const auto style = layout.wires.find({true, anchored, staged, followed});
        if (style == layout.wires.end()) continue;
        auto a = endpoint(*from, true), b = endpoint(*to, false);
        if (style->second.endpoint) {
            layout.setInk(renderer, *style->second.endpoint);
            marker(a);
            marker(b);
        }
        if (style->second.line &&
            SDL_GetRectAndLineIntersectionFloat(&wireClip, &a.x, &a.y, &b.x, &b.y)) {
            layout.setInk(renderer, *style->second.line);
            check(SDL_RenderLine(&renderer, a.x, a.y, b.x, b.y));
        }
    }
}

void PublicServicePage::State::LanView::drawNodes(SDL_Renderer &renderer, ButtonBackgrounds &backgrounds,
                                                  RemoteTextPainter &painter, SDL_Rect mapClip,
                                                  std::span<const std::uint32_t> path,
                                                  std::optional<std::uint32_t> administratorNode) const {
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
        const bool related = controller || guard || authLock == id || bridgeSlots(*node.node, inspectedNode.isolationBridge);
        const bool subnet = std::ranges::find(inspectedNode.validSubnets, id) != inspectedNode.validSubnets.end();
        if (!level && !related && !subnet) continue;
        const auto &bounds = node.bounds;
        SDL_Rect clip;
        if (!SDL_GetRectIntersection(&bounds, &mapClip, &clip)) continue;
        check(SDL_SetRenderClipRect(&renderer, &clip));
        for (const auto layer : layout.nodeLayers) {
            switch (layer) {
            case NodeLayer::Background:
                if (level) {
                    const auto style = layout.backgrounds.find({id == selected, std::ranges::find(path, id) != path.end()});
                    if (style != layout.backgrounds.end() && style->second) backgrounds.button(bounds, *style->second);
                }
                break;
            case NodeLayer::Caption:
                if (node.caption) painter.draw(*node.caption, 255, &clip);
                break;
            case NodeLayer::Markers: {
                const bool administrator = level && administratorNode == node.node->id;
                const auto markers = layout.markers.find({administrator, related, subnet});
                if (markers == layout.markers.end()) break;
                if (markers->second.outline) {
                    layout.setInk(renderer, *markers->second.outline);
                    const SDL_FRect marker{float(bounds.x), float(bounds.y), float(bounds.w), float(bounds.h)};
                    check(SDL_RenderRect(&renderer, &marker));
                }
                if (markers->second.underline) {
                    layout.setInk(renderer, *markers->second.underline);
                    const SDL_FRect underline{float(bounds.x + 4), float(bounds.y + bounds.h - 4), float(bounds.w - 8), 2};
                    check(SDL_RenderFillRect(&renderer, &underline));
                }
                break;
            }
            }
        }
    }
}

void PublicServicePage::State::LanView::draw(SDL_Renderer &renderer, ButtonBackgrounds &backgrounds,
                                             RemoteTextPainter &painter, const ButtonManager &buttons,
                                             std::span<const std::uint32_t> path,
                                             std::optional<std::uint32_t> administratorNode,
                                             std::span<const Layout::Region> pursuit) const {
    const auto panel = overlay->bounds;
    const auto mapClip = projectionClip();
    for (const auto layer : layout.layers) {
        switch (layer) {
        case Layer::Panel:
            check(SDL_SetRenderClipRect(&renderer, &panel));
            backgrounds.panel(panel);
            break;
        case Layer::Pursuit:
            for (const auto &region : pursuit) painter.draw(region.label.text);
            break;
        case Layer::Links:
            drawLinks(renderer, mapClip, path, administratorNode);
            break;
        case Layer::Nodes:
            drawNodes(renderer, backgrounds, painter, mapClip, path, administratorNode);
            break;
        case Layer::Preview:
            if (preview)
                for (const auto &region : preview->regions) painter.draw(region.text());
            break;
        case Layer::Controls:
            for (const auto &control : layout.controls) {
                if (!control.visible) continue;
                const auto &caption = control.visible->caption;
                check(SDL_SetRenderClipRect(&renderer, &caption.bounds));
                backgrounds.button(caption.bounds, buttons.state(control.button));
                painter.draw(caption);
            }
            break;
        }
    }
}

PublicServicePage::PublicServicePage(SDL_Renderer &r,const CatalogLoginData &s,ButtonManager &b,MessageBox &m,
    GameSession &game,const SessionState &snapshot,std::uint32_t now,Entry entry,std::optional<AdministrationAccess> access,
    std::optional<TopicAccess> topicAccess, const GameEntry::SelectView &select, std::string_view landingOperation,
    std::optional<ContactVisit> contact, bool lanViewAvailable)
    : _state(std::make_shared<State>(r,s,b,m,game,snapshot,now,entry,std::move(access),std::move(topicAccess),
                                    landingOperation, std::move(contact), lanViewAvailable)) {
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
bool PublicServicePage::currentConnection() const { return _state->current(); }
bool PublicServicePage::currentLan() const {
    return _state->lan && _state->current();
}
bool PublicServicePage::lanViewOpen() const {
    return _state->lan && _state->lan->open;
}
void PublicServicePage::setLanViewOpen(bool open) {
    auto &s = *_state;
    if (!s.lan || !s.live() || s.lan->open == open) return;
    if (open) s.openLanMap(*s.session.state(), [] {});
    else {
        s.lan->open = false;
        s.setLanControls();
    }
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
        s.lan->retainedPage->admission = s.displayedLanNode().kind == LanNodeKind::Authentication ?
            State::Admission::Granted : State::Admission::Open;
    }
    resumeLan();
}
void PublicServicePage::openLanView(const SessionState &snapshot, const std::function<void()> &publish) {
    _state->openLanMap(snapshot, publish);
}
std::pair<CatalogSelection, CatalogSelection> PublicServicePage::lockConfirmation(bool enable) const {
    const auto &s = *_state;
    const auto &form = *s.entries.form;
    const std::array<ScriptValue, 4> args{
        form.page, std::string("lock-confirmation"), enable, lanNodeScriptKind(s.session.currentLanNode()->kind)
    };
    const auto result = form.submit(args);
    if (!result.command || result.command->name != "confirm" || result.command->argument.empty())
        throw std::runtime_error("Expected a LAN lock confirmation");
    const auto &prefix = result.command->argument;
    return {form.content.viewText(form.target, s.shared.locale, prefix + ".title"),
            form.content.viewText(form.target, s.shared.locale, prefix + ".body")};
}
void PublicServicePage::prepareLanConnect(const LanDestination &destination, const LanArrivalPublication &apply) {
    auto &s = *_state;
    if (!s.lan || !s.live() || !s.lan->open)
        throw std::logic_error("LAN Connect requires the current map");

    const auto path = s.session.lanPath();
    if (destination.accessEpoch != s.session.remoteAccessEpoch() || destination.path.empty() ||
        destination.path.size() > path.size() ||
        !std::ranges::equal(destination.path, path.first(destination.path.size())))
        throw std::runtime_error("LAN destination is no longer staged");

    s.session.enterLanNode(destination.path,
        [&](State::Arrival arrival, const LanNode &node, const std::function<void()> &commit) {
            s.prepareArrival(arrival, node, commit, apply);
        });
}
void PublicServicePage::prepareLanReset(const std::function<void(const LanPresentation &)> &apply) {
    auto &s = *_state;
    const auto *entry = s.session.lanEntryNode();
    if (!s.lan || !s.live() || !entry || entry->id != s.lan->root)
        throw std::logic_error("LAN reset requires the current entry");

    const bool password = s.chooseArrival(*s.entries.form, *entry, true) == State::Arrival::Password;
    const auto admission = entry->passwordChallenge && State::hasPasswordStatus(entry->kind)
            ? State::Admission::Pending : State::Admission::Open;
    auto &page = s.entryStatus(s.entries, *entry, admission);
    auto status = s.restartedStatus(page);

    const std::array path{entry->id};
    auto opening = s.prepareMapOpening(path, true);
    apply({password ? entry : nullptr, false, [&] {
        s.lan->current = path.front();
        s.lan->retainedPage.reset();
        s.publishMapOpening(std::move(opening));
        s.publishLanStatus(page, std::move(status), password);
    }});
}
bool PublicServicePage::isWelcome() const { return _state->welcome; }
std::string_view PublicServicePage::routeName() const {
    if (_state->lan && _state->lan->open) return State::previewRoute;
    if (_state->showsRadioTransmitter() && !_state->lan->parked)
        return _state->lan->transmitter->panel->form.operation;
    if (!_state->view && (!_state->lan || !_state->lan->parked))
        return _state->entries.form ? std::string_view(_state->entries.form->operation) : std::string_view{};
    return _state->form ? _state->form->operation : std::string_view{};
}
TutorialRemotePage PublicServicePage::observation() const {
    return _state->form ? _state->form->observation : TutorialRemotePage::None;
}
std::string_view PublicServicePage::reloadRouteName() const {
    if (_state->lan && _state->lan->openingFailed) return State::previewRoute;
    return routeName();
}
void PublicServicePage::reload(const ContentSet &content, std::uint32_t now) {
    auto &s = *_state;
    const auto target = reloadRouteName();
    if (!s.live() || s.controls.messages().visible() || s.request || (!s.view && target.empty()))
        throw std::logic_error("Public view is unavailable");
    if (s.lan && target == State::previewRoute) return s.reloadPreview(content, now);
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
                           [&content](std::string_view) { return &content; }, s.landingOperation, s.contact,
                           s.lan.has_value());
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
bool PublicServicePage::isContact() const { return _state->contact.has_value(); }
const CompanyContacts &PublicServicePage::contactFacts() const { return _state->contact.value().facts; }
PublicServicePage::ContactVisit PublicServicePage::afterContactAdd(CompanyContactRole role) const {
    auto next = _state->contact.value();
    const auto action = State::contactRoles.at(static_cast<std::size_t>(role));
    const std::array<ScriptValue, 3> args{std::string(action), next.available[0], next.available[1]};
    next.available = _state->contactControls(args);
    return next;
}
std::shared_ptr<HighSecurityPresentation> PublicServicePage::presentation() const {return _state->source;}
void PublicServicePage::setEventTime(std::uint32_t now) noexcept { _state->now = now; }
bool PublicServicePage::simulationInput(const SDL_Event &input, std::uint32_t now) {
    if (!_state->live() || !_state->simulationPage()) return false;
    event(input, now);
    return true;
}

bool PublicServicePage::event(const SDL_Event &event,std::uint32_t now) {
    auto &s=*_state;s.now=now;
    if (s.simulationPage()) {
        for (const auto &control : s.registrations())
            s.buttons.bringToFront(control->id());
        s.controls.messages().raise();
    }
    if (s.live() && s.lan && !s.lan->parked && !s.lan->open && !s.controls.messages().visible() &&
        event.type == SDL_EVENT_KEY_DOWN && event.key.windowID == SDL_GetWindowID(SDL_GetRenderWindow(&s.renderer))) {
        const Engine::Input input{"key", SDL_GetKeyName(event.key.key)};
        try {
            if (s.showsRadioTransmitter()) return s.radioAction(input, event.key.repeat);
            if (s.entryAction(input, event.key.repeat)) return true;
        } catch (...) {
            s.error = s.showsRadioTransmitter() ? "LAN radio action failed" : "LAN entry action failed";
            return true;
        }
    }
    if (s.form && event.type == SDL_EVENT_KEY_DOWN &&
        event.key.windowID == SDL_GetWindowID(SDL_GetRenderWindow(&s.renderer)))
        return s.viewAction({"key", SDL_GetKeyName(event.key.key)}, event.key.repeat);
    return s.buttons.event(s.renderer,event);
}
void PublicServicePage::dispatchPresentationTimers(std::uint32_t now) {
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
        if (s.lan && s.lan->preview) {
            for (auto &region : s.lan->preview->regions) {
                if (!region.animating()) continue;
                region.update(s.shared, now);
                s.lan->layout.controls[region.slot].button->caption = region.text().text;
            }
        }
        if (!s.lan || !s.lan->parked) {
            for (auto &region : s.entryStatus().regions) {
                if (!region.animating()) continue;
                region.update(s.shared, now);
                s.entries.controls[region.slot].button->caption = region.text().text;
            }
        }
    } catch (...) {s.failed=true;s.error="Public service presentation failed";}
}
bool PublicServicePage::animating() const {
    const auto &s=*_state;
    if (s.view) return s.live() && s.view->animating();
    return s.live() && (
        (s.lan && s.lan->preview && s.lan->preview->animating()) ||
        ((!s.lan || !s.lan->parked) && s.entryStatus().animating()));
}
std::optional<int> PublicServicePage::presentationWakeDelay(std::uint32_t now) const {
    const auto &s = *_state;
    if (!s.live() || !s.showsRadioTransmitter() || s.lan->parked) return {};
    return s.lan->transmitter->signalDeadlines.nextWakeDelay(now);
}
bool PublicServicePage::takeRedrawRequest() {
    auto &s = *_state;
    return s.lan && s.lan->transmitter && std::exchange(s.lan->transmitter->redrawRequested, false);
}
std::optional<PublicServicePage::Request> PublicServicePage::takeRequest() {
    auto request = std::exchange(_state->request, {});
    return _state->live() ? std::move(request) : std::nullopt;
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
    const std::array<ScriptValue, 3> args{
        std::int64_t(rowCount - rows.size()),
        s.topicAccess->personalMessage.has_value(),
        access.personalMessage.has_value(),
    };
    const auto policy = s.form->content.activateView("hacker-elite:personal-mail-delivery");
    const auto destination = std::get<std::string>(policy->invoke("handle", args));
    if (destination == "keep-reader" && access.personalMessage) {
        publish();
        s.topicAccess->personalMailRows->swap(rows);
        return;
    }
    if (destination != "list")
        throw std::runtime_error("Invalid personal mail delivery destination");

    access.personalMessage.reset();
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
    if (s.error && !s.contact)
        s.controls.showError(s.shared.content->catalogs().lookup(s.shared.locale, "hacker-elite:ui.action.failed.title"),
                             s.shared.content->catalogs().lookup(s.shared.locale, "hacker-elite:ui.action.failed.body"), s.now);
    return std::exchange(s.error, {});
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
    if (s.kind == PublicServiceKind::LanRouter) {
        const auto &page = s.entryStatus();
        for (const auto &region : page.regions) s.painter.draw(region.text());
        const auto drawAction = [&](const RemoteText &caption, const std::shared_ptr<Button> &button) {
            check(SDL_SetRenderClipRect(&s.renderer, &caption.bounds));
            s.backgrounds.button(caption.bounds, s.buttons.state(button));
            s.painter.draw(caption);
        };
        if (s.showsRadioTransmitter()) {
            s.lan->transmitter->panel->view.draw();
        } else {
            for (const auto &control : page.controls)
                drawAction(control.command.caption, s.entries.controls[control.slot].button);
        }
        if (s.lan) s.drawLan();
    }
}
} // namespace HackerElite
