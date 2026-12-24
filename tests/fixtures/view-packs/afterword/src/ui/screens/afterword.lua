-- SPDX-License-Identifier: GPL-3.0-or-later
local function open()
  return "idle"
end

local function handle(state, action)
  if action == "leave" then
    host.command("open", "login")
    return state
  end
  if action == "read" and state == "read" then return "idle" end
  if action == "read" or action == "broken" then return action end
  return ""
end

local function compose(state)
  host.use_measured()
  local key = "hacker-elite:makers."
  host.text("author", key .. "arundel.name", "center", 40, 40, 200, 48, "", "")
  host.on_hover("author", "read")
  host.text("broken", key .. "title", "center", 40, 120, 200, 48, "", "")
  host.on_hover("broken", "broken")
  if state == "broken" then host.on_hover("foreign", "read") end
  if state == "read" then
    host.text("heading", key .. "arundel.name", "clipped-title", 250, 40, 280, 48, "", "")
    host.reveal_steps(25)
  end
  host.text("leave", key .. "exit", "button", 40, 200, 200, 48, "leave", "")
  return "form"
end

return { open = open, handle = handle, compose = compose }
