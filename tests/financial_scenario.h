// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "desktop_input.h"
#include "resources/detail.h"

namespace HackerElite::Test::Scenario {
class FinancialScenario {
    DesktopInput input;
    GameSession &session;
    const CatalogLoginData &shared;
    const std::filesystem::path &root;
    Snapshots<RemotePrincipal> principals;
    Snapshots<std::vector<std::uint8_t>> records;

public:
    FinancialScenario(SDL_Renderer &renderer, Desktop &desktop, std::uint32_t &now, GameSession &game,
                 const CatalogLoginData &login, const std::filesystem::path &files)
        : input{&renderer, SDL_GetRenderWindow(&renderer), &desktop, now, {}},
          session(game), shared(login), root(files) {}

    void run(std::string_view entry, std::initializer_list<ScriptValue> args,
             std::vector<ScriptHostFunction> extra = {}, const std::string &script = "bank_menu") {
        auto host = input.bindings(shared.assets->theme, root, "");
        host.insert(host.end(), {
            {"highlighted", {String}, Boolean, [this](Args a) {
                const auto button = input.desktop->buttons().get(text(a[0]));
                return button && input.desktop->buttons().highlighted() == button;
            }},
            {"select_manifest", {String, String}, Nil, [this](Args a) -> ScriptValue {
                const auto pack = root / leaf(text(a[0]));
                std::filesystem::copy_file(pack / (leaf(text(a[1])) + ".json"), pack / "manifest.json",
                                           std::filesystem::copy_options::overwrite_existing);
                return {};
            }},
            {"time", {}, Integer, [this](Args) { return std::int64_t(input.now); }},
            {"pause", {Boolean}, Nil, [this](Args a) -> ScriptValue {
                session.state()->speed = std::get<bool>(a[0]) ? 0 : 1;
                return {};
            }},
            {"different_pixels", {Integer, Integer, Integer, Integer, Integer}, Integer, [this](Args a) {
                return input.count(a, [&](int r, int g, int b) {
                    return ((r << 16) | (g << 8) | b) != number(a[4]);
                });
            }},
            {"connected", {}, Boolean, [this](Args) { return session.state()->connected; }},
            {"principal", {}, Integer, [this](Args) -> std::int64_t {
                const auto *current = session.remotePrincipal();
                return current ? principals.capture(*current) : 0;
            }},
            {"login", {}, String, [this](Args) {
                const auto *current = session.remotePrincipal();
                return current ? current->name : std::string{};
            }},
            {"security", {}, Integer, [this](Args) -> std::int64_t {
                const auto *current = session.remotePrincipal();
                return current ? current->security : -1;
            }},
            {"has_account", {}, Boolean, [this](Args) { return session.remoteBankAccount().has_value(); }},
            {"owner", {}, String, [this](Args) { return session.remoteBankAccount().value().owner; }},
            {"balance", {}, Integer, [this](Args) { return std::int64_t(session.remoteBankAccount().value().balance); }},
            {"loan", {}, Integer, [this](Args) { return std::int64_t(session.remoteBankAccount().value().loan); }},
            {"record", {}, Integer, [this](Args) {
                return records.capture(encodeSessionRecord(*session.state(), *shared.content));
            }},
        });
        host.insert(host.end(), std::make_move_iterator(extra.begin()), std::make_move_iterator(extra.end()));
        const auto bytes = Detail::readFile(root / (script + ".lua"), maxScriptSourceBytes);
        ScriptProgram suite(std::string(bytes.begin(), bytes.end()), script, std::move(host),
                            {.instructions = 500000, .hostCalls = 32768});
        std::get<std::monostate>(suite.invoke(entry, args));
    }
};
} // namespace HackerElite::Test::Scenario
