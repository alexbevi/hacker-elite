-- SPDX-License-Identifier: GPL-3.0-or-later

local function run()
  assert(host.rng_advanced(), "The selected stock rules did not publish RNG")
  assert(host.replay(true), "Registered growth changed company histories, RNG, or the saved successor")
  assert(host.replay(false), "Unregistered growth published part of the tied update")
  return nil
end

return {run = run}
