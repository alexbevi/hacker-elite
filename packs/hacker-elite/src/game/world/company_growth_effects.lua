-- SPDX-License-Identifier: GPL-3.0-or-later

local function apply(prepare)
  for _ = 1, prepare() do
    host.apply_company_stock_effect()
  end
  host.publish_company_growth_rng()
end

return {apply = apply}
