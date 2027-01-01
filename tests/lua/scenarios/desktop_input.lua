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

local function reload_capture_route()
  local function release(x, y, handed_off)
    host.probe_release(x + 120, y + 75)
    host.pointer("release", x + 120, y + 75)
    assert(host.probe_released() == handed_off, "Unexpected pointer release recipient")
    assert(host.axis(title, "x") == x + (handed_off and 40 or 80))
  end

  local x, y = drag_started()
  host.write_pointer_policy([[
    return {route = function(event, owner)
      assert(owner == "tutorial")
      return event == "primary-release" and "desktop" or "capture"
    end}
  ]])
  host.key("Shift+Alt+F5", false)
  release(x, y, false)
  local drag_diagnostic = host.diagnostic()
  assert(drag_diagnostic == "", drag_diagnostic)

  host.key("Shift+Alt+F5", false)
  assert(not host.reported() and not host.modal(), "Valid capture policy was rejected")
  x, y = drag_started()
  release(x, y, true)

  host.write_pointer_policy("return {wrong = function() return 'capture' end}")
  host.key("Shift+Alt+F5", false)
  local diagnostic = host.diagnostic()
  assert(host.modal() and host.contains(diagnostic, "desktop-pointer-capture"), diagnostic)
  host.dismiss()
  x, y = drag_started()
  release(x, y, true)
  assert(not host.reported())
  return nil
end

local function reload_secondary_release()
  host.speed(1)
  host.mouse(title, false)
  local task = host.selected()
  assert(task ~= 0)
  host.secondary_release(false)
  assert(host.selected() == 0)
  host.mouse(title, false)
  assert(host.selected() == task)

  host.write_pointer_policy([[
    local handled = false
    return {handle = function(event, speed)
      assert(event == "secondary-release" and not handled)
      handled = true
      return speed == 0 and "deselect-task" or ""
    end}
  ]])
  host.key("Shift+Alt+F5", false)
  local diagnostic = host.diagnostic()
  assert(diagnostic == "" and not host.modal(), diagnostic)
  host.secondary_release(false)
  diagnostic = host.diagnostic()
  assert(host.selected() == task and diagnostic == "", diagnostic)

  host.write_pointer_policy("return {wrong = function() return '' end}")
  host.key("Shift+Alt+F5", false)
  diagnostic = host.diagnostic()
  assert(host.modal() and host.contains(diagnostic, "hacker-elite:desktop-input"), diagnostic)
  host.dismiss()
  host.speed(0)
  host.secondary_release(true)
  assert(host.selected() == task and not host.reported())
  host.secondary_release(false)
  assert(host.selected() == 0 and not host.reported())
  return nil
end

local function followup()
  assert(host.diagnostic() == "")
  local body = "sendmail_body box"
  host.mouse("hud_sendmail", false)
  host.point_at(body)
  assert(host.text_input_active(), "Pointer focus did not acquire SDL text input")
  host.text_input("draft")

  drag_started()
  host.focus(false)
  assert(host.selected() == 0, "Focus loss did not end the tutorial drag")
  assert(not host.text_input_active(), "Focus loss did not release text input")

  host.focus(true)
  host.point_at(body)
  assert(host.text_input_active(), "Pointer focus did not restore editing")
  host.text_input(" remains")
  assert(host.caption(body) == "draft remains")
  assert(host.diagnostic() == "")
  return nil
end

local function invalid_followup_order()
  local diagnostic = host.diagnostic()
  assert(host.contains(diagnostic, "Invalid Desktop input follow-up order"), diagnostic)
  return followup()
end

return {
  followup = followup, invalid_followup_order = invalid_followup_order,
  bundled = bundled, replacement = replacement,
  capture_lifetime = capture_lifetime, route_to_desktop = route_to_desktop,
  invalid_capture_route = invalid_capture_route,
  reload_capture_route = reload_capture_route,
  reload_secondary_release = reload_secondary_release,
}
