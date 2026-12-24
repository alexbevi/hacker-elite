-- SPDX-License-Identifier: GPL-3.0-or-later
local target = "hacker-elite:compact-map"

local function cases()
  host.test("route", "hacker-elite:entry", "")
  host.test("layout", target, "")
  host.test("actions", target, "")
  host.test("replacement", target, "alternate-map")
  return nil
end

local function route()
  assert(host.lookup("map.compact") == target)
  assert(host.event("map.compact", "key", "Return", 0, 0, false) == "")
  assert(host.event("map.compact", "action", "expand", 0, 0, false) == "expand")
  return nil
end

local function layout()
  local function check(width, defcon, image, x, w, h)
    local tip = "hacker-elite:map.compact.tooltip"
    host.expect_region("region", "worldmap_smallmap", x, 3, w, h, "expand", tip)
    host.expect_rect("route_map", image, 100, 1, 0x518ad7, 0x6666cc)
    host.expect_region("region", "worldmap_connect", x, h + 4, w, 15, "disconnect", "hacker-elite:map.disconnect.tooltip")
    host.expect_text("connected_button", "hacker-elite:map.disconnect.label")
    host.expect_region("region", "worldmap_toprightclick", width - 3, 0, 3, 3, "expand", tip)
    host.expect_string_integer("transition_sound", "close.wav", 25)
    assert(host.step("compose", host.open(), width, defcon) == "form")
  end
  check(1024, false, "worldmapsmall.tif", 725, 296, 157)
  check(640, true, "worldmapsmall_defcon.tif", 452, 185, 98)
  return nil
end

local function actions()
  local state = host.open()
  for _, connected in ipairs({ true, false }) do
    assert(host.handle(state, "expand", connected) == state)
    assert(host.command() == "expand" and host.argument() == "")
  end
  assert(host.handle(state, "disconnect", true) == state)
  assert(host.command() == "disconnect" and host.argument() == "")
  assert(host.handle(state, "disconnect", false) == "" and host.command() == "")
  assert(host.handle(state, "other", true) == "" and host.command() == "")
  return nil
end

local function replacement()
  local state = host.open()
  assert(host.handle(state, "leave", true) == state and host.command() == "disconnect")
  assert(host.handle(state, "leave", false) == state and host.command() == "expand")
  assert(host.handle(state, "ignore", true) == state and host.command() == "")
  return nil
end

return { cases = cases, route = route, layout = layout, actions = actions, replacement = replacement }
