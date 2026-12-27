-- SPDX-License-Identifier: GPL-3.0-or-later

local function bundled()
  local task = host.selected()
  assert(task ~= 0)
  host.secondary_release(true)
  assert(host.selected() == task and not host.reported())

  host.speed(0)
  host.secondary_release(false)
  assert(host.selected() == task and not host.reported())

  host.speed(1)
  host.secondary_release(false)
  assert(host.selected() == 0 and not host.reported())
  return nil
end

local function replacement()
  local task = host.selected()
  assert(task ~= 0)
  host.secondary_release(false)
  assert(host.selected() == task and not host.reported())

  host.speed(3)
  host.secondary_release(true)
  assert(host.selected() == task and not host.reported() and not host.modal())
  host.secondary_release(false)
  assert(host.selected() == task and host.reported() and host.modal())
  return nil
end

local title = "tutorial_title 1"

local function drag_started()
  host.speed(1)
  local x, y = host.axis(title, "x"), host.axis(title, "y")
  host.pointer("down", x + 40, y + 5)
  host.pointer("motion", x + 80, y + 35)
  assert(host.axis(title, "x") == x + 40)
  return x, y
end

local function capture_lifetime()
  local x, y = drag_started()
  local drop_x, drop_y = x + 120, y + 75
  host.probe_release(drop_x, drop_y)
  host.pointer("release", drop_x, drop_y)
  assert(host.axis(title, "x") == x + 80 and not host.probe_released())

  drag_started()
  host.retire_tutorial()
  assert(not host.exists(title))
  host.pointer("release", drop_x, drop_y)
  assert(host.probe_released() and not host.reported())
  return nil
end

local function route_to_desktop()
  local x, y = drag_started()
  local drop_x, drop_y = x + 120, y + 75
  host.probe_release(drop_x, drop_y)
  host.pointer("release", drop_x, drop_y)
  assert(host.probe_released() and host.axis(title, "x") == x + 40)
  assert(host.selected() == 0 and not host.reported())
  return nil
end

local function invalid_capture_route()
  local x, y = drag_started()
  local drop_x, drop_y = x + 120, y + 75
  host.probe_release(drop_x, drop_y)
  host.pointer("release", drop_x, drop_y)
  assert(not host.probe_released() and host.axis(title, "x") == x + 40)
  assert(host.selected() == 0 and host.reported() and host.modal())
  return nil
end

return {
  bundled = bundled, replacement = replacement,
  capture_lifetime = capture_lifetime, route_to_desktop = route_to_desktop,
  invalid_capture_route = invalid_capture_route,
}
