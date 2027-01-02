-- SPDX-License-Identifier: GPL-3.0-or-later
local server = (...).public_server
local prefix = "hacker-elite:public-server.membership."
local proceed = "publicserver_continue"

local function button(id, action, x)
    local label = prefix .. action
    host.text(id, label, "button", x, 380, 100, 20, action, label .. "-tooltip")
end

local function draw()
    host.text("publicserver_maintitle", "hacker-elite:public-server.title", "title", 80, 60, 350, 25, "", "")
    host.text("publicserver_subtitle", prefix .. "subtitle", "subtitle", 80, 80, 350, 20, "", "")
    host.text("publicserver_membership", prefix .. "body", "body", 100, 110, 380, 270, "", "")
    button("publicserver_cancel", "cancel", 160)
    button(proceed, "continue", 270)
end

local function destination(action)
    if action == "cancel" then return "public-server.menu" end
    if action == "continue" then return "public-server.registration", "register" end
end

return server.screen("membership", draw, destination, proceed)
