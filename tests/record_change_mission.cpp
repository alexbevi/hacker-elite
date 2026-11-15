// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/record_change_mission.h"
#include <atomic>
#include <iostream>
#include <source_location>

namespace {
using namespace HackerElite;
using Outcome = RecordChangeOutcome;
void require(bool ok, std::string_view reason) { if (!ok) throw std::runtime_error(std::string(reason)); }
template<class F> void rejects(F operation, std::source_location at = std::source_location::current()) {
    try { operation(); }
    catch (const std::exception &error) {
        require(std::string_view(error.what()).find("record-claim-private-marker") == std::string_view::npos,
                "Provider error leaked private text");
        return;
    }
    throw std::runtime_error("Expected rejection at line " + std::to_string(at.line()));
}
void run(const std::filesystem::path &data, const std::filesystem::path &base, const std::filesystem::path &root) {
    const IcuData icu(data);
    const auto content = ContentSet::load({base}, &icu);
    SessionMission mission;
    mission.id = 41; mission.type = 4; mission.target = "Academic"; mission.contact = "contact@Employer";
    mission.recordChange = SessionRecordChange{"Alias; Person", "University", "physics", "CLASS 1"};
    const SessionDraft mail{mission.contact, "Subject", "Reply\nCaptured claim\nEND", {}, {}};
    const MissionClaim claim{mission.id, "Captured claim"};
    std::optional<RecordBank> bank{std::in_place};
    const auto first = bank->append({{"Name", "Alias. Person"}, {"University", "Physics, Class 1"}, {"Other", "None"}});
    bank->append({{"Name", "Alias. Person"}, {"University", "Wrong duplicate"}});
    bank->append({{"Name", "Missing Field"}, {"Other", "Physics, Class 1"}});
    bank->append({{"Name", "Empty Field"}, {"University", ""}});
    bank->append({{"Name", "Padded Name "}, {"University", "Physics, Class 1"}});
    bank->append({{"Name", "Unicode"}, {"University", "Résumé\r\nCLASS 1"}});
    bank->append({{"Name", "Overlap"}, {"University", "Ababa"}});
    bank->append({{"Name", "Missing Field"}, {"University", "Physics, Class 1"}});
    struct Vector { std::string record, field, a, b; Outcome expected; };
    const std::vector<Vector> vectors{
        {"Alias; Person", "University", "physics", "CLASS 1", Outcome::Completed},
        {"Alias. Person", "University", "CLASS 1", "physics", Outcome::Completed},
        {"Alias. Person", "University", "phys", "sics", Outcome::Completed},
        {"Alias. Person", "University", "", "", Outcome::Completed},
        {"Alias. Person", "University", "", "missing", Outcome::Unchanged},
        {"Alias. Person", "University", "physics", "class 2", Outcome::Unchanged},
        {"Alias. Person", "University", "Wrong duplicate", "", Outcome::Unchanged},
        {"alias. Person", "University", "physics", "class 1", Outcome::Unsupported},
        {"Alias; Person", "university", "physics", "class 1", Outcome::Unchanged},
        {"Missing", "University", "", "", Outcome::Unsupported},
        {"Missing Field", "University", "", "", Outcome::Unchanged},
        {"Empty Field", "University", "", "", Outcome::Completed},
        {"Empty Field", "University", "physics", "", Outcome::Unchanged},
        {"Padded Name", "University", "physics", "class 1", Outcome::Unsupported},
        {"Padded Name ", "University", "physics", "class 1", Outcome::Completed},
        {"Unicode", "University", "Résumé", "class 1", Outcome::Completed},
        {"Unicode", "University", "RÉSUMÉ", "class 1", Outcome::Unchanged},
        {"Unicode", "University", "mé\r\ncl", "", Outcome::Completed},
        {"Overlap", "University", "ABA", "BAB", Outcome::Completed},
        {"Overlap", "University", "ababa ", "", Outcome::Unchanged},
    };
    for (const auto &v : vectors) {
        auto input = mission; input.recordChange = SessionRecordChange{v.record, v.field, v.a, v.b};
        try {
            require(evaluateRecordChange(content, input, mail, claim, bank) == v.expected,
                    "Native record/field/ASCII-substring vector differs");
        } catch (const std::exception &) {
            throw std::runtime_error("Record-change vector failed: " + std::to_string(&v - vectors.data()));
        }
    }
    require(evaluateRecordChange(content, mission, mail, claim, {}) == Outcome::Unsupported &&
                evaluateRecordChange(content, mission, mail, claim, RecordBank{}) == Outcome::Unsupported,
            "Unavailable computer or known empty bank became success");
    auto unrelated = mail; unrelated.to = "CONTACT@Employer";
    require(evaluateRecordChange(content, mission, unrelated, claim, {}) == Outcome::Unmatched,
            "Recipient matching changed case or examined an unrelated bank");
    unrelated = mail; unrelated.body = "captured claim";
    require(evaluateRecordChange(content, mission, unrelated, claim, bank) == Outcome::Unmatched,
            "Claim description became case insensitive");
    bank->setField(first, "University", "New data");
    require(evaluateRecordChange(content, mission, mail, claim, bank) == Outcome::Unchanged,
            "Fresh query retained an earlier field value");
    bank->setField(first, "University", "Physics, Class 1");
    bank->setField(first, "University", std::string(32768, 'A'));
    auto large = mission; large.recordChange->firstFragment = "aa"; large.recordChange->secondFragment = "A";
    try {
        require(evaluateRecordChange(content, large, mail, claim, bank) == Outcome::Completed,
                "Maximum-size field predicate differs");
    } catch (const std::exception &) { throw std::runtime_error("Maximum-size field evaluation failed"); }
    bank->setField(first, "University", "Physics, Class 1");
    const auto selected = [&](std::string_view name) { return ContentSet::load({base, root / name}, &icu); };
    for (const auto name : {"custom", "fresh", "observations"}) {
        const auto custom = selected(name);
        for (int i = 0; i < 2; ++i)
            require(evaluateRecordChange(custom, mission, mail, claim, bank) == Outcome::Completed,
                    "Selected replacement, scoped observations or fresh VM failed");
    }
    require(evaluateRecordChange(selected("custom"), mission, mail, claim, {}) == Outcome::Completed &&
                evaluateRecordChange(selected("reject"), mission, mail, claim, bank) == Outcome::Rejected,
            "Custom policy fell back to the default predicate");
    for (const auto name : {"feature", "schema", "signature", "extra-export", "no-gameplay", "failure", "module",
                           "module-host", "invalid", "type", "budget", "heap", "host-budget", "missing-record", "field-arity",
                           "other-computer", "mutation", "long-query", "nul-query", "utf8-query", "missing-field"})
        rejects([&] { evaluateRecordChange(selected(name), mission, mail, claim, bank); });
    rejects([&] { evaluateRecordChange(selected("no-bank"), mission, mail, claim, {}); });
    const auto cancelled = std::make_shared<std::atomic_bool>(true);
    rejects([&] { evaluateRecordChange(content, mission, mail, claim, bank, cancelled); });
    auto badClaim = claim; ++badClaim.mission;
    rejects([&] { evaluateRecordChange(content, mission, mail, badClaim, bank); });
    for (const auto kind : {1u, 2u, 3u}) {
        auto bad = mission; bad.type = kind;
        rejects([&] { evaluateRecordChange(content, bad, mail, claim, bank); });
    }
    auto bad = mission; bad.recordChange.reset();
    rejects([&] { evaluateRecordChange(content, bad, mail, claim, bank); });
    bad = mission; bad.data = "Invented file";
    rejects([&] { evaluateRecordChange(content, bad, mail, claim, bank); });
    bad = mission; bad.recordChange->firstFragment = std::string(64, 'x');
    rejects([&] { evaluateRecordChange(content, bad, mail, claim, bank); });
    bad = mission; bad.recordChange->record = std::string(1, char(0xff));
    rejects([&] { evaluateRecordChange(content, bad, mail, claim, bank); });
    std::cout << vectors.size() << " independent record-change vectors, custom predicates and scoped failure checks passed\n";
}
}
#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
#else
int main(int argc, char *argv[]) {
#endif
    try { if (argc != 4) return 2; run(argv[1], argv[2], argv[3]); return 0; }
    catch (const std::exception &e) { std::cerr << e.what() << '\n'; return 1; }
}
