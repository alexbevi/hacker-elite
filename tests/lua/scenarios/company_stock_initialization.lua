-- SPDX-License-Identifier: GPL-3.0-or-later

local function check()
  assert(host.price() == 987, "Company birth ignored the selected stock initializer")
  assert(host.same_world(), "The selector changed the birth candidate or RNG compared with direct replacement")
  return nil
end

return {check = check}
