// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once
#include "game/pack_compatibility.h"
#include "game/session_random.h"
#include "game/world_schedule.h"
#include "game/world_point.h"
#include "game/file_bank.h"
#include "game/record_bank.h"
#include "game/access_log.h"
#include "game/financial_bank.h"
#include "game/recent_hacks.h"
#include "game/mission_claim.h"
#include "game/world_security.h"
#include "game/session_text.h"
#include "game/session_account.h"
#include "profiles/onboarding_profile.h"
#include <array>
#include <map>
#include <set>
#include <variant>
#include <vector>

namespace HackerElite {
class ContentSet;
struct SessionState;
struct LanDialUp {
    std::string computer;
    std::uint32_t node;
    bool operator==(const LanDialUp &) const = default;
};
struct SessionHost {
    std::string address;
    SessionText name, owner;
    WorldPoint location{};
    unsigned display = 0;
    bool listed = false;
    std::optional<FileBank> files;
    RecentHacks recentHacks{};
    // Missing in older worlds; never infer this from a caption or file bank.
    std::optional<bool> targetable{};
    std::optional<LanDialUp> lanDialUp{};
    bool operator==(const SessionHost &) const = default;
};
struct CompanyStockHistory {
    std::array<std::int32_t, 12> prices{};
    std::uint8_t month = 0;
    bool operator==(const CompanyStockHistory &) const = default;
};
struct StockHolding {
    std::int32_t shares = 0, paid = 0;
    bool operator==(const StockHolding &) const = default;
};
struct SessionCompany {
    // Empty service identities mean known absence, as on a personal owner.
    std::string name, mailbox, publicHost;
    std::int32_t type = 0, size = 0, growth = 0, alignment = 0;
    bool mailboxTargetable = false;
    // Raw native identity, independent of account records; older worlds leave it unknown.
    std::optional<std::string> administrator{};
    std::optional<std::string> managingDirector{};
    std::optional<CompanyStockHistory> stock{};
    // The saved name remains the company key when a later bank repeats a native name.
    std::optional<std::string> repeatedName{};
    std::string_view nativeName() const { return repeatedName ? std::string_view(*repeatedName) : std::string_view(name); }
    bool operator==(const SessionCompany &) const = default;
};
struct SessionComputerAccount {
    std::string name, password;
    std::int32_t security = 0;
    bool operator==(const SessionComputerAccount &) const = default;
};
enum class SecurityChallengeKind { Password, Cypher, Voice };
struct SessionSecurityChallenge {
    SecurityChallengeKind kind;
    std::int32_t security;
    bool operator==(const SessionSecurityChallenge &) const = default;
};
struct SessionPasswordChallenge {
    std::string password;
    std::int32_t difficulty = 0;
    bool operator==(const SessionPasswordChallenge &) const = default;
};
enum class ComputerLayout { FileServer, LanRouter, AccessTerminal, PlotPersonal };
enum class LanNodeKind { Router, Hub, MainServer, Modem, Terminal, Authentication, Lock, IsolationBridge,
                         RadioTransmitter, RadioReceiver, LogServer, FaxPrinter, SessionKeyServer, FileServer };
inline constexpr int lanRadioMinFrequency = 1400, lanRadioMaxFrequency = 1809;
struct LanDiscoveryParameters {
    std::uint32_t threshold;
    std::int32_t difficulty;
    bool operator==(const LanDiscoveryParameters &) const = default;
};
struct LanAuthentication {
    SessionPasswordChallenge password;
    std::int32_t cypherDifficulty;
    std::vector<SessionSecurityChallenge> requirements;
    std::array<std::optional<std::uint32_t>, 3> locks{};
    bool operator==(const LanAuthentication &) const = default;
};
struct LanMainServerSecurity {
    static constexpr std::int32_t passwordDifficulty = 500;
    SessionPasswordChallenge password;
    std::vector<SessionSecurityChallenge> requirements;
    bool operator==(const LanMainServerSecurity &) const = default;
};
struct LanLock {
    bool enabled, auxiliary;
    bool operator==(const LanLock &) const = default;
};
struct LanIsolationBridge {
    std::array<std::optional<std::uint32_t>, 2> locks{};
    bool operator==(const LanIsolationBridge &) const = default;
};
struct LanNode {
    static constexpr std::size_t maxTerminalReceivers = 3;
    std::uint32_t id;
    LanNodeKind kind;
    std::int32_t x, y;
    std::uint32_t visibility;
    std::optional<LanDiscoveryParameters> scan{};
    std::optional<SessionPasswordChallenge> passwordChallenge{};
    std::optional<LanAuthentication> authentication{};
    std::optional<LanLock> lock{};
    std::optional<LanIsolationBridge> isolationBridge{};
    std::vector<std::uint32_t> validSubnets{};
    std::optional<std::uint32_t> terminalDialUp{};
    std::optional<int> receiverFrequency{}; // Tenths of a GHz.
    std::vector<std::uint32_t> terminalRadios{};
    std::optional<std::array<std::optional<std::uint32_t>, 3>> mainServerGuards{};
    std::optional<SessionText> faxNote{};
    std::optional<std::string> authoredNote{};
    std::optional<LanMainServerSecurity> mainServerSecurity{};
    bool supportsAuthoredNote() const;
    bool operator==(const LanNode &) const = default;
};
struct LanLinkAnchors {
    struct Offset {
        float x, y;
        bool operator==(const Offset &) const = default;
    };
    Offset from, to;
    bool operator==(const LanLinkAnchors &) const = default;
};
struct LanLink {
    std::uint32_t from, to, visibility;
    std::optional<LanDiscoveryParameters> probe{};
    std::optional<LanLinkAnchors> anchors{};
    bool operator==(const LanLink &) const = default;
};
struct LanTopology {
    static constexpr std::size_t maxNodes = 128, maxLinks = 512;
    std::vector<LanNode> nodes;
    std::vector<LanLink> links;
    const LanNode *find(std::uint32_t id) const;
    LanNode *find(std::uint32_t id);
    const LanNode &entry() const;
    bool isLocked(const LanNode &node) const;
    bool hasParallelOrLoopbackLinks() const;
    void validate() const;
    bool operator==(const LanTopology &) const = default;
};
enum class InitializedComputerRole { Gateway, InterNic, UplinkPublic, UplinkInternal, UplinkTest, PlayerBank, StockMarket,
                                     OcpNotice, SjGamesNotice, UplinkCredits, Introversion, Protovision };
inline constexpr std::array fixedNoticeRoles{InitializedComputerRole::OcpNotice, InitializedComputerRole::SjGamesNotice,
                                              InitializedComputerRole::UplinkCredits};
constexpr bool isFixedNoticeRole(InitializedComputerRole role) {
    return role == InitializedComputerRole::OcpNotice || role == InitializedComputerRole::SjGamesNotice ||
        role == InitializedComputerRole::UplinkCredits;
}
constexpr bool isScopedPasswordRole(std::optional<InitializedComputerRole> role) {
    return role == InitializedComputerRole::Introversion || role == InitializedComputerRole::Protovision;
}
struct SessionComputer {
    std::string address, name, company;
    SecurityComputer security{0, 0, 0, {}};
    std::int32_t loginDifficulty = 0;
    bool running = true, externallyOpen = true;
    RecordBank records;
    // Separate from password difficulty. Missing means no captured cypher setup.
    std::optional<std::int32_t> cypherDifficulty{};
    // Null is uncaptured setup; an empty vector is a prepared requirement set.
    std::optional<std::vector<SessionSecurityChallenge>> highSecurity{};
    // Unknown in older saves; an engaged empty bank is captured empty evidence.
    std::optional<AccessLogBank> logs{};
    // Separate PasswordScreen secret; missing is uncaptured, including older saves.
    std::optional<SessionPasswordChallenge> passwordChallenge{};
    // Captured C++ screen layout; unknown older computers keep their adapters.
    std::optional<ComputerLayout> layout{};
    // Missing is uncaptured history; an observed zero is a clean computer.
    std::optional<float> revelationVersion{};
    std::optional<std::uint32_t> revelationDate{};
    // Captured LAN layout, including which nodes and links were discovered.
    std::optional<LanTopology> lanTopology{};
    struct SiteNotice {
        SessionText title, subtitle, body;
        bool operator==(const SiteNotice &) const = default;
    };
    std::optional<SiteNotice> siteNotice{};
    void validateHighSecurity() const;
    // A typed observation of Password-bearing records, never a second owner.
    std::vector<SessionComputerAccount> accounts(std::optional<InitializedComputerRole> role = {}) const;
    enum class AccountAdmission { UniqueName, AppendFileServer };
    void addAccount(SessionComputerAccount account, AccountAdmission admission = AccountAdmission::UniqueName);
    bool operator==(const SessionComputer &) const = default;
};
// Raw identities are independent of SessionHost's display recipes. Vectors
// retain provider order; do not infer native tree traversal from a map sort.
struct SessionCompanyWorld {
    std::vector<SessionCompany> companies;
    std::vector<SessionComputer> computers;
    bool operator==(const SessionCompanyWorld &) const = default;
};
std::string_view initializedComputerRoleName(InitializedComputerRole role);
std::optional<InitializedComputerRole> initializedComputerRole(std::string_view name);
struct SessionInitializedWorld {
    // Roles reference canonical computers, never copies of their banks/security.
    // An omitted role in a prepared world is known absent.
    std::map<InitializedComputerRole, std::string> roles;
    std::optional<InitializedComputerRole> role(std::string_view address) const;
    bool operator==(const SessionInitializedWorld &) const = default;
};
struct SessionCode {
    std::string address, value;
    std::optional<std::uint32_t> lanNode{};
    bool operator==(const SessionCode &) const = default;
};
struct SessionMessage {
    std::uint32_t id = 0, date = 0;
    std::string to;
    SessionText from, subject, body;
    std::vector<std::string> links;
    std::vector<SessionCode> codes;
    // Empty means the original display-only message did not retain this fact.
    std::string sender{};
    std::optional<FileData> attachment{};
    bool operator==(const SessionMessage &) const = default;
};
struct SessionIncomingMail {
    // IDs are local to this inbox and never reused after a message is consumed.
    std::uint32_t nextMessageId = 1;
    std::vector<SessionMessage> messages;
    bool operator==(const SessionIncomingMail &) const = default;
};
struct SessionPersonalMail {
    enum class Status { Pending, Cancelled, Sent };
    static constexpr std::size_t maxPendingPerComputer = 4, maxMessages = 256;
    std::string computer;
    std::uint32_t id;
    std::string recipient;
    SessionText subject, body;
    // Cancellation remains recorded even when a later copy is still pending.
    Status status = Status::Pending;
    std::uint32_t additionalPending = 0;
    bool pending() const { return status == Status::Pending || additionalPending != 0; }
    void retirePending(Status outcome);
    bool operator==(const SessionPersonalMail &) const = default;
};
std::string_view personalMailStatusName(SessionPersonalMail::Status status);
using PersonId = std::uint32_t;
inline constexpr std::size_t maxPlotRoles = 256;
bool validPlotRole(std::string_view role);
struct SessionRatings {
    std::optional<std::int32_t> uplink, neuromancer, credit, uplinkScore, neuromancerScore;
    bool operator==(const SessionRatings &) const = default;
};
struct SessionAgentFacts {
    std::string handle;
    bool operator==(const SessionAgentFacts &) const = default;
};
struct SessionActorConnection {
    std::uint8_t trace = 0;
    std::int32_t cursor = 0;
    std::vector<std::string> route;
    bool operator==(const SessionActorConnection &) const = default;
};
struct SessionPerson {
    PersonId id;
    std::string name, localHost, remoteHost, phone;
    std::int32_t age = 0, photo = 0, voice = 0;
    bool targetable = false;
    std::optional<SessionAgentFacts> agent;
    SessionRatings ratings{};
    std::optional<SessionIncomingMail> incomingMail{};
    std::optional<SessionActorConnection> connection{};
    bool operator==(const SessionPerson &) const = default;
};
// Generated human identities. The registered player and employer-mail adapters
// keep their existing owners; this does not create a second player/mailbox.
struct SessionPopulation {
    PersonId nextPersonId = 1;
    std::vector<SessionPerson> people;
    std::optional<std::string> academicHost;
    bool operator==(const SessionPopulation &) const = default;
};
struct PlayerActor {
    bool operator==(const PlayerActor &) const = default;
};
struct PersonActor {
    PersonId person;
    bool operator==(const PersonActor &) const = default;
};
struct MailboxActor {
    std::string company;
    bool operator==(const MailboxActor &) const = default;
};
using SessionActorReference = std::variant<PlayerActor, PersonActor, MailboxActor>;
struct SessionMailboxPerson {
    std::string company;
    std::optional<std::string> localHost;
    std::optional<std::int32_t> status;
    SessionRatings ratings{};
    std::optional<SessionIncomingMail> incomingMail{};
    std::optional<SessionActorConnection> connection{};
    std::optional<std::string> remoteHost{};
    bool operator==(const SessionMailboxPerson &) const = default;
};
struct SessionActorWorld {
    static constexpr std::size_t maxActors = 1 + 256 + 256;
    std::vector<SessionActorReference> order;
    std::vector<SessionMailboxPerson> mailboxes;
    void validate(const SessionState &state) const;
    bool operator==(const SessionActorWorld &) const = default;
};
struct SessionActorFacts {
    std::string_view name;
    std::optional<std::string_view> localHost;
    std::optional<std::int32_t> status;
    SessionRatings ratings{};
};
struct FinancialAccountReference {
    std::string bank;
    std::int32_t number = 0;
    bool operator==(const FinancialAccountReference &) const = default;
};
struct SessionFinancialBank {
    std::string host;
    FinancialBank accounts;
    bool operator==(const SessionFinancialBank &) const = default;
};
struct SessionPersonFinancial {
    PersonId person = 0;
    std::optional<std::uint32_t> currentAccount;
    std::vector<FinancialAccountReference> accounts;
    bool operator==(const SessionPersonFinancial &) const = default;
};
struct SessionFinancialWorld {
    std::vector<SessionFinancialBank> banks;
    std::vector<SessionPersonFinancial> people;
    // Unknown in older worlds. Known order includes the current-account alias;
    // other entries resolve to separately owned PlayerFinancialAccount values.
    std::optional<std::vector<FinancialAccountReference>> playerAccounts{};
    void validate(const SessionState &state) const;
    bool operator==(const SessionFinancialWorld &) const = default;
};
struct FinancialAccountSummary {
    // Borrowed until the owning account, person or profile changes.
    std::string_view owner;
    std::int32_t balance, loan;
};
struct SessionSocialSecurity {
    // A prepared domain can deliberately have no database. The role identifies
    // the canonical computer; records and accounts remain owned by that computer.
    std::optional<std::string> host;
    bool operator==(const SessionSocialSecurity &) const = default;
};
struct SessionCriminalDatabase {
    // The bank and challenge metadata belong to the canonical computer.
    std::optional<std::string> host;
    bool operator==(const SessionCriminalDatabase &) const = default;
};
struct SessionGateway {
    std::string definition;
    std::vector<std::uint32_t> cpus;
    std::uint32_t modem = 0, memory = 0;
    std::vector<std::string> security, upgrades;
    FileBank files;
    std::optional<std::int32_t> instanceId = {};
    std::optional<std::int32_t> proximity = {};
    std::optional<std::int32_t> definitionValue = {};
    bool selfDestructed = false;
    std::optional<GatewayExchange> readyExchange = {};
    std::optional<GatewayDefinition> snapshot = {};
    const GatewayDefinition *resolveDefinition(const GatewayDefinitions &mounted) const;
    bool operator==(const SessionGateway &) const = default;
};
struct SessionMissionContact {
    std::int32_t maximumPayment = 0;
    std::optional<SessionText> moneyReason, targetInformation, securityInformation;
    bool operator==(const SessionMissionContact &) const = default;
};
struct SessionRecordChange {
    std::string record, field, firstFragment, secondFragment;
    bool operator==(const SessionRecordChange &) const = default;
};
enum class FinancialQueryMode { Balance, Loan, TraceTransfer };
std::string_view financialQueryModeName(FinancialQueryMode mode);
struct SessionFinancialQuery {
    std::int32_t account = 0;
    FinancialQueryMode mode = FinancialQueryMode::Balance;
    std::optional<std::string> receiver{};
    void validate() const;
    bool operator==(const SessionFinancialQuery &) const = default;
};
struct AccountChangeObjective {
    FinancialAccountReference source, destination;
    std::int32_t amount = 0, sourceBalance = 0, destinationBalance = 0;
    void validate() const;
    bool operator==(const AccountChangeObjective &) const = default;
};
struct FineObjective {
    FinancialAccountReference destination;
    // Preserve the original completion name after account owners or handles change.
    std::string payer;
    std::int32_t amount = 0;
    std::uint32_t dueDate = 0;
    SessionText offence;
    void validate() const;
    bool operator==(const FineObjective &) const = default;
};
struct AllFileTheftObjective {
    std::string delivery;
    std::int32_t fileCount = 0, totalSize = 0;
    std::string category;
    void validate() const;
    bool operator==(const AllFileTheftObjective &) const = default;
};
enum class FrameUserCrime { Hacking, Financial, Destruction };
std::string_view frameUserCrimeName(FrameUserCrime crime);
std::optional<FrameUserCrime> parseFrameUserCrime(std::string_view name);

struct SessionMission {
    std::uint32_t id = 0, type = 0, difficulty = 0;
    std::int32_t payment = 0;
    SessionText employer, description, details;
    std::string contact, target, data, displayFile;
    std::vector<std::string> links;
    std::int32_t paymentStatus = 0;
    // Unknown for older content; a known object may contain absent native answers.
    std::optional<SessionMissionContact> contactTerms;
    std::optional<SessionRecordChange> recordChange{};
    std::optional<SessionFinancialQuery> financialQuery{};
    std::optional<std::string> traceHacker{};
    std::vector<SessionCode> codes{};
    bool npcPriority = false;
    std::optional<AccountChangeObjective> accountChange{};
    // Captured destination owner, independent of later account/person changes.
    std::optional<std::string> traceReceiver{};
    std::optional<FineObjective> fine{};
    // Unknown in older ALL theft missions; never infer this from display text.
    std::optional<AllFileTheftObjective> allFileTheft{};
    // Raw ALL-deletion category; absent in older or authored unknown history.
    std::optional<std::string> allDeletionCategory{};
    std::optional<FrameUserCrime> frameUserCrime{};
    std::optional<std::uint32_t> specialMission{};
    std::optional<std::string> definition{};
    std::optional<std::int64_t> ruleState{};
    bool operator==(const SessionMission &) const = default;
};
struct SessionMissionOffer {
    SessionMission mission;
    std::uint32_t date = 0;
    SessionText publicDetails;
    std::int32_t minimumRating = 0, acceptRating = -1;
    bool operator==(const SessionMissionOffer &) const = default;
};
struct SessionMissionBoard {
    // UINT32_MAX+1 represents an exhausted ID space without reusing an old claim.
    std::uint64_t nextMissionId = 1;
    std::vector<SessionMissionOffer> offers;
    bool operator==(const SessionMissionBoard &) const = default;
};
struct SessionNpcPerson {
    PersonId person;
    std::int32_t status;
    std::vector<std::string> links;
    std::vector<SessionCode> codes;
    // Append order is execution order. Attempt events identify the person,
    // so the head is resolved when the event runs, not when it is scheduled.
    std::vector<SessionMission> missions;
    bool operator==(const SessionNpcPerson &) const = default;
};
struct SessionNpcWorld {
    std::int32_t playerStatus;
    // One entry for every captured person, including ordinary people.
    std::vector<SessionNpcPerson> people;
    bool operator==(const SessionNpcWorld &) const = default;
};
struct SessionDraft {
    std::string to, subject, body;
    std::optional<FileData> attachment;
    std::vector<MissionClaim> claims{};
    void validate() const;
    bool operator==(const SessionDraft &) const = default;
};
struct SessionQueuedMail {
    std::uint32_t id = 0, date = 0;
    std::string sender, mailbox;
    SessionDraft draft;
    // Last incoming notice ahead of this submission; zero means none, null is unknown.
    std::optional<std::uint32_t> afterIncoming{};
    bool operator==(const SessionQueuedMail &) const = default;
};
struct SessionMailState {
    std::int32_t uplinkScore = 0, neuromancerScore = 0;
    // Monotonic IDs prevent reuse after a queue head or inbox message is removed.
    std::uint32_t nextQueueId = 1, nextMessageId = 1;
    std::vector<SessionQueuedMail> pending;
    bool operator==(const SessionMailState &) const = default;
};
struct SessionPersonNames {
    // Ordered whitespace-token pools. Empty means exhausted, not uncaptured.
    std::string forenames, surnames, aliases;
    bool operator==(const SessionPersonNames &) const = default;
};
struct SessionProgress {
    std::int32_t livesRuined = 0, systemsDestroyed = 0;
    std::set<std::uint32_t> completedObjectives;

