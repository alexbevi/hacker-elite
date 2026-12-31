-- SPDX-License-Identifier: GPL-3.0-or-later

local effects = (...).company_growth_effects

local function run()
  effects.apply(host.prepare_company_growth)
  return nil
end

return {run = run}
