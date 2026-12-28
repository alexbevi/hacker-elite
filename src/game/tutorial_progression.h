// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "content/content_set.h"

namespace HackerElite {
class GameSession;
enum class TutorialEvent { Tick, Continue, Skip, SelectDesktop, Recreate, SelectHack, SelectFuture };
enum class TutorialPane { None, Hardware, Memory, Status, Finance, Mail, Mission, Other, Composer };
TutorialPane tutorialPane(std::string_view tag);
enum class TutorialMap { Hidden, Compact, Expanded };
enum class TutorialRemotePage {
    None,
    Welcome,
    UserId,
    MainMenu,
    SoftwareSales,
    FileServer,
    Other,
    MissionBoard,
    HelpRoot,
    HelpMenu,
    HelpDocument,
    GatewayCatalogue
};
TutorialRemotePage tutorialRemotePage(std::string_view tag);
std::string_view tutorialRemotePageTag(TutorialRemotePage page);

enum class TutorialHint {
    Body,
    Hardware,
    Memory,
    Status,
    Finance,
    Compose,
    Software,
    Date,
    Location,
    Pause,
    NormalSpeed,
    FastSpeed,
    FastestSpeed,
    FirstTaskPriority,
    OpenMap,
    CloseMap,
    FirstMail,
    FirstMission,
    CloseMission,
    Disconnect,
    WelcomeContinue,
    ThirdTaskIncrease,
    MissionReply,
    AttachFile,
    SendMail
};
std::optional<TutorialHint> tutorialHint(std::string_view tag);
inline constexpr std::size_t maxTutorialHints = 8;
struct TutorialObservation {
    TutorialPane pane = TutorialPane::None;
    TutorialMap map = TutorialMap::Compact;
    TutorialRemotePage remotePage = TutorialRemotePage::None;
    bool softwareMenuOpen = false;
    std::string attachmentTitle{};
};
void validateTutorialObservation(const TutorialObservation &observation);
struct TutorialLesson {
    std::string id, narrativeId;
    CatalogSelection narrative;
    bool canContinue;
    std::vector<TutorialHint> hints;
};
struct TutorialSnapshot {
    // Opaque provider token, transient and never serialized. C++ does not decode it.
    std::int64_t state = 0;
    std::optional<TutorialLesson> lesson;
    // Changes only when the rule emits an outcome, not on every observation/Next.
    std::uint64_t revision = 0;
};
// Game-owned transient rule context. Borrowed content/session must outlive it.
// It owns no widgets, task scheduling, RNG, world mutations or storage callbacks.
class TutorialProgression {
public:
    TutorialProgression(const ContentSet &content, const GameSession &session, std::string locale,
                        TutorialObservation observation = {}, ScriptCancellation cancellation = {});
    TutorialProgression(const TutorialProgression &) = delete;
    TutorialProgression &operator=(const TutorialProgression &) = delete;
    void update(TutorialEvent event, TutorialObservation observation = {});
    const TutorialSnapshot &snapshot() const { return _snapshot; }
    const std::string &provider() const { return _instance->provider(); }
    bool checkActive();

private:
    struct Facts;
    Facts capture(const TutorialObservation &observation) const;
    void advance(std::string_view event, TutorialObservation observation, bool starting = false);
    void stage(std::optional<TutorialLesson> lesson);
    const ContentSet &_content;
    const GameSession &_session;
    std::string _locale;
    std::uint64_t _sessionRevision;
    ScriptCancellation _cancellation;
    std::unique_ptr<BehaviorInstance> _instance;
    TutorialSnapshot _snapshot;
    std::optional<TutorialLesson> _pending;
    // Borrowed from advance's stack only while Lua is invoking.
    const Facts *_facts = nullptr;
    bool _invoking = false, _emitted = false, _failed = false;
};
} // namespace HackerElite
