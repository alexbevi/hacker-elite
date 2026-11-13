// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/session_storage.h"
#include "game/session_creation.h"
#include "game/game_session.h"
#include "game/bank_loan_interest.h"
#include "content/content_set.h"
#include "resources/detail.h"
#include "session_output.h"
#include <charconv>
#include <iostream>

#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
#else
int main(int argc, char *argv[]) {
#endif
    try {
        using namespace HackerElite;
        const auto argument = [&](int i) { return Detail::pathString(std::filesystem::path(argv[i])); };
        const auto mode = argc > 1 ? argument(1) : "";
        const bool create = mode == "--create", save = mode == "--save-current", load = mode == "--load", open = mode == "--open";
        const int packsAt = create || open ? 7 : save ? 6 : 5;
        if ((!create && !save && !load && !open) || argc <= packsAt) {
            std::cerr << "Usage: hacker-elite-session-storage-probe --load PROFILE_DIRECTORY NAME ICU_DATA_FILE PACK...\n"
                         "       hacker-elite-session-storage-probe --create PROFILE_DIRECTORY NAME MASK_TIFF SEED ICU_DATA_FILE PACK...\n"
                         "       hacker-elite-session-storage-probe --save-current PROFILE_DIRECTORY NAME EXPECTED_GENERATION ICU_DATA_FILE PACK...\n"
                         "       hacker-elite-session-storage-probe --open PROFILE_DIRECTORY NAME MASK_TIFF SEED ICU_DATA_FILE PACK...\n"
                         "Add --locale LOCALE after pack directories for inspection.\n";
            return 2;
        }
        const IcuData data{std::filesystem::path(argv[packsAt - 1])};
        std::vector<std::filesystem::path> packs;
        std::string locale = "en";
        for (int i = packsAt; i < argc; ++i) {
            if (argument(i) == "--locale") {
                if (++i >= argc) throw std::runtime_error("Missing inspection locale");
                locale = argument(i);
            } else packs.emplace_back(argv[i]);
        }
        const auto content = ContentSet::load(packs, &data);
        const auto directory = std::filesystem::path(argv[2]);
        OnboardingProfile profile;
        const auto read = OnboardingProfiles(directory).load(argument(3), profile);
        if (!read.succeeded()) throw std::runtime_error(std::string("Cannot read checkpoint: ") + onboardingErrorCode(read.error));
        const SessionStorage storage(directory);
        const auto unsignedArgument = [&](int index) {
            const auto text = argument(index);
            std::uint32_t value{};
            const auto [end, error] = std::from_chars(text.data(), text.data() + text.size(), value);
            if (error != std::errc{} || end != text.data() + text.size()) throw std::runtime_error("Invalid unsigned 32-bit argument");
            return value;
        };
        const auto makeNew = [&](ScriptCancellation cancellation) {
            const auto mask = std::filesystem::path(argv[4]);
            return createSession(content, profile, decodeTiff(Detail::readFile(mask, Detail::maxResourceBytes), Detail::pathString(mask)),
                SessionRandom(unsignedArgument(5)), std::move(cancellation));
        };
        if (open) {
            GameSession session;
            auto opening = prepareSession(storage, content, profile, makeNew);
            auto output = Probe::sessionOutput(*opening.state(), content, locale);
            const auto result = session.publish(opening, content);
            output["generation"] = session.state()->generation;
            output["opening"] = {{"origin", result.origin == SessionOrigin::Created ? "created" : "restored"},
                {"recovered", result.recovered}, {"cleanup_error", result.cleanup.value()}};
            std::cout << output.dump(2) << '\n'; return 0;
        }
        auto previous = storage.load(profile, content);
        if (load && !previous) { std::cout << "{\"found\":false}\n"; return 0; }
        SessionState state;
        if (create) {
            if (previous) throw SessionStorageError(SessionStorageCode::Stale);
            state = makeNew({});
        } else {
            if (!previous || (save && previous->state.generation != unsignedArgument(4))) throw SessionStorageError(SessionStorageCode::Stale);
            state = std::move(previous->state);
        }
        if (save) state = prepareLoanInterestSchedule(content, state);
        auto output = Probe::sessionOutput(state, content, locale);
        std::optional<SessionPublication> published;
        if (!load) published = storage.save(state, content);
        output["generation"] = state.generation;
        output["found"] = true;
        output["storage"] = {{"slot", published ? published->slot : previous->slot}, {"recovered", previous && previous->recovered},
            {"cleanup_error", published ? published->cleanup.value() : 0}};
        std::cout << output.dump(2) << '\n';
        return 0;
    } catch (const HackerElite::SessionStorageError &error) {
        std::cerr << "Session storage: " << error.what();
        if (error.record) std::cerr << " (" << HackerElite::sessionRecordCode(*error.record) << ')';
        if (error.system) std::cerr << ": " << error.system.message();
        if (error.cleanup) std::cerr << "; staging cleanup: " << error.cleanup.message();
        std::cerr << '\n'; return 1;
    } catch (const std::exception &error) { std::cerr << "Session storage: " << error.what() << '\n'; return 1; }
}