    SessionProgress() = default;
    SessionProgress(std::int32_t lives, std::int32_t systems, std::int32_t legacyMask);
    std::int32_t legacySpecialMask() const;
    bool operator==(const SessionProgress &) const = default;
};
struct SessionObituary {
    std::string handle;
    std::uint32_t date;
    SessionText reason;
    std::int32_t money, uplink, neuromancer, specialMissions, livesRuined,
        systemsDestroyed, highSecurityHacks, score;
    bool demo, warez;
    bool operator==(const SessionObituary &) const = default;
};
using SessionNewsText = std::variant<std::string, SessionText>;
struct SessionNews {
    std::uint32_t date;
    std::int32_t type;
    std::string data1, data2;
    SessionNewsText headline;
    // Native null details differ from allocated empty text.
    std::optional<SessionNewsText> details{};
    bool operator==(const SessionNews &) const = default;
};
struct SessionCampaignVictory {
    SessionText description;
    std::optional<std::string> code;
    void validate(const ContentSet &content) const;
    bool operator==(const SessionCampaignVictory &) const = default;
};

class CampaignState {
public:
    using Value = std::variant<std::int64_t, std::string>;
    using Values = std::map<std::string, Value, std::less<>>;
    static constexpr std::size_t maxOwners = 35;
    static constexpr std::size_t maxValuesPerOwner = 67;
    static constexpr std::size_t maxTextBytes = 255;

