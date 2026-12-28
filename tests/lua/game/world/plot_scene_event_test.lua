-- SPDX-License-Identifier: GPL-3.0-or-later

local target = "hacker-elite:events.plot-scene"

local function cases()
  host.test("run_once", target, "")
  return nil
end

local function run_once()
  host.stub_count("plot_act", 1)
  host.stub_count("plot_scene", 2)
  host.expect_integers("prepare_plot_scene", 1, 2)
  host.expect_call("complete_plot_scene")
  host.dispatch('{"act":1,"scene":2}', 100, 101)
  return nil
end

return { cases = cases, run_once = run_once }
