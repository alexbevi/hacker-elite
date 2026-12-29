// SPDX-License-Identifier: GPL-3.0-or-later
#include "mail_scenario.h"
#include "ui/text_input_owner.h"

using namespace HackerElite;
namespace {
using Test::check;
using Test::require;

void run(Test::MailScenario &fixture) {
    auto *window = fixture.window;
    auto *renderer = fixture.renderer;
    const auto &base = fixture.base;
    {
        const auto props = SDL_CreateProperties();
        check(props != 0);
        {
            TextInputOwner second(*window);
            {
                TextInputOwner first(*window);
                first.start(props);
                require(first.owns(), "First editor did not own SDL input");
                second.start(props);
                first.stop();
                require(second.owns(), "Old editor stopped replacement input");
            }
            require(second.owns() && SDL_TextInputActive(window), "Editor destruction stopped its replacement");
        }
        require(!SDL_TextInputActive(window), "Last editor retained SDL input");
        SDL_DestroyProperties(props);
    }
    {
        auto shared = fixture.load();
        GameSession session;
        fixture.prepare(*shared, session);
        auto &model = *session.state();
        model.gateway.memory = 128;
        Test::resizeBank(model.gateway.files, model.gateway.memory);
        model.gateway.files = Test::placedFiles(128, {{{"File_Copier",2,3,0,0,1,1},40}});
        model.draft = {"Recipient", "Subject", "Body", model.gateway.files.at(0)->data, {{1, "Captured claim"}}};
        const auto seed = model.hosts.front();
        while (model.links.size() < 42) {
            auto host = seed;
            host.address = "composer-host-" + std::to_string(model.links.size());
            model.links.push_back(host.address);
            model.hosts.push_back(std::move(host));
        }
        model.validate(*shared->content);
        fixture.inspect("edit", *shared, session);
    }
    {
        auto shared = fixture.load();
        GameSession session;
        fixture.prepare(*shared, session);
        fixture.inspect("limits", *shared, session);
    }
    for (const auto variant : {"bad-title", "bad-tooltip", "bad-field-tip", "bad-scroll-tip"}) {
        auto shared = fixture.load(variant);
        GameSession session;
        fixture.prepare(*shared, session);
        fixture.inspect("failed_start", *shared, session);
    }
    for (const std::string variant : {"bad-clear-label", "translation"}) {
        auto shared = fixture.load(variant);
        GameSession session;
        fixture.prepare(*shared, session);
        auto &model = *session.state();
        model.draft = {"Kept", "Fields", "Body", model.gateway.files.at(0)->data};
        if (variant == "bad-clear-label") {
            fixture.inspect("failed_clear", *shared, session);
            continue;
        }
        fixture.translated("translated", *shared, session);
    }
    {
        auto shared = fixture.load();
        GameSession session;
        fixture.prepare(*shared, session);
        ButtonManager buttons;
        MessageBox messages(shared->data, buttons, shared->assets->fonts, *shared->content, "en", 1024, 768);
        auto token = std::make_shared<std::atomic_bool>(false);
        const auto foreign = buttons.add("foreign", {0, 0, 1, 1});
        {
            LocalFormPane composer(*renderer, *shared, *shared->content, buttons, messages,
                LocalFormPane::Draft{session, session.state()->draft}, [&] { return session.state() != nullptr; },
                0, "hacker-elite:mail-composer");
            buttons.highlight(buttons.get("sendmail_to"));
            composer.synchronizeInput();
            buttons.remove("sendmail_title");
            const auto replacement = buttons.add("sendmail_title", {0, 0, 1, 1});
            const auto before = encodeSessionRecord(*session.state(), *shared->content);
            composer.update(1);
            require(composer.takeError() && messages.visible() && !SDL_TextInputActive(window) &&
                        !composer.animating() && !composer.takeCommand() &&
                        encodeSessionRecord(*session.state(), *shared->content) == before,
                    "Registration loss retained editing or changed committed state");
            messages.close();
            composer.update(10000);
            require(!composer.takeError() && !messages.visible(), "Failed composer owner retried");
            composer.cancel();
            require(buttons.contains(replacement) && buttons.contains(foreign),
                    "Failed composer cancellation removed a replacement control");
            buttons.remove(replacement);
        }
        {
            LocalFormPane composer(*renderer, *shared, *shared->content, buttons, messages,
                LocalFormPane::Draft{session, session.state()->draft}, [&] { return !token->load(); },
                0, "hacker-elite:mail-composer");
            buttons.highlight(buttons.get("sendmail_to"));
            composer.synchronizeInput();
            require(SDL_TextInputActive(window), "Composer did not acquire text input");
            buttons.remove("sendmail_title");
            const auto replacement = buttons.add("sendmail_title", {0, 0, 1, 1});
            token->store(true);
            composer.synchronizeInput();
            composer.cancel();
            require(!SDL_TextInputActive(window) && buttons.contains(replacement) && buttons.contains(foreign),
                    "Canceled composer retained input or removed reused/foreign controls");
            buttons.remove(replacement);
        }
        require(buttons.drawing().size() == 1, "Composer teardown retained controls");
    }

    {
        auto shared = fixture.load();
        GameSession session;
        fixture.prepare(*shared, session);
        auto &model = *session.state();
        model.draft = {"Before", "Before subject", "Before body", model.gateway.files.at(0)->data,
                       {{1, "Previous mission claim"}}};
        fixture.inspect("prefill", *shared, session);
    }
    for (const auto &[variant, name] : std::array{
            std::pair{"", "retire"}, std::pair{"", "cancel"}, std::pair{"prefill-long", "long_reply"}}) {
        auto shared = fixture.load(variant);
        GameSession session;
        fixture.prepare(*shared, session);
        fixture.inspect(name, *shared, session);
    }
    {
        auto shared = fixture.load("compact-toolbar");
        GameSession session;
        fixture.prepare(*shared, session);
        fixture.inspect("reply_without_shortcut", *shared, session);
    }
    for (const auto variant : {"bad-prefill-subject", "bad-prefill-body", "bad-prefill-limit"}) {
        auto shared = fixture.load(variant);
        GameSession session;
        fixture.prepare(*shared, session);
        session.state()->draft = {"Kept", "subject", "body", {}, {{1, "Retained claim"}}};
        fixture.inspect("failed_reply", *shared, session);
    }
    for (const std::string variant : {"prefill-empty", "translation"}) {
        auto shared = fixture.load(variant);
        GameSession session;
        fixture.prepare(*shared, session);
        if (variant == "translation") session.state()->messages[0].sender = "training@example";
        session.state()->draft = {"Kept", "subject", "body", {}};
        fixture.inspect(variant == "translation" ? "translated_reply" : "empty_reply", *shared, session);
    }
    {
        auto shared = fixture.load("alternate");
        GameSession session;
        fixture.prepare(*shared, session);
        auto &model = *session.state();
        model.gateway.memory = 128;
        model.gateway.files = Test::placedFiles(128, {{{"First", 1, 2}, 40}, {{"Second", 2, 3}, 5}});
        require(ContentSet::load({base}, &shared->data).sha256() == shared->content->sha256(),
                "Composer replacement changed gameplay selection");
        fixture.inspect("replacement", *shared, session);
    }
    {
        auto shared = fixture.load({}, "alternate-composer");
        GameSession session;
        fixture.prepare(*shared, session);
        auto &model = *session.state();
        model.gateway.memory = 128;
        model.gateway.files = Test::placedFiles(128, {{{"Mission notes", 1, 2}, 40}});
        model.draft.attachment = model.gateway.files.atMemory(40)->data;
        model.validate(*shared->content);
        fixture.inspect("reload", *shared, session);
    }
    for (const auto *recipient : {"PLAYER", "internal@Uplink.net"}) {
        auto shared = fixture.load("send-handoff");
        GameSession session;
        fixture.prepare(*shared, session);
        auto &state = *session.state();
        state.draft = {recipient, "Handoff subject", "Handoff body", {}};
        using enum ScriptKind;
        fixture.inspect("send_handoff", *shared, session, {
            {"pending_count", {}, Integer, [&](auto) { return std::int64_t(state.mail->pending.size()); }},
            {"pending_body", {}, String, [&](auto) { return state.mail->pending.at(0).draft.body; }},
        });
    }
    for (const auto name : {"feature", "target"}) {
        try {
            auto shared = fixture.load(std::string("retired-") + name);
            throw std::logic_error("Retired composer provider accepted");
        } catch (const std::runtime_error &why) {
            require(std::string_view(why.what()).find(std::string_view(name) == "feature" ? "desktop-compose-v1" : "desktop.compose") != std::string_view::npos,
                    "Unexpected retired composer provider rejection");
        }
    }
}
} // namespace

int main(int argc, char **argv) {
    return Test::runMailScenarios(argc, argv, "composer", "mail_composer.lua", run);
}