    std::optional<std::int64_t> get(std::string_view owner, std::string_view key) const;
    std::optional<std::string> getText(std::string_view owner, std::string_view key) const;
    void set(std::string_view owner, std::string_view key, Value value);
    bool hasText() const;
    const auto &owners() const { return _owners; }
    friend void swap(CampaignState &left, CampaignState &right) noexcept {
        left._owners.swap(right._owners);
    }
    bool operator==(const CampaignState &) const = default;

private:
    const Value *find(std::string_view owner, std::string_view key) const;
    std::map<std::string, Values, std::less<>> _owners;
};

inline constexpr std::string_view baseCampaignOwner = basePackId;
inline constexpr std::string_view campaignSiteVisitedKey = "site-visited";
inline constexpr std::string_view campaignFactionKey = "faction";
inline constexpr std::string_view campaignRecoveryGateKey = "recovery-gate";
inline constexpr std::string_view campaignVersionReportEntriesKey = "version-report-entries";

struct SessionState {
    OnboardingProfile profile;
    std::uint32_t generation = 0;
    SessionRandomState randomSeed;
    std::uint32_t date = 0;
    std::optional<std::uint32_t> winningCodeMask;
    unsigned speed = 0, age = 0, uplinkRating = 0, neuromancerRating = 0, creditRating = 0;
    bool bootComplete = false, connected = false;
    bool remoteFilesInitialized = false;
    SessionGateway gateway;
    SessionAccount account;
    // Private opening may precede bank construction and Player registration.
    struct PendingPlayerBank {
        std::optional<std::int32_t> seed;
        bool operator==(const PendingPlayerBank &) const = default;
    };
    std::optional<PendingPlayerBank> pendingPlayerBank;
    static constexpr std::string_view unregisteredPlayerName = "NEWAGENT";
    bool unregisteredOpening() const {
        return pendingPlayerBank && profile.registration.name == unregisteredPlayerName && profile.registration.password.empty();
    }
    std::vector<SessionHost> hosts;
    std::vector<std::string> links, route, savedRoute;
    std::vector<SessionCode> codes;
    std::vector<SessionMessage> messages;
    std::vector<SessionMission> missions;
    SessionDraft draft;
    // Raw record data. Unknown differs from a known empty or "None" field.
    std::optional<std::string> playerConvictions;
    // Missing scores require selected initialization, not a codec-side guess.
    std::optional<SessionMailState> mail;
    std::uint32_t worldNextUpdate = 0;
    // Missing only when inspecting an older record, before selected preparation.
    std::optional<std::uint32_t> loanInterestNext;
    // loanInterestNext mirrors the first pending interest event in queue order.
    std::optional<WorldSchedule> worldSchedule;
    // Absent in older records; selected preparation supplies only missing state.
    std::optional<SessionMissionBoard> missionBoard;
    // Unknown in older or not-yet-generated worlds, distinct from known empty.
    std::optional<SessionCompanyWorld> companyWorld;
    std::map<std::string, StockHolding, std::less<>> stockHoldings;
    // Unknown until selected population preparation. Known empty is preserved.
    std::optional<SessionPopulation> population;
    // Unknown until selected social preparation, independently of older people
    // and academic facts. Known absence must survive save/reload without refill.
    std::optional<SessionSocialSecurity> socialSecurity;
    // Independent preparation phase. Null is unknown; an empty map is prepared.
    std::optional<SessionInitializedWorld> initializedWorld;
    // Independent from existing population and social/initialized preparation.
    std::optional<SessionCriminalDatabase> criminal{};
    // Historical totals in older worlds are unknown, independently of challenges.
    std::optional<std::int32_t> highSecurityHacks{};
    // Current raw counters/mask, independent of a captured terminal result.
    std::optional<SessionProgress> progress{};
    // An empty registry is an initialized campaign with no program versions.
    static constexpr std::size_t maxCampaignPrograms = 64;
    std::optional<std::map<std::string, float, std::less<>>> campaignPrograms;
    std::optional<float> campaignProgramVersion(std::string_view name) const;
    void setCampaignProgramVersion(std::string_view name, float version);
    std::optional<PlotScene> plotPhase{};
    CampaignState campaignState;
    struct CampaignVersionRow {
        std::string program;
        SessionText label;
        bool operator==(const CampaignVersionRow &) const = default;
    };
    static constexpr std::size_t maxCampaignVersionRows = 4;
    static const std::vector<CampaignVersionRow> &legacyCampaignVersionReport();
    std::vector<CampaignVersionRow> campaignVersionReport;
    bool hasCampaignVersionReport() const { return !campaignVersionReport.empty(); }
    std::size_t campaignVersionReportEntries() const {
        return hasCampaignVersionReport() ?
            static_cast<std::size_t>(campaignState.get(baseCampaignOwner, campaignVersionReportEntriesKey).value_or(1)) : 0;
    }
    std::optional<SessionCampaignVictory> plotVictory{};
    std::map<std::string, PersonId, std::less<>> plotAgents;
    std::map<std::string, std::string, std::less<>> plotPersonNames;
    std::optional<std::vector<std::string>> plotInfections;
    std::optional<std::uint32_t> plotInfectionAttempts;
    std::optional<std::string> plotTracerAddress;
    std::vector<SessionPersonalMail> personalMail;
    // Independent preparation. Unknown and prepared-empty worlds differ.
    std::optional<SessionFinancialWorld> financial{};
    // Unknown until selected preparation. Decoding never supplies zero status.
    std::optional<SessionNpcWorld> npcWorld{};
    // Unknown until the complete Player/population/mailbox order is captured.
    std::optional<SessionActorWorld> actorWorld{};
    // Captured resource-derived naming state, independent of population presence.
    std::optional<SessionPersonNames> personNames{};
    // Captured terminal results, never derived again from later world facts.
    std::optional<SessionObituary> obituary{};
    // Uplink news in saved list order. Unknown is distinct from known empty.
    std::optional<std::vector<SessionNews>> news{};
    // Compare canonical facts without treating a storage-only save as a world change.
    bool sameWorld(const SessionState &other) const;
    // Views borrow canonical owners until this state or those values change.
    SessionPerson *findPerson(PersonId person);
    const SessionPerson *findPerson(PersonId person) const;
    std::optional<SessionActorFacts> actorFacts(const SessionActorReference &actor) const;
    std::optional<SessionActorReference> findActor(std::string_view rawName) const;
    // Borrowed until population/actor storage changes. Null pointer is Player/unresolved;
    // disengaged optional is unknown history.
    std::optional<SessionIncomingMail> *findIncomingMail(const SessionActorReference &actor);
    const std::optional<SessionActorConnection> *findActorConnection(const SessionActorReference &actor) const;
    std::optional<SessionActorConnection> *findActorConnection(const SessionActorReference &actor);
    const std::optional<SessionIncomingMail> *findIncomingMail(const SessionActorReference &actor) const;
    // Borrowed until hosts change or this value is replaced.
    const SessionHost *findHost(std::string_view address) const;
    // Borrowed until companyWorld changes or this value is replaced.
    const SessionComputer *findComputer(std::string_view address) const;
    std::string_view nativeCompanyName(std::string_view company) const;
    // A dial-up location has its own route address, with one canonical computer behind it.
    std::string_view computerAddressAt(std::string_view location) const;
    const SessionComputer *computerAt(std::string_view location) const;
    // Borrowed until financial facts change or this state is replaced.
    const FinancialBank *findFinancialBank(std::string_view address) const;
    bool canAddPlayerBankAccount(std::string_view address) const;
    // Reads the canonical current account for its reference tag, never a copy.
    std::optional<FinancialAccountSummary> financialAccount(const FinancialAccountReference &reference) const;
    // Remember the account credentials produced for a newly created Agent.
    void rememberBornAgentBankCodes(PersonId person);
    // A present criminal role owns history; unknown/absent roles use the legacy carrier.
    std::optional<std::string> playerCriminalHistory() const;
    // C++ service/controller binding. Only an unknown phase retains the legacy
    // fixed-address screen binding; known absence never revives it.
    bool isInternalServices(std::string_view address) const;
    // Storage mechanism for a prepared world candidate. Lua decides when a
    // discovery occurs; live publication belongs to the session/task owner.
    void rememberLink(std::string_view address);
    bool rememberCode(SessionCode code);
    // Validate fields, references and text authority against the frozen selection.
    // Throws on failure; never mutates this state or resolves English into it.
    void validate(const ContentSet &content) const;
};
}
