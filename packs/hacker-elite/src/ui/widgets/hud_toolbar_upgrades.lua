-- SPDX-License-Identifier: GPL-3.0-or-later

local function select()
  local analysis = host.analysis_upgrade()
  if host.owns_upgrade(analysis) then
    host.show_part("connection-analysis", analysis)
  end
  local lan = host.lan_upgrade()
  if host.owns_upgrade(lan) then
    host.show_part("lan-view", lan)
  end
  return "selected"
end

local function empty()
  return ""
end

return { open = empty, compose = empty, handle = select }
