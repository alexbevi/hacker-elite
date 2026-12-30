-- SPDX-License-Identifier: GPL-3.0-or-later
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
    assert(host.browse(state, name, true, 0, 0, 0, "") == state)
    assert(host.command() == "browse" and host.argument() == name)
    assert(host.browse(state, "escape", false, 0, 2, 0, name) == state)
    assert(host.command() == "browse" and host.argument() == "")
  end
  assert(host.browse(state, "escape", true, 0, 0, 0, "") == state)
  assert(host.command() == "close")
  return nil
end

local function viewport()
  local top = host.open()
  assert(host.browse(top, "down", true, 0, 12, 0, "cpu") == top)
  assert(host.browse(top, "choose", true, 13, 16, 0, "cpu") == "")
  assert(host.browse(top, "refresh", true, 0, 0, 0, "") == "")
  local offset = top
  for _ = 1, 5 do
    offset = host.browse(offset, "down", true, 0, 16, 1, "cpu")
  end
  assert(offset == "4")
  assert(host.browse(offset, "refresh", true, 0, 16, 1, "cpu") == offset and host.command() == "")
  assert(host.browse(offset, "choose", true, 12, 16, 1, "cpu") == offset)
  assert(host.command() == "inspect" and host.argument() == "16")
  assert(host.browse(offset, "up", true, 0, 16, 16, "cpu") == "3")
  assert(host.browse(top, "choose", true, 1, 0, 0, "memory") == "")
  return nil
end

local function order()
  local state = host.open()
  assert(host.browse(state, "order", true, 0, 2, 0, "security") == "")
  assert(host.command() == "")
  assert(host.browse(state, "order", true, 0, 2, 1, "security") == state)
  assert(host.command() == "purchase" and host.argument() == "")
  assert(host.browse(state, "back", true, 0, 2, 1, "security") == state)
  assert(host.command() == "browse")
  return nil
end

return { cases = cases, navigation = navigation, viewport = viewport, order = order }
