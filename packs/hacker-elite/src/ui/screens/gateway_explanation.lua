-- SPDX-License-Identifier: GPL-3.0-or-later
local server = (...).public_server
local prefix = "hacker-elite:gateway.explanation."
local done = "gateway_done"

local function draw()
    local image = "start/publicaccessserver.tif"
    host.image("start_target", image, image, image, 490, 320, 100, 100, 85, "", "")
    host.text("gateway_maintitle", prefix .. "title", "title", 80, 60, 350, 25, "", "")
    host.text("gateway_subtitle", prefix .. "subtitle", "subtitle", 80, 80, 350, 20, "", "")
    host.text("gateway_explanation", prefix .. "body", "body", 100, 130, 380, 270, "", "")
    host.text(done, prefix .. "done", "button", 270, 380, 100, 20, "done", prefix .. "done-tooltip")
end

local function destination(action)
    if action == "done" then return "gateway.connect", "connect" end
end

return server.screen("explanation", draw, destination, done)
