-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  local target = "hacker-elite:world.connected-pursuit"
  host.test("ordered", target, "")
  host.test("legacy", target, "")
  host.test("caught", target, "")
  return nil
end

local function ordered()
  host.expect_call("update_monitor")
  host.stub_text("advance_pursuit", "begin-trace")
  host.expect_call("begin_trace")
  host.expect_call("update_player")
  host.run(true)
  return nil
end

local function legacy()
  host.stub_text("advance_pursuit", "continue")
  host.expect_call("update_player")
  host.run(false)
  return nil
end

local function caught()
  host.expect_call("update_monitor")
  host.stub_text("advance_pursuit", "caught")
  host.run(true)
  return nil
end

return { cases = cases, ordered = ordered, legacy = legacy, caught = caught }
