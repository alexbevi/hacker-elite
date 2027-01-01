-- SPDX-License-Identifier: GPL-3.0-or-later
local key = "hacker-elite:desktop.mail."

local function open()
  return "compact"
end

local function compose(_, _, _, _, _, _, sender, subject)
  host.poll(1, true)
  host.close_sound("close.wav", 40)
  host.reply_template("alternate-mail:reply.subject", key .. "reply.body", "value", sender)
  host.text("compact_back", key .. "close", "button", 730, 225, 100, 20, "back", "")
  host.text("compact_quote", key .. "reply", "button", 840, 225, 100, 20, "quote", "")
  host.string_arg("value", subject)
  host.document("compact_body", 730, 255, 225, 80, "", "", "")
  local lines = host.wrap(host.format(key .. "subject"))
  host.scroll_range(lines, 2)
  return "form"
end

local function handle(state, action, current)
  if action == "back" or not current then host.command("close", "")
  elseif action == "quote" then host.command("reply", "")
  else return "" end
  return state
end

return { open = open, compose = compose, handle = handle }
