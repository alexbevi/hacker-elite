-- SPDX-License-Identifier: GPL-3.0-or-later

local function accepts(payload)
  return #payload > 0
end

local function dispatch()
  host.prepare_plot_scene(host.plot_act(), host.plot_scene())
  host.complete_plot_scene()
  return nil
end

return { accepts = accepts, dispatch = dispatch }
