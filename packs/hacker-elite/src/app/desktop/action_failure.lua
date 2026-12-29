-- SPDX-License-Identifier: GPL-3.0-or-later

local function handle(kind, bank, service)
  local destination = "desktop"
  if kind == "bank" and bank then
    destination = "bank"
  elseif kind == "public-service" and service then
    destination = "public-service"
  end
  host.notice(destination, "hacker-elite:ui.action.failed.title", "hacker-elite:ui.action.failed.body")
  return nil
end

return { handle = handle }
