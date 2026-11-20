-- SPDX-License-Identifier: GPL-3.0-or-later
local prefix = "org.hackerelite.base:news.computer-destruction."
return {create=function(files_deleted, company, computer)
    local headline = tostring(host.random(0, 2))
    local intro = tostring(host.random(0, 2))
    local method = tostring(host.random(0, 2))
    local impact = tostring(host.random(0, 2))
    local response = tostring(host.random(0, 2))
    host.news(files_deleted and 6 or 5, prefix .. "headline", prefix .. "details")
    host.argument("headline", "variant", headline)
    host.argument("details", "intro", intro)
    host.argument("details", "method", method)
    host.argument("details", "impact", impact)
    host.argument("details", "response", response)
    host.argument("details", "files", files_deleted and "destroyed" or "salvaged")
    host.argument("details", "company", company)
    host.argument("details", "computer", computer)
    return nil
end}
