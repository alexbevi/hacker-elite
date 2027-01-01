-- SPDX-License-Identifier: GPL-3.0-or-later
local function describe(paid)
  host.refund_hardware_order(paid, "hacker-elite:hardware.market.refund")
  return nil
end

return {describe = describe}
