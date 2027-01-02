-- SPDX-License-Identifier: GPL-3.0-or-later

local target = "hacker-elite:events.plot-scene"

local function cases()
  host.test("empty_queue_change", target, "")
  host.test("successor_admission", target, "")
  host.test("legacy_dispatch", "hacker-elite:world.plot-scene-legacy-dispatch", "")
  return nil
end

local function run(queue_changed)
  host.expect_string_flag_result("select_plot_scene", "hacker-elite:world.plot-scene", queue_changed)
  host.expect_string("complete_plot_scene_with_policy", "world.plot-scene-completion")
  host.dispatch('{"act":1,"scene":2}', 100, 101)
  return nil
end

local function empty_queue_change()
  return run(false)
end

local function successor_admission()
  return run(true)
end

local function legacy_dispatch()
  host.expect_call("prepare_plot_scene")
  host.expect_call("complete_plot_scene")
  host.run()
  return nil
end

return {
  legacy_dispatch = legacy_dispatch,
  cases = cases,
  empty_queue_change = empty_queue_change,
  successor_admission = successor_admission,
}
