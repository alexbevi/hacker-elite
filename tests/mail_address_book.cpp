// SPDX-License-Identifier: GPL-3.0-or-later
#include "mail_scenario.h"
#include "ui/mail_picker.h"

using namespace HackerElite;
namespace {
using Test::require;

void run(Test::MailScenario &fixture) {
    const auto contacts = [&](GameSession &session, const CatalogLoginData &shared, std::vector<std::string> values) {
        auto &model = *session.state();
        require(!model.missions.empty() && model.missionBoard, "Contact fixture needs the initial mission and board");
        const auto original = model.missions.front();
        model.missions.clear();
        for (std::size_t i = 0; i < values.size(); ++i) {
            auto mission = original;
            mission.id = static_cast<std::uint32_t>(model.missionBoard->nextMissionId++);
            mission.contact = values[i];
            mission.details.arguments["contact"] = values[i];
            model.missions.push_back(std::move(mission));
        }
        model.validate(*shared.content);
    };
    {
        auto shared = fixture.load();
        GameSession session;
        fixture.prepare(*shared, session);
        contacts(session, *shared, {"first", "second", "first"});
        auto &model = *session.state();
        model.draft = {"Before", "Subject", "Body", model.gateway.files.at(0)->data};
        fixture.inspect("contacts", *shared, session, {
            {"swap_contacts", {}, ScriptKind::Nil, [&](auto) -> ScriptValue {
                std::swap(model.missions.at(0), model.missions.at(1));
                return {};
            }},
        });
    }
    for (const std::string variant : {"", "translation"}) {
        auto shared = fixture.load(variant);
        GameSession session;
        fixture.prepare(*shared, session);
        contacts(session, *shared, {});
        session.state()->draft.to = "Kept";
        fixture.inspect(variant.empty() ? "empty_contacts" : "translated_empty_contacts", *shared, session);
    }
    for (const auto variant : {"bad-row", "bad-tooltip", ""}) {
        auto shared = fixture.load(variant);
        GameSession session;
        fixture.prepare(*shared, session);
        contacts(session, *shared, {"one", "two"});
        fixture.inspect(*variant ? "bad_contacts" : "lost_registration", *shared, session);
    }
    for (const std::string variant : {"choose-bad-glyph", "translation"}) {
        auto shared = fixture.load(variant);
        GameSession session;
        fixture.prepare(*shared, session);
        session.state()->draft.to = "Kept";
        if (variant == "translation") {
            contacts(session, *shared, {"value e\u0301"});
            fixture.translated("translated_contact", *shared, session);
        } else {
            contacts(session, *shared, {"\U0010ffff"});
            fixture.inspect("bad_contact", *shared, session);
        }
    }
    {
        auto shared = fixture.load();
        GameSession session;
        fixture.prepare(*shared, session);
        contacts(session, *shared, {"chosen"});
        fixture.inspect("reply_contact", *shared, session);
    }
    {
        auto shared = fixture.load();
        ButtonManager buttons;
        const auto value = shared->content->catalogs().format("en",
                                                   "hacker-elite:desktop.compose.address.contact",
                                                   {{"value", std::string("contact")}});
        auto label = prepareRemoteText(shared->data, shared->assets->fonts, value, RemoteTextStyle::Button,
                                       {578, 210, 140, 15}, true);
        const auto foreign = buttons.add("foreign", {0, 0, 1, 1});
        std::shared_ptr<Button> reused;
        {
            MailPicker picker(*fixture.renderer, shared->assets->fonts, shared->assets->theme, buttons,
                              {"sendmail_addressbook", {578, 210, 140, 15}, 20}, {{0, std::move(label), {}, 0}}, 0,
                              [](std::size_t) {});
            auto original = buttons.get("sendmail_addressbook 0");
            buttons.remove(original);
            reused = buttons.add("sendmail_addressbook 0", {0, 0, 1, 1});
        }
        require(buttons.contains(foreign) && buttons.contains(reused) && buttons.drawing().size() == 2,
                "Picker teardown removed reused or unrelated controls");
    }
}
} // namespace

int main(int argc, char **argv) {
    return Test::runMailScenarios(argc, argv, "address", "mail_pickers.lua", run);
}
