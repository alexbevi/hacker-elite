-- SPDX-License-Identifier: GPL-3.0-or-later
local key = "hacker-elite:desktop.mission."
local pane = (...).document.new("mission_", key, "local-row")

local function open()
  host.named_fields()
  host.compose_reply()
  return "details"
end

local function compose(_, phase, _, links)
  if phase == "reply" then
    local subject = host.format(key .. "reply.subject")
    host.string_arg("description", host.field_text("description"))
    host.reply_text(subject, host.format(key .. "reply.body"))
    return "reply"
  end

  pane.frame()
  host.string_arg("employer", host.field_text("employer"))
  pane.header("employer", host.format(key .. "employer"), 210, 15)
  host.integer_arg("payment", host.number(0, "payment"))
  pane.header("payment", host.format(key .. "payment"), 230, 15)
  host.string_arg("description", host.field_text("description"))
  pane.header("description", host.format(key .. "description"), 250, 30, 200)

  local parts = pane.links(host.field_text("details"), links, "host")
  host.string_arg("details", table.concat(parts))
  pane.body("details", host.format(key .. "body"), 285)
  pane.footer("abandon")
  host.alternate_caption(key .. "abandon.confirm")
  if host.restore_alternate then
    host.restore_alternate(host.alternate_active())
  end
  return "form"
end

local function handle(state, action, current, confirmed)
  if action == "close" or not current then
    host.command("close", "")
  elseif action == "reply" then
    host.command("reply", "")
  elseif action == "abandon" then
    host.command(confirmed and "abandon" or "alternate", "")
  else
    return ""
  end
  return state
end

return { open = open, compose = compose, handle = handle }
