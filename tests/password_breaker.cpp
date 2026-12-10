// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/password_breaker.h"
#include "game/world_authentication.h"
#include <array>
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>

namespace {
using namespace HackerElite;
using Json = nlohmann::json;
namespace fs = std::filesystem;
void require(bool ok, const char *message) {
    if (!ok) throw std::runtime_error(message);
}
template <class F> void rejects(F operation, std::string_view provider = {}) {
    try {
        operation();
    } catch (const std::exception &error) {
        const std::string_view diagnostic(error.what());
        require(diagnostic.find("private-cracking-key") == diagnostic.npos, "Secret escaped in a diagnostic");
        require(diagnostic.find(provider) != diagnostic.npos, "Failure omitted the selected provider");
        return;
    }
    throw std::runtime_error("Expected rule rejection");
}
std::string hex(std::string_view input) {
    std::string result;
    constexpr std::string_view digits = "0123456789abcdef";
    for (const unsigned char c : input) {
        result += digits[c >> 4];
        result += digits[c & 15];
    }
    return result;
}
std::string bytes(std::string_view input) {
    std::string result;
    for (std::size_t i = 0; i < input.size(); i += 2)
        result += static_cast<char>(std::stoul(std::string(input.substr(i, 2)), nullptr, 16));
    return result;
}
PasswordBreakerProgress progress(const Json &j) {
    return {j.at("nominal").get<std::int32_t>(), j.at("threshold").get<std::int32_t>(),
            j.at("counter").get<std::int32_t>(), j.at("locked").get<std::int32_t>(),
            bytes(j.at("guess").get<std::string>())};
}
Json output(const PasswordBreakerEvaluation &r) {
    constexpr std::array names{"active", "idle", "complete", "retired"};
    return {{"nominal", r.progress.nominal},
            {"threshold", r.progress.threshold},
            {"counter", r.progress.counter},
            {"locked", r.progress.locked},
            {"guess", hex(r.progress.guess)},
            {"random", std::get<std::uint32_t>(r.random.state().value())},
            {"status", names[static_cast<unsigned>(r.status)]},
            {"events", r.lockedEvents}};
}
void run(const fs::path &icu, const fs::path &base, const fs::path &root, const fs::path &example) {
    const IcuData data(icu);
    const auto content = ContentSet::load({base}, &data);
    PasswordBreakerRule rule(content);
    std::ifstream stream(root / "reference.json");
    const auto reference = Json::parse(stream);
    std::size_t index = 0;
    for (const auto &record : reference) {
        const auto secret = record.at("secret").get<std::string>();
        const SessionRandom rng(record.at("random").get<std::uint32_t>());
        const auto original = rng.state();
        const auto result = [&] {
            try {
                if (record.at("kind") == "target")
                    return rule.target(secret, record.at("difficulty").get<std::int32_t>(),
                                       record.at("security").get<std::int32_t>(),
                                       record.at("locked").get<std::int32_t>(), rng);
                if (record.at("kind") == "password")
                    return rule.password(secret, record.at("difficulty").get<std::int32_t>(),
                                         record.at("locked").get<std::int32_t>(), rng);
                return rule.advance(secret, progress(record.at("progress")),
                                    {.units = record.at("work").get<std::int32_t>(),
                                     .visible = record.at("visible").get<bool>(),
                                     .targetAlive = record.at("alive").get<bool>()},
                                    rng);
            } catch (...) {
                std::cerr << "Cracking reference failed at case " << index << '\n';
                throw;
            }
        }();
        if (output(result) != record.at("expected")) {
            std::cerr << "Native arithmetic/work reference mismatch at case " << index << '\n';
            throw std::runtime_error("Password breaker reference differs");
        }
        require(rng.state() == original, "Candidate evaluation consumed the caller RNG");
        ++index;
    }
    // Caller partitioning and the host's bounded quanta preserve one task's work order.
    const auto initial = rule.target("rosebud", 30, 1, 0, SessionRandom(12345));
    const auto together = rule.advance("rosebud", initial.progress,
                                       {.units = 2000, .visible = true, .targetAlive = true}, initial.random);
    auto separate = initial;
    unsigned events = 0;
    for (unsigned i = 0; i < 2000 && separate.status != PasswordBreakerStatus::Complete; ++i) {
        separate = rule.advance("rosebud", separate.progress, {.units = 1, .visible = true, .targetAlive = true},
                                separate.random);
        events += separate.lockedEvents;
    }
    require(together.progress == separate.progress && together.random.state() == separate.random.state() &&
                together.status == PasswordBreakerStatus::Complete && together.lockedEvents == events && events == 7,
            "Quantum boundaries changed completion, random order or lock events");
    const auto again = rule.advance("rosebud", initial.progress, {.units = 2000, .visible = true, .targetAlive = true},
                                    initial.random);
    require(output(again) == output(together), "Discarding a candidate changed subsequent default evaluation");
    rejects([&] { rule.target(std::string("a\0b", 3), 30, 1, 0, initial.random); });
    rejects([&] { rule.target(std::string(64, 'a'), 30, 1, 0, initial.random); });
    rejects([&] { rule.target(std::string(1, char(255)), 30, 1, 0, initial.random); });
    rejects([&] {
        rule.advance("rosebud", initial.progress, {.units = -1, .visible = true, .targetAlive = true}, initial.random);
    });
    require(rule.advance("rosebud", initial.progress,
                         {.units = PasswordBreakerRule::maxWorkUnits, .visible = false, .targetAlive = true},
                         initial.random)
                    .status == PasswordBreakerStatus::Idle,
            "Hidden task did not accept the CPU policy signed-32 work range");
    rejects([&] { rule.password(std::string("a\0b",3),70,0,initial.random); });
    rejects([&] { rule.password(std::string(64,'a'),70,0,initial.random); });
    rejects([&] { rule.password(std::string(1,char(255)),70,0,initial.random); });
    rejects([&] { rule.password("a",70,-1,initial.random); });
    rejects([&] { rule.password("a",70,64,initial.random); });
    require(rule.checkActive(), "Invalid caller input retired the rule");
    PasswordBreakerRule unsupported(content);
    rejects([&] { unsupported.target("rosebud", 30, 11, 0, initial.random); },
            "org.hackerelite.base:tasks.password-breaker");
    require(!unsupported.checkActive(), "Unsupported default security silently continued");

    PasswordBreakerRule overflow(content);
    rejects([&] { overflow.target("rosebud", INT32_MAX, 1, 0, initial.random); },
            "org.hackerelite.base:tasks.password-breaker");
    require(!overflow.checkActive(), "Unrepresentable native numeric result silently wrapped");

    const auto custom = ContentSet::load({base, example}, &data);
    PasswordBreakerRule fast(custom);
    const auto fastStart = fast.target("rosebud", 30, 1, 0, SessionRandom(12345));
    const auto fastEnd = fast.advance("rosebud", fastStart.progress,
                                      {.units = 15, .visible = true, .targetAlive = true}, fastStart.random);
    require(fastEnd.status == PasswordBreakerStatus::Complete && fastEnd.progress.guess == "rosebud" &&
                fastEnd.lockedEvents == 7 && fastEnd.random.state() == 12345 &&
                rule.advance("rosebud", initial.progress, {.units = 15, .visible = true, .targetAlive = true},
                             initial.random)
                        .status != PasswordBreakerStatus::Complete,
            "Custom rule did not replace default work/RNG behavior");
    for (const auto variant : {"missing", "partial", "duplicate", "extent", "locked", "events", "status", "integer",
                               "wrong-result", "budget", "scratch", "late", "aggregate"}) {
        const auto selected = ContentSet::load({base, root / variant}, &data);
        PasswordBreakerRule broken(selected);
        auto current = initial.progress;
        const auto before = current;
        const auto random = initial.random;
        rejects(
            [&] { broken.advance("rosebud", current, {.units = 256, .visible = true, .targetAlive = true}, random); },
            "org.example.flow:cracking");
        require(!broken.checkActive() && current == before && random.state() == initial.random.state(),
                "Failed quantum published input progress/RNG or remained active");
        rejects([&] { broken.target("rosebud", 30, 1, 0, random); });
    }
    for (const auto variant : {"feature", "signature", "schema", "module-host"})
        rejects([&] {
            const auto selected = ContentSet::load({base, root / variant}, &data);
            PasswordBreakerRule invalid(selected);
        });
    {
        const auto selected = ContentSet::load({base, root / "stale"}, &data);
        PasswordBreakerRule stale(selected);
        const auto first = stale.target("rosebud", 30, 1, 0, initial.random);
        rejects(
            [&] {
                stale.advance("rosebud", first.progress, {.units = 1, .visible = true, .targetAlive = true},
                              first.random);
            },
            "org.example.flow:cracking");
    }
    const auto cancellation = std::make_shared<std::atomic_bool>(false);
    PasswordBreakerRule cancelled(content, cancellation);
    cancellation->store(true);
    require(!cancelled.checkActive(), "Cancellation did not retire the rule");
    cancellation->store(false);
    rejects([&] { cancelled.target("rosebud", 30, 1, 0, initial.random); });

    // A credential query cannot grant access, and authentication cannot emit tool data.
    for (const auto variant :
         {"credential-grant", "credential-duplicate", "credential-partial", "credential-missing", "credential-level",
          "credential-code", "credential-difficulty", "credential-budget", "login-credential"}) {
        const auto selected = ContentSet::load({base, root / variant}, &data);
        WorldAuthentication accounts(selected);
        rejects(
            [&] {
                if (std::string_view(variant) == "login-credential")
                    (void)accounts.authenticate("128.185.0.8", "Agent", "private-cracking-key", "Agent",
                                                "private-cracking-key");
                else (void)accounts.credential("128.185.0.8", "Agent", "Agent", "private-cracking-key");
            },
            "org.example.flow:accounts");
        require(!accounts.checkActive(), "Invalid credential policy remained active");
    }
    rejects([&] {
        const auto selected = ContentSet::load({base, root / "credential-v1"}, &data);
        WorldAuthentication invalid(selected);
    });
    std::cout
        << index
        << " exact-rational cracking vectors, default/custom work, staged RNG, credential phases and failures passed\n";
}
} // namespace
#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
#else
int main(int argc, char *argv[]) {
#endif
    try {
        if (argc != 5) return 2;
        run(fs::path(argv[1]), fs::path(argv[2]), fs::path(argv[3]), fs::path(argv[4]));
        return 0;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
