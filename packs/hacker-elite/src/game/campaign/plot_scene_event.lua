-- SPDX-License-Identifier: GPL-3.0-or-later

local function accepts(payload)
  return #payload > 0
end

local function dispatch()
  host.select_plot_scene("hacker-elite:world.plot-scene")
  host.complete_plot_scene_with_policy("world.plot-scene-completion")
  return nil
end

local function run_legacy()
  host.prepare_plot_scene()
  host.complete_plot_scene()
  return nil
end

return { accepts = accepts, dispatch = dispatch, run_legacy = run_legacy }
