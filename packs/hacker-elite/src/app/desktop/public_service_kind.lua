-- SPDX-License-Identifier: GPL-3.0-or-later

local layout_order = {"fixed-notice", "plot-personal", "andromeda", "lan-router", "access-terminal", "company-public"}

local function handle(bank, role, legacy_internic, legacy_bank, ...)
  if bank ~= "" then return bank end
  if role == "other" then return "" end
  if role ~= "" then return role end
  if legacy_internic ~= "" then return legacy_internic end
  if legacy_bank ~= "" then return legacy_bank end

  local available = {}
  for index = 1, select("#", ...) do
    available[select(index, ...)] = true
  end
  for _, key in ipairs(layout_order) do
    if available[key] then return key end
  end
  return ""
end

local function empty()
  return ""
end

return {open = empty, compose = empty, handle = handle}
