-- SPDX-License-Identifier: GPL-3.0-or-later
local prefix = "org.hackerelite.base:news.computer-destruction."
local function variant()
    return tostring((host.random(0, 0x7fffffff) * 3) >> 31)
end
return {create=function(files_deleted, company, computer)
    local headline = variant()
    local intro = variant()
    local method = variant()
    local impact = variant()
    local response = variant()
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
