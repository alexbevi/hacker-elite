-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
  host.test("pan", "hacker-elite:lan-preview", "")
  return nil
end

local function pan()
  local state = host.open()
  local function expect(direction, axis, step)
    local action = "pan-" .. direction
    assert(host.handle(state, action, false) == "" and host.command() == "")
    assert(host.handle(state, action, true) == state)
    assert(host.command() == axis and host.argument() == step)
  end
  expect("left", "pan-x", "-100")
  expect("right", "pan-x", "100")
  expect("up", "pan-y", "-100")
  expect("down", "pan-y", "100")
  assert(host.handle(state, "grant", true) == "" and host.command() == "")
  return nil
end

return {cases = cases, pan = pan}
