-- SPDX-License-Identifier: GPL-3.0-or-later

local rows = (...).password_panel_rows

local breaker = "hacker-elite:password-breaker.ui."
local dictionary = "hacker-elite:dictionary-hacker.ui."

local function compose(_, instance, word_list)
  local prefix = word_list and "dictionaryhacker" or "passwordbreaker"
  local catalog = word_list and dictionary or breaker
  local suffix = " " .. instance
  host.region(prefix .. suffix, 0, 0, 0, 0, "focus", word_list and catalog .. "title" or catalog .. "body.tooltip")
  host.panel_role("body")
  host.region(prefix .. "_fill" .. suffix, 0, 0, 0, 0, "", "")
  host.panel_role("title")
  host.image(prefix .. "_close" .. suffix, "close.tif", "close_h.tif", "close_c.tif",
    0, 0, 13, 13, 85, "close", catalog .. "close.tooltip")
  host.blend_image()
  host.panel_role("close")
  host.labels(catalog .. "title", breaker .. "waiting", dictionary .. "progress")
  host.colors(0x081400, 0x08147c, 0x518ad7)
  host.lock_cue("done.wav", 25)
  return "window"
end

local function handle(_, word_list, targeted, count, slots)
  local x, y = 245, 375
  local cell = 26
  local columns = (1024 - x) // cell
  local width = word_list and 255 or (targeted and cell * math.min(count, columns) or 130)
  local max_width = columns * cell

  width = math.max(cell, width, host.measure("title", x, y - 15, max_width - 14, 15) + 18)
  if not targeted then
    width = math.max(width, host.measure("waiting", x + 10, y, max_width - 20, 30) + 20)
  end

  local lines = math.max(1, (count + columns - 1) // columns)
  host.control("body", x, y, width, 30 * lines)
  host.control("title", x, y - 15, width - 14, 15)
  host.control("close", x + width - 13, y - 14, 13, 13)
  rows.place(slots, x + 10, y + 18, width - 20, columns, 25, 30, 25)
  return "window"
end

return {
  open = function() return "password-panel" end,
  compose = compose,
  handle = handle,
}
