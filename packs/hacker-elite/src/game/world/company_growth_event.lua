-- SPDX-License-Identifier: GPL-3.0-or-later

local function accepts(payload)
  return payload == ""
end

local function dispatch()
  local growth = "world.company-growth"
  local count = host.prepare_company_stock_effects(growth, "world.company-stock")
  for _ = 1, count do
    host.apply_company_stock_effect()
  end
  host.publish_company_growth_rng()
  host.reschedule(host.event_deadline(growth))
  return nil
end

return { accepts = accepts, dispatch = dispatch }
