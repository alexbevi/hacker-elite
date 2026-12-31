-- SPDX-License-Identifier: GPL-3.0-or-later

local function accepts(payload)
  return #payload > 0
end

local function dispatch()
  local queue_changed = host.select_plot_scene("hacker-elite:world.plot-scene")
  host.complete_plot_scene(queue_changed and "selected" or "")
  return nil
end

return { accepts = accepts, dispatch = dispatch }
