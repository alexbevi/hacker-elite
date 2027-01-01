-- SPDX-License-Identifier: GPL-3.0-or-later
local key = "hacker-elite:desktop.compose."

local function open()
  return "compact"
end

local function compose(_, mode, value)
  if mode == "contacts" then
    host.picker("compact_contact", 520, 365, 160, 20, -25)
    if value == 0 then
      host.row(0, key .. "address.empty", "", "", 0, 0)
    else
      host.row(1, key .. "address.contact", "value", "", 0, 0)
    end
    return "picker"
  end
  if mode == "files" then
    host.picker("latest", 520, 390, 160, 20, 25)
    if value == 0 then
      host.row(0, key .. "files.empty", "", "", 0, 0)
    else
      host.row(value, key .. "files.title", "value", "", 0, 0)
    end
    return "picker"
  end
  host.close_sound("close.wav", 45)
  host.text("compact_back", key .. "close", "button", 730, 200, 105, 20, "back", "")
  host.text("compact_reset", key .. "clear", "button", 840, 200, 105, 20, "reset", "")
  host.shape("compact_file", "button", 730, 390, 275, 20, "choose", "")
  host.attachment(key .. "file.none", key .. "file.attached", "value")
  host.field("subject", "compact_subject", 730, 230, 275, 35, "")
  host.editor("compact_body", 730, 270, 275, 90, "", "", "")
  host.field("to", "compact_to", 730, 365, 275, 20, "")
  if value then host.prefill(10, 20, 30) end
  return "form"
end

local function handle(state, action, _, files, editing)
  if editing then
    if action ~= "Tab" then return "" end
    host.command("next", "")
  elseif action == "back" then host.command("close", "")
  elseif action == "reset" then host.command("clear", "")
  elseif action == "choose" then host.command(files and "hide-files" or "files", "")
  elseif action == "selected-file" then host.command("attach", "")
  else return "" end
  return state
end

return { open = open, compose = compose, handle = handle }
