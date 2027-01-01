-- SPDX-License-Identifier: GPL-3.0-or-later

local function run()
  host.recover_stock_market("world.stock-market")
  host.recover_fixed_notices()
  host.recover_introversion("world.introversion")
  host.recover_protovision()
  return nil
end

return {run = run}
