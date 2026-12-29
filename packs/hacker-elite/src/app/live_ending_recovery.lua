-- SPDX-License-Identifier: GPL-3.0-or-later

local function handle(_, eligibility)
  return eligibility == "eligible" and "show" or "hide"
end

local function empty()
  return ""
end

return { open = empty, compose = empty, handle = handle }
