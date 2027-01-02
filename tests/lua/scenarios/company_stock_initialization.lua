-- SPDX-License-Identifier: GPL-3.0-or-later

local function check()
  assert(host.price() == 987, "Company birth ignored the selected stock initializer")
  assert(host.same_world(), "The selector changed the birth candidate or RNG compared with direct replacement")
  assert(host.period_quote() == 917, "The selector's initial period did not reach the stock rule")
  assert(host.invalid_period_rejected(), "Invalid stock period was not rejected before changing stock or RNG")
  return nil
end

return {check = check}
