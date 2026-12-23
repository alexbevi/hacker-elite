-- SPDX-License-Identifier: GPL-3.0-or-later
local widgets = ...
local server = "hacker-elite:public-server."
local about = server .. "about."

local function draw(address)
    widgets.welcome.draw(address, {
        prefix = "publicserver_",
        title = server .. "title",
        subtitle = about .. "subtitle",
        body = about .. "body",
    }, {
        id = "publicserver_ok",
        label = about .. "ok",
        tooltip = about .. "ok-tooltip",
        width = 40,
        action = "ok",
    })
end

local function destination(action, running)
    if action == "ok" or (action == "return" and running) then return "public-server.menu" end
end

return widgets.public_server.screen("about", draw, destination)
