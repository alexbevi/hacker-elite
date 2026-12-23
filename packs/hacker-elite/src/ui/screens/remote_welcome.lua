-- SPDX-License-Identifier: GPL-3.0-or-later
local remote = "hacker-elite:remote."

local function title(site, computer)
  if site == "test" then return remote .. "internal.title" end
  if site == "social-security" then return remote .. site .. ".title" end

  host.string_arg("computer", computer)
  return host.format(remote .. site .. ".title")
end

local function open()
  return "welcome"
end

local function handle(state, action)
  if action ~= "start" and action ~= "return" then return "" end
  host.command("continue", "")
  return state
end

local function compose(state, address, initial, count, selected, changed, site, computer)
  local prefix = remote .. site .. ".welcome."
  host.text("messagescreen_maintitle", title(site, computer), "title", 80, 60, 350, 25, "", "")
  host.text("messagescreen_subtitle", prefix .. "subtitle", "subtitle", 80, 80, 350, 20, "", "")
  host.text("messagescreen_message", prefix .. "body", "body", 50, 120, 400, 245, "", "")
  host.reveal(2000)

  local width = site == "test" and 160 or 80
  local label = prefix .. "start"
  host.text("messagescreen_click 1 " .. address, label, "button", 320 - width // 2, 370, width, 20, "start", label)
  return "form"
end

return { open = open, handle = handle, compose = compose }
