-- SPDX-License-Identifier: GPL-3.0-or-later

local function handle(_, required_phase)
  if required_phase ~= "" then return "open" end
  return ""
end

return {handle = handle}
