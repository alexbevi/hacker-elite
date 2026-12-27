-- SPDX-License-Identifier: GPL-3.0-or-later
local pickers = (...).mail_pickers
local key = "hacker-elite:desktop.compose."
local editing = {
  Tab = "next", Backspace = "erase", Escape = "empty",
  Return = "newline", ["Keypad Enter"] = "newline",
}

local function open()
  return "draft"
end

local function button(id, label, x, y, width, action)
  host.text("sendmail_" .. id, key .. label, "button", x, y, width, 15, action, key .. label .. ".tooltip")
end

local function frame()
  host.close_sound("close.wav", 25)
  host.shape("localint_background", "panel", 725, 187, 296, 534, "", "")
  button("title", "title", 728, 190, 289, "close")
  button("tto", "to", 728, 210, 50, "contacts")
  host.text("sendmail_tsubject", key .. "subject", "button", 728, 230, 50, 40, "", "")
  button("close", "close", 728, 703, 95, "close")
  button("clear", "clear", 825, 703, 95, "clear")
  button("send", "send", 922, 703, 95, "send")
  host.shape("sendmail_file", "button", 728, 683, 289, 15, "files", key .. "file.tooltip")
  host.attachment(key .. "file.none", key .. "file.attached", "value")
end

local function fields()
  host.field("to", "sendmail_to", 780, 210, 237, 15, key .. "field.to.tooltip")
  host.field("subject", "sendmail_subject", 780, 230, 237, 40, key .. "field.subject.tooltip")
  host.editor("sendmail_body", 728, 275, 289, 403, key .. "scroll.up", key .. "scroll.track", key .. "scroll.down")
end

local function compose(_, mode, value, _, subject_bytes)
  if mode ~= "form" then return pickers.compose(mode, value, key) end
  frame()
  fields()
  if value then host.prefill(1, subject_bytes * 50, 1000) end
  return "form"
end

local function handle(state, action, contacts, files, focused)
  local command, argument
  if focused then
    command = editing[action]
  elseif action == "clear" then
    command, argument = "clear", " "
  elseif action == "close" or action == "send" then
    command = action
  else
    command = pickers.action(action, contacts, files)
  end
  if not command then return "" end
  host.command(command, argument or "")
  return state
end

return { open = open, compose = compose, handle = handle }
