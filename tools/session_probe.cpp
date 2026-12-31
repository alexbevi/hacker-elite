// SPDX-License-Identifier: GPL-3.0-or-later

#include "content/sha256.h"
#include "game/company_world.h"
#include "game/game_session.h"
#include "game/mission_generation.h"
#include "game/session_start_date.h"
#include "game/session_creation.h"
#include "game/session_record.h"
#include "session_output.h"
#include "resources/detail.h"
#include "resources/resources.h"

#include <nlohmann/json.hpp>

#include <charconv>
#include <iostream>
#include <optional>
#include <stdexcept>

namespace {

HackerElite::ResourceVariant resourceVariant(std::string_view name) {
    if (name == "macos") return HackerElite::ResourceVariant::MacOS;
    if (name == "windows-linux") return HackerElite::ResourceVariant::WindowsLinux;
    throw std::runtime_error("Unknown retail resource variant");
}

nlohmann::json openingOfferObservation(const HackerElite::SessionState &world, const HackerElite::ContentSet &content,
                                       const HackerElite::Resources::Reader &reader) {
    using namespace HackerElite;
    const CompanyWorldSource source{
        [&] { return loadSessionMask(content, reader, world.profile.gateway.defcon); },
        [&](std::string_view key) { return reader.read(key); }};
    MissionGeneration rule(content);
    std::vector<MissionGenerationObservation> observations;
    const auto candidate = rule.observeInitialOffers(world, &source, observations);
    auto requests = nlohmann::json::array();
    for (const auto &row : observations)
        requests.push_back({{"operation", row.operation}, {"first", row.first}, {"second", row.second}, {"result", row.result}});
    auto offers = nlohmann::json::array();
    for (const auto &offer : candidate.missionBoard->offers) {
        const auto &mission = offer.mission;
        if (mission.id >= world.missionBoard->nextMissionId)
            offers.push_back({{"id", mission.id}, {"type", mission.type}, {"date", offer.date},
                              {"payment", mission.payment}, {"difficulty", mission.difficulty}});
    }
    auto companies = nlohmann::json::array();
    if (world.companyWorld) for (const auto &company : world.companyWorld->companies)
        companies.push_back({{"name", company.nativeName()}, {"type", company.type}});
    auto computers = nlohmann::json::array();
    if (world.companyWorld) for (const auto &computer : world.companyWorld->computers) {
        const auto *host = world.findHost(computer.address);
        computers.push_back({{"address", computer.address}, {"name", computer.name},
                             {"company", std::string(world.nativeCompanyName(computer.company))},
                             {"type", computer.security.type}, {"running", computer.running},
                             {"targetable", host && host->targetable.value_or(false)}});
    }
    nlohmann::json banks;
    nlohmann::json accountOrder;
    if (world.financial) {
        banks = nlohmann::json::array();
        accountOrder = nlohmann::json::array();
        for (const auto &bank : world.financial->banks) {
            banks.push_back({{"address", bank.host}, {"account_count", bank.accounts.entries().size()}});
            auto numbers = nlohmann::json::array();
            for (const auto &account : bank.accounts.entries())
                numbers.push_back(account.number);
            accountOrder.push_back({{"address", bank.host}, {"account_numbers", std::move(numbers)}});
        }
    }
    return {{"provider", rule.provider()}, {"gameplay_sha256", content.sha256()},
            {"date", world.date}, {"rank", world.uplinkRating},
            {"initial_random_state", sessionRandomStateJson(world.randomSeed)},
            {"random_state", sessionRandomStateJson(candidate.randomSeed)},
            {"companies", std::move(companies)}, {"computers", std::move(computers)},
            {"financial_banks", std::move(banks)},
            {"financial_account_order", std::move(accountOrder)},
            {"requests", std::move(requests)}, {"offers", std::move(offers)}};
}

} // namespace

