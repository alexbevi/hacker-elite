-- SPDX-License-Identifier: GPL-3.0-or-later
local prefix = "hacker-elite:desktop.bank.transfer."

local function open()
  return "review"
end

local function handle(state, action)
  if action ~= "leave" then return "" end
  host.command("menu", "")
  return state
end

local function compose()
  for index, role in ipairs({"amount", "source", "destination-account", "destination-bank"}) do
    local id = "review-" .. role
    host.region(id, 125, 80 + index * 30, 200, 15, "edit", "")
    host.editor(role, id, "text")
  end
  host.inputs(prefix .. "placeholder", "")
  host.text("leave-review", prefix .. "cancel.label", "button", 115, 245, 120, 20, "leave", "")
  return "form"
end

return { open = open, handle = handle, compose = compose }
