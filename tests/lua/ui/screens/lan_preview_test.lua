-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
  host.test("pan", "hacker-elite:lan-preview", "")
  host.test("selection", "hacker-elite:lan-preview", "")
  host.test("retraction", "hacker-elite:lan-preview", "")
  return nil
end

local function pan()
  local state = host.open()
  local function handle(action, full_size)
    return host.map_action(state, action, full_size, 7, 15, 3, 3, 3)
  end
  local function expect(direction, dx, dy)
    local action = "pan-" .. direction
    assert(handle(action, false) == "" and host.command() == "")
    host.expect_viewport("viewport", true, -1, dx, dy)
    assert(handle(action, true) == state and host.command() == "")
  end
  expect("left", -100, 0)
  expect("right", 100, 0)
  expect("up", 0, -100)
  expect("down", 0, 100)
  host.expect_viewport("viewport", true, 7, 0, 0)
  assert(handle("full-size", false) == state and host.command() == "")
  host.expect_viewport("viewport", false, 7, 0, 0)
  assert(handle("fit-map", true) == state and host.command() == "")
  assert(handle("grant", true) == "" and host.command() == "")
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
  return nil
end

local function retraction()
  local state = host.open()
  assert(host.map_action(state, "back", false, 15, 15, 15, 3, 1) == "")
  host.stub_index_integer("path_node", 2, 7)
  host.expect_retraction("retract_path", 2, 7)
  assert(host.map_action(state, "back", false, 15, 15, 15, 3, 3) == state)
  assert(host.command() == "")
  return nil
end

return {cases = cases, pan = pan, selection = selection, retraction = retraction}
