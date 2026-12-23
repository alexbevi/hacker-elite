-- SPDX-License-Identifier: GPL-3.0-or-later
local function open()
  return "greeting"
end

local function handle(state, action)
  if action == "escape" then
    host.command("continue", "")
  elseif action == "skip" then
    host.command("select", "files.list")
  else
    return ""
  end
  return state
end

local function compose()
  host.text("skip", "hacker-elite:remote.test.welcome.start", "button", 160, 160, 200, 24, "skip", "")
  return "form"
end

return { open = open, handle = handle, compose = compose }
