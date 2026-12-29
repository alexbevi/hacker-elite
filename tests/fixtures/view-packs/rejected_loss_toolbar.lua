-- SPDX-License-Identifier: GPL-3.0-or-later

local function handle()
  assert(host.owns_upgrade("HUD_ConnectionAnalysis"), "Replacement toolbar rejected")
  host.show_part("connection-analysis", "HUD_ConnectionAnalysis")
  host.show_part("lan-view", "HUD_LANView")
  return "selected"
end

local function empty()
  return ""
end

return { open = empty, compose = empty, handle = handle }
