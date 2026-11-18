// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/company_world.h"
#include "game/world_population.h"
#include "game/initialized_computers.h"
#include "game/game_session.h"
#include "password_child_fixture.h"
#include "game/session_creation.h"
#include "profiles/onboarding_identity.h"
#include <algorithm>
#include <fstream>
#include <iostream>

namespace {
using namespace HackerElite;
namespace fs = std::filesystem;
std::string stage = "load";
void require(bool value, const char *why) {
    if (!value)
        throw std::runtime_error(why);
}
template <class F> void rejects(F operation) {
    try {
        operation();
    } catch (const std::exception &why) {
        require(std::string_view(why.what()).find("criminal-world-private-marker") == std::string_view::npos,
                "Private provider payload escaped");
        return;
    }
    throw std::runtime_error("Expected criminal opening failure");
}
Image mask() { return {594, 315, std::vector<std::uint8_t>(594 * 315 * 4, 255)}; }
void checkpoint(const fs::path &home, OnboardingProfile profile) {
    fs::create_directory(home);
    profile.stage = OnboardingProfile::Stage::GatewaySelected;
    OnboardingProfiles profiles(home);
    require(profiles.create(profile).succeeded() && profiles.complete(profile).succeeded(),
            "Cannot create profile");
}
struct Parent final : HighSecurityPresentation {
    bool active() const noexcept override { return true; }
};
void run(const fs::path &data, const fs::path &base, const fs::path &root, bool restart) {
    IcuData icu(data);
    const auto defaultContent = ContentSet::load({base}, &icu);
    const OnboardingProfile profile{{"Agent", "criminal-opening-private-key"},
                                    {3, true},
                                    OnboardingProfile::Stage::GatewayConnected,
                                    captureOnboardingIdentity(defaultContent)};
    unsigned masks = 0, reads = 0;
    const CompanyWorldSource source{[&] {
                                        ++masks;
                                        return mask();
                                    },
                                    [&](std::string_view key) {
                                        ++reads;
                                        std::ifstream file(root / key, std::ios::binary);
                                        require(bool(file), "Missing opening resource");
                                        return std::vector<std::uint8_t>(std::istreambuf_iterator<char>(file),
                                                                         {});
                                    }};
    const CompanyWorldSource forbidden{
        []() -> Image { throw std::runtime_error("Known opening read a mask"); },
        [](auto) -> std::vector<std::uint8_t> { throw std::runtime_error("Known opening read a resource"); }};
    const auto cases = restart ? std::vector<std::string>{"default", "custom", "absent", "migration"}
                               : std::vector<std::string>{"default", "custom", "absent"};
    for (const auto &name : cases) {
        std::vector<fs::path> packs{base};
        if (name != "absent")
            packs.push_back(root / "no-legacy");
        if (name == "custom")
            packs.push_back(root / "preserve");
        if (name == "absent")
            packs.push_back(root / "empty");
        const auto content = ContentSet::load(packs, &icu);
        stage = name + ": checkpoint";
        const auto home = root / ("saved-" + name);
        const SessionStorage storage(home);
        if (restart) {
            const auto saved = storage.load(profile, content);
            require(bool(saved), "Missing saved opening");
            packs.push_back(root / "module-error");
            if (name == "absent")
                packs.push_back(root / "no-legacy");
            // Replace the selected world explicitly, without a replacement conflict.
            packs.erase(std::remove(packs.begin(), packs.end(), root / "preserve"), packs.end());
            packs.erase(std::remove(packs.begin(), packs.end(), root / "empty"), packs.end());
            const auto changed = ContentSet::load(packs, &icu);
            auto opening = prepareSession(storage, changed, profile, {}, {}, &forbidden);
            require(encodeSessionRecord(*opening.state(), changed) == saved->record,
                    "Known opening changed canonical state under erroring providers");
            GameSession game;
            game.publish(opening, changed);
            require(!game.remoteIdentity() && !game.state()->connected && game.tasks()->snapshot().empty() &&
                        storage.load(profile, changed)->record == saved->record,
                    "Restore recreated transient authority or rewrote storage");
            continue;
        }
        checkpoint(home, profile);
        if (name != "absent")
            rejects([&] { createSession(content, profile, mask(), SessionRandom(12345)); });
        stage = name + ": factory";
        auto seed = createSession(content, profile, mask(), SessionRandom(12345), {},
                                  SessionCreationFacts::PendingWorld);
        require(!seed.playerConvictions && !seed.criminal && !seed.missions.front().contactTerms,
                "Pending-world factory initialized compatibility history or Contact terms");
        const auto originalSeed = seed;
        stage = name + ": world opening";
        auto opening = prepareSession(storage, content, profile, [&](auto) { return seed; }, {}, &source);
        require(seed.sameWorld(originalSeed) && seed.generation == 0 && opening.state()->criminal &&
                    opening.state()->population && opening.state()->socialSecurity &&
                    opening.state()->initializedWorld,
                "Opening changed its factory candidate or omitted world phases");
        require(!fs::exists(home / "Agent.state0"), "Preparation saved implicitly");
        GameSession game;
        stage = name + ": publication";
        game.publish(opening, content);
        auto &state = *game.state();
        require(state.generation == 1 && state.missions.front().contactTerms && state.highSecurityHacks == 0,
                "First save omitted Contact facts or initialized score incorrectly");
        if (name == "absent") {
            require(!state.criminal->host && state.playerConvictions == "None",
                    "Known absence lost legacy compatibility");
            continue;
        }
        const auto address = *state.criminal->host;
        auto *computer = state.findComputer(address);
        require(address == (name == "custom" ? "lua-criminal" : "785.234.87.124") &&
                    state.playerCriminalHistory() == (name == "custom" ? "Lua 99/7" : "None") &&
                    !state.playerConvictions && computer->highSecurity && computer->highSecurity->size() == 2,
                "Opening replaced registered Lua history or omitted challenge authority");
        require(std::ranges::all_of(state.missionBoard->offers, [&](const auto &offer) {
                    return offer.mission.target != address || (offer.mission.type == 4 &&
                        offer.mission.recordChange && offer.mission.recordChange->field == "Convictions");
                }), "Opening created an untyped criminal objective");
        stage = name + ": password return";
        state.bootComplete = true;
        auto connection = game.prepareConnection({"127.0.0.1", address}, true, content);
        game.commitConnection(connection);
        const auto account = computer->records.first("Name", "admin");
        const auto passwordPage = std::make_shared<Test::PasswordChildView>(&game);
        auto password = game.prepareAuthentication("admin", account->fields.at("Password"), passwordPage);
        require(bool(password), "Canonical criminal account failed authentication");
        const auto parent = std::make_shared<Parent>();
        auto child = game.prepareHighSecurityReturn(parent, std::move(*password));
        game.commitHighSecurity(child);
        require(!game.remotePrincipal() && !game.permitsRemote(RemoteOperation::ReadRecords) &&
                    computer->highSecurity->front().security == 1 &&
                    computer->highSecurity->back().security == 10,
                "Password-only criminal opening gained full authority or lost partial completion");
        auto homeConnection = game.prepareConnection({"127.0.0.1"}, false, content);
        game.commitConnection(homeConnection);
        computer = state.findComputer(address);
        const auto record = computer->records.first("Name", "Agent")->id;
        auto &bank =
            std::ranges::find(state.companyWorld->computers, address, &SessionComputer::address)->records;
        require(bank.setField(record, "Convictions", "Saved history\nÉdité"), "Cannot edit saved history");
        state.playerConvictions = "Stale compatibility history";
        state.highSecurityHacks = 7;
        stage = name + ": explicit save";
        game.save(storage, content);
        require(storage.load(profile, content)->state.playerCriminalHistory() == "Saved history\nÉdité",
                "Explicit save lost canonical history authority");
        if (name == "default") {
            stage = name + ": migration";
            auto old = prepareCompanyWorld(content, originalSeed, source);
            old = preparePopulation(content, old, source);
            old = prepareSocialSecurity(content, old, source);
            old = prepareInitializedComputers(content, old, source.read, false);
            old.highSecurityHacks = state.highSecurityHacks;
            old.playerConvictions = "Migrated\nlegacy é";
            old.generation = 0;
            const auto migrationHome = root / "saved-migration";
            checkpoint(migrationHome, profile);
            const SessionStorage migration(migrationHome);
            migration.save(old, content);
            const auto original = migration.load(profile, content)->record;
            auto prepared = prepareSession(migration, content, profile, {}, {}, &source);
            require(prepared.state()->playerCriminalHistory() == old.playerConvictions &&
                        prepared.state()->playerConvictions == old.playerConvictions &&
                        prepared.state()->highSecurityHacks == old.highSecurityHacks &&
                        migration.load(profile, content)->record == original,
                    "Missing-phase opening replaced migrated history/score or wrote storage");
            GameSession migrated;
            migrated.publish(prepared, content);
            require(migration.load(profile, content)->record == original,
                    "Migration publication saved implicitly");
            migrated.save(migration, content);
        }
    }
    if (!restart) {
        const auto failing = ContentSet::load({base, root / "no-legacy", root / "module-error"}, &icu);
        const auto home = root / "failed-opening";
        checkpoint(home, profile);
        const auto seed = createSession(failing, profile, mask(), SessionRandom(12345), {},
                                        SessionCreationFacts::PendingWorld);
        const auto before = seed;
        rejects([&] {
            prepareSession(SessionStorage(home), failing, profile, [&](auto) { return seed; }, {}, &source);
        });
        require(seed.sameWorld(before) && seed.generation == 0 && !fs::exists(home / "Agent.state0") &&
                    !fs::exists(home / "Agent.state1"),
                "Failed opening accepted partial state or storage");
        require(masks > 0 && reads > 0, "Full opening did not exercise world sources");
    }
    std::cout
        << (restart
                ? "Known criminal opening preserves history/partials/RNG without providers, reads or writes\n"
                : "Full default/custom opening, deferred history, role authority, migration and rollback "
                  "passed\n");
}
} // namespace
int main(int argc, char **argv) {
    try {
        if (argc != 5)
            return 2;
        run(argv[1], argv[2], argv[3], std::string_view(argv[4]) == "restart");
        return 0;
    } catch (const std::exception &why) {
        std::cerr << "Criminal opening " << stage << ": " << why.what() << '\n';
        return 1;
    }
}
