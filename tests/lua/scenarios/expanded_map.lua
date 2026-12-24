-- SPDX-License-Identifier: GPL-3.0-or-later
local function click(id)
  host.mouse(id, false)
end

local function route(saved, ...)
  local hops = { ... }
  for i, address in ipairs(hops) do
    assert(host.hop(saved, i - 1) == address, "Unexpected route hop " .. i)
  end
  assert(host.hop(saved, #hops) == "", "Unexpected trailing route hop")
end

local function run()
  local a, b, c = host.hop(false, 0), host.hop(false, 1), host.hop(false, 2)
  local hidden = "worldmaptempcon 0"
  assert(host.caption(hidden) == c and not host.exists("worldmap " .. c))
  click("worldmap_loadconnection")
  assert(host.animating() and not host.modal())
  host.tick(9997)
  assert(not host.animating() and host.caption("worldmap_texthelp") ~= "")
  click("worldmap_cancel")
  host.expect_cue("sounds/close.wav", 25)
  click("worldmap_smallmap")
  host.expect_cue("sounds/close.wav", 25)
  assert(host.caption("worldmap_texthelp") == "")

  click("worldmap_saveconnection")
  assert(not host.modal() and host.silent())
  route(true, a, b, c)
  host.tick(800)
  assert(host.caption("worldmap_texthelp") == "Connection saved")
  host.offline()
  host.tick(1)
  local id = "worldmap " .. b
  local marker = host.control(id)
  click(id)
  host.expect_cue("sounds/addlink.wav", 25)
  route(false, a, c)
  assert(host.control(id) == marker and host.caption(hidden) == c)
  assert(host.contains(host.tooltip(id), b))
  route(true, a, b, c)
  click("worldmap_cancel")
  route(false, a)
  assert(not host.exists(hidden))
  assert(host.exists("worldmap_largemap") and host.silent())
  click("worldmap_loadconnection")
  route(false, a, b, c)
  assert(host.caption(hidden) == c and host.silent())
  click("worldmap_close")
  host.expect_cue("sounds/close.wav", 25)
  return nil
end

local function openAlternate()
  host.activate("toggle")
  host.tick(1)
  assert(host.silent() and not host.exists("worldmap_largemap"))
end

local function checkMarker(id)
  local x, y = host.bounds(id, "x"), host.bounds(id, "y")
  assert(host.caption(id) == "Load" and host.tooltip(id) == "Store the current connection settings")
  assert(host.rgb(x + 1, y + 1) == 0x22bbdd)
  host.interact("hover", id)
  assert(host.rgb(x + 12, y + 14) == 0xaabbcc)
  assert(host.rgb(x + 13, y + 15) == 0x112233)
  host.interact("reset", "")
end

local function alternate()
  local toggle = host.control("toggle")
  local a, b, c = host.hop(false, 0), host.hop(false, 1), host.hop(false, 2)
  openAlternate()
  local atlas = host.control("atlas")
  local id = "worldmap " .. c
  local marker = host.control(id)
  assert(not host.exists("worldmap " .. b) and not host.exists("worldmaptempcon 0"))
  checkMarker(id)
  local colored = false
  for x = 270, 284 do
    if host.rgb(x, 226) == 0xaa44ee then colored = true end
  end
  assert(colored, "Expanded map ignored the replacement route style")
  assert(host.bounds("atlas", "x") == 100 and host.bounds("atlas", "w") == 800)
  assert(host.rgb(800, 400) == 0x14283c and host.caption("store") == "Save")
  click("store")
  host.tick(200)
  assert(host.caption("note") == "Connection saved" and host.silent())
  route(true, a, b, c)
  click("exit")
  host.expect_cue("sounds/click.wav", 50)
  assert(host.control("toggle") == toggle)
  openAlternate()
  assert(host.control("atlas") == atlas and host.control(id) == marker)
  checkMarker(id)

  click("invalid")
  assert(host.modal() and host.diagnostic() ~= "" and host.silent())
  assert(host.exists("atlas"))
  route(false, a, b, c)
  route(true, a, b, c)
  return nil
end

local function rollback(command, errorText)
  local a, b, c = host.hop(false, 0), host.hop(false, 1), host.hop(false, 2)
  openAlternate()
  local id = "worldmap " .. c
  local marker = host.control(id)
  host.offline()
  host.tick(1)
  click(command or id)
  assert(host.modal() and host.contains(host.diagnostic(), errorText))
  assert(host.silent() and host.control(id) == marker)
  route(false, a, b, c)
  return nil
end

return {
  run = run,
  alternate = alternate,
  rollback = function() return rollback(nil, "Invalid map marker order") end,
  invalidStyle = function() return rollback("invalid", "outside supported range") end,
}
