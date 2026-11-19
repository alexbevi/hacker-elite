-- SPDX-License-Identifier: GPL-3.0-or-later
return {create=function(recent, category, company)
    local occurrence = recent >= 0 and recent < 2 and "first" or recent == 2 and "second" or "again"
    local prefix = "org.hackerelite.base:news.all-deletion."
    host.news(3, prefix .. "headline", prefix .. "details")
    for _, field in ipairs({"headline", "details"}) do
        host.argument(field, "category", category)
        host.argument(field, "company", company)
    end
    host.argument("details", "occurrence", occurrence)
    return nil
end}
