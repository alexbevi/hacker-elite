-- SPDX-License-Identifier: GPL-3.0-or-later

local effects = (...).company_growth_effects

local function accepts(payload)
  return payload == ""
end

local function dispatch()
  local growth = "world.company-growth"
  effects.apply(function() return host.prepare_company_stock_effects(growth, "world.company-stock") end)
  host.reschedule(host.event_deadline(growth))
  return nil
end

return { accepts = accepts, dispatch = dispatch }
