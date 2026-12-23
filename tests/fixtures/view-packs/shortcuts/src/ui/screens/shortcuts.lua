-- SPDX-License-Identifier: GPL-3.0-or-later
local function open()
  return "shortcuts"
end

local function handle(state, action)
  if action == "return" then return state end
  if action == "read" then
    host.command("select", "news.read")
  elseif action == "forbidden" then
    host.command("select", "host.admin")
  else
    return ""
  end
  return state
end

local function compose()
  assert(host.permitted("news.read") and not host.permitted("host.admin"))
  local menu = "hacker-elite:remote.internal.menu."
  host.text("read", menu .. "news.label", "button", 120, 130, 200, 32, "read", "")
  host.text("forbidden", menu .. "admin.label", "button", 120, 170, 200, 32, "forbidden", "")
  return "form"
end

return { open = open, handle = handle, compose = compose }
