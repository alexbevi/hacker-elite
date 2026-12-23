-- SPDX-License-Identifier: GPL-3.0-or-later
local form = "hacker-elite:remote.internal.userid."

local function open()
  return "signin"
end

local function handle(state, action)
  if action == "recall" then
    host.command("prefill", "saved")
  elseif action == "enter" then
    host.command("submit", "")
  elseif action == "bypass" then
    host.command("select", "files.list")
  else
    return ""
  end
  return state
end

local function compose(state, address, initial, count, selected, changed, site, name, denied)
  if initial then
    host.region("account", 130, 135, 190, 18, "focus", "")
    host.region("pin", 130, 160, 190, 18, "focus", "")
    host.text("enter", form .. "proceed", "button", 130, 185, 190, 20, "enter", "")
    host.inputs("account", "pin", "enter", 10)
    host.shortcut("saved", 1, "guest", 10)
    host.text("recall", form .. "known-codes", "button", 130, 210, 190, 20, "recall", "")
    host.text("bypass", form .. "panel.heading", "button", 130, 235, 190, 20, "bypass", "")
    host.field("notice", 130, 260, 190, 20, "line")
  end
  if denied then host.caption("notice", form .. "invalid", "", 0) end
  return "form"
end

return { open = open, handle = handle, compose = compose }
