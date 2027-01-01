// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/computer_activity.h"
#include "content/content_set.h"
#include "game/plot.h"
#include "game/session_random.h"
#include "game/session_state.h"
#include "engine/pack_rule.h"
#include <algorithm>
#include <array>
#include <limits>
#include <map>
#include <numeric>
#include <ranges>
#include <span>
#include <utility>

namespace HackerElite {
namespace {
constexpr std::string_view target = "hacker-elite:world.computer-activity";

void require(bool condition, const char *reason) {
    if (!condition) throw std::runtime_error(reason);
}

std::int32_t integer(const ScriptValue &argument) {
    const auto value = std::get<std::int64_t>(argument);
    require(value >= INT32_MIN && value <= INT32_MAX, "Computer activity integer is out of range");
    return static_cast<std::int32_t>(value);
}

bool hasFiles(const SessionHost &host) {
    return host.files && std::ranges::any_of(host.files->entries(), [](const auto &file) { return file.has_value(); });
}

template<class KeyAt>
std::string sortedKeyIndices(std::size_t count, KeyAt keyAt) {
    std::vector<std::size_t> indices(count);
    std::iota(indices.begin(), indices.end(), std::size_t{0});
    std::ranges::sort(indices, [&](std::size_t first, std::size_t second) {
        const int order = keyAt(first).compare(keyAt(second));
        return order < 0 || (order == 0 && first > second);
    });
    std::string bytes;
    bytes.reserve(2 * count);
    for (const auto index : indices) {
        const auto slot = index + 1;
        bytes.push_back(static_cast<char>(slot & 0xff));
        bytes.push_back(static_cast<char>(slot >> 8));
    }
    return bytes;
}

using namespace InfectionEffects;
constexpr unsigned untrack = 8, spread = 16, recover = 32, disconnect = 64;
constexpr unsigned legacyShutdown = stop | formatFiles | clearLogs | untrack | recover;
constexpr std::array legacyShutdownOrder{spread, stop, formatFiles, clearLogs, untrack, recover};
constexpr std::array<std::pair<std::string_view, unsigned>, 7> shutdownSteps{{
    {"spread", spread}, {"stop", stop}, {"format-files", formatFiles},
    {"clear-logs", clearLogs}, {"untrack", untrack}, {"recover", recover},
    {"disconnect", disconnect},
}};

std::vector<unsigned> shutdownSequence(std::string_view sequence, bool selectsDisconnect) {
    std::vector<unsigned> steps;
    unsigned seen = 0;
    for (const auto word : sequence | std::views::split(' ')) {
        const std::string_view name(word.begin(), word.end());
        const auto step = std::ranges::find_if(shutdownSteps, [&](const auto &step) { return step.first == name; });
        require(step != shutdownSteps.end() && (selectsDisconnect || step->second != disconnect),
                "Unknown infected shutdown step");
        const auto effect = step->second;
        require(!(seen & effect), "Duplicate infected shutdown step");
        require(effect != recover || (seen & stop), "Infected recovery requires an offline source");
        require(effect != disconnect || (seen & stop), "Infected disconnect requires an offline source");
        steps.push_back(effect);
        seen |= effect;
    }
    require(seen & stop, "Infected shutdown requires a stop step");
    return steps;
}

struct Update {
    std::size_t computer, host;
    std::optional<FileBank> files{};
    std::optional<AccessLogBank> logs{};
    bool fileRequested = false, logRequested = false, stopped = false, visited = false;
};
}

ComputerActivity::ComputerActivity() = default;
ComputerActivity::~ComputerActivity() = default;
ComputerActivity::ComputerActivity(ComputerActivity &&) noexcept = default;
ComputerActivity &ComputerActivity::operator=(ComputerActivity &&) noexcept = default;

bool supportsLiveComputerActivity(const SessionState &state) {
    return state.companyWorld && state.initializedWorld &&
        state.initializedWorld->role("127.0.0.1") == InitializedComputerRole::Gateway;
}

bool ComputerActivity::current(const SessionState &state) const {
    if (_requested || !supportsLiveComputerActivity(state) || _locationCount != state.hosts.size() ||
        _date != state.date || _infectionHistoryKnown != state.plotInfections.has_value() ||
        _observations.size() != state.companyWorld->computers.size()) return false;
    for (std::size_t i = 0; i < _observations.size(); ++i) {
        const auto &input = _observations[i];
        const auto &live = state.companyWorld->computers[i];
        if (input.name != live.name || input.address != live.address || input.running != live.running ||
            input.address != state.hosts[input.host].address || input.version != live.revelationVersion ||
            input.infectedDate != live.revelationDate ||
            input.hasFiles != hasFiles(state.hosts[input.host])) return false;
    }
    return true;
}

bool ComputerActivity::changedLogs() const {
    return _shutdownWorld || std::ranges::any_of(_changes, [](const auto &update) { return update.logs.has_value(); });
}

bool ComputerActivity::addedComputers() const {
    return _shutdownWorld && _shutdownWorld->companyWorld->computers.size() > _observations.size();
}

void ComputerActivity::apply(SessionState &state) && {
    if (_shutdownWorld) {
        if (_shutdownWorld->connected == state.connected)
            _shutdownWorld->worldNextUpdate = state.worldNextUpdate;
        state = std::move(*_shutdownWorld);
        return;
    }
    for (auto &update : _changes) {
        auto &computer = state.companyWorld->computers[update.computer];
        if (update.files) *state.hosts[update.host].files = std::move(*update.files);
        if (update.logs) *computer.logs = std::move(*update.logs);
    }
    state.randomSeed = _randomSeed;
}

ComputerActivity prepareComputerActivity(const ContentSet &content, const SessionState &state,
                                         SessionRandomState seed, ScriptCancellation cancellation,
                                         const ComputerActivityContext &context) {
    require(state.companyWorld && state.date, "Computer activity requires a dated computer world");
    const auto selected = content.behavior(target);
    const auto &exports = selected.declaration.exports;
    using enum ScriptKind;
    const bool composesFile = selected.requirements.contains("computer-activity-file-fields-v1");
    const bool composesLog = selected.requirements.contains("computer-activity-log-fields-v1");
    const bool selectsLogOrder = selected.requirements.contains("computer-activity-log-order-v1");
    const bool selectsOrder = selected.requirements.contains("computer-activity-order-v1");
    const bool readsSortedKeys = selected.requirements.contains("computer-activity-key-order-v1");
    const bool selectsDisconnect = selected.requirements.contains("computer-shutdown-order-v2");
    const bool ordersShutdown = selectsDisconnect || selected.requirements.contains("computer-shutdown-order-v1");
    const bool selectsEffects = selected.requirements.contains("computer-activity-v4");
    const bool transmissions = ordersShutdown || selectsEffects || selected.requirements.contains("computer-activity-v3");
    const bool infections = transmissions || selected.requirements.contains("computer-activity-v2");
    require((infections || selected.requirements.contains("computer-activity-v1")) && !selected.declaration.stateSchema &&
            exports.size() == 1 && exports.contains("update") &&
            exports.at("update").arguments == std::vector{Integer, Integer} && exports.at("update").result == Nil,
            "Computer activity requires stateless update(computers, locations) -> nil");

    ComputerActivity result;
    result._date = state.date;
    result._infectionHistoryKnown = state.plotInfections.has_value();
    result._locationCount = state.hosts.size();
    std::map<std::string_view, std::size_t, std::less<>> hosts;
    for (std::size_t i = 0; i < state.hosts.size(); ++i) hosts.emplace(state.hosts[i].address, i);
    std::vector<std::size_t> addressOrder;
    const auto &computers = state.companyWorld->computers;
    result._observations.reserve(computers.size());
    for (const auto &computer : computers) {
        const auto host = hosts.at(computer.address);
        result._observations.push_back({computer.name, computer.address, host, computer.running, hasFiles(state.hosts[host]),
                                        computer.revelationVersion, computer.revelationDate});
    }
    std::optional<ScriptFailure> orderFailure;
    const auto legacyOrder = [&](const auto &rows, auto nameOf) {
        try {
            return selectPackNameOrder(content,
                {"hacker-elite:world.name-order", "world-name-order-v1", "name_compare"}, rows, nameOf, cancellation);
        } catch (const ScriptError &error) { orderFailure = error.reason; throw; }
    };
    std::vector<std::size_t> order;
    std::vector<Update> updates;
    updates.reserve(computers.size());
    for (std::size_t i = 0; i < computers.size(); ++i)
        updates.push_back({i, result._observations[i].host});
    std::optional<std::size_t> visiting;
    std::vector<std::size_t> visits;
    if (selectsOrder) visits.reserve(updates.size());
    const auto &effectOrder = selectsOrder ? visits : order;

    SessionRandom random(seed);
    bool invoking = false;
    const auto active = [&] {
        if (cancellation && cancellation->load()) throw ScriptError(ScriptFailure::Cancelled, "Computer activity cancelled");
        require(invoking, "Computer activity hosts require an active sweep");
    };
    const auto index = [&](const ScriptValue &value, std::size_t count) {
        active();
        const auto i = std::get<std::int64_t>(value);
        require(i > 0 && std::uint64_t(i) <= count, "Unknown computer activity index");
        return static_cast<std::size_t>(i - 1);
    };
    const auto entry = [&](const ScriptValue &value) -> Update & {
        const auto i = index(value, updates.size());
        if (!selectsOrder) return updates[order[i]];
        require(visiting == i, "Computer activity operation requires the current visit");
        return updates[i];
    };
    const auto current = [&]() -> const SessionState & { return result._shutdownWorld ? *result._shutdownWorld : state; };
    const auto flushBanks = [&](SessionState &candidate) {
        for (const auto i : effectOrder) {
            auto &update = updates[i];
            if (update.files) {
                *candidate.hosts[update.host].files = std::move(*update.files);
                update.files.reset();
            }
            if (update.logs) {
                *candidate.companyWorld->computers[update.computer].logs = std::move(*update.logs);
                update.logs.reset();
            }
        }
    };
    try {
        if (!selectsOrder) order = legacyOrder(computers, &SessionComputer::name);
        std::vector<ScriptHostFunction> hosts{
            {"running", {Integer}, Boolean, [&](auto a) -> ScriptValue { return computers[entry(a[0]).computer].running; }},
            {"has_files", {Integer}, Boolean, [&](auto a) -> ScriptValue {
                const auto &update = entry(a[0]);
                return !update.stopped && result._observations[update.computer].hasFiles;
            }},
            {"random", {Integer, Integer}, Integer, [&](auto a) -> ScriptValue {
                active();
                return std::int64_t(random.draw(integer(a[0]), integer(a[1])));
            }}};
        auto fileArguments = composesFile
            ? std::vector{Integer, String, Integer, Integer, Integer, Integer, Number, Integer}
            : std::vector{Integer, String, Integer};
        hosts.push_back({"add_file", std::move(fileArguments), Boolean, [&](auto a) -> ScriptValue {
            auto &update = entry(a[0]);
            require(computers[update.computer].running && !update.stopped &&
                    !std::exchange(update.fileRequested, true), "Invalid background file request");
            result._requested = true;
            FileData data{std::get<std::string>(a[1]), 1, integer(a[2]), 0, 0, 1.0f, 0};
            if (composesFile) {
                const auto version = std::get<double>(a[6]);
                require(version >= 0 && version <= 1000, "Invalid background file version");
                data.type = integer(a[3]);
                data.encrypted = integer(a[4]);
                data.compressed = integer(a[5]);
                data.version = static_cast<float>(version);
                data.softwareType = integer(a[7]);
            }
            require(data.size > 0, "Background file needs positive size");
            data.validate();
            const auto &before = current().hosts[update.host].files;
            if (!before || before->nextId() == std::numeric_limits<FileId>::max()) return false;
            auto bank = *before;
            if (!bank.insert(std::move(data))) return false;
            update.files.emplace(std::move(bank));
            return true;
        }});
        auto logArguments = composesLog
            ? std::vector{Integer, Integer, String, String, Integer, Integer}
            : std::vector{Integer, Integer, String};
        if (selectsLogOrder) logArguments.push_back(String);
        hosts.push_back({"add_log", std::move(logArguments), Boolean, [&](auto a) -> ScriptValue {
            auto &update = entry(a[0]);
            require(computers[update.computer].running && !std::exchange(update.logRequested, true),
                    "Invalid background log request");
            result._requested = true;
            const auto &hosts = current().hosts;
            auto location = index(a[1], hosts.size());
            const auto traversal = selectsLogOrder ? std::string_view(std::get<std::string>(a.back())) : "address-preorder";
            if (traversal == "address-preorder") {
                if (addressOrder.size() != hosts.size())
                    addressOrder = legacyOrder(hosts, &SessionHost::address);
                location = addressOrder[location];
            } else {
                require(traversal == "storage", "Unknown activity log source traversal");
            }
            const auto &source = hosts[location].address;
            auto caption = content.lookupOwnerDefaultText(target, std::get<std::string>(a[2]));
            AccessLog log{state.date, source, " ", 1, 0, {std::move(caption), {}, {}}};
            if (composesLog) {
                log.owner = std::get<std::string>(a[3]);
                log.type = integer(a[4]);
                log.suspicious = integer(a[5]);
            }
            const auto &before = current().companyWorld->computers[update.computer].logs;
            if (!before || before->entries().size() == AccessLogBank::maxSlots) {
                if (composesLog) log.validate();
                return false;
            }
            update.logs = *before;
            update.logs->append(std::move(log));
            return true;
        }});
        if (selectsOrder) {
            hosts.push_back({"visit_computer", {Integer, String}, Integer, [&](auto a) -> ScriptValue {
                auto i = index(a[0], updates.size());
                const auto &traversal = std::get<std::string>(a[1]);
                if (traversal == "name-preorder") {
                    if (order.empty()) order = legacyOrder(computers, &SessionComputer::name);
                    i = order[i];
                } else {
                    require(traversal == "storage", "Unknown computer activity traversal");
                }
                require(!std::exchange(updates[i].visited, true), "Duplicate computer activity visit");
                visiting = i;
                visits.push_back(i);
                return std::int64_t(i + 1);
            }});
        }
        if (readsSortedKeys) {
            hosts.push_back({"computer_name_order", {}, String, [&](auto) -> ScriptValue {
                active();
                return sortedKeyIndices(computers.size(), [&](auto i) -> std::string_view { return computers[i].name; });
            }});
            hosts.push_back({"location_address_order", {}, String, [&](auto) -> ScriptValue {
                active();
                const auto &locations = current().hosts;
                return sortedKeyIndices(locations.size(), [&](auto i) -> std::string_view { return locations[i].address; });
            }});
        }
        if (infections) {
            hosts.push_back({"infection_version", {Integer}, Number, [&](auto a) -> ScriptValue {
                return double(current().companyWorld->computers[entry(a[0]).computer].revelationVersion.value_or(0.0f));
            }});
            hosts.push_back({"infection_age", {Integer}, Integer, [&](auto a) -> ScriptValue {
                const auto &computer = current().companyWorld->computers[entry(a[0]).computer];
                const auto date = computer.revelationDate;
                return computer.revelationVersion > 0.0f && date && *date <= state.date && state.plotInfections
                    ? std::int64_t(state.date - *date) : -1;
            }});
            const auto disconnectPlayer = [&](SessionState &candidate) {
                require(candidate.connected && bool(context.disconnect), "Infected shutdown requires an active connection owner");
                context.disconnect(candidate);
            };
            if (selectsDisconnect) {
                hosts.push_back({"computer_address", {Integer}, String, [&](auto a) -> ScriptValue {
                    return current().companyWorld->computers[entry(a[0]).computer].address;
                }});
                hosts.push_back({"dialed_address", {}, String, [&](auto) -> ScriptValue {
                    active();
                    const auto &world = current();
                    return world.connected ? world.route.back() : std::string{};
                }});
            }
            const auto shutdown = [&, disconnectPlayer](Update &update, std::span<const unsigned> steps, unsigned mask) {
                const auto &computer = current().companyWorld->computers[update.computer];
                require(computer.running && computer.revelationVersion > 0.0f && computer.revelationDate &&
                        *computer.revelationDate <= state.date && state.plotInfections &&
                        !update.stopped && !update.fileRequested && !update.logRequested,
                        "Infected shutdown requires a running, dated, tracked infection");
                const auto version = *computer.revelationVersion;
                update.stopped = true;
                result._requested = true;
                if (!result._shutdownWorld) result._shutdownWorld = std::make_unique<SessionState>(state);
                auto &candidate = *result._shutdownWorld;
                // The plot callback sees changes from earlier computers in the sweep.
                flushBanks(candidate);
                candidate.randomSeed = random.state();
                for (const auto effect : steps) {
                    if (!(mask & effect)) continue;
                    active();
                    auto &source = candidate.companyWorld->computers[update.computer];
                    switch (effect) {
                    case spread: {
                        require(!candidate.connected || bool(context.security), "Transmission requires captured Player security");
                        const auto security = candidate.connected ? context.security() : PlotSecurityContext{};
                        result._revelationReleases +=
                            runPlotTransmission(content, candidate, version, security, context.world, cancellation);
                        break;
                    }
                    case untrack:
                        removeTrackedInfectionRows(*candidate.plotInfections, source.address);
                        break;
                    case recover:
                        runPlotRecovery(content, candidate, candidate.worldSchedule ? &*candidate.worldSchedule : nullptr,
                                        source.address, version, PlotRecoveryPhase::RunningShutdown, cancellation);
                        break;
                    case disconnect:
                        disconnectPlayer(candidate);
                        break;
                    default:
                        applyInfectionEffects(candidate, source, effect);
                        break;
                    }
                }
                const auto &stopped = candidate.companyWorld->computers[update.computer];
                if (!selectsDisconnect && candidate.connected && candidate.route.back() == stopped.address)
                    disconnectPlayer(candidate);
                random = SessionRandom(candidate.randomSeed);
            };
            if (ordersShutdown) {
                hosts.push_back({"shutdown_infected_in_order", {Integer, String}, Nil, [&, shutdown](auto a) -> ScriptValue {
                    const auto steps = shutdownSequence(std::get<std::string>(a[1]), selectsDisconnect);
                    shutdown(entry(a[0]), steps, legacyShutdown | spread | disconnect);
                    return {};
                }});
            } else if (selectsEffects) {
                hosts.push_back({"shutdown_infected_effects", {Integer, Integer}, Nil, [&, shutdown](auto a) -> ScriptValue {
                    const auto mask = integer(a[1]);
                    require(mask > 0 && static_cast<unsigned>(mask) <= (legacyShutdown | spread) &&
                            (static_cast<unsigned>(mask) & stop), "Invalid infected shutdown effects");
                    shutdown(entry(a[0]), legacyShutdownOrder, static_cast<unsigned>(mask));
                    return {};
                }});
            } else {
                hosts.push_back({"shutdown_infected", {Integer}, Nil, [&, shutdown](auto a) -> ScriptValue {
                    auto &update = entry(a[0]);
                    const auto &computer = current().companyWorld->computers[update.computer];
                    const bool spreads = transmissions && computer.revelationVersion > 1.0f;
                    shutdown(update, legacyShutdownOrder, legacyShutdown | (spreads ? spread : 0));
                    return {};
                }});
            }
        }
        if (transmissions || selectsLogOrder) {
            hosts.push_back({"location_count", {}, Integer, [&](auto) -> ScriptValue {
                active(); return std::int64_t(current().hosts.size());
            }});
        }
        auto rule = content.activate(target, std::move(hosts), cancellation);
        const std::array<ScriptValue, 2> arguments{std::int64_t(updates.size()), std::int64_t(state.hosts.size())};
        invoking = true;
        (void)rule->invoke("update", arguments, cancellation);
        active();
        if (selectsOrder && visits.size() != updates.size())
            throw ScriptError(ScriptFailure::Runtime, "Computer activity omitted a computer visit");
    } catch (const ScriptError &error) {
        throw ScriptError(orderFailure.value_or(error.reason), "Computer activity failed: " + selected.provider);
    }
    result._randomSeed = random.state();
    if (result._shutdownWorld) {
        flushBanks(*result._shutdownWorld);
        result._shutdownWorld->randomSeed = result._randomSeed;
    } else {
        for (const auto i : effectOrder) {
            auto &update = updates[i];
            if (update.files || update.logs)
                result._changes.push_back({update.computer, update.host, std::move(update.files), std::move(update.logs)});
        }
    }
    return result;
}

void applyComputerActivity(const ContentSet &content, SessionState &state, ScriptCancellation cancellation,
                           const CompanyWorldSource *source) {
    prepareComputerActivity(content, state, state.randomSeed, std::move(cancellation), {.world = source}).apply(state);
}
}
