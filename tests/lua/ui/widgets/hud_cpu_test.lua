-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
  host.test("route", "hacker-elite:entry", "")
  host.test("scale", "hacker-elite:hud-cpu", "")
  host.test("rows", "hacker-elite:hud-cpu", "")
  host.test("actions", "hacker-elite:hud-cpu", "")
  host.test("request", "hacker-elite:desktop-cpu-request", "")
  host.test("service", "hacker-elite:desktop-cpu-service", "")
  host.test("replacement", "hacker-elite:hud-cpu", "compact-cpu")
  return nil
end

local function route()
  assert(host.lookup("hud.cpu") == "hacker-elite:hud-cpu")
  assert(host.event("hud.cpu", "key", "Return", 0, 0, false) == "")
  assert(host.event("hud.cpu", "action", "increase", 0, 0, false) == "increase")
  return nil
end

local function scale()
  local state = host.open()
  host.expect_rect("mask", "svb_mask", 332, 11, 106, 11)
  host.expect_label("label", "svb_titlebar", "hacker-elite:hud.cpu.title", 335, 0, 100, 12)
  host.expect_label("scale", "svb_scalebar", "hacker-elite:hud.cpu.scale", 335, 15, 100, 5)
  assert(host.step_row("compose", state, -1, "") == "form")
  return nil
end

local function rows()
  local state = host.open()
  local function check(index, y, name, key)
    host.expect_rect("mask", "svb_priority_mask " .. index, 335, y, 100, 10)
    host.expect_meter("meter", "svb_priority " .. index, key, 335, y, 100, 10, 500, "show")
    host.expect_arrow("arrow", "svb_decrease " .. index, "<", 324, y, 10, 10, "decrease")
    host.expect_arrow("arrow", "svb_increase " .. index, ">", 436, y, 10, 10, "increase")
    assert(host.step_row("compose", state, index, name) == "form")
  end
  check(0, 23, "Tutorial", "hacker-elite:tutorial.ui.task.title")
  check(1, 38, "Dictionary_Hacker", "hacker-elite:software.market.product.dictionary-hacker.name")
  check(2, 53, "Other", "")
  return nil
end

local function command(state, event, name, argument)
  assert(host.handle(state, event, false) == state)
  assert(host.command() == name and host.argument() == argument)
end

local function actions()
  local state = host.open()
  command(state, "show", "show", "")
  command(state, "decrease", "priority", "decrease")
  command(state, "increase", "priority", "increase")
  assert(host.handle(state, "close", false) == "" and host.command() == "")
  return nil
end

local function replacement()
  local state = host.open()
  command(state, "raise", "priority", "increase")
  command(state, "open", "show", "")
  return nil
end

local function request()
  assert(host.desktop_cpu_request("show", "", true) == "show")
  assert(host.desktop_cpu_request("priority", "increase", true) == "increase")
  assert(host.desktop_cpu_request("priority", "decrease", true) == "decrease")
  assert(host.desktop_cpu_request("show", "", false) == "")
  assert(host.desktop_cpu_request("priority", "increase", false) == "")
  return nil
end

local function service()
  local order = host.desktop_cpu_service
  assert(order("none", false) == "sync")
  assert(order("none", true) == "sync attach sync-after-presentation")
  assert(order("show", false) == "sync show sync-after-presentation")
  assert(order("show", true) == "sync attach show sync-after-presentation")
  for _, change in ipairs({"increase", "decrease"}) do
    assert(order(change, false) == change .. " sync")
    assert(order(change, true) == change .. " sync attach sync-after-presentation")
  end
  return nil
end

return {
  cases = cases, route = route, scale = scale, rows = rows, actions = actions,
  replacement = replacement, request = request, service = service,
}
