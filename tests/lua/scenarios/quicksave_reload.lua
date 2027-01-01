-- SPDX-License-Identifier: GPL-3.0-or-later
local filled, empty = "hud_quicksave 0", "hud_quicksave 1"
local edited_filled, edited_empty = "edited_slot 0", "edited_slot 1"

local function run()
  local filled_tip, empty_tip = host.tooltip(filled), host.tooltip(empty)
  local original_filled, original_empty = host.control(filled), host.control(empty)

  host.edit("invalid")
  host.reload()
  assert(host.modal() and host.unchanged())
  assert(host.control(filled) == original_filled and host.control(empty) == original_empty)
  assert(not host.exists(edited_filled))
  host.dismiss()

  host.edit("replacement")
  host.down(empty)
  host.reload()
  assert(not host.modal() and not host.exists(filled) and not host.exists(empty))
  assert(host.tooltip(edited_filled) == filled_tip and host.tooltip(edited_empty) == empty_tip)
  host.click(edited_empty)
  assert(not host.modal() and host.unchanged())

  host.edit("invalid")
  host.click(edited_empty)
  assert(host.modal() and not host.unchanged())
  assert(host.exists(edited_empty) and not host.exists(empty))
  assert(host.tooltip(edited_filled) == filled_tip and host.tooltip(edited_empty) ~= empty_tip)
  host.click("msgbox_choice 0")

  host.click(edited_filled)
  assert(host.modal() and host.exists("msgbox_choice 3"))
  host.click("msgbox_choice 3")

  local new_tip = host.tooltip(edited_empty)
  host.edit("hidden")
  host.reload()
  assert(not host.modal() and not host.exists(edited_filled) and not host.exists(edited_empty))
  host.edit("replacement")
  host.reload()
  assert(host.tooltip(edited_filled) == filled_tip and host.tooltip(edited_empty) == new_tip)

  local saved = host.saves()
  local seconds = host.saved_date(1)
  local day = seconds // 86400
  local short = string.format("%02d:%02d, %d-%d-%d", seconds // 3600 % 24, seconds // 60 % 60,
    day % 30 + 1, day // 30 % 12 + 1, 1970 + day // 360)
  host.edit("compact-date")
  host.reload()
  assert(not host.modal() and host.saves() == saved)
  local short_tip = host.tooltip(edited_filled)
  local prefix = "Quicksave slot 1 - " .. short
  assert(short_tip:sub(1, #prefix) == prefix and short_tip ~= filled_tip)
  host.click(edited_filled)
  assert(host.modal() and host.caption("msgbox_title") == "Agent State Save - " .. short)
  host.click("msgbox_choice 3")

  local accepted = host.control(edited_filled)
  host.edit("invalid-date")
  host.reload()
  assert(host.modal() and host.control(edited_filled) == accepted and host.tooltip(edited_filled) == short_tip)
  host.dismiss()
  host.click(edited_filled)
  assert(host.modal() and host.caption("msgbox_title") == "Agent State Save - " .. short)
  host.click("msgbox_choice 3")
  assert(not host.modal() and host.saves() == saved)

  host.edit("date-recipe")
  host.reload()
  local recipe_prefix = "Quicksave slot 1 - Slot date: " .. short
  assert(not host.modal() and host.tooltip(edited_filled):sub(1, #recipe_prefix) == recipe_prefix)
  host.click(edited_filled)
  assert(host.modal() and host.caption("msgbox_title") == "Agent State Save - Slot date: " .. short)
  host.click("msgbox_choice 3")

  accepted = host.control(edited_filled)
  host.edit("invalid-date-recipe")
  host.reload()
  assert(host.modal() and host.control(edited_filled) == accepted)
  host.dismiss()
  assert(host.tooltip(edited_filled):sub(1, #recipe_prefix) == recipe_prefix and host.saves() == saved)
  return nil
end

return {run = run}
