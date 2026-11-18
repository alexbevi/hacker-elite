// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/fine_payment.h"
#include <array>
#include <fstream>
#include <iostream>
#include <nlohmann/json.hpp>

namespace {
using namespace HackerElite;
using Json = nlohmann::json;
namespace fs = std::filesystem;
void require(bool value, const char *why) { if (!value) throw std::runtime_error(why); }
std::optional<AccessLog> entry(const Json &value) {
    if (value.is_null()) return {};
    AccessLog log{value.value("date",1u),value.value("source",std::string("ignored source")),
        value.value("owner",std::string("ignored owner")),value.value("type",7),value.value("suspicious",0),{}};
    if(value.contains("data"))for(std::size_t i=0;i<3;++i)
        if(!value["data"][i].is_null())log.data[i]=value["data"][i].get<std::string>();
    return log;
}
struct Reads {
    unsigned destination=0, player=0, count=0;
    std::vector<std::size_t> owners;
};
void run(const ContentSet &content,const fs::path &root) {
    Json cases;std::ifstream(root/"cases.json")>>cases;Json output=Json::array();
    for(const auto &test:cases) {
        std::optional<AccessLogBank> bank;
        const auto logs=test.value("logs",Json::array());
        if(!logs.is_null()) {
            std::vector<AccessLogPair> pairs;
            for(const auto &row:logs)pairs.push_back({entry(row.value("visible",Json())),entry(row.value("original",Json()))});
            bank=AccessLogBank::restore(std::move(pairs));
        }
        FineObjective fine{{test.value("bank",std::string("captured-bank")),test.value("account",-17)},
            test.value("payer",std::string("Agent")),test.value("amount",1000),test.value("due",1u),
            {"org.hackerelite.base:world.companies","org.hackerelite.base:world.company.name",{{"company","Captured offence"}}}};
        const auto previous=bank;const auto beforeFine=fine;
        const auto player=test.value("player",Json("Agent")),owners=test.value("owners",Json::array());
        const auto token=std::make_shared<std::atomic_bool>(test.value("cancelled",false));
        Reads reads;
        const auto fail=[&](std::string_view kind) {
            const auto key=std::string(kind)+"_error";
            if(test.contains(key)&&test[key].is_boolean()&&test[key].get<bool>())throw std::runtime_error("fine-payment-private-source");
            if(test.value("typed_error",std::string{})==kind)
                throw ScriptError(ScriptFailure::Heap,"fine-payment-private-typed");
        };
        FinePaymentSource source{
            [&](const FinancialAccountReference &reference)->std::optional<AccessLogBank> {
                ++reads.destination;require(reference==fine.destination,"Receipt capture escaped the objective reference");
                fail("destination");if(test.value("cancel_destination",false))token->store(true);return bank;
            },
            [&]()->std::optional<std::string> {
                ++reads.player;fail("player");if(player.is_null())return {};return player.get<std::string>();
            },
            [&]()->std::optional<std::size_t> {
                ++reads.count;fail("count");if(owners.is_null())return {};
                return test.value("count",owners.size());
            },
            [&](std::size_t index)->FinePaymentOwner {
                reads.owners.push_back(index);fail("owner");
                if(test.contains("owner_error")&&test["owner_error"]==index)
                    throw std::runtime_error("fine-payment-private-owner");
                require(!owners.is_null()&&index<owners.size(),"Receipt alias escaped the captured list");
                if(owners[index].is_null())return {FinePaymentOwner::State::Missing,{}};
                if(owners[index].is_object()&&owners[index].value("unavailable",false))return {};
                return {FinePaymentOwner::State::Known,owners[index].get<std::string>()};
            }};
        if(test.value("missing_owner",false))source.linkedOwner={};
        Json result;
        try {
            const auto outcome=evaluateFinePayment(content,fine,source,token);
            constexpr std::array names{"paid","unpaid","unsupported"};
            result={{"outcome",names[std::size_t(outcome)]}};
        } catch(const ScriptError &error) {
            require(std::string_view(error.what()).find("fine-payment-private")==std::string_view::npos,"Private payment error escaped");
            result={{"outcome","error"},{"failure",int(error.reason)}};
        } catch(const std::exception &error) {
            require(std::string_view(error.what()).find("fine-payment-private")==std::string_view::npos,"Private payment error escaped");
            result={{"outcome","error"}};
        }
        require(bank==previous&&fine==beforeFine,"Receipt query changed original evidence or captured fine facts");
        result["reads"]={{"destination",reads.destination},{"player",reads.player},{"count",reads.count},{"owners",reads.owners}};
        output.push_back(std::move(result));
    }
    std::ofstream(root/"observed.json")<<output;
}
}
#ifdef _WIN32
int wmain(int argc,wchar_t **argv) {
#else
int main(int argc,char **argv) {
#endif
    try {
        require(argc==4||argc==5,"Expected DATA BASE ROOT [REPLACEMENT]");
        const IcuData data{fs::path(argv[1])};std::vector<fs::path> packs{fs::path(argv[2])};
        if(argc==5)packs.emplace_back(argv[4]);run(ContentSet::load(packs,&data),fs::path(argv[3]));return 0;
    } catch(const std::exception &error) {std::cerr<<error.what()<<'\n';return 1;}
}
