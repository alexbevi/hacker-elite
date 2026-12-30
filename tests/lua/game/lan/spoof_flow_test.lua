-- SPDX-License-Identifier: GPL-3.0-or-later

local function cases()
  host.test("progress", "hacker-elite:tasks.lan-spoof-flow", "")
  host.test("result", "hacker-elite:tasks.lan-spoof-flow", "")
  return nil
end

local function progress()
  host.expect_integer("set_completed", 60)
  assert(host.choose(70, 50, 10, 6.0, 4) == "continue")
  host.expect_integer("set_completed", 50)
  assert(host.choose(70, 50, 0, 6.0, 4) == "continue")
  return nil
end

local function result()
  host.expect_integer("set_completed", 70)
  host.stub_boolean("succeeds", true)
  assert(host.choose(70, 66, 10, 6.0, 4) == "succeeded")
  host.expect_integer("set_completed", 70)
  host.stub_boolean("succeeds", false)
  assert(host.choose(70, 66, 10, 6.0, 8) == "failed")
  return nil
end

return { cases = cases, progress = progress, result = result }
