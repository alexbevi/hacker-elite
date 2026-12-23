-- SPDX-License-Identifier: GPL-3.0-or-later
local remote = (...).remote

local function open()
  return "cypher"
end

local function handle(state, action)
  if action ~= "target" and action ~= "proceed" then return "" end
  host.command(action, "")
  return state
end

local function compose(state, address, initial, count, selected, changed, site, name)
  local title, base = remote.security_heading(site, name)
  host.text("cypherscreen_maintitle", title, "title", 80, 60, 350, 25, "", "")
  host.text("cypherscreen_subtitle", base .. "cypher.subtitle", "subtitle", 80, 80, 350, 20, "", "")
  host.surface("cypherscreen_cypher", 50, 130, 380, 250, "target", "")
  local label = base .. "proceed"
  remote.proceed("cypherscreen_proceed", label, 350, 380, "proceed", host.measured(label))
  return "form"
end

return { open = open, handle = handle, compose = compose }
