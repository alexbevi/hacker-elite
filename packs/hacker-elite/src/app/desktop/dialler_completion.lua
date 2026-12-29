-- SPDX-License-Identifier: GPL-3.0-or-later

local function handle(status, running)
  if status == "failed" then return "report-error" end
  if running then return "complete" end
  return "wait"
end

return {handle = handle}
