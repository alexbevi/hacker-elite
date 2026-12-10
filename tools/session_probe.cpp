// SPDX-License-Identifier: GPL-3.0-or-later

#include "game/session_start_date.h"
#include "game/session_creation.h"
#include "game/session_record.h"
#include "session_output.h"
#include "resources/detail.h"
#include "resources/resources.h"

#include <nlohmann/json.hpp>

#include <charconv>
#include <iostream>
#include <stdexcept>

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
        const int packsAt=restore?6:start?4:retail?8:7,seedAt=start?2:retail?6:5;
        if ((!start && !create && !retail && !restore) || argc<=packsAt) {
            std::cerr << "Usage: hacker-elite-session-probe --start-date SEED ICU_DATA_FILE PACK_DIRECTORY...\n"
                         "       hacker-elite-session-probe --create PROFILE_DIRECTORY NAME MASK_TIFF SEED ICU_DATA_FILE PACK_DIRECTORY...\n"
                         "       hacker-elite-session-probe --create-retail RESOURCE_VARIANT RESOURCE_DIRECTORY PROFILE_DIRECTORY NAME SEED ICU_DATA_FILE PACK_DIRECTORY...\n"
                         "       hacker-elite-session-probe --restore RECORD PROFILE_DIRECTORY NAME ICU_DATA_FILE PACK_DIRECTORY...\n"
                         "Creation also accepts auto for SEED. Add --locale LOCALE after pack directories for inspection.\n";
            return 2;
        }
        SessionRandom random(0);
        if (!restore) {
            const auto text = argument(seedAt);
            if (!start && text == "auto") {
                random = acquireSessionRandom();
            } else {
                std::uint32_t seed{};
                const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), seed);
                if (error != std::errc{} || end != text.data() + text.size())
                    throw std::runtime_error("Invalid unsigned 32-bit seed");
                random = SessionRandom(seed);
            }
        }
        const IcuData data{std::filesystem::path(argv[restore?5:seedAt+1])};
        std::vector<std::filesystem::path> directories;
        std::string locale="en";
        for (int i = packsAt; i < argc; ++i) {
            if(argument(i)=="--locale") {
                if(++i>=argc)throw std::runtime_error("Missing session inspection locale");
                locale=argument(i);
            } else directories.emplace_back(argv[i]);
        }
        const auto content = ContentSet::load(directories, &data);
        if(restore) {
            OnboardingProfile expected;
            const auto read=OnboardingProfiles(std::filesystem::path(argv[3])).load(argument(4),expected);
            if(!read.succeeded())throw std::runtime_error(std::string("Cannot read expected profile: ")+onboardingErrorCode(read.error));
            const auto bytes=Detail::readFile(std::filesystem::path(argv[2]),maxSessionRecordBytes);
            const auto restored=decodeSessionRecord(bytes,expected,content);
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
                const auto variant=argument(2);
                if(variant!="macos" && variant!="windows-linux")throw std::runtime_error("Unknown retail resource variant");
                Resources resources;resources.load(std::filesystem::path(argv[3]),variant=="macos"?ResourceVariant::MacOS:ResourceVariant::WindowsLinux);
                mask=loadSessionMask(resources,profile.gateway.defcon);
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
