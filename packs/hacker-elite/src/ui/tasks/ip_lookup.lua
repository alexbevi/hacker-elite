-- SPDX-License-Identifier: GPL-3.0-or-later

local function image(id, normal, hover, pressed, x, y, width, height, action, tip)
  host.image(id, normal, hover, pressed, x, y, width, height, -1, action, tip)
  host.blend_image()
end

local function input(id, key, x, y, width, height)
  host.region(id, x, y, width, height, "field", key .. "display.tooltip")
  host.corner_background(0x666666, 0x999999, 217)
  host.input(id, key .. "enter", key .. "not-found", 50)
end

local function lookup(id, key)
  image(id("go"), "software/go.tif", "software/go.tif", "software/go.tif",
    305, 444, 20, 15, "go", key .. "go.tooltip")
  input(id("display"), key, 325, 444, 185, 14)
  image(id("close"), "close.tif", "close_h.tif", "close_c.tif",
    510, 445, 13, 13, "close", key .. "close.tooltip")
end

local function probe(id, key)
  host.text(id("go"), key .. "go", "button", 250, 475, 74, 20, "go", key .. "go.tooltip")
  input(id("display"), key, 326, 475, 185, 20)
  host.text(id("close"), key .. "close", "button", 513, 475, 65, 20, "close", key .. "close.tooltip")
end

local function compose(_, instance, is_probe)
  local name = is_probe and "ip-probe" or "ip-lookup"
  local prefix = is_probe and "ipprobe_" or "iplookup_"
  local function id(part)
    return prefix .. part .. " " .. instance
  end
  local layout = is_probe and probe or lookup
  layout(id, "hacker-elite:" .. name .. ".ui.")
  return "window"
end

local function handle(state, action, is_probe, blocked)
  if action == "go" and (not is_probe or not blocked) then host.command("go", "") end
  if action == "field" and is_probe then host.command("focus", "") end
  if action == "close" then host.command("close", "") end
  return state
end

return {open = function() return "lookup" end, compose = compose, handle = handle}
