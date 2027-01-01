-- SPDX-License-Identifier: GPL-3.0-or-later

local function select()
  local analysis = host.analysis_upgrade()
  if host.owns_upgrade(analysis) then
    host.show_part("connection-analysis", analysis)
  end
  if host.owns_upgrade("HUD_LANView") then
    host.show_part("lan-view", "HUD_LANView")
  end
  return "selected"
end

local function empty()
  return ""
end

return { open = empty, compose = empty, handle = select }
