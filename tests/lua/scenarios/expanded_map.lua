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
  click("worldmap " .. b)
  host.expect_cue("sounds/addlink.wav", 25)
  route(false, a, c)
  route(true, a, b, c)
  click("worldmap_cancel")
  route(false, a)
  assert(host.exists("worldmap_largemap") and host.silent())
  click("worldmap_loadconnection")
  route(false, a, b, c)
  assert(host.silent())
  click("worldmap_close")
  host.expect_cue("sounds/close.wav", 25)
  return nil
end

local function alternate()
  local toggle = host.control("toggle")
  local a, b, c = host.hop(false, 0), host.hop(false, 1), host.hop(false, 2)
  host.activate("toggle")
  host.tick(1)
  local atlas = host.control("atlas")
  assert(host.silent() and not host.exists("worldmap_largemap"))
  assert(host.bounds("atlas", "x") == 100 and host.bounds("atlas", "w") == 800)
  assert(host.rgb(800, 400) == 0x14283c and host.caption("store") == "Save")
  click("store")
  host.tick(200)
  assert(host.caption("note") == "Connection saved" and host.silent())
  route(true, a, b, c)
  click("exit")
  host.expect_cue("sounds/click.wav", 50)
  assert(host.control("toggle") == toggle)
  host.activate("toggle")
  host.tick(1)
  assert(host.control("atlas") == atlas and host.silent())

  click("invalid")
  assert(host.modal() and host.diagnostic() ~= "" and host.silent())
  assert(host.exists("atlas"))
  route(false, a, b, c)
  route(true, a, b, c)
  return nil
end

return { run = run, alternate = alternate }