#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
#else
int main(int argc, char *argv[]) {
#endif
    try {
        using namespace HackerElite;
        const auto argument = [&](int i) { return Detail::pathString(std::filesystem::path(argv[i])); };
        const bool start=argc>1 && argument(1)=="--start-date";
        const bool create=argc>1 && argument(1)=="--create";
        const bool retail=argc>1 && argument(1)=="--create-retail";
        const bool restore=argc>1 && argument(1)=="--restore";
        const bool newOpening=argc>1 && argument(1)=="--observe-new-opening";
        const int packsAt=restore?6:start?4:retail?8:7,seedAt=start?2:retail?6:5;
        if ((!start && !create && !retail && !restore && !newOpening) || argc<=packsAt) {
            std::cerr << "Usage: hacker-elite-session-probe --start-date SEED ICU_DATA_FILE PACK_DIRECTORY...\n"
                         "       hacker-elite-session-probe --create PROFILE_DIRECTORY NAME MASK_TIFF SEED ICU_DATA_FILE PACK_DIRECTORY...\n"
                         "       hacker-elite-session-probe --create-retail RESOURCE_VARIANT RESOURCE_DIRECTORY PROFILE_DIRECTORY NAME SEED ICU_DATA_FILE PACK_DIRECTORY...\n"
                         "       hacker-elite-session-probe --restore RECORD PROFILE_DIRECTORY NAME ICU_DATA_FILE PACK_DIRECTORY...\n"
                         "       hacker-elite-session-probe --observe-new-opening RESOURCE_VARIANT RESOURCE_DIRECTORY MAP SEED ICU_DATA_FILE PACK_DIRECTORY...\n"
                         "Creation also accepts auto for SEED. Add --locale LOCALE after pack directories for inspection.\n"
                         "With --restore, add --observe-initial-offers RESOURCE_VARIANT RESOURCE_DIRECTORY for a read-only generation trace.\n";
            return 2;
        }
        SessionRandom random(0);
        std::uint32_t seed{};
        if (!restore) {
            const auto text = argument(seedAt);
            if (!start && !newOpening && text == "auto") {
                random = acquireSessionRandom();
            } else {
                const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), seed);
                if (error != std::errc{} || end != text.data() + text.size())
                    throw std::runtime_error("Invalid unsigned 32-bit seed");
                random = newOpening ? SessionRandom::fromLinuxSeed(seed) : SessionRandom(seed);
            }
        }
        const IcuData data{std::filesystem::path(argv[restore?5:seedAt+1])};
        std::vector<std::filesystem::path> directories;
        std::string locale="en";
        std::optional<std::pair<ResourceVariant, std::filesystem::path>> observe;
        for (int i = packsAt; i < argc; ++i) {
            if(argument(i)=="--locale") {
                if(++i>=argc)throw std::runtime_error("Missing session inspection locale");
                locale=argument(i);
            } else if (argument(i) == "--observe-initial-offers") {
                if (!restore || observe || argc - i < 3)
                    throw std::runtime_error("Opening observation requires --restore and one resource variant and directory");
                observe.emplace(resourceVariant(argument(i + 1)), argv[i + 2]);
                i += 2;
            } else directories.emplace_back(argv[i]);
        }
        const auto content = ContentSet::load(directories, &data);
        if (newOpening) {
            const auto map = argument(4);
            if (map != "defcon" && map != "original")
                throw std::runtime_error("Opening observation map must be defcon or original");
            const auto variant = argument(2);
            const std::filesystem::path directory(argv[3]);
            Resources resources;
            resources.load(directory, resourceVariant(variant));
            nlohmann::json observation;
            (void)prepareUnregisteredOpening(SessionStorage(directory), content, map == "defcon", random,
                resources.reader(), 0, [&](const SessionState &world) {
                    observation = openingOfferObservation(world, content, resources.reader());
                });
            if (observation.is_null())
                throw std::runtime_error("The selected opening did not prepare initial offers");
            observation["opening_seed"] = seed;
            observation["map"] = map;
            observation["resource_variant"] = variant;
            std::cout << observation.dump(2) << '\n';
            return 0;
        }
        if(restore) {
            OnboardingProfile expected;
            const auto read=OnboardingProfiles(std::filesystem::path(argv[3])).load(argument(4),expected);
            if(!read.succeeded())throw std::runtime_error(std::string("Cannot read expected profile: ")+onboardingErrorCode(read.error));
            const auto bytes=Detail::readFile(std::filesystem::path(argv[2]),maxSessionRecordBytes);
            const auto restored=decodeSessionRecord(bytes,expected,content);
            if (observe) {
                const auto &[variant, directory] = *observe;
                Resources resources;
                resources.load(directory, variant);
                auto observation = openingOfferObservation(restored, content, resources.reader());
                observation["checkpoint_sha256"] = ContentDetail::sha256(
                    std::string_view(reinterpret_cast<const char *>(bytes.data()), bytes.size()));
                std::cout << observation.dump(2) << '\n';
                return 0;
            }
            std::cout<<Probe::sessionOutput(restored,content,locale).dump(2)<<'\n';return 0;
        }
        if(!start) {
            const int profileAt=retail?4:2;
            const OnboardingProfiles profiles{std::filesystem::path(argv[profileAt])};
            OnboardingProfile profile;
            const auto result=profiles.load(argument(profileAt+1),profile);
            if(!result.succeeded())throw std::runtime_error(std::string("Cannot read starting profile: ")+onboardingErrorCode(result.error));
            Image mask;
            if(retail) {
                Resources resources;
                resources.load(std::filesystem::path(argv[3]), resourceVariant(argument(2)));
                mask = loadSessionMask(content, resources, profile.gateway.defcon);
            } else {
                const auto path=std::filesystem::path(argv[4]);
                mask=decodeTiff(Detail::readFile(path,Detail::maxResourceBytes),Detail::pathString(path));
            }
            const auto state=createSession(content,profile,mask,random);
            auto output=Probe::sessionOutput(state,content,locale);
            output["initial_random_state"]=sessionRandomStateJson(random.state());
            std::cout<<output.dump(2)<<'\n';return 0;
        }
        const auto chosen = chooseSessionStartDate(content, random);
        const auto f = chosen.date.fields();
        const nlohmann::json output{{"provider", chosen.provider}, {"gameplay_sha256", content.sha256()},
            {"random_state", sessionRandomStateJson(chosen.random.state())}, {"date", chosen.date.seconds()},
            {"fields", {{"year", f.year}, {"month", f.month}, {"day", f.day},
                        {"hour", f.hour}, {"minute", f.minute}, {"second", f.second}}}};
        std::cout << output.dump(2) << '\n';
        return 0;
    } catch (const std::exception &error) {
        std::cerr << "Session probe: " << error.what() << '\n';
        return 1;
    }
}
