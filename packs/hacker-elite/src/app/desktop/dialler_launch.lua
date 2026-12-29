-- SPDX-License-Identifier: GPL-3.0-or-later

local function handle(source, expanded)
  if expanded and source ~= "account" then return "collapse" end
  return "keep"
end

return {handle = handle}
