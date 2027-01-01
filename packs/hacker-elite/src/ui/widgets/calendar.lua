-- SPDX-License-Identifier: GPL-3.0-or-later

local prefix = "hacker-elite:calendar."
local months = {
  "january", "february", "march", "april", "may", "june",
  "july", "august", "september", "october", "november", "december",
}

for index, name in ipairs(months) do
  months[index] = prefix .. "month." .. name
end

return {
  long = prefix .. "long",
  short = prefix .. "short",
  month_key = function(month) return months[month] end,
  month_keys = function() return table.unpack(months) end,
}
