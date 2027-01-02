-- SPDX-License-Identifier: GPL-3.0-or-later
local function browse(...)
  return host.browse_transition("inspect", ...)
end

local function cases()
  local target = "hacker-elite:hardware-market"
  host.test("navigation", target, "")
  host.test("viewport", target, "")
  host.test("order", target, "")
  return nil
end

local function navigation()
  local state = host.open()
  for _, name in ipairs({"cpu", "memory", "modem", "security"}) do
    assert(browse(state, name, true, 0, 0, 0, "") == state)
    assert(host.command() == "browse" and host.argument() == name)
    assert(browse(state, "escape", false, 0, 2, 0, name) == state)
    assert(host.command() == "browse" and host.argument() == "")
  end
  assert(browse(state, "escape", true, 0, 0, 0, "") == state)
  assert(host.command() == "close")
  return nil
end

local function viewport()
  local top = host.open()
  assert(browse(top, "down", true, 0, 12, 0, "cpu") == top)
  assert(browse(top, "choose", true, 13, 16, 0, "cpu") == "")
  assert(browse(top, "refresh", true, 0, 0, 0, "") == "")
  local offset = top
  for _ = 1, 4 do
    offset = browse(offset, "down", true, 0, 16, 0, "cpu")
  end
  assert(browse(offset, "down", true, 0, 16, 0, "cpu") == offset)
  assert(browse(offset, "refresh", true, 0, 16, 1, "cpu") == offset and host.command() == "")
  local selected = browse(offset, "choose", true, 12, 16, 0, "cpu")
  assert(host.command() == "inspect" and host.argument() == "16")
  local scrolled = browse(selected, "up", true, 0, 16, 0, "cpu")
  assert(browse(scrolled, "order", true, 0, 16, 0, "cpu") == scrolled)
  assert(host.command() == "purchase" and host.argument() == "16")
  assert(browse(top, "choose", true, 1, 0, 0, "memory") == "")
  return nil
end

local function order()
  local state = host.open()
  assert(browse(state, "order", true, 0, 2, 0, "security") == "")
  assert(host.command() == "")
  local selected = browse(state, "choose", true, 2, 2, 0, "security")
  assert(browse(selected, "order", true, 0, 2, 0, "security") == selected)
  assert(host.command() == "purchase" and host.argument() == "2")
  assert(browse(state, "back", true, 0, 2, 1, "security") == state)
  assert(host.command() == "browse")
  return nil
end

return { cases = cases, navigation = navigation, viewport = viewport, order = order }
