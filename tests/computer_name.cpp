// SPDX-License-Identifier: GPL-3.0-or-later
#include "content/content_set.h"
#include "game/session_creation.h"
#include <filesystem>
#include <iostream>
#include <stdexcept>

using namespace HackerElite;
namespace {
void require(bool value, const char *message) {
    if (!value)
        throw std::runtime_error(message);
}
template <class F> void rejects(F operation) {
    try {
        operation();
    } catch (const std::exception &) {
        return;
    }
    throw std::runtime_error("Expected computer-name rejection");
}
void run(const IcuData &data, const std::filesystem::path &base, const std::filesystem::path &fixtures) {
    const auto content = ContentSet::load({base}, &data);
    const SessionText bank{"org.hackerelite.base:session.initialize", "org.hackerelite.base:session.host.bank", {}};
    const auto original = bank;
    require(queryComputerName(content, bank) == "Uplink International Bank", "Default bank name changed");
    auto internal = bank;
    internal.key = "org.hackerelite.base:session.host.internal";
    require(queryComputerName(content, internal) == "Uplink Internal Services System", "Internal name changed");
    auto unknown = bank;
    unknown.key = "org.hackerelite.base:session.host.public";
    require(queryComputerName(content, unknown).empty(), "Unsupported computer acquired a guessed identity");
    const auto translated = ContentSet::load({base, fixtures / "translation"}, &data);
    require(translated.sha256() == content.sha256(), "Catalog replacement changed gameplay identity");
    require(formatSessionText(translated, "en", bank) == "Translated bank label", "Translation fixture was ignored");
    require(formatSessionText(content, "en-xa", bank) != "Uplink International Bank",
            "Pseudo label fixture was ignored");
    require(queryComputerName(translated, bank) == queryComputerName(content, bank), "Catalog supplied raw identity");
    const auto custom = ContentSet::load({base, fixtures / "custom"}, &data);
    require(custom.sha256() != content.sha256(), "Computer data did not affect gameplay identity");
    require(queryComputerName(custom, bank) == "Banque privée", "Selected computer data was ignored");
    require(queryComputerName(custom, bank) == "Banque privée", "Lookup retained module-local state");
    auto customKey = bank;
    customKey.key = "org.example.flow:sample.text";
    require(queryComputerName(custom, customKey) == "Banque privée", "Selected provider's own name key was rejected");
    for (const auto name : {"unknown", "limit", "utf8-limit"}) {
        const auto selected = ContentSet::load({base, fixtures / name}, &data);
        const auto value = queryComputerName(selected, bank);
        require(name == std::string_view("unknown") ? value.empty() : value.size() == 63,
                "Empty or byte-boundary computer name changed");
    }
    for (const auto name : {"error", "host", "load-host", "type", "oversize", "utf8-oversize", "nul", "utf8", "budget",
                            "signature", "missing", "retired"}) {
        rejects([&] {
            const auto selected = ContentSet::load({base, fixtures / name}, &data);
            (void)queryComputerName(selected, bank);
        });
    }
    for (int fault = 0; fault < 5; ++fault) {
        auto invalid = bank;
        switch (fault) {
        case 0:
            invalid.behavior = "org.hackerelite.base:world.mail";
            break;
        case 1:
            invalid.arguments.emplace("bank", "rendered name");
            break;
        case 2:
            invalid.references.emplace("bank", bank);
            break;
        case 3:
            invalid.key = "org.other:bank";
            break;
        case 4:
            invalid.key = "org.hackerelite.base:absent";
            break;
        }
        rejects([&] { (void)queryComputerName(content, invalid); });
    }
    auto cancellation = std::make_shared<std::atomic_bool>(true);
    rejects([&] { (void)queryComputerName(content, bank, cancellation); });
    SessionMessage notice;
    notice.id = 2;
    notice.from = bank;
    notice.subject = {"org.hackerelite.base:bank.loan-interest", "org.hackerelite.base:loan-interest.subject", {}};
    require(queryMessageSender(content, notice).empty(), "Computer query broadened message-sender ownership");
    require(bank == original, "Lookup mutated the input reference");
}
} // namespace
#ifdef _WIN32
int wmain(int argc, wchar_t *argv[]) {
#else
int main(int argc, char *argv[]) {
#endif
    try {
        if (argc != 4)
            return 2;
        const IcuData data{std::filesystem::path(argv[1])};
        run(data, std::filesystem::path(argv[2]), std::filesystem::path(argv[3]));
        return 0;
    } catch (const std::exception &error) {
        std::cerr << error.what() << '\n';
        return 1;
    }
}
