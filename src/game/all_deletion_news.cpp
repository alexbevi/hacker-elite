// SPDX-License-Identifier: GPL-3.0-or-later
#include "game/all_deletion_news.h"
#include <array>
#include <nlohmann/json.hpp>

namespace HackerElite {
namespace {
void require(bool value) { if (!value) throw std::runtime_error("Invalid ALL deletion news contract"); }
bool text(std::string_view value, std::size_t maximum) {
    if (value.size() > maximum || value.find('\0') != value.npos) return false;
    try { (void)nlohmann::json(value).dump(); return true; }
    catch (const nlohmann::json::exception &) { return false; }
}
}
SessionNews prepareAllDeletionNews(const ContentSet &content, const AllDeletionNewsInput &input,
    ScriptCancellation cancellation) {
    require(input.date && !input.address.empty() && text(input.address,23) && text(input.company,63) && text(input.category,63));
    const auto selected = content.behavior(allDeletionNewsTarget);
    const char *phase="contract";
    try {
        const auto &exports = selected.declaration.exports;
        require(selected.requirements.contains("all-deletion-news-v1") && !selected.declaration.stateSchema && exports.size() == 1 &&
            exports.contains("create") && exports.at("create").arguments ==
            std::vector{ScriptKind::Integer,ScriptKind::String,ScriptKind::String} && exports.at("create").result == ScriptKind::Nil);
        bool invoking = false;
        std::optional<SessionNews> news;
        const auto stopped = [&] {
            if (cancellation && cancellation->load()) throw ScriptError(ScriptFailure::Cancelled,"ALL deletion news cancelled");
        };
        const auto active = [&] { stopped(); require(invoking); };
        const auto recipe = [&](const ScriptValue &key) {
            const auto &value=std::get<std::string>(key);require(!value.empty() && text(value,255));
            return SessionText{std::string(allDeletionNewsTarget),value,{}};
        };
        stopped();
        phase="load";auto instance=content.activate(allDeletionNewsTarget,{
            {"news",{ScriptKind::Integer,ScriptKind::String,ScriptKind::String},ScriptKind::Nil,
                [&](std::span<const ScriptValue> a)->ScriptValue {
                    active();phase="news-declaration";require(!news);const auto type=std::get<std::int64_t>(a[0]);require(type>=INT32_MIN && type<=INT32_MAX);
                    news=SessionNews{input.date,static_cast<std::int32_t>(type),input.address," ",recipe(a[1]),recipe(a[2])};return {};
                }},
            {"argument",{ScriptKind::String,ScriptKind::String,ScriptKind::String},ScriptKind::Nil,
                [&](std::span<const ScriptValue> a)->ScriptValue {
                    active();phase="news-argument";require(news.has_value());const auto &field=std::get<std::string>(a[0]);
                    require(field=="headline" || field=="details");
                    auto &value=std::get<SessionText>(field=="headline" ? news->headline : *news->details);
                    const auto &key=std::get<std::string>(a[1]), &argument=std::get<std::string>(a[2]);
                    require(!key.empty() && text(key,64) && text(argument,16383) && value.arguments.size()<64 && !value.arguments.contains(key));
                    value.arguments.emplace(key,argument);return {};
                }}
        },cancellation);
        invoking=true;
        const std::array<ScriptValue,3> args{std::int64_t(input.recentHacks),input.category,input.company};
        phase="policy";instance->invoke("create",args,cancellation);invoking=false;stopped();require(news.has_value());
        phase="validation";require(text(formatSessionText(content,"en",std::get<SessionText>(news->headline)),127) &&
            text(formatSessionText(content,"en",std::get<SessionText>(*news->details)),16383));
        return std::move(*news);
    } catch (const ScriptError &error) { throw AllDeletionNewsError(error.reason,phase,selected.provider); }
    catch (...) { throw AllDeletionNewsError(ScriptFailure::Runtime,phase,selected.provider); }
}
} // namespace HackerElite
