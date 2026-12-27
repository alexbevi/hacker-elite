-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
  host.test("route", "hacker-elite:entry", "")
  host.test("panes", "hacker-elite:hud-toolbar", "")
  host.test("launcher", "hacker-elite:hud-toolbar", "")
  host.test("lan_view", "hacker-elite:hud-toolbar", "")
  host.test("replacement", "hacker-elite:hud-toolbar", "compact-toolbar")
  return nil
end

local function route()
  assert(host.lookup("hud.toolbar") == "hacker-elite:hud-toolbar")
  assert(host.event("hud.toolbar", "key", "Return", 0, 0, false) == "")
  assert(host.event("hud.toolbar", "action", "memory", 0, 0, false) == "memory")
  return nil
end

local function navigate(state, action, upgraded, selected, expected)
  assert(host.resolve(state, action, upgraded, selected) == state)
  assert(host.command() == "navigate" and host.argument() == expected)
end

local analysis = "hacker-elite:connection-analysis"
local memory = "hacker-elite:memory-pane"

local function panes()
  local state = host.open()
  navigate(state, "send-mail", false, "none", "hacker-elite:mail-composer")
  navigate(state, "send-mail", false, "hacker-elite:mail-composer", "none")
  assert(host.resolve(state, "connection-analysis", false, memory) == "" and host.command() == "")
  navigate(state, "connection-analysis", true, memory, analysis)
  navigate(state, "connection-analysis", true, analysis, "none")
  for _, action in ipairs({ "hardware", "memory", "status", "finance" }) do
    local form = "hacker-elite:" .. action .. "-pane"
    navigate(state, action, true, analysis, form)
    navigate(state, action, false, form, "none")
  end
  assert(host.resolve(state, "unknown", true, "none") == "" and host.command() == "")
  return nil
end

local function launcher()
  local state = host.open()
  navigate(state, "software", false, memory, "hacker-elite:software-launcher")
  navigate(state, "software", true, analysis, "hacker-elite:software-launcher")
  return nil
end

local function lan_view()
  local state = host.open()
  assert(host.route(state, "lan-view", true, memory, false) == "" and host.command() == "")
  assert(host.route(state, "lan-view", false, memory, true) == state)
  assert(host.command() == "toggle-lan" and host.argument() == "")
  return nil
end

local function replacement()
  local state = host.open()
  navigate(state, "shortcut", true, "none", "hacker-elite:finance-pane")
  navigate(state, "shortcut", true, "hacker-elite:finance-pane", analysis)
  return nil
end

return { cases = cases, route = route, panes = panes, launcher = launcher, lan_view = lan_view, replacement = replacement }
