-- SPDX-License-Identifier: GPL-3.0-or-later

local function accepts(payload)
  return payload == ""
end

local function dispatch()
  local growth = "world.company-growth"
  host.update_company_stock(growth, "world.company-stock")
  host.reschedule(host.event_deadline(growth))
  return nil
end

return { accepts = accepts, dispatch = dispatch }
