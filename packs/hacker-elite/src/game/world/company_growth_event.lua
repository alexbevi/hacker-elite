-- SPDX-License-Identifier: GPL-3.0-or-later

local function accepts(payload)
  return payload == ""
end

local function dispatch()
  host.apply_company_stock_effects("world.company-growth", "world.company-stock")
  host.reschedule(host.event_deadline("world.company-growth"))
  return nil
end

return { accepts = accepts, dispatch = dispatch }
