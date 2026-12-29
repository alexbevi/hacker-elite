-- SPDX-License-Identifier: GPL-3.0-or-later

local redraw_sources = table.concat({
  "session-clock", "world-worker", "cpu", "task-windows", "expanded-map", "local-pane", "gateway",
  "launcher", "toolbar", "notifications", "remote-page", "lan", "messages", "tooltip",
}, " ")

local function sources()
  host.select_redraw_sources(redraw_sources)
  return nil
end

return { sources = sources }
