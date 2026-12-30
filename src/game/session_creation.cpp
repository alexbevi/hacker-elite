// SPDX-License-Identifier: GPL-3.0-or-later

#include "game/session_creation.h"
#include "game/opening_steps.h"
#include "game/mission_board.h"
#include "game/mission_contact_facts.h"
#include "content/content_set.h"
#include "game/access_codes.h"
#include "game/session_files.h"
#include "game/session_mail.h"
#include "game/gateway_locations.h"
#include "game/session_start_date.h"
#include "resources/resources.h"
#include "game/bank_loan_interest.h"
#include "game/initialized_computers.h"
#include "game/world_population.h"
#include <nlohmann/json.hpp>
#include <algorithm>
#include <array>
#include <cmath>
#include <functional>
#include <iterator>
#include <limits>
#include <random>
#include <set>
#include <stdexcept>

namespace HackerElite {
namespace {
constexpr auto behavior = "hacker-elite:session.initialize";
enum class Phase { None, Initialize, Deliver };
std::int64_t number(const ScriptValue &value) { return std::get<std::int64_t>(value); }
const std::string &string(const ScriptValue &value) { return std::get<std::string>(value); }
std::int32_t integer(const ScriptValue &value) {
    const auto result = number(value);
    if (result < std::numeric_limits<std::int32_t>::min() || result > std::numeric_limits<std::int32_t>::max())
        throw std::runtime_error("Session argument exceeds signed 32-bit range");
    return static_cast<std::int32_t>(result);
}
std::uint32_t positive(const ScriptValue &value, std::uint32_t maximum, bool zero = false) {
    const auto result = number(value);
    if (result < (zero ? 0 : 1) || result > maximum) throw std::runtime_error("Session argument is outside its allowed range");
    return static_cast<std::uint32_t>(result);
}
template<class T> void append(std::vector<T> &values, T value, std::size_t limit = 256) {
    if (values.size() >= limit) throw std::runtime_error("Session collection limit exceeded");
    values.push_back(std::move(value));
}
template<class T> T &byId(std::vector<T> &values, std::int64_t id) {
    const auto found = std::find_if(values.begin(), values.end(), [&](const auto &value) { return value.id == id; });
    if (found == values.end()) throw std::runtime_error("Unknown session content ID");
    return *found;
}

SessionText makeText(const ScriptValue &value) { return {behavior, string(value), {}}; }

bool defersOpeningDelivery(const ContentSet &content) {
    return content.behavior(behavior).requirements.contains("opening-delivery-v1");
}
bool defersOpeningRegistration(const ContentSet &content) {
    return defersOpeningDelivery(content) && std::ranges::all_of(
        std::array{std::string_view(behavior), initializedComputersTarget, worldPopulationTarget,
         criminalWorldTarget, financialWorldTarget}, [&](auto target) {
            return content.behavior(target).requirements.contains(openingRegistrationFeature);
        });
}

std::vector<ScriptHostFunction> deliveryHosts(const SessionState &state, std::vector<SessionMessage> &messages,
                                             std::vector<SessionMission> &missions, std::function<void()> check) {
    return {
        {"world_date",{},ScriptKind::Integer,[&, check](std::span<const ScriptValue>)->ScriptValue {check();return std::int64_t(state.date);}},
        {"message",{ScriptKind::Integer,ScriptKind::String,ScriptKind::String,ScriptKind::String,ScriptKind::String},ScriptKind::Nil,[&, check](std::span<const ScriptValue> a)->ScriptValue {
            check();append(messages,SessionMessage{positive(a[0],4294967295u),state.date,string(a[1]),makeText(a[2]),makeText(a[3]),makeText(a[4]),{}, {}});return {};
        }},
        {"message_link",{ScriptKind::Integer,ScriptKind::String,ScriptKind::Boolean},ScriptKind::Nil,[&, check](std::span<const ScriptValue> a)->ScriptValue {
            check();auto &message=byId(messages,number(a[0]));append(message.links,string(a[1]));
            if(std::get<bool>(a[2])) {
                const auto found=std::find_if(state.codes.begin(),state.codes.end(),[&](const auto &code){return !code.lanNode && code.address==string(a[1]);});
                if(found==state.codes.end())throw std::runtime_error("Message attachment requires known credentials");
                append(message.codes,*found);
            }
            return {};
        }},
        {"mission",{ScriptKind::Integer,ScriptKind::Integer,ScriptKind::Integer,ScriptKind::Integer,ScriptKind::String,ScriptKind::String,ScriptKind::String,ScriptKind::String,ScriptKind::String,ScriptKind::String,ScriptKind::String},ScriptKind::Nil,
            [&, check](std::span<const ScriptValue> a)->ScriptValue {
                check();
                const auto kind=positive(a[1],4);
                if(kind!=1 && kind!=2 && kind!=4)throw std::runtime_error("Unsupported initial mission type");
                SessionText details{behavior,string(a[7]),{{"contact",string(a[5])}}};
                if(kind!=4)details.arguments.emplace("target_file",string(a[10]));
                append(missions,SessionMission{positive(a[0],4294967295u),kind,positive(a[2],65535,true),integer(a[3]),
                    makeText(a[4]),makeText(a[6]),std::move(details),string(a[5]),string(a[8]),string(a[9]),string(a[10]),{}});return {};
            }},
        {"mission_record",{ScriptKind::Integer,ScriptKind::String,ScriptKind::String,ScriptKind::String,ScriptKind::String},ScriptKind::Nil,
            [&, check](std::span<const ScriptValue> a)->ScriptValue {
                check();auto &mission=byId(missions,number(a[0]));
                if(mission.type!=4 || mission.recordChange)throw std::runtime_error("Invalid or duplicate initial record objective");
                mission.recordChange=SessionRecordChange{string(a[1]),string(a[2]),string(a[3]),string(a[4])};return {};
            }},
        {"mission_detail_text",{ScriptKind::Integer,ScriptKind::String,ScriptKind::String},ScriptKind::Nil,
            [&, check](std::span<const ScriptValue> a)->ScriptValue {
                check();auto &details=byId(missions,number(a[0])).details;const auto &key=string(a[1]);
                if(key.empty() || key.size()>64 || details.arguments.size()+details.references.size()>=64 ||
                    details.arguments.contains(key) || details.references.contains(key))throw std::runtime_error("Invalid or duplicate mission detail argument");
                details.arguments.emplace(key,string(a[2]));return {};
            }},
        {"mission_contact",{ScriptKind::Integer,ScriptKind::Integer,ScriptKind::String,ScriptKind::String,ScriptKind::String},ScriptKind::Nil,
            [&, check](std::span<const ScriptValue> a)->ScriptValue {
                check();auto &mission=byId(missions,number(a[0]));
                if(mission.contactTerms)throw std::runtime_error("Initial Contact terms were already declared");
                const auto answer=[&](const ScriptValue &value)->std::optional<SessionText> {
                    return string(value).empty()?std::nullopt:std::optional(makeText(value));
                };
                mission.contactTerms=SessionMissionContact{integer(a[1]),answer(a[2]),answer(a[3]),answer(a[4])};return {};
            }},
        {"mission_link",{ScriptKind::Integer,ScriptKind::String},ScriptKind::Nil,[&, check](std::span<const ScriptValue> a)->ScriptValue {
            check();append(byId(missions,number(a[0])).links,string(a[1]));return {};
        }}
    };
}
}

void validateSessionInitializer(const ContentSet &content) {
    const auto selected = content.behavior(behavior);
    if (!selected.requirements.contains("session-initialize-v6") || selected.declaration.stateSchema ||
        selected.declaration.exports.size() != 5)
        throw std::runtime_error("Session initialization provider requires session-initialize-v6 and "
                                 "initialize/deliver/initialize_files/message_sender/computer_name exports");
    for (const auto name : {"initialize", "deliver", "initialize_files"}) {
        const auto found = selected.declaration.exports.find(name);
        if (found == selected.declaration.exports.end() || !found->second.arguments.empty() ||
            found->second.result != ScriptKind::Nil)
            throw std::runtime_error(
                "Session initialization exports must be initialize/deliver/initialize_files() -> nil");
    }
    const auto sender = selected.declaration.exports.find("message_sender");
    if (sender == selected.declaration.exports.end() || sender->second.result != ScriptKind::String ||
        sender->second.arguments != std::vector{ScriptKind::Integer, ScriptKind::String, ScriptKind::String})
        throw std::runtime_error("Message sender query must be message_sender(integer,string,string) -> string");
    const auto computer = selected.declaration.exports.find("computer_name");
    if (computer == selected.declaration.exports.end() || computer->second.result != ScriptKind::String ||
        computer->second.arguments != std::vector{ScriptKind::String})
        throw std::runtime_error("Computer name query must be computer_name(string) -> string");
}
std::string queryComputerName(const ContentSet &content, const SessionText &name, ScriptCancellation cancellation) {
    if (cancellation && cancellation->load()) throw std::runtime_error("Computer name query cancelled");
    if (name.behavior != behavior || !name.arguments.empty() || !name.references.empty())
        throw std::runtime_error("Computer name query requires an initializer-owned static reference");
    // Authorize the key without using a translated caption as computer data.
    (void)content.lookup(behavior, "en", name.key);
    validateSessionInitializer(content);
    auto instance = content.activate(behavior, {}, cancellation);
    const std::array<ScriptValue, 1> arguments{name.key};
    auto result = std::get<std::string>(instance->invoke("computer_name", arguments, cancellation));
    if (result.size() > 63 || result.find('\0') != result.npos)
        throw std::runtime_error("Computer name must contain at most 63 UTF-8 bytes without NUL");
    (void)nlohmann::json(result).dump();
    return result;
}
std::string queryMessageSender(const ContentSet &content, const SessionMessage &message,
                               ScriptCancellation cancellation) {
    if (!message.sender.empty()) return message.sender;
    if (message.from.behavior != behavior || message.subject.behavior != behavior) return {};
    validateSessionInitializer(content);
    auto instance = content.activate(behavior, {}, cancellation);
    const std::array<ScriptValue, 3> arguments{std::int64_t(message.id), message.from.key, message.subject.key};
    return std::get<std::string>(instance->invoke("message_sender", arguments, cancellation));
}
SessionState prepareMessageSenders(const ContentSet &content, const SessionState &state,
                                   ScriptCancellation cancellation) {
    const auto stopped = [&] {
        if (cancellation && cancellation->load()) throw std::runtime_error("Message sender preparation cancelled");
    };
    stopped();
    state.validate(content);
    auto result = state;
    std::unique_ptr<BehaviorInstance> instance;
    for (auto &message : result.messages) {
        if (!message.sender.empty() || message.from.behavior != behavior || message.subject.behavior != behavior)
            continue;
        if (!instance) {
            validateSessionInitializer(content);
            instance = content.activate(behavior, {}, cancellation);
        }
        const std::array<ScriptValue, 3> arguments{std::int64_t(message.id), message.from.key, message.subject.key};
        message.sender = std::get<std::string>(instance->invoke("message_sender", arguments, cancellation));
    }
    stopped();
    result.validate(content);
    return result;
}
SessionRandom acquireSessionRandom() {
    return SessionRandom::fromLinuxSeed(static_cast<std::uint32_t>(std::random_device{}()));
}
Image loadSessionMask(const ContentSet &content, const Resources &resources, bool defcon,
                      ScriptCancellation cancellation) {
    return loadSessionMask(content, resources.reader(), defcon, std::move(cancellation));
}
Image loadSessionMask(const ContentSet &content, const Resources::Reader &resources, bool defcon,
                      ScriptCancellation cancellation) {
    using enum ScriptKind;
    constexpr auto target = "hacker-elite:world.placement-mask";
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    const auto select = exports.find("select");
    if (!selected.requirements.contains("world-placement-mask-v1") || selected.declaration.stateSchema ||
        exports.size() != 1 || select == exports.end() || select->second.result != String ||
        !std::ranges::equal(select->second.arguments, std::array{Boolean}))
        throw std::runtime_error("Invalid world placement mask contract");

    const auto rule = content.activate(target, {}, cancellation);
    const std::array<ScriptValue, 1> facts{defcon};
    const auto key = std::get<std::string>(rule->invoke("select", facts, cancellation));
    if (key.empty() || key.size() > 127)
        throw std::runtime_error("Invalid world placement mask resource key");

    const auto reverseRows = [](Image &mask) {
        const auto stride = std::size_t(mask.width) * 4;
        for (std::size_t row = 0; row < mask.height / 2; ++row) {
            auto first = mask.rgba.begin() + row * stride;
            auto last = mask.rgba.begin() + (mask.height - 1 - row) * stride;
            std::swap_ranges(first, first + stride, last);
        }
    };
    // The native filter scales bottom-up rows before converting to map coordinates.
    auto mask = decodeTiff(resources.read(key), key);
    reverseRows(mask);
    auto scaled = mask.scaled(594, 315);
    reverseRows(scaled);
    return scaled;
}

static SessionState finalizeSessionCandidate(const ContentSet &content, SessionState state, bool prepareFiles,
                                             bool prepareContacts, const ScriptCancellation &cancellation) {
    using enum ScriptKind;
    constexpr auto target = "hacker-elite:session.candidate-finalization";
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    const auto finalize = exports.find("finalize");
    if (!selected.requirements.contains("session-finalization-v1") || selected.declaration.stateSchema ||
        exports.size() != 1 || finalize == exports.end() || finalize->second.result != Nil ||
        !std::ranges::equal(finalize->second.arguments, std::array{Boolean, Boolean}))
        throw std::runtime_error("Invalid session candidate finalization contract");

    constexpr unsigned files = 1u << 0, mail = 1u << 1, board = 1u << 2, interest = 1u << 3, contacts = 1u << 4;
    const unsigned required = mail | board | interest | (prepareFiles ? files : 0) | (prepareContacts ? contacts : 0);
    OpeningSteps steps("Session candidate finalization", required, cancellation);
    auto rule = content.activate(target, {
        steps.bind("prepare_files", files, 0, [&] { state = prepareRemoteFiles(content, state, cancellation); }),
        steps.bind("prepare_mail", mail, 0, [&] { state = prepareMailState(content, state, cancellation); }),
        steps.bind("prepare_board", board, 0, [&] { state = prepareMissionBoard(content, state, cancellation); }),
        steps.bind("prepare_interest", interest, 0, [&] { state = prepareLoanInterestSchedule(content, state, cancellation); }),
        steps.bind("prepare_contacts", contacts, board, [&] {
            state = prepareMissionContactFacts(content, std::move(state), cancellation);
        }),
    }, cancellation);
    const std::array<ScriptValue, 2> args{prepareFiles, prepareContacts};
    steps.invoke(*rule, "finalize", args);
    return state;
}

static SessionState createSessionCandidate(const ContentSet &content, const OnboardingProfile &profile,
                          const Image &mask, SessionRandom random, ScriptCancellation cancellation,
                          SessionCreationFacts facts, std::optional<GameDate> openingDate) {
    const auto stopped = [&] { if (cancellation && cancellation->load()) throw std::runtime_error("Session creation cancelled"); };
    stopped();
    SessionState state;
    state.highSecurityHacks = 0;
    state.profile = profile;
    if (openingDate && defersOpeningRegistration(content)) state.pendingPlayerBank.emplace();
    if (profile.stage != OnboardingProfile::Stage::GatewayConnected ||
        (!validStandaloneOnboarding(profile) && !state.unregisteredOpening()))
        throw std::runtime_error("Session creation requires a connected standalone checkpoint");
    mask.validate();
    if (mask.width != 594 || mask.height != 315) throw std::runtime_error("Session mask must be 594 by 315");
    std::vector<WorldPoint> land;
    for (int y = 0; y < 314; ++y) {
        stopped();
        for (int x = 0; x < 593; ++x)
            if (mask.rgba[(static_cast<std::size_t>(y) * mask.width + x) * 4]) land.push_back({x,y});
    }
    if (land.empty()) throw std::runtime_error("Session mask has no host locations");
    const auto gateway = resolveGatewayLocations(content, profile.gateway.defcon, cancellation).at(profile.gateway.index);
    validateSessionInitializer(content);
    const bool orderedLocations = state.pendingPlayerBank && supportsPhasedWorldOpening(content) &&
        content.behavior(behavior).requirements.contains(orderedFixedLocationsFeature) &&
        content.behavior(initializedComputersTarget).requirements.contains(orderedFixedLocationsFeature);
    Phase phase = Phase::None;
    bool hardware = false, statistics = false, account = false;
    const auto require = [&](Phase expected) {
        stopped();
        if (phase != expected) throw std::runtime_error("Session host used in the wrong initialization phase");
    };
    std::vector<ScriptHostFunction> hosts{
        {"random", {ScriptKind::Integer,ScriptKind::Integer},ScriptKind::Integer,[&](std::span<const ScriptValue> a)->ScriptValue {
            stopped(); if (phase==Phase::None) throw std::runtime_error("Random draws require an initialization invocation");
            return std::int64_t(random.draw(integer(a[0]),integer(a[1])));
        }},
        {"land_count",{},ScriptKind::Integer,[&](std::span<const ScriptValue>)->ScriptValue { require(Phase::Initialize); return std::int64_t(land.size()); }},
        {"land_coordinate",{ScriptKind::Integer,ScriptKind::String},ScriptKind::Integer,[&](std::span<const ScriptValue> a)->ScriptValue {
            require(Phase::Initialize); const auto index=number(a[0]); const auto &axis=string(a[1]);
            if(index<0 || static_cast<std::uint64_t>(index)>=land.size() || (axis!="x" && axis!="y")) throw std::runtime_error("Invalid land coordinate request");
            return std::int64_t(axis=="x"?land[index].x:land[index].y);
        }},
        {"gateway_coordinate",{ScriptKind::String},ScriptKind::Integer,[&](std::span<const ScriptValue> a)->ScriptValue {
            require(Phase::Initialize); const auto &axis=string(a[0]);
            if(axis!="x" && axis!="y") throw std::runtime_error("Gateway coordinate axis must be x or y");
            return std::int64_t(axis=="x"?gateway.x:gateway.y);
        }},
        {"occupied",{ScriptKind::Integer,ScriptKind::Integer,ScriptKind::Integer},ScriptKind::Boolean,[&](std::span<const ScriptValue> a)->ScriptValue {
            require(Phase::Initialize); const auto x=positive(a[0],593,true),y=positive(a[1],314,true),margin=positive(a[2],594,true);
            return std::any_of(state.hosts.begin(),state.hosts.end(),[&](const auto &host) {
                return std::abs(host.location.x-static_cast<int>(x))<=static_cast<int>(margin)
                    && std::abs(host.location.y-static_cast<int>(y))<=static_cast<int>(margin);
            });
        }},
        {"has_host",{ScriptKind::String},ScriptKind::Boolean,[&](std::span<const ScriptValue> a)->ScriptValue {
            require(Phase::Initialize); return state.findHost(string(a[0]))!=nullptr;
        }},
        {"stats",std::vector<ScriptKind>(5,ScriptKind::Integer),ScriptKind::Nil,[&](std::span<const ScriptValue> a)->ScriptValue {
            require(Phase::Initialize); if(statistics) throw std::runtime_error("Player statistics were already initialized");
            state.age=positive(a[0],150,true);state.uplinkRating=positive(a[1],65535,true);
            state.neuromancerRating=positive(a[2],65535,true);state.creditRating=positive(a[3],65535,true);state.speed=positive(a[4],4,true);
            statistics=true;return {};
        }},
        {"hardware",{ScriptKind::String,ScriptKind::Integer,ScriptKind::Integer},ScriptKind::Nil,[&](std::span<const ScriptValue> a)->ScriptValue {
            require(Phase::Initialize);if(hardware) throw std::runtime_error("Gateway hardware was already initialized");
            state.gateway.definition=string(a[0]);state.gateway.modem=positive(a[1],100000);state.gateway.memory=positive(a[2],65536);state.gateway.files=FileBank(state.gateway.memory);hardware=true;return {};
        }},
        {"cpu",{ScriptKind::Integer},ScriptKind::Nil,[&](std::span<const ScriptValue> a)->ScriptValue {
            require(Phase::Initialize);append(state.gateway.cpus,positive(a[0],100000),32);return {};
        }},
        {"gateway_file",{ScriptKind::String,ScriptKind::Integer,ScriptKind::Integer,ScriptKind::Integer,
                         ScriptKind::Integer,ScriptKind::Number,ScriptKind::Integer,ScriptKind::Integer},
            ScriptKind::Nil,[&](std::span<const ScriptValue> a)->ScriptValue {
                require(Phase::Initialize);
                if (!hardware) throw std::runtime_error("File initialization requires gateway hardware");
                const auto version=std::get<double>(a[5]);
                if(!std::isfinite(version) || version<=0 || version>1000)throw std::runtime_error("Invalid file version");
                FileData file{string(a[0]), static_cast<std::int32_t>(positive(a[1],INT32_MAX,true)),
                    static_cast<std::int32_t>(positive(a[2],65536,true)),
                    static_cast<std::int32_t>(positive(a[3],INT32_MAX,true)),
                    static_cast<std::int32_t>(positive(a[4],INT32_MAX,true)), static_cast<float>(version),
                    static_cast<std::int32_t>(positive(a[6],INT32_MAX,true))};
                if (!state.gateway.files.insert(std::move(file),integer(a[7])))
                    throw std::runtime_error("Initial file cannot be placed in gateway memory");
                return {};
            }},
        {"add_host",{ScriptKind::String,ScriptKind::String,ScriptKind::String,ScriptKind::Integer,ScriptKind::Integer,ScriptKind::Boolean,ScriptKind::Integer},ScriptKind::Nil,
            [&](std::span<const ScriptValue> a)->ScriptValue {
                require(Phase::Initialize);if(state.findHost(string(a[0])))throw std::runtime_error("Duplicate host address");
                append(state.hosts,SessionHost{string(a[0]),makeText(a[1]),makeText(a[2]),
                    {static_cast<int>(positive(a[3],593,true)),static_cast<int>(positive(a[4],314,true))},positive(a[6],2,true),std::get<bool>(a[5]),{}});return {};
            }},
        {"account",{ScriptKind::String,ScriptKind::Integer,ScriptKind::Integer,ScriptKind::Integer},ScriptKind::Nil,[&](std::span<const ScriptValue> a)->ScriptValue {
            require(Phase::Initialize);
            if (account || state.pendingPlayerBank) throw std::runtime_error("Early Player account is unavailable");
            state.account={string(a[0]),static_cast<std::int32_t>(positive(a[1],2147483647,true)),integer(a[2]),static_cast<std::int32_t>(positive(a[3],2147483647,true)),{}};account=true;return {};
        }},
        {"code",{ScriptKind::String,ScriptKind::String},ScriptKind::Nil,[&](std::span<const ScriptValue> a)->ScriptValue {
            require(Phase::Initialize);const auto &role=string(a[1]);
            if(role!="agent" && role!="account")throw std::runtime_error("Credential role must be agent or account");
            if(role=="account" && (!account || state.account.bank!=string(a[0])))throw std::runtime_error("Account credentials require the current bank");
            const auto name=role=="agent"?profile.registration.name:std::to_string(state.account.number);
            append(state.codes,SessionCode{string(a[0]),userIdAccessCode(name,profile.registration.password)});return {};
        }},
        {"link",{ScriptKind::String},ScriptKind::Nil,[&](std::span<const ScriptValue> a)->ScriptValue { require(Phase::Initialize);append(state.links,string(a[0]));return {}; }}
    };
    if (orderedLocations) {
        hosts.push_back({"defer_fixed_locations", {}, ScriptKind::Boolean, [&](auto) -> ScriptValue {
            require(Phase::Initialize);
            return true;
        }});
    } else if (state.pendingPlayerBank) {
        hosts.push_back({"opening_bank", {ScriptKind::String}, ScriptKind::Nil, [&](auto args) -> ScriptValue {
            require(Phase::Initialize);
            const auto &address = string(args[0]);
            if (account || !state.findHost(address)) throw std::runtime_error("Invalid opening Player bank");
            state.account.bank = address;
            account = true;
            return {};
        }});
    }
    auto delivery = deliveryHosts(state, state.messages, state.missions, [&] { require(Phase::Deliver); });
    hosts.insert(hosts.end(), std::make_move_iterator(delivery.begin()), std::make_move_iterator(delivery.end()));
    auto instance=content.activate(behavior,std::move(hosts),cancellation);
    const auto invoke=[&](const char *name,Phase next) {
        struct Invocation {
            Phase &phase;
            Invocation(Phase &value,Phase next):phase(value){phase=next;}
            Invocation(const Invocation &)=delete;
            Invocation &operator=(const Invocation &)=delete;
            ~Invocation(){phase=Phase::None;}
        } active(phase,next);
        instance->invoke(name,{},cancellation);
    };
    invoke("initialize",Phase::Initialize);
    if (!hardware || !statistics || (!account && !orderedLocations))
        throw std::runtime_error("Session initialization omitted required player, hardware or account values");
    const auto home=state.findHost("127.0.0.1");
    if(!home || home->location!=gateway)throw std::runtime_error("Initial localhost must match the selected gateway location");
    if (orderedLocations && state.hosts.size() != 1)
        throw std::runtime_error("Ordered startup publishes remote sites during world preparation");
    if (openingDate) {
        state.date = openingDate->seconds();
    } else {
        const auto date = chooseSessionStartDate(content, random, cancellation);
        state.date = date.date.seconds();
        random = date.random;
    }
    if (!openingDate || !defersOpeningDelivery(content)) invoke("deliver", Phase::Deliver);
    stopped();
    state.randomSeed = random.state();
    state.route = {"127.0.0.1"};
    state.validate(content);
    stopped();
    return finalizeSessionCandidate(content, std::move(state), !orderedLocations,
                                    facts == SessionCreationFacts::Starter, cancellation);
}

SessionState createSession(const ContentSet &content, const OnboardingProfile &profile,
                          const Image &mask, SessionRandom random, ScriptCancellation cancellation,
                          SessionCreationFacts facts) {
    return createSessionCandidate(content, profile, mask, random, std::move(cancellation), facts, {});
}

bool supportsOpeningBeforeGatewaySelection(const ContentSet &content) {
    const auto initializer = content.behavior(behavior);
    // A replacement initializer can use the selected gateway coordinates during initialization.
    return initializer.provider == behavior && defersOpeningRegistration(content) &&
        supportsPhasedWorldOpening(content) && initializer.requirements.contains(orderedFixedLocationsFeature) &&
        content.behavior(initializedComputersTarget).requirements.contains(orderedFixedLocationsFeature) &&
        usesWorldWarmup(content);
}

NewSessionCandidate createOpeningSession(const ContentSet &content, const OnboardingProfile &profile,
                                         const Image &mask, SessionRandom random, ScriptCancellation cancellation) {
    if (!usesWorldWarmup(content, cancellation))
        return createSession(content, profile, mask, random, std::move(cancellation), SessionCreationFacts::PendingWorld);
    std::uint32_t winningCodeMask = 0;
    for (unsigned shift = 0; shift < 32; shift += 8) {
        const auto sample = static_cast<std::uint64_t>(random.draw(0, std::numeric_limits<std::int32_t>::max()));
        const auto byte = static_cast<std::uint32_t>((sample * 254) >> 31) + 1;
        winningCodeMask |= byte << shift;
    }
    const auto opening = openingWorldFacts(content, cancellation);
    auto candidate = createSessionCandidate(content, profile, mask, random, std::move(cancellation),
                                            SessionCreationFacts::PendingWorld, opening.date);
    candidate.winningCodeMask = winningCodeMask;
    return {std::move(candidate), opening.playerRank};
}

SessionState prepareOpeningDelivery(const ContentSet &content, const SessionState &state,
                                    ScriptCancellation cancellation) {
    if (!defersOpeningDelivery(content)) return state;
    if (state.generation || state.bootComplete || state.connected || !state.mail || !state.missionBoard)
        throw std::logic_error("Opening delivery requires a private new session with prepared mail and board");
    validateSessionInitializer(content);

    SessionRandom random(state.randomSeed);
    std::vector<SessionMessage> messages;
    std::vector<SessionMission> missions;
    bool invoking = false;
    const auto active = [&] {
        if (cancellation && cancellation->load())
            throw ScriptError(ScriptFailure::Cancelled, "Opening delivery cancelled");
        if (!invoking) throw std::runtime_error("Opening delivery hosts require deliver");
    };
    auto hosts = deliveryHosts(state, messages, missions, active);
    hosts.push_back({"random", {ScriptKind::Integer, ScriptKind::Integer}, ScriptKind::Integer,
        [&](auto args) -> ScriptValue {
            active();
            return std::int64_t(random.draw(integer(args[0]), integer(args[1])));
        }});
    auto instance = content.activate(behavior, std::move(hosts), cancellation);
    invoking = true;
    instance->invoke("deliver", {}, cancellation);
    active();
    invoking = false;

    auto candidate = state;
    std::set<std::uint32_t> localIds;
    for (auto &message : messages) {
        if (!localIds.emplace(message.id).second || candidate.mail->nextMessageId == UINT32_MAX)
            throw std::runtime_error("Duplicate or exhausted opening message identity");
        message.id = candidate.mail->nextMessageId++;
        if (message.to == "PLAYER") {
            for (const auto &address : message.links) candidate.rememberLink(address);
            for (const auto &code : message.codes) (void)candidate.rememberCode(code);
        }
        append(candidate.messages, std::move(message));
    }
    localIds.clear();
    for (auto &mission : missions) {
        if (!localIds.emplace(mission.id).second || candidate.missionBoard->nextMissionId > UINT32_MAX)
            throw std::runtime_error("Duplicate or exhausted opening mission identity");
        mission.id = static_cast<std::uint32_t>(candidate.missionBoard->nextMissionId++);
        grantPlayerMissionAccess(candidate, mission);
        append(candidate.missions, std::move(mission));
    }
    candidate.randomSeed = random.state();
    return prepareMissionContactFacts(content, prepareMessageSenders(content, candidate, cancellation), cancellation);
}
}
