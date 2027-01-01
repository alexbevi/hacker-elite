-- SPDX-License-Identifier: GPL-3.0-or-later
local gateway, remote = "analysis_gateway", "analysis_remote"
local proxy, firewall, monitor = "analysis_system 0", "analysis_system 1", "analysis_system 2"
local toolbar, title = "hud_analyser", "analysis_close"

local function click(id)
  host.mouse(id, true)
  host.mouse(id, false)
end

local function center(id)
  return host.rgb(host.bounds(id, "x") + host.bounds(id, "w") // 2,
                  host.bounds(id, "y") + host.bounds(id, "h") // 2) & 255
end

local function border()
  if host.retail() then return end
  local x, y = host.bounds(monitor, "x"), host.bounds(monitor, "y")
  local key = host.color("Background")
  assert(host.rgb(x + 1, y + 1) ~= key and host.rgb(x + 6, y + 6) == key)
end

local function scan()
  assert(host.caption(remote) == "Remote: Fixture market" and not host.exists("memory_title"))
  local y = host.bounds(proxy, "y")
  assert(host.bounds(gateway, "y") < y and y < host.bounds(remote, "y"))
  assert(host.bounds(firewall, "y") == y and host.bounds(monitor, "y") == y)
  assert(host.bounds(proxy, "x") < host.bounds(firewall, "x") and host.bounds(firewall, "x") < host.bounds(monitor, "x"))
  assert(host.bounds(gateway, "w") == 40 and host.bounds(remote, "w") == 40 and host.bounds(proxy, "w") == 32)
  if not host.retail() then assert(center(gateway) == 150 and center(remote) == 180) end
  local control = host.control(proxy)
  host.set_speed(0)
  host.advance(3999 - host.millis() % 1000)
  local scanning = center(monitor)
  border()
  assert(host.caption(proxy) == "Scanning..." and host.tooltip(proxy) == "")
  host.advance(1)
  assert(host.control(proxy) == control)
  assert(host.caption(proxy) == "Proxy" and host.tooltip(proxy) == "Proxy / Active")
  assert(host.caption(firewall) == "Firewall" and host.caption(monitor) == "Monitor")
  assert(host.tooltip(monitor) == "Monitor / Active")
  border()
  assert(center(monitor) ~= scanning)
  if not host.retail() then assert(center(monitor) == 230 and scanning == 110) end
  host.set_speed(1)
  return nil
end

local function refresh()
  host.advance(4000)
  border()
  assert(host.tooltip(monitor) == "Monitor / Disabled" and center(monitor) ~= center(proxy))
  if not host.retail() then assert(center(monitor) == 75) end
  local x = (host.bounds(proxy, "x") + host.bounds(proxy, "w") + host.bounds(firewall, "x")) // 2
  local y = host.bounds(proxy, "y") + host.bounds(proxy, "h") // 2
  local color = host.rgb(x, y)
  host.advance(280)
  assert(host.rgb(x, y) ~= color)
  local old = host.control(title)
  click(toolbar)
  assert(not host.exists(title))
  click(toolbar)
  host.activate_retired(old)
  host.advance(1)
  assert(host.exists(title) and host.caption(proxy) == "Scanning...")
  return nil
end

local function clear()
  assert(host.caption(remote) == "No remote connection" and host.bounds(remote, "w") == 0)
  for _, id in ipairs({ proxy, firewall, monitor }) do
    assert(host.caption(id) == "" and host.tooltip(id) == "" and host.bounds(id, "w") == 0)
  end
  host.silent()
  click(title)
  assert(not host.exists(title))
  host.expect_close(25)
  return nil
end

local function upgrade(row)
  click("SWsale " .. row)
  click("swsales_accept")
  assert(host.files_unchanged())
end

local function purchase()
  assert(not host.exists(toolbar))
  upgrade(8)
  assert(host.balance() == 5000 and host.exists(toolbar) and not host.exists(title))
  host.advance(701)
  assert(host.bounds(toolbar, "x") == 195 and host.bounds(toolbar, "y") == 726)
  host.set_balance(100000)
  click("hud_memory")
  click(toolbar)
  return nil
end

local function toolbar_rejected_purchase()
  local base = host.control("hud_memory")
  upgrade(8)
  local error = host.diagnostic()
  assert(host.modal() and host.contains(error, "fixture rejected the toolbar upgrade layout"), error)
  assert(host.same_world() and not host.owns("HUD_ConnectionAnalysis"))
  assert(host.control("hud_memory") == base and not host.exists("partial_upgrade") and not host.exists(toolbar))
  host.dismiss()
  click("hud_memory")
  assert(host.exists("memory_title"), "Rejected upgrade retired the existing toolbar action")
  return nil
end

local function toolbar_hidden_purchase()
  local base = host.control("hud_memory")
  upgrade(8)
  assert(host.balance() == 5000 and host.owns("HUD_ConnectionAnalysis"))
  assert(host.control("hud_memory") == base and not host.exists(toolbar) and not host.modal())
  return nil
end

local function upgrades()
  assert(not host.exists("hud_lanview") and host.contains(host.caption("SWsale 11"), "HUD_LANView"))
  upgrade(11)
  assert(host.balance() == 50000 and host.owns("HUD_LANView") and host.caption("hud_lanview") == "LAN")
  assert(host.bounds("hud_lanview", "x") >= host.bounds(toolbar, "x") + host.bounds(toolbar, "w"))
  click("hud_lanview")
  assert(not host.exists("lan_overlay") and host.contains(host.caption("SWsale 10"), "HUD_MapShowTrace"))
  upgrade(10)
  assert(host.owns("HUD_MapShowTrace") and host.balance() == 45000)
  host.set_balance(100000)
  return nil
end

local function launch(name, group)
  click("hud_software")
  host.advance(600)
  click("hud_swmenu " .. group)
  host.advance(500)
  local id = host.find_control("hud_software ", name)
  assert(id ~= "")
  click(id)
  local task = host.task(name)
  assert(task > 0)
  return task
end

local function bypass(name)
  local task = launch(name, 5)
  assert(host.phase(name) ~= "" and host.selected() == task)
  return task
end

local function task_button(task, button)
  local id = "sbypass_" .. button .. " " .. task
  local offset = button == "main" and 16 or 4
  local x, y = host.bounds(id, "x") + offset, host.bounds(id, "y") + offset
  host.move_at(x, y)
  host.down_at(x, y)
  host.release_at(x, y)
end

local function replacement()
  assert(not host.exists(title) and host.exists("compact_close"))
  host.advance(249)
  assert(host.bounds("second", "w") == 0)
  host.advance(1)
  assert(host.bounds("second", "x") == 800)
  assert(host.buy("proxy-bypass", 5))
  local task = bypass("Proxy_Bypass")
  click("first")
  assert(host.selected() == task and not host.bypassed(0))
  click("missing")
  assert(host.modal() and host.contains(host.diagnostic(), "Invalid diagram command"))
  host.dismiss()
  assert(host.selected() == task and not host.bypassed(0))
  click("second")
  assert(host.selected() == 0 and host.bypassed(0))
  host.silent()
  click("compact_close")
  assert(not host.exists("compact_close"))
  host.expect_close(45)
  return nil
end

local function refresh_policy_reload()
  host.set_speed(0)
  click(toolbar)
  click(toolbar)
  local started = host.millis()
  local deadline = started + 4000 - started % 1000
  local record = host.record()
  local market = host.control("swsales_accept")

  local function reload_policy(name)
    host.select_manifest("analysis-reload", name)
    host.key("F5", false)
    return host.diagnostic()
  end

  local diagnostic = reload_policy("refresh-hold")
  assert(diagnostic == "" and not host.modal(), diagnostic)
  local held_title, held_proxy = host.control(title), host.control(proxy)
  host.tick(deadline - host.millis() + 500)
  assert(host.caption(proxy) == "Scanning..." and host.control(proxy) == held_proxy)

  diagnostic = reload_policy("refresh-invalid")
  assert(host.modal() and host.contains(diagnostic, "Invalid Connection Analysis refresh selection"), diagnostic)
  assert(host.control(title) == held_title and host.control(proxy) == held_proxy)
  host.dismiss()
  host.tick(1)
  assert(host.caption(proxy) == "Scanning...")

  diagnostic = reload_policy("refresh-default")
  assert(diagnostic == "" and not host.modal(), diagnostic)
  assert(host.caption(proxy) == "Scanning...")
  host.tick(1)
  assert(host.caption(proxy) == "Proxy" and host.tooltip(proxy) == "Proxy / Active")
  assert(host.control("swsales_accept") == market and host.record() == record)
  host.set_speed(1)
end

local function reload()
  local pack, first, second = "analysis-reload", "first", "second"
  refresh_policy_reload()
  assert(host.buy("proxy-bypass", 5))
  local selected = bypass("Proxy_Bypass")
  host.set_speed(0)
  click(toolbar)
  click(toolbar)
  assert(host.selected() == selected and host.caption(proxy) == "Scanning...")
  local started = host.millis()
  local deadline = started + 4000 - started % 1000
  local old_title, old_proxy = host.control(title), host.control(proxy)

  host.select_manifest(pack, "invalid")
  host.key("F5", false)
  assert(host.modal() and host.diagnostic() ~= "")
  assert(host.control(title) == old_title and host.control(proxy) == old_proxy)
  assert(not host.exists("compact_close") and host.selected() == selected)
  host.dismiss()

  host.select_manifest(pack, "replacement")
  local x, y = host.bounds(proxy, "x"), host.bounds(proxy, "y")
  host.mouse(proxy, true)
  host.key("F5", false)
  assert(host.diagnostic() == "" and host.exists("compact_close") and not host.exists(title))
  assert(host.bounds(first, "x") == x and host.bounds(first, "y") == y)
  host.mouse(first, false)
  host.activate_retired(old_proxy)
  assert(host.selected() == selected and not host.bypassed(0))

  host.tick(deadline - host.millis() - 1)
  assert(host.bounds(second, "w") == 0)
  host.tick(1)
  assert(host.bounds(second, "w") == 32)

  host.select_manifest(pack, "revised")
  host.key("F5", false)
  assert(host.diagnostic() == "" and host.exists("reloaded_close") and not host.exists("compact_close"))
  assert(host.bounds(second, "w") == 32 and host.selected() == selected and host.connected())
  host.set_speed(1)
  click(first)
  assert(host.selected() == 0 and host.bypassed(0))

  host.select_manifest(pack, "replacement")
  host.key("F5", false)
  assert(host.diagnostic() == "" and host.exists("compact_close"))
  assert(host.bypassed(0) and host.phase("Proxy_Bypass") == "active")
  host.select_manifest(pack, "invalid")
  click("compact_close")
  click(toolbar)
  assert(host.exists("compact_close") and host.bounds(second, "w") == 0)
  return nil
end

local function select_proxy()
  assert(not host.file_access() and not host.log_access())
  assert(host.buy("proxy-bypass", 5))
  local task = bypass("Proxy_Bypass")
  click(firewall)
  assert(host.selected() == 0 and not host.bypassed(0) and not host.bypassed(1))
  task_button(task, "main")
  assert(host.selected() == task)
  click(proxy)
  return task
end

local function custom()
  select_proxy()
  assert(host.selected() == 0 and not host.bypassed(0) and host.phase("Proxy_Bypass") == "idle")
  return nil
end

local function devices()
  local task = select_proxy()
  assert(host.bypassed(0) and host.effective("Proxy_Bypass") and host.log_access() and not host.bypassed(1))
  host.advance(1000)
  task_button(task, "pause")
  assert(not host.bypassed(0) and not host.log_access() and host.phase("Proxy_Bypass") == "paused")
  task_button(task, "pause")
  assert(host.bypassed(0))
  task_button(task, "close")
  assert(not host.bypassed(0) and host.phase("Proxy_Bypass") == "" and not host.log_access())

  assert(host.buy("firewall-bypass", 5))
  task = bypass("Firewall_Bypass")
  click(firewall)
  assert(host.bypassed(1) and not host.bypassed(0) and host.file_access())
  host.advance(1000)
  task_button(task, "close")
  assert(not host.bypassed(1) and not host.file_access())

  assert(host.buy("monitor-bypass", 4))
  task = bypass("Monitor_Bypass")
  click(monitor)
  assert(not host.bypassed(2) and host.phase("Monitor_Bypass") == "idle")
  host.advance(1000)
  task_button(task, "close")
  assert(host.buy("monitor-bypass", 5))
  bypass("Monitor_Bypass")
  click(monitor)
  assert(host.bypassed(2) and host.effective("Monitor_Bypass") and host.unchanged_security())
  assert(host.password_trace(true) and not host.password_trace(false))
  assert(host.saved_security())
  return nil
end

local function transition_policy()
  assert(host.buy("proxy-bypass", 5))
  local proxy_task = bypass("Proxy_Bypass")
  host.activate("sbypass_pause " .. proxy_task)
  host.tick(1)
  assert(host.phase("Proxy_Bypass") == "idle" and not host.bypassed(0))
  click(proxy)
  host.advance(1000)
  task_button(proxy_task, "pause")
  assert(host.phase("Proxy_Bypass") == "active" and host.bypassed(0) and host.log_access())

  assert(host.buy("firewall-bypass", 5))
  local firewall_task = bypass("Firewall_Bypass")
  click(firewall)
  host.advance(1000)
  assert(host.bypassed(1) and host.file_access())
  task_button(firewall_task, "pause")
  assert(host.phase("Firewall_Bypass") == "paused" and not host.bypassed(1) and not host.file_access())
  task_button(firewall_task, "pause")
  host.tick(1)
  local error = host.diagnostic()
  assert(host.contains(error, "invalid phase transition"), error)
  assert(host.phase("Firewall_Bypass") == "paused" and not host.bypassed(1) and host.bypassed(0))
  if host.modal() then host.dismiss() end

  click("worldmap_connect")
  for _ = 1, 8 do
    if host.task("Proxy_Bypass") == 0 and host.task("Firewall_Bypass") == 0 then break end
    host.advance(1000)
  end
  assert(not host.connected() and host.task("Proxy_Bypass") == 0 and host.task("Firewall_Bypass") == 0)
  assert(host.unchanged_security())
  return nil
end

local function connection_policy()
  assert(host.buy("proxy-bypass", 5))
  local proxy_task = bypass("Proxy_Bypass")
  click(proxy)
  assert(host.bypassed(0))
  assert(host.buy("firewall-bypass", 5))
  local firewall_task = bypass("Firewall_Bypass")
  click(firewall)
  host.advance(1000)
  task_button(firewall_task, "pause")
  assert(host.phase("Firewall_Bypass") == "paused" and not host.bypassed(1))
  assert(host.buy("monitor-bypass", 5))
  local monitor_task = bypass("Monitor_Bypass")
  assert(host.phase("Monitor_Bypass") == "idle")

  host.set_speed(0)
  host.change_connection(false)
  assert(not host.connected())
  host.change_connection(true)
  assert(host.connected() and not host.bypassed(0) and not host.bypassed(1) and not host.bypassed(2))
  assert(host.task("Proxy_Bypass") == proxy_task and host.phase("Proxy_Bypass") == "idle")
  assert(host.task("Firewall_Bypass") == firewall_task and host.phase("Firewall_Bypass") == "idle")
  assert(host.task("Monitor_Bypass") == monitor_task)

  host.set_speed(1)
  for _ = 1, 8 do host.tick(1000) end
  assert(not host.bypassed(0) and not host.bypassed(1) and not host.bypassed(2))
  assert(host.task("Firewall_Bypass") == 0)
  if host.custom_connection_policy() then
    local error = host.diagnostic()
    assert(host.contains(error, "fixture bypass connection rule failed"), error)
    assert(host.task("Proxy_Bypass") == proxy_task and host.task("Monitor_Bypass") == 0)
    if host.modal() then host.dismiss() end

    host.activate("sbypass_main " .. proxy_task)
    host.tick(1)
    assert(host.selected() == proxy_task)
    host.activate(proxy)
    host.tick(1)
    assert(host.bypassed(0))
    host.change_connection(true)
    assert(host.connected() and not host.bypassed(0))
    for _ = 1, 8 do host.tick(1000) end
    assert(host.task("Proxy_Bypass") == 0 and host.diagnostic() == "")
  else
    assert(host.task("Proxy_Bypass") == 0 and host.task("Monitor_Bypass") == monitor_task)
    assert(host.diagnostic() == "")
  end
  assert(host.unchanged_security())
  return nil
end

local function target_policy()
  assert(host.buy("proxy-bypass", 5))
  local task = bypass("Proxy_Bypass")
  click(firewall)
  assert(host.selected() == task and host.phase("Proxy_Bypass") == "idle")
  assert(not host.bypassed(0) and not host.bypassed(1))

  click(proxy)
  assert(host.selected() == 0 and host.bypassed(0) and host.phase("Proxy_Bypass") == "active")
  host.advance(1000)
  task_button(task, "main")
  assert(host.selected() == task)
  click(monitor)
  assert(host.selected() == 0 and host.bypassed(0) and not host.bypassed(2))

  assert(host.buy("ip-probe", 3))
  local probe = launch("IP_Probe", 10)
  click(firewall)
  host.tick(1)
  local diagnostic = host.diagnostic()
  assert(host.contains(diagnostic, "Unavailable Connection Analysis target action"), diagnostic)
  assert(host.selected() == probe and host.bypassed(0) and host.phase("Proxy_Bypass") == "active")
  return nil
end

local function window_policy()
  assert(host.buy("proxy-bypass", 5))
  local first = bypass("Proxy_Bypass")
  click(proxy)
  assert(host.phase("Proxy_Bypass") == "active")
  host.advance(1000)
  local custom = host.custom_window_policy()
  local first_main = "sbypass_main " .. first
  local pause = "sbypass_pause " .. first
  local status = "sbypass_status " .. first
  local first_control = host.control(first_main)
  assert(host.bounds(first_main, "w") == (custom and 38 or 32))
  assert(host.bounds(status, "x") - host.bounds(first_main, "x") == (custom and 22 or 19))
  assert(host.tooltip(pause) == (custom and "Hold Proxy_Bypass" or "Pause or resume Proxy_Bypass"))
  local function status_color()
    return host.rgb(host.bounds(status, "x") + 4, host.bounds(status, "y") + 4)
  end
  if not host.retail() then assert(status_color() == (custom and 0x4b69b9 or 0x379b46)) end
  host.activate(pause)
  host.show_modal()
  host.tick(0)
  assert(host.modal() and host.phase("Proxy_Bypass") == "active", "A queued pause ran behind the modal")
  host.dismiss()
  host.tick(0)
  assert(host.phase("Proxy_Bypass") == "active" and host.control(first_main) == first_control,
         "A blocked pause survived dismissal")

  task_button(first, "pause")
  assert(host.phase("Proxy_Bypass") == "paused" and host.control(first_main) == first_control)
  if not host.retail() then assert(status_color() == 0xbe373c) end
  task_button(first, "pause")
  assert(host.phase("Proxy_Bypass") == "active")

  assert(host.buy("firewall-bypass", 5))
  local second = bypass("Firewall_Bypass")
  local second_main = "sbypass_main " .. second
  local second_control = host.control(second_main)
  assert(host.stacked_above(second_main, first_main))

  host.activate(first_main)
  host.tick(0)
  assert(host.stacked_above(first_main, second_main))
  assert(host.selected() == (custom and second or first))

  local close = "sbypass_close " .. first
  host.activate(close)
  host.tick(0)
  if custom then
    assert(host.control(first_main) == first_control and host.phase("Proxy_Bypass") == "active")
  else
    assert(not host.exists(first_main) and host.phase("Proxy_Bypass") == "")
  end
  assert(host.control(second_main) == second_control and host.phase("Firewall_Bypass") == "idle")
  assert(host.diagnostic() == "")
  return nil
end

local function placement_policy()
  local custom = host.custom_placement()
  assert(host.buy("proxy-bypass", 5))
  local task = bypass("Proxy_Bypass")
  local main = "sbypass_main " .. task
  local control = host.control(main)
  host.move_at(96, 320)
  host.tick(1)
  assert(host.bounds(main, "x") == (custom and 100 or 99))
  assert(host.bounds(main, "y") == (custom and 100 or 320))
  click(toolbar)
  assert(not host.exists(title) and host.phase("Proxy_Bypass") == "idle" and host.bounds(main, "w") == 32)
  click(toolbar)
  click(proxy)
  host.advance(1000)
  assert(host.phase("Proxy_Bypass") == "active")
  local x, y = host.bounds(main, "x"), host.bounds(main, "y")
  assert(x == host.bounds(proxy, "x") and y == host.bounds(proxy, "y"))
  click(toolbar)
  assert(not host.exists(title))
  assert(host.control(main) == control and host.bounds(main, "w") == (custom and 32 or 0))

  click(toolbar)
  assert(host.exists(title) and host.bounds(main, "x") == x and host.bounds(main, "y") == y)
  task_button(task, "pause")
  assert(host.phase("Proxy_Bypass") == "paused" and not host.bypassed(0))
  click(toolbar)
  assert(host.bounds(main, "w") == (custom and 32 or 0))
  click(toolbar)
  assert(host.control(main) == control and host.bounds(main, "x") == x and host.bounds(main, "y") == y)
  if custom then
    host.set_speed(4)
    host.tick(1)
    local error = host.diagnostic()
    assert(host.contains(error, "Invalid Security Bypass placement"), error)
    assert(host.bounds(main, "x") == x and host.bounds(main, "y") == y and host.task("Proxy_Bypass") == task)
    if host.modal() then host.dismiss() end
    host.tick(1)
    assert(host.diagnostic() == "")
  end
  return nil
end

local function motion_reload()
  assert(host.buy("proxy-bypass", 5))
  local task = bypass("Proxy_Bypass")
  local main = "sbypass_main " .. task
  local pack = "bypass-window-motion"
  local destination = host.bounds(proxy, "x")
  local top = host.bounds(proxy, "y")
  local bottom = top + host.bounds(proxy, "h") - host.bounds(main, "h")
  local function x() return host.bounds(main, "x") end
  local function reselect()
    task_button(task, "main")
    host.move_at(120, 330)
    host.tick(1)
    assert(host.selected() == task)
  end
  local function begin_move()
    host.activate(proxy)
    host.tick(1)
    assert(host.selected() == 0 and host.bypassed(0))
  end

  host.move_at(120, 330)
  host.tick(1)
  local origin = x()
  assert(origin == 123 and host.bounds(main, "y") == 330)
  begin_move()
  host.tick(250)
  local previous = host.control(main)
  host.select_manifest(pack, "motion")
  host.point_at(main)
  local midway = x()
  assert(midway > origin and midway < destination)
  host.key("F5", false)
  assert(not host.modal() and host.diagnostic() == "" and host.control(main) ~= previous)
  assert(x() == midway and host.task("Proxy_Bypass") == task and host.bypassed(0))

  host.tick(500)
  assert(x() > midway and x() < destination, "Reload sped up the existing move")
  host.tick(300)
  assert(x() == destination and host.bounds(main, "y") == bottom, "Reload changed the original landing edge")

  reselect()
  assert(x() == 132 and host.bounds(main, "y") == 322, "Replacement pickup offset was ignored")
  begin_move()
  host.tick(200)
  assert(x() == 132 + (destination - 132) // 2, "Replacement duration did not reach its midpoint")
  host.tick(200)
  assert(x() == destination and host.bounds(main, "y") == top, "Replacement motion missed its landing edge")

  local accepted = host.control(main)
  host.select_manifest(pack, "bad-motion")
  host.point_at(main)
  host.key("F5", false)
  assert(host.modal() and host.contains(host.diagnostic(), "View value outside supported range"))
  assert(host.control(main) == accepted and x() == destination and host.bypassed(0))
  host.dismiss()
  reselect()
  assert(x() == 132 and host.bounds(main, "y") == 322, "Rejected reload replaced the accepted pickup offset")

  host.select_manifest(pack, "legacy-motion")
  host.point_at(main)
  host.key("F5", false)
  assert(not host.modal() and host.diagnostic() == "")
  begin_move()
  host.tick(400)
  assert(x() == destination and host.bounds(main, "y") == bottom, "Legacy motion lost its bottom alignment")
  return nil
end

local function window_reload()
  assert(host.buy("proxy-bypass", 5))
  local first = bypass("Proxy_Bypass")
  click(proxy)
  host.advance(1000)
  local suffix = " " .. first
  local main = "sbypass_main" .. suffix
  local old_pause = "sbypass_pause" .. suffix
  local toggle = "sbypass_toggle" .. suffix
  local close = "sbypass_close" .. suffix
  local x, y = host.bounds(main, "x"), host.bounds(main, "y")
  assert(host.phase("Proxy_Bypass") == "active" and host.effective("Proxy_Bypass"))
  task_button(first, "pause")
  assert(host.phase("Proxy_Bypass") == "paused" and not host.effective("Proxy_Bypass"))

  assert(host.buy("firewall-bypass", 5))
  local second = bypass("Firewall_Bypass")
  local sibling = "sbypass_main " .. second
  host.set_speed(0)
  host.tick(1)
  local selected = host.selected()
  local sibling_control = host.control(sibling)
  local cpu = host.control("svb_priority 0")
  local retired_pause = host.control(old_pause)
  assert(host.stacked_above(sibling, main))

  host.point_at(old_pause)
  host.key("F5", false)
  assert(not host.modal() and host.diagnostic() == "")
  assert(host.selected() == selected and host.task("Proxy_Bypass") == first)
  assert(host.control("svb_priority 0") == cpu and host.control(sibling) == sibling_control)
  assert(host.stacked_above(sibling, main))
  assert(host.bounds(main, "x") == x and host.bounds(main, "y") == y and host.bounds(main, "w") == 38)
  assert(host.tooltip(toggle) == "Hold Proxy_Bypass" and not host.exists(old_pause))
  assert(host.phase("Proxy_Bypass") == "paused" and not host.effective("Proxy_Bypass"))
  host.activate_retired(retired_pause)
  host.tick(1)
  assert(host.phase("Proxy_Bypass") == "paused")
  host.activate(toggle)
  host.tick(1)
  assert(host.phase("Proxy_Bypass") == "active" and host.effective("Proxy_Bypass"))

  host.point_at(toggle)
  host.key("F5", false)
  assert(not host.modal() and host.diagnostic() == "")
  assert(host.task("Proxy_Bypass") == first and host.effective("Proxy_Bypass"))
  local accepted = host.control(toggle)
  host.select_manifest("bypass-window-reload", "bad-placement")
  host.point_at(toggle)
  host.key("F5", false)
  assert(host.modal() and host.contains(host.diagnostic(), "Invalid Security Bypass placement"))
  assert(host.control(toggle) == accepted and host.effective("Proxy_Bypass"))
  host.dismiss()

  host.select_manifest("bypass-window-reload", "bad")
  host.point_at(toggle)
  host.key("F5", false)
  assert(host.modal() and host.contains(host.diagnostic(), "fixture bypass layout rejection"))
  assert(host.control(toggle) == accepted and host.effective("Proxy_Bypass"))
  assert(host.control(sibling) == sibling_control and host.selected() == selected)
  host.dismiss()
  host.activate(close)
  host.tick(1)
  assert(host.task("Proxy_Bypass") == 0 and host.control(sibling) == sibling_control)
  return nil
end

local function report()
  host.disable(2)
  assert(host.buy("ip-probe", 3))
  local suffix = " " .. launch("IP_Probe", 10)
  assert(host.probe("IP_Probe"))
  click(firewall)
  assert(host.selected() == 0 and not host.bypassed(1))
  click("ipprobe_display" .. suffix)
  host.key("Escape", false)
  host.text_input("128.185.0.8")
  assert(host.caption("ipprobe_display" .. suffix) == "128.185.0.8")
  local count = host.messages()
  click("ipprobe_go" .. suffix)
  host.advance(1100)
  assert(host.messages() == count + 1)
  local body = host.latest()
  assert(host.contains(body, "Monitor, level 5 · Disabled · Bypassed"))
  assert(host.contains(body, "Proxy, level 5 · Enabled\n"))
  assert(host.links_unchanged() and host.bypassed(2) and host.unchanged_security())
  click("ipprobe_close" .. suffix)
  host.advance(1000)
  task_button(host.task("Monitor_Bypass"), "close")
  return nil
end

local function disconnect()
  refresh()
  bypass("Proxy_Bypass")
  assert(host.caption(proxy) == "Scanning...")
  click(proxy)
  assert(host.bypassed(0))
  click("worldmap_connect")
  for _ = 1, 8 do
    if host.phase("Proxy_Bypass") == "" then break end
    host.advance(1000)
  end
  assert(host.phase("Proxy_Bypass") == "" and not host.connected())
  clear()
  return nil
end

local function restored()
  assert(host.exists(toolbar) and not host.exists(title))
  assert(host.caption("hud_lanview") == "LAN" and not host.exists("lan_overlay"))
  return nil
end

return {
  purchase = purchase, scan = scan, upgrades = upgrades, devices = devices,
  toolbar_rejected_purchase = toolbar_rejected_purchase, toolbar_hidden_purchase = toolbar_hidden_purchase,
  report = report, target_policy = target_policy, placement_policy = placement_policy,
  transition_policy = transition_policy, connection_policy = connection_policy,
  window_policy = window_policy, window_reload = window_reload, motion_reload = motion_reload,
  disconnect = disconnect, restored = restored, replacement = replacement, reload = reload, custom = custom
}
