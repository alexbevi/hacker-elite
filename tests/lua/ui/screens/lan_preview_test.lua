-- SPDX-License-Identifier: GPL-3.0-or-later
local function cases()
  host.test("pan", "hacker-elite:lan-preview", "")
  host.test("selection", "hacker-elite:lan-preview", "")
  host.test("retraction", "hacker-elite:lan-preview", "")
  host.test("connect", "hacker-elite:lan-preview", "")
  host.test("lifecycle", "hacker-elite:lan-preview", "")
  return nil
end

local function pan()
  local state = host.open()
  local function handle(action, full_size)
    return host.choice(state, action, full_size, 7, 15, 3, 3, 3)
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
  local function expect(visibility, in_path, select, extend)
    host.expect_node_edit("node_edit", select, extend, true, -20, 5)
    assert(host.item_action(state, "node", false, "hub", visibility, in_path) == state)
    assert(host.command() == "")
  end

  assert(host.item_action(state, "node", false, "hub", 0, false) == "")
  expect(1, false, false, false)
  expect(2, false, true, true)
  expect(2, true, true, false)
  return nil
end

local function retraction()
  local state = host.open()
  assert(host.choice(state, "back", false, 15, 15, 15, 3, 1) == "")
  host.stub_index_integer("path_node", 2, 7)
  host.expect_integers("retract_path", 2, 7)
  assert(host.choice(state, "back", false, 15, 15, 15, 3, 3) == state)
  assert(host.command() == "")
  return nil
end

local function connect()
  local state = host.open()
  local function choose(selected)
    return host.choice(state, "connect", false, 6, selected, selected, 0, 7)
  end
  host.stub_path_index("path_index", 5, true, 6)
  host.stub_path_index("path_index", 4, true, 0)
  host.expect_integer("connect_path", 6)
  assert(choose(5) == state and host.command() == "")
  assert(choose(4) == state and host.command() == "")
  assert(choose(6) == state and host.command() == "")
  return nil
end

local function lifecycle()
  local state = host.open()
  local function handle(action, length)
    return host.choice(state, action, false, 3, 3, 3, 3, length)
  end
  assert(handle("reset", 1) == state and host.command() == "")
  host.expect_call("reset_path")
  assert(handle("reset", 2) == state and host.command() == "")
  host.expect_call("close_map")
  assert(handle("close", 1) == state and host.command() == "")
  return nil
end

return {cases = cases, pan = pan, selection = selection, retraction = retraction, connect = connect,
        lifecycle = lifecycle}
