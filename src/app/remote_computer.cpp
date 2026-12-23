// SPDX-License-Identifier: GPL-3.0-or-later
#include "app/remote_computer.h"
#include "app/view_list.h"
#include "content/view_action.h"
#include "game/security_system_text.h"
#include <map>
#include <type_traits>
#include "game/access_codes.h"
#include <algorithm>
#include <ctime>
#include <utility>

namespace HackerElite {
namespace {
constexpr std::string_view prefix = "hacker-elite:remote.internal.";
constexpr std::string_view testPrefix = "hacker-elite:remote.test.";
constexpr std::string_view socialPrefix = "hacker-elite:remote.social-security.";
constexpr std::string_view academicPrefix = "hacker-elite:remote.academic.";
constexpr std::string_view companyPrefix = "hacker-elite:remote.company.";
constexpr std::string_view criminalPrefix = "hacker-elite:remote.criminal.";
constexpr std::string_view mainframePrefix = "hacker-elite:remote.mainframe.";
constexpr std::array fields{"useridscreen_name", "useridscreen_code"};
constexpr std::array menuKeys{"news", "missions", "software", "hardware", "gateway", "rankings", "help", "admin", "versions"};
constexpr std::size_t versionMenuPosition = 5;
constexpr int menuFirstRow = 115, menuRowStep = 30;
constexpr std::size_t maxVisibleMenuRows = 1 + (767 - menuFirstRow) / menuRowStep;
constexpr SDL_Rect versionReportBody{80, 251, 340, 95};
constexpr std::array internalOperations{RemoteOperation::ReadNews,         RemoteOperation::ListMissions,
                                        RemoteOperation::PurchaseSoftware, RemoteOperation::PurchaseHardware,
                                        RemoteOperation::ExchangeGateway,  RemoteOperation::ReadRankings,
                                        RemoteOperation::ReadHelp,         RemoteOperation::AdministerHost,
                                        RemoteOperation::ReadCampaignVersions};
constexpr std::array testOperations{RemoteOperation::ListFiles, RemoteOperation::ReadLogs,
                                    RemoteOperation::OpenConsole};
constexpr std::array recordOperations{RemoteOperation::ReadRecords, RemoteOperation::ReadLogs};
constexpr std::array criminalOperations{RemoteOperation::ReadRecords,RemoteOperation::ReadLogs,RemoteOperation::AdministerHost};
constexpr std::array companyOperations{RemoteOperation::ListFiles, RemoteOperation::ReadRecords,
                                       RemoteOperation::ListLinks, RemoteOperation::AdministerHost};
constexpr std::array companyAdminOperations{RemoteOperation::ReadLogs, RemoteOperation::AdministerHost,
                                           RemoteOperation::OpenConsole};
constexpr std::array uplinkAdminOperations{RemoteOperation::ListFiles, RemoteOperation::AdministerHost,
                                          RemoteOperation::ReadLogs};
void check(bool ok) {
    if (!ok) throw std::runtime_error(SDL_GetError());
}
RemoteText positioned(RemoteText text, SDL_Rect bounds) {
    const int dx = bounds.x - text.bounds.x, dy = bounds.y - text.bounds.y;
    text.bounds = bounds;
    if (text.shaped) {
        text.shaped->bounds.x += dx;
        text.shaped->bounds.y += dy;
        if (text.shaped->baseline) *text.shaped->baseline += dy;
    }
    return text;
}
} // namespace
std::optional<RemoteComputerKind> remoteComputerKind(const SessionState &state, std::string_view address) {
    if (!state.findHost(address)) return {};
    if (const auto *computer = state.findComputer(address)) {
        if (computer->layout == ComputerLayout::FileServer) return RemoteComputerKind::FileServer;
        if (computer->layout == ComputerLayout::PlotPersonal) return RemoteComputerKind::PlotPersonal;
    }
    if (state.findFinancialBank(address))
        return RemoteComputerKind::Bank;
    if (state.initializedWorld) if (const auto role = state.initializedWorld->role(address)) {
        if (*role == InitializedComputerRole::UplinkInternal) return RemoteComputerKind::Uplink;
        if (*role == InitializedComputerRole::UplinkTest) return RemoteComputerKind::TestMachine;
        if (*role == InitializedComputerRole::StockMarket) return RemoteComputerKind::StockMarket;
        return {};
    }
    if (const auto *computer = state.findComputer(address)) {
        if (state.criminal && state.criminal->host == address) return RemoteComputerKind::Criminal;
        if (state.population && state.population->academicHost == address) return RemoteComputerKind::Academic;
        if (state.socialSecurity && state.socialSecurity->host == address) return RemoteComputerKind::SocialSecurity;
        if (computer->security.type == 4 && computer->highSecurity) return RemoteComputerKind::Mainframe;
        return computer->security.type == 2 ? std::optional(RemoteComputerKind::CompanyInternal) : std::nullopt;
    }
    if (!state.initializedWorld) {
        if (state.isInternalServices(address)) return RemoteComputerKind::Uplink;
        if (address == "128.185.0.4") return RemoteComputerKind::TestMachine;
    }
    return {};
}
std::optional<RemoteComputerKind> connectedRemoteComputerKind(const GameSession &session, const SessionState &state) {
    if (state.connected && session.lanMainServerPage() && state.route == session.state()->route)
        return RemoteComputerKind::LanMainServer;
    return remoteComputerKind(state, state.route.empty() ? "" : state.route.back());
}
std::span<const RemoteOperation> remoteComputerOperations(RemoteComputerKind kind, bool versionReportAvailable) {
    static constexpr std::array fileOperations{RemoteOperation::ListFiles};
    static constexpr std::array stockOperations{RemoteOperation::BrowseStocks, RemoteOperation::AdministerHost};
    if (kind == RemoteComputerKind::FileServer) return fileOperations;
    if (kind == RemoteComputerKind::StockMarket) return stockOperations;
    if (kind == RemoteComputerKind::Uplink) {
        const std::span<const RemoteOperation> operations{internalOperations};
        return versionReportAvailable ? operations : operations.first(operations.size() - 1);
    }
    if (kind == RemoteComputerKind::TestMachine) return testOperations;
    if (kind == RemoteComputerKind::Mainframe || kind == RemoteComputerKind::LanMainServer) return testOperations;
    if (kind == RemoteComputerKind::CompanyInternal) return companyOperations;
    if (kind == RemoteComputerKind::Criminal) return criminalOperations;
    if (kind == RemoteComputerKind::Academic || kind == RemoteComputerKind::SocialSecurity) return recordOperations;
    throw std::invalid_argument("Unsupported remote computer");
}
std::span<const RemoteOperation> remoteAdministrationOperations(RemoteComputerKind kind) {
    static constexpr std::array stockAdminOperations{RemoteOperation::ReadLogs};
    if (kind == RemoteComputerKind::StockMarket) return stockAdminOperations;
    if (kind == RemoteComputerKind::Uplink) return uplinkAdminOperations;
    if (kind == RemoteComputerKind::CompanyInternal) return companyAdminOperations;
    throw std::logic_error("Computer has no administration menu");
}
struct RemoteComputerPage::State : PasswordTargetPresentation {
    struct Source final : HighSecurityPresentation {
        std::weak_ptr<State> owner;
        std::uint64_t epoch = 0;
        explicit Source(std::weak_ptr<State> value):owner(std::move(value)) {
            if (const auto s = owner.lock()) epoch = s->session->remoteAccessEpoch();
        }
        bool active() const noexcept override { const auto s=owner.lock();return s && s->live(); }
        bool belongsTo(const GameSession &game) const noexcept override {
            const auto s = owner.lock();
            return s && s->session == &game && epoch == game.remoteAccessEpoch();
        }
        std::optional<SecurityChallengeKind> challenge() const noexcept override {
            const auto s = owner.lock();
            if (s && (s->kind == RemoteComputerKind::Criminal || s->kind == RemoteComputerKind::Mainframe) && s->input && !s->access && !s->welcome)
                return SecurityChallengeKind::Password;
            return {};
        }
    };
    const CatalogLoginData *shared;
    GameSession *session;
    SDL_Renderer *renderer;
    ButtonManager *buttons;
    PublicServerControls controls;
    RemoteTextPainter painter;
    ButtonBackgrounds backgrounds;
    std::weak_ptr<State> self;
    std::shared_ptr<HighSecurityPresentation> source;
    std::vector<std::string> route;
    std::uint64_t revision;
    std::uint32_t now, startedAt;
    bool started = false, failed = false, reference;
    RemoteComputerKind kind;
    bool welcome, administration, campaignVersions, security;
    std::optional<RankingReport> rankings;
    std::unique_ptr<ViewList> report;
    std::string page;
    std::size_t versionReportEntries;
    std::optional<std::uint64_t> accessEpoch, lanConnection;
    std::optional<std::uint32_t> lanOwner;
    std::string company;
    std::optional<RemoteMenuAccess> access;
    std::vector<RemoteText> text;
    std::map<std::size_t, std::shared_ptr<Button>> securityButtons;
    std::vector<SecuritySystemState> securitySlots;
    std::vector<std::shared_ptr<Button>> rows, icons;
    std::array<std::unique_ptr<ImageTexture>, 4> textures;
    std::unique_ptr<LoginInput> input;
    std::unique_ptr<FieldCaptions> prefill;
    std::unique_ptr<CaptionReveal> caption;
    CatalogSelection invalid;
    std::optional<AgentRegistration> credentials;
    std::optional<RemoteOperation> request;
    std::optional<std::string> error;
    bool userIdRequest = false, mainMenuRequest = false;
    std::optional<PasswordTarget> passwordTarget;
    CatalogSelection revealedBody;
    State(SDL_Renderer &r, const CatalogLoginData &s, ButtonManager &b, MessageBox &m, GameSession &game,
          const SessionState &snapshot, std::uint32_t time, std::optional<RemoteMenuAccess> menu, Entry entry,
          std::optional<RankingReport> data)
        : shared(&s), session(&game), renderer(&r), buttons(&b),
          controls(s.data, s.content->catalogs(), s.assets->fonts, s.locale, s.localized, {&b, &m}),
          painter(r, s.assets->fonts, s.assets->theme), backgrounds(r, s.assets->theme), route(snapshot.route),
          revision(game.revision()), now(time), startedAt(time), reference(!s.localized && s.locale == "en"),
          kind(connectedRemoteComputerKind(game, snapshot).value_or(RemoteComputerKind::Uplink)),
          welcome(entry == Entry::Welcome),
          administration(entry == Entry::Administration),
          campaignVersions(entry == Entry::CampaignVersions),
          security(entry == Entry::Security),
          rankings(std::move(data)),
          versionReportEntries(kind == RemoteComputerKind::Uplink && !administration ? snapshot.campaignVersionReportEntries() : 0),
          accessEpoch(administration || security || rankings ? std::optional(menu && menu->grantEpoch ? *menu->grantEpoch : game.remoteAccessEpoch()) : std::nullopt),
          access(std::move(menu)) {
        if (!snapshot.connected || route.size() < 2 || !connectedRemoteComputerKind(game, snapshot) ||
            (kind == RemoteComputerKind::LanMainServer && !access) ||
            (welcome && ((kind != RemoteComputerKind::TestMachine && kind != RemoteComputerKind::Academic && kind != RemoteComputerKind::SocialSecurity && kind != RemoteComputerKind::Criminal) || access)))
            throw std::logic_error("Remote page requires its prepared connection and screen");
        if ((entry == Entry::Rankings) != rankings.has_value() ||
            (rankings && (!access || kind != RemoteComputerKind::Uplink || !game.usesGameplay(rankings->content) ||
                          !game.permitsRemote(RemoteOperation::ReadRankings))))
            throw std::logic_error("Rankings require the current Internal Services grant");
        if (administration && !access)
            throw std::logic_error("Administration requires its authenticated computer");
        if (security && (!access || (kind != RemoteComputerKind::CompanyInternal &&
                                     kind != RemoteComputerKind::Criminal && kind != RemoteComputerKind::Uplink) ||
                         !game.permitsRemote(RemoteOperation::AdministerHost)))
            throw std::logic_error("Security settings require current administrator access");
        if (access && access->permitted.size() != operations().size())
            throw std::logic_error("Remote menu permissions do not match its operations");
        if (access && !access->principal && (kind != RemoteComputerKind::LanMainServer ||
            std::ranges::any_of(access->permitted, [](bool permitted) { return permitted; })))
            throw std::logic_error("An unauthenticated LAN menu cannot enable services");
        if (const auto *owner = game.lanMainServerPage(); owner && kind == RemoteComputerKind::LanMainServer &&
            access && access->principal) {
            lanOwner = owner->id;
            lanConnection = game.lanConnectionEpoch();
        }
        if (campaignVersions && (!versionReportEntries || !access || !access->permitted.back()))
            throw std::logic_error("Version report requires its unlocked authenticated service");
        if (kind == RemoteComputerKind::FileServer && access)
            throw std::logic_error("Dedicated file servers have no intermediate menu");
        if (kind == RemoteComputerKind::CompanyInternal || kind == RemoteComputerKind::Mainframe || kind == RemoteComputerKind::Bank || kind == RemoteComputerKind::FileServer)
            company = snapshot.findComputer(route.back())->company;
        if (kind == RemoteComputerKind::Academic || kind == RemoteComputerKind::Criminal) company = snapshot.findComputer(route.back())->name;
    }
    const auto &registrations() const {
        return report ? report->registrations() : controls.registrations();
    }
    bool registered() const {
        return std::ranges::all_of(registrations(), [&](const auto &b) { return buttons->contains(b); });
    }
    std::span<const RemoteOperation> operations() const {
        return administration ? remoteAdministrationOperations(kind) : remoteComputerOperations(kind, versionReportEntries != 0);
    }
    std::size_t menuOperationIndex(std::size_t row) const {
        if (!versionReportEntries || row < versionMenuPosition) return row;
        if (row - versionMenuPosition < versionReportEntries) return internalOperations.size() - 1;
        return row - versionReportEntries;
    }
    bool menuPermitted(std::size_t row) const {
        const auto index = menuOperationIndex(row);
        return (administration && index == operations().size()) || access->permitted.at(index);
    }
    bool current() const {
        const auto *state = session->state();
        return state && state->bootComplete && revision == session->revision() && state->connected &&
               state->route == route && (!accessEpoch || session->remoteAccessEpoch() == *accessEpoch) &&
               (kind != RemoteComputerKind::LanMainServer || session->lanMainServerPage());
    }
    bool presenting() const {
        return started && !failed && registered() && current();
    }
    bool live() const {
        if (!presenting()) return false;
        if (!access) return true;
        const auto *principal = session->remotePrincipal();
        return access->principal ? principal && *principal == *access->principal : !principal;
    }
    bool retainedLanMenu() const {
        return lanOwner && lanConnection && session->lanConnectionEpoch() == lanConnection &&
            session->retainsLanPage(*lanOwner) && !session->remoteIdentity() && presenting();
    }
    bool canSelectMenu() const { return live() || retainedLanMenu(); }
    bool canUpdatePresentation() const {
        return kind == RemoteComputerKind::LanMainServer ? presenting() : live();
    }
    bool active() const noexcept override { return input && !access && !welcome && live(); }
    std::unique_ptr<PasswordPresentationCommit> prepare(std::optional<std::string_view> name,
                                                        std::optional<std::string_view> code) override {
        if (!active()) throw std::runtime_error("Password target form is no longer current");
        std::vector<InputFieldReplacement> values;
        if (name) values.push_back({fields[0], std::string(*name)});
        std::optional<InputFieldReveal> reveal;
        if (code)
            reveal =
                InputFieldReveal{fields[1], std::string(*code), static_cast<std::uint32_t>(code->size() * 50), now};
        struct Commit final : PasswordPresentationCommit {
            std::unique_ptr<InputFieldPublication> fields;
            explicit Commit(std::unique_ptr<InputFieldPublication> value) : fields(std::move(value)) {}
            void publish() noexcept override { fields->publish(); }
        };
        return std::make_unique<Commit>(input->prepareReplacements(values, std::move(reveal)));
    }
    void targetSelected() {
        if (!active() || controls.messages().visible() || credentials || !session->tasks()) return;
        const auto task = session->tasks()->selected();
        if (!session->passwordBreaker(task)) return;
        try {
            if (!passwordTarget) passwordTarget.emplace(session->openUserIdPasswordTarget(self.lock()));
            session->targetPasswordBreaker(task, *passwordTarget, buttons->get(fields[0])->caption);
        } catch (...) {
            error = "Password targeting failed";
        }
    }
    CatalogSelection lookup(std::string_view key) const {
        return shared->content->catalogs().lookup(shared->locale, std::string(prefix) + std::string(key));
    }
    CatalogSelection siteLookup(std::string_view key) const {
        if (kind == RemoteComputerKind::StockMarket)
            return shared->content->catalogs().lookup(shared->locale, "hacker-elite:remote.stock-market." + std::string(key));
        if (kind == RemoteComputerKind::LanMainServer) {
            const auto &catalogs = shared->content->catalogs();
            if (key == "title" || key == "menu.subtitle" || key == "menu.files.label" ||
                key == "menu.logs.label" || key == "menu.logs.tooltip")
                return catalogs.lookup(shared->locale, "hacker-elite:remote.lan-main-server." + std::string(key));
            return catalogs.lookup(shared->locale, std::string(mainframePrefix) + std::string(key));
        }
        if (kind == RemoteComputerKind::Mainframe) {
            if (key == "title") return shared->content->catalogs().format(shared->locale,
                "hacker-elite:remote.company.title", {{"company", company}});
            return shared->content->catalogs().lookup(shared->locale, std::string(mainframePrefix) + std::string(key));
        }
        if (kind == RemoteComputerKind::FileServer) {
            if (key == "title") return shared->content->catalogs().format(shared->locale,
                "hacker-elite:remote.company.title", {{"company", company}});
            if (key == "userid.subtitle") return shared->content->catalogs().lookup(shared->locale,
                "hacker-elite:remote.files.subtitle");
            throw std::logic_error("Dedicated file servers have only their UserID entry");
        }
        if (kind == RemoteComputerKind::Bank) {
            if (key == "title")
                return shared->content->catalogs().format(
                    shared->locale, "hacker-elite:public-service.bank.title", {{"company", company}});
            if (key == "userid.subtitle")
                return shared->content->catalogs().lookup(
                    shared->locale, "hacker-elite:public-service.bank.userid.subtitle");
            throw std::logic_error("Customer bank uses a separate management menu");
        }
        if (kind==RemoteComputerKind::Criminal) {
            if (key=="title") return shared->content->catalogs().format(shared->locale,std::string(criminalPrefix)+"title",{{"computer",company}});
            return shared->content->catalogs().lookup(shared->locale,std::string(criminalPrefix)+std::string(key));
        }
        if (kind==RemoteComputerKind::SocialSecurity) return shared->content->catalogs().lookup(shared->locale,std::string(socialPrefix)+std::string(key));
        if (kind == RemoteComputerKind::Academic && key == "title")
            return shared->content->catalogs().format(shared->locale, std::string(academicPrefix) + "title", {{"computer",company}});
        if (key == "title") {
            if (kind == RemoteComputerKind::CompanyInternal)
                return shared->content->catalogs().format(shared->locale, std::string(companyPrefix) + "title",
                                                         {{"company", company}});
            return lookup(key);
        }
        return shared->content->catalogs().lookup(shared->locale,
            std::string(kind == RemoteComputerKind::Academic ? academicPrefix :
                        kind == RemoteComputerKind::CompanyInternal ? companyPrefix :
                        kind == RemoteComputerKind::TestMachine ? testPrefix : prefix) + std::string(key));
    }
    RemoteText siteText(std::string_view key, RemoteTextStyle style, SDL_Rect bounds) const {
        return prepareRemoteText(shared->data, shared->assets->fonts, siteLookup(key), style, bounds, reference);
    }
    RemoteText prepare(std::string_view key, RemoteTextStyle style, SDL_Rect bounds) const {
        return prepareRemoteText(shared->data, shared->assets->fonts, lookup(key), style, bounds, reference);
    }
    std::shared_ptr<Button> label(std::string id, RemoteText value) {
        auto button = controls.add(std::move(id), value.bounds);
        button->caption = value.text;
        for (auto action : {PointerAction::Up, PointerAction::Down, PointerAction::Move})
            button->on(action, {});
        text.push_back(std::move(value));
        return button;
    }
    void tip(const std::shared_ptr<Button> &button, std::string_view key) {
        auto value = lookup(key).message.text;
        buttons->validateTooltip(value);
        button->tooltip = std::move(value);
    }
    void action(const std::shared_ptr<Button> &button, Button::Callback callback) {
        button->on(PointerAction::Up, std::move(callback));
        button->on(PointerAction::Down, [weak = self](Button &b) {
            if (const auto s = weak.lock(); s && s->canSelectMenu()) s->buttons->press(s->buttons->get(b.id()));
        });
        button->on(PointerAction::Move, [weak = self](Button &b) {
            if (const auto s = weak.lock(); s && s->canSelectMenu()) s->buttons->hover(s->buttons->get(b.id()), s->now);
        });
    }
    void texture(unsigned index, const char *path, float alpha = 1.f) {
        auto image = decodeTiff(shared->resources->read(std::string("graphics/") + path), path);
        image.setAlpha(alpha);
        textures[index] = std::make_unique<ImageTexture>(*renderer, image);
    }
    void opening() {
        label("messagescreen_maintitle", siteText("title", RemoteTextStyle::Title, {80, 60, 350, 25}));
        label("messagescreen_subtitle", siteText("welcome.subtitle", RemoteTextStyle::Subtitle, {80, 80, 350, 20}));
        revealedBody = siteLookup("welcome.body");
        // Validate the full caption before starting its two-second reveal.
        (void)prepareRemoteText(shared->data, shared->assets->fonts, revealedBody, RemoteTextStyle::Body,
                                {50, 120, 400, 245}, reference);
        auto empty = revealedBody;
        empty.message.text.clear();
        label("messagescreen_message", prepareRemoteText(shared->data, shared->assets->fonts, empty,
                                                         RemoteTextStyle::Body, {50, 120, 400, 245}, reference));
        caption = std::make_unique<CaptionReveal>(shared->data);
        caption->start(revealedBody.message.text, now, 2000);
        auto start = label("messagescreen_click 1 " + route.back(),
                           siteText("welcome.start", RemoteTextStyle::Button, kind==RemoteComputerKind::TestMachine?SDL_Rect{240,370,160,20}:SDL_Rect{280,370,80,20}));
        start->tooltip = siteLookup("welcome.start").message.text;
        buttons->validateTooltip(start->tooltip);
        action(start, [weak = self](Button &) {
            if (const auto s = weak.lock(); s && s->live() && !s->controls.messages().visible())
                s->userIdRequest = true;
        });
    }
    void versions(const SessionState &snapshot) {
        reference = false;
        label("campaign-versions-title", siteText("title", RemoteTextStyle::Title, {80, 60, 350, 25}));
        label("campaign-versions-subtitle", prepare("versions.subtitle", RemoteTextStyle::Subtitle, {80, 93, 350, 20}));
        const int rowSpacing = snapshot.campaignVersionReport.size() > 2 ? 26 : 56;
        for (std::size_t index = 0; index < snapshot.campaignVersionReport.size(); ++index) {
            const auto &row = snapshot.campaignVersionReport[index];
            const auto button = "campaign-versions-row-" + std::to_string(index);
            const auto y = 145 + rowSpacing * static_cast<int>(index);
            label(button + "-label", prepareRemoteText(shared->data, shared->assets->fonts,
                formatSessionTextSelection(*shared->content, shared->locale, row.label),
                RemoteTextStyle::Subtitle, {90, y, 155, 25}, reference));
            const auto value = snapshot.campaignProgramVersion(row.program);
            const auto formatted = value ? shared->content->catalogs().format(shared->locale,
                std::string(prefix) + "versions.value", {{"version", double(*value)}}) : lookup("versions.unknown");
            label(button, prepareRemoteText(shared->data, shared->assets->fonts,
                formatted, RemoteTextStyle::Subtitle, {260, y, 175, 25}, reference));
        }
        revealedBody = lookup("versions.body");
        (void)prepareRemoteText(shared->data, shared->assets->fonts, revealedBody, RemoteTextStyle::Body, versionReportBody, reference);
        auto empty = revealedBody;
        empty.message.text.clear();
        label("campaign-versions-message", prepareRemoteText(shared->data, shared->assets->fonts, empty,
            RemoteTextStyle::Body, versionReportBody, reference));
        caption = std::make_unique<CaptionReveal>(shared->data);
        caption->start(revealedBody.message.text, now, 2000);
        auto close = label("campaign-versions-close", prepare("versions.close", RemoteTextStyle::Button, {352, 374, 80, 20}));
        action(close, [weak = self](Button &) {
            if (const auto s = weak.lock(); s && s->live() && !s->controls.messages().visible())
                s->mainMenuRequest = true;
        });
    }
    bool reportAction(const std::string &action) {
        if (!live() || controls.messages().visible() || mainMenuRequest) return false;
        try {
            const std::array<ScriptValue, 3> args{page, action, session->state()->speed > 0};
            auto [next, command] = handleView(rankings->content, rankingsTarget, args);
            if (!command && next.empty()) return false;
            if (!command || command->name != "close" || !command->argument.empty())
                throw std::runtime_error("Invalid Rankings action");
            mainMenuRequest = true;
        } catch (const std::exception &failure) {
            error = failure.what();
        }
        return true;
    }
    void showRankings() {
        const auto &content = rankings->content;
        page = content.invokeView(rankingsTarget, "open", {}, {});
        if (page.empty() || page.size() > 256) throw std::runtime_error("Invalid Rankings view state");
        report = std::make_unique<ViewList>(*renderer, ViewSource(*shared, content), *buttons, controls.messages(),
            std::string(rankingsTarget), [weak = self](const std::string &action, int) {
                if (const auto s = weak.lock()) s->reportAction(action);
            }, [weak = self](Button &button) {
                if (const auto s = weak.lock(); s && s->live() && !s->controls.messages().visible())
                    s->buttons->hover(s->buttons->get(button.id()), s->now);
            });
        const auto &standings = rankings->standings;
        const auto row = [&](int i) -> const AgentRankingRow & {
            return i ? standings.leaders.at(i - 1) : standings.outsidePlayer.value();
        };
        ViewList::Model model{
            int(standings.leaders.size()), standings.outsidePlayer.has_value(), false,
            [&](int i) { return row(i).player; },
            [&](int i, std::string_view field) -> std::optional<CatalogSelection> {
                if (field != "handle") throw std::runtime_error("Unknown Rankings text field");
                return CatalogSelection{{row(i).handle, "en", false}, {}, {}};
            },
            [&](int i, std::string_view field) {
                if (field == "rank") return row(i).rank;
                if (field == "status") return row(i).status.value_or(-1);
                throw std::runtime_error("Unknown Rankings number field");
            }};
        model.layout = ViewList::Layout::Form;
        report->compose(page, route.back(), model, now);
    }
    void userId() {
        for (const auto key : {"userid.panel.heading", "userid.name.label", "userid.code.label", "userid.proceed"}) {
            const auto selected = lookup(key);
            reference = reference && selected.provider == "hacker-elite" && selected.message.locale == "en";
        }
        label("useridscreen_maintitle", siteText("title", RemoteTextStyle::Title, {130, 90, 320, 25}));
        label("useridscreen_subtitle", siteText("userid.subtitle", RemoteTextStyle::Subtitle, {130, 110, 320, 20}));
        auto image = controls.add("useridscreen_image", {168, 155, 220, 120});
        action(image, [weak = self](Button &) {
            if (const auto s = weak.lock()) s->targetSelected();
        });
        if (reference) {
            texture(0, "userid.tif");
            texture(1, "proceed.tif");
            texture(2, "proceed_h.tif");
            texture(3, "proceed_c.tif");
        } else {
            label("useridscreen_panel_heading",
                  prepare("userid.panel.heading", RemoteTextStyle::Subtitle, {140, 165, 320, 25}));
            label("useridscreen_name_label",
                  prepare("userid.name.label", RemoteTextStyle::LocalText, {130, 210, 90, 15}));
            label("useridscreen_code_label",
                  prepare("userid.code.label", RemoteTextStyle::LocalText, {130, 236, 90, 15}));
        }
        for (unsigned i = 0; i < fields.size(); ++i) {
            auto field = controls.add(fields[i], {227, i ? 236 : 210, 148, 15});
            tip(field, i ? "userid.code.tooltip" : "userid.name.tooltip");
            buttons->makeEditable(fields[i]);
            action(field, [weak = self](Button &) {
                if (const auto s = weak.lock()) s->targetSelected();
            });
        }
        invalid = lookup("userid.invalid");
        auto empty = invalid;
        empty.message.text.clear();
        label("useridscreen_message", prepareRemoteText(shared->data, shared->assets->fonts, empty,
                                                        RemoteTextStyle::ClippedText, {168, 280, 120, 15}, reference));
        caption = std::make_unique<CaptionReveal>(shared->data);
        // Validate the full failure caption before accepting a connection.
        (void)prepareRemoteText(shared->data, shared->assets->fonts, invalid, RemoteTextStyle::ClippedText,
                                {168, 280, 120, 15}, reference);
        auto proceed =
            label("useridscreen_proceed", prepare("userid.proceed", RemoteTextStyle::Button, {308, 280, 80, 15}));
        tip(proceed, "userid.proceed.tooltip");
        action(proceed, [weak = self](Button &) {
            if (auto s = weak.lock(); s && s->live() && !s->controls.messages().visible() && !s->credentials) {
                const auto bounded = [&](const char *id, std::size_t limit) {
                    const auto &value = s->buttons->get(id)->caption;
                    const TextBuffer text(s->shared->data, value);
                    const auto end = std::upper_bound(text.byteOffsets().begin(), text.byteOffsets().end(), limit);
                    return value.substr(0, *std::prev(end));
                };
                AgentRegistration value{bounded(fields[0], 127), bounded(fields[1], 63)};
                if (s->input->replace(fields[0], value.name) && s->input->replace(fields[1], value.password))
                    s->credentials = std::move(value);
            }
        });
        input = std::make_unique<LoginInput>(
            *SDL_GetRenderWindow(renderer), *renderer, shared->data, shared->assets->fonts, *buttons,
            controls.messages(), shared->content->catalogs(), shared->assets->theme, shared->locale, reference,
            InputConfiguration{{{fields[0], InputFieldStyle::LoginName}, {fields[1], InputFieldStyle::LoginCode}},
                               "useridscreen_proceed"});
        unsigned index = 0;
        for (const auto &code : session->state()->codes)
            if (!code.lanNode && code.address == route.back()) {
                if (!index)
                    label("useridscreen_codestitle",
                          prepare("userid.known-codes", RemoteTextStyle::ClippedText, {200, 310, 250, 15}));
                if (330 + static_cast<int>(index) * 15 + 15 > 768)
                    throw std::runtime_error("Known access codes exceed the viewport");
                const auto selected = shared->content->catalogs().format(
                    shared->locale, std::string(prefix) + "userid.known-code", {{"code", code.value}});
                auto row =
                    label("useridscreen_code " + std::to_string(index),
                          prepareRemoteText(shared->data, shared->assets->fonts, selected, RemoteTextStyle::ClippedText,
                                            {200, 330 + static_cast<int>(index) * 15, 250, 15}, reference));
                tip(row, "userid.known-code.tooltip");
                action(row, [weak = self, value = code.value](Button &) {
                    const auto s = weak.lock();
                    if (!s || !s->live() || s->controls.messages().visible()) return;
                    try {
                        const auto parsed = parseAccessCode(value);
                        if (!parsed) return;
                        auto name = parsed->hasName ? std::string(parsed->key) : std::string("admin");
                        s->prefill = s->input->animateFields(std::move(name), std::string(parsed->code), 50, s->now);
                    } catch (...) {
                        s->failed = true;
                        s->error = "Remote credential prefill failed";
                    }
                });
                ++index;
            }
    }
    CatalogSelection securityText(std::string_view key) const {
        return shared->content->catalogs().lookup(shared->locale, "hacker-elite:remote.security." + std::string(key));
    }
    CatalogSelection deviceStatus(const SecuritySystemState &system) const {
        return securityText(system.bypassed ? "bypassed" : system.enabled ? "enabled" : "disabled");
    }
    void toggleDevice(std::size_t slot, std::size_t textIndex, Button &button) {
        if (!live() || !session->state()->speed || controls.messages().visible())
            return;
        try {
            auto &expected = securitySlots.at(slot);
            auto change = session->prepareSystemToggle(slot, expected);
            if (!change) {
                controls.showError(securityText("toggle.title"), securityText("toggle.denied"), now);
                return;
            }
            auto value = expected;
            value.enabled = !value.enabled;
            auto prepared = prepareRemoteText(shared->data, shared->assets->fonts, deviceStatus(value),
                                               RemoteTextStyle::Button, button.bounds, reference);
            auto caption = prepared.text;
            if (!live()) throw std::logic_error("Security page retired before device publication");
            session->commitSecurity(*change);
            static_assert(std::is_nothrow_swappable_v<RemoteText>);
            std::swap(text[textIndex], prepared);
            button.caption.swap(caption);
            expected = value;
        } catch (const std::exception &why) {
            error = why.what();
        }
    }
    void securitySettings() {
        constexpr std::string_view securityPrefix = "hacker-elite:remote.security.";
        const auto &catalogs = shared->content->catalogs();
        const auto read = [&](std::string_view key) {
            return catalogs.lookup(shared->locale, std::string(securityPrefix) + std::string(key));
        };
        const auto show = [&](std::string id, const CatalogSelection &value, SDL_Rect bounds,
                              RemoteTextStyle style = RemoteTextStyle::ClippedText) {
            return label(std::move(id), prepareRemoteText(shared->data, shared->assets->fonts,
                value, style, bounds, reference));
        };
        const auto *computer = session->securityComputer();
        if (!computer)
            throw std::logic_error("Current remote computer has no security description");
        label("securityscreen_maintitle", siteText("title", RemoteTextStyle::Title, {80, 60, 400, 25}));
        show("securityscreen_subtitle", read("subtitle"), {80, 80, 400, 20}, RemoteTextStyle::Subtitle);
        if (computer->systems.empty())
            show("securityscreen_none", read("none"), {80, 125, 400, 20});
        constexpr int rowsPerColumn = 22;
        constexpr int firstY = 124;
        constexpr int rowHeight = 25;
        securitySlots = computer->systems;
        const int count = static_cast<int>(securitySlots.size());
        const bool compact = count > rowsPerColumn;
        const int nameWidth = compact ? 80 : 144;
        const int levelWidth = compact ? 61 : 90;
        const int statusWidth = compact ? 66 : 110;
        for (int i = 0; i < count; ++i) {
            const auto &system = computer->systems[static_cast<std::size_t>(i)];
            const auto row = " " + std::to_string(i);
            const int x = 80 + i / rowsPerColumn * 210;
            const int y = firstY + i % rowsPerColumn * rowHeight;
            show("securityscreen_systemtitle" + row,
                 catalogs.lookup(shared->locale, securitySystemNameId(system.type)), {x, y, nameWidth, rowHeight});
            show("securityscreen_systemlevel" + row, catalogs.format(shared->locale,
                 std::string(securityPrefix) + "level", {{"level", std::int64_t(system.level)}}),
                 {x + nameWidth, y, levelWidth, rowHeight});
            const auto textIndex = text.size();
            const bool supported = shared->content->providers().contains("hacker-elite:security.device-toggle");
            auto status = show("securityscreen_systemstatus" + row, deviceStatus(system),
                               {x + nameWidth + levelWidth, y, statusWidth, rowHeight},
                               supported ? RemoteTextStyle::Button : RemoteTextStyle::ClippedText);
            if (supported) {
                status->tooltip = securityText("toggle.tooltip").message.text;
                buttons->validateTooltip(status->tooltip);
                securityButtons.emplace(textIndex, status);
                action(status, [weak = self, slot = static_cast<std::size_t>(i), textIndex](Button &button) {
                    if (const auto s = weak.lock()) s->toggleDevice(slot, textIndex, button);
                });
            }
        }
        const int closeY = std::max(259, firstY + std::min(count, rowsPerColumn) * rowHeight + 12);
        auto close = show("securityscreen_close", read("close"), {330, closeY, 112, 20}, RemoteTextStyle::Button);
        action(close, [weak = self](Button &) {
            if (const auto s = weak.lock(); s && s->live() && !s->controls.messages().visible())
                s->mainMenuRequest = true;
        });
    }
    void menu() {
        label("menuscreen_maintitle", siteText("title", RemoteTextStyle::Title, {80, 60, 350, 25}));
        label("menuscreen_subtitle", siteText(administration ? "admin.subtitle" : "menu.subtitle", RemoteTextStyle::Subtitle, {80, 80, 350, 20}));
        texture(0, "menuscreenoption.tif", .85f);
        texture(1, "menuscreenoption_h.tif", .85f);
        texture(2, "menuscreenoption_c.tif", .85f);
        texture(3, "menuscreenoption.tif", .5f);
        const auto requests = operations();
        const auto extraRows = versionReportEntries ? std::min(versionReportEntries - 1, maxVisibleMenuRows) : 0;
        const auto count = std::min(requests.size() + extraRows + (administration ? 1 : 0), maxVisibleMenuRows);
        const bool stockMarket = kind == RemoteComputerKind::StockMarket;
        for (unsigned visible = 0; visible < count; ++visible) {
            const auto i = menuOperationIndex(visible);
            const bool exit = administration && i == requests.size();
            const bool permitted = menuPermitted(visible);
            const auto page = stockMarket ? (administration ? std::array{10, 5}[i] : std::array{7, 8}[i]) :
                              administration ? (kind == RemoteComputerKind::Uplink ? std::array{14,9,10,1}[i] : std::array{3,5,8,1}[i]) :
                              (kind == RemoteComputerKind::Mainframe || kind == RemoteComputerKind::LanMainServer) ? std::array{4,5,6}[i] :
                              kind==RemoteComputerKind::Criminal ? std::array{7,6,9}[i] :
                              (kind == RemoteComputerKind::Academic || kind == RemoteComputerKind::SocialSecurity) ? std::array{5,4}[i] :
                              kind == RemoteComputerKind::CompanyInternal ? std::array{2, 4, 6, 7}[i] :
                              kind == RemoteComputerKind::TestMachine ? std::array{4, 3, 5}[i] :
                              std::array{11, 4, 6, 7, 8, 12, 20, 13, 3}[i];
            auto suffix = std::to_string(i) + " " + std::to_string(page) + " " + route.back();
            if (!exit && requests[i] == RemoteOperation::ReadCampaignVersions && visible != versionMenuPosition)
                suffix += " " + std::to_string(visible - versionMenuPosition);
            const auto key = stockMarket ? std::string(administration ?
                std::array{"admin.logs", "admin.exit"}[i] : std::array{"menu.quotes", "menu.admin"}[i]) :
                administration ? "admin." + std::string(kind == RemoteComputerKind::Uplink ?
                std::array{"files","security","logs","exit"}[i] : std::array{"logs","security","console","exit"}[i]) :
                "menu." + (kind==RemoteComputerKind::Criminal ? std::string(std::array{"records","logs","security"}[i]) :
                                       (kind == RemoteComputerKind::Academic || kind == RemoteComputerKind::SocialSecurity) ? std::string(std::array{"records", "logs"}[i]) :
                                       kind == RemoteComputerKind::CompanyInternal ? std::string(std::array{"files", "records", "links", "admin"}[i]) :
                                       (kind == RemoteComputerKind::TestMachine || kind == RemoteComputerKind::Mainframe || kind == RemoteComputerKind::LanMainServer) ? std::string(std::array{"files", "logs", "console"}[i])
                                                    : std::string(menuKeys[i]));
            const int y = menuFirstRow + menuRowStep * static_cast<int>(visible);
            auto icon = controls.add("menuscreenimage " + suffix, {-350, y + 5, 16, 16});
            auto row =
                label("menuscreentext " + suffix,
                      siteText(key + ".label",
                               permitted ? RemoteTextStyle::MenuOption : RemoteTextStyle::DimmedMenuOption,
                               {-300, y, 300, 32}));
            if (kind != RemoteComputerKind::TestMachine && kind != RemoteComputerKind::Academic && kind != RemoteComputerKind::SocialSecurity && kind != RemoteComputerKind::Criminal) {
                const auto tooltip = siteLookup(key + ".tooltip").message.text;
                buttons->validateTooltip(tooltip);
                icon->tooltip = row->tooltip = tooltip;
            }
            if (permitted)
                for (const auto &button : {icon, row})
                    action(button, [weak = self, operation = exit ? std::nullopt : std::optional(requests[i])](Button &) {
                        if (const auto s = weak.lock(); s && s->canSelectMenu() && !s->controls.messages().visible()) {
                            if (operation) s->request = *operation;
                            else s->mainMenuRequest = true;
                        }
                    });
            else
                for (const auto &button : {icon, row})
                    for (auto action : {PointerAction::Up, PointerAction::Down, PointerAction::Move})
                        button->on(action, {});
            icons.push_back(std::move(icon));
            rows.push_back(std::move(row));
        }
    }
};
RemoteComputerPage::RemoteComputerPage(SDL_Renderer &renderer, const CatalogLoginData &shared, ButtonManager &buttons,
                                       MessageBox &messages, GameSession &session, const SessionState &snapshot,
                                       std::uint32_t now, std::optional<RemoteMenuAccess> access, Entry entry,
                                       std::optional<RankingReport> rankings)
    : _state(std::make_shared<State>(renderer, shared, buttons, messages, session, snapshot, now, std::move(access),
                                     entry, std::move(rankings))) {
    _state->self = _state;
    _state->source=std::make_shared<State::Source>(_state);
    ButtonManager::Replacement replacement(buttons, std::span<const std::shared_ptr<Button>>{});
    if (_state->rankings) _state->showRankings();
    else if (_state->campaignVersions) _state->versions(snapshot);
    else if (_state->security) _state->securitySettings();
    else if (_state->welcome) _state->opening();
    else if (_state->access) _state->menu();
    else _state->userId();
    replacement.commit(ButtonManager::Replacement::Interaction::Retain);
}
RemoteComputerPage::~RemoteComputerPage() {
    _state->passwordTarget.reset();
    _state->started = false;
}
void RemoteComputerPage::start() noexcept { _state->started = true; }
bool RemoteComputerPage::isUserId() const { return !_state->access && !_state->welcome; }
bool RemoteComputerPage::isWelcome() const { return _state->welcome; }
bool RemoteComputerPage::isAdministration() const { return _state->administration; }
bool RemoteComputerPage::isMainMenu() const { return _state->access && !_state->administration && !_state->campaignVersions && !_state->security && !_state->rankings; }
bool RemoteComputerPage::isCampaignVersions() const { return _state->campaignVersions; }
bool RemoteComputerPage::isSecurity() const { return _state->security; }
bool RemoteComputerPage::isRankings() const { return _state->rankings.has_value(); }
void RemoteComputerPage::reloadRankings(const ContentSet &content, std::uint32_t now) {
    auto &s = *_state;
    if (!s.rankings || !s.live() || s.controls.messages().visible())
        throw std::logic_error("Rankings are no longer current");
    ButtonManager::Replacement replacement(*s.buttons, registrations());
    RemoteComputerPage next(*s.renderer, *s.shared, *s.buttons, s.controls.messages(), *s.session,
                            *s.session->state(), now, s.access, Entry::Rankings,
                            RankingReport{s.rankings->standings, content});
    next.draw();
    _state.swap(next._state);
    start();
    replacement.commit();
}
bool RemoteComputerPage::event(const SDL_Event &event, std::uint32_t now) {
    _state->now = now;
    if (_state->live() && _state->input) return _state->input->event(event);
    if (_state->report && event.type == SDL_EVENT_KEY_DOWN &&
        event.key.windowID == SDL_GetWindowID(SDL_GetRenderWindow(_state->renderer))) {
        if (event.key.key == SDLK_ESCAPE) return _state->reportAction("escape");
        if (event.key.key == SDLK_RETURN || event.key.key == SDLK_KP_ENTER) return _state->reportAction("return");
    }
    if ((_state->campaignVersions || _state->security) && _state->live() && !_state->controls.messages().visible() &&
        event.type == SDL_EVENT_KEY_DOWN && event.key.key == SDLK_ESCAPE &&
        event.key.windowID == SDL_GetWindowID(SDL_GetRenderWindow(_state->renderer))) {
        _state->mainMenuRequest = true;
        return true;
    }
    if (_state->live() && _state->welcome && !_state->controls.messages().visible() &&
        event.type == SDL_EVENT_KEY_DOWN &&
        event.key.windowID == SDL_GetWindowID(SDL_GetRenderWindow(_state->renderer)) &&
        (event.key.key == SDLK_RETURN || event.key.key == SDLK_KP_ENTER)) {
        _state->userIdRequest = true;
        return true;
    }
    return _state->buttons->event(*_state->renderer, event);
}
void RemoteComputerPage::update(std::uint32_t now) {
    auto &s = *_state;
    s.now = now;
    if (!s.canUpdatePresentation()) return;
    try {
        if (s.report) s.report->update(now);
        if (s.input) s.input->updateCaptions(now);
        if (s.caption && s.caption->active()) {
            s.caption->update(now);
            const bool body = s.welcome || s.campaignVersions;
            auto value = body ? s.revealedBody : s.invalid;
            value.message.text = s.caption->text();
            const SDL_Rect bounds = s.campaignVersions ? versionReportBody :
                s.welcome ? SDL_Rect{50, 120, 400, 245} : SDL_Rect{168, 280, 120, 15};
            auto next = prepareRemoteText(s.shared->data, s.shared->assets->fonts, value,
                                          body ? RemoteTextStyle::Body : RemoteTextStyle::ClippedText, bounds,
                                          s.reference);
            auto &shown = *std::ranges::find_if(
                s.text, [&](const auto &part) { return part.bounds.x == bounds.x && part.bounds.y == bounds.y; });
            s.buttons->get(s.campaignVersions ? "campaign-versions-message" :
                s.welcome ? "messagescreen_message" : "useridscreen_message")->caption = next.text;
            shown = std::move(next);
        }
        for (unsigned i = 0; i < s.rows.size(); ++i) {
            const auto duration = (i + 1) * (1000 / static_cast<unsigned>(s.rows.size())), elapsed = now - s.startedAt;
            if (elapsed >= 0x80000000U) continue;
            const auto position = [&](int origin, int distance) {
                return elapsed >= duration ? origin + distance
                                           : origin + static_cast<int>(static_cast<double>(elapsed) *
                                                                       static_cast<float>(double(distance) / duration));
            };
            s.icons[i]->bounds = {position(-350, 450), position(120 + 30 * i, 10), 16, 16};
            s.rows[i]->bounds = {position(-300, 440), position(115 + 30 * i, 10), 300, 32};
        }
    } catch (...) {
        s.failed = true;
        s.error = "Remote presentation failed";
    }
}
bool RemoteComputerPage::animating() const {
    const auto &s = *_state;
    return s.canUpdatePresentation() && ((s.report && s.report->animating()) ||
                        (s.input && s.input->animating()) || (s.caption && s.caption->active()) ||
                        (!s.rows.empty() && s.now - s.startedAt < s.rows.size() * (1000 / s.rows.size())));
}
void RemoteComputerPage::invalidCredentials(std::uint32_t now) {
    auto &s = *_state;
    if (!s.live() || !s.caption) throw std::logic_error("Invalid credentials require the live UserID form");
    const auto graphemes = TextBuffer(s.shared->data, s.invalid.message.text).graphemes();
    if (graphemes > UINT32_MAX / 50) throw std::runtime_error("Invalid-credential caption exceeds its animation bound");
    s.caption->start(s.invalid.message.text, now, static_cast<std::uint32_t>(graphemes * 50));
}
std::optional<AgentRegistration> RemoteComputerPage::takeCredentials() {
    auto value = std::exchange(_state->credentials, {});
    return _state->live() ? std::move(value) : std::nullopt;
}
std::optional<RemoteOperation> RemoteComputerPage::takeRequest() {
    auto value = std::exchange(_state->request, {});
    return _state->canSelectMenu() ? value : std::nullopt;
}
std::optional<RetainedLanMenuChoice> RemoteComputerPage::retainedChoice(RemoteOperation operation) const {
    const auto &s = *_state;
    if (!s.retainedLanMenu()) return {};
    const auto operations = s.operations();
    const auto found = std::ranges::find(operations, operation);
    if (found == operations.end() || !s.access->permitted[found - operations.begin()]) return {};
    return RetainedLanMenuChoice(*s.session, operation, *s.lanOwner, *s.lanConnection);
}
bool RemoteComputerPage::takeUserIdRequest() { return std::exchange(_state->userIdRequest, false) && _state->live(); }
bool RemoteComputerPage::takeMainMenuRequest() { return std::exchange(_state->mainMenuRequest, false) && _state->live(); }
std::shared_ptr<HighSecurityPresentation> RemoteComputerPage::presentation() const { return _state->source; }
std::optional<std::string> RemoteComputerPage::takeError() {
    if (_state->error)
        _state->controls.showError(_state->shared->content->catalogs().lookup(_state->shared->locale,
                                                                         "hacker-elite:ui.action.failed.title"),
                              _state->shared->content->catalogs().lookup(_state->shared->locale,
                                                                         "hacker-elite:ui.action.failed.body"),
                              _state->now);
    return std::exchange(_state->error, {});
}
std::vector<std::shared_ptr<Button>> RemoteComputerPage::registrations() const {
    return _state->registrations();
}
void RemoteComputerPage::draw() {
    auto &s = *_state;
    if (!s.registered() || (s.started && !s.current())) return;
    if (s.report) return s.report->draw();
    const bool clipped = SDL_RenderClipEnabled(s.renderer);
    SDL_Rect previous{};
    check(SDL_GetRenderClipRect(s.renderer, &previous));
    struct Restore {
        SDL_Renderer *renderer;
        bool clipped;
        SDL_Rect previous;
        ~Restore() { SDL_SetRenderClipRect(renderer, clipped ? &previous : nullptr); }
    } restore{s.renderer, clipped, previous};
    if (s.welcome || s.campaignVersions || s.security) {
        for (std::size_t i = 0; i < s.text.size(); ++i) {
            const auto &part = s.text[i];
            if (part.style == RemoteTextStyle::Button) {
                check(SDL_SetRenderClipRect(s.renderer, &part.bounds));
                const auto device = s.securityButtons.find(i);
                const auto control = device != s.securityButtons.end() ? device->second :
                    s.buttons->get(s.security ? "securityscreen_close" : s.campaignVersions ? "campaign-versions-close" :
                                   "messagescreen_click 1 " + s.route.back());
                s.backgrounds.button(part.bounds, s.buttons->state(control));
            }
            s.painter.draw(part);
        }
    } else if (!s.access) {
        if (s.reference) {
            const SDL_Rect area{168, 155, 220, 120};
            check(SDL_SetRenderClipRect(s.renderer, &area));
            s.textures[0]->draw(area.x, area.y, ImageDrawMode::Opaque);
            const auto proceed = s.buttons->get("useridscreen_proceed");
            check(SDL_SetRenderClipRect(s.renderer, &proceed->bounds));
            s.textures[1 + static_cast<unsigned>(s.buttons->state(proceed))]->draw(308, 280, ImageDrawMode::Opaque);
        } else {
            const SDL_FRect panel{130, 155, 340, 120};
            const auto color = s.shared->assets->theme.color("PasswordBoxBackground").rgb();
            check(SDL_SetRenderClipRect(s.renderer, nullptr));
            check(SDL_SetRenderDrawColor(s.renderer, color.r, color.g, color.b, 255));
            check(SDL_RenderFillRect(s.renderer, &panel));
            const auto proceed = s.buttons->get("useridscreen_proceed");
            s.backgrounds.button(proceed->bounds, s.buttons->state(proceed));
        }
        for (const auto &part : s.text) {
            if (s.reference && part.bounds.x == 308 && part.bounds.y == 280) continue;
            s.painter.draw(part);
        }
        check(SDL_SetRenderClipRect(s.renderer, nullptr));
        s.input->draw(std::time(nullptr));
    } else {
        s.painter.draw(s.text[0]);
        s.painter.draw(s.text[1]);
        for (unsigned i = 0; i < s.rows.size(); ++i) {
            const auto &icon = s.icons[i];
            if (icon->bounds.x >= 0) {
                check(SDL_SetRenderClipRect(s.renderer, &icon->bounds));
                const auto image = s.menuPermitted(i) ? static_cast<unsigned>(s.buttons->state(icon)) : 3;
                s.textures[image]->draw(icon->bounds.x, icon->bounds.y, ImageDrawMode::Opaque);
            }
            if (s.rows[i]->bounds.x >= 0) s.painter.draw(positioned(s.text[2 + i], s.rows[i]->bounds));
        }
    }
}
} // namespace HackerElite
