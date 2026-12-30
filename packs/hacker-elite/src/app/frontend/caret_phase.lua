-- SPDX-License-Identifier: GPL-3.0-or-later

local function sample(elapsed, visible_ms, hidden_ms)
  local period = visible_ms + hidden_ms
  local phase = elapsed % period
  if phase < visible_ms then return visible_ms - phase end
  return phase - period
end

return {sample = sample}
