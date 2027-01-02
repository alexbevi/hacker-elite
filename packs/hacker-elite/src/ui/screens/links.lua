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

local prefix = "linksscreen_"
local function text(key)
    return "hacker-elite:" .. key
end

local function box(role, id, x, y, w, h, key, tip)
    host.box(role, x, y, w, h, key or "", tip and text(tip) or "", prefix .. id)
end

local function label(role, id, key, x, y, width)
    box(role, id, x, y, width, 15, text(key .. ".label"), key .. ".tooltip")
end

local function compose(page, source, height)
    local browser = assert(sources[source])
    local remote = source ~= "saved"
    local pitch = 15
    local capacity = (height - 265) // pitch
    local width = 375 * height // 480
    local bottom = capacity * pitch + 150

    box("title", "maintitle", 80, 60, 350, 25, text(browser.title))
    box("subtitle", "subtitle", 80, 80, 350, 20, text(browser.subtitle))
    host.rows(capacity, pitch, 10, 120, browser.filter, remote, remote, 63, text("links.expired"))
    box("row", "link ", 30, 145, width, 14, nil, "links.connect.tooltip")
    if remote then
        box("action", "addlink ", 15, 145, 13, 13, "add", "links.store.tooltip")
        label("close", "close", "links.close", width + 20, bottom, 45)
    else
        box("action", "deletelink ", 15, 145, 13, 13, "close", "links.remove.tooltip")
        box("status", "showlink ", width + 34, 145, 13, 13, "link")
        host.status_icons("add", text("links.display.hidden.tooltip"), text("links.display.normal.tooltip"),
                          text("links.display.coloured.tooltip"))
    end

    label("key", "iptitle", "links.header.address", 15, 125, 135)
    label("value", "comptitle", "links.header.name", 155, 125, width - 107)
    box("corner", "topright", width + 50, 125, 15, 15)
    box("scroll", "scroll", width + 50, 145, 15, capacity * pitch)
    label("filter", "filter", "links.filter", 15, bottom, 135)
    box("input", "filtertext", 155, bottom, width - (remote and 140 or 90), 15, nil, "links.filter.input.tooltip")
    host.filter_key("Return", false)
    host.filter_key("Keypad Enter", false)
    return page
end

local function handle(page, action, stored, source, display, available)
    if action == "row" and available then
        host.command("dial", "")
    elseif action == "filter" then
        host.command("filter", "")
    elseif source == "saved" then
        if action == "action" then
            host.command("remove", "")
        elseif action == "status" and available then
            host.command("display", tostring((display + 1) % 3))
        end
    elseif action == "action" and available and not stored then
        host.command("store", "")
    elseif action == "close" then
        host.command("close", "")
    end
    return page
end

return { open = function() return "browse" end, compose = compose, handle = handle }
