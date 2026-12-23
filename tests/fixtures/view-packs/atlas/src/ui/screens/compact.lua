-- SPDX-License-Identifier: GPL-3.0-or-later
local function compose(page, source)
    assert(source == "company")
    host.rows(2, 18, 12, 115, "canonical-prefix")
    host.box("title", 80, 60, 350, 25, "remote.company.title", "")
    host.box("subtitle", 80, 80, 350, 20, "links.subtitle", "")
    host.box("address", 15, 125, 135, 15, "links.header.address.label", "links.header.address.tooltip")
    host.box("name", 155, 125, 490, 15, "links.header.name.label", "links.header.name.tooltip")
    host.box("corner", 650, 125, 15, 15, "", "")
    host.box("scroll", 650, 145, 15, 36, "", "")
    host.box("link", 35, 145, 590, 14, "", "links.connect.tooltip")
    host.box("action", 15, 145, 13, 13, "add", "links.store.tooltip")
    host.box("filter", 15, 200, 135, 15, "links.filter.label", "links.filter.tooltip")
    host.box("input", 155, 200, 460, 15, "", "links.filter.input.tooltip")
    host.box("close", 620, 200, 45, 15, "links.close.label", "links.close.tooltip")
    return page
end

local function handle(page, action)
    if action == "filter" then host.command("filter", "") end
    if action == "link" then host.command("dial", "") end
    return page
end

return { open = function() return "compact" end, compose = compose, handle = handle }
