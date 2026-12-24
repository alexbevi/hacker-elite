-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
  host.test("compact", "hacker-elite:compact-map", "")
  host.test("expanded", "hacker-elite:expanded-map", "")
  host.test("alternateCompact", "hacker-elite:compact-map", "alternate-map")
  host.test("alternateExpanded", "hacker-elite:expanded-map", "alternate-map")
  return nil
end

local function check(state, connected, count, cursor, visible, prefix, base, accent, factor)
  host.expect_route_style("route_style", visible, prefix, base, accent, factor)
  assert(host.step_route("compose", state, "route", connected, count, cursor) == "form")
end

local function trace(factor, planned)
  local state = host.open()
  local function route(connected, count, cursor, prefix)
    check(state, connected, count, cursor, connected and count or planned, prefix, 0xffffff, 0xff0000, factor)
  end

  host.stub_flag("has_upgrade", "HUD_MapShowTrace", false)
  route(true, 4, 2, 4)
  host.stub_flag("has_upgrade", "HUD_MapShowTrace", true)
  route(true, 4, -1, 4)
  route(true, 4, 0, 4)
  route(true, 4, 1, 3)
  route(true, 4, 3, 1)
  route(true, 4, 4, 4)
  route(true, 256, 255, 1)
  route(false, 4, 2, planned)
  check(state, false, 1, -1, 1, 1, 0xffffff, 0xff0000, factor)
  return nil
end

local function alternate()
  local state = host.open()
  check(state, true, 4, -1, 4, 1, 0x55ddaa, 0xaa44ee, 1)
  check(state, false, 4, -1, 4, 4, 0x55ddaa, 0xaa44ee, 1)
  return nil
end

return {
  cases = cases,
  compact = function() return trace(1, 1) end,
  expanded = function() return trace(2, 4) end,
  alternateCompact = alternate,
  alternateExpanded = alternate,
}
