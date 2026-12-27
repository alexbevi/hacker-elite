-- SPDX-License-Identifier: GPL-3.0-or-later

local target = "hacker-elite:events.plot-scene"

local function cases()
  host.test("run_once", target, "")
  return nil
end

local function run_once()
  host.expect_call("apply")
  host.dispatch('{"act":1,"scene":2}', 100, 101)
  return nil
end

return { cases = cases, run_once = run_once }
