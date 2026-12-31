-- SPDX-License-Identifier: GPL-3.0-or-later

local target = "hacker-elite:events.plot-scene"

local function cases()
  host.test("empty_queue_change", target, "")
  host.test("successor_admission", target, "")
  return nil
end

local function run(queue_changed, admission)
  host.expect_string_flag_result("select_plot_scene", "hacker-elite:world.plot-scene", queue_changed)
  host.expect_string("complete_plot_scene", admission)
  host.dispatch('{"act":1,"scene":2}', 100, 101)
  return nil
end

local function empty_queue_change()
  return run(false, "")
end

local function successor_admission()
  return run(true, "selected")
end

return {
  cases = cases,
  empty_queue_change = empty_queue_change,
  successor_admission = successor_admission,
}
