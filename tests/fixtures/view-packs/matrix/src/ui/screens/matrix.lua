-- SPDX-License-Identifier: GPL-3.0-or-later
local function open()
  return "matrix"
end

local function handle(state, action)
  if action == "aim" then
    host.command("target", "")
  elseif action == "check" then
    host.command("proceed", "")
  elseif action == "skip" then
    host.command("challenge", "password")
  else
    return ""
  end
  return state
end

local function compose(state, address, initial, count, selected, changed, site, name)
  assert(count == 0 and site == "criminal" and name == "Global Criminal Database")
  local prefix = "hacker-elite:remote.criminal."
  host.surface("matrix_grid", 80, 120, 380, 250, "aim", "")
  host.text("matrix_check", prefix .. "proceed", "button", 80, 385, 80, 18, "check", "")
  host.text("matrix_skip", prefix .. "high-security.password", "button", 80, 415, 230, 18, "skip", "")
  return "form"
end

return { open = open, handle = handle, compose = compose }
