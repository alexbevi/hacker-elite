-- SPDX-License-Identifier: GPL-3.0-or-later
local function compose(page, source)
    assert(source == "company" or source == "directory")
    local company = source == "company"
    local filter = company and "canonical-prefix" or "display-contains"
    local title = company and "remote.company.title" or "public-service.internic.title"
    host.rows(2, 18, 12, 115, filter, true, company, 63, "hacker-elite:links.expired")
    host.box("title", 80, 60, 350, 25, "hacker-elite:" .. title, "", "linksscreen_maintitle")
    host.box("subtitle", 80, 80, 350, 20, "hacker-elite:links.subtitle", "", "linksscreen_subtitle")
    host.box("key", 15, 125, 135, 15, "hacker-elite:links.header.address.label", "hacker-elite:links.header.address.tooltip", "linksscreen_iptitle")
    host.box("value", 155, 125, 490, 15, "hacker-elite:links.header.name.label", "hacker-elite:links.header.name.tooltip", "linksscreen_comptitle")
    host.box("corner", 650, 125, 15, 15, "", "", "linksscreen_topright")
    host.box("scroll", 650, 145, 15, 36, "", "", "linksscreen_scroll")
    host.box("row", 35, 145, 590, 14, "", "hacker-elite:links.connect.tooltip", "linksscreen_link ")
    host.box("action", 15, 145, 13, 13, "add", "hacker-elite:links.store.tooltip", "linksscreen_addlink ")
    host.box("filter", 15, 200, 135, 15, "hacker-elite:links.filter.label", "hacker-elite:links.filter.tooltip", "linksscreen_filter")
    host.box("input", 155, 200, 460, 15, "", "hacker-elite:links.filter.input.tooltip", "linksscreen_filtertext")
    host.box("close", 620, 200, 45, 15, "hacker-elite:links.close.label", "hacker-elite:links.close.tooltip", "linksscreen_close")
    return page
end

local function handle(page, action, stored, source, display, available)
    if action == "filter" then host.command("filter", "") end
    if action == "row" then host.command("dial", "") end
    if source == "directory" and action == "action" and available then host.command("store", "") end
    return page
end

return { open = function() return "compact" end, compose = compose, handle = handle }
