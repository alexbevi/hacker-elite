-- SPDX-License-Identifier: GPL-3.0-or-later
local widgets = ...
local server = "hacker-elite:public-server."
local menu = server .. "menu."

local controls = {
    title = "publicserver_maintitle",
    subtitle = "publicserver_subtitle",
    row = function(address, row, index)
        return "publicserver_icon" .. index, "publicserver_option" .. index
    end,
}

local function option(action, target)
    return {
        action = action,
        label = menu .. action,
        tip = menu .. action .. "-tooltip",
        target = target,
    }
end

local rows = {
    option("about", "public-server.about"),
    option("register", "public-server.membership"),
}

local function draw(address)
    widgets.menu.draw(address, server .. "title", menu .. "subtitle", rows, controls)
end

local function destination(action)
    for _, row in ipairs(rows) do
        if row.action == action then return row.target end
    end
end

return widgets.public_server.screen("menu", draw, destination)
