// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/mission_contact.h"
#include "game/game_session.h"
#include "game/session_random.h"
#include "debug/log.h"
#include <algorithm>
#include <array>

namespace HackerElite {
namespace {
void require(bool value, const char *why) { if (!value) throw std::runtime_error(why); }
std::int32_t integer(const ScriptValue &value) {
    const auto number = std::get<std::int64_t>(value);
    require(number >= INT32_MIN && number <= INT32_MAX, "Contact integer is out of range");
    return static_cast<std::int32_t>(number);
}
const std::string &string(const ScriptValue &value) { return std::get<std::string>(value); }
constexpr std::array<std::string_view,8> questions{
    "money-reason", "target", "security", "more-money", "half-upfront", "all-upfront", "agree", "refuse"};
constexpr std::array<std::string_view,9> outcomes{
    "eligible","criminal-refusal","insufficient-rating","answered","agreed","refused","unavailable","unsupported","denied"};
MissionContactOutcome outcome(const ScriptValue &value) {
    const auto found = std::ranges::find(outcomes,string(value));
    require(found != outcomes.end(), "Unknown Contact outcome");
    return static_cast<MissionContactOutcome>(found-outcomes.begin());
}
}
std::string_view missionQuestionName(MissionContactQuestion question) {
    return questions.at(static_cast<std::size_t>(question));
}
MissionContactQuestion missionQuestion(std::string_view name) {
    const auto found = std::ranges::find(questions, name);
    require(found != questions.end(), "Unknown Contact question");
    return static_cast<MissionContactQuestion>(found - questions.begin());
}
std::string_view missionContactName(MissionContactOutcome value) {
    return outcomes.at(static_cast<std::size_t>(value));
}
MissionContactRule::MissionContactRule(const ContentSet &content, ScriptCancellation cancellation)
    : _content(&content), _cancellation(std::move(cancellation)) {
    const auto selected = content.behavior(missionContactTarget);
    const auto &exports = selected.declaration.exports;
    const auto matches = [&](const char *name, std::vector<ScriptKind> arguments) {
        const auto found = exports.find(name);
        return found != exports.end() && found->second.arguments == arguments && found->second.result == ScriptKind::String;
    };
    require(selected.requirements.contains("mission-contact-v2") && !selected.declaration.stateSchema && exports.size() == 2 &&
                matches("eligible", {ScriptKind::Integer,ScriptKind::Integer,ScriptKind::Boolean,ScriptKind::String,
                    ScriptKind::Integer,ScriptKind::String}) &&
                matches("question", {ScriptKind::String}), "Invalid mission-contact-v2 provider");
}
bool MissionContactRule::checkActive() {
    if (_cancellation && _cancellation->load()) _failed = true;
    return !_failed;
}
MissionContactOutcome MissionContactRule::eligible(unsigned rank, std::int32_t minimum,
                                                  const std::optional<std::string> &convictions,
                                                  std::uint32_t type, std::string_view hacker) {
    require(checkActive() && rank <= 65535 && minimum >= 0 && minimum <= 65535, "Invalid or inactive Contact eligibility");
    try {
        auto instance = _content->activate(missionContactTarget, {}, _cancellation);
        const std::array<ScriptValue,6> args{std::int64_t(rank),std::int64_t(minimum),convictions.has_value(),
                                           convictions.value_or(""),std::int64_t(type),std::string(hacker)};
        const auto result = outcome(instance->invoke("eligible",args,_cancellation));
        require(checkActive() && (result == MissionContactOutcome::Eligible || result == MissionContactOutcome::CriminalRefusal ||
                    result == MissionContactOutcome::InsufficientRating || result == MissionContactOutcome::Unsupported ||
                    result == MissionContactOutcome::Denied), "Invalid Contact eligibility outcome");
        HE_DEBUG(2, Debug::Component::Mission,
                 "Contact eligibility evaluated candidate provider=%s outcome=%s rank=%u minimum=%d history-known=%u history-has-newline=%u",
                 instance->provider().c_str(), missionContactName(result).data(), rank, minimum, unsigned(convictions.has_value()),
                 unsigned(convictions && convictions->find('\n') != std::string::npos));
        return result;
    } catch (...) {
        HE_DEBUG(1, Debug::Component::Mission, "Contact eligibility evaluation failed candidate provider=%s",
                 _content->behavior(missionContactTarget).provider.c_str());
        _failed = true; throw;
    }
}
MissionContactResult MissionContactRule::question(MissionContactQuestion question, const MissionContactInput &input) {
    const auto index = static_cast<std::size_t>(question);
    require(checkActive() && index < questions.size() && input.rank <= 65535, "Invalid or inactive Contact question");
    try {
        constexpr std::size_t maxReplies = 2;
        MissionContactResult result{MissionContactOutcome::Unsupported, {}, {}, {}, {}, input.randomSeed};
        result.replies.reserve(maxReplies);
        SessionRandom random(input.randomSeed);
        bool invoking = false;
        const auto active = [&] { require(checkActive() && invoking, "Contact hosts require an active question"); };
        const auto text = [&](const std::string &key) { return SessionText{std::string(missionContactTarget),key,{}}; };
        const auto addReply = [&](SessionText reply) {
            active(); require(result.replies.size() < maxReplies, "Contact reply limit exceeded");
            result.replies.push_back(std::move(reply));
        };
        const auto argument = [&](std::span<const ScriptValue> a) -> SessionText & {
            active(); require(!result.replies.empty(), "Contact argument requires a reply");
            auto &reply = result.replies.back();
            const auto &name = string(a[0]);
            require(reply.behavior == missionContactTarget && !name.empty() && name.size() <= 64 &&
                        reply.arguments.size() + reply.references.size() < 64 &&
                        !reply.arguments.contains(name) && !reply.references.contains(name), "Invalid Contact reply argument");
            return reply;
        };
        const auto &mission = input.offer.mission;
        auto instance = _content->activate(missionContactTarget, {
            {"mission_integer",{ScriptKind::String},ScriptKind::Integer,[&](std::span<const ScriptValue> a)->ScriptValue {
                active(); const auto &field = string(a[0]);
                if (field == "rank") return std::int64_t(input.rank);
                if (field == "minimum") return std::int64_t(input.offer.minimumRating);
                if (field == "acceptance") return std::int64_t(input.offer.acceptRating);
                if (field == "difficulty") return std::int64_t(mission.difficulty);
                if (field == "payment") return std::int64_t(mission.payment);
                if (field == "status") return std::int64_t(mission.paymentStatus);
                if (field == "original-payment") return std::int64_t(input.originalPayment);
                if (field == "original-status") return std::int64_t(input.originalStatus);
                require(field == "maximum" && mission.contactTerms.has_value(), "Unknown Contact integer or missing terms");
                return std::int64_t(mission.contactTerms->maximumPayment);
            }},
            {"mission_flag",{ScriptKind::String},ScriptKind::Boolean,[&](std::span<const ScriptValue> a)->ScriptValue {
                active(); const auto &field = string(a[0]);
                if (field == "money-requested") return input.progress.moneyRequested;
                require(field == "upfront-requested", "Unknown Contact flag"); return input.progress.upfrontRequested;
            }},
            {"random",{ScriptKind::Integer,ScriptKind::Integer},ScriptKind::Integer,
                [&](std::span<const ScriptValue> a)->ScriptValue {
                    active();
                    const auto lower = integer(a[0]), upper = integer(a[1]);
                    const auto value = random.draw(lower,upper);
                    HE_DEBUG(3, Debug::Component::Mission, "Contact random candidate id=%u question=%s lower=%d upper=%d value=%d",
                             mission.id, questions[index].data(), lower, upper, value);
                    return std::int64_t(value);
                }},
            {"terms",{ScriptKind::Integer,ScriptKind::Integer,ScriptKind::Boolean,ScriptKind::Boolean},ScriptKind::Nil,
                [&](std::span<const ScriptValue> a)->ScriptValue {
                    active(); require(!result.terms, "Duplicate Contact terms");
                    const auto status = integer(a[1]); require(status >= 0 && status <= 2, "Invalid Contact payment status");
                    result.terms = MissionContactTerms{integer(a[0]),status,{std::get<bool>(a[2]),std::get<bool>(a[3])}}; return {};
                }},
            {"pay",{ScriptKind::Integer,ScriptKind::String},ScriptKind::Nil,[&](std::span<const ScriptValue> a)->ScriptValue {
                active(); require(question == MissionContactQuestion::Agree && !result.upfront, "Invalid or duplicate Contact payment");
                result.upfront = integer(a[0]); result.paymentDescription = text(string(a[1])); return {};
            }},
            {"answer",{ScriptKind::String},ScriptKind::Boolean,[&](std::span<const ScriptValue> a)->ScriptValue {
                active(); require(mission.contactTerms.has_value(), "Missing Contact information facts");
                const auto &terms = *mission.contactTerms; const auto &field = string(a[0]);
                const auto *value = field == "money" ? &terms.moneyReason : field == "target" ? &terms.targetInformation :
                                    field == "security" ? &terms.securityInformation : nullptr;
                require(value != nullptr, "Unknown Contact information field");
                if (*value) addReply(**value);
                return value->has_value();
            }},
            {"reply",{ScriptKind::String},ScriptKind::Nil,[&](std::span<const ScriptValue> a)->ScriptValue {
                addReply(text(string(a[0]))); return {};
            }},
            {"reply_integer",{ScriptKind::String,ScriptKind::Integer},ScriptKind::Nil,[&](std::span<const ScriptValue> a)->ScriptValue {
                argument(a).arguments.emplace(string(a[0]),std::get<std::int64_t>(a[1])); return {};
            }},
            {"reply_text",{ScriptKind::String,ScriptKind::String},ScriptKind::Nil,[&](std::span<const ScriptValue> a)->ScriptValue {
                argument(a).arguments.emplace(string(a[0]),string(a[1])); return {};
            }},
            {"reply_reference",{ScriptKind::String,ScriptKind::String},ScriptKind::Nil,[&](std::span<const ScriptValue> a)->ScriptValue {
                argument(a).references.emplace(string(a[0]),text(string(a[1]))); return {};
            }}}, _cancellation);
        HE_DEBUG(2, Debug::Component::Mission,
                 "Contact question candidate id=%u question=%s provider=%s rank=%u minimum=%d acceptance=%d difficulty=%u "
                 "payment=%d status=%d original-payment=%d original-status=%d terms-known=%u maximum=%d money-requested=%u upfront-requested=%u",
                 mission.id, questions[index].data(), instance->provider().c_str(), input.rank, input.offer.minimumRating,
                 input.offer.acceptRating, mission.difficulty, mission.payment, mission.paymentStatus,
                 input.originalPayment, input.originalStatus, unsigned(mission.contactTerms.has_value()),
                 mission.contactTerms ? mission.contactTerms->maximumPayment : 0,
                 unsigned(input.progress.moneyRequested), unsigned(input.progress.upfrontRequested));
        invoking = true;
        const std::array<ScriptValue,1> args{std::string(questions[index])};
        result.outcome = outcome(instance->invoke("question",args,_cancellation));
        invoking = false;
        const auto agreed = result.outcome == MissionContactOutcome::Agreed;
        const auto refused = result.outcome == MissionContactOutcome::Refused;
        require(checkActive() && ((question == MissionContactQuestion::Refuse && refused) ||
                (question == MissionContactQuestion::Agree && (agreed || result.outcome == MissionContactOutcome::Denied ||
                                                              result.outcome == MissionContactOutcome::Unsupported)) ||
                (question != MissionContactQuestion::Refuse && question != MissionContactQuestion::Agree &&
                    (result.outcome == MissionContactOutcome::Answered || result.outcome == MissionContactOutcome::Unsupported ||
                     result.outcome == MissionContactOutcome::Denied))), "Contact outcome does not match the question");
        require(agreed || !result.upfront, "Unagreed Contact requested payment");
        require((result.outcome != MissionContactOutcome::Denied && result.outcome != MissionContactOutcome::Unsupported) ||
                    (!result.terms && random.state() == input.randomSeed), "Rejected Contact requested effects");
        for (const auto &reply : result.replies) (void)formatSessionText(*_content,"en",reply);
        if (result.upfront) (void)formatSessionText(*_content,"en",result.paymentDescription);
        result.randomSeed = random.state();
        HE_DEBUG(2, Debug::Component::Mission,
                 "Contact question evaluated candidate id=%u question=%s outcome=%s terms-provided=%u payment=%d status=%d "
                 "money-requested=%u upfront-requested=%u upfront-known=%u upfront=%d replies=%zu",
                 mission.id, questions[index].data(), missionContactName(result.outcome).data(), unsigned(result.terms.has_value()),
                 result.terms ? result.terms->payment : mission.payment,
                 result.terms ? result.terms->status : mission.paymentStatus,
                 unsigned(result.terms ? result.terms->progress.moneyRequested : input.progress.moneyRequested),
                 unsigned(result.terms ? result.terms->progress.upfrontRequested : input.progress.upfrontRequested),
                 unsigned(result.upfront.has_value()), result.upfront.value_or(0), result.replies.size());
        for (const auto &reply : result.replies)
            HE_DEBUG(2, Debug::Component::Mission, "Contact reply candidate id=%u behavior=%s key=%s",
                     mission.id, reply.behavior.c_str(), reply.key.c_str());
        return result;
    } catch (...) {
        HE_DEBUG(1, Debug::Component::Mission, "Contact question evaluation failed candidate id=%u question=%s provider=%s",
                 input.offer.mission.id, questions[index].data(), _content->behavior(missionContactTarget).provider.c_str());
        _failed = true; throw;
    }
}

struct SessionContactChange::Data {
    GameSession *session;
    const ContentSet *content;
    std::uint64_t revision, access, conversation;
    SessionState before;
    std::optional<SessionState> after;
    MissionContactResult result;
    bool start;
    std::optional<MissionContactQuestion> question;
    std::unique_ptr<MissionContactState> opening;
};
SessionContactChange::SessionContactChange(std::unique_ptr<Data> data) : _data(std::move(data)) {}
SessionContactChange::SessionContactChange(SessionContactChange &&) noexcept = default;
SessionContactChange::~SessionContactChange() = default;
const SessionState &SessionContactChange::state() const {
    if (!_data) throw std::logic_error("Consumed Contact change");
    return _data->after ? *_data->after : _data->before;
}
MissionContactOutcome SessionContactChange::outcome() const { if (!_data) throw std::logic_error("Consumed Contact change"); return _data->result.outcome; }
const std::vector<SessionText> &SessionContactChange::replies() const { if (!_data) throw std::logic_error("Consumed Contact change"); return _data->result.replies; }
bool GameSession::contactAccess(const ContentSet &content) {
    return _state && _state->bootComplete && usesGameplay(content) && _state->connected && _state->route.size() >= 2 &&
        _state->isInternalServices(_state->route.back()) && permitsRemote(RemoteOperation::ListMissions);
}
SessionContactChange GameSession::prepareMissionContact(std::uint32_t id, const ContentSet &content,
                                                       ScriptCancellation cancellation) {
    require(contactAccess(content) && !_missionContact && _contactEpoch != UINT64_MAX && _state->missionBoard,
            "Contact requires current Internal Services access and no active conversation");
    const auto &offers = _state->missionBoard->offers;
    const auto found = std::ranges::find(offers,id,[](const auto &offer) { return offer.mission.id; });
    require(found != offers.end(), "Contact offer is no longer available");
    auto rule = std::make_unique<MissionContactRule>(content,std::move(cancellation));
    const char *unsupported = found->mission.data == "ALL" && found->mission.type != 2 && found->mission.type != 5 && found->mission.type != 10 &&
                              !found->mission.allFileTheft ? "all-files" :
                              found->mission.type == 20 ? "fine" : nullptr;
    auto eligibility = unsupported ? MissionContactOutcome::Unsupported :
                       rule->eligible(_state->uplinkRating,found->minimumRating,_state->playerCriminalHistory(),
                           found->mission.type,found->mission.traceHacker.value_or(""));
    const auto missingTerms = eligibility == MissionContactOutcome::Eligible && !found->mission.contactTerms;
    if (missingTerms)
        eligibility = MissionContactOutcome::Unsupported;
    HE_DEBUG(2, Debug::Component::Mission, "Contact opening evaluated candidate id=%u outcome=%s reason=%s",
             id, missionContactName(eligibility).data(), unsupported ? unsupported :
             missingTerms ? "missing-terms" : "selected-policy");
    auto opening = std::make_unique<MissionContactState>(MissionContactState{&content,_revision,_accessEpoch,id,
        found->mission.payment,found->mission.paymentStatus,eligibility,{},std::move(rule)});
    return SessionContactChange(std::make_unique<SessionContactChange::Data>(SessionContactChange::Data{
        this,&content,_revision,_accessEpoch,_contactEpoch,*_state,{},
        {eligibility,{},{},{},{},_state->randomSeed},true,{},std::move(opening)}));
}
SessionContactChange GameSession::prepareMissionContactQuestion(MissionContactQuestion question) {
    require(static_cast<std::size_t>(question) < questions.size(), "Unknown Contact question");
    require(_missionContact != nullptr, "No active Contact conversation");
    const auto *content = _missionContact->content;
    require(contactAccess(*content) && _missionContact && _contactEpoch != UINT64_MAX &&
                _missionContact->revision == _revision && _missionContact->access == _accessEpoch &&
                _missionContact->rule->checkActive() && _state->missionBoard, "Contact conversation is inactive or unauthorized");
    auto &contact = *_missionContact;
    require(question == MissionContactQuestion::Refuse || contact.eligibility == MissionContactOutcome::Eligible,
            "Contact eligibility permits refusal only");
    auto before = *_state;
    const auto &offers = before.missionBoard->offers;
    const auto found = std::ranges::find(offers,contact.id,[](const auto &offer) { return offer.mission.id; });
    MissionContactResult result{question == MissionContactQuestion::Refuse ? MissionContactOutcome::Refused :
        MissionContactOutcome::Unavailable,{},{},{},{},_state->randomSeed};
    if (found != offers.end())
        result = contact.rule->question(question,{*found,before.uplinkRating,before.randomSeed,
            contact.originalPayment,contact.originalStatus,contact.progress});

    const bool agreed = result.outcome == MissionContactOutcome::Agreed;
    std::optional<SessionState> after;
    if (agreed || result.terms || result.randomSeed != before.randomSeed) {
        after.emplace(before);
        after->randomSeed = result.randomSeed;
        if (result.terms) {
            auto &mission = after->missionBoard->offers[found - offers.begin()].mission;
            mission.payment = result.terms->payment;
            mission.paymentStatus = result.terms->status;
        }
        if (agreed) {
            assignMissionOffer(*content,*after,contact.id,result.upfront,result.paymentDescription,contact.rule->cancellation());
            // An assignment may add save data through grants, payment and fines.
            (void)encodeSessionRecord(*after,*content);
        } else after->validate(*content);
    }
    return SessionContactChange(std::make_unique<SessionContactChange::Data>(SessionContactChange::Data{
        this,content,_revision,_accessEpoch,_contactEpoch,std::move(before),std::move(after),
        std::move(result),false,question,{}}));
}
void GameSession::commitMissionContact(SessionContactChange &change) {
    const auto publication = [](bool valid, const char *reason) {
        if (!valid) HE_DEBUG(1, Debug::Component::Mission, "Contact publication rejected reason=%s", reason);
        require(valid,reason);
    };
    publication(change._data && change._data->session == this && change._data->revision == _revision &&
                change._data->access == _accessEpoch && change._data->conversation == _contactEpoch &&
                _contactEpoch != UINT64_MAX && contactAccess(*change._data->content), "Stale or unauthorized Contact change");
    auto &data = *change._data;
    publication(data.conversation == _contactEpoch && (data.start ? (!_missionContact && data.opening->rule->checkActive()) :
                (_missionContact && _missionContact->rule->checkActive())), "Contact conversation changed");
    publication(data.before.sameWorld(*_state), "World changed after Contact preparation");
    const auto id = data.start ? data.opening->id : _missionContact->id;
    const auto balance = _state->account.balance;
    if (data.start) {
        if (data.result.outcome == MissionContactOutcome::Eligible || data.result.outcome == MissionContactOutcome::CriminalRefusal)
            _missionContact = std::move(data.opening);
    } else {
        if (data.after) {
            // Preserve FileBank addresses borrowed by live tools and views.
            auto &after = *data.after;
            _state->missions.swap(after.missions);
            _state->missionBoard.swap(after.missionBoard);
            _state->links.swap(after.links);
            _state->codes.swap(after.codes);
            using std::swap;
            static_assert(std::is_nothrow_swappable_v<SessionAccount> &&
                          std::is_nothrow_swappable_v<std::optional<SessionMissionBoard>>);
            swap(_state->account,after.account);
            _state->randomSeed = after.randomSeed;
            for (std::size_t i = 0; i < _state->hosts.size(); ++i) _state->hosts[i].display = after.hosts[i].display;
        }
        if (data.result.terms) _missionContact->progress = data.result.terms->progress;
        if (data.result.outcome == MissionContactOutcome::Agreed || data.result.outcome == MissionContactOutcome::Refused)
            _missionContact.reset();
    }
    ++_contactEpoch;
    HE_DEBUG(1, Debug::Component::Mission,
             "Contact published id=%u action=%s outcome=%s conversation-active=%u assigned=%zu offers=%zu balance-change=%lld",
             id, data.start ? "start" : missionQuestionName(*data.question).data(), missionContactName(data.result.outcome).data(),
             unsigned(_missionContact != nullptr), _state->missions.size(), _state->missionBoard->offers.size(),
             static_cast<long long>(_state->account.balance) - balance);
    change._data.reset();
}
void GameSession::interruptMissionContact() noexcept {
    if (_missionContact)
        HE_DEBUG(1, Debug::Component::Mission, "Contact interrupted id=%u terms-preserved=1", _missionContact->id);
    _missionContact.reset();
    if (_contactEpoch != UINT64_MAX) ++_contactEpoch;
}
std::optional<std::uint32_t> GameSession::missionContactId() const noexcept {
    return _missionContact ? std::optional(_missionContact->id) : std::nullopt;
}
} // namespace HackerElite
