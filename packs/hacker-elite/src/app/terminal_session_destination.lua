-- SPDX-License-Identifier: GPL-3.0-or-later

local function handle(may_recover, retrying)
  return may_recover and "recoverable-report" or "report"
end

return {handle = handle}
