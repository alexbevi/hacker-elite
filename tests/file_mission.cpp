// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/file_mission.h"
#include "debug/log.h"
#include <iostream>
#include <limits>
#include <source_location>

namespace {
using namespace HackerElite;
void require(bool ok, const char *why) {
    if (!ok) throw std::runtime_error(why);
}
template <class F>
void rejects(F operation, std::string_view part = {}, std::source_location at = std::source_location::current()) {
    try {
        operation();
    } catch (const std::exception &why) {
        const std::string_view text(why.what());
        require(text.find("mission-private-marker") == text.npos, "Provider diagnostic leaked private text");
        require(text.find(part) != text.npos, "Unexpected file-mission failure");
        return;
    }
    throw std::runtime_error("Expected file-mission rejection at line " + std::to_string(at.line()));
}
void run(const std::filesystem::path &data, const std::filesystem::path &base, const std::filesystem::path &root,
         const std::filesystem::path &example) {
    const IcuData icu(data);
    const auto content = ContentSet::load({base}, &icu);
    FileMissionRule rule(content);
    SessionMission mission;
    mission.id = 7;
    mission.type = 1;
    mission.contact = "internal@Uplink.net";
    mission.data = "Uplink test data";
    mission.description = {
        "org.hackerelite.base:session.initialize", "org.hackerelite.base:session.mission.test.description", {}};
    const MissionClaim english{mission.id, formatSessionText(content, "en", mission.description)};
    SessionDraft mail{mission.contact, "An arbitrary subject", "Before\n" + english.description + "\nAfter", {}};
    using Outcome = FileMissionOutcome;
    require(rule.evaluate(mission, mail, english) == Outcome::MissingFile, "Missing attachment was accepted");
    const FileData file{mission.data, 1, 6, 0, 0, 1, 0};
    mail.attachment = file;
    require(rule.evaluate(mission, mail, english) == Outcome::Completed, "Native test file was rejected");
    mail.subject = "Mission NOT completed";
    require(rule.evaluate(mission, mail, english) == Outcome::Completed, "Subject became a success condition");
    const auto original = mail;
    for (const auto recipient : {"internal@uplink.net", "internal@Uplink.net ", "unknown", ""}) {
        mail.to = recipient;
        require(rule.evaluate(mission, mail, english) == Outcome::Unmatched, "Recipient was normalized or ignored");
    }
    mail = original;
    for (const auto body : {"", "I have completed it", "uplink Test Mission -\nSteal data from a file server",
                            "Uplink Test Mission -\r\nSteal data from a file server"}) {
        mail.body = body;
        require(rule.evaluate(mission, mail, english) == Outcome::Unmatched, "Body matching lost exact bytes");
    }
    mail = original;
    for (const auto title : {"Uplink Test Data", "Uplink test data ", "other"}) {
        mail.attachment->title = title;
        require(rule.evaluate(mission, mail, english) == Outcome::MissingFile, "File title was normalized or ignored");
    }
    mail = original;
    for (const auto level : {1, 4, INT32_MAX}) {
        mail.attachment->encrypted = level;
        require(rule.evaluate(mission, mail, english) == Outcome::EncryptedFile, "Positive encryption was accepted");
    }
    mail = original;
    mail.attachment = FileData{mission.data, 2, 0, 0, 9, 17.5f, 42};
    require(rule.evaluate(mission, mail, english) == Outcome::Completed,
            "Default added a type, size, compression, version or software restriction");
    mail.attachment.reset();
    mail.body = "Unrelated body";
    require(rule.evaluate(mission, mail, english) == Outcome::Unmatched, "Attachment was checked before the claim");
    mail = original;
    mission.data = "ALL";
    mail.attachment.reset();
    require(rule.evaluate(mission, mail, english) == Outcome::Unsupported,
            "ALL became a fabricated single-file result");
    mail.body.clear();
    require(rule.evaluate(mission, mail, english) == Outcome::Unmatched, "ALL bypassed mission matching");
    mission.data = file.title;
    mail = original;
    const MissionClaim literal{mission.id, "[Mission].*(100%)"};
    mail.body = literal.description;
    require(rule.evaluate(mission, mail, literal) == Outcome::Completed, "Claim was interpreted as a Lua pattern");
    mail.body = "MANY OTHER CHARACTERS";
    require(rule.evaluate(mission, mail, literal) == Outcome::Unmatched, "Pattern characters matched arbitrary text");
    const MissionClaim unicode{mission.id, "Mission é e\xcc\x81 日本語"};
    mail.body = "\n" + unicode.description + "\n";
    require(rule.evaluate(mission, mail, unicode) == Outcome::Completed, "UTF-8 claim did not match intact bytes");
    mail.body = "Mission é é 日本語";
    require(rule.evaluate(mission, mail, unicode) == Outcome::Unmatched, "Matching silently normalized draft bytes");
    const MissionClaim empty{mission.id, ""};
    require(rule.evaluate(mission, mail, empty) == Outcome::Completed,
            "Empty native description lost strstr semantics");
    mail.body.assign(32768, 'x');
    mail.body.replace(0, english.description.size(), english.description);
    require(rule.evaluate(mission, mail, english) == Outcome::Completed, "Maximum draft body was truncated");

    const auto translated = ContentSet::load({base, root / "translation"}, &icu);
    require(content.sha256() == translated.sha256(), "Catalog contribution changed gameplay identity");
    FileMissionRule translatedRule(translated);
    require(formatSessionText(translated, "en", mission.description) != english.description,
            "Translation fixture did not replace the current description");
    mail = original;
    require(translatedRule.evaluate(mission, mail, english) == Outcome::Completed,
            "Changed catalog invalidated a previously captured claim/body");
    const MissionClaim french{mission.id, formatSessionText(translated, "en", mission.description)};
    mail.body = "Réponse\n" + french.description;
    require(rule.evaluate(mission, mail, french) == Outcome::Completed,
            "Returning to the original locale invalidated the translated claim/body");
    require(rule.evaluate(mission, mail, english) == Outcome::Unmatched, "Evaluation retranslated a captured claim");

    mail = original;
    rejects([&] { rule.evaluate(mission, mail, {mission.id + 1, english.description}); });
    rejects([&] { rule.evaluate(mission, mail, {0, english.description}); });
    mission.type = 2;
    rejects([&] { rule.evaluate(mission, mail, english); });
    mission.type = 1;
    for (const auto field : {&mail.to, &mail.body}) {
        const auto old = *field;
        *field = std::string("private\0text", 12);
        rejects([&] { rule.evaluate(mission, mail, english); });
        *field = "\xff";
        rejects([&] { rule.evaluate(mission, mail, english); });
        field->assign(field == &mail.to ? 128 : 32769, 'x');
        rejects([&] { rule.evaluate(mission, mail, english); });
        *field = old;
    }
    rejects([&] { rule.evaluate(mission, mail, {mission.id, std::string(32769, 'x')}); });
    mail.attachment->encrypted = -1;
    rejects([&] { rule.evaluate(mission, mail, english); });
    mail = original;
    mail.attachment->version = std::numeric_limits<float>::quiet_NaN();
    rejects([&] { rule.evaluate(mission, mail, english); });
    mail = original;
    require(rule.checkActive() && rule.evaluate(mission, mail, english) == Outcome::Completed,
            "Invalid caller input retired a healthy provider");

    const auto customContent = ContentSet::load({base, example}, &icu);
    require(customContent.sha256() != content.sha256(), "Replacement did not change gameplay identity");
    FileMissionRule custom(customContent);
    require(custom.evaluate(mission, mail, english) == Outcome::Rejected,
            "Custom version rule fell back to the default");
    mail.attachment->version = 2;
    require(custom.evaluate(mission, mail, english) == Outcome::Completed, "Custom version-2 data was rejected");
    mail.attachment->compressed = 1;
    require(custom.evaluate(mission, mail, english) == Outcome::Rejected,
            "Compression metadata did not reach custom rule");
    mail.attachment->compressed = 0;
    mail.attachment->type = 2;
    require(custom.evaluate(mission, mail, english) == Outcome::Rejected, "Type metadata did not reach custom rule");
    mail.attachment->type = 1;
    mail.attachment->size = 5;
    require(custom.evaluate(mission, mail, english) == Outcome::Rejected, "Size metadata did not reach custom rule");
    mail.attachment->size = 6;
    mail.attachment->softwareType = 1;
    require(custom.evaluate(mission, mail, english) == Outcome::Rejected,
            "Software metadata did not reach custom rule");
    mail = original;
    for (const auto variant :
         {"unknown", "nil", "type", "error", "budget", "heap", "host", "pattern", "large-query", "invalid-query"}) {
        const auto selected = ContentSet::load({base, root / variant}, &icu);
        FileMissionRule broken(selected);
        rejects([&] { broken.evaluate(mission, mail, english); }, "org.example.flow");
        require(!broken.checkActive(), "Failed provider remained active");
        rejects([&] { broken.evaluate(mission, mail, english); }, "inactive");
        require(mail.to == original.to && mail.body == original.body && mail.attachment == original.attachment,
                "Failure changed caller's accepted mail");
    }
    for (const auto variant : {"signature", "schema", "feature", "module"})
        rejects([&] {
            const auto selected = ContentSet::load({base, root / variant}, &icu);
            FileMissionRule broken(selected);
        });
    auto token = std::make_shared<std::atomic_bool>(false);
    FileMissionRule cancelled(content, token);
    token->store(true);
    rejects([&] { cancelled.evaluate(mission, mail, english); }, "inactive");
    require(!cancelled.checkActive(), "Cancelled provider remained active");
    std::cout << "Native file acceptance, captured claims, selected replacement and failure contracts passed\n";
}
} // namespace
#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
#else
int main(int argc, char *argv[]) {
#endif
    try {
        if (argc != 5 && argc != 6) return 2;
        if (argc == 6) {
            if (std::filesystem::path(argv[5]) != "--debug") return 2;
            HackerElite::Debug::configure({3, std::uint64_t{1} << static_cast<unsigned>(HackerElite::Debug::Component::Mission)});
        }
        run(std::filesystem::path(argv[1]), std::filesystem::path(argv[2]), std::filesystem::path(argv[3]),
            std::filesystem::path(argv[4]));
        return 0;
    } catch (const std::exception &why) {
        std::cerr << why.what() << '\n';
        return 1;
    }
}
