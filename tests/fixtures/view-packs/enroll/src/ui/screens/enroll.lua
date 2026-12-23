-- SPDX-License-Identifier: GPL-3.0-or-later
local function open(...)
  assert(select("#", ...) == 0)
  return "join"
end

local function handle(state, action, confirmed, service, ...)
  assert(select("#", ...) == 0)
  if confirmed and action == "finish" then
    host.command("continue", "")
  elseif not confirmed and action == "join" then
    host.command("submit", "")
  else
    return ""
  end
  return state
end

local function compose(state, address, initial, count, selected, changed, confirmed, service, ...)
  assert(select("#", ...) == 0)
  local site = service == "bank" and "bank" or "stock-market"
  local key = "hacker-elite:" .. site .. ".registration."
  host.use_measured()
  if confirmed then
    if service == "bank" then error("Incomplete bank confirmation") end
    host.text("finish", key .. "continue", "button", 95, 210, 135, 24, "finish", "")
  else
    for i, role in ipairs({"confirm", "name", "password"}) do
      local id = "join-" .. role
      host.region(id, 195, 85 + i * 40, 205, 24, "edit", "")
      host.editor(role, id, role == "name" and "boxed" or "password")
    end
    host.text("join", key .. "create", "button", 75, 250, 155, 24, "join", "")
    host.inputs("", "join")
    host.feedback("rejected", key .. "rejected.title", key .. "rejected.body")
  end
  return "form"
end

return { open = open, handle = handle, compose = compose }
