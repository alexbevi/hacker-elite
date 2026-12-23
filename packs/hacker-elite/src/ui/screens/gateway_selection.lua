-- SPDX-License-Identifier: GPL-3.0-or-later
local server = (...).public_server
local key = "hacker-elite:gateway."
local id = "nearestgateway_"
local cities = {"london", "tokyo", "los-angeles", "new-york", "chicago", "moscow", "hong-kong", "sydney"}
local map = {x = 23, y = 50, width = 978, height = 519}

local function marker(index, city)
    local x = map.x + host.coordinate(index, "x") * map.width // 594
    local y = map.y + host.coordinate(index, "y") * map.height // 315
    host.text(id .. "location " .. index, key .. "city." .. city, "location",
              x - 10, y + 8, 1024 - x + 10, 20, city, "")
    host.caption_tip(key .. "location-tooltip", "city")
    host.hit_box(x, y, 7, 7)
    host.paint_box("fill", 0xffffff)
end

local function draw(address, onboarding, defcon)
    local image = defcon and "worldmaplarge_defcon.tif" or "worldmaplarge.tif"
    host.text(id .. "maintitle", key .. "title", "title", 40, 10, 350, 25, "", "")
    host.fill(id .. "black", "Background", 470, 280, 140, 140, "", "")
    host.scaled_image(id .. "largemap", image, "linear", map.x, map.y, map.width, map.height, "", "")
    host.paint_box("outline", 0x518ad7)
    for slot, city in ipairs(cities) do marker(slot - 1, city) end
    host.text(id .. "helptext", key .. "help", "body", 50, 589, 400, 70, "", key .. "help.initial")
    host.reveal_from(2000, key .. "help.initial")
end

local function destination(action)
    for slot, city in ipairs(cities) do
        if action == city then
            host.command("choose", tostring(slot - 1))
            return
        end
    end
end

return server.screen("gateway", draw, destination)
