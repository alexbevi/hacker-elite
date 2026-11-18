// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/bank_robbery.h"
#include <array>
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>

namespace {
using namespace HackerElite;
using Json = nlohmann::json;
namespace fs = std::filesystem;
void require(bool value, const char *why) { if (!value) throw std::runtime_error(why); }
std::optional<AccessLog> log(const Json &value) {
    if (value.is_null()) return {};
    AccessLog result{value.value("date", 1u), value.value("source", std::string("ignored source")),
        value.value("owner", std::string("ignored actor")), value.value("type", 6), value.value("suspicious", 0), {}};
    if (value.contains("data")) for (std::size_t i = 0; i < 3; ++i)
        if (!value["data"][i].is_null()) result.data[i] = value["data"][i].get<std::string>();
    return result;
}
BankRobberyEvidence evidence(const Json &value) {
    if (value.is_null()) return {};
    if (value.is_string()) return {BankRobberyEvidence::State::Missing, {}};
    std::vector<AccessLogPair> pairs;
    for (const auto &entry : value)
        pairs.push_back({log(entry.value("visible", Json())), log(entry.value("original", Json()))});
    return {BankRobberyEvidence::State::Known, AccessLogBank::restore(std::move(pairs))};
}
void run(const ContentSet &content, const fs::path &root) {
    Json cases; std::ifstream(root / "cases.json") >> cases; Json output = Json::array();
    for (const auto &test : cases) {
        BankTransferSubmission request{{test.value("source_bank", std::string("source-bank")), test.value("source_account", std::string("12"))},
            {test.value("destination_bank", std::string("destination-bank")), test.value("destination_account", std::string("-23"))},
            test.value("amount", 1000)};
        if (test.value("alias", false)) request.destination = request.source;
        if (test.contains("invalid_utf8")) {
            const std::array fields{&request.source.bank, &request.source.account,
                &request.destination.bank, &request.destination.account};
            *fields.at(test.at("invalid_utf8").get<unsigned>()) = std::string(1, char(0xff));
        }
        const auto beforeRequest = request;
        std::array banks{evidence(test.value("source", Json::array())), evidence(test.value("destination", Json::array()))};
        const auto before = banks;
        std::vector<unsigned> reads;
        const auto token = std::make_shared<std::atomic_bool>(test.value("cancelled", false));
        Json result;
        try {
            BankRobberySource source = [&](const BankTransferAccountKey &reference) {
                require(reference == request.source || reference == request.destination, "Capture escaped request");
                const unsigned side = reference == request.source ? 0 : 1; reads.push_back(side);
                if (test.value("source_error", -1) == int(side)) throw std::runtime_error("robbery-private-source");
                if (test.value("typed_error", -1) == int(side)) throw ScriptError(ScriptFailure::Heap, "robbery-private-typed");
                if (test.value("cancel_capture", -1) == int(side)) token->store(true);
                if (test.value("invalid_evidence", false)) return BankRobberyEvidence{BankRobberyEvidence::State::Known, {}};
                return banks[side];
            };
            if (test.value("no_source", false)) source = {};
            const auto outcome = evaluateBankRobbery(content, request, source, token);
            constexpr std::array names{"caught", "clear", "unsupported"};
            result = {{"outcome", names[std::size_t(outcome)]}};
        } catch (const ScriptError &error) {
            require(std::string_view(error.what()).find("robbery-private") == std::string_view::npos, "Private failure escaped");
            result = {{"outcome", "error"}, {"failure", int(error.reason)}};
        } catch (const std::exception &error) {
            require(std::string_view(error.what()).find("robbery-private") == std::string_view::npos, "Private failure escaped");
            result = {{"outcome", "error"}};
        }
        require(banks == before && request == beforeRequest, "Query changed captured request or evidence");
        result["reads"] = reads; output.push_back(std::move(result));
    }
    std::ofstream(root / "observed.json") << output;
}
}
#ifdef _WIN32
int wmain(int argc, wchar_t **argv) {
#else
int main(int argc, char **argv) {
#endif
    try {
        require(argc == 4 || argc == 5, "Expected DATA BASE ROOT [REPLACEMENT]");
        const IcuData data{fs::path(argv[1])}; std::vector<fs::path> packs{fs::path(argv[2])};
        if (argc == 5) packs.emplace_back(argv[4]);
        run(ContentSet::load(packs, &data), fs::path(argv[3])); return 0;
    } catch (const std::exception &error) { std::cerr << error.what() << '\n'; return 1; }
}
