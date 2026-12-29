-- SPDX-License-Identifier: GPL-3.0-or-later

local function click(id)
  host.mouse(id, false)
end

local function launch()
  click("hud_software")
  host.tick(600)
  host.point_at("hud_swmenu 2")
  host.tick(600)
  local row = host.find_control("hud_software ", "Gateway_Nuke")
  assert(row ~= "", "Missing installed Gateway_Nuke")
  click(row)
  local yes = host.find_control("gatenuke_yes ", "")
  assert(yes ~= "", "Gateway_Nuke did not open")
  return yes:sub(#"gatenuke_yes" + 1)
end

local function connection_lost(operation, generation)
  for _ = 1, 500 do
    if host.surface() == "connection-lost" then break end
    host.tick(1)
  end
  assert(host.surface() == "connection-lost" and host.operation() == operation)
  local body, leave = "connection_lost", "connection_lost_mainmenu"
  assert(host.caption(body) == " " and not host.exists(leave))
  local cpu = operation == "ending" and 80 or 60
  assert(host.saved_replacement(generation + 1, cpu), "Gateway Loss did not save the playable replacement once")
  host.tick(4000)
  assert(host.caption(body) == " " and not host.exists(leave), "Revealed at the four-second boundary")
  for _ = 1, 300 do
    if host.caption(body) ~= " " then break end
    host.tick(100)
  end
  assert(host.caption(body) ~= " " and not host.exists(leave))
  host.tick(4000)
  assert(host.caption(body) == "Connection to the gateway lost." and not host.exists(leave))
  host.tick(1000)
  click(leave)
  assert(host.surface() == "login")
  host.login()
  assert(host.surface() == "desktop" and not host.replaced()
         and host.exists("messagescreen_click 0 127.0.0.1"))
  assert(host.connected() and host.route() == "234.773.0.666")
end

local function run(variant, operation)
  host.login()
  assert(host.surface() == "desktop" and not host.failed())
  click("okbutton 0 0 127.0.0.1")
  local generation = host.generation()
  local suffix = launch()
  click("gatenuke_yes" .. suffix)
  click("gatenuke_no" .. suffix)
  assert(host.surface() == "desktop" and host.generation() == generation and not host.replaced())

  suffix = launch()
  click("gatenuke_yes" .. suffix)
  host.capture_world()
  click("gatenuke_yes" .. suffix)
  if variant == "connection-lost" then
    connection_lost(operation, generation)
  elseif variant == "rejected" then
    assert(host.surface() == "desktop" and host.same_world() and host.same_save())
    assert(host.failed(), "Frontend did not report the rejected gateway loss route")
  else
    assert(variant == "desktop" and host.surface() == "desktop" and host.replaced())
    assert(not host.connected() and host.route() == "127.0.0.1" and host.same_save())
    click("disconnectedscreen_click 0 127.0.0.1")
    assert(host.exists("linksscreen_link 0") and not host.failed(), "Desktop did not return to the gateway links")
  end
  return nil
end

return { run = run }
