-- SPDX-License-Identifier: GPL-3.0-or-later

local effects = (...).security_reset_effects

local function run()
  effects.sweep(host.prepare_security_reset)
  return nil
end

return {run = run}
