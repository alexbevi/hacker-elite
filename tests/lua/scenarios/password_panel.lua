-- SPDX-License-Identifier: GPL-3.0-or-later

local function controls()
  local suffix = " " .. host.instance()
  return "passwordbreaker" .. suffix, "passwordbreaker_fill" .. suffix, "passwordbreaker_close" .. suffix
end

local function waiting()
  local body, title, close = controls()
  local x = host.replacement() and 225 or 245
  assert(host.bounds(body, "x") == x)
  assert(host.bounds(title, "x") == x)
  assert(host.bounds(close, "x") == x + host.bounds(body, "w") - 13)
  assert(host.caption(body) == (host.replacement() and "Choose a panel" or "Select target"))
  return nil
end

local function targeted()
  local body, _, close = controls()
  local width = host.replacement() and 208 or 182
  local x = host.bounds(body, "x")
  assert(host.bounds(body, "w") == width)
  assert(host.bounds(close, "x") == x + width - 13)
  assert(host.caption(body) == (host.replacement() and "Choose a panel" or "Select target"))
  return nil
end

local function reload_targeted()
  local body, title, close = controls()
  local caption = host.caption(body)
  local cpu = host.control("svb_priority 0")
  local old_close = host.control(close)

  host.point_at(title)
  host.key("F5", false)
  assert(not host.modal() and host.diagnostic() == "")
  assert(host.bounds(body, "x") == 225 and host.caption(body) == caption)
  assert(host.same_task() and host.control("svb_priority 0") == cpu)
  host.activate_retired(old_close)
  assert(host.same_task())
  return nil
end

local function reload_working()
  local body, title, close = controls()
  local shown = host.caption(body)
  local cpu = host.control("svb_priority 0")
  host.point_at(title)
  host.key("F5", false)
  assert(not host.modal() and host.diagnostic() == "")
  assert(host.caption(body) == shown and host.same_task())

  local accepted = host.control(close)
  local failures = {
    {"bad", "fixture password layout rejection"},
    {"bad-art", "missing-password-close.tif"},
    {"bad-display", "Unavailable password panel display"},
    {"missing-cell", "Incomplete password panel layout"},
    {"outside-cell", "View value outside supported range"},
  }
  for _, failure in ipairs(failures) do
    host.select_manifest("password-view-reload", failure[1])
    host.point_at(title)
    host.key("F5", false)
    assert(host.modal() and host.contains(host.diagnostic(), failure[2]))
    assert(host.caption(body) == shown and host.control(close) == accepted)
    assert(host.same_task() and host.control("svb_priority 0") == cpu)
    host.dismiss()
  end
  host.select_manifest("password-view-reload", "hide-work")
  host.point_at(title)
  host.key("F5", false)
  assert(not host.modal() and host.diagnostic() == "")
  assert(host.caption(body) == shown and host.same_task())
  for _ = 1, 4 do
    host.tick(101)
    if host.caption(body) == "Select target" then break end
  end
  assert(host.caption(body) == "Select target" and not host.same_task())
  host.select_manifest("password-view-reload", "ignore-close")
  host.point_at(title)
  host.key("F5", false)
  assert(not host.modal() and host.diagnostic() == "")
  local accepted_close = host.control(close)
  host.activate(close)
  host.tick(0)
  assert(host.control(close) == accepted_close and not host.modal())

  host.select_manifest("password-view-reload", "bad-input")
  host.point_at(title)
  host.key("F5", false)
  assert(host.modal() and host.contains(host.diagnostic(), "Unknown password panel input command"))
  host.dismiss()
  host.activate(close)
  host.tick(0)
  assert(host.control(close) == accepted_close and not host.modal())

  host.select_manifest("password-view-reload", "moved")
  host.point_at(title)
  host.key("F5", false)
  assert(not host.modal() and host.diagnostic() == "")
  return nil
end

return {waiting = waiting, targeted = targeted, reload_targeted = reload_targeted, reload_working = reload_working}
