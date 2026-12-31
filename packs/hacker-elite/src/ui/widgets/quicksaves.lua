-- SPDX-License-Identifier: GPL-3.0-or-later
local key = "hacker-elite:quicksave."
local hud = { prefix = "hud_quicksave ", x = 632, y = 3 }
local footer = { prefix = "recovery_quicksave ", x = 892, y = 736 }

local function has_save(count)
  for i = 1, count do
    if host.number(i, "date") > 0 then return true end
  end
  return false
end

local function tooltip(i, status)
  host.integer_arg("slot", i)
  if status == "filled" or status == "recover" then
    host.text_arg("game_date", host.cell(i, "game_date_long"))
    host.string_arg("saved_date", string.format("%04d-%02d-%02d",
      host.number(i, "year"), host.number(i, "month"), host.number(i, "day")))
  end
  host.tooltip(host.format(key .. status))
end

local function slot(i, layout, recovery)
  local present = host.number(i, "present") == 1
  local readable = host.number(i, "date") > 0
  local status = present and "damaged" or "empty"
  if readable then status = recovery and "recover" or "filled" end

  local enabled = readable or not recovery
  local style = present and enabled and "button" or "button-frame"
  local action = enabled and tostring(i) or "inspect"
  host.shape(layout.prefix .. (i - 1), style, layout.x + (i - 1) * 17, layout.y, 15, 15, action, "")
  tooltip(i, status)
end

local function compose(_, _, _, count, _, _, recovery)
  if not recovery or has_save(count) then
    local layout = recovery and footer or hud
    for i = 1, count do slot(i, layout, recovery) end
  end
  return "form"
end

local function timestamp()
  host.dialog_text_arg("title", "timestamp", host.dialog_date("long"))
end

local function selected(present, dated)
  if not present then
    host.command("save", "")
    return
  end
  if dated then timestamp() end
  host.dialog_with_args(key .. (dated and "title" or "damaged-title"), key .. "actions")
  for _, action in ipairs({ "load", "save", "delete" }) do
    host.choice(key .. action, action)
  end
  host.choice(key .. "cancel", "")
end

local function confirmation()
  timestamp()
  host.dialog_integer_arg("body", "slot", host.dialog_slot())
  host.dialog_with_args(key .. "title", key .. "saved")
  host.choice(key .. "close", "")
end

local dialogs = { selected = selected, confirmation = confirmation }

local function handle(state, action, _, present, dated)
  if present ~= nil then
    dialogs[action](present, dated)
  elseif tonumber(action) then
    host.command("select", action)
  else
    return ""
  end
  return state
end

return {
  open = function() return "slots" end,
  compose = compose,
  handle = handle,
}
