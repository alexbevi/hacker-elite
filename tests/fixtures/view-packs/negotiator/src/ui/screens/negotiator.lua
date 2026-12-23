-- SPDX-License-Identifier: GPL-3.0-or-later
local function open()
  return "terms"
end

local function handle(state, action, running, outcome)
  if outcome == "agreed" then error("rejected agreement preview") end
  if outcome == "refused" then
    host.command("board", "")
  elseif action == "ask-again" then
    host.command("ask", "more-money")
  elseif action == "take" then
    host.command("ask", "agree")
  end
  return state
end

local function compose(state, address, initial, count)
  if initial then
    local ui = "hacker-elite:remote.contact.choice."
    host.text("retry", ui .. "more-money", "button", 50, 120, 200, 16, "ask-again", "")
    host.text("sign", ui .. "agree", "button", 50, 150, 200, 16, "take", "")
    host.field("terms", 50, 180, 500, 16, "line")
  elseif count > 0 then
    host.caption("terms", host.cell(1, "reply"), "", 0)
  end
  return "form"
end

return { open = open, handle = handle, compose = compose }
