-- SPDX-License-Identifier: GPL-3.0-or-later

local destinations = { fatal = "ending", ["gateway-loss"] = "gateway.loss" }

local function handle(kind, reason)
  local destination = assert(destinations[kind], "Unknown live ending")
  return destination
end

return { handle = handle }
