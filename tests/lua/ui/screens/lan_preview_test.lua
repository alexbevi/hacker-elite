-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
  host.test("pan", "hacker-elite:lan-preview", "")
  host.test("selection", "hacker-elite:lan-preview", "")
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

local function selection()
  local state = host.open()
  local function expect(action, visibility, in_path, command, target)
    assert(host.item_action(state, action, false, "hub", visibility, in_path) == state)
    assert(host.command() == command and host.argument() == target)
  end

  expect("node", 1, false, "inspect", "target")
  expect("node", 2, false, "extend", "target")
  expect("node", 2, true, "select", "target")
  expect("open-node", 2, false, "extend", "")
  expect("open-node", 2, true, "select", "")
  return nil
end

return {cases = cases, pan = pan, selection = selection}
