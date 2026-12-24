-- SPDX-License-Identifier: GPL-3.0-or-later
local key = "hacker-elite:desktop.mission."

local function open()
  return "summary"
end

local function compose(_, _, _, _, _, _, _, _, description)
  host.close_sound("close.wav", 40)
  host.poll(1, true)
  host.claim_template(key .. "title", key .. "description", "description")
  host.string_arg("description", description)
  host.text("summary", host.format(key .. "description"), "clipped-row", 730, 230, 280, 45, "", "")
  host.text("summary_back", key .. "close", "button", 730, 280, 110, 20, "back", "")
  host.text("summary_claim", key .. "reply", "button", 850, 280, 110, 20, "claim", "")
  return "form"
end

local function handle(state, action, current)
  if not current or action == "back" then host.command("close", "")
  elseif action == "claim" then host.command("reply", "")
  else return "" end
  return state
end

return { open = open, compose = compose, handle = handle }
