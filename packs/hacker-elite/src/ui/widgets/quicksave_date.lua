-- SPDX-License-Identifier: GPL-3.0-or-later

local calendar = (...).calendar

local function compose(style, _, month)
  if style == "short" then
    host.date_text(calendar.short, "")
  else
    host.date_text(calendar.long, calendar.month_key(month))
  end
  return nil
end

return { compose = compose }
