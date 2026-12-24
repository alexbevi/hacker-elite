// SPDX-License-Identifier: GPL-3.0-or-later
#include "mail_scenario.h"

using namespace HackerElite;
namespace {

void run(Test::MailScenario &fixture) {
    const auto inventory = [&](GameSession &session, const CatalogLoginData &shared) {
        auto &model = *session.state();
        model.gateway.memory = 128;
        model.gateway.files = Test::placedFiles(model.gateway.memory,
            {{{"A",1,2,4,1,2.f,0},40}, {{"B",2,3,0,0,1.f,1},5}, {{"A",2,1,0,0,1.f,1},20}});
        model.draft = {"Before", "Subject", "Body", model.gateway.files.atMemory(6)->data, {{1, "Retained claim"}}};
        model.validate(*shared.content);
    };
    const auto themed = [&](std::string_view variant = {}) {
        auto shared = fixture.load(variant);
        shared->assets->theme.load(
            "NAME: Mail buttons\nAUTHOR: Tests\nCOMMENT: Distinct state colors\n"
            "ButtonNormalA 0 0 1\nButtonNormalB 0 0 1\n"
            "ButtonHighlightedA 1 0 0\nButtonHighlightedB 1 0 0\n"
            "ButtonClickedA 0 1 0\nButtonClickedB 0 1 0\n");
        return shared;
    };
    {
        auto shared = themed();
        GameSession session;
        fixture.prepare(*shared, session);
        inventory(session, *shared);
        auto &state = *session.state();
        auto &files = state.gateway.files;
        const auto source = files.at(0)->data;
        fixture.inspect("files", *shared, session, {
            {"copied", {}, ScriptKind::Boolean, [&](auto) {
                const auto saved = decodeSessionRecord(encodeSessionRecord(state, *shared->content), state.profile,
                                                       *shared->content);
                return saved.draft.attachment == source && saved.gateway.files == files;
            }},
            {"erase_source", {}, ScriptKind::Boolean, [&](auto) { return files.erase(files.at(0)->id); }},
        });
    }
    for (const std::string variant : {"", "translation"}) {
        auto shared = themed(variant);
        GameSession session;
        fixture.prepare(*shared, session);
        session.state()->gateway.files.format();
        fixture.inspect(variant.empty() ? "empty_files" : "translated_empty_files", *shared, session);
    }
    for (const auto variant : {"bad-row", "bad-tooltip"}) {
        auto shared = fixture.load(variant);
        GameSession session;
        fixture.prepare(*shared, session);
        inventory(session, *shared);
        fixture.inspect("bad_files", *shared, session);
    }
    for (const std::string variant : {"bad-attachment", "translation"}) {
        auto shared = fixture.load(variant);
        GameSession session;
        fixture.prepare(*shared, session);
        inventory(session, *shared);
        if (variant == "translation") {
            fixture.translated("translated_file", *shared, session);
        } else {
            session.state()->draft.attachment.reset();
            fixture.inspect("bad_file", *shared, session);
        }
    }
    for (const bool missing : {false, true}) {
        auto shared = fixture.load();
        GameSession session;
        fixture.prepare(*shared, session);
        inventory(session, *shared);
        auto &state = *session.state();
        fixture.inspect(missing ? "missing_file" : "changed_file", *shared, session, {
            {"change_bank", {}, ScriptKind::Nil, [&](auto) -> ScriptValue {
                auto &files = state.gateway.files;
                Test::editFile(files, 1, [](FileData &file) { file.title = "Changed"; });
                if (!missing) files.insert({"B", 2, 1, 0, 0, 3.f, 1}, 2);
                return {};
            }},
            {"version", {}, ScriptKind::Integer, [&](auto) { return std::int64_t(state.draft.attachment.value().version); }},
        });
    }
    {
        auto shared = fixture.load();
        GameSession session;
        fixture.prepare(*shared, session);
        inventory(session, *shared);
        fixture.inspect("reply_file", *shared, session);
    }
    {
        auto shared = fixture.load();
        GameSession session;
        fixture.prepare(*shared, session);
        auto &model = *session.state();
        model.gateway.memory = 512;
        Test::resizeBank(model.gateway.files, model.gateway.memory);
        model.gateway.files.format();
        for (unsigned i = 0; i < 256; ++i)
            model.gateway.files.insert({"F" + std::to_string(i),2,1,0,0,1.f,1},i * 2);
        model.validate(*shared->content);
        fixture.inspect("maximum", *shared, session);
    }
}
} // namespace

int main(int argc, char **argv) {
    return Test::runMailScenarios(argc, argv, "files", "mail_pickers.lua", run);
}
