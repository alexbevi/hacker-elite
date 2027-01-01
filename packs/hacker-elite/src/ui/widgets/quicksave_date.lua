-- SPDX-License-Identifier: GPL-3.0-or-later

local calendar = "hacker-elite:calendar."
local months = {
  "january", "february", "march", "april", "may", "june",
  "july", "august", "september", "october", "november", "december",
}

local function compose(style, _, month)
  if style == "short" then
    host.date_text(calendar .. "short", "")
  else
    host.date_text(calendar .. "long", calendar .. "month." .. months[month])
  end
  return nil
end

return { compose = compose }
