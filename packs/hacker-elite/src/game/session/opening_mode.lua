-- SPDX-License-Identifier: GPL-3.0-or-later

local function mode(calendar_supports_warmup, starter_missions_supported)
  if calendar_supports_warmup and starter_missions_supported then return "warm-up" end
  return "date-only"
end

return {mode = mode}
