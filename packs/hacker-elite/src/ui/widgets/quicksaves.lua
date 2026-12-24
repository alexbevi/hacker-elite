-- SPDX-License-Identifier: GPL-3.0-or-later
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
    host.text_arg("game_date", host.cell(i, "game_date"))
    host.string_arg("saved_date", string.format("%04d-%02d-%02d",
      host.number(i, "year"), host.number(i, "month"), host.number(i, "day")))
  end
  host.tooltip(host.format("hacker-elite:quicksave." .. status))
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

local function handle(state, action)
  if not tonumber(action) then return "" end
  host.command("select", action)
  return state
end

return {
  open = function() return "slots" end,
  compose = compose,
  handle = handle,
}
