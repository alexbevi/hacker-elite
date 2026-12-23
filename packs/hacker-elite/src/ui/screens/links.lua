-- SPDX-License-Identifier: GPL-3.0-or-later
local sources = {
    directory = {
        title = "public-service.internic.title",
        subtitle = "links.directory.subtitle",
        filter = "display-contains",
    },
    company = {
        title = "remote.company.title",
        subtitle = "remote.company.links.subtitle",
        filter = "canonical-prefix",
    },
    saved = {
        title = "links.title",
        subtitle = "links.subtitle",
        filter = "display-contains",
    },
}

local function label(role, key, x, y, width)
    host.box(role, x, y, width, 15, key .. ".label", key .. ".tooltip")
end

local function compose(page, source, height)
    local browser = assert(sources[source])
    local remote = source ~= "saved"
    local pitch = 15
    local capacity = (height - 265) // pitch
    local width = 375 * height // 480
    local bottom = capacity * pitch + 150

    host.box("title", 80, 60, 350, 25, browser.title, "")
    host.box("subtitle", 80, 80, 350, 20, browser.subtitle, "")
    host.rows(capacity, pitch, 10, 120, browser.filter)
    host.box("link", 30, 145, width, 14, "", "links.connect.tooltip")
    if remote then
        host.box("action", 15, 145, 13, 13, "add", "links.store.tooltip")
        label("close", "links.close", width + 20, bottom, 45)
    else
        host.box("action", 15, 145, 13, 13, "close", "links.remove.tooltip")
        host.box("display", width + 34, 145, 13, 13, "link", "")
    end

    label("address", "links.header.address", 15, 125, 135)
    label("name", "links.header.name", 155, 125, width - 107)
    host.box("corner", width + 50, 125, 15, 15, "", "")
    host.box("scroll", width + 50, 145, 15, capacity * pitch, "", "")
    label("filter", "links.filter", 15, bottom, 135)
    host.box("input", 155, bottom, width - (remote and 140 or 90), 15, "", "links.filter.input.tooltip")
    return page
end

local function handle(page, action, stored)
    if action == "link" then
        host.command("dial", "")
    elseif action == "action" and not stored then
        host.command("store", "")
    elseif action == "close" or action == "filter" then
        host.command(action, "")
    end
    return page
end

return { open = function() return "browse" end, compose = compose, handle = handle }
