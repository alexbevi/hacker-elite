-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
  local target = "hacker-elite:options"
  host.test("routing", "hacker-elite:entry", "")
  host.test("shortcuts", "hacker-elite:entry", "lobby")
  host.test("cycles", target, "")
  host.test("toggles", target, "")
  host.test("exit", target, "")
  return nil
end

local function routing()
  local route = "login.options"
  assert(host.lookup(route) == "hacker-elite:options")
  assert(host.event(route, "action", "music-enabled", 0, 0, false) == "music-enabled")
  for _, key in ipairs({"Return", "Keypad Enter", "Escape"}) do
    local action = key == "Escape" and "escape" or "return"
    assert(host.event(route, "key", key, 0, 0, false) == action)
    assert(host.event(route, "key", key, 0, 0, true) == "")
  end
  assert(host.event(route, "key", "Space", 0, 0, false) == "")
  return nil
end

local function shortcuts()
  local route = "login.options"
  assert(host.lookup(route) == "hacker-elite:options")
  assert(host.event(route, "key", "Return", 0, 0, false) == "")
  assert(host.event(route, "key", "Space", 0, 0, false) == "return")
  return nil
end

local function expect(action, resolution, font, name, value)
  local state = host.open()
  assert(host.settings(state, action, resolution, font, true, false, true, 6) == state)
  assert(host.command() == name and host.argument() == value)
end

local function cycles()
  expect("resolution.previous", 0, 1, "resolution", "5")
  expect("resolution.next", 5, 1, "resolution", "0")
  expect("font-size.previous", 5, 0, "font-size", "2")
  expect("font-size.next", 0, 2, "font-size", "0")
  expect("font-size", 0, 1, "", "")
  return nil
end

local function toggles()
  expect("button-animation", 1, 1, "button-animation", "false")
  expect("music-enabled", 1, 1, "music-enabled", "true")
  expect("sound-enabled", 1, 1, "sound-enabled", "false")
  expect("unknown", 1, 1, "", "")
  return nil
end

local function exit()
  expect("escape", 1, 1, "cancel", "")
  expect("cancel", 1, 1, "cancel", "")
  expect("return", 1, 1, "apply", "")
  expect("apply", 1, 1, "apply", "")
  return nil
end

return {
  cases = cases, routing = routing, shortcuts = shortcuts,
  cycles = cycles, toggles = toggles, exit = exit,
}
