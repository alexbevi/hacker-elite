// SPDX-License-Identifier: GPL-3.0-or-later

#include "content/catalog.h"
#include "content/manifest_detail.h"

namespace HackerElite::ContentDetail {

Catalog readCatalog(const Json &data, const std::string &locale, const std::string &label,
                    bool supportsFormatting, const std::function<const IcuData *()> &dataOwner) {
    fields(data, {"format_version", "locale", "messages"}, label);
    version(data.at("format_version"), label);
    if (text(data.at("locale"), label + " locale", 32) != locale)
        fail(label, "locale does not match manifest declaration '" + locale + "'");
    const auto &messages = data.at("messages");
    if (!messages.is_object() || messages.size() > 65536)
        fail(label, "expected at most 65536 messages");
    Catalog target;
    for (const auto &[key, message] : messages.items()) {
        const auto entry = label + " key '" + key + "'";
        if (!identifier(key, false))
            fail(entry, "invalid local string id");
        if (!message.is_string())
            fields(message, {"text"}, entry, {"format", "arguments"});
        const auto kind = message.is_object() && message.contains("format")
            ? text(message.at("format"), entry + " format", 32) : "plain";
        CatalogEntry value;
        const auto pattern = text(message.is_string() ? message : message.at("text"), entry + " text", 65536, true);
        if (kind == "plain") {
            if (message.contains("arguments"))
                fail(entry, "plain entries cannot declare arguments");
            value.text = pattern;
        } else if (kind == "icu-mf1") {
            if (!supportsFormatting)
                fail(entry, "icu-mf1 requires messageformat-v1");
            if (!message.contains("arguments") || !message.at("arguments").is_object()
                || message.at("arguments").size() > 64)
                fail(entry, "icu-mf1 requires an arguments object with at most 64 names");
            for (const auto &[name, declaration] : message.at("arguments").items()) {
                const auto type = text(declaration, entry + " argument '" + name + "'", 16);
                ArgumentType parsed;
                if (type == "string") parsed = ArgumentType::String;
                else if (type == "integer") parsed = ArgumentType::Integer;
                else if (type == "number") parsed = ArgumentType::Number;
                else fail(entry, "unsupported argument type '" + type + "'");
                value.signature.emplace(name, parsed);
            }
            const auto *icuData = dataOwner();
            if (!icuData)
                fail(entry, "formatted catalogs require an explicit ICU data owner");
            try {
                value.formatter.emplace(*icuData, locale, pattern, value.signature);
            } catch (const std::exception &error) {
                fail(entry, error.what());
            }
        } else {
            fail(entry, "unsupported message format '" + kind + "'");
        }
        target.emplace(key, std::move(value));
    }
    return target;
}

} // namespace HackerElite::ContentDetail
