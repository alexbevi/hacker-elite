-- SPDX-License-Identifier: GPL-3.0-or-later
local function open()
  return "checklist"
end

local function handle(state, action)
  if action == "next" then
    host.command("challenge", "password")
  elseif action == "missing" then
    host.command("challenge", "voice")
  elseif action == "finish" then
    host.command("proceed", "")
  else
    return ""
  end
  return state
end

local function compose(state, address, initial, count, selected, changed, site, name, first, ready, second)
  assert(site == "criminal" and count == 2 and first == "password" and second == "cypher")
  local prefix = "hacker-elite:remote.criminal."
  local status = ready and "granted" or "denied"
  host.text("review", prefix .. "high-security." .. status, "button", 120, 150, 150, 25, "next", "")
  host.text("missing", prefix .. "high-security.cypher", "button", 120, 180, 300, 25, "missing", "")
  host.text("finish", prefix .. "proceed", "button", 120, 210, 150, 25, "finish", "")
  return "form"
end

return { open = open, handle = handle, compose = compose }
